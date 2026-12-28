package main

import (
	"bytes"
	"encoding/binary"
	"errors"
)

const project = "CM-StepControl:NodeMCU:4M:OTA1:TMC2209\x00D7-PROFILES"

const release = "CM StepControl 1.10.2 NEMA 17 TMC2209"

// Vor dem Einbetten die Build-Variante und den CRC des ESP8266-Core prüfen.
// Das schützt vor Verwechslungen und Dateifehlern und ist keine Signatur.
func validFirmware(data []byte) error {
	if len(data) < 8192 || len(data) > 1024*1024 || len(data)%16 != 0 || !bytes.Equal(data[:4], []byte{0xe9, 2, 2, 0x40}) || !bytes.Equal(data[4096:4100], []byte{0xe9, 5, 2, 0x40}) {
		return errors.New("NodeMCU mit 4 MB, DIO und 40 MHz erforderlich")
	}
	// Ein Zwischenstand ohne eines der im Setup sichtbaren Profile darf
	// auch bei gleicher Versionsnummer nicht ausgeliefert werden.
	for _, marker := range []string{project + "\x00", release + "\x00", "CM StepControl 1.10.2 28BYJ-48 ULN2003\x00", "CMSTEP180USB", "BIGTREETECH", "Watterott"} {
		if !bytes.Contains(data[0x1018:], []byte(marker)) {
			return errors.New("CM StepControl 1.10.2 mit drei Treiberprofilen erwartet. Kennung fehlt: " + marker)
		}
	}
	if int(binary.LittleEndian.Uint32(data[0x1010:])) != len(data) || crc8266(data) != binary.LittleEndian.Uint32(data[0x1014:]) {
		return errors.New("Firmwarelänge oder ESP8266-CRC falsch")
	}
	return nil
}

func crc8266(data []byte) uint32 {
	crc := uint32(0xffffffff)
	for i, b := range data {
		if i >= 0x1010 && i < 0x1018 {
			b = 0
		}
		crc ^= uint32(b) << 24
		for k := 0; k < 8; k++ {
			if crc&0x80000000 != 0 {
				crc = (crc << 1) ^ 0x04c11db7
			} else {
				crc <<= 1
			}
		}
	}
	return crc
}
