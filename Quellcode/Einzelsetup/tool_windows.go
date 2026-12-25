//go:build windows

package main

import (
	"context"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"syscall"
	"unsafe"
)

var (
	toolKernel    = syscall.NewLazyDLL("kernel32.dll")
	createToolJob = toolKernel.NewProc("CreateJobObjectW")
	setToolLimits = toolKernel.NewProc("SetInformationJobObject")
	assignToolJob = toolKernel.NewProc("AssignProcessToJobObject")
	stopToolJob   = toolKernel.NewProc("TerminateJobObject")
	resumeTool    = toolKernel.NewProc("ResumeThread")
	initToolAttrs = toolKernel.NewProc("InitializeProcThreadAttributeList")
	setToolAttr   = toolKernel.NewProc("UpdateProcThreadAttribute")
	freeToolAttrs = toolKernel.NewProc("DeleteProcThreadAttributeList")
)

// JOBOBJECT_EXTENDED_LIMIT_INFORMATION für die Windows-x64-Ausgabe.
type toolLimits struct {
	UserTime, JobTime                    int64
	Flags                                uint32
	MinimumWorkingSet, MaximumWorkingSet uintptr
	ActiveLimit                          uint32
	Affinity                             uintptr
	Priority, Scheduling                 uint32
	IO                                   [6]uint64
	Memory                               [4]uintptr
}

// Nur NUL und die Ausgabepipe vererben. Die Originalhandles des Aufrufers
// bleiben unverändert. Der Prozess läuft erst nach der Zuordnung zum Job.
func startToolSuspended(tool, dir string, args []string, out *os.File) (syscall.ProcessInformation, error) {
	var pi syscall.ProcessInformation
	if !filepath.IsAbs(tool) || !filepath.IsAbs(dir) || out == nil {
		return pi, fmt.Errorf("Ungültiger Startpfad oder fehlende Ausgabe für esptool.")
	}
	app, err := syscall.UTF16PtrFromString(tool)
	if err != nil {
		return pi, err
	}
	cwd, err := syscall.UTF16PtrFromString(dir)
	if err != nil {
		return pi, err
	}
	words := []string{syscall.EscapeArg(tool)}
	for _, v := range args {
		words = append(words, syscall.EscapeArg(v))
	}
	line, err := syscall.UTF16PtrFromString(strings.Join(words, " "))
	if err != nil {
		return pi, err
	}
	null, err := os.Open(os.DevNull)
	if err != nil {
		return pi, err
	}
	defer null.Close()
	self, err := syscall.GetCurrentProcess()
	if err != nil {
		return pi, err
	}
	var inherited [2]syscall.Handle
	for i, f := range []*os.File{null, out} {
		err = syscall.DuplicateHandle(self, syscall.Handle(f.Fd()), self, &inherited[i], 0, true, syscall.DUPLICATE_SAME_ACCESS)
		runtime.KeepAlive(f)
		if err != nil {
			return pi, err
		}
		defer syscall.CloseHandle(inherited[i])
	}
	var size uintptr
	_, _, probe := initToolAttrs.Call(0, 1, 0, uintptr(unsafe.Pointer(&size)))
	if probe != syscall.ERROR_INSUFFICIENT_BUFFER || size == 0 {
		return pi, fmt.Errorf("Handleliste für esptool: %w", probe)
	}
	attrs := make([]byte, size)
	if ok, _, e := initToolAttrs.Call(uintptr(unsafe.Pointer(&attrs[0])), 1, 0, uintptr(unsafe.Pointer(&size))); ok == 0 {
		return pi, e
	}
	defer freeToolAttrs.Call(uintptr(unsafe.Pointer(&attrs[0])))
	const handleList = 0x20002
	if ok, _, e := setToolAttr.Call(uintptr(unsafe.Pointer(&attrs[0])), 0, handleList, uintptr(unsafe.Pointer(&inherited[0])), unsafe.Sizeof(inherited), 0, 0); ok == 0 {
		return pi, e
	}
	var si struct {
		syscall.StartupInfo
		Attributes *byte
	}
	si.Attributes = &attrs[0]
	si.Cb = uint32(unsafe.Sizeof(si))
	si.Flags = syscall.STARTF_USESTDHANDLES | syscall.STARTF_USESHOWWINDOW
	si.ShowWindow = syscall.SW_HIDE
	si.StdInput, si.StdOutput, si.StdErr = inherited[0], inherited[1], inherited[1]
	const suspended, noWindow, extendedInfo = 0x4, 0x08000000, 0x80000
	err = syscall.CreateProcess(app, line, nil, nil, true, suspended|noWindow|extendedInfo, nil, cwd, &si.StartupInfo, &pi)
	runtime.KeepAlive(inherited)
	runtime.KeepAlive(attrs)
	return pi, err
}

