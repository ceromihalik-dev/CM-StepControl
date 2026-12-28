package main

import (
	"crypto/sha256"
	"fmt"
	"os"
	"path/filepath"
)

// Die Dateien werden bei jedem Auftrag frisch in einem eigenen Ordner angelegt.
// Es werden keine gleichnamigen Dateien im Programmordner gesucht oder verändert.
func (j job) fromBundle(parent string, fw, tool []byte) error {
	if !comName.MatchString(j.port) {
		return fmt.Errorf("Bitte einen gültigen COM-Anschluss auswählen.")
	}
	var marker []byte
	if j.reset {
		if j.profile != unselected {
			return fmt.Errorf("Werksreset und Profilinstallation dürfen nicht kombiniert werden.")
		}
	} else {
		var err error
		marker, err = j.profile.marker()
		if err != nil {
			return err
		}
	}
	if !filepath.IsAbs(parent) {
		return fmt.Errorf("Der temporäre Benutzerordner ist nicht verfügbar.")
	}
	if fmt.Sprintf("%x", sha256.Sum256(fw)) != firmwareSHA ||
		fmt.Sprintf("%x", sha256.Sum256(tool)) != toolSHA {
		return fmt.Errorf("Die eingebetteten Dateien sind beschädigt. Bitte das Einzelsetup erneut herunterladen.")
	}
	d, err := os.MkdirTemp(parent, "CM-StepControl-")
	if err != nil {
		return fmt.Errorf("Temporären Ordner anlegen: %w", err)
	}
	defer func() {
		if e := os.RemoveAll(d); e != nil {
			j.send(event{progress: -1, log: fmt.Sprintf("Temporären Ordner nach dem Schließen prüfen (%s). %v", d, e)})
		}
	}()
	if err := os.Mkdir(filepath.Join(d, "tools"), 0700); err != nil {
		return fmt.Errorf("Temporärer Werkzeugordner: %w", err)
	}
	if !j.reset {
		if err := writeNew(filepath.Join(d, profileName), marker, 0600); err != nil {
			return fmt.Errorf("Treiberprofil vorbereiten: %w", err)
		}
		if err := writeNew(filepath.Join(d, fwName), fw, 0600); err != nil {
			return fmt.Errorf("Firmware vorbereiten: %w", err)
		}
	}
	if err := writeNew(filepath.Join(d, "tools", "esptool.exe"), tool, 0700); err != nil {
		return fmt.Errorf("esptool vorbereiten: %w", err)
	}
	j.dir = d
	return j.install()
}

func writeNew(path string, data []byte, mode os.FileMode) error {
	f, err := os.OpenFile(path, os.O_CREATE|os.O_EXCL|os.O_WRONLY, mode)
	if err != nil {
		return err
	}
	_, writeErr := f.Write(data)
	closeErr := f.Close()
	if writeErr != nil {
		return writeErr
	}
	return closeErr
}
