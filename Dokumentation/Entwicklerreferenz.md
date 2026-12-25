# CM StepControl 1.4.0 · Entwicklerreferenz

Weihnachtspyramide von C. Mihalik · NodeMCU V3 · ESP8266 · Arduino Core 3.1.2 · 4 MiB Flash

Diese Referenz beschreibt den ausgelieferten Sketch. Die Oberfläche im Gerät verwendet dieselben HTTP-Routen. Die getrennte HTML-Vorschau simuliert die Antworten lokal. Bei Arbeiten am Code zuerst die Motorversorgung abschalten. Der ESP8266 kann auch dann Schritte zählen, wenn die Motorplatine stromlos ist. Vor dem Wiedereinschalten den Motor in der Bedienoberfläche stoppen und die Welle freihalten.

## 1. Einstieg in den Quellcode

Alle Firmwaredateien liegen unter `Quellcode/CM_StepControl/`. Den vollständigen Ordner zusammenhalten. Die Versionsnummer der Firmware, das Datenformat im Flash und die Kennung der Update-Datei ändern sich unabhängig voneinander.

| Datei | Aufgabe und wichtigste Einstiegspunkte |
|---|---|
| `CM_StepControl.ino` | `setup()` initialisiert Ausgänge, Zeit, Speicher, WLAN und Webserver. `loop()` bedient Taster, Fahrt, IR-Empfang, Netzwerk, Uhr, Licht und Webserver. `command()` und `irRequest()` prüfen die HTTP-Anfragen. |
| `Motion.h` | `Step::Motor` zählt Halbschritte und steuert das Zeitintervall. `timerStep()` im Sketch setzt die vier Ausgänge. |
| `Program.h`, `TimeControl.h` | `Program` definiert zwei Wochenpläne. `DeviceClock` liefert die UTC-Zeit und `TimerPlan::poll()` die fälligen Schaltvorgänge. |
| `Infrared.h` | `StepIR` sendet NEC32 und dekodiert fallende Flanken des optionalen Empfängers. |
| `Config.h`, `Settings.h` | Werkszugang, Standardwerte, Werteprüfung, Migration und abwechselnde Speicherung in zwei Flash-Sektoren. |
| `Network.h` | `StepNetwork` verwaltet Access Point, Routerverbindung, Rückfall, Adresskonflikt und mDNS. |
| `Page.h`, `ChristmasIcon.h` | Eingebettetes HTML mit CSS, JavaScript und SVG sowie vier Symbole. Die Oberfläche erfordert kein externes Dateisystem. |
| `LocalUpdate.h` | `LocalUpdate` prüft das Update abschnittsweise und schließt erst nach der letzten Freigabe den Schreibvorgang ab. |

Unter `Quellcode/` liegen außerdem die Bauhinweise in `Bauen.txt`, die Quellen des Windows-Setups, `make_update.py` für die CMU-Datei und die Prüfprogramme. Nach Änderungen an der BIN das Updatepaket und die Bindung der Installationsprogramme an die Firmware neu erzeugen.

### Motor und Taster

- A bis D entsprechen IN1 bis IN4 am ULN2003AN. Die Reihenfolge am NodeMCU ist D1/GPIO5, D2/GPIO4, D5/GPIO14, D6/GPIO12. Die acht Phasen sind A, A+B, B, B+C, C, C+D, D, D+A. Die Richtung legt die Reihenfolge fest.
- Die Firmware rechnet mit 4.096 Halbschritten je Motorabtriebsumdrehung. Sie rundet `4096 × Grad / 360` auf ganze Schritte. 90° ergeben 1.024 Schritte. Das Zeitintervall in µs ist der ganzzahlige Anteil von `60000000 / (4096 × U/min)`. Bei 5 U/min sind das 2.929 µs. Die erste Phase liegt 45 ms an. Danach nähert sich das Intervall dem Sollwert.
- Timer 1 arbeitet unabhängig vom Browser. Seine Routine und unmittelbaren Aufrufe müssen aus dem RAM ausführbar bleiben. Gemeinsame Motorwerte im Hauptprogramm nur kurz unter `InterruptLock` ändern. Kein Flash-Zugriff aus dem Interrupt.
- FLASH an D3/GPIO0 liegt im Ruhezustand auf HIGH. Die Abfragen müssen LOW über mindestens 25 ms bestätigen. Bei mehr als 20 ms Abstand beginnt die Prüfung erneut. Ein direkt gemessenes LOW kann einen Start bereits während der Prüfung sperren.
- Beim Stopp fallen alle vier Motorausgänge auf LOW. Das Getriebe kann mechanisch nachlaufen. Die Steuerung besitzt weder Positionsrückmeldung noch ein aktives Haltemoment nach Fahrtende. Riemenübersetzung und Schlupf gehen nicht in die Anzeige ein.

