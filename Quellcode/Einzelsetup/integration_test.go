//go:build linux && integration

package main

import (
	"bytes"
	"context"
	"crypto/sha256"
	"encoding/json"
	"fmt"
	"net/http"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"testing"
)

// Use the actual esptool 4.8.1 command parser and the firmware's profile
// importer. The simulated transport has no access to any real USB device.
func TestEsptoolToFirmware(t *testing.T) {
	dir := t.TempDir()
	exe := filepath.Join(dir, "consume")
	cmd := exec.Command("g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I../Tests/mock", "-I../CM_StepControl", "qa/consume.cpp", "-o", exe)
	if b, err := cmd.CombinedOutput(); err != nil {
		t.Fatalf("%v\n%s", err, b)
	}
	fw, err := os.ReadFile("../../CM_StepControl.bin")
	if err != nil {
		t.Fatal(err)
	}
	stub, err := os.ReadFile("qa/device.py")
	if err != nil {
		t.Fatal(err)
	}
	saveTool, saveFirmware := toolSHA, firmwareSHA
	defer func() { toolSHA, firmwareSHA = saveTool, saveFirmware }()
	toolSHA = fmt.Sprintf("%x", sha256.Sum256(stub))
	firmwareSHA = fmt.Sprintf("%x", sha256.Sum256(fw))
	path := filepath.Join(dir, "ESP.bin")
	raw := bytes.Repeat([]byte{0xff}, flashBytes)
	copy(raw[0x3F6000:], "left boundary")
	copy(raw[0x3FA000:], "right boundary")
	if err = os.WriteFile(path, raw, 0600); err != nil {
		t.Fatal(err)
	}
	t.Setenv("SIMULATED_FLASH", path)
	profiles := []driver{watterott, bigtreetech, uln2003, watterott}
	legacy := os.Getenv("CM_STEP_LEGACY")
	if legacy != "" {
		profiles = append(profiles, uln2003)
	}
	for i, d := range profiles {
		t.Run(fmt.Sprintf("%d_%s", i, d), func(t *testing.T) {
			phase := i
			if i == 4 {
				phase = -1
				legacyExe := filepath.Join(dir, "legacy")
				build := exec.Command("g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I../Tests/mock", "-I"+legacy, "qa/legacy.cpp", "-o", legacyExe)
				if b, err := build.CombinedOutput(); err != nil {
					t.Fatalf("%v\n%s", err, b)
				}
				if b, err := exec.Command(legacyExe, path).CombinedOutput(); err != nil {
					t.Fatalf("%v\n%s", err, b)
				}
			}
			before, err := os.ReadFile(path)
			if err != nil {
				t.Fatal(err)
			}
			var journal strings.Builder
			j := job{port: "COM17", profile: d, backup: true, backups: t.TempDir(), slow: i == 2,
				send: func(e event) { journal.WriteString(e.log + "\n") }}
			if err := j.fromBundle(dir, fw, stub); err != nil {
				t.Fatalf("%v\n%s", err, journal.String())
			}
			files, err := filepath.Glob(filepath.Join(j.backups, "*", "Flash.bin"))
			if err != nil || len(files) != 1 {
				t.Fatal("backup missing")
			}
			backup, err := os.ReadFile(files[0])
			if err != nil || !bytes.Equal(backup, before) {
				t.Fatal("backup mismatch")
			}
			now, err := os.ReadFile(path)
			if err != nil {
				t.Fatal(err)
			}
			marker, _ := d.marker()
			if !bytes.Equal(now[:len(fw)], fw) || !bytes.Equal(now[0x3F7000:0x3F7010], marker) ||
				!bytes.Equal(now[0x3F6000:0x3F7000], before[0x3F6000:0x3F7000]) ||
				!bytes.Equal(now[0x3F8000:], before[0x3F8000:]) {
				t.Fatal("bad write or overwritten adjacent sectors")
			}
			cmd := exec.Command(exe, path, fmt.Sprint(int(d)-1), fmt.Sprint(phase))
			if b, err := cmd.CombinedOutput(); err != nil {
				t.Fatalf("%v\n%s", err, b)
			}
		})
		if t.Failed() {
			break
		}
	}
}

// Wird nach dem Windows-Build mit CM_STEP_TEST_SETUP ausgeführt. Die Testversion
// dient nur der Simulation und wird niemals veröffentlicht oder gestartet.
func TestBuiltSetupDownload(t *testing.T) {
	file := os.Getenv("CM_STEP_TEST_SETUP")
	if file == "" {
		t.Skip("separate Windows build required")
	}
	data, err := os.ReadFile(file)
	if err != nil {
		t.Fatal(err)
	}
	m := fixtureManifest(data)
	document, err := json.Marshal(m)
	if err != nil {
		t.Fatal(err)
	}
	calls := 0
	source := updateSource{fakeTransport(func(req *http.Request) (*http.Response, error) {
		calls++
		if calls == 1 && req.URL.String() == updateBase+updateIndex {
			return httpResult(200, document), nil
		}
		if calls == 2 && req.URL.String() == updateBase+m.Setup.File {
			return httpResult(200, data), nil
		}
		t.Fatal(req.URL)
		return nil, nil
	})}
	ctx := context.Background()
	found, err := source.check(ctx)
	if err != nil || !found.newer() || calls != 1 {
		t.Fatal("check", err)
	}
	path, err := source.download(ctx, found, t.TempDir(), nil)
	if err != nil || calls != 2 {
		t.Fatal("download", err)
	}
	got, err := os.ReadFile(path)
	if err != nil || !bytes.Equal(got, data) {
		t.Fatal("installer mismatch", err)
	}
}
