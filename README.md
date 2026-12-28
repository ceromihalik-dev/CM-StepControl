# CM StepControl · Weihnachtspyramide

**Version 1.10.0** für NodeMCU V3 mit ESP8266 und 4 MB Flash. Die Weboberfläche steuert Motor, Licht und Wochenpläne. Neu sind interaktive Anschlusspläne für alle drei Motortreiber, die Stromversorgung und das Licht. Die Pläne sind im ESP und im Windows-Setup gespeichert.

[Windows-Setup für x64 herunterladen](https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/CM-StepControl-1.10.0-Setup.exe) · [Firmware-Update als CMU](https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/CM-StepControl-1.10.0.cmu) · [Kurzanleitung als PDF](CM-StepControl-1.10.0-Kurzanleitung.pdf) · [Gesamtes Projekt als ZIP](https://github.com/ceromihalik-dev/CM-StepControl/archive/refs/heads/main.zip)

## Anschlusspläne öffnen

Unter **Einstellungen → Anschlusspläne** öffnet sich bei stehendem Motor der Plan zum gewählten Treiber. Tippe auf eine Leitung, um beide Enden hervorzuheben. Mit dem Druckersymbol druckst du den angezeigten Plan oder speicherst ihn als PDF. Die Profilauswahl im Plan ändert keine Geräteeinstellungen. Ohne Vorauswahl wird der ULN2003 als Beispiel angezeigt. Bei Motorstart oder Verbindungsverlust schließt sich der Dialog.

Im Windows-Setup öffnet **Anschlusspläne** neben der Treiberauswahl die lokale Ansicht im Standardbrowser. Dafür brauchst du weder einen ESP noch Internet. Die Zeichnungen zeigen die Funktionen der Anschlüsse. Richte dich beim Verdrahten nach dem Aufdruck am Modul.

[Alle fünf Pläne als PDF](CM-StepControl-1.10.0-Anschlussplaene.pdf) · [Interaktive Pläne als HTML herunterladen](https://github.com/ceromihalik-dev/CM-StepControl/raw/refs/heads/main/Anschlussplaene.html)

![Beispiel für ULN2003, Motor und Versorgung](Ansichten/Anschlussplan-ULN2003.png)

<p>
  <img src="Ansichten/Motor-ULN2003.png" alt="Drehzahl und Winkel für den 28BYJ-48" width="31%" align="top">
  <img src="Ansichten/Einstellungen-ULN2003.png" alt="Treiberprofil und Status-LED" width="31%" align="top">
  <img src="Ansichten/Update-Aktuell.png" alt="GitHub-Suche im Reiter WLAN" width="31%" align="top">
</p>

## Von einer älteren Version auf 1.10.0 wechseln

Mit **1.9.0** kannst du bereits über **WLAN → Firmware-Update → Auf GitHub nach Updates suchen** die neue Version laden und prüfen. Speichere die CMU-Datei vor dem Wechsel ins Geräte-WLAN. Bei einer älteren Firmware mit Web-Updater lade die **CMU-Datei** über den Link oben herunter. Für einen neuen ESP oder eine Firmware ohne Web-Updater verwendest du das **Windows-Setup**. Ein Installationsweg genügt.

### Anlage vorbereiten

1. Motor stoppen, beide Zeitpläne und den automatischen Wiederanlauf deaktivieren und speichern.
2. Alle Versorgungen einschließlich USB trennen. Beim unveränderten ULN2003 mit IR-Sender ohne PCA9685 den weißen Motorstecker abziehen. Bei einem TMC2209 oder Treiberwechsel alle Module vom NodeMCU trennen.
3. Nur den NodeMCU per USB mit Strom versorgen. Während der Übertragung, Prüfung und des Neustarts die Stromversorgung angeschlossen lassen.

### CMU über das Geräte-WLAN installieren

1. Am laufenden NodeMCU **FLASH etwa 3 Sekunden** drücken und loslassen. **12 Sekunden lösen einen Werksreset aus.**
2. Innerhalb von 5 Minuten mit dem geschützten Geräte-WLAN verbinden. [http://192.168.4.1/](http://192.168.4.1/) aufrufen und **WLAN → Firmware-Update** öffnen.
3. Die gespeicherte Datei `CM-StepControl-1.10.0.cmu` auswählen und die Installation bestätigen. Nach dem Neustart die Seite neu laden und Version sowie Treiberprofil prüfen. Ältere Stände ohne Treiberauswahl erfordern die Bestätigung unter **Einstellungen**.

### Windows-Setup über USB

Das eigenständige Setup enthält Firmware und esptool. Mit einem USB-Datenkabel verbinden, COM-Port und Treiberprofil wählen und die vollständige Sicherung aktiviert lassen. Andere Programme am COM-Port schließen. Die EXE ist unsigniert. Die Sicherung `Flash.bin` kann Kennwörter enthalten und gehört an einen privaten Ort.

Nach jedem Installationsweg vor dem Wiederanschließen der Module USB und alle Netzteile trennen. Anschließend den Antrieb mit freier Welle bei kleiner Drehzahl testen. Stopp und IR-Licht prüfen, bevor die Zeitpläne wieder aktiv werden.

## Weitere Updates ab 1.9.0

- **Am Handy oder PC** unter **WLAN → Firmware-Update → Auf GitHub nach Updates suchen**. Bei einer neueren Version **Update laden und prüfen** wählen. Hat das Geräte-WLAN kein Internet, zuerst über das Heimnetz suchen und die CMU-Datei vor dem WLAN-Wechsel speichern. Die Installation erfolgt im geschützten Geräte-WLAN nach Freigabe mit FLASH. Die lokale Dateiauswahl bleibt auch ohne GitHub nutzbar.
- **Unter Windows** sucht **GitHub-Update prüfen** nach einer neueren Version des geöffneten Setups. Dazu muss kein ESP angeschlossen sein. Den Download bestätigen und die neue EXE bei Bedarf selbst starten.

Nur die manuell ausgelöste Suche und der Download rufen GitHub auf. Der Browser und das Setup vergleichen Versionsnummer, Zielgerät, Dateinamen, Länge und SHA-256 mit [updates/latest.json](updates/latest.json). Der Browser prüft zusätzlich den CMU-Inhalt. Die Prüfsummen stammen aus demselben Repository und sind keine unabhängige Signatur. Herkunft und lokales Netzwerk müssen vertrauenswürdig sein. Es gibt keine automatische Installation.

## Zugang und Anschlüsse

Ab Werk heißt das Geräte-WLAN **CM-StepControl**. Das Startpasswort lautet **12345678**, der Benutzer bei einer Browserabfrage **admin**. Das öffentliche Startpasswort unter **WLAN** gleich ändern. Ein eigenes gespeichertes Gerätepasswort bleibt bei einem Update erhalten.

| Anschluss am NodeMCU | ULN2003 mit 28BYJ-48 (5 V) | Watterott TMC2209 V2 oder BIGTREETECH TMC2209 V1.3 |
|---|---|---|
| D1 / D2 | IN1 / IN2 | STEP / DIR |
| D5 | IN3 | EN |
| D6 | IN4 | SDA für optionales PCA9685 |
| D7 | frei | SCL für optionales PCA9685 |
| D0 | frei lassen | /OE für optionales PCA9685 |
| D4 | blaue Status-LED | blaue Status-LED |
| D8 | IR-Sender | IR-Sender |

Die grüne Platine mit IN1 bis IN4 und fünfpoligem Motorstecker passt zum **ULN2003**. Vor dem Anschluss den Motoraufdruck und die Versorgungsspannung prüfen. D6 ist für IN4 reserviert. Bei diesem Aufbau mit IR-Sender bleibt D7 frei. Unter **Einstellungen** lässt sich die blaue Status-LED abschalten oder zwischen 1 und 100 % dimmen.

Die beiden TMC2209-Profile verwenden STEP/DIR mit 1/16-Mikroschritten. Vor einem Treiberwechsel die [Hinweise zur Verdrahtung](Aenderungen.txt) lesen. Das bisherige IR-Lernen an D7 entfällt. Gespeicherte Codes, manuelle Eingabe und 44 IR-Tasten bleiben verfügbar. Der IR-Controller meldet den tatsächlichen Lichtzustand nicht zurück. Auch die Motorbewegung wird nicht gemessen. Die FLASH-Taste ersetzt keine Sicherheitsabschaltung.

## Vorschau und Entwicklung

Zum Ausprobieren das Projekt entpacken und [Vorschau.html](Vorschau.html) lokal im Browser öffnen. Die Simulation steuert kein Gerät und ruft GitHub nicht auf.

- [Änderungen](Aenderungen.txt), [Startanleitung](00-Start.txt), [Firmware](Quellcode/CM_StepControl/), [Windows-Setup](Quellcode/Einzelsetup/) und [Bauanleitung](Quellcode/Bauen.txt)
- [Prüfbericht](Pruefbericht.txt), [Setup-Tests](Quellcode/Einzelsetup-Test.txt), [Protokolle](Quellcode/Pruefprotokolle/), [SHA-256](SHA256.txt) und [esptool für den Selbstbau](tools/Herkunft.txt)
- [Mechanik](Mechanik/) mit Halter und Riemenscheiben für den 28BYJ-48

**Historischer Stand** · Die Unterlagen unter `Dokumentation/`, das frühere `CM_Setup.exe`, `Quellcode/Setup/`, die alten Demo-Skripte, Tests im LOG-Format und die Dateien mit 1.4.0 im Namen gehören zur [Version 1.4.0](https://github.com/ceromihalik-dev/CM-StepControl/tree/e6b4c094f0aeac5596f9565d98152e0efa545a45). Die Pakete mit 1.9.0 gehören zur [Vorgängerversion](https://github.com/ceromihalik-dev/CM-StepControl/tree/dbd8741e0bc55a39ac1b444335193400672cb2e8). Verwende für 1.10.0 die Downloads und Anschlussbelegung oben.

Projekt und Software © 2026 C. Mihalik. Für Bestandteile Dritter gelten die jeweiligen Lizenztexte und Herkunftshinweise in [Quellcode](Quellcode/) und [tools](tools/).
