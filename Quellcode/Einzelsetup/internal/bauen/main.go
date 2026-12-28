// Erstellt die Windows-Einzeldatei mit dem Go-Compiler, ohne weitere Pakete.
package main

import (
	"bytes"
	"crypto/sha256"
	"encoding/binary"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"unicode/utf8"
)

func must(err error) {
	if err != nil {
		panic(err)
	}
}
func read(name string) []byte     { v, e := os.ReadFile(name); must(e); return v }
func write(name string, b []byte) { must(os.WriteFile(name, b, 0600)) }

// Unprivilegierte Ausführung, kein Installieren von USB-Treibern.
const manifest = `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
<assemblyIdentity name="CM.StepControl.Setup" processorArchitecture="amd64" type="win32" version="1.10.2.0"/>
<trustInfo xmlns="urn:schemas-microsoft-com:asm.v3"><security><requestedPrivileges>
<requestedExecutionLevel level="asInvoker" uiAccess="false"/>
</requestedPrivileges></security></trustInfo>
</assembly>`

// Windows-Ressourcen als COFF-Objekt für den Go-Linker (AMD64).
func object(ico []byte) []byte {
	le := binary.LittleEndian
	n := int(le.Uint16(ico[4:]))
	if n != 2 || le.Uint32(ico) != 65536 {
		panic("Pyramiden-Icon mit 2 Bildern erwartet")
	}
	group := bytes.NewBuffer(nil)
	group.Write(ico[:6])
	var values [][]byte
	for i := 0; i < n; i++ {
		entry := ico[6+i*16:][:16]
		group.Write(entry[:12])
		must(binary.Write(group, le, uint16(i+1)))
		start, size := le.Uint32(entry[12:]), le.Uint32(entry[8:])
		values = append(values, ico[start:start+size])
	}
	values = append(values, group.Bytes(), []byte(manifest))
	// Knoten: Typ / Index / Sprache. Jedes Bild und das Manifest sind sprachneutral.
	var section []byte
	var reloc []uint32
	ptr := func(size int) int { o := len(section); section = append(section, make([]byte, size)...); return o }
	set := func(o int, v int) { le.PutUint32(section[o:], uint32(v)) }
	dir := func(count int) int {
		o := ptr(16 + 8*count)
		le.PutUint16(section[o+14:], uint16(count))
		return o + 16
	}
	root := dir(3)
	i := 0
	for t, kind := range []int{3, 14, 24} {
		count := 1
		if kind == 3 {
			count = n
		}
		typ := dir(count)
		set(root+8*t, kind)
		set(root+8*t+4, (typ-16)|0x80000000)
		for j := 0; j < count; j++ {
			lang := dir(1)
			set(typ+8*j, j+1)
			set(typ+8*j+4, (lang-16)|0x80000000)
			rec := ptr(16)
			set(lang+4, rec)
			reloc = append(reloc, uint32(rec))
			i++
		}
	}
	for k, off := range reloc {
		o := ptr((len(values[k]) + 3) &^ 3)
		copy(section[o:], values[k])
		set(int(off), o)
		set(int(off)+4, len(values[k]))
	}
	// 20 Bytes COFF-Kopf, 40 Bytes Sektionskopf, Daten, Relokationen, Symboltabelle.
	sz := len(section)
	buf := bytes.NewBuffer(nil)
	put := func(v any) { must(binary.Write(buf, le, v)) }
	put(uint16(0x8664))
	put(uint16(1))
	put(uint32(0))
	put(uint32(60 + sz + 10*len(reloc)))
	put(uint32(1))
	put(uint32(0))
	buf.WriteString(".rsrc\x00\x00\x00")
	put(uint64(0))
	put(uint32(sz))
	put(uint32(60))
	put(uint32(60 + sz))
	put(uint32(0))
	put(uint16(len(reloc)))
	put(uint16(0))
	put(uint32(0x40300040))
	buf.Write(section)
	for _, r := range reloc {
		put(r)
		put(uint32(0))
		put(uint16(3))
	}
	buf.WriteString(".rsrc\x00\x00\x00")
	put(uint32(0))
	put(uint16(1))
	put(uint16(0))
	put(uint8(3))
	put(uint8(0))
	put(uint32(4))
	return buf.Bytes()
}

