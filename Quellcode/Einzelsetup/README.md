# CM StepControl 1.4.0 • Einzelsetup R2

Das Einzelsetup enthält dieselbe Firmware und dasselbe Espressif-Werkzeug wie das
Ordner-Setup. Zum Ausführen unter Windows x64 genügt die Datei
`CM-StepControl-1.4.0-Setup.exe`. Sie benötigt weder Python noch Go auf dem
Zielrechner. Der USB-Seriell-Treiber für das konkrete Board muss vorhanden sein.
Das Einzelsetup ist nicht digital signiert.

## Ablauf

1. Motor stoppen, „Gestoppt“ abwarten, Motorversorgung abschalten. NodeMCU
   mit einem USB-Datenkabel verbinden. Alle seriellen Monitore schließen.
2. Programm öffnen, COM-Port wählen, Sicherung aktiviert lassen, „Installieren“
   anklicken und die angezeigte Rückfrage prüfen.
3. Das Setup prüft die eingebetteten Dateien, legt sie in einem neuen
   temporären Ordner des Benutzers ab, prüft die Kopien und startet das
   unveränderte esptool mit den gleichen Parametern wie im Ordner-Setup.
   Der Zielordner für dauerhafte Sicherungen ist davon getrennt.
4. Warten, bis der Vergleich der Firmware erfolgreich beendet ist. Ein Abbruch
   über die Oberfläche ist nur während der Sicherung möglich. USB und
   Spannungsversorgung während des Schreibens und Prüfens nicht unterbrechen.
5. Der temporäre Ordner wird nach regulärem Erfolg oder Fehler entfernt.
   Wenn Windows das Löschen blockiert, nennt das Protokoll den Ordner.
   Sicherungen unter `%LOCALAPPDATA%\CM-StepControl\Sicherungen` aufbewahren.
   Diese können WLAN-Zugangsdaten enthalten.

## Erstellen

Für den Selbstbau zuerst esptool.exe von Espressif nach der [Anleitung](../../tools/Herkunft.txt)
herunterladen, in tools ablegen und die Prüfsumme vergleichen.

Die Buildskripte im Verzeichnis `Quellcode/Einzelsetup` ausführen. Die
Projektstruktur mit `../../CM_StepControl.bin` und `../../tools/esptool.exe`
muss erhalten bleiben. Verwendet wurde Go 1.27.5. Weitere Go-Pakete werden nicht
benötigt. Die Go-Umgebung sollte auf das Betriebssystem des Build-Rechners
eingestellt sein. Der Buildhelfer setzt das Windows-Ziel für den Compiler selbst.

- Unter Windows in PowerShell `.\Bauen.ps1` ausführen.
- Unter Linux `bash build.sh` ausführen.
- Auf beiden Systemen ist der direkte Aufruf `go run ./internal/bauen` möglich.

Der Helfer erstellt eine temporäre Kopie des Projekts, bindet die Eingabedateien
über `go:embed` ein und erzeugt die Windows-Ressourcen für Icon und Manifest.
Er prüft die Werkzeugversion anhand des SHA-256-Werts, führt `go vet` für
Windows x64 aus und erzeugt die Einzeldatei im Hauptverzeichnis. Dabei wird eine
dort vorhandene Ausgabe gleichen Namens ersetzt. Der Inhalt der eingebetteten
Dateien wird anschließend mit den Eingaben verglichen.

Unter Linux prüfen `go test -count=1 ./...` und `go test -race -count=1 ./...`
die Verarbeitung mit einem simulierten seriellen Werkzeug, die Sicherung und
den Umgang mit fehlerhaften Eingaben. Die Windows-Oberfläche und USB-Hardware
werden dabei nicht ausgeführt. Die Prüfsummen ermöglichen den Vergleich der
Dateien mit dem Original. Sie stellen keinen Herkunftsnachweis dar.

Zum Quelltext und den Lizenzhinweisen von esptool siehe das mitgelieferte
Archiv `esptool-4.8.1-programmquellen.zip` und den Ordner `tools`.
