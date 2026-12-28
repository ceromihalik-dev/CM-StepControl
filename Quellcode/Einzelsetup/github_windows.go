package main

import (
	"context"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"
)

// Nur der Win32-Thread ändert die Bedienelemente und die laufende Aktion.
var checkButton uintptr
var onlineCancel context.CancelFunc

func startOnline(release *manifest) {
	if running {
		return
	}
	ctx, cancel := context.WithCancel(context.Background())
	onlineCancel = cancel
	cancelRequested = false
	interlock(true)
	set(abortButton, "Abbrechen")
	setProgress(0)
	if release == nil {
		set(status, "Suche auf GitHub nach einem neueren Setup …")
		appendLog("GitHub-Updatesuche  ·  Dieses Setup enthält Version " + setupVersion + ".")
	} else {
		set(status, "Lade das neue Setup von GitHub herunter …")
		appendLog("Download  ·  " + release.Setup.File)
	}
	user.NewProc("SetTimer").Call(window, timerUI, 250, 0)
	go func() {
		source := githubSource()
		result := &onlineResult{}
		if release == nil {
			result.release, result.err = source.check(ctx)
		} else {
			result.release = *release
			result.path, result.err = source.download(ctx, *release, os.Getenv("LOCALAPPDATA"), func(p int) {
				text := "Setup herunterladen …"
				if p == 95 {
					text = "Prüfe Dateigröße, SHA-256 und Windows-Format …"
				}
				post(event{progress: p, status: text})
			})
		}
		post(event{online: result, progress: -1})
	}()
}

func cancelOnline() {
	if onlineCancel == nil || cancelRequested {
		return
	}
	cancelRequested = true
	onlineCancel()
	set(status, "Beende die Verbindung zu GitHub …")
	updateAbort()
}

func finishOnline(result onlineResult) {
	user.NewProc("KillTimer").Call(window, timerUI)
	onlineCancel()
	onlineCancel = nil
	canceled := cancelRequested
	cancelRequested = false
	set(abortButton, "Sicherung abbrechen")
	interlock(false)
	if result.path == "" && (errors.Is(result.err, context.Canceled) || canceled) {
		setProgress(0)
		set(status, "Abgebrochen. Die installierte Firmware bleibt unverändert.")
		appendLog("GitHub-Anfrage abgebrochen.")
		return
	}
	if result.err != nil {
		setProgress(0)
		set(status, "GitHub-Anfrage fehlgeschlagen. Das USB-Setup bleibt verfügbar.")
		appendLog(result.err.Error())
		msg(window, result.err.Error(), 0x30)
		return
	}
	setProgress(100)
	m := result.release
	if result.path != "" {
		set(status, "Setup "+m.Version+" geprüft und gespeichert. Zum Installieren selbst starten.")
		appendLog("SHA-256 geprüft  ·  " + m.Setup.SHA256)
		appendLog("Gespeichert unter " + result.path)
		prompt := "Das neue Setup wurde geprüft und gespeichert.\r\n\r\n" + result.path +
			"\r\n\r\nDie Firmware auf deinem ESP bleibt unverändert. Schließe das bisherige Setup. Starte die heruntergeladene Datei selbst, wenn du das Update installieren möchtest.\r\n\r\nOrdner im Explorer öffnen?"
		if !canceled && msg(window, prompt, 0x24) == 6 {
			showDirectory(filepath.Dir(result.path))
		}
		return
	}
	if !m.newer() {
		line := "Kein neueres Setup gefunden. Dieses Setup hat Version " + setupVersion + ", GitHub bietet " + m.Version + "."
		set(status, line)
		appendLog(line)
		return
	}
	set(status, "Ein neues Windows-Setup ist verfügbar  ·  Version "+m.Version)
	appendLog("Auf GitHub verfügbar  ·  " + m.Version)
	notes := strings.Join(strings.Fields(m.Notes), " ")
	prompt := fmt.Sprintf("CM StepControl %s ist verfügbar. Dieses Setup enthält %s.\r\n\r\n", m.Version, setupVersion)
	if notes != "" {
		prompt += "Änderungen laut GitHub\r\n" + notes + "\r\n\r\n"
	}
	size := strings.Replace(fmt.Sprintf("%.1f", float64(m.Setup.Size)/(1024*1024)), ".", ",", 1)
	prompt += m.Setup.File + "  ·  " + size + " MiB\r\n\r\nNeues Setup herunterladen und prüfen? Du startest es später selbst. Die Firmware auf dem ESP bleibt unverändert."
	if msg(window, prompt, 0x124) == 6 {
		startOnline(&m)
	}
}
