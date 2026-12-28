package main

import _ "embed"

// Diese Dateien kommen ausschließlich aus der temporären Buildkopie.
//
//go:embed assets/CM_StepControl.bin
var bundledFirmware []byte

//go:embed assets/esptool.exe
var bundledTool []byte

//go:embed assets/Anschlussplaene.html
var bundledPlans []byte
