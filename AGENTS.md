# CM StepControl veröffentlichen

Bei jeder neuen Softwareversion zusätzlich zur CMU und zum Windows-Setup
ein vollständiges, geprüftes ZIP bereitstellen. Der Dateiname lautet
`CM-StepControl-<Version>-Komplettpaket.zip`. Das Archiv enthält genau
einen gleichnamigen Versionsordner ohne den Zusatz „-Komplettpaket“.

- Nur die aktuelle Softwarefassung einschließlich BIN, CMU, Setup, Vorschau,
  Anschlussplänen, Kurzanleitung, Quellcode, Tests, Lizenztexten, esptool
  und dessen Quellarchiv, Prüfbericht und internen Prüfsummen einpacken.
  Keine Geräteabbilder, persönlichen Daten oder früheren Pakete aufnehmen.
- Vor der Freigabe `python3 -B Quellcode/check_package.py` ausführen.
  ZIP im Hauptverzeichnis mit dem Downloadlink oben in README.md und
  der Prüfsumme in SHA256.txt gemeinsam mit den übrigen Versionsdateien
  und updates/latest.json auf main veröffentlichen. Das Web-Update
  verwendet weiterhin die CMU. Bereits veröffentlichte Archive behalten.
- Nach dem Hochladen den Git-Blob des ZIP, die Versionsdatei und die
  SHA-256-Werte prüfen. Im Ergebnis das Komplettpaket direkt verlinken.