## 2. Lokales HTTP-Protokoll

Der Webserver hört auf Port 80. Im Motor-WLAN gilt `http://192.168.4.1/`. Im Heimnetz die vergebene IP-Adresse oder, bei funktionierender Namensauflösung, `http://cm-stepcontrol.local/` verwenden. Der normale Host-Filter akzeptiert die passende IP, `cm-stepcontrol` und `cm-stepcontrol.local`, jeweils auch mit Port 80. Für Updates gilt ausschließlich die direkte IP.

| Verbindung | Bedienung | Zeitplan, Uhr, Lichtstatus | WLAN ändern und IR anlernen |
|---|---|---|---|
| Geschütztes Motor-WLAN | Nach WLAN-Anmeldung | Ja | Ja |
| Heimnetz | HTTP Digest mit Benutzer `cm` und Gerätepasswort | Ja | Nein |
| Offenes Motor-WLAN mit Anmeldung | HTTP Digest wie im Heimnetz | Nein | Nein |
| Offenes Motor-WLAN mit Gastbedienung | Ohne Anmeldung, kein neuer Wiederanlaufauftrag | Nein | Nein |

HTTP überträgt die Nutzdaten unverschlüsselt. Die Zugangseinstellungen gelten ebenso im Rückfallbetrieb. Wer die Gastbedienung einschaltet, erlaubt Personen in Funkreichweite, den Motor zu starten und IR-Befehle zu senden. Das Gerät gehört in ein vertrauenswürdiges Netz. Keine Portweiterleitung ins Internet einrichten.

| Methode und Pfad | Eingabe | Antwort bei Erfolg |
|---|---|---|
| `GET /` | Keine | HTML der Bedienseite |
| `GET /api` | Keine | JSON mit vollständigem Betriebszustand |
| `POST /api` | Formular mit `op` und zugehörigen Feldern | JSON wie bei `GET /api` |
| `GET /ir?id=N` | Tasten-ID 0 bis 43 | JSON zur Taste und gegebenenfalls zum Empfang |
| `POST /ir` | Formular mit `op`, meist mit `id` | JSON zur Taste |
| `POST /update` | Ein Dateifeld `firmware` in `multipart/form-data` | Text. Bei Erfolg folgt ein Neustart. |
| `GET /favicon.ico`, `GET /favicon-32.png`, `GET /favicon-192.png`, `GET /apple-touch-icon.png` | Keine | Eingebettetes Symbol, separat vom Host- und Anmeldefilter ausgeliefert |

Alle POST-Anfragen benötigen das Headerfeld `X-Step` mit Wert `1`. Das Feld dient der Anfrageprüfung, es ist kein Kennwort. Die normalen Formulare verwenden `application/x-www-form-urlencoded`. Status und IR-Antworten haben den Typ `application/json` und werden nicht zwischengespeichert.

**Fehler zuordnen.** 400 steht für ungültige Eingaben oder ein abgelehntes Update, 401 für die Digest-Anmeldung, 403 für gesperrten Zugang, falschen Host oder fehlende Freigabe, 404 für unbekannte Routen, 409 für einen Zustandskonflikt. Ein abgelehnter Befehl kann trotzdem gültiges Status-JSON enthalten. HTTP-Status und Inhaltstyp prüfen. Bei unklarer Rückmeldung den aktuellen Zustand lesen. Einen Start oder eine IR-Umschaltung nie automatisch wiederholen.

### Zustandsfelder von `GET /api`

Die Felder sind Zahlen, soweit kein Text angegeben ist. Die Firmware kodiert boolesche Werte als 0 oder 1. Die Antwort enthält keine Passwörter.

