package main

import (
	"bufio"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func TestSequence(t *testing.T) {
	tests := []struct {
		name, fail, want string
		skip, slow, ok   bool
	}{
		{"default", "", "flash_id read_flash write_flash verify_flash", false, false, true},
		{"slow", "", "flash_id read_flash write_flash verify_flash", false, true, true},
		{"no backup", "", "flash_id write_flash verify_flash", true, false, true},
		{"no serial port", "port", "", false, false, false},
		{"not connected", "flash_id", "flash_id", false, false, false},
		{"wrong chip", "chip", "flash_id", false, false, false},
		{"wrong size", "size", "flash_id", false, false, false},
		{"missing destination", "folder", "flash_id", false, false, false},
		{"backup failed", "read_flash", "flash_id read_flash", false, false, false},
		{"short backup", "short", "flash_id read_flash", false, false, false},
		{"write error", "write_flash", "flash_id read_flash write_flash", false, false, false},
		{"verification error", "verify_flash", "flash_id read_flash write_flash verify_flash", false, false, false},
		{"only firmware verified", "partial", "flash_id read_flash write_flash verify_flash", false, false, false},
		{"verification inconclusive", "proof", "flash_id read_flash write_flash verify_flash", false, false, false},
	}
	for _, tc := range tests {
		t.Run(tc.name, func(t *testing.T) {
			calls := []string{}
			j := job{profile: bigtreetech, port: "COM19", backups: filepath.Join(t.TempDir(), "Sicherungen mit Leerzeichen"), slow: tc.slow, backup: !tc.skip}
			if tc.fail == "port" {
				j.port = "COM1 --chip"
			}
			if tc.fail == "folder" {
				j.backups = ""
			}
			prev := 0
			j.send = func(e event) {
				if e.progress >= 0 {
					if e.progress < prev || e.progress > 100 {
						t.Fatal(e)
					}
					prev = e.progress
				}
			}
			j.run = func(a []string, out func(string)) error {
				op := a[10]
				calls = append(calls, op)
				speed := "460800"
				if tc.slow || op == "flash_id" {
					speed = "115200"
				}
				reset := "no_reset"
				if op == "flash_id" || op == "verify_flash" {
					reset = "hard_reset"
				}
				if strings.Join(a[:10], " ") != "--chip esp8266 --port COM19 --baud "+speed+" --before default_reset --after "+reset {
					t.Fatalf("bad flags %q", a)
				}
				if op == tc.fail {
					return errors.New("simulated failure")
				}
				switch op {
				case "flash_id":
					if tc.fail == "chip" {
						out("Chip is ESP32")
					} else {
						out("Chip is ESP8266EX")
					}
					if tc.fail == "size" {
						out("Detected flash size: 2MB")
					} else {
						out("Detected flash size: 4MB")
					}
				case "read_flash":
					if strings.Join(a[11:13], " ") != "0x0 0x400000" {
						t.Fatal(a)
					}
					out("192000 (4 %)")
					out("4194304 (100 %)")
					f, err := os.Create(a[13])
					if err != nil {
						t.Fatal(err)
					}
					if tc.fail != "short" {
						if err = f.Truncate(flashBytes); err != nil {
							t.Fatal(err)
						}
					}
					f.Close()
				case "write_flash", "verify_flash":
					if strings.Join(a[11:], " ") != "--flash_mode dio --flash_size 4MB --flash_freq 40m 0x0 CM_StepControl.bin 0x3F7000 Treiberprofil.bin" {
						t.Fatal(a)
					}
					if op == "write_flash" {
						out("Writing at 0x00001000... (25 %)")
					} else if tc.fail != "proof" {
						out("-- verify OK (digest matched)")
						if tc.fail != "partial" {
							out("-- verify OK (digest matched)")
						}
					}
				default:
					t.Fatalf("unexpected command %q", op)
				}
				return nil
			}
			err := j.steps()
			if got := strings.Join(calls, " "); got != tc.want || (err == nil) != tc.ok {
				t.Fatal(got, err)
			}
			if tc.ok && !tc.skip {
				matches, _ := filepath.Glob(filepath.Join(j.backups, "*", "Flash.bin"))
				if len(matches) != 1 {
					t.Fatal(matches)
				}
				b, err := os.Stat(matches[0])
				if err != nil || b.Size() != flashBytes {
					t.Fatal("missing full backup")
				}
			}
		})
	}
}
func TestParseProgress(t *testing.T) {
	sc := bufio.NewScanner(strings.NewReader("Chip is ESP8266EX\r\n100 (2 %)\b\b\b\b\b\b\b\b200 (4 %)\r\n-- verify OK"))
	sc.Split(splitLine)
	var result []string
	for sc.Scan() {
		if s := sc.Text(); s != "" {
			result = append(result, s)
		}
	}
	if fmt.Sprint(result) != "[Chip is ESP8266EX 100 (2 %) 200 (4 %) -- verify OK]" {
		t.Fatal(result)
	}
}
func TestLocalFiles(t *testing.T) {
	f := filepath.Join(t.TempDir(), fwName)
	if checkFile(f, "", true) == nil {
		t.Fatal("missing file accepted")
	}
	b := make([]byte, 8192)
	if err := os.WriteFile(f, b, 0600); err != nil {
		t.Fatal(err)
	}
	if checkFile(f, "", true) == nil {
		t.Fatal("wrong magic accepted")
	}
	b[0] = 0xe9
	if err := os.WriteFile(f, b, 0600); err != nil {
		t.Fatal(err)
	}
	if checkFile(f, "", true) != nil || checkFile(f, "bad", true) == nil {
		t.Fatal("digest check")
	}
}
