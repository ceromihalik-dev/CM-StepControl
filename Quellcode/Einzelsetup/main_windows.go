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
	user                                                                                    = syscall.NewLazyDLL("user32.dll")
	kernel                                                                                  = syscall.NewLazyDLL("kernel32.dll")
	gdi                                                                                     = syscall.NewLazyDLL("gdi32.dll")
	procCreate                                                                              = user.NewProc("CreateWindowExW")
	procSend                                                                                = user.NewProc("SendMessageW")
	procSet                                                                                 = user.NewProc("SetWindowTextW")
	procEnable                                                                              = user.NewProc("EnableWindow")
	procMsg                                                                                 = user.NewProc("MessageBoxW")
	procPost                                                                                = user.NewProc("PostMessageW")
	procDef                                                                                 = user.NewProc("DefWindowProcW")
	procNext                                                                                = user.NewProc("GetMessageW")
	procDialog                                                                              = user.NewProc("IsDialogMessageW")
	procTranslate                                                                           = user.NewProc("TranslateMessage")
	procDispatch                                                                            = user.NewProc("DispatchMessageW")
	procQuery                                                                               = kernel.NewProc("QueryDosDeviceW")
	hInstance, window, title, dropdown, refresh, goButton, backups, slow                    uintptr
	status, bar, total, logs, folderButton, abortButton, detached, profileList, profileHint uintptr
	regular, heading, bold, mono                                                            uintptr
	dpi                                                                                     = 96
	ports                                                                                   []string
	running                                                                                 bool
	updates                                                                                 = make(chan event, 256)
	currentGate                                                                             *backupGate
	cancelRequested                                                                         bool
	resetButton                                                                             uintptr
	resetActive                                                                             bool
)

