package main

import (
	"bytes"
	"fmt"
	"os"
	"path/filepath"
)

// Die Platzhalterzeile 0 der Auswahlliste darf nie als gültiges Profil gelten.
// Das Flash-Format zählt die drei Profile dagegen ab 0.
type driver int

const (
	unselected driver = iota
	watterott
	bigtreetech
	uln2003
	profileAddr = "0x3F7000"
	profileName = "Treiberprofil.bin"
)

func (d driver) valid() bool { return d == watterott || d == bigtreetech || d == uln2003 }

func (d driver) String() string {
	switch d {
	case watterott:
		return "Watterott SilentStepStick TMC2209 V2"
	case bigtreetech:
		return "BIGTREETECH TMC2209 V1.3"
	case uln2003:
		return "ULN2003 · 28BYJ-48 (5 V)"
	default:
		return "Treiberprofil auswählen"
	}
}

func (d driver) marker() ([]byte, error) {
	if !d.valid() {
		return nil, fmt.Errorf("Bitte das passende Treiberprofil auswählen.")
	}
	code := byte(d - 1)
	return append([]byte("CMSTEP180USB"), code, ^code, 0xA5, 0x5A), nil
}

func (d driver) check(dir string) error {
	want, err := d.marker()
	if err != nil {
		return err
	}
	got, err := os.ReadFile(filepath.Join(dir, profileName))
	if err != nil || !bytes.Equal(got, want) {
		return fmt.Errorf("Die Profildatei für %s fehlt oder wurde verändert. Alle Module getrennt lassen und das Setup neu starten.", d)
	}
	return nil
}

func (d driver) shortHint() string {
	switch d {
	case uln2003:
		return "Nur bei gleichem ULN2003 ohne PCA9685 dürfen IN1 bis IN4 und IR-Sender bleiben. D6 ist IN4. Bei Treiberwechsel alle Module abziehen."
	case watterott, bigtreetech:
		return "Vor USB alle externen Module und Leitungen abziehen. Später am PCA9685 SCL mit D7 und SDA mit D6 verbinden. D4 bleibt für die Status-LED frei."
	default:
		return "Wähle das Modul nach dem Aufdruck. USB erkennt den Treiber nicht. Unter „Anschlusspläne“ kannst du die drei Profile vergleichen."
	}
}

func (d driver) confirmation() string {
	if d == uln2003 {
		return "Nur USB am ESP. Motorstecker und Netzteile abgezogen. Kein PCA9685."
	}
	return "Nur NodeMCU an USB. Alle externen Module und Leitungen sind abgezogen."
}

func (d driver) beforeUSB() string {
	if d == uln2003 {
		return "Nur bei unverändertem ULN2003 ohne PCA9685 dürfen IN1 bis IN4 und ein vorhandener IR-Sender bleiben. Der Motorstecker und alle externen Versorgungen müssen abgezogen sein. Bei einem Treiberwechsel alle Module und Signalleitungen abklemmen."
	}
	return "Alle externen Module samt Signalleitungen vollständig trennen, auch Motortreiber, Lichtmodul und IR-Empfänger."
}

func (d driver) wiring() string {
	switch d {
	case uln2003:
		return "Prüfe D1, D2, D5 und D6 in dieser Reihenfolge an IN1 bis IN4 am ULN2003. D6 ist für IN4 reserviert. Den PCA9685 vollständig abgeklemmt lassen. Erst danach den Motorstecker einstecken."
	case watterott, bigtreetech:
		return "Verbinde am PCA9685, falls vorhanden, die Taktleitung SCL mit D7, SDA mit D6 und /OE mit D0. Entferne die bisherige SCL-Verbindung zu D4. Prüfe die Anschlüsse am TMC2209."
	default:
		return "Alle Module getrennt lassen."
	}
}