| Felder | Bedeutung |
|---|---|
| `k`, `time` | Aktuelle Auftragskennung und Gerätezeit seit Systemstart in Millisekunden. Beide sind vorzeichenlose 32-Bit-Werte. |
| `reason` | 0 bereit, 1 Fahrt, 2 Winkel erreicht, 3 gestoppt, 4 Steuersignal verloren, 5 Countdown, 6 lokal gestoppt. Auch das Ende einer Zeitfahrt führt zu 3. |
| `dir`, `rpm`, `deg` | Richtung −1 links oder 1 rechts, Sollwert 1 bis 8 U/min, Winkel 1 bis 3.600° oder 0 für Dauerlauf. |
| `done`, `total` | Ausgegebene und geplante Halbschritte der Fahrt. Im Dauerlauf ist `total=0`. |
| `free`, `restart`, `armed`, `wait` | Unabhängig vom Browser fahren, Wiederanlauf gewählt, Startauftrag tatsächlich gespeichert, verbleibende Countdown-Sekunden. `restart=1` allein löst keinen Start aus. |
| `autoRun`, `fault`, `flash`, `glitches` | Zeitfahrt aktiv, Speicherfehler, bestätigter FLASH-Tastendruck, Anzahl verworfener LOW-Impulse seit dem Einschalten. |
| `net` | 0 Direktbetrieb, 1 Verbindungsaufbau, 2 Heimnetz verbunden, 3 Rückfall, 4 Subnetzkonflikt, 5 WLAN-Umstellung. |
| `lan`, `ssid`, `sta` | Heimnetz-IP und Routername als Text, Routerbetrieb konfiguriert. Ohne Verbindung ist die IP leer. Für Gäste bleibt die SSID leer. |
| `ap`, `direct`, `setup`, `maintain` | Motor-WLAN aktiv, Anfrage direkt darüber, geschützter Direktzugang bereit, Sondernetz nach zuvor offenem WLAN aktiv. |
| `apname`, `apcurrent`, `open`, `public` | Konfigurierter und aktuell verwendeter AP-Name als Text, offenes Netz konfiguriert, Gastbedienung konfiguriert. Ob der AP sendet, zeigt `ap`. |
| `utc`, `clock` | Unix-Zeit in Sekunden oder 0, Zeitquelle 0 unbekannt, 1 manuell, 2 Netzwerk. |
| `light`, `ota` | Geschätztes Licht −1 unbekannt, 0 aus oder 1 an. Verbleibende Updatefreigabe in Sekunden, nur am geschützten Direktzugang sichtbar. |
| `me ms mt md pr pd le ls lt ld pc` | Beide gespeicherten Zeitfenster und zugehörige Optionen, wie beim Befehl `program`. |

### Befehle von `POST /api`

Außer bei `stop` gehören `k` und `at` aus demselben aktuellen Status dazu. Für `at` den Wert von `time` verwenden. Die zulässige Altersgrenze von 2.500 ms bezieht sich auf die Uhr des Controllers. Die Auftragskennung ändert sich unter anderem bei Start und Stopp. Während WLAN-Umstellung, bestätigtem Tastendruck oder Countdown bleiben die übrigen Befehle gesperrt. `/ir` und `/update` besitzen eigene Prüfungen.

| `op` | Weitere Formularfelder | Wirkung |
|---|---|---|
| `stop` | Keine, auch kein `k` oder `at` | Fahrt oder Countdown stoppen. Zeitpläne bleiben gespeichert. Das Licht bleibt unverändert. |
| `start` | `dir`, `rpm`, `deg`, `free`, `restart` | Start aus dem Stillstand. Werte wie in der Statustabelle. `restart=1` erfordert `free=1` und gesperrte Gastbedienung oder einen angemeldeten Zugriff außerhalb des Gastzugangs. |
| `keep` | `rpm` | Bestätigung einer überwachten Fahrt mit `free=0`. Ohne rechtzeitige Bestätigung stoppt die Fahrt nach etwa 1,6 s. Eine reine Statusabfrage verlängert die Frist nicht. |
| `speed` | `rpm` | Drehzahl einer laufenden, manuell gestarteten freien Fahrt ändern. Änderungen werden gespeichert. Während einer Zeitfahrt ist der Befehl gesperrt. |
| `wifi` | Siehe WLAN-Felder | Netzkonfiguration im geschützten Direktzugang bei stehendem Motor speichern. Die Umstellung beginnt nach etwa 1,5 s. |
| `clock` | `utc` | Uhr mit Unix-Sekunden stellen. Der Plausibilitätsbereich reicht von 1.704.067.200 einschließlich bis 4.102.444.800 ausschließlich. |
| `lamp` | `light` mit 0 oder 1 | Tatsächlichen Lichtzustand bestätigen. Dieser Befehl sendet kein IR-Signal. |
| `program` | Alle elf Zeitplanfelder | Beide Pläne zusammen speichern. Die Zeitbasis beginnt ab dem nächsten Schaltpunkt. |

