package main

import (
	"strings"
	"testing"
)

func TestSafetyInterlock(t *testing.T) {
	for _, port := range []string{"", "COM1", "COM14", "COM0", "COM1 --chip", "/dev/tty0"} {
		for _, running := range []bool{false, true} {
			for _, detached := range []bool{false, true} {
				for _, profile := range []driver{-1, unselected, watterott, bigtreetech, uln2003, 4} {
					want := (port == "COM1" || port == "COM14") && !running && detached && (profile == watterott || profile == bigtreetech || profile == uln2003)
					if canInstall(running, port, profile, detached) != want {
						t.Fatalf("port=%q running=%v detached=%v", port, running, detached)
					}
				}
			}
		}
	}
}

func TestResetRequiresPortAndIdleInstaller(t *testing.T) {
	for _, port := range []string{"", "COM1", "COM14", "COM0", "COM1 --chip", "/dev/tty0"} {
		for _, busy := range []bool{false, true} {
			allowed := !busy && (port == "COM1" || port == "COM14")
			if canReset(busy, port) != allowed {
				t.Fatalf("port=%q busy=%v", port, busy)
			}
			if allowed {
				continue
			}
			j, ok := resetRequest(busy, port, true, false, func(string) bool {
				t.Fatal("dialog opened despite invalid port or active transfer")
				return true
			})
			if ok || j.reset || j.port != "" {
				t.Fatal("reset allowed despite invalid port or active transfer")
			}
		}
	}
}

func TestResetRequiresTwoIndependentConfirmations(t *testing.T) {
	for _, refuse := range []int{1, 2} {
		calls := 0
		j, ok := resetRequest(false, "COM7", true, false, func(string) bool {
			calls++
			return calls != refuse
		})
		if ok || j.reset || j.port != "" || calls != refuse {
			t.Fatalf("declined dialog %d but got %d calls and ok=%v", refuse, calls, ok)
		}
	}
}

func TestResetRequestWithoutProfile(t *testing.T) {
	for _, backup := range []bool{false, true} {
		for _, slow := range []bool{false, true} {
			var prompts []string
			j, ok := resetRequest(false, "COM14", backup, slow, func(prompt string) bool {
				prompts = append(prompts, prompt)
				return true
			})
			if !ok || j.port != "COM14" || !j.reset || j.profile != unselected || j.backup != backup || j.slow != slow {
				t.Fatal("wrong reset request")
			}
			if len(prompts) != 2 {
				t.Fatalf("expected separate disconnect and erase confirmations, got %d", len(prompts))
			}
			for i, required := range [][]string{
				{"COM14", "USB", "ULN2003", "alle externen Leitungen abziehen", "ohne Motortreiber", "IR-Platine"},
				{"COM14", "WLAN-Zugangsdaten", "Treiberprofil", "Übersetzung", "Zeitplänen", "1.10.1", "1.10.2", "1.10.3", setupVersion, "IR-Codes", "Firmware bleibt erhalten", "Einstellungen jetzt löschen?"},
			} {
				for _, word := range required {
					if !strings.Contains(prompts[i], word) {
						t.Errorf("missing %q in prompt %d", word, i)
					}
				}
			}
			if strings.Contains(prompts[1], "Passwörter") != backup ||
				strings.Contains(prompts[1], "Sicherung abgewählt") == backup ||
				strings.Contains(prompts[1], "115200") != (backup && slow) {
				t.Errorf("wrong backup warning for backup=%v slow=%v", backup, slow)
			}
		}
	}
}
