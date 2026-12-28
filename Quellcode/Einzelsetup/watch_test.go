//go:build linux

package main

import (
	"context"
	"crypto/sha256"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"testing"
	"time"
)

// Tests mit eigenem USB-Dummy. Ausgaben und Wartepausen wie bei esptool,
// jedoch ohne serielles Gerät. Kein Schreiben bei unvollständiger Sicherung.
func TestUSBInterruption(t *testing.T) {
	script := []byte(`#!/bin/sh
set -eu
shift 10
printf '%s\n' "$1" >> calls
case "$1" in
 flash_id)
   if [ "$MODE" = locked ]; then printf "PermissionError(13, 'Zugriff verweigert')" >&2; exit 2; fi
   printf 'Chip is ESP8266EX\r\nDetected flash size: 4MB\r\n';;
 read_flash)
   printf 'Configuring flash size...\n671744 (16 %%)\b\b\b'
   case "$MODE" in
    timeout|abort|silent) sleep 12 & wait;;
    repeated) while true; do printf '671744 (16 %%)\r'; sleep 0.02; done;;
    healthy|late)
     for b in 675840 679936 684032 688128 692224 696320 700416; do
      sleep 0.11; printf '%s (16 %%)\b' "$b"
     done
     printf '4194304 (100 %%)\n'; truncate -s 4194304 "$4";;
    full) i=0; while [ "$i" -lt 4194304 ]; do i=$((i+4096)); printf '%s (%s %%)\b\b\b\b' "$i" "$((i*100/4194304))"; done; printf '4194304 (100 %%)\n'; truncate -s 4194304 "$4";;
   esac;;
 write_flash) printf 'Writing at 0x1000 (50 %%)\r'; sleep 0.25;;
 verify_flash) test -s Treiberprofil.bin; echo '-- verify OK (digest matched)'; echo '-- verify OK (digest matched)';;
 *) exit 2;;
esac
`)
	origTool, origFW := toolSHA, firmwareSHA
	defer func() { toolSHA, firmwareSHA = origTool, origFW }()
	toolSHA = fmt.Sprintf("%x", sha256.Sum256(script))
	data := make([]byte, 8192)
	data[0] = 0xe9
	firmwareSHA = fmt.Sprintf("%x", sha256.Sum256(data))
	for _, mode := range []string{"silent", "repeated", "abort", "late", "timeout", "healthy", "locked", "full"} {
		t.Run(mode, func(t *testing.T) {
			t.Setenv("MODE", mode)
			dir := t.TempDir()
			if err := os.MkdirAll(filepath.Join(dir, "tools"), 0700); err != nil {
				t.Fatal(err)
			}
			if err := os.WriteFile(filepath.Join(dir, "tools", "esptool.exe"), script, 0700); err != nil {
				t.Fatal(err)
			}
			if err := os.WriteFile(filepath.Join(dir, fwName), data, 0600); err != nil {
				t.Fatal(err)
			}
			placeProfile(t, dir, bigtreetech)
			g := &backupGate{}
			lim := &limits{600 * time.Millisecond, 5 * time.Second, 10 * time.Millisecond, time.Second}
			if mode == "timeout" {
				lim.total = 500 * time.Millisecond
				lim.idle = 2 * time.Second
			}
			if g.Abort() {
				t.Fatal("cancel before backup")
			}
			reached := false
			last := -1
			j := job{profile: bigtreetech, port: "COM8", dir: dir, backups: filepath.Join(dir, "saves"), backup: true, slow: true, gate: g, limits: lim}
			j.send = func(e event) {
				if e.progress >= 0 {
					if e.progress < last || e.progress > 100 {
						t.Fatal(e)
					}
					last = e.progress
				}
				if strings.Contains(e.status, "656 / 4096 KiB (16 %)") && !reached {
					reached = true
					if mode == "abort" && (!g.Abort() || g.Abort()) {
						t.Fatal("abort was not accepted exactly once")
					}
				}
				if strings.Contains(e.status, "4096 / 4096 KiB (100 %)") && mode == "late" && g.Active() {
					if !g.Abort() {
						t.Fatal("late cancel rejected")
					}
				}
				if strings.Contains(e.status, "Firmware schreiben") && g.Abort() {
					t.Fatal("write interrupted")
				}
			}
			start := time.Now()
			err := j.install()
			if time.Since(start) > 6*time.Second {
				t.Fatal("teardown hung")
			}
			if mode != "locked" && !reached && mode != "full" {
				t.Fatal("16 percent not shown", err)
			}
			if g.Active() || g.Abort() {
				t.Fatal("cancel after end")
			}
			got, _ := os.ReadFile(filepath.Join(dir, "calls"))
			want := "flash_id read_flash"
			switch mode {
			case "timeout":
				if err == nil || !strings.Contains(err.Error(), "Zeitlimit") {
					t.Fatal(err)
				}
			case "abort", "late":
				if !errors.Is(err, errAborted) {
					t.Fatal(err)
				}
			case "repeated", "silent":
				if !errors.Is(err, errSilent) {
					t.Fatal(err)
				}
			case "locked":
				want = "flash_id"
				if err == nil || !strings.Contains(err.Error(), "Zugriff auf COM8") {
					t.Fatal(err)
				}
			case "healthy", "full":
				want += " write_flash verify_flash"
				if err != nil {
					t.Fatal(err)
				}
			}
			if calls := strings.Join(strings.Fields(string(got)), " "); calls != want {
				t.Fatalf("calls=%s want=%s", calls, want)
			}
		})
	}
}

func TestAbortHandoff(t *testing.T) {
	for i := 0; i < 1000; i++ {
		g := &backupGate{}
		_, cancel := context.WithCancel(context.Background())
		g.begin(cancel)
		var wg sync.WaitGroup
		wg.Add(2)
		var aborted, stopped bool
		go func() { defer wg.Done(); aborted = g.Abort() }()
		go func() { defer wg.Done(); stopped = g.finish() }()
		wg.Wait()
		cancel()
		if aborted != stopped || g.Abort() {
			t.Fatal("acknowledged cancel must prevent writing")
		}
	}
}
