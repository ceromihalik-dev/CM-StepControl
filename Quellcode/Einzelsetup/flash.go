package main

import (
	"context"
	"crypto/sha256"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"regexp"
	"strconv"
	"strings"
	"time"
)

// Optional binding to a particular firmware using -ldflags -X at build time.
var firmwareSHA string
var toolSHA = "069db0f1e4d8f929f36d0f60243499eb670626c03a686376728998aaaad2f664"

const flashBytes = 4 * 1024 * 1024
const fwName = "CM_StepControl.bin"

var comName = regexp.MustCompile(`^COM[1-9][0-9]{0,3}$`)
var targetChip = regexp.MustCompile(`(?im)^Chip is ESP8266(EX)?\b`)
var targetFlash = regexp.MustCompile(`(?im)^Detected flash size:[ \t]*4MB[ \t]*$`)
var percent = regexp.MustCompile(`\(\s*([0-9]{1,3})\s*%\)`)

type event struct {
	plans    bool
	online   *onlineResult
	status   string
	log      string
	progress int
	done     bool
	err      error
}
type reporter func(event)
type operation func(args []string, line func(string)) error
type job struct {
	port, dir, backups  string
	profile             driver
	slow, backup, reset bool
	send                reporter
	run                 operation
	gate                *backupGate
	limits              *limits
}

func checkFile(path, want string, firmware bool) error {
	data, err := os.ReadFile(path)
	if err != nil {
		return fmt.Errorf("%s fehlt oder ist nicht lesbar. Temporären Ordner und Berechtigungen prüfen.", filepath.Base(path))
	}
	if firmware && (len(data) < 4096 || len(data) > 1024*1024 || data[0] != 0xe9) {
		return fmt.Errorf("Die Datei %s ist keine passende ESP8266-Firmware.", filepath.Base(path))
	}
	if want != "" && fmt.Sprintf("%x", sha256.Sum256(data)) != want {
		return fmt.Errorf("Die Prüfsumme von %s stimmt nicht. Bitte das vollständige Einzelsetup erneut herunterladen.", filepath.Base(path))
	}
	return nil
}

