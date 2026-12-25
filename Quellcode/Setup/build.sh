#!/bin/sh
# Unter Linux im Ordner der Go-Quellen aufrufen.
set -eu
input=${1:-../../CM_StepControl.bin}
output=${2:-../../CM_Setup.exe}
digest=$(sha256sum "$input" | cut -d' ' -f1)
test "${#digest}" = 64
GOOS=windows GOARCH=amd64 CGO_ENABLED=0 go build -buildvcs=false -trimpath -ldflags "-s -w -H=windowsgui -X main.firmwareSHA=$digest" -o "$output" .
printf 'Firmware SHA-256 %s\n' "$digest"
