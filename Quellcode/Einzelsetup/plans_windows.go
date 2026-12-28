package main

import (
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"syscall"
	"unsafe"
)

var plansButton uintptr
var openDocument = syscall.NewLazyDLL("shell32.dll").NewProc("ShellExecuteExW")
var plansSHA string // Vom Buildhelfer gesetzt.

// Die Browserzuordnung kann Zeit benötigen. Das Fenster verarbeitet dabei
// weiterhin alle Fortschritts- und Abbruchmeldungen des USB-Werkzeugs.
func openPlans(d driver) {
	enable(plansButton, false)
	go func() {
		path, err := preparePlans(os.Getenv("LOCALAPPDATA"), d, bundledPlans, plansSHA)
		if err != nil {
			err = fmt.Errorf("Die Anschlusspläne konnten nicht bereitgestellt werden.\r\n%w", err)
		} else if !showHTML(path) {
			err = fmt.Errorf("Bitte öffne diese Datei mit deinem Browser.\r\n%s", path)
		}
		post(event{plans: true, err: err})
	}()
}

// SHELLEXECUTEINFOW für Windows x64. Keine Parameter und kein Kommandointerpreter.
type shellExecuteInfo struct {
	size, mask                        uint32
	owner                             uintptr
	verb, file, parameters, directory *uint16
	show                              int32
	instance, idList, class, classKey uintptr
	hotKey                            uint32
	icon, process                     uintptr
}

func showHTML(path string) bool {
	runtime.LockOSThread()
	defer runtime.UnlockOSThread()
	// Nur die Systembibliothek aus dem Windows-Systemverzeichnis laden.
	var pathbuf [32768]uint16
	n, _, _ := kernel.NewProc("GetSystemDirectoryW").Call(uintptr(unsafe.Pointer(&pathbuf[0])), uintptr(len(pathbuf)))
	if n == 0 || n >= uintptr(len(pathbuf)) || openDocument.Find() != nil {
		return false
	}
	ole, err := syscall.LoadDLL(filepath.Join(syscall.UTF16ToString(pathbuf[:n]), "ole32.dll"))
	if err != nil {
		return false
	}
	defer ole.Release()
	initCOM, err := ole.FindProc("CoInitializeEx")
	if err != nil {
		return false
	}
	endCOM, err := ole.FindProc("CoUninitialize")
	if err != nil {
		return false
	}
	hr, _, _ := initCOM.Call(0, 0x2|0x4) // STA, kein altes OLE-DDE
	if int32(hr) < 0 {
		return false
	}
	defer endCOM.Call()
	// SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI. Die Übergabe abwarten, ohne in
	// diesem Worker eine eigene GUI-Nachrichtenschleife zu benötigen.
	info := shellExecuteInfo{mask: 0x100 | 0x400, verb: wide("open"), file: wide(path), show: 1}
	info.size = uint32(unsafe.Sizeof(info))
	ok, _, _ := openDocument.Call(uintptr(unsafe.Pointer(&info)))
	runtime.KeepAlive(info)
	return ok != 0
}
