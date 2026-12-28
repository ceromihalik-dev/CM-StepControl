package main

import (
	"bytes"
	"crypto/sha256"
	"encoding/binary"
	"fmt"
	"os"
	"path/filepath"
)

// Wie InstallProfile.h und Settings.h: nur der Importauftrag und die zwei
// Datensätze der Anwendung. Weder Firmware noch EEPROM, RF oder SDK löschen.
const (
	resetStart    = 0x3F7000
	resetLength   = 3 * 4096
	maxImage      = 1024 * 1024
	installedName = "Installiert.bin"
	erasedName    = "Leer.bin"
)

// Nur bekannte Abbilder mit exakt dieser Sektorbelegung akzeptieren. Die
// Prüfsummen beziehen sich auf die BIN ohne den 48 Byte langen CMU-Kopf.
func resetImage(path string, expectedSize int) ([]byte, string, error) {
	data, err := os.ReadFile(path)
	if err != nil || len(data) != expectedSize || expectedSize < maxImage {
		return nil, "", fmt.Errorf("Flash unvollständig gelesen. Es wurde nichts gelöscht.")
	}
	n := int(binary.LittleEndian.Uint32(data[0x1010:0x1014]))
	if n >= 8192 && n <= maxImage && n%16 == 0 && bytes.Equal(data[:4], []byte{0xe9, 2, 2, 0x40}) {
		hash := fmt.Sprintf("%x", sha256.Sum256(data[:n]))
		var version string
		switch hash {
		case "b3b8aa30cb58b8eb5ef4af363823f0f75922b4dca4eb6246c224e590d7f077ae":
			version = "1.8.0"
		case "4e023feb971e6a63b9c9b84272fdfcbd9d452401513b6d3706f9c9fba0fc14c7":
			version = "1.9.0"
		case "6fe56e9325518812de1a18ea20f9b7b2075502681370ca274530ecad7ba50b1b":
			version = "1.10.0"
		case "087ef83f02a43c602dee660575e526af0237c9ac227d8d1c3329669ba9533f09":
			version = "1.10.1"
		case "60e8feff146c4d9ee18cfec03c6b0c67206dd6d0c7f6c53b2ce86afe6fe2e6cb":
			version = "1.10.2"
		case "624cb946a7a66466d60f5e6675bac54aa6a6ef73050d3ad151cd8484ab8fb57b":
			version = "1.10.3"
		case firmwareSHA:
			version = setupVersion
		}
		if version != "" {
			return data[:n], version, nil
		}
	}
	return nil, "", fmt.Errorf("Keine unterstützte CM-StepControl-Originalfirmware (1.8.0, 1.9.0, 1.10.0, 1.10.1, 1.10.2, 1.10.3 oder %s) erkannt. Es wurde nichts gelöscht. Gerät und COM-Port prüfen.", setupVersion)
}

type flashStep func(string, int, int, string, ...string) (string, error)

func (j job) resetSettings(step flashStep, readPath string) error {
	expected := flashBytes
	if !j.backup {
		// Ohne Sicherung nur den Codebereich lesen. Die persönlichen Einstellungen
		// werden in diesem Fall nie auf den PC übertragen.
		expected = maxImage
		readPath = filepath.Join(j.dir, "Pruefbereich.bin")
		if _, err := step("Installierte Software auslesen", 5, 70, "read_flash", "0x0", "0x100000", readPath); err != nil {
			return err
		}
	}
	code, version, err := resetImage(readPath, expected)
	if err != nil {
		return err
	}
	j.send(event{progress: 71, log: "CM StepControl " + version + " erkannt. Die installierte Version bleibt erhalten."})
	if err = writeNew(filepath.Join(j.dir, installedName), code, 0600); err != nil {
		return fmt.Errorf("Firmwarevergleich vorbereiten: %w. Es wurde nichts gelöscht.", err)
	}
	if err = writeNew(filepath.Join(j.dir, erasedName), bytes.Repeat([]byte{0xff}, resetLength), 0600); err != nil {
		return fmt.Errorf("Leerprüfung vorbereiten: %w. Es wurde nichts gelöscht.", err)
	}
	addr := fmt.Sprintf("0x%X", resetStart)
	size := fmt.Sprintf("0x%X", resetLength)
	if _, err = step("Treiberprofil und Einstellungen löschen", 72, 90, "erase_region", addr, size); err != nil {
		return err
	}
	proof, err := step("Leere Einstellungen und unveränderte Firmware prüfen", 90, 99, "verify_flash", "0x0", installedName, addr, erasedName)
	if err != nil {
		return err
	}
	if countVerifiedSegments(proof) != 2 {
		return fmt.Errorf("Werksreset nicht bestätigt. Vergleich für Software oder Einstellungsbereich fehlt. Module getrennt lassen und Protokoll prüfen.")
	}
	j.send(event{progress: 99, log: "CM StepControl " + version + " unverändert. Drei leere Einstellungssektoren bestätigt."})
	return nil
}
