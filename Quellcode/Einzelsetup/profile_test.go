package main

import (
	"bytes"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func placeProfile(t *testing.T, dir string, d driver) {
	t.Helper()
	raw, err := d.marker()
	if err != nil {
		t.Fatal(err)
	}
	if err = os.WriteFile(filepath.Join(dir, profileName), raw, 0600); err != nil {
		t.Fatal(err)
	}
}

func TestProfileRecord(t *testing.T) {
	tests := []struct {
		profile driver
		label   string
		want    []byte
	}{
		{watterott, "Watterott SilentStepStick TMC2209 V2", []byte("CMSTEP180USB\x00\xff\xa5\x5a")},
		{bigtreetech, "BIGTREETECH TMC2209 V1.3", []byte("CMSTEP180USB\x01\xfe\xa5\x5a")},
		{uln2003, "ULN2003 · 28BYJ-48 (5 V)", []byte("CMSTEP180USB\x02\xfd\xa5\x5a")},
	}
	for _, tc := range tests {
		t.Run(tc.label, func(t *testing.T) {
			dir := t.TempDir()
			d := tc.profile
			raw, err := d.marker()
			if err != nil || len(raw) != 16 || !bytes.Equal(raw, tc.want) || d.String() != tc.label {
				t.Fatalf("%v %x", err, raw)
			}
			if d.check(dir) == nil {
				t.Fatal("missing record accepted")
			}
			placeProfile(t, dir, d)
			if err = d.check(dir); err != nil {
				t.Fatal(err)
			}
			for _, other := range []driver{unselected, watterott, bigtreetech, uln2003, 4} {
				if d != other && other.check(dir) == nil {
					t.Fatal("different profile accepted")
				}
			}
			for i := range raw {
				raw[i] ^= 1
				if err := os.WriteFile(filepath.Join(dir, profileName), raw, 0600); err != nil {
					t.Fatal(err)
				}
				if d.check(dir) == nil {
					t.Fatalf("damaged byte %d accepted", i)
				}
				raw[i] ^= 1
			}
		})
	}
}
func TestUnknownProfile(t *testing.T) {
	for _, d := range []driver{-1, unselected, 4, 259} {
		if _, err := d.marker(); err == nil {
			t.Fatal(d)
		}
		j := job{port: "COM1", profile: d, run: func([]string, func(string)) error { t.Fatal("unexpected communication"); return nil }}
		if j.steps() == nil {
			t.Fatal(d)
		}
		if j.fromBundle(t.TempDir(), nil, nil) == nil {
			t.Fatal(d)
		}
	}
}

func TestWiring(t *testing.T) {
	for _, p := range []driver{watterott, bigtreetech, uln2003} {
		for _, hint := range []string{p.shortHint(), p.wiring()} {
			must := []string{"D6", "PCA9685"}
			if p == uln2003 {
				must = append(must, "IN4", "ULN2003")
				if strings.Contains(hint, "SCL") {
					t.Fatal(hint)
				}
			} else {
				must = append(must, "SCL", "D7", "D4", "SDA")
			}
			for _, word := range must {
				if !strings.Contains(hint, word) {
					t.Fatalf("missing %s in %q", word, hint)
				}
			}
		}
	}
}

func TestFixedULNInstructions(t *testing.T) {
	for _, d := range []driver{uln2003, watterott, bigtreetech, unselected} {
		if d == uln2003 {
			for _, word := range []string{"Motorstecker", "ohne PCA9685", "externen Versorgungen", "Treiberwechsel", "IN1 bis IN4", "IR-Sender"} {
				if !strings.Contains(d.beforeUSB(), word) {
					t.Fatal(word)
				}
			}
			if !strings.Contains(d.confirmation(), "Motorstecker") {
				t.Fatal(d)
			}
		} else {
			if !strings.Contains(d.beforeUSB(), "Alle externen Module") || !strings.Contains(d.confirmation(), "Alle externen Module") {
				t.Fatal(d)
			}
		}
	}
}
