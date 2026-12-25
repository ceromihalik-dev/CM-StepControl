# CM StepControl · Weihnachtspyramide

**Version 1.4.0** · NodeMCU V3 mit ESP8266 · Windows-Setup für x64 · C. Mihalik

Die Steuerung dreht eine Weihnachtspyramide mit einem 5-V-Getriebeschrittmotor und bedient die RGB-Beleuchtung per Infrarot. Die Oberfläche läuft auf dem NodeMCU. Ein Smartphone mit Browser genügt.

[Windows-Setup herunterladen](https://github.com/ceromihalik-dev/CM-StepControl/raw/refs/heads/main/CM-StepControl-1.4.0-Setup.exe) · [Projekthandbuch als PDF](CM-StepControl-1.4.0-Projekthandbuch.pdf) · [Gesamtes Projekt als ZIP](https://github.com/ceromihalik-dev/CM-StepControl/archive/refs/heads/main.zip)

<p>
  <img src="Dokumentation/Motor.png" alt="Drehzahl, Winkel und Drehrichtung einstellen" width="31%">
  <img src="Dokumentation/Licht.png" alt="Die 44 Tasten der RGB-Fernbedienung" width="31%">
  <img src="Dokumentation/Zeitplan.png" alt="Getrennte Wochenpläne für Motor und Licht" width="31%">
</p>

## Ausprobieren

Das ZIP entpacken und [Vorschau.html](Vorschau.html) lokal mit Firefox, Edge oder Chrome öffnen. Die Vorschau simuliert die Pyramide ohne Internetverbindung. Sie sendet keine Befehle an ein Gerät. Beim Neuladen beginnt die Simulation von vorn.

## Installation über USB

Das **Einzelsetup** enthält die Firmware und das USB-Werkzeug. Für diese Variante werden keine weiteren Projektdateien benötigt. Der USB-Treiber für das Board muss installiert sein. Die EXE ist nicht digital signiert.

1. Bei einer vorhandenen Steuerung beide Zeitpläne deaktivieren und speichern. Auf „Stopp“ drücken und „Gestoppt“ abwarten.
2. Motor und Beleuchtung ausschalten. Externe Versorgung von VIN trennen. Den NodeMCU mit einem USB-Datenkabel anschließen und andere Programme am COM-Port schließen.
3. **CM-StepControl-1.4.0-Setup.exe** starten. Den COM-Port wählen, die vollständige Sicherung aktiviert lassen und die Installation bestätigen. Während des Schreibens und Prüfens USB angeschlossen lassen.
4. Über das Motor-WLAN [http://192.168.4.1/](http://192.168.4.1/) öffnen. Bei einem neuen Gerät zuerst das Gerätepasswort ändern. Die Steuerung mit freier Motorwelle anhand des Prüfblatts auf Seite 19 des Handbuchs testen.

Eine vollständige Sicherung heißt `Flash.bin` und hat 4.194.304 Byte. Sie kann Zugangsdaten enthalten. Sicherungen vertraulich aufbewahren und niemals ins Repository hochladen.

### Erste Anmeldung der GitHub-Fassung

| Einstellung | Werkseinstellung |
|---|---|
| WLAN | `CM-StepControl` |
| Startkennwort | `Pyramide-Start` |
| Browser-Benutzername bei Anmeldeabfrage | `cm` |
| Browser-Passwort | Aktuelles Gerätepasswort des Motor-WLANs |

**Das Startkennwort ist öffentlich.** Bei der Ersteinrichtung und nach einem Werksreset im Reiter „WLAN“ sofort ein eigenes Gerätepasswort setzen. Erst danach das Gerät mit dem Heimnetz verbinden. Die Weboberfläche nur in einem vertrauenswürdigen lokalen Netz nutzen. Ein offenes Motor-WLAN mit Gastbedienung erlaubt jedem in Funkreichweite, Motor und Licht zu bedienen.

Bei einem Update mit gültigen gespeicherten Einstellungen gelten die bisherigen Zugangsdaten weiter. Der Wechsel von 1.3.1 auf 1.4.0 erfolgt über USB. Ab 1.4.0 unterstützt die Steuerung lokale Updates mit einer passenden [CMU-Datei](CM-StepControl-1.4.0.cmu). Dazu die Anleitung auf Seite 14 des Handbuchs beachten.

## Was die Steuerung kann

- **Motor** · Links- und Rechtslauf, 1 bis 8 U/min, Winkelbetrieb und Dauerlauf. Optional läuft eine Fahrt bei geschlossenem Browser weiter. Der Wiederanlauf nach einem Stromausfall lässt sich gesondert aktivieren.
- **Licht** · 44 Tasten für Helligkeit, Farbe und Effekte. Ein optionaler IR-Empfänger kann abweichende NEC-Codes der Originalfernbedienung lernen.
- **Zeitpläne** · Getrennte Wochenpläne für Motor und Licht mit Berliner Ortszeit. Ohne Internet muss die Uhr nach einem Neustart vom Smartphone gestellt werden.
- **WLAN** · Direktbetrieb oder Verbindung mit einem 2,4-GHz-Heimnetz. Scheitert die Verbindung, stellt der NodeMCU sein eigenes WLAN bereit.

Der RGB-Controller schaltet mit einer einzigen Ein/Aus-Taste um und meldet seinen Zustand nicht zurück. Vor einem Lichtzeitplan den tatsächlichen Zustand bestätigen. Ein verpasster IR-Befehl oder die Originalfernbedienung kann den angezeigten Zustand verändern.

## Hardware

| Baugruppe | Anschluss am NodeMCU V3 |
|---|---|
| 28BYJ-48 DC 5 V mit ULN2003AN | IN1 bis IN4 an D1, D2, D5, D6 in dieser Reihenfolge |
| IR-Sender mit BC547 und drei Widerständen | D8 |
| Optionaler IR-Empfänger TSOP38238 | D7 |
| Lokaler Stopp | FLASH-Taste am Board |

Die [Stückliste](Dokumentation/Stueckliste.csv) und die Seiten 3 bis 7 des Handbuchs zeigen Aufbau und Versorgung. Der Motor braucht eine getrennt abschaltbare 5-V-Versorgung. Die 12-V-RGB-Box bleibt elektrisch getrennt. Das Gerät hat keine Positionsrückmeldung. Bewegte Teile gegen Eingreifen sichern. Die FLASH-Taste ersetzt keine Sicherheitsabschaltung.

## Dateien für Nachbau und Entwicklung

| Datei oder Ordner | Inhalt |
|---|---|
| [Kurzanleitung](Dokumentation/CM-StepControl-1.4.0-Anleitung.pdf) und [Startanleitung](00-Start.txt) | Inbetriebnahme und Bedienung |
| [Mechanik](Mechanik/) | Motorhalter Revision C, Riemenscheiben D28 und D50, STEP, STL, Bohrschablone und CadQuery-Modell |
| [IR-Schaltung](Dokumentation/IR-Sender-BC547.pdf) und [Tastenbelegung](Dokumentation/IR-Tasten.csv) | Aufbau und 44 voreingestellte Befehle |
| [Firmware](Quellcode/CM_StepControl/) | Arduino-Sketch mit Weboberfläche, Motorsteuerung, WLAN und Zeitplänen |
| [Entwicklerreferenz](Dokumentation/Entwicklerreferenz.md) | HTTP-Schnittstelle, Datenspeicher, IR und Updates |
| [Bauanleitung](Quellcode/Bauen.txt) | ESP8266 Arduino Core 3.1.2, Firmware, Windows-Setup und Tests |
| [Einzelsetup](Quellcode/Einzelsetup/) und [Ordner-Setup](Quellcode/Setup/) | Go-Quellen beider Windows-Programme |
| [Firmware-Prüfung](Dokumentation/Firmware-Pruefung.txt), [Setup-Tests](Quellcode/Einzelsetup-Test.txt) und [SHA-256](SHA256.txt) | Nachbau, Testprotokoll und Dateivergleich |

Für das **alternative** Programm `CM_Setup.exe`, den Selbstbau des Einzelsetups und eine manuelle Wiederherstellung wird die separate Datei `tools/esptool.exe` benötigt. [Herkunft und Prüfsumme](tools/Herkunft.txt) führen zur passenden Windows-Version von Espressif. Das fertige Einzelsetup enthält bereits das Werkzeug.

Firmware und Installer wurden reproduzierbar gebaut. Die Tests simulieren Hardware und serielle Übertragungen. Die Prüfung am tatsächlichen Windows-PC, am Motor und an der eigenen IR-Box steht für diesen Stand aus.

Projekt und Software © 2026 C. Mihalik. Für Bestandteile Dritter gelten die jeweils beigefügten Lizenztexte und Herkunftshinweise in [Quellcode](Quellcode/) und [tools](tools/).
