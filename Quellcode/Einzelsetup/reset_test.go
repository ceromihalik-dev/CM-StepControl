package main

import (
	"bytes"
	"crypto/sha256"
	"encoding/binary"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

// Diese Tests verwenden keinerlei serielle Verbindungen.
func TestFactoryResetGuards(t *testing.T) {
	fw := make([]byte, 0x2500)
	copy(fw, []byte{0xe9, 2, 2, 0x40})
	binary.LittleEndian.PutUint32(fw[0x1010:], uint32(len(fw)))
	copy(fw[0x1100:], "Testfirmware ohne Konfigurationsdaten")
	saved := firmwareSHA
	t.Cleanup(func() { firmwareSHA = saved })
	firmwareSHA = fmt.Sprintf("%x", sha256.Sum256(fw))
	for _, tc := range []struct {
		name       string
		backup, ok bool
		sequence   string
	}{
		{"minimal", false, true, "flash_id read_flash erase_region verify_flash"},
		{"backed", true, true, "flash_id read_flash erase_region verify_flash"},
		{"profile", false, false, ""},
		{"invalid-port", false, false, ""},
		{"wrong-size", true, false, "flash_id"},
		{"esp32", false, false, "flash_id"},
		{"no-destination", true, false, "flash_id"},
		{"short-read", false, false, "flash_id read_flash"},
		{"short-backup", true, false, "flash_id read_flash"},
		{"abort-backup", true, false, "flash_id read_flash"},
		{"abort", false, false, "flash_id read_flash"},
		{"hash", true, false, "flash_id read_flash"},
		{"bad-size", false, false, "flash_id read_flash"},
		{"no-output", false, false, "flash_id read_flash"},
		{"erase-failed", true, false, "flash_id read_flash erase_region"},
		{"unverified", false, false, "flash_id read_flash erase_region verify_flash"},
		{"failure-marker", true, false, "flash_id read_flash erase_region verify_flash"},
		{"extra-ok", true, false, "flash_id read_flash erase_region verify_flash"},
		{"message-spoof", false, false, "flash_id read_flash erase_region verify_flash"},
	} {
		t.Run(tc.name, func(t *testing.T) {
			folder := t.TempDir()
			j := job{port: "COM17", dir: folder, reset: true, backups: filepath.Join(folder, "backup"), backup: tc.backup}
			switch tc.name {
			case "invalid-port":
				j.port = "COM2 extra"
			case "no-destination":
				j.backups = ""
			case "profile":
				j.profile = watterott
			case "no-output":
				if err := os.WriteFile(filepath.Join(folder, erasedName), []byte{0}, 0600); err != nil {
					t.Fatal(err)
				}
			}
			var calls []string
			last := 0
			j.send = func(e event) {
				if e.progress >= 0 {
					if e.progress < last || e.progress > 99 {
						t.Fatal(e)
					}
					last = e.progress
				}
			}
			j.run = func(a []string, out func(string)) error {
				op := a[10]
				calls = append(calls, op)
				after := "no_reset"
				if op == "verify_flash" {
					after = "hard_reset"
				}
				if a[9] != after || a[3] != "COM17" {
					t.Fatal(a)
				}
				switch op {
				case "flash_id":
					if tc.name == "esp32" {
						out("Chip is ESP32")
					} else {
						out("Chip is ESP8266EX")
					}
					if tc.name == "wrong-size" {
						out("Detected flash size: 2MB")
					} else {
						out("Detected flash size: 4MB")
					}
				case "read_flash":
					if tc.name == "abort" || tc.name == "abort-backup" {
						return errAborted
					}
					size := 0x100000
					if tc.backup {
						size = 0x400000
					}
					if a[11] != "0x0" || a[12] != fmt.Sprintf("0x%x", size) {
						t.Fatal(a)
					}
					data := bytes.Repeat([]byte{0xf6}, size)
					copy(data, fw)
					switch tc.name {
					case "bad-size":
						binary.LittleEndian.PutUint32(data[0x1010:], ^uint32(0))
					case "hash":
						data[0x2000] ^= 1
					case "short-read", "short-backup":
						data = data[:size-1]
					}
					return os.WriteFile(a[13], data, 0600)
				case "erase_region":
					if strings.Join(a[11:], " ") != "0x3F7000 0x3000" {
						t.Fatal(a)
					}
					if tc.backup {
						matches, _ := filepath.Glob(filepath.Join(j.backups, "*", "Flash.bin"))
						if len(matches) != 1 {
							t.Fatal("erasing without backup")
						}
					}
					if tc.name == "erase-failed" {
						return fmt.Errorf("simulated failure")
					}
				case "verify_flash":
					if strings.Join(a[11:], " ") != "0x0 Installiert.bin 0x3F7000 Leer.bin" {
						t.Fatal(a)
					}
					for name, want := range map[string][]byte{installedName: fw, erasedName: bytes.Repeat([]byte{0xff}, 0x3000)} {
						b, err := os.ReadFile(filepath.Join(folder, name))
						if err != nil || !bytes.Equal(b, want) {
							t.Fatalf("bad verification target %s", name)
						}
					}
					const yes = "-- verify OK (digest matched)"
					out(yes)
					if tc.name == "unverified" {
						return nil
					}
					if tc.name == "message-spoof" {
						out("bad: " + yes)
						return nil
					}
					out(yes)
					if tc.name == "failure-marker" {
						out("-- verify FAILED (digest mismatch)")
					}
					if tc.name == "extra-ok" {
						out(yes)
					}
				default:
					t.Fatal("unexpected operation", a)
				}
				return nil
			}
			err := j.steps()
			if (err == nil) != tc.ok || strings.Join(calls, " ") != tc.sequence {
				t.Fatal(err, calls)
			}
			if !tc.backup {
				if _, e := os.Stat(j.backups); !os.IsNotExist(e) {
					t.Fatal("persistent backup created despite opt-out")
				}
			}
		})
	}
}
