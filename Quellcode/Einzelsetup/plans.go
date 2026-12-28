package main

import (
	"crypto/rand"
	"crypto/sha256"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
)

// Der Browser liest nur das feste Suffix. Keine Übergabe von WLAN-Daten,
// COM-Port, Dateiparametern oder externen Adressen.
func (d driver) plansFile() string {
	switch d {
	case watterott:
		return "Anschlussplaene-watterott.html"
	case bigtreetech:
		return "Anschlussplaene-bigtreetech.html"
	case uln2003:
		return "Anschlussplaene-uln2003.html"
	default:
		return "Anschlussplaene.html"
	}
}

// Die vollständige Seite liegt im Benutzerverzeichnis. Durch den festen
// Dateinamen bleibt sie auch nach dem Schließen des Setups im Browser lesbar.
func preparePlans(base string, d driver, data []byte, want string) (string, error) {
	if !filepath.IsAbs(base) || (runtime.GOOS == "windows" && len(filepath.VolumeName(base)) != 2) {
		return "", fmt.Errorf("Kein lokales Benutzerverzeichnis für die Anschlusspläne gefunden.")
	}
	if len(data) == 0 || fmt.Sprintf("%x", sha256.Sum256(data)) != want {
		return "", fmt.Errorf("Die eingebetteten Anschlusspläne sind beschädigt. Bitte das Setup erneut herunterladen.")
	}
	root, err := os.OpenRoot(base)
	if err != nil {
		return "", err
	}
	defer root.Close()
	folder := filepath.Join("CM-StepControl", "Anschlussplaene", setupVersion)
	if err = root.MkdirAll(folder, 0700); err != nil {
		return "", err
	}
	target := filepath.Join(folder, d.plansFile())
	// Niemals vorhandene Dateien direkt öffnen oder bestehende Links zum
	// Schreiben verfolgen. Erst nach vollständigem Schreiben umbenennen.
	tmp := filepath.Join(folder, rand.Text()+".tmp")
	f, err := root.OpenFile(tmp, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0600)
	if err != nil {
		return "", err
	}
	defer root.Remove(tmp)
	_, err = f.Write(data)
	closeErr := f.Close()
	if err != nil {
		return "", err
	}
	if closeErr != nil {
		return "", closeErr
	}
	if err = root.Rename(tmp, target); err != nil {
		return "", err
	}
	return filepath.Join(base, target), nil
}
