//go:build linux && integration

package main

import (
	"bytes"
	"crypto/sha256"
	"fmt"
	"os"
	"path/filepath"
	"strconv"
	"strings"
	"testing"
)

// Real esptool 4.8.1 CLI against a simulated board. Keep the expected range
// independent of the installer's constants to catch accidental layout changes.
func TestEsptoolFactoryReset(t *testing.T) {
	const start, end = 0x3f7000, 0x3fa000
	read := func(t *testing.T, name string) []byte {
		t.Helper()
		value, err := os.ReadFile(name)
		if err != nil {
			t.Fatal(err)
		}
		return value
	}
	bundle := read(t, "../../CM_StepControl.bin")
	stub := read(t, "qa/device.py")
	savedTool, savedFirmware := toolSHA, firmwareSHA
	t.Cleanup(func() { toolSHA, firmwareSHA = savedTool, savedFirmware })
	toolSHA = fmt.Sprintf("%x", sha256.Sum256(stub))
	firmwareSHA = fmt.Sprintf("%x", sha256.Sum256(bundle))

	run := func(t *testing.T, version string, code []byte, backup bool, fault string) {
		t.Helper()
		dir := t.TempDir()
		path := filepath.Join(dir, "ESP.bin")
		if len(code) < 0x2001 {
			t.Fatal("firmware too short")
		}
		// Non-blank pattern on both sides, including the last SDK sector.
		before := bytes.Repeat([]byte{0xa5, 0x55, 0x88, 0x01}, 1<<20)
		copy(before, code)
		marker, err := uln2003.marker()
		if err != nil {
			t.Fatal(err)
		}
		copy(before[start:], marker)
		copy(before[start+4096:], "saved-secret-a")
		copy(before[start+8192:], "saved-secret-b")
		if fault == "unknown" {
			before[0x2000] ^= 1
		}
		if err = os.WriteFile(path, before, 0600); err != nil {
			t.Fatal(err)
		}
		size := 1 << 20
		if backup {
			size = len(before)
		}
		t.Setenv("SIMULATED_FLASH", path)
		t.Setenv("SIMULATED_READ_SIZE", strconv.Itoa(size))
		t.Setenv("SIMULATED_ERASE_FAULT", fault)
		var journal strings.Builder
		j := job{port: "COM17", reset: true, backup: backup, slow: !backup,
			backups: filepath.Join(dir, "Sicherungen mit Leerzeichen"),
			send:    func(ev event) { journal.WriteString(ev.log + "\n") }}
		err = j.fromBundle(dir, bundle, stub)
		log := journal.String()
		if (err == nil) != (fault == "") || strings.Contains(log, "saved-secret-") {
			t.Fatalf("unexpected result: %v\n%s", err, log)
		}
		if backup {
			files, e := filepath.Glob(filepath.Join(j.backups, "*", "Flash.bin"))
			if e != nil || len(files) != 1 || !bytes.Equal(read(t, files[0]), before) {
				t.Fatal("expected an exact pre-reset flash backup")
			}
		} else if _, e := os.Stat(j.backups); !os.IsNotExist(e) {
			t.Fatal("backup folder created despite opt-out")
		}
		if files, e := filepath.Glob(filepath.Join(dir, "CM-StepControl-*")); e != nil || len(files) != 0 {
			t.Fatal("temporary staging directory remained")
		}
		after := read(t, path)
		if fault == "unknown" {
			if !bytes.Equal(before, after) || strings.Contains(log, "Erasing region") || strings.Contains(log, "Verifying ") {
				t.Fatal("unrecognized firmware must prevent the erase")
			}
			return
		}
		// Verify both comparisons ran after the erase, irrespective of outcome.
		erase := strings.Index(log, "Erase completed successfully")
		first := strings.Index(log, fmt.Sprintf("Verifying 0x%x (%d) bytes @ 0x00000000", len(code), len(code)))
		second := strings.Index(log, "Verifying 0x3000 (12288) bytes @ 0x003f7000")
		if erase < 0 || first <= erase || second <= first || !strings.Contains(log, "CM StepControl "+version+" erkannt") {
			t.Fatalf("incorrect erase or verification sequence\n%s", log)
		}
		if fault != "" && (!strings.Contains(log, "-- verify FAILED") || strings.Contains(log, "Drei leere Einstellungssektoren bestätigt")) {
			t.Fatalf("expected a verification failure\n%s", log)
		}
		expected := bytes.Clone(before)
		copy(expected[start:end], bytes.Repeat([]byte{0xff}, end-start))
		switch fault {
		case "settings":
			expected[end-1] = 0xfe
		case "firmware":
			expected[0x2000] ^= 1
		}
		if !bytes.Equal(after, expected) {
			t.Fatal("reset changed the wrong bytes, left settings or touched neighboring sectors")
		}
	}

	// Older CMUs need not be shipped in the source package. Supplying the
	// optional directory explicitly requires all five historical releases.
	root := os.Getenv("CM_STEP_RESET_CMUS")
	for _, version := range []string{setupVersion, "1.10.3", "1.10.2", "1.10.1", "1.10.0", "1.9.0", "1.8.0"} {
		t.Run(version, func(t *testing.T) {
			code := bundle
			if version != setupVersion {
				base := root
				if base == "" {
					base = "../.."
				}
				name := filepath.Join(base, "CM-StepControl-"+version+".cmu")
				if _, e := os.Stat(name); os.IsNotExist(e) && root == "" {
					t.Skipf("optional historical image missing: %s", name)
				}
				cmu := read(t, name)
				if len(cmu) <= 48 {
					t.Fatal("invalid historical CMU")
				}
				code = cmu[48:]
			}
			for _, backup := range []bool{true, false} {
				t.Run(fmt.Sprintf("backup=%t", backup), func(t *testing.T) {
					run(t, version, code, backup, "")
				})
			}
		})
	}
	for _, fault := range []string{"unknown", "settings", "firmware"} {
		t.Run(fault, func(t *testing.T) {
			run(t, setupVersion, bundle, fault != "unknown", fault)
		})
	}
}