Die letzten drei Befehle erfordern Stillstand, fehlerfreien Speicher und freien Taster. Zahlen bestehen aus höchstens zehn Dezimalziffern im Bereich von `uint32_t`. Richtungen sind die Zeichenfolgen `-1` oder `1`. Die Flags akzeptieren exakt `0` oder `1`.

**WLAN-Felder.** `apname` umfasst 1 bis 32 Byte gültiges UTF-8 ohne Steuerzeichen. `apkey` ist leer zum Beibehalten oder enthält 8 bis 63 druckbare ASCII-Zeichen. Die Flags `open`, `public` und `sta` sind Pflicht. `public=1` setzt `open=1` voraus. Bei `sta=1` sind `ssid` mit 1 bis 32 Byte und `psk` mit 8 bis 63 Byte vorgesehen. Nur bei unveränderter, bereits aktivierter SSID darf `psk` leer bleiben. `sta=0` entfernt die gespeicherten Routerdaten.

Der Access Point erlaubt einen Client. Nach rund 20 s ohne Router öffnet sich das Motor-WLAN. Der nächste Verbindungsversuch beginnt rund 60 s nach Beginn des vorherigen Versuchs. Bei erfolgreicher Routerverbindung schließt sich der normale AP nach 60 s ohne Direktnutzer. Bei einer Überschneidung mit `192.168.4.0/24` bleibt der Controller im Direktbetrieb, bis die Verbindung neu eingerichtet oder das Gerät neu gestartet wird.

## 3. Zeitsteuerung und Wiederanlauf

| Planfeld | Motor | Licht | Werte |
|---|---|---|---|
| Aktiv | `me` | `le` | 0 oder 1 |
| Beginn | `ms` | `ls` | 0 bis 1.439 Minuten seit Mitternacht |
| Ende | `mt` | `lt` | Gleicher Bereich, jeweils verschieden vom Beginn |
| Starttage | `md` | `ld` | Bitmaske 1 bis 127. Montag 1, Dienstag 2, Mittwoch 4, Donnerstag 8, Freitag 16, Samstag 32, Sonntag 64. |
| Drehzahl | `pr` | entfällt | 1 bis 8 U/min |
| Drehrichtung | `pd` | entfällt | 1 rechts oder −1 links |
| Startfarbe | entfällt | `pc` | 4 bis 23 gemäß IR-Tabelle, 255 behält die Farbe bei |

Auch deaktivierte Pläne benötigen gültige Felder. Bei Auslieferung sind beide aus, täglich von 16:00 bis 22:00 vorbelegt, mit 5 U/min rechts und unveränderter Farbe. Die manuelle Voreinstellung beträgt 3 U/min rechts und 90°.

**Beispiel.** Freitag von 20:00 bis Samstag 00:30 entspricht Starttag 16, Beginn 1.200 und Ende 30. Für Montag bis Freitag gilt 31, für Samstag und Sonntag 96, für jeden Tag 127. Der jeweilige Starttag entscheidet über das Ende am Folgetag.

- Die Firmware prüft Zeitereignisse im Hauptprogramm frühestens alle 100 ms. Die Schaltzeiten gelten in `Europe/Berlin`. Nach einem Neustart benötigt der Controller eine gültige Uhrzeit. Bei LAN-Verbindung versucht er die Synchronisierung per NTP. Alternativ kann die Bedienseite die Zeit übertragen.
- Verpasste Starts werden nicht nachgeholt. Im Frühjahr berücksichtigt der Algorithmus übersprungene Endzeiten. Im Herbst löst die wiederholte Stunde im ununterbrochenen Betrieb keine doppelten Starts aus.
- Eine Zeitfahrt ist ein autonomer Dauerlauf mit eigenen Sollwerten. Ein aktiver Motor, ein Countdown oder ein laufendes IR-Lernfenster verhindert den Start. Das planmäßige Ende stoppt ausschließlich eine Zeitfahrt. Die Firmware beendet sie auch bei fehlender gültiger Zeit, Speicherfehler, erkanntem UTC-Rücksprung über die Minutengrenze, UTC-Sprung über eine Stunde oder nach 25 Stunden. Diese Schutzlogik läuft im Hauptprogramm.
- Eine manuelle Fahrt mit Wiederanlauf setzt beim Start `armed=1`. Ein regulärer Stopp oder das Erreichen des Zielwinkels löscht den Auftrag. Beim nächsten erkannten Kaltstart mit gültigem Auftrag und freiem Taster wartet der Controller zehn Sekunden. Er fährt den gesamten Winkel erneut. Software-, Watchdog- und externe Resets verwerfen den Auftrag. Der Wegfall nur der separaten Motorspannung ist kein Neustart des Controllers.
- Der Lichtplan verwendet die geschätzte Stellung der IR-Box. Solange `light=-1` gilt, ruht er. Nach jeder Nutzung der Originalfernbedienung und nach einem Neustart den Zustand bestätigen. Ein geplanter Endtermin kann auch ein von Hand eingeschaltetes Licht ausschalten, wenn die Schätzung „an“ lautet.

