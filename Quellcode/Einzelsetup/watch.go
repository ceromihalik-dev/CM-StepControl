package main

import (
	"bufio"
	"context"
	"errors"
	"fmt"
	"os"
	"regexp"
	"strconv"
	"strings"
	"sync"
	"time"
)

// Die Schaltfläche darf ausschließlich die laufende Sicherung abbrechen.
// Annahme eines Abbruchs und Freigabe der nächsten Phase schließen sich aus.
type backupGate struct {
	mu      sync.Mutex
	stop    context.CancelFunc
	aborted bool
}

func (g *backupGate) begin(f context.CancelFunc) {
	g.mu.Lock()
	defer g.mu.Unlock()
	g.stop = f
	g.aborted = false
}
func (g *backupGate) Abort() bool {
	if g == nil {
		return false
	}
	g.mu.Lock()
	defer g.mu.Unlock()
	if g.stop == nil || g.aborted {
		return false
	}
	g.aborted = true
	g.stop()
	return true
}
func (g *backupGate) Active() bool {
	if g == nil {
		return false
	}
	g.mu.Lock()
	defer g.mu.Unlock()
	return g.stop != nil && !g.aborted
}
func (g *backupGate) finish() bool {
	g.mu.Lock()
	defer g.mu.Unlock()
	g.stop = nil
	return g.aborted
}

var errAborted = errors.New("Auslesen abgebrochen. Es wurde nichts geschrieben oder gelöscht. Vor dem nächsten Versuch den NodeMCU bei vollständig getrenntem Treiber neu verbinden.")
var errSilent = errors.New("60 Sekunden ohne neue Daten beim Auslesen. Die Übertragung wurde gestoppt. Es wurde keine Firmware geschrieben. Motortreiber getrennt lassen und die USB-Verbindung prüfen.")
var bytesRead = regexp.MustCompile(`^([0-9]+)\s+\(\s*([0-9]{1,3})\s*%\)$`)

type limits struct {
	idle, total, tick, cleanup time.Duration
}

func (j job) watch(tool string, args []string, line func(string)) (result error) {
	backup := args[10] == "read_flash"
	total, action := flashBytes, "Sichern"
	if j.reset && !j.backup {
		total, action = maxImage, "Software lesen"
	}
	lim := limits{60 * time.Second, 15 * time.Minute, time.Second, 5 * time.Second}
	if j.limits != nil {
		lim = *j.limits
	}
	ctx, cancel := context.WithTimeout(context.Background(), lim.total)
	defer cancel()
	if backup && j.gate != nil {
		j.gate.begin(cancel)
		defer func() {
			if j.gate.finish() {
				result = errAborted
			}
		}()
	}
	r, w, err := os.Pipe()
	if err != nil {
		return err
	}
	started := time.Now()
	last := started
	n := 0
	milestone := 0
	show := func() {
		elapsed := int(time.Since(started) / time.Second)
		idle := int(time.Since(last) / time.Second)
		pct := 100 * n / total
		ev := event{progress: 5 + 65*n/total,
			status: fmt.Sprintf("%s · %d / %d KiB (%d %%) · %d:%02d min · letzte Daten vor %d s", action, n/1024, total/1024, pct, elapsed/60, elapsed%60, idle)}
		if n == 0 {
			ev.status = fmt.Sprintf("%s · Verbinde mit %s · seit %d s noch keine Daten", action, j.port, elapsed)
		}
		if pct/10 > milestone {
			milestone = pct / 10
			ev.log = fmt.Sprintf("%s · %d %% · %d von %d KiB gelesen", action, pct, n/1024, total/1024)
		}
		j.send(ev)
	}
	if backup {
		show()
	}
	finished := make(chan error, 1)
	lines := make(chan string, 64)
	readResult := make(chan error, 1)
	// Bei einem nicht reagierenden Treiber muss die Oberfläche erreichbar bleiben.
	go func() {
		err := runTracked(ctx, tool, j.dir, args, w)
		w.Close()
		finished <- err
	}()
	go func() {
		defer r.Close()
		defer close(lines)
		scanner := bufio.NewScanner(r)
		scanner.Split(splitLine)
		for scanner.Scan() {
			if s := strings.TrimSpace(scanner.Text()); s != "" {
				select {
				case lines <- s:
				case <-ctx.Done():
					return
				}
			}
		}
		readResult <- scanner.Err()
	}()
	ticker := time.NewTicker(lim.tick)
	defer ticker.Stop()
	var procErr, readErr error
	var drain <-chan time.Time
	// Ausgaben und Prozessende werden unabhängig überwacht. Ein offenes
	// Ausgabehandle eines Unterprozesses darf nicht unbegrenzt blockieren.
	for finished != nil || lines != nil {
		select {
		case s, ok := <-lines:
			if !ok {
				lines = nil
				select {
				case readErr = <-readResult:
				default:
					readErr = ctx.Err()
				}
				continue
			}
			if backup {
				if m := bytesRead.FindStringSubmatch(s); m != nil {
					bytes, parseErr := strconv.Atoi(m[1])
					if parseErr == nil && bytes > n && bytes <= total {
						prev := n * 100 / total
						n = bytes
						last = time.Now()
						if n*100/total > prev || n == 4096 {
							show()
						}
					}
				}
			}
			line(s)
		case procErr = <-finished:
			finished = nil
			drain = time.After(lim.cleanup)
		case <-drain:
			return errors.New("Ausgabe des Übertragungsprogramms blieb offen. Vorgang beendet.")
		case <-ticker.C:
			if backup {
				if time.Since(last) >= lim.idle {
					result = errSilent
					cancel()
				} else {
					show()
				}
			}
		case <-ctx.Done():
			if finished != nil {
				select {
				case <-finished:
				case <-time.After(lim.cleanup):
					return errors.New("Das USB-Programm reagiert nicht. Motortreiber getrennt lassen. Vor einem erneuten Versuch Windows neu starten.")
				}
			}
			if result != nil {
				return result
			}
			return ctx.Err()
		}
	}
	if result != nil {
		return result
	}
	if ctx.Err() != nil {
		return ctx.Err()
	}
	if procErr != nil {
		return procErr
	}
	return readErr
}
