//go:build !windows

package main

import (
	"crypto/sha256"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func TestExternalProcess(t *testing.T) {
	d := filepath.Join(t.TempDir(), "CM Test ö")
	if err := os.MkdirAll(filepath.Join(d, "tools"), 0700); err != nil {
		t.Fatal(err)
	}
	fake := []byte(`#!/bin/sh
set -eu
shift 10
case "$1" in
 flash_id) printf 'Chip is ESP8266EX\r\nDetected flash size: 4MB\r\n';;
 read_flash) printf '86016 (2 %%)\b\b\b\b\b\b\b\b\b4161536 (99 %%)\n'; truncate -s 4194304 "$4";;
 write_flash) test -f CM_StepControl.bin; printf 'Writing at 0x0 (55 %%)\r';;
 verify_flash) test -s Treiberprofil.bin; echo '-- verify OK (digest matched)'; echo '-- verify OK (digest matched)';;
 *) exit 2;;
esac
`)
	if err := os.WriteFile(filepath.Join(d, "tools", "esptool.exe"), fake, 0700); err != nil {
		t.Fatal(err)
	}
	data := make([]byte, 8192)
	data[0] = 0xe9
	if err := os.WriteFile(filepath.Join(d, fwName), data, 0600); err != nil {
		t.Fatal(err)
	}
	placeProfile(t, d, bigtreetech)
	prevTool, prevFW := toolSHA, firmwareSHA
	defer func() { toolSHA, firmwareSHA = prevTool, prevFW }()
	toolSHA = fmt.Sprintf("%x", sha256.Sum256(fake))
	firmwareSHA = fmt.Sprintf("%x", sha256.Sum256(data))
	var status []string
	j := job{profile: bigtreetech, port: "COM4", dir: d, backups: filepath.Join(d, "Sicherung ö"), backup: true, send: func(e event) { status = append(status, e.status) }}
	for i := 0; i < 2; i++ {
		if err := j.install(); err != nil {
			t.Fatal(err)
		}
	}
	matches, _ := filepath.Glob(filepath.Join(j.backups, "*", "Flash.bin"))
	if len(matches) != 2 {
		t.Fatal("backups overwritten")
	}
	for _, w := range []string{"2 %", "55 %", "99 %"} {
		if !strings.Contains(strings.Join(status, " "), w) {
			t.Fatalf("progress missing %q in %v", w, status)
		}
	}
}
