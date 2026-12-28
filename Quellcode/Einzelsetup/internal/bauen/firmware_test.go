package main

import (
	"encoding/binary"
	"strings"
	"testing"
)

func TestImageBinding(t *testing.T) {
	fixture := make([]byte, 8192)
	copy(fixture, []byte{0xe9, 2, 2, 0x40})
	copy(fixture[4096:], []byte{0xe9, 5, 2, 0x40})
	copy(fixture[0x1020:], []byte(project+"\x00"+release+"\x00"))
	copy(fixture[0x1100:], []byte("CM StepControl 1.10.0 28BYJ-48 ULN2003\x00"))
	copy(fixture[0x1200:], []byte("CMSTEP180USB"))
	copy(fixture[0x1300:], []byte("BIGTREETECH"))
	copy(fixture[0x1400:], []byte("Watterott"))
	binary.LittleEndian.PutUint32(fixture[0x1010:], uint32(len(fixture)))
	binary.LittleEndian.PutUint32(fixture[0x1014:], crc8266(fixture))
	if err := validFirmware(fixture); err != nil {
		t.Fatal(err)
	}
	for _, tc := range []struct {
		name   string
		offset int
		fixCRC bool
	}{
		{"uln_firmware", 0x1100, true}, {"usb_profile", 0x1200, true}, {"btt", 0x1300, true}, {"watterott", 0x1400, true},
		{"board", 2, true}, {"flash", 4099, true}, {"d7", 0x1020 + len(project) - 1, true}, {"driver", 0x1020 + len("CM-StepControl:NodeMCU:4M:OTA1:"), true},
		{"version", 0x1020 + len(project) + 1 + len("CM StepControl 1."), true}, {"length", 0x1010, false}, {"corrupt", 5500, false},
	} {
		t.Run(tc.name, func(t *testing.T) {
			broken := append([]byte(nil), fixture...)
			broken[tc.offset] ^= 1
			if tc.fixCRC {
				binary.LittleEndian.PutUint32(broken[0x1014:], crc8266(broken))
			}
			if validFirmware(broken) == nil {
				t.Fatal("Ungeeignete Firmware akzeptiert")
			}
		})
	}
	if validFirmware(fixture[:20]) == nil {
		t.Fatal("Abgeschnittene Firmware akzeptiert")
	}
}

func TestPlansBinding(t *testing.T) {
	const html = `<!DOCTYPE html><html lang="de">Anschlusspläne 1.10.0 <script>const profiles=['ULN2003','BIGTREETECH','Watterott']</script></html>`
	if err := validPlans([]byte(html)); err != nil {
		t.Fatal(err)
	}
	for _, tc := range []struct{ label, from, to string }{
		{"version", "1.10.0", "1.9.0"},
		{"ULN", "ULN2003", ""},
		{"BTT", "BIGTREETECH", ""},
		{"Watterott", "Watterott", ""},
		{"kein_Skript", "<script>", ""},
		{"abgeschnitten", "</html>", ""},
		{"ungueltige_Zeichen", "ä", string([]byte{0xff})},
	} {
		t.Run(tc.label, func(t *testing.T) {
			broken := strings.Replace(html, tc.from, tc.to, 1)
			if validPlans([]byte(broken)) == nil {
				t.Fatal("Ungeeignete Anschlussseite wurde akzeptiert.")
			}
		})
	}
}