## 4. Infrarotprotokoll und Tastenbelegung

D8/GPIO15 treibt den externen Transistor für die IR-Diode. D7/GPIO13 dient dem optionalen Empfänger. Ein Befehl erzeugt einen vollständigen 32-Bit-Rahmen bei 38 kHz mit etwa einem Drittel Tastgrad. Zwischen zwei Sendestarts liegen mindestens 110 ms. Eine geplante Startfarbe folgt frühestens 400 ms nach der Umschaltung. Die Box sendet keine Empfangsbestätigung.

| Zugriff | Felder und Ergebnis |
|---|---|
| `GET /ir?id=N` | Wirksamen Code für ID N lesen. Während des Anlernens dieselbe ID abfragen. |
| `POST /ir`, `op=send` | `id` senden. Auch bei Motorlauf möglich. Während eines aktiven Lernfensters, bei zu kurzem Abstand oder ungültigem Code folgt 409. ID 3 kehrt einen bekannten Lichtzustand um. |
| `POST /ir`, `op=learn` | `id` wählen. Lernfenster für bis zu 15 s starten. Ein erkannter Wert wird erst mit `save` dauerhaft übernommen. |
| `POST /ir`, `op=save` | `id` und `code` mit acht Hexadezimalstellen ohne Präfix. `00000000` löscht nur die eigene Belegung dieser Taste. |
| `POST /ir`, `op=cancel` | Lernen abbrechen, `id` optional. |

Lernen, Speichern und Abbrechen erfordern den geschützten Direktzugang. Beim Lernen und Speichern muss der Motor stehen und der Speicher fehlerfrei sein. Die Lernlogik wertet vollständige NEC32-Rahmen aus. Ein bloßer Wiederholungsrahmen reicht nicht.

Die Antwort enthält `ok` für den Anfrageerfolg, `id` für die Taste oder 255 ohne gültige Zuordnung, `code` als wirksamen achtstelligen Hex-Text, `custom` für eine eigene Belegung, `listen` für ein laufendes Lernfenster, `rx` für den empfangenen Wert oder leeren Text und `profile` für das IR-Profil. Der Empfangswert ist nur am geschützten Direktzugang für die gerade angelernte Taste sichtbar.

### Standardprofil 0 für die 44-Tasten-Fernbedienung

Die Tabelle folgt der Reihenfolge von links oben nach rechts unten. Die Zahlen vor den Namen sind die IDs. Jedes Feld enthält den vollständigen Hex-Code in der vom Sketch verwendeten Sendereihenfolge. Das erste Bit steht links. Bei Werten aus einer anderen IR-Bibliothek zuerst die Bitreihenfolge prüfen. Das letzte Byte muss das bitweise Komplement des vorletzten sein. Eigene Belegungen haben Vorrang. Die Speicherplätze 44 bis 47 sind reserviert.

