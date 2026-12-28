# CM StepControl · Weihnachtspyramide

**Version 1.10.4** für NodeMCU V3 mit ESP8266 und 4 MB Flash. Die Weboberfläche steuert Motor, Licht und Wochenpläne. Beide TMC2209-Profile haben ein frei einstellbares Motorlimit und eine konfigurierbare Riemenübersetzung.

**[Komplettpaket 1.10.4 als ZIP herunterladen](https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/CM-StepControl-1.10.4-Komplettpaket.zip)** · Mit Setup, Web-Update, Anleitung, Anschlussplänen, Quellcode und Prüfprotokollen. Für das Update am NodeMCU die enthaltene CMU auswählen.

[Windows-Setup für x64 herunterladen](https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/CM-StepControl-1.10.4-Setup.exe) · [Firmware-Update als CMU](https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/CM-StepControl-1.10.4.cmu) · [Kurzanleitung als PDF](CM-StepControl-1.10.4-Kurzanleitung.pdf)

## Update über die Weboberfläche

Ab **1.9.0** unter **WLAN → Firmware-Update → Auf GitHub nach Updates suchen** die neue Version laden und prüfen. Vor einem WLAN-Wechsel die CMU auf dem Handy speichern. Die Kurzanleitung erklärt den Ablauf auf Seite 5. Für die Aktualisierung ist kein Werksreset erforderlich. [Vorbereitung und Installation](#anlage-vorbereiten)

## Maximale Drehzahl und Riemenscheiben

Motor stoppen und **Einstellungen → Riemenantrieb** öffnen. Das Feld **Max. Motordrehzahl (U/min)** akzeptiert ganze Zahlen von 1 bis 120. Ab Werk sind es 8. Das ist eine Softwaregrenze. Wie schnell die Mechanik laufen kann, hängt von Antrieb, Last und Aufbau ab. Langsam beginnen und bei unruhigem Lauf stoppen.

| Auswahl | Eingabe | Beispiel |
|---|---|---|
| Bisherige Scheiben | Keine Änderung | Außen-Ø 31,3 und 120 mm, wirksam 29,6 und 118,3 mm |
| Übersetzung direkt | Motorumdrehungen für eine Pyramidenumdrehung | Für 4 zu 1 die Zahl 4 eintragen |
| Wirkdurchmesser | Motor und Pyramide jeweils in mm | 30 mm und 120 mm ergeben 4 zu 1 |

Bei Zahnriemen kannst du die Zähnezahl der Abtriebsscheibe durch die Zähnezahl der Motorscheibe teilen und das Ergebnis direkt eingeben. Für das Verhältnis sind 0,25 bis 30 mit bis zu drei Nachkommastellen zulässig. Die Wirkdurchmesser liegen zwischen 1 und 1.000 mm, mit einer Nachkommastelle. Der wirksame Durchmesser kann vom Außendurchmesser abweichen.

Das Rechenbeispiel verwendet 16 U/min am Motor. Die Pyramide erreicht bei 4 zu 1 rechnerisch 4 U/min. Der Regler beginnt bei 0,25 U/min und endet beim höchsten zum Motorlimit passenden Wert in 0,05er-Schritten. Der Zeitplan folgt demselben Bereich. Bei mehr als 10 U/min maximaler Pyramidendrehzahl kannst du den Zeitplanwert direkt eingeben. Der Drehwinkel bezieht sich weiterhin auf die Motorwelle. Die Anzeige berechnet Sollwerte ohne Drehzahlsensor. Kurze Winkelfahrten können schon vor der Solldrehzahl in die Bremsrampe übergehen.

<img src="Ansichten/Riemenantrieb-Beispiel.png" alt="Beispiel mit 30 und 120 mm Wirkdurchmesser sowie 16 U/min Motorgrenze" width="352">

**Einstellungen speichern** schaltet bei einer Änderung der Übersetzung oder des Motorlimits den Wiederanlauf und den Motorzeitplan aus. Zu hohe Sollwerte werden nach unten begrenzt. Nach dem Probelauf bei Bedarf wieder aktivieren. Wenn du nur die Status-LED änderst, bleiben die Zeitplaneinstellungen erhalten. Der ULN2003 verwendet wie bisher die Drehzahl an der Getriebewelle.

## Wiederanlauf nach Stromausfall

Zuerst **Dauerlauf** wählen. Dann **Ohne Smartphone weiterlaufen** und **Wiederanlauf nach Stromausfall** einschalten, eine Richtung starten und die Rückfrage bestätigen. Während der Fahrt muss „Der Wiederanlauf ist aktiv“ angezeigt werden. Die Schalterstellung allein bestätigt keinen gespeicherten Auftrag.

Nach einem erkannten Kaltstart wartet die Steuerung zehn Sekunden. Stopp, ein bestätigter FLASH-Tastendruck oder Änderungen am Antrieb löschen die Startfreigabe. Ohne Zusatzoption lösen externe Resets keinen Wiederanlauf aus. Software-Neustarts bleiben gesperrt. Die Option gilt für manuell gestartete Fahrten.

Seit 1.10.3 bleibt die Vorauswahl beim Wechsel zwischen Motorwinkel und Dauerlauf erhalten. Bei einer Winkelfahrt wird nach einem Stromausfall der **gesamte Winkel erneut** gefahren. Nach Stopp ist der Schalter aus. Um den Wiederanlauf erneut zu aktivieren, die Option wieder einschalten und beim Start bestätigen.

Ein kurzes Störsignal an FLASH (D3) beim Einschalten oder am Ende des Countdowns konnte in 1.10.2 den gespeicherten Auftrag löschen. Die Steuerung wartet jetzt nach einem solchen Signal auf 30 ms stabilen HIGH-Pegel. Bei bestätigtem Tastendruck oder einem weiterhin instabilen Signal bricht sie ab. Das zusätzliche Zeitfenster beträgt höchstens eine halbe Sekunde.

### Zusatzoption ab 1.10.4

Wenn der NodeMCU nach Stromausfall „Externer Reset“ meldet, unter Motor
zuerst Dauerlauf, „Ohne Smartphone weiterlaufen“ und „Wiederanlauf nach
Stromausfall“ aktivieren. Dann „Stromausfall zusätzlich erkennen“ einschalten.
Mit Links oder Rechts starten und beide Rückfragen bestätigen. Während der
Fahrt muss „Zusätzliche Erkennung aktiv“ erscheinen. Nach Stopp erneut wählen.

Bei einem externen Reset mit verlorener RTC-Markierung startet die Steuerung
nach zehn Sekunden selbstständig. Der Marker kann auch aus anderen Gründen
verloren gehen. Nur bei gefahrlosem Anlauf freigeben. Bleibt die Markierung
erhalten oder ist sie unvollständig, bleibt der Motor aus. Kurze Unterbrechungen
können die Markierung erhalten. Unter Einstellungen → Letzter Gerätestart
steht das Ergebnis. Die Option ist ab Werk aus und gilt nur für Dauerlauf.

### Wenn der Motor stehen bleibt

Beim nächsten Einschalten **Einstellungen → Letzter Gerätestart** lesen, bevor du den NodeMCU erneut startest.

| Anzeige | Bedeutung |
| --- | --- |
| Startgrund | Die Zusatzoption prüft bei „Externer Reset“ zusätzlich die RTC-Markierung. |
| Startauftrag | „Vorhanden“ bedeutet, dass beim Einschalten eine bestätigte Fahrt gespeichert war. „Keiner“ bedeutet, dass ein Auftrag fehlte. |
| Ergebnis | „Motor angesteuert“ bestätigt den Startbefehl. Die tatsächliche Drehung wird nicht gemessen. Bei einem Abbruch steht hier der Grund. |

Für den Funktionstest nur bei gesichertem Aufbau eine niedrige Drehzahl wählen und beide Zeitpläne ausschalten. Bei aktiver Fahrt die Versorgung der gesamten Steuerung ausschalten. Der NodeMCU muss dabei ebenfalls ausgehen. Keine Motorleitung unter Spannung abziehen. Beim Wiedereinschalten den Bewegungsbereich freihalten. Ein Druck auf RST ist kein Stromausfalltest.

## Werkseinstellungen per USB

1. Motor stoppen. Erst das Netzteil und USB abziehen, dann alle Module und Signalleitungen trennen. Nur den NodeMCU per USB-Datenkabel mit dem PC verbinden.
2. Im Setup 1.10.4 den COM-Port wählen. Für den Reset ist keine Profilwahl erforderlich. Die voreingestellte vollständige Sicherung kann WLAN-Kennwörter enthalten. Bewahre sie vertraulich auf.
3. **Werkseinstellungen** anklicken. Die beiden Rückfragen prüfen und bestätigen. Das Kabel bis zum Ende der Prüfung stecken lassen.

Die installierte Firmware bleibt erhalten. Der Installer unterstützt die unveränderten CM-StepControl-Versionen 1.8.0, 1.9.0, 1.10.0, 1.10.1, 1.10.2, 1.10.3 und 1.10.4 auf dem ESP8266 mit 4 MB Flash. Bei einer unbekannten Firmware oder fehlgeschlagener Sicherung bricht er vor dem Löschvorgang ab. Der Reset löscht die gespeicherten StepControl-Einstellungen einschließlich WLAN, Gerätekennwort, Profil, Zeitplänen und eigenen IR-Codes. Für eine sichere Datenvernichtung vor der Weitergabe ist er ungeeignet.

Nach dem Neustart mit **CM-StepControl** verbinden. Kennwort **12345678**, bei Abfrage Benutzer **admin**. Unter [192.168.4.1](http://192.168.4.1/) das Passwort ändern und das Treiberprofil erneut bestätigen. Bis dahin bleibt der Motor gesperrt.

Alternativ den abgetrennten NodeMCU nur per USB starten, warten, bis die Steuerung läuft, dann **FLASH etwa 13 Sekunden** halten und loslassen. Dabei wird keine Sicherung angelegt. Etwa drei Sekunden öffnen lediglich den Wartungszugang. Für ein normales Update ist kein Werksreset erforderlich.

## Anschlusspläne öffnen

Unter **Einstellungen → Anschlusspläne** öffnet sich bei stehendem Motor der Plan zum gewählten Treiber. Tippe auf eine Leitung, um beide Enden hervorzuheben. Mit dem Druckersymbol druckst du den angezeigten Plan oder speicherst ihn als PDF. Die Profilauswahl im Plan ändert keine Geräteeinstellungen. Ohne Vorauswahl wird der ULN2003 als Beispiel angezeigt. Bei Motorstart oder Verbindungsverlust schließt sich der Dialog.

Im Windows-Setup öffnet **Anschlusspläne** neben der Treiberauswahl die lokale Ansicht im Standardbrowser. Dafür brauchst du weder einen ESP noch Internet. Die Zeichnungen zeigen die Funktionen der Anschlüsse. Richte dich beim Verdrahten nach dem Aufdruck am Modul.

**Ulegqin BX156 mit vieradrigem NEMA 17** · Seite 6 der PDF zeigt das Modul in der Ansicht mit lesbarem Schriftzug und RP1 unten links. Die 12-V-Quelle versorgt den Motortreiber und den Eingang des 5-V-Wandlers parallel. Den Wandlerausgang vor dem Anschließen des NodeMCU auf 5,0 V prüfen. Die Platine erhält ihre Versorgung über Micro-USB. Den Plan mit dem [Anbieterbild](https://m.media-amazon.com/images/I/714rC6NSsOL._AC_SL1500_.jpg) abgleichen, das um 180° gedreht ist. Die GND-Pins am abgezogenen Modul auf Durchgang prüfen. Die Einstellung des Motorstroms richtet sich nach Motor und Treiber.

Beide TMC2209-Profile erzeugen die benötigten STEP/DIR-Signale mit 1/16-Mikroschritten. Das BX156-Blatt ist eine Ergänzung der PDF. Für die physische Anordnung der Pins gilt ausschließlich das passende Modulblatt. Die interaktiven Pläne auf dem ESP zeigen die drei bisherigen Profile.

[Alle sechs Pläne als PDF](CM-StepControl-1.10.4-Anschlussplaene.pdf) · [Interaktive Pläne offline öffnen](Anschlussplaene.html)

![Beispiel für ULN2003, Motor und Versorgung](Ansichten/Anschlussplan-ULN2003.png)

<p>
  <img src="Ansichten/Motor-ULN2003.png" alt="Drehzahl und Winkel für den 28BYJ-48" width="31%" align="top">
  <img src="Ansichten/Einstellungen-ULN2003.png" alt="Treiberprofil und Status-LED" width="31%" align="top">
  <img src="Ansichten/Update-Aktuell.png" alt="GitHub-Suche im Reiter WLAN" width="31%" align="top">
</p>

## Von einer älteren Version auf 1.10.4 wechseln

Ab **1.9.0** kannst du über **WLAN → Firmware-Update → Auf GitHub nach Updates suchen** die neue Version laden und prüfen. Speichere die CMU-Datei vor dem Wechsel ins Geräte-WLAN. Bei einer älteren Firmware mit Web-Updater lade die **CMU-Datei** über den Link oben herunter. Für einen neuen ESP oder eine Firmware ohne Web-Updater verwendest du das **Windows-Setup**. Ein Installationsweg genügt.

### Anlage vorbereiten

1. Motor stoppen, beide Zeitpläne und den automatischen Wiederanlauf deaktivieren und speichern.
2. Alle Versorgungen einschließlich USB trennen. Beim unveränderten ULN2003 mit IR-Sender ohne PCA9685 den weißen Motorstecker abziehen. Bei einem TMC2209 oder Treiberwechsel alle Module vom NodeMCU trennen.
3. Nur den NodeMCU per USB mit Strom versorgen. Während der Übertragung, Prüfung und des Neustarts die Stromversorgung angeschlossen lassen.

### CMU über das Geräte-WLAN installieren

1. Am laufenden NodeMCU **FLASH etwa 3 Sekunden** drücken und loslassen. **12 Sekunden lösen einen Werksreset aus.**
2. Innerhalb von 5 Minuten mit dem geschützten Geräte-WLAN verbinden. [http://192.168.4.1/](http://192.168.4.1/) aufrufen und **WLAN → Firmware-Update** öffnen.
3. Die gespeicherte Datei `CM-StepControl-1.10.4.cmu` auswählen und die Installation bestätigen. Nach dem Neustart die Seite neu laden und Version sowie Treiberprofil prüfen. Ältere Stände ohne Treiberauswahl erfordern die Bestätigung unter **Einstellungen**.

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
- [Mechanik](https://github.com/ceromihalik-dev/CM-StepControl/tree/main/Mechanik/) mit Halter und Riemenscheiben für den 28BYJ-48

**Historischer Stand** · Die Unterlagen unter `Dokumentation/`, das frühere `CM_Setup.exe`, `Quellcode/Setup/`, die alten Demo-Skripte, Tests im LOG-Format und die Dateien mit 1.4.0 im Namen gehören zur [Version 1.4.0](https://github.com/ceromihalik-dev/CM-StepControl/tree/e6b4c094f0aeac5596f9565d98152e0efa545a45). Die Pakete mit 1.9.0 gehören zum [Stand 1.9.0](https://github.com/ceromihalik-dev/CM-StepControl/tree/dbd8741e0bc55a39ac1b444335193400672cb2e8). Verwende für 1.10.4 die Downloads und Anschlussbelegung oben.

Projekt und Software © 2026 C. Mihalik. Für Bestandteile Dritter gelten die jeweiligen Lizenztexte und Herkunftshinweise in [Quellcode](Quellcode/) und [tools](tools/).
