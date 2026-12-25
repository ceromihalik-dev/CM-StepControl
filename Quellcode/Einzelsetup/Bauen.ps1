$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    go run ./internal/bauen
    if ($LASTEXITCODE -ne 0) { throw "Go-Build fehlgeschlagen." }
} finally {
    Pop-Location
}
