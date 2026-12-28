# CM StepControl 1.10.4 für Windows x64

Das portable Programm `CM-StepControl-1.10.4-Setup.exe` überträgt die Firmware und das gewählte Treiberprofil auf den NodeMCU V3 mit ESP8266 und 4 MB Flash. Es enthält esptool 4.8.1. Du brauchst ein USB-Datenkabel und den passenden USB-Seriell-Treiber für die Platine. Die EXE ist unsigniert.

## Werkseinstellungen per USB

1. Motor stoppen. Erst das Netzteil und USB abziehen, dann alle Module und Signalleitungen trennen. Nur den NodeMCU per USB-Datenkabel mit dem PC verbinden.
2. Im Setup 1.10.4 den COM-Port wählen. Für den Reset ist keine Profilwahl erforderlich. Die voreingestellte vollständige Sicherung kann WLAN-Kennwörter enthalten. Bewahre sie vertraulich auf.
3. **Werkseinstellungen** anklicken. Die beiden Rückfragen prüfen und bestätigen. Das Kabel bis zum Ende der Prüfung stecken lassen.

Die installierte Firmware bleibt erhalten. Der Installer unterstützt die unveränderten CM-StepControl-Versionen 1.8.0, 1.9.0, 1.10.0, 1.10.1, 1.10.2, 1.10.3 und 1.10.4 auf dem ESP8266 mit 4 MB Flash. Bei einer unbekannten Firmware oder fehlgeschlagener Sicherung bricht er vor dem Löschvorgang ab. Der Reset löscht die gespeicherten StepControl-Einstellungen einschließlich WLAN, Gerätekennwort, Profil, Übersetzung, Zeitplänen und eigenen IR-Codes. Für eine sichere Datenvernichtung vor der Weitergabe ist er ungeeignet.

