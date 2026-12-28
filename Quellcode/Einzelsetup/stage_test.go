//go:build linux

package main

import (
	"crypto/sha256"
	"fmt"
	"os"
	"path/filepath"
	"testing"
)

func TestOneFileInstaller(t *testing.T) {
	// Die separaten Backups müssen den temporären Ordner überleben.
	parent := filepath.Join(t.TempDir(), "Nutzer mit Leerzeichen ä")
	if err := os.Mkdir(parent, 0700); err != nil {
		t.Fatal(err)
	}
	backup := filepath.Join(t.TempDir(), "Sicherungen")
	fw := make([]byte, 8192)
	fw[0] = 0xe9
	tool := []byte("#!/bin/sh\nset -eu\nshift 10\n" + `
case "$1" in
 flash_id) echo "Chip is ESP8266EX"; echo "Detected flash size: 4MB";;
 read_flash) truncate -s 4194304 "$4";;
 write_flash) test -f CM_StepControl.bin; echo 'Writing at 0x0 (55 %)';;
 verify_flash) test -s Treiberprofil.bin; echo '-- verify OK (digest matched)'; echo '-- verify OK (digest matched)';;
 *) exit 2;;
esac`)
	a, b := toolSHA, firmwareSHA
	defer func() { toolSHA, firmwareSHA = a, b }()
	toolSHA = fmt.Sprintf("%x", sha256.Sum256(tool))
	firmwareSHA = fmt.Sprintf("%x", sha256.Sum256(fw))
	j := job{profile: bigtreetech, port: "COM8", backups: backup, backup: true, send: func(e event) {}}
	for _, tc := range []struct {
		name           string
		bad            bool
		badFW, badTool []byte
	}{
		{"success", false, fw, tool},
		{"repeated", false, fw, tool},
		{"damaged firmware", true, fw[:2048], tool},
		{"damaged tool", true, fw, tool[:32]},
	} {
		t.Run(tc.name, func(t *testing.T) {
			if err := j.fromBundle(parent, tc.badFW, tc.badTool); (err != nil) != tc.bad {
				t.Fatalf("err=%v", err)
			}
			if a, err := os.ReadDir(parent); err != nil || len(a) != 0 {
				t.Fatal("temporary files not cleaned")
			}
		})
	}
	if m, _ := filepath.Glob(filepath.Join(backup, "*", "Flash.bin")); len(m) != 2 {
		t.Fatal("unexpected backup count", len(m))
	}
	if err := j.fromBundle("", fw, tool); err == nil {
		t.Fatal("empty temp path")
	}
	if err := j.fromBundle(filepath.Join(parent, "missing"), fw, tool); err == nil {
		t.Fatal("unavailable temp path")
	}
	t.Run("tool fails before writing", func(t *testing.T) {
		broken := []byte("#!/bin/sh\nexit 1\n")
		toolSHA = fmt.Sprintf("%x", sha256.Sum256(broken))
		if err := j.fromBundle(parent, fw, broken); err == nil {
			t.Fatal("unexpected success")
		}
		if a, err := os.ReadDir(parent); err != nil || len(a) != 0 {
			t.Fatal("temporary files not cleaned")
		}
	})
	t.Run("existing destination protected", func(t *testing.T) {
		path := filepath.Join(parent, "existing")
		if e := os.WriteFile(path, []byte("original"), 0600); e != nil {
			t.Fatal(e)
		}
		if e := writeNew(path, fw, 0600); e == nil {
			t.Fatal("unexpected overwrite")
		}
		if b, e := os.ReadFile(path); e != nil || string(b) != "original" {
			t.Fatal("existing file changed")
		}
	})
}

func TestProfileThroughBundle(t *testing.T) {
	parent := t.TempDir()
	fw := make([]byte, 8192)
	fw[0] = 0xe9
	tool := []byte(`#!/bin/sh
set -eu
shift 10
case "$1" in
 flash_id)
    echo "Chip is ESP8266EX"; echo "Detected flash size: 4MB"
    if [ "$BAD" = "early" ]; then truncate -s 0 Treiberprofil.bin; fi;;
 write_flash|verify_flash)
    printf '%s\n' "$1" >> "$CALLED"
    test "$9" = "CM_StepControl.bin"
    test "${10}" = "0x3F7000"
    test "${11}" = "Treiberprofil.bin"
    test "$(od -An -t x1 -v Treiberprofil.bin | tr -d ' \n')" = "$WANT"
    if [ "$1" = "write_flash" ]; then
        if [ "$BAD" = "late" ]; then truncate -s 0 Treiberprofil.bin; fi
    else
        echo '-- verify OK (digest matched)'; echo '-- verify OK (digest matched)'
    fi;;
 *) exit 2;;
esac`)
	a, b := toolSHA, firmwareSHA
	defer func() { toolSHA, firmwareSHA = a, b }()
	toolSHA = fmt.Sprintf("%x", sha256.Sum256(tool))
	firmwareSHA = fmt.Sprintf("%x", sha256.Sum256(fw))
	for _, tc := range []struct {
		name             string
		profile          driver
		want, bad, calls string
	}{
		{"watterott", watterott, "434d5354455031383055534200ffa55a", "", "write_flash\nverify_flash\n"},
		{"btt", bigtreetech, "434d5354455031383055534201fea55a", "", "write_flash\nverify_flash\n"},
		{"uln", uln2003, "434d5354455031383055534202fda55a", "", "write_flash\nverify_flash\n"},
		{"corrupt_before_write", watterott, "434d5354455031383055534200ffa55a", "early", ""},
		{"corrupt_before_verify", bigtreetech, "434d5354455031383055534201fea55a", "late", "write_flash\n"},
	} {
		t.Run(tc.name, func(t *testing.T) {
			j := job{profile: tc.profile, port: "COM18", send: func(e event) {}}
			path := filepath.Join(t.TempDir(), "calls")
			t.Setenv("WANT", tc.want)
			t.Setenv("BAD", tc.bad)
			t.Setenv("CALLED", path)
			err := j.fromBundle(parent, fw, tool)
			got, _ := os.ReadFile(path)
			if (err != nil) != (tc.bad != "") || string(got) != tc.calls {
				t.Fatalf("err=%v, calls=%q", err, got)
			}
			if files, err := os.ReadDir(parent); err != nil || len(files) != 0 {
				t.Fatal("temporary files remain")
			}
		})
	}
}
