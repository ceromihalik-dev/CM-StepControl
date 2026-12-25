package main

import (
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"sort"
	"strings"
	"syscall"
	"unsafe"
)

var (
	user                                                                 = syscall.NewLazyDLL("user32.dll")
	kernel                                                               = syscall.NewLazyDLL("kernel32.dll")
	gdi                                                                  = syscall.NewLazyDLL("gdi32.dll")
	procCreate                                                           = user.NewProc("CreateWindowExW")
	procSend                                                             = user.NewProc("SendMessageW")
	procSet                                                              = user.NewProc("SetWindowTextW")
	procEnable                                                           = user.NewProc("EnableWindow")
	procMsg                                                              = user.NewProc("MessageBoxW")
	procPost                                                             = user.NewProc("PostMessageW")
	procDef                                                              = user.NewProc("DefWindowProcW")
	procNext                                                             = user.NewProc("GetMessageW")
	procDialog                                                           = user.NewProc("IsDialogMessageW")
	procTranslate                                                        = user.NewProc("TranslateMessage")
	procDispatch                                                         = user.NewProc("DispatchMessageW")
	procQuery                                                            = kernel.NewProc("QueryDosDeviceW")
	hInstance, window, title, dropdown, refresh, goButton, backups, slow uintptr
	status, bar, total, logs, folderButton, abortButton                  uintptr
	regular, heading, bold, mono                                         uintptr
	dpi                                                                  = 96
	ports                                                                []string
	running                                                              bool
	updates                                                              = make(chan event, 256)
	currentGate                                                          *backupGate
	cancelRequested                                                      bool
)

const (
	evUpdated  = 0x8001
	ctrPorts   = 100
	ctrRefresh = 101
	ctrBackup  = 102
	ctrSlow    = 103
	ctrStart   = 104
	ctrFolder  = 105
	ctrAbort   = 106
	timerUI    = 107
	tab        = 0x10000
)

type winClass struct {
	style                              uint32
	callback                           uintptr
	clsExtra, wndExtra                 int32
	instance, icon, cursor, background uintptr
	menu, name                         *uint16
}
type message struct {
	hwnd           uintptr
	code           uint32
	wparam, lparam uintptr
	time           uint32
	x, y           int32
	private        uint32
}