// Eingaben vor dem Einbetten auf Vollständigkeit und Versionsstand prüfen.
func validPlans(plans []byte) error {
	if !utf8.Valid(plans) {
		return fmt.Errorf("Die Anschlusspläne müssen UTF-8 verwenden")
	}
	lowerPlans := bytes.ToLower(plans)
	for _, word := range []string{"<html", "1.10.2", "uln2003", "bigtreetech", "watterott", "<script", "</script>", "</html>"} {
		if !bytes.Contains(lowerPlans, []byte(word)) {
			return fmt.Errorf("Unvollständige oder veraltete Anschlusspläne. Es fehlt %s", word)
		}
	}
	return nil
}

func main() {
	temp, e := os.MkdirTemp("", "CM-build-")
	must(e)
	defer os.RemoveAll(temp)
	entries, e := os.ReadDir(".")
	must(e)
	for _, ent := range entries {
		name := ent.Name()
		if name == "go.mod" || strings.HasSuffix(name, ".go") {
			write(filepath.Join(temp, name), read(name))
		}
	}
	write(filepath.Join(temp, "pyramide_windows_amd64.syso"), object(read("pyramide.ico")))
	assets := filepath.Join(temp, "assets")
	must(os.Mkdir(assets, 0700))
	fw := read("../../CM_StepControl.bin")
	must(validFirmware(fw))
	plans := read("../../Anschlussplaene.html")
	must(validPlans(plans))
	planHash := fmt.Sprintf("%x", sha256.Sum256(plans))
	write(filepath.Join(assets, "Anschlussplaene.html"), plans)
	tool := read("../../tools/esptool.exe")
	toolHash := fmt.Sprintf("%x", sha256.Sum256(tool))
	if toolHash != "069db0f1e4d8f929f36d0f60243499eb670626c03a686376728998aaaad2f664" {
		panic("Falsche esptool-Version")
	}
	fwHash := fmt.Sprintf("%x", sha256.Sum256(fw))
	write(filepath.Join(assets, "CM_StepControl.bin"), fw)
	write(filepath.Join(assets, "esptool.exe"), tool)
	// Falls das Quellverzeichnis über einen symbolischen Link geöffnet ist,
	// zuerst den physischen Pfad auflösen. Sonst kann filepath.Abs die
	// beiden Parent-Verzeichnisse gegen den Link statt das Ziel auswerten.
	cwd, e := os.Getwd()
	must(e)
	physical, e := filepath.EvalSymlinks(cwd)
	must(e)
	out := filepath.Join(physical, "..", "..", "CM-StepControl-1.10.2-Setup.exe")
	run := func(args ...string) {
		c := exec.Command("go", args...)
		c.Dir = temp
		c.Env = append(os.Environ(), "GOOS=windows", "GOARCH=amd64", "CGO_ENABLED=0", "GOWORK=off")
		c.Stdout = os.Stdout
		c.Stderr = os.Stderr
		must(c.Run())
	}
	run("vet", "./...")
	run("build", "-buildvcs=false", "-trimpath", "-ldflags", "-s -w -H=windowsgui -X main.firmwareSHA="+fwHash+" -X main.plansSHA="+planHash, "-o", out, ".")
	exe := read(out)
	for _, b := range [][]byte{fw, tool, plans, []byte(planHash), []byte(fwHash), []byte(toolHash), []byte(manifest)} {
		if !bytes.Contains(exe, b) {
			panic("Einbettung unvollständig")
		}
	}
	fmt.Printf("Firmware SHA-256 %s\nWerkzeug SHA-256 %s\nAnschlusspläne SHA-256 %s\nSetup SHA-256 %x\n", fwHash, toolHash, planHash, sha256.Sum256(exe))
}
