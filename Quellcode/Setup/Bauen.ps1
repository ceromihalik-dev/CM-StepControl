# PowerShell mit installierter Go-Toolchain. Quellordner und Firmwarepfad bei Bedarf anpassen.
param([string]$Firmware = "..\..\CM_StepControl.bin", [string]$Ausgabe = "..\..\CM_Setup.exe")
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $Hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $Firmware).Hash.ToLowerInvariant()
    $env:GOOS = 'windows'
    $env:GOARCH = 'amd64'
    $env:CGO_ENABLED = '0'
    go build -buildvcs=false -trimpath -ldflags "-s -w -H=windowsgui -X main.firmwareSHA=$Hash" -o $Ausgabe .
    if ($LASTEXITCODE -ne 0) { throw "Go-Build fehlgeschlagen." }
    Write-Output "Firmware SHA-256 $Hash"
} finally {
    Pop-Location
}