const (
	evUpdated   = 0x8001
	ctrPorts    = 100
	ctrRefresh  = 101
	ctrBackup   = 102
	ctrSlow     = 103
	ctrStart    = 104
	ctrFolder   = 105
	ctrAbort    = 106
	ctrDetached = 108
	ctrProfile  = 109
	ctrUpdate   = 110
	ctrPlans    = 111
	ctrReset    = 112
	timerUI     = 107
	tab         = 0x10000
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
	a, b := wide(s), wide("Weihnachtspyramide "+setupVersion+"  |  TMC2209 / ULN2003")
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
	send(profileList, 0x14e, 0, 0)
	send(dropdown, 0x14b, 0, 0)
	send(detached, 0xf1, 0, 0)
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
	refreshStart()
	if len(ports) == 0 {
		set(status, "USB-Datenkabel und Treiber prüfen, dann „COM-Ports neu suchen“ wählen.")
	} else {
		set(status, "Zuerst den COM-Port des NodeMCU auswählen.")
	}
}
func activePort() string {
	idx := int(send(dropdown, 0x147, 0, 0))
	if idx < 1 || idx > len(ports) {
		return ""
	}
	return ports[idx-1]
}
func activeProfile() driver {
	return driver(send(profileList, 0x147, 0, 0)) // CB_GETCURSEL
}
func interlock(v bool) {
	running = v
	for _, h := range []uintptr{refresh, slow, dropdown, backups, detached, profileList, checkButton} {
		enable(h, !v)
	}
	if v {
		send(detached, 0xf1, 0, 0)
	}
	refreshStart()
	updateAbort()
}
func post(ev event) { updates <- ev; procPost.Call(window, evUpdated, 0, 0) }
func updateAbort() {
	enable(abortButton, running && !cancelRequested && (onlineCancel != nil || currentGate.Active()))
}
func abortBackup() {
	// Nur der Worker kennt die exakte Grenze zwischen Lesen und Schreiben.
	// Ein verspäteter Klick darf niemals einen Schreibvorgang unterbrechen.
	if running && !cancelRequested && currentGate != nil && currentGate.Abort() {
		cancelRequested = true
		set(status, "Auslesen wird beendet. Bitte das USB-Kabel angeschlossen lassen.")
		appendLog("Abbruch des Lesevorgangs angefordert.")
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
func refreshStart() {
	if resetActive {
		set(profileHint, "Der Werksreset ignoriert die Profilauswahl. Alle Module einschließlich ULN2003 getrennt und nur das USB-Kabel angeschlossen lassen.")
		set(detached, "Installation während des Werksresets gesperrt")
	} else {
		set(profileHint, activeProfile().shortHint())
		set(detached, "Installation   ·   "+activeProfile().confirmation())
	}
	ok := canInstall(running, activePort(), activeProfile(), send(detached, 0xf0, 0, 0) == 1)
	enable(goButton, ok)
	enable(resetButton, canReset(running, activePort()))
	if !running && activePort() != "" {
		if !activeProfile().valid() {
			set(status, "Profil zur Installation wählen oder „Werkseinstellungen“ ohne Profil öffnen.")
		} else if ok {
			set(status, "Bereit für "+activePort()+"  ·  "+activeProfile().String())
		} else {
			set(status, "Bitte die Hinweise zum Profil prüfen und die Verkabelung bestätigen.")
		}
	}
}
func start() {
	port := activePort()
	if !canInstall(running, port, activeProfile(), send(detached, 0xf0, 0, 0) == 1) {
		return
	}
	j := job{port: port, profile: activeProfile(), backup: send(backups, 0xf0, 0, 0) == 1, slow: send(slow, 0xf0, 0, 0) == 1}
	prompt := "CM StepControl " + setupVersion + " auf " + port + " installieren?\r\n" + j.profile.String() + "\r\n\r\nDie bisherige Firmware wird überschrieben. Dein Treiber wird nicht automatisch erkannt. Prüfe den Aufdruck auf deinem Modul.\r\n\r\nNur den ESP per USB versorgen. " + j.profile.beforeUSB() + " USB bis zum Abschluss der Prüfung angeschlossen lassen.\r\n\r\nErst nach der Installation und nur spannungsfrei verdrahten. " + j.profile.wiring() + " D4 bleibt frei. Den IR-Empfänger nicht wieder an D7 anschließen.\r\n\r\n"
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
	beginUSB(j)
}
func startReset() {
	if !canReset(running, activePort()) {
		return
	}
	j, ok := resetRequest(running, activePort(), send(backups, 0xf0, 0, 0) == 1, send(slow, 0xf0, 0, 0) == 1, func(question string) bool {
		// MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2. Nur ein ausdrückliches Ja gilt.
		return msg(window, question, 0x134) == 6
	})
	if !ok {
		send(detached, 0xf1, 0, 0)
		refreshStart()
		set(status, "Werksreset abgebrochen. Das Gerät wurde nicht verändert.")
		return
	}
	beginUSB(j)
}
func beginUSB(j job) {
	if running || j.port != activePort() {
		return
	}
	j.backups, j.send, j.gate = backupDir(), post, &backupGate{}
	currentGate = j.gate
	resetActive = j.reset
	cancelRequested = false
	interlock(true)
	set(logs, "")
	if j.reset {
		set(abortButton, "Auslesen abbrechen")
		set(status, "Werksreset vorbereiten. USB verbunden lassen …")
		appendLog("Werkseinstellungen  ·  " + j.port + "  ·  Firmware bleibt erhalten")
	} else {
		set(status, "Installationsdateien prüfen …")
	}
	setProgress(0)
	user.NewProc("SetTimer").Call(window, timerUI, 250, 0)
	go func() {
		err := j.fromBundle(os.TempDir(), bundledFirmware, bundledTool)
		post(event{done: true, err: err, progress: -1})
	}()
}
func apply(ev event) {
	if ev.plans {
		enable(plansButton, true)
		if ev.err != nil {
			appendLog(ev.err.Error())
			if !running {
				msg(window, ev.err.Error(), 0x30)
			}
		}
		return
	}
	if ev.online != nil {
		finishOnline(*ev.online)
		return
	}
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
	wasReset := resetActive
	resetActive, cancelRequested = false, false
	set(abortButton, "Sicherung abbrechen")
	if wasReset && ev.err == nil {
		send(profileList, 0x14e, 0, 0)
	}
	interlock(false)
	if ev.err != nil {
		if errors.Is(ev.err, errAborted) {
			if wasReset {
				set(status, "Werksreset abgebrochen. Keine Einstellungen gelöscht.")
			} else {
				set(status, "Sicherung abgebrochen. Die bisherige Firmware bleibt erhalten.")
			}
			appendLog(ev.err.Error())
			return
		}
		if wasReset {
			set(status, "Werksreset nicht bestätigt. Hinweise im Protokoll beachten.")
		} else {
			set(status, "Installation nicht bestätigt. Hinweise im Protokoll beachten.")
		}
		appendLog(ev.err.Error())
		msg(window, ev.err.Error(), 0x10)
		return
	}
	setProgress(100)
	if wasReset {
		set(status, "Werkseinstellungen wiederhergestellt und geprüft. Firmware unverändert.")
		success := "Der Werksreset ist abgeschlossen. Die Firmware bleibt installiert.\r\n\r\n" +
			"Verbinde dich mit dem WLAN CM-StepControl.\r\nPasswort    12345678\r\nWeboberfläche    http://192.168.4.1\r\nBenutzer bei Nachfrage    admin\r\n\r\n" +
			"Ändere das Passwort unter „WLAN“. Wähle unter „Einstellungen“ das passende Treiberprofil und speichere es. Bis dahin bleibt der Motor gesperrt.\r\n\r\n" +
			"Vor dem Verdrahten USB und alle Netzteile trennen."
		appendLog(success)
		msg(window, success, 0x40)
		return
	}
	set(status, "Firmware "+setupVersion+" und Treiberprofil wurden geschrieben und geprüft.")
	success := "CM StepControl " + setupVersion + "  ·  " + activeProfile().String() + "\r\n\r\nLade die Bedienseite neu und prüfe das Profil in den Einstellungen. Lass den Motor für die Prüfung getrennt. Schalte Zeitpläne und automatischen Wiederanlauf aus.\r\n\r\nTrenne USB und alle Netzteile vor dem Verdrahten. " + activeProfile().wiring() + " D4 bleibt frei. Den IR-Empfänger abgeklemmt lassen. Teste den Motor zuerst ohne Riemen.\r\n\r\nGeräte-WLAN    http://192.168.4.1\r\nHeimnetz    http://cm-stepcontrol.local oder die bekannte IP-Adresse"
	appendLog(success)
	msg(window, success+"\r\n\r\nWerkseinstellung    CM-StepControl    ·    12345678    ·    Benutzer admin bei Abfrage\r\nEin gespeichertes Passwort bleibt gültig. Ändere das Standardpasswort nach der Einrichtung.", 0x40)
}
func openFolder() {
	p := backupDir()
	if _, err := os.Stat(p); p == "" || err != nil {
		msg(window, "Es gibt noch keinen Sicherungsordner.", 0x40)
		return
	}
	showDirectory(p)
}
func showDirectory(p string) {
	cmd := exec.Command(filepath.Join(os.Getenv("SystemRoot"), "explorer.exe"), p)
	if err := cmd.Start(); err != nil {
		msg(window, "Ordner\r\n"+p, 0x40)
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
		if onlineCancel != nil {
			cancelOnline()
			return 0
		}
		if running {
			if currentGate != nil && currentGate.Active() && !cancelRequested {
				if resetActive {
					msg(h, "Zum Abbrechen auf „Auslesen abbrechen“ klicken. USB angeschlossen lassen.", 0x30)
				} else {
					msg(h, "Nutze während der Sicherung die Taste „Sicherung abbrechen“. Lass das USB-Kabel angeschlossen.", 0x30)
				}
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
		case ctrPlans:
			if w>>16 == 0 {
				openPlans(activeProfile())
			}
		case ctrUpdate:
			if w>>16 == 0 && !running {
				startOnline(nil)
			}
		case ctrAbort:
			if w>>16 == 0 {
				if onlineCancel != nil {
					cancelOnline()
				} else {
					abortBackup()
				}
			}
		case ctrFolder:
			if w>>16 == 0 {
				openFolder()
			}
		case ctrStart:
			if w>>16 == 0 {
				start()
			}
		case ctrReset:
			if w>>16 == 0 && l == resetButton {
				startReset()
			}
		case ctrRefresh:
			if !running && w>>16 == 0 {
				scan()
			}
		case ctrDetached:
			if !running && w>>16 == 0 {
				refreshStart()
			}
		case ctrPorts, ctrProfile:
			if !running && w>>16 == 1 {
				send(detached, 0xf1, 0, 0)
				refreshStart()
				if activePort() == "" {
					set(status, "Zuerst den COM-Port des NodeMCU auswählen.")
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
	t := wide("Weihnachtspyramide  |  ESP8266 4 MB  |  TMC2209 / ULN2003  |  C. Mihalik")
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
	title = label("Weihnachtspyramide "+setupVersion, 24, 15, 387, 38, heading)
	checkButton = child("BUTTON", "GitHub-Update prüfen", ctrUpdate, tab, 464, 15, 212, 32, regular)
	label("Vor dem Umstecken USB und Netzteile trennen. Beim Übertragen USB nicht abziehen.", 24, 53, 660, 22, bold)
	label("USB-Anschluss", 24, 94, 125, 24, bold)
	dropdown = child("COMBOBOX", "", ctrPorts, tab|0x200003, 154, 90, 298, 210, regular)
	refresh = child("BUTTON", "COM-Ports neu suchen", ctrRefresh, tab, 464, 87, 212, 31, regular)
	label("Treiberprofil", 24, 132, 125, 24, bold)
	profileList = child("COMBOBOX", "", ctrProfile, tab|0x200003, 154, 128, 330, 140, regular)
	plansButton = child("BUTTON", "Anschlusspläne", ctrPlans, tab, 496, 125, 180, 31, regular)
	for _, d := range []driver{unselected, watterott, bigtreetech, uln2003} {
		p := wide(d.String())
		idx := send(profileList, 0x143, 0, ptr(p))
		runtime.KeepAlive(p)
		if int(idx) != int(d) {
			panic("Treiberprofile konnten nicht geladen werden.")
		}
	}
	send(profileList, 0x14e, 0, 0)
	profileHint = label(unselected.shortHint(), 24, 161, 660, 41, regular)
	detached = child("BUTTON", unselected.confirmation(), ctrDetached, tab|3, 24, 204, 660, 25, regular)
	backups = child("BUTTON", "Vor Installation oder Reset 4 MB sichern (empfohlen)", ctrBackup, tab|3, 24, 233, 415, 26, regular)
	send(backups, 0xf1, 1, 0)
	folderButton = child("BUTTON", "Sicherungsordner öffnen", ctrFolder, tab, 464, 230, 212, 31, regular)
	slow = child("BUTTON", "Langsamere Übertragung (115200 Baud)    ·    mindestens 6 Minuten für die Sicherung", ctrSlow, tab|3, 24, 262, 660, 26, regular)
	resetButton = child("BUTTON", "Werkseinstellungen", ctrReset, tab, 24, 297, 212, 41, regular)
	abortButton = child("BUTTON", "Sicherung abbrechen", ctrAbort, tab, 248, 297, 204, 41, regular)
	enable(abortButton, false)
	goButton = child("BUTTON", "Installieren", ctrStart, tab, 464, 297, 212, 41, bold)
	status = label("Bereit", 24, 346, 656, 25, regular)
	total = label("Gesamt  0 %", 24, 371, 118, 24, regular)
	bar = child("msctls_progress32", "", 0, 1, 145, 373, 531, 18, regular)
	label("Protokoll", 24, 405, 652, 22, bold)
	logs = child("EDIT", "", 0, tab|0x200000|0x804|0x40, 24, 431, 652, 95, mono)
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