// Jede Ausführung erhält einen unbenannten Job. Damit umfasst ein Abbruch
// auch den ausgepackten PyInstaller-Prozess, der den COM-Port belegen kann.
func runTracked(ctx context.Context, tool, dir string, args []string, out *os.File) error {
	if err := ctx.Err(); err != nil {
		return err
	}
	group, _, e := createToolJob.Call(0, 0)
	if group == 0 {
		return fmt.Errorf("Prozessgruppe für esptool: %w", e)
	}
	defer syscall.CloseHandle(syscall.Handle(group))
	// Läuft eine Sicherung, endet sie auch bei unerwartetem Schließen des
	// Setups. Einen Schreibvorgang dadurch nicht zusätzlich unterbrechen.
	if len(args) > 10 && (args[10] == "read_flash" || args[10] == "flash_id") {
		const extendedLimits, killOnClose = 9, 0x2000
		limits := toolLimits{Flags: killOnClose}
		if ok, _, e := setToolLimits.Call(group, extendedLimits, uintptr(unsafe.Pointer(&limits)), unsafe.Sizeof(limits)); ok == 0 {
			return fmt.Errorf("Prozessgrenzen für esptool: %w", e)
		}
	}
	pi, err := startToolSuspended(tool, dir, args, out)
	if err != nil {
		return fmt.Errorf("esptool starten: %w", err)
	}
	defer syscall.CloseHandle(pi.Process)
	defer syscall.CloseHandle(pi.Thread)
	if ok, _, e := assignToolJob.Call(group, uintptr(pi.Process)); ok == 0 {
		// Noch kein Thread des Tools lief, es gibt keine Kindprozesse.
		syscall.TerminateProcess(pi.Process, 1)
		return fmt.Errorf("Prozessgruppe nicht zugewiesen. Übertragung nicht gestartet. %w", e)
	}
	stop := func(cause error) error {
		if ok, _, e := stopToolJob.Call(group, 1); ok == 0 {
			return fmt.Errorf("%w (Prozessgruppe konnte nicht beendet werden: %v)", cause, e)
		}
		syscall.WaitForSingleObject(pi.Process, 2000)
		return cause
	}
	if err := ctx.Err(); err != nil {
		return stop(err)
	}
	if previous, _, e := resumeTool.Call(uintptr(pi.Thread)); uint32(previous) != 1 {
		return stop(fmt.Errorf("esptool konnte nicht anlaufen: %w", e))
	}
	for {
		if err := ctx.Err(); err != nil {
			return stop(err)
		}
		result, err := syscall.WaitForSingleObject(pi.Process, 100)
		if err != nil {
			return stop(err)
		}
		if result == syscall.WAIT_TIMEOUT {
			continue
		}
		if result != syscall.WAIT_OBJECT_0 {
			return stop(fmt.Errorf("Unerwarteter Prozessstatus %d", result))
		}
		var code uint32
		if err := syscall.GetExitCodeProcess(pi.Process, &code); err != nil {
			return stop(err)
		}
		if code != 0 {
			return fmt.Errorf("esptool meldet Fehlercode %d", code)
		}
		return ctx.Err()
	}
}