Nach dem Neustart mit **CM-StepControl** verbinden. Kennwort **12345678**, bei Abfrage Benutzer **admin**. Unter [192.168.4.1](http://192.168.4.1/) das Passwort ändern und das Treiberprofil erneut bestätigen. Bis dahin bleibt der Motor gesperrt.

Alternativ den abgetrennten NodeMCU nur per USB starten, warten, bis die Steuerung läuft, dann **FLASH etwa 13 Sekunden** halten und loslassen. Dabei wird keine Sicherung angelegt. Etwa drei Sekunden öffnen lediglich den Wartungszugang. Für ein normales Update ist kein Werksreset erforderlich.

## Anschlusspläne offline ansehen

1. Im Feld „Treiberprofil“ den Treiber wählen und daneben auf **Anschlusspläne** klicken. Ohne Auswahl erscheint zuerst das Beispiel ULN2003. Im Browser kannst du alle drei Pläne vergleichen, ohne dadurch ein Treiberprofil für die Installation festzulegen.
2. Die Pläne öffnen sich im Standardprogramm für HTML-Dateien, gewöhnlich im Browser. Du brauchst weder Internet noch einen angeschlossenen NodeMCU. Das Öffnen startet keine Installation und ändert die Einstellungen des Geräts nicht.
3. Vor dem Verdrahten alle Netzteile und USB trennen. Während einer laufenden Installation die Pläne nur ansehen und die Verkabelung unverändert lassen.

Das Einzelsetup enthält die vollständige HTML-Seite. Beim Öffnen prüft es deren SHA-256 und legt sie in `%LOCALAPPDATA%\CM-StepControl\Anschlussplaene\1.10.4` ab. Der Dateiname bestimmt das vorausgewählte Profil. Wenn Windows das Dokument nicht öffnen kann, steht der Pfad im Protokoll. Ziehe die HTML-Datei dann in deinen Browser.

## In Windows nach Updates suchen

1. Oben rechts auf „GitHub-Update prüfen“ klicken. Die Suche funktioniert ohne angeschlossenen NodeMCU. Sie vergleicht die Version des geöffneten Setups mit der veröffentlichten Version. Der ESP wird dabei weder ausgelesen noch beschrieben.
2. Ist eine neuere stabile Version verfügbar, zeigt das Setup Versionshinweise, Dateinamen und Größe. Erst mit „Ja“ lädst du die neue Windows-Datei herunter. Mit „Abbrechen“ kannst du die Suche oder den Transfer stoppen. Bei einem Fehler bleibt die USB-Installation mit dem vorhandenen Setup möglich.
3. Das Setup vergleicht Größe und SHA-256 der gespeicherten Datei mit dem Manifest und prüft das Windows-x64-Format. Nach erfolgreicher Prüfung kannst du den Zielordner im Explorer öffnen. Die bisherige Datei bleibt erhalten. Der genaue Pfad steht im Protokoll und liegt unter `%LOCALAPPDATA%\CM-StepControl\Updates`.
4. Das alte Programm schließen und das neue Setup selbst starten. Erst die bestätigte USB-Installation überträgt die neue Firmware. Während einer Sicherung oder Installation ist die Updatefunktion gesperrt.

Das Programm ruft nur auf Wunsch die [Versionsdatei auf GitHub](https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/updates/latest.json) und das bestätigte Setup aus dem gleichen Repository ab. Die Prüfung verwendet HTTPS ohne Weiterleitungen. Die Suche endet nach spätestens 20 Sekunden, der Download nach drei Minuten. Das Setup sendet keine Daten aus dem Flash, keine Zugangsdaten und keine COM-Port-Liste an GitHub.

Die Prüfsumme erkennt Übertragungsfehler. Sie ist keine digitale Signatur. Versionsdatei und Paket stammen aus demselben Repository. Windows erhält die Herkunftsmarkierung für Internetdateien. Dafür muss der lokale Benutzerordner alternative Datenströme unterstützen, zum Beispiel auf NTFS.

### Vorgaben für die Veröffentlichung

* Schema 1 und Zielkennung `CM-StepControl-ESP8266-4M-D7`. Das UTF-8-Dokument darf bis zu 16 KiB groß sein. Für `notes` sind bis zu 500 Zeichen einfacher Text vorgesehen.
* Die Version hat drei Zahlen mit jeweils höchstens acht Stellen, ohne führende Nullen. Vorabversionen, Zusatztexte und ältere Versionen werden nicht zum Download angeboten.
* Die beiden Artefakte liegen auf dem Branch `main` im Hauptverzeichnis von `ceromihalik-dev/CM-StepControl`. Für die Versionsangabe `X.Y.Z` heißen sie `CM-StepControl-X.Y.Z.cmu` und `CM-StepControl-X.Y.Z-Setup.exe`. Die Obergrenzen liegen bei 1 MiB plus 48 Byte und 32 MiB. Beide Einträge enthalten `file`, `size` in Byte und `sha256` als 64 kleingeschriebene Hexadezimalzeichen. Das Windows-Setup lädt nur die EXE.
* Erst die fertigen Dateien, dann die zugehörigen Metadaten unter `updates/latest.json` bereitstellen. Bereits veröffentlichte Versionen unverändert lassen.

## Installation über USB

1. Motor stoppen und Stillstand abwarten. Zeitpläne und automatischen Wiederanlauf deaktivieren. Vor jedem Umstecken alle Netzteile und USB trennen. Für die Aktualisierung von 1.4.0 auf 1.10.4 empfehlen wir USB.
2. Die Verdrahtung für die Installation vorbereiten.
   * **Unveränderter ULN2003 ohne PCA9685**. Motorstecker vom ULN2003 abziehen. Alle externen Versorgungen trennen. Fest angeschlossene Leitungen IN1 bis IN4 und ein vorhandener IR-Sender an D8 dürfen bleiben. D7 bleibt frei.
   * **TMC2209 oder Treiberwechsel**. Sämtliche externen Module samt Versorgungs- und Signalleitungen vom NodeMCU trennen. Das gilt auch beim Wechsel zum ULN2003.
3. Nur den NodeMCU über USB versorgen. Andere Programme mit Zugriff auf den seriellen Anschluss schließen. Setup öffnen, COM-Port und Treiberprofil auswählen. Der Aufdruck auf dem Modul entscheidet, welches Profil passt. USB erkennt den NodeMCU und die Flash-Größe. Den externen Treiber kann das Setup nicht erkennen. Die Sicherung eingeschaltet lassen. Den zum Profil passenden Hinweis bestätigen, auf „Installieren“ klicken und die Rückfrage prüfen.
4. Die Sicherung lässt sich abbrechen. Sobald das Schreiben beginnt, USB bis zum Ende der Prüfung angeschlossen lassen. Bei einer Fehlermeldung Motor und Netzteile abgeklemmt lassen und das Protokoll lesen.
5. Die Bedienseite neu laden. In den Einstellungen das gespeicherte Profil prüfen. Den Motor angehalten lassen. Zeitpläne und Wiederanlauf vor dem Test kontrollieren.
6. USB abziehen, alle Versorgungen abschalten und erst jetzt die zum Profil passende Verdrahtung herstellen. Zunächst ohne Antriebsriemen testen.

## Anschlüsse je nach Profil

| Treiberprofil | Motorsteuerung | Lichtmodul PCA9685 |
|---|---|---|
| Watterott SilentStepStick TMC2209 V2 | D1 an STEP, D2 an DIR, D5 an EN | D7 an SCL, D6 an SDA, D0 an /OE |
| BIGTREETECH TMC2209 V1.3 | D1 an STEP, D2 an DIR, D5 an EN | D7 an SCL, D6 an SDA, D0 an /OE |
| ULN2003 · 28BYJ-48 (5 V) | D1, D2, D5 und D6 in dieser Reihenfolge an IN1 bis IN4 | Vollständig getrennt lassen. D6 steuert IN4. |

D4 ist für die eingebaute Status-LED reserviert. Bei den TMC-Profilen die bisherige SCL-Leitung von D4 auf D7 umstecken. Am D7 darf kein IR-Empfänger angeschlossen bleiben. Der IR-Sender verwendet D8. Für Stromversorgung, Logikpegel, Mikroschritte und Treiberstrom den Anschlussplan des jeweiligen Moduls beachten. Die Firmware nutzt bei den TMC-Profilen STEP/DIR mit 1/16-Mikroschritten.

Prüfe die Übersetzung unter **Einstellungen** vor dem Start. Stelle die erste Fahrt auf eine niedrige Drehzahl ein. Die Anzeige berechnet die Geschwindigkeit aus der Übersetzung und den Schrittimpulsen. Es gibt keinen Drehzahlsensor.

Nachträglich lässt sich das Profil in den Einstellungen ändern. Bei einem Wechsel zwischen TMC2209 und ULN2003 erst die Versorgung abschalten und alle Module vom NodeMCU trennen. Nur den NodeMCU über USB versorgen, das neue Profil speichern und die Steuerung neu starten. Vor dem Anschließen des neuen Treibers das gewählte Profil prüfen und USB wieder abziehen.

## Anmeldung

Ab Werk heißt das Geräte-WLAN `CM-StepControl`. Das Passwort lautet `12345678`. Die Weboberfläche ist dort unter [192.168.4.1](http://192.168.4.1) erreichbar. Fragt der Browser nach einem Benutzer, gib `admin` und das Gerätepasswort ein. Bereits gespeicherte WLAN-Daten bleiben bei einer regulären Aktualisierung erhalten. Das Standardpasswort nach der ersten Anmeldung ändern.

## Sicherung und Flash-Bereiche

Die vollständige Kopie des bisherigen 4-MB-Flashs liegt nach erfolgreicher Sicherung im angezeigten Unterordner von `%LOCALAPPDATA%\CM-StepControl\Sicherungen`. Die Sicherung kann Zugangsdaten enthalten. Sicherungen vertraulich aufbewahren. Einen automatischen Rücksprung zur alten Hardware bietet das Setup nicht an.

Der Installer prüft Firmware und Werkzeug mit SHA-256. Er erzeugt für jeden Installationsvorgang eine 16-Byte-Profildatei und kontrolliert sie vor dem Schreiben und vor dem Vergleichen nochmals. Das Übertragungsprogramm schreibt und prüft zwei getrennte Segmente. Die Firmware liegt bei `0x000000`, die einmalige Profilübergabe bei `0x3F7000`. Der gesamte 4-KiB-Sektor an dieser Stelle ist reserviert. Die beiden Sektoren für Einstellungen folgen bei `0x3F8000` und `0x3F9000`. Kein Dateisystem über diese Bereiche schreiben.

Der Datensatz besteht aus den zwölf ASCII-Zeichen `CMSTEP180USB`, dem Profilcode 0, 1 oder 2 in der Reihenfolge der Tabelle, seinem byteweisen Komplement sowie `A5 5A` in Hexdarstellung. Die Steuerung übernimmt das Profil beim Start, deaktiviert den automatischen Motorstart und quittiert den Datensatz. Spätere Änderungen in den Einstellungen bleiben dadurch auch nach einem Neustart erhalten.

## Bauen und prüfen

Die Verzeichnisstruktur mit `../../CM_StepControl.bin`, `../../Anschlussplaene.html` und `../../tools/esptool.exe` beibehalten. Im Ordner `Quellcode/Einzelsetup` mit Go 1.27.5 unter Windows in PowerShell `./Bauen.ps1` oder unter Linux `bash build.sh` aufrufen. Alternativ auf beiden Systemen `go run ./internal/bauen`. Die Go-Umgebung verwendet das eigene Betriebssystem. Der Buildhelfer wählt Windows x64 für das Setup.

Der Buildhelfer prüft die ESP8266-Kopfzeilen, die aus Kompatibilitätsgründen beibehaltene TMC2209-Updatekennung, die Versionsangabe, Bildlänge, CRC und den esptool-Hash. Er erzeugt eine temporäre Kopie, bindet Firmware, Anschlusspläne und Werkzeug ein, baut Manifest und Symbol und führt `go vet` für Windows x64 aus. Eine vorhandene EXE gleichen Namens im Hauptordner wird ersetzt. Zum Schluss vergleicht der Helfer die eingebetteten Dateien mit den Eingaben.

Unter Linux prüfen `go test -count=1 ./...` und `go test -race -count=1 ./...` die Installation mit simuliertem USB-Werkzeug. Für den Race-Test wird ein lokaler C-Compiler benötigt. Die Netztests verwenden ausschließlich simulierte Antworten und stellen keine Verbindung zu GitHub her.

Zusätzlich lässt sich mit `go test -count=1 -tags integration -run TestEsptoolToFirmware -v .` die Übergabe vom Setup an den originalen C++-Profilimport prüfen. Voraussetzung sind g++, Python 3 und esptool 4.8.1 mit seinen Python-Abhängigkeiten. Der Test verwendet die Firmware aus dem Hauptordner, führt die esptool-Kommandos mit simuliertem ESP8266 aus und liest den entstandenen Flash-Speicher in die C++-Logik ein. Er öffnet keinen echten COM-Port. Optional prüft die Umgebungsvariable `CM_STEP_LEGACY` zusätzlich eine USB-Migration mit dem originalen Speicherformat von Version 1.4.0. Dafür den absoluten Pfad zum alten Verzeichnis `CM_StepControl` mit der damaligen `Settings.h` angeben.

Der Test `go test -count=1 -tags integration -run TestEsptoolFactoryReset -v .` prüft den Werksreset über esptool mit einem simulierten 4-MB-Speicher. Er vergleicht den gesamten Speicher einschließlich Firmware und Nachbarsektoren vor und nach dem Reset. Für alle Altversionen die fünf Original-CMUs von 1.8.0, 1.9.0, 1.10.0, 1.10.1 und 1.10.2 zusammen in ein Verzeichnis legen und `CM_STEP_RESET_CMUS` auf dessen absoluten Pfad setzen. Ohne diese Variable werden fehlende historische Pakete übersprungen.

Für einen simulierten Download der gebauten EXE kann `CM_STEP_TEST_SETUP` auf deren absoluten Pfad gesetzt werden. Dann `go test -count=1 -tags integration -run TestBuiltSetup -v .` ausführen. Der zweite Test prüft die Einbettung des HTML-Dokuments und alle vier Dateinamen. Die EXE wird dabei nicht gestartet.

Die Projektangaben, die Bezugsquelle für esptool und die Lizenztexte liegen im Verzeichnis `../../tools`. Die Testergebnisse stehen in `../Einzelsetup-Test.txt`.