func wide(s string) *uint16 {
	p, _ := syscall.UTF16PtrFromString(strings.ReplaceAll(s, "\x00", ""))
	return p
}
func ptr(p *uint16) uintptr   { return uintptr(unsafe.Pointer(p)) }
func set(h uintptr, s string) { p := wide(s); procSet.Call(h, ptr(p)); runtime.KeepAlive(p) }
func msg(h uintptr, s string, flags uintptr) uintptr {
	a, b := wide(s), wide("Weihnachtspyramide 1.4.0  |  Setup R2")
	v, _, _ := procMsg.Call(h, ptr(a), ptr(b), flags)
	runtime.KeepAlive(a)
	runtime.KeepAlive(b)
	return v
}
func send(h, m, w, l uintptr) uintptr { v, _, _ := procSend.Call(h, m, w, l); return v }
func enable(h uintptr, v bool) {
	n := uintptr(0)
	if v {
		n = 1
	}
	procEnable.Call(h, n)
}
func length(v int) uintptr { return uintptr(int32((v*dpi + 48) / 96)) }
func font(name string, size, weight int) uintptr {
	p := wide(name)
	f, _, _ := gdi.NewProc("CreateFontW").Call(0-length(size), 0, 0, 0, uintptr(weight), 0, 0, 0, 1, 0, 0, 5, 0, ptr(p))
	runtime.KeepAlive(p)
	return f
}
func child(kind, s string, id, style uintptr, x, y, w, h int, f uintptr) uintptr {
	cl, t := wide(kind), wide(s)
	ex := uintptr(0)
	if kind == "EDIT" {
		ex = 0x200
	}
	a, _, _ := procCreate.Call(ex, ptr(cl), ptr(t), 0x50000000|style, length(x), length(y), length(w), length(h), window, id, hInstance, 0)
	runtime.KeepAlive(cl)
	runtime.KeepAlive(t)
	if a == 0 {
		panic("Steuerelement nicht verfügbar: " + kind)
	}
	send(a, 0x30, f, 1)
	return a
}
func label(s string, x, y, w, h int, f uintptr) uintptr {
	return child("STATIC", s, 0, 0x80, x, y, w, h, f)
}
func backupDir() string {
	p := os.Getenv("LOCALAPPDATA")
	if p == "" {
		return ""
	}
	return filepath.Join(p, "CM-StepControl", "Sicherungen")
}
func appendLog(s string) {
	a := wide(s + "\r\n")
	send(logs, 0x00b1, ^uintptr(0), ^uintptr(0))
	send(logs, 0x00c2, 0, ptr(a))
	send(logs, 0x00b7, 0, 0)
	runtime.KeepAlive(a)
}
func scan() {
	send(dropdown, 0x14b, 0, 0)
	ports = nil
	buf := make([]uint16, 65536)
	n, _, _ := procQuery.Call(0, uintptr(unsafe.Pointer(&buf[0])), uintptr(len(buf)))
	for at, i := 0, 0; i < int(n); i++ {
		if buf[i] == 0 {
			s := strings.ToUpper(syscall.UTF16ToString(buf[at:i]))
			if comName.MatchString(s) {
				ports = append(ports, s)
			}
			at = i + 1
		}
	}
	sort.Slice(ports, func(i, j int) bool {
		if len(ports[i]) != len(ports[j]) {
			return len(ports[i]) < len(ports[j])
		}
		return ports[i] < ports[j]
	})
	placeholder := "COM-Port wählen"
	if len(ports) == 0 {
		placeholder = "Kein COM-Port gefunden"
	}
	for _, s := range append([]string{placeholder}, ports...) {
		p := wide(s)
		send(dropdown, 0x143, 0, ptr(p))
		runtime.KeepAlive(p)
	}
	send(dropdown, 0x14e, 0, 0)
	enable(goButton, false)
	if len(ports) == 0 {
		set(status, "USB-Datenkabel und Treiber prüfen, dann auf „Aktualisieren“ klicken.")
	} else {
		set(status, "Den COM-Port des NodeMCU auswählen.")
	}
}
func activePort() string {
	idx := int(send(dropdown, 0x147, 0, 0))
	if idx < 1 || idx > len(ports) {
		return ""
	}
	return ports[idx-1]
}
func interlock(v bool) {
	running = v
	for _, h := range []uintptr{goButton, refresh, slow, dropdown, backups} {
		enable(h, !v)
	}
	updateAbort()
}
func post(ev event) { updates <- ev; procPost.Call(window, evUpdated, 0, 0) }
func updateAbort() {
	enable(abortButton, running && !cancelRequested && currentGate != nil && currentGate.Active())
}
func abortBackup() {
	// Nur der Worker kennt die exakte Grenze zwischen Lesen und Schreiben.
	// Ein verspäteter Klick darf niemals einen Schreibvorgang unterbrechen.
	if running && !cancelRequested && currentGate != nil && currentGate.Abort() {
		cancelRequested = true
		set(status, "Sicherung wird beendet. Bitte das USB-Kabel angeschlossen lassen.")
		appendLog("Abbruch der Sicherung angefordert.")
	}
	updateAbort()
}
func setProgress(n int) {
	send(bar, 0x402, uintptr(n), 0)
	set(total, fmt.Sprintf("Gesamt  %d %%", n))
}
func processUpdates() {
	// Die Fensternachricht ist nur ein Wecksignal. Nie im Win32-Thread
	// auf Daten warten, auch bei verspäteten oder überzähligen Nachrichten.
	for i := 0; i < 16; i++ {
		select {
		case ev := <-updates:
			apply(ev)
		default:
			updateAbort()
			return
		}
	}
	updateAbort()
}
func start() {
	port := activePort()
	if running || port == "" {
		return
	}
	gate := &backupGate{}
	j := job{port: port, backups: backupDir(), send: post, backup: send(backups, 0xf0, 0, 0) == 1, slow: send(slow, 0xf0, 0, 0) == 1, gate: gate}
	prompt := "Weihnachtspyramide 1.4.0 auf " + port + " installieren?\r\n\r\nDie bisherige Firmware wird überschrieben. Prüfe den Anschluss. Tippe auf der bisherigen Bedienseite auf „Stopp“ und warte auf „Gestoppt“. Schalte dann die Motorversorgung aus. Lass das USB-Kabel während der Installation angeschlossen.\r\n\r\n"
	if j.backup {
		prompt += "Zuerst wird der komplette Flash-Speicher lokal gesichert. Die Sicherung kann Passwörter enthalten. Bitte vertraulich aufbewahren."
		if j.slow {
			prompt += "\r\n\r\nBei 115200 Baud dauert die Sicherung mindestens 6 Minuten."
		}
	} else {
		prompt += "Du hast die Sicherung abgewählt. Ohne vorhandene Kopie lässt sich die alte Firmware nicht wiederherstellen."
	}
	if msg(window, prompt, 0x134) != 6 {
		return
	}
	currentGate = gate
	cancelRequested = false
	interlock(true)
	set(logs, "")
	set(status, "Installationsdateien prüfen …")
	setProgress(0)
	user.NewProc("SetTimer").Call(window, timerUI, 250, 0)
	go func() {
		err := j.fromBundle(os.TempDir(), bundledFirmware, bundledTool)
		post(event{done: true, err: err, progress: -1})
	}()
}
func apply(ev event) {
	if ev.log != "" {
		appendLog(ev.log)
	}
	if ev.status != "" && !cancelRequested {
		set(status, ev.status)
	}
	if ev.progress >= 0 {
		setProgress(ev.progress)
	}
	if !ev.done {
		return
	}
	user.NewProc("KillTimer").Call(window, timerUI)
	currentGate = nil
	interlock(false)
	if ev.err != nil {
		if errors.Is(ev.err, errAborted) {
			set(status, "Sicherung abgebrochen. Die bisherige Firmware bleibt erhalten.")
			appendLog(ev.err.Error())
			return
		}
		set(status, "Installation nicht bestätigt. Hinweise im Protokoll beachten.")
		appendLog(ev.err.Error())
		msg(window, ev.err.Error(), 0x10)
		return
	}
	setProgress(100)
	set(status, "Die Firmware 1.4.0 wurde geschrieben und geprüft.")
	success := "Die Firmware für deine Weihnachtspyramide wurde geschrieben und geprüft.\r\n\r\nBeim Update von 1.3.1 bleiben die gespeicherten WLAN- und Motoreinstellungen sowie die angelernten Tasten erhalten. Lade die Seite auf dem Smartphone neu. Prüfe vor dem Einschalten der Motorversorgung, dass der Motor gestoppt ist und die Pyramide sich frei drehen kann.\r\n\r\nMotor-WLAN    http://192.168.4.1\r\nHeimnetz    http://cm-stepcontrol.local oder die bekannte IP-Adresse"
	appendLog(success)
	msg(window, success, 0x40)
}
func openFolder() {
	p := backupDir()
	if _, err := os.Stat(p); p == "" || err != nil {
		msg(window, "Es gibt noch keinen Sicherungsordner.", 0x40)
		return
	}
	cmd := exec.Command(filepath.Join(os.Getenv("SystemRoot"), "explorer.exe"), p)
	if err := cmd.Start(); err != nil {
		msg(window, "Sicherungsordner\r\n"+p, 0x40)
		return
	}
	go cmd.Wait()
}
func wndProc(h uintptr, m uint32, w, l uintptr) uintptr {
	switch m {
	case 2:
		user.NewProc("PostQuitMessage").Call(0)
		return 0
	case 0x10:
		if running {
			if currentGate != nil && currentGate.Active() && !cancelRequested {
				msg(h, "Nutze während der Sicherung die Taste „Sicherung abbrechen“. Lass das USB-Kabel angeschlossen.", 0x30)
			} else {
				msg(h, "Die Übertragung läuft noch. Bitte das USB-Kabel angeschlossen lassen.", 0x30)
			}
			return 0
		}
	case evUpdated:
		processUpdates()
		return 0
	case 0x113: // WM_TIMER
		if w == timerUI {
			processUpdates()
			return 0
		}
	case 0x111:
		switch w & 0xffff {
		case ctrAbort:
			if w>>16 == 0 {
				abortBackup()
			}
		case ctrFolder:
			if w>>16 == 0 {
				openFolder()
			}
		case ctrStart:
			if w>>16 == 0 {
				start()
			}
		case ctrRefresh:
			if !running && w>>16 == 0 {
				scan()
			}
		case ctrPorts:
			if !running && w>>16 == 1 {
				enable(goButton, activePort() != "")
				if activePort() != "" {
					set(status, "Bereit für "+activePort()+". Motorversorgung ausgeschaltet lassen.")
				}
			}
		}
		return 0
	}
	r, _, _ := procDef.Call(h, uintptr(m), w, l)
	return r
}
func main() {
	_ = os.Setenv("PYTHONIOENCODING", "utf-8")
	_ = os.Setenv("PYTHONUNBUFFERED", "1")
	runtime.LockOSThread()
	defer func() {
		if r := recover(); r != nil {
			msg(0, fmt.Sprint(r), 0x10)
		}
	}()
	user.NewProc("SetProcessDPIAware").Call()
	getdpi := user.NewProc("GetDpiForSystem")
	if getdpi.Find() == nil {
		if d, _, _ := getdpi.Call(); d > 0 {
			dpi = int(d)
		}
	}
	syscall.NewLazyDLL("comctl32.dll").NewProc("InitCommonControls").Call()
	hInstance, _, _ = kernel.NewProc("GetModuleHandleW").Call(0)
	cursor, _, _ := user.NewProc("LoadCursorW").Call(0, 32512)
	icon, _, _ := user.NewProc("LoadIconW").Call(hInstance, 1)
	cl := winClass{icon: icon, callback: syscall.NewCallback(wndProc), instance: hInstance, cursor: cursor, background: 16, name: wide("CMStepSetup")}
	if a, _, _ := user.NewProc("RegisterClassW").Call(uintptr(unsafe.Pointer(&cl))); a == 0 {
		panic("Fensterklasse nicht verfügbar.")
	}
	sw, _, _ := user.NewProc("GetSystemMetrics").Call(0)
	sh, _, _ := user.NewProc("GetSystemMetrics").Call(1)
	width, height := length(720), length(590)
	x, y := max(0, (int(sw)-int(width))/2), max(0, (int(sh)-int(height))/2)
	t := wide("Weihnachtspyramide  |  Firmware 1.4.0  |  Einzelsetup R2  |  C. Mihalik")
	window, _, _ = procCreate.Call(0, ptr(cl.name), ptr(t), 0x00ca0000, uintptr(x), uintptr(y), width, height, 0, 0, hInstance, 0)
	runtime.KeepAlive(cl)
	runtime.KeepAlive(t)
	if window == 0 {
		panic("Das Fenster konnte nicht geöffnet werden.")
	}
	regular = font("Segoe UI", 15, 400)
	bold = font("Segoe UI", 15, 600)
	heading = font("Segoe UI", 25, 600)
	mono = font("Consolas", 14, 400)
	title = label("Weihnachtspyramide 1.4.0", 24, 15, 387, 38, heading)
	label("NodeMCU V3  ·  ESP8266  ·  4 MB", 398, 26, 278, 25, bold)
	label("Auf „Gestoppt“ warten. Motorversorgung ausschalten. USB-Datenkabel anschließen.", 24, 65, 652, 25, regular)
	label("USB-Anschluss", 24, 111, 125, 24, bold)
	dropdown = child("COMBOBOX", "", ctrPorts, tab|0x200003, 153, 106, 237, 210, regular)
	refresh = child("BUTTON", "Aktualisieren", ctrRefresh, tab, 402, 104, 135, 31, regular)
	backups = child("BUTTON", "Vor dem Schreiben 4 MB sichern (empfohlen)", ctrBackup, tab|3, 24, 151, 415, 26, regular)
	send(backups, 0xf1, 1, 0)
	folderButton = child("BUTTON", "Sicherungsordner öffnen", ctrFolder, tab, 464, 148, 212, 31, regular)
	slow = child("BUTTON", "Langsamere Übertragung (115200 Baud)    ·    Sicherung dauert mindestens 6 Minuten", ctrSlow, tab|3, 24, 182, 655, 26, regular)
	label("USB angeschlossen lassen.", 24, 242, 219, 24, bold)
	abortButton = child("BUTTON", "Sicherung abbrechen", ctrAbort, tab, 248, 228, 204, 45, regular)
	enable(abortButton, false)
	goButton = child("BUTTON", "Installieren", ctrStart, tab, 464, 228, 212, 45, bold)
	status = label("Bereit", 24, 291, 656, 25, regular)
	total = label("Gesamt  0 %", 24, 317, 118, 24, regular)
	bar = child("msctls_progress32", "", 0, 1, 145, 319, 531, 18, regular)
	label("Protokoll", 24, 355, 652, 23, bold)
	logs = child("EDIT", "", 0, tab|0x200000|0x804|0x40, 24, 383, 652, 138, mono)
	send(logs, 0xc5, 250000, 0)
	scan()
	user.NewProc("ShowWindow").Call(window, 1)
	user.NewProc("UpdateWindow").Call(window)
	var m message
	for {
		a, _, _ := procNext.Call(uintptr(unsafe.Pointer(&m)), 0, 0, 0)
		if int32(a) <= 0 {
			return
		}
		if ok, _, _ := procDialog.Call(window, uintptr(unsafe.Pointer(&m))); ok == 0 {
			procTranslate.Call(uintptr(unsafe.Pointer(&m)))
			procDispatch.Call(uintptr(unsafe.Pointer(&m)))
		}
	}
}