| Reihe | Links | Mitte links | Mitte rechts | Rechts |
|---|---|---|---|---|
| 1 | 0 Heller `00FF3AC5` | 1 Dunkler `00FFBA45` | 2 Wiedergabe / Pause `00FF827D` | 3 Ein / Aus `00FF02FD` |
| 2 | 4 Rot `00FF1AE5` | 5 Grün `00FF9A65` | 6 Blau `00FFA25D` | 7 Weiß `00FF22DD` |
| 3 | 8 Zinnober `00FF2AD5` | 9 Hellgrün `00FFAA55` | 10 Königsblau `00FF926D` | 11 Rosa `00FF12ED` |
| 4 | 12 Orange `00FF0AF5` | 13 Mintgrün `00FF8A75` | 14 Indigo `00FFB24D` | 15 Altrosa `00FF32CD` |
| 5 | 16 Goldorange `00FF38C7` | 17 Türkis `00FFB847` | 18 Violett `00FF7887` | 19 Eisblau `00FFF807` |
| 6 | 20 Gelb `00FF18E7` | 21 Petrol `00FF9867` | 22 Pink `00FF58A7` | 23 Aqua `00FFD827` |
| 7 | 24 Rot erhöhen `00FF28D7` | 25 Grün erhöhen `00FFA857` | 26 Blau erhöhen `00FF6897` | 27 Schneller `00FFE817` |
| 8 | 28 Rot verringern `00FF08F7` | 29 Grün verringern `00FF8877` | 30 Blau verringern `00FF48B7` | 31 Langsamer `00FFC837` |
| 9 | 32 DIY 1 `00FF30CF` | 33 DIY 2 `00FFB04F` | 34 DIY 3 `00FF708F` | 35 Auto `00FFF00F` |
| 10 | 36 DIY 4 `00FF10EF` | 37 DIY 5 `00FF906F` | 38 DIY 6 `00FF50AF` | 39 Blitz `00FFD02F` |
| 11 | 40 Jump 3 `00FF20DF` | 41 Jump 7 `00FFA05F` | 42 Fade 3 `00FF609F` | 43 Fade 7 `00FFE01F` |

Die Belegung stammt aus `StepIR::code()` und `irNames`. Sie ist eine Voreinstellung. Bei abweichenden realen Codes jeweils die betroffene Taste anlernen und testen. Die Fotoanordnung allein bestätigt die Codes nicht.

## 5. Speicher und Wiederherstellung

Der Sketch setzt den 4-MiB-Flash mit dem Linkerskript `eagle.flash.4m2m.ld` voraus. Zwei 4-KiB-Sektoren im reservierten Bereich dienen als Speicher. Slot A beginnt bei `0x3F8000`, Slot B bei `0x3F9000`. Kein LittleFS oder SPIFFS einbinden oder hochladen. Passwörter und Vollsicherungen liegen unverschlüsselt vor.

| Byteposition im Datensatz V3 | Inhalt |
|---|---|
| 0 bis 175 | Kennung `0x434D5331`, laufende Nummer, Gerätepasswort, Routerdaten, Flags, Richtung, Drehzahl, Winkel, Formatnummer |
| 176 bis 211 | Name des Motor-WLANs, IR-Profil und zwei reservierte Bytes |
| 212 bis 403 | 48 eigene IR-Codes zu je vier Byte |
| 404 bis 419 | Beide Wochenpläne einschließlich Motorwerten und Lichtfarbe |
| 420 bis 431 | CRC32 über Byte 0 bis 419, Abschlussmarke `0x5CA0C33C`, Gültigkeitsfeld `0xFFFFFFFF` für aktiv oder 0 für ausgemustert |

Die Firmware prüft Größe, Speicherlayout, Werte, Prüfsumme, Abschlussmarke und Reihenfolge der Kopien. Sie markiert den alten Datensatz **vor** dem Schreiben des neuen als ausgemustert. So führt ein unterbrochener Speichervorgang nicht unbemerkt einen alten Startauftrag aus. Beim unklaren Zustand sperrt sie den Start, deaktiviert die Zeitpläne und schließt offene Zugänge. Zwei leere Slots führen zu Werkseinstellungen. Ein identischer, gesunder V3-Datensatz löst keinen weiteren Schreibvorgang aus.

V1 wird beim ersten erfolgreichen Laden umgestellt, V2 beim ersten erfolgreichen Speichern. Ein älterer Startauftrag wird bei der Übernahme verworfen. Ein erkannter Speicherfehler erscheint als `fault=1`. Bei getrennter Motorversorgung kann „Stopp“ den Datensatz erneut speichern. Bleibt der Fehler, Flashgröße und Speicheraufteilung prüfen und den Aufbau außer Betrieb lassen.

