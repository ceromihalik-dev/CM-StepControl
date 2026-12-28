package main

import "testing"

func TestSafetyInterlock(t *testing.T) {
	for _, port := range []string{"", "COM1", "COM14", "COM0", "COM1 --chip", "/dev/tty0"} {
		for _, running := range []bool{false, true} {
			for _, detached := range []bool{false, true} {
				for _, profile := range []driver{-1, unselected, watterott, bigtreetech, uln2003, 4} {
					want := (port == "COM1" || port == "COM14") && !running && detached && (profile == watterott || profile == bigtreetech || profile == uln2003)
					if canInstall(running, port, profile, detached) != want {
						t.Fatalf("port=%q running=%v detached=%v", port, running, detached)
					}
				}
			}
		}
	}
}
