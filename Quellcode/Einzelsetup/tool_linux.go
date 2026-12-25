// Nur für die Tests unter Linux. Jede Testausführung erhält eine eigene Prozessgruppe.
package main

import (
	"context"
	"os"
	"os/exec"
	"syscall"
	"time"
)

func runTracked(ctx context.Context, tool, dir string, args []string, out *os.File) error {
	c := exec.CommandContext(ctx, tool, args...)
	c.Dir = dir
	c.Stdout = out
	c.Stderr = out
	c.SysProcAttr = &syscall.SysProcAttr{Setpgid: true}
	c.Cancel = func() error { return syscall.Kill(-c.Process.Pid, syscall.SIGKILL) }
	c.WaitDelay = 2 * time.Second
	return c.Run()
}