**Rückkehr zur Vorversion.** Die Datei `Flash.bin` aus der USB-Sicherung enthält 4.194.304 Byte des gesamten Flashs. Die BIN der Firmware enthält nur das Programm. Ein alter Sketch allein stellt die alten Daten nicht wieder her. Die USB-Installation bietet keine Schaltfläche für die vollständige Rücksicherung. Nur ein geprüftes vollständiges Abbild des zugehörigen Boards für die Wiederherstellung verwenden. Dabei werden auch die damaligen WLAN-Daten, Zeitpläne und gegebenenfalls Startaufträge wiederhergestellt. Die Motorversorgung bis zur Prüfung getrennt lassen. Ein Werksreset löscht die Konfiguration, behält aber die installierte Firmware bei.

## 6. Update über das Motor-WLAN

Das Web-Update ist ab Firmware 1.4.0 eingebaut. Vor einem Update den Motor stoppen, beide Zeitpläne abschalten und speichern, das IR-Lernen beenden und die Motorversorgung ausschalten. Der Controller bleibt eingeschaltet. FLASH gut drei Sekunden drücken und loslassen. **Zwölf Sekunden lösen einen Werksreset aus.** Bei offenem Motor-WLAN öffnet sich ein geschütztes Netz mit dem Zusatz `-Setup`. Für den Namen vor dem Zusatz bleiben höchstens 26 UTF-8-Byte.

Die Freigabe läuft fünf Minuten ab dem Erkennen des langen Tastendrucks. Sie gilt nur im geschützten Motor-WLAN unter `http://192.168.4.1/`. Die Firmware kontrolliert die Freigabe während der Übertragung und vor dem endgültigen Abschluss. Die Bedienseite übermittelt genau eine Datei mit der Endung `.cmu` ohne weitere Formularfelder und wartet bis zu 120 Sekunden auf die Antwort.

| Position in der CMU-Datei | Format und Wert |
|---|---|
| 0 bis 7 | Die sieben ASCII-Zeichen `CM4OTA1` und ein Nullbyte |
| 8 bis 11 | Länge des Firmwarebilds in Byte, 32 Bit Little Endian |
| 12 bis 15 | Position der ASCII-Projektkennung `CM-StepControl:NodeMCU:4M:OTA1` relativ zum Anfang der BIN, 32 Bit Little Endian |
| 16 bis 47 | SHA-256 der vollständigen BIN, 32 Binärbytes |
| Ab 48 | Unveränderte Firmwaredatei, 8.192 bis 1.048.576 Byte, durch 16 teilbar |

`make_update.py` prüft zusätzlich die ESP8266-Bildstruktur, CRC und Segmentprüfsummen. Der Controller kontrolliert unter anderem Boardaufteilung, freien Platz, Bildköpfe, Länge, Projektkennung und SHA-256. Er hält die letzten 16 Byte zurück, bis die vollständige Anfrage geprüft ist. Erst dann schließt er das Update ab. Nach einem Neustart Version und Uhr prüfen, Lichtzustand bestätigen und Zeitpläne bewusst wieder einschalten. Ein Übertragungsabbruch ist kein Nachweis über den tatsächlich gestarteten Stand.

SHA-256 erkennt Übertragungsfehler. Eine digitale Signatur oder eine Prüfung auf eine höhere Versionsnummer enthält das Format nicht. Nur bekannte, zum Gerät passende Pakete laden.

## 7. Prüfung bei Änderungen

| Geänderte Funktion | Relevante Prüfungen unter `Quellcode/` |
|---|---|
| Taster, Fahrt, HTTP und Zeitfenster | `Tests/test.sh`, `Tests/dauerlauf.py`, `Tests/zeitplan.py` |
| Einstellungen und Übernahme alter Daten | `storeqa/test.sh` |
| WLAN und Rückfall | `netqa/test.sh` |
| IR-Rahmen und Lernfenster | `irqa/test.sh` |
| Updateformat, Abbruch, Speicherfehler | `updateqa/test.sh` mit der erzeugten CMU-Datei als Argument |
| USB-Sicherung und Installationsablauf | Go-Tests in `Setup/` und `Einzelsetup/` |

Die Modelle prüfen die Programmlogik. Den Aufbau anschließend kontrolliert mit dem realen Motor und seiner Last, dem eigenen Router, der IR-Box und dem verwendeten USB-Adapter prüfen. Besonders aussagekräftig sind eine überwachte Fahrt mit unterbrochener Browserverbindung, ein autonomer Dauerlauf mit geschlossenem Browser und ein eigener Zeitplan über Mitternacht.