func (j job) install() error {
	if !j.reset {
		if err := j.profile.check(j.dir); err != nil {
			return err
		}
	}
	tool := filepath.Join(j.dir, "tools", "esptool.exe")
	if err := checkFile(tool, toolSHA, false); err != nil {
		return err
	}
	if !j.reset {
		if err := checkFile(filepath.Join(j.dir, fwName), firmwareSHA, true); err != nil {
			return err
		}
	}
	j.run = func(args []string, line func(string)) error {
		if err := checkFile(tool, toolSHA, false); err != nil {
			return err
		}
		if !j.reset && len(args) > 10 && (args[10] == "write_flash" || args[10] == "verify_flash") {
			if err := j.profile.check(j.dir); err != nil {
				return err
			}
			if err := checkFile(filepath.Join(j.dir, fwName), firmwareSHA, true); err != nil {
				return err
			}
		}
		return j.watch(tool, args, line)
	}
	return j.steps()
}
func splitLine(data []byte, eof bool) (int, []byte, error) {
	for i, c := range data {
		if c == '\r' || c == '\n' || c == '\b' {
			return i + 1, data[:i], nil
		}
	}
	if eof && len(data) > 0 {
		return len(data), data, nil
	}
	return 0, nil, nil
}
func (j job) steps() error {
	if !comName.MatchString(j.port) {
		return fmt.Errorf("Bitte einen gültigen COM-Anschluss auswählen.")
	}
	if j.reset {
		if j.profile != unselected {
			return fmt.Errorf("Kein Treiberprofil beim Werksreset zulässig.")
		}
		j.send(event{progress: 0, log: "Werksreset ohne Firmwareinstallation"})
	} else if !j.profile.valid() {
		return fmt.Errorf("Bitte das passende Treiberprofil auswählen.")
	}
	if !j.reset {
		j.send(event{progress: 0, log: "Treiberprofil  ·  " + j.profile.String()})
	}
	baud := "460800"
	if j.slow {
		baud = "115200"
	}
	step := func(status string, start, end int, op string, opts ...string) (string, error) {
		after := "no_reset"
		if op == "verify_flash" || (op == "flash_id" && !j.reset) {
			after = "hard_reset"
		}
		speed := baud
		if op == "flash_id" {
			speed = "115200"
		}
		args := append([]string{"--chip", "esp8266", "--port", j.port, "--baud", speed, "--before", "default_reset", "--after", after, op}, opts...)
		j.send(event{status: status, progress: start, log: "\r\n" + status + " (" + j.port + ", " + speed + " Baud)"})
		text := strings.Builder{}
		previous := -1
		err := j.run(args, func(s string) {
			if m := percent.FindStringSubmatch(s); m != nil {
				n, _ := strconv.Atoi(m[1])
				if n <= 100 && n > previous && op != "read_flash" {
					previous = n
					j.send(event{status: fmt.Sprintf("%s · %d %%", status, n), progress: start + (end-start)*n/100})
				}
				return
			}
			text.WriteString(s + "\n")
			j.send(event{log: s, progress: -1})
		})
		if err != nil {
			j.send(event{log: err.Error(), progress: -1})
			if errors.Is(err, errAborted) || errors.Is(err, errSilent) {
				return "", err
			}
			if op == "flash_id" || op == "read_flash" {
				if strings.Contains(text.String(), "PermissionError") || strings.Contains(text.String(), "Zugriff verweigert") || strings.Contains(text.String(), "Access is denied") {
					return "", fmt.Errorf("Windows verweigert den Zugriff auf %s. Andere Installationsfenster und serielle Programme schließen. USB-Anschluss prüfen und auf „Aktualisieren“ klicken. Es wurde nichts geschrieben.", j.port)
				}
				if errors.Is(err, context.DeadlineExceeded) {
					return "", fmt.Errorf("Zeitlimit für %s erreicht. Es wurde nichts geschrieben. USB-Verbindung prüfen und bei vollständig getrenntem Treiber erneut versuchen.", j.port)
				}
			}
			if j.reset {
				switch op {
				case "read_flash":
					return "", fmt.Errorf("Auslesen fehlgeschlagen. Es wurde nichts gelöscht. USB und Speicherplatz prüfen.")
				case "erase_region", "verify_flash":
					return "", fmt.Errorf("Werksreset nicht bestätigt. Einstellungen können bereits gelöscht sein. Module getrennt lassen und USB prüfen. Die ursprüngliche Sicherung aufbewahren.")
				}
			}
			switch op {
			case "flash_id":
				return "", fmt.Errorf("Keine Verbindung zum ESP8266. COM-Port und USB-Datenkabel prüfen, seriellen Monitor schließen.")
			case "read_flash":
				return "", fmt.Errorf("Sicherung fehlgeschlagen. Es wurde nichts geschrieben. USB-Verbindung und Speicherplatz prüfen, ggf. langsameren Modus aktivieren.")
			case "write_flash":
				return "", fmt.Errorf("Schreiben fehlgeschlagen. Motortreiber getrennt lassen und Installation mit langsamer Übertragung erneut starten. Die ursprüngliche Sicherung aufbewahren.")
			default:
				return "", fmt.Errorf("Die Firmware konnte nach dem Schreiben nicht bestätigt werden. Motortreiber getrennt lassen und Protokoll prüfen.")
			}
		}
		return text.String(), nil
	}
	info, err := step("Board prüfen", 0, 5, "flash_id")
	if err != nil {
		return err
	}
	if !targetChip.MatchString(info) || !targetFlash.MatchString(info) {
		return fmt.Errorf("Kein ESP8266 mit 4 MB Flash erkannt. Es wurde nichts geschrieben.")
	}
	var readPath string
	startWrite := 5
	if j.backup {
		if j.backups == "" {
			return fmt.Errorf("Kein lokaler Sicherungsordner verfügbar. Es wurde nichts geschrieben.")
		}
		if err := os.MkdirAll(j.backups, 0700); err != nil {
			return fmt.Errorf("Sicherungsordner nicht verfügbar. %w", err)
		}
		folder, err := os.MkdirTemp(j.backups, time.Now().Format("20060102-150405")+"-"+j.port+"-")
		if err != nil {
			return fmt.Errorf("Sicherungsordner nicht angelegt. %w", err)
		}
		tmp := filepath.Join(folder, "Flash.unvollstaendig")
		final := filepath.Join(folder, "Flash.bin")
		if j.slow {
			j.send(event{progress: -1, log: "Bei 115200 Baud dauert die Sicherung mindestens 6 Minuten."})
		}
		defer os.Remove(tmp)
		if _, err = step("Bisherige Firmware sichern", 5, 70, "read_flash", "0x0", "0x400000", tmp); err != nil {
			return err
		}
		if st, e := os.Stat(tmp); e != nil || st.Size() != flashBytes {
			return fmt.Errorf("Die Sicherung ist unvollständig. Es wurde nichts geschrieben.")
		}
		if err = os.Rename(tmp, final); err != nil {
			return fmt.Errorf("Sicherung nicht gespeichert. %w", err)
		}
		j.send(event{log: "Sicherung gespeichert unter " + final, progress: 70})
		readPath = final
		startWrite = 70
	}
	if j.reset {
		return j.resetSettings(step, readPath)
	}
	opts := []string{"--flash_mode", "dio", "--flash_size", "4MB", "--flash_freq", "40m", "0x0", fwName, profileAddr, profileName}
	if _, err = step("Firmware schreiben und Profil übertragen", startWrite, 93, "write_flash", opts...); err != nil {
		return err
	}
	proof, err := step("Firmware und Profil vergleichen", 93, 99, "verify_flash", opts...)
	if err != nil {
		return err
	}
	// esptool 4.8.1 quittiert jedes geprüfte Segment separat.
	if countVerifiedSegments(proof) != 2 {
		return fmt.Errorf("Prüfbestätigung für Firmware oder Profil fehlt. Alle Module getrennt lassen und Protokoll prüfen.")
	}
	return nil
}

func countVerifiedSegments(proof string) int {
	count := 0
	for _, s := range strings.Split(proof, "\n") {
		if strings.Contains(s, "-- verify FAILED") {
			return -1
		}
		if strings.TrimSpace(s) == "-- verify OK (digest matched)" {
			count++
		}
	}
	return count
}
