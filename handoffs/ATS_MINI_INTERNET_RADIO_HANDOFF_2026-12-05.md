# ATS Mini V4 – Internet Radio Handoff
**Stand:** 05.12.2026  
**Projekt:** ATS Mini V4 by 13HN2709  
**Repository:** `firetvstick2k2-afk/ats-mini-dev`  
**Arbeitsbranch:** `development`  
**Status:** Zukunftsvorhaben – Analyse und eigene Implementierung erst nach Abschluss von JS8-NORMAL

## 1. Reihenfolge / Projektentscheidung

- Zuerst JS8-NORMAL auf dem ATS Mini fertigstellen und praktisch validieren.
- Danach Internet Radio als nächste geplante Funktion untersuchen und entwickeln.
- Diamond Radio ATS Mini v1.1.0 / Build 12 dient als technische Referenz, weil es auf dem vorhandenen ATS Mini ohne Hardware-Modifikation erfolgreich getestet wurde.
- Keine ungeprüfte Übernahme fremder Firmware oder geschlossener Implementierung. Ziel ist eine eigene, sauber integrierte Lösung passend zur ATS-Mini-V4-Architektur.

## 2. Praxistest – Diamond Radio v1.1.0 / Build 12

**Vom Nutzer am 05.12.2026 bestätigt:**
- Internet Radio startet und gibt einen Stream wieder.
- Auf dem Display war der Sender **„Dorozhnoe Tikhvin“** zu sehen.
- Angezeigter WLAN-Wert beim Test: **−69 dBm**.
- Die Wiedergabe funktionierte auf der vorhandenen Hardware, ohne Hardware-Modifikation.
- Während der Wiedergabe wurde ein leichtes bzw. geringfügiges Rauschen wahrgenommen. Ursache noch unbekannt; nicht als bestätigter Firmware- oder Hardwarefehler bewerten.
- Laut Diamond-Radio-Anleitung soll die Teleskopantenne während des Internet-Radio-Betriebs entfernt werden, um mögliche Störungen durch lokale Radio-/UKW-Signale zu reduzieren. Für normalen Radioempfang wird sie wieder angeschraubt.
- Der Nutzer beobachtete das leichte Rauschen im laufenden Stream. Es ist noch nicht geklärt, ob es bei abgezogener Antenne ebenfalls auftritt oder aus Netzwerk, Decoder, Audioausgabe, Versorgung oder HF-Einstrahlung stammt.

**Anleitung / Release-Informationen aus den bereitgestellten Screenshots:**
- 119 eingebaute Stationen.
- Sieben Sprachgruppen: Arabisch, Englisch, Türkisch, Russisch, Deutsch, Französisch und Italienisch.
- Zusätzliche Browser-Auswahl für BBC World Service und All Languages.
- Favoriten können über das Wiedergabe-Aktionsmenü hinzugefügt/entfernt und auf dem Radio gespeichert werden.
- Bis zu 16 eigene MP3-Stationen; Verwaltung über die lokale Radio-Webseite unter `http://RADIO-IP/iradio` (RADIO-IP durch die vom Gerät angezeigte Adresse ersetzen).
- Verbesserungen für Buffering, Reconnect und Erholung nach kurzen Stream-Unterbrechungen.
- Laut Anleitung muss WLAN mit aktivem Internetzugang verbunden sein; `Settings → WI-FI DEMAND → OFF` setzen, da Internet Radio eine kontinuierliche Verbindung benötigt.
- Bedienung laut Anleitung: `MENU → INTERNET RADIO`; Gruppe auswählen und öffnen; Sender auswählen und starten. Während Wiedergabe: Drehen = Lautstärke, Einzelklick = Senderliste, langes Drücken = Internet-Radio-Aktionen.
- Aktionsmenü enthält Senderlisten/-gruppen, Favoriten, Stream-Informationen, lokale FM-Auswahl und Exit.

## 3. Statische Firmware-Analyse der bereitgestellten BIN

**Untersuchte Datei:** `diamond-mini-8mb (4).bin`  
**Dateigröße:** ca. 2,2 MiB (2,26 MB laut Dateisystemanzeige)  
**Dateityp:** ESP-IDF application image für ESP32-S3  
**Wichtige Einschränkung:** Statische String-/Header-Analyse, kein Quellcode-Recovery und keine dynamische Laufzeitmessung. Strings sind Indizien, nicht automatisch Beweis für konkrete Task- oder Datenflussarchitektur.

### Direkt aus dem Firmware-Image auslesbar
- Projektname: `diamond_mini`
- Firmware-Version: `1.1.0`
- Build-Zeitstempel: `Dec 4 2026 06:07:07`
- ESP-IDF-Version: `v5.5.5-dirty`
- Zielplattform: ESP32-S3
- Eingebettete Hinweise auf MPEG/MP3-Wiedergabe:
  - `BUFFERING MP3`
  - `UNSUPPORTED MPEG AUDIO`
  - `NOT AN MP3 STREAM`
- Playlist-Erweiterungen/Erkennung:
  - `.m3u`, `.m3u8`, `.pls`, `scpls`
- Stream-Metadaten:
  - `icy-metaint`
  - `StreamTitle=`
- Reconnect-/Fehlertexte:
  - `RECONNECTING`
  - `TRYING ALTERNATE`
  - `RECEIVER AUDIO ERROR`
- Interne Kennungen:
  - `diamond_iradio_net`
  - `diamond_iradio_out`
- In eingebetteten Third-party notices wird MP3 decoding mit **minimp3 / CC0** bezeichnet.
- Im eingebetteten Device-Webinterface steht: **“Internal-memory receiver build. No PSRAM required.”**
- Es sind zugleich ESP-IDF-PSRAM-Komponenten und PSRAM-Symbole im Image enthalten. Die Aussage „No PSRAM required“ bezieht sich daher auf den beschriebenen Receiver-Build bzw. dessen Laufzeitbedarf, nicht darauf, dass die Firmware keinerlei PSRAM-Unterstützung enthält oder dass alle Firmware-Funktionen ohne PSRAM auskommen.

### Plausible Hinweise – noch nicht bewiesen
- `diamond_iradio_net` und `diamond_iradio_out` deuten auf getrennte Netzwerk- und Audio-Ausgabekomponenten hin. Ob dies getrennte FreeRTOS-Tasks, Queues oder nur Modul-/Logging-Namen sind, ist nicht nachgewiesen.
- MP3 ist der klar erkennbare Ziel-/Unterstützungsfall des Internet-Radio-Receivers. Aus den Strings allein lässt sich keine vollständige Liste unterstützter Container, Bitraten oder Samplingraten ableiten.
- Playlist- und ICY-Metadaten-Unterstützung sind durch entsprechende Kennungen plausibel; der genaue Parser-/Streaming-Ablauf bleibt unbekannt.
- Buffering, alternative Stream-Versuche und Reconnect-Verhalten sind durch Meldungen erkennbar; konkrete Buffergrößen, Timeout-Werte, Retry-Strategie und Speicheraufteilung sind noch unbekannt.
- Der Vermerk „No PSRAM required“ ist ein wertvoller Hinweis für ein RAM-sparsames Design. Tatsächlicher freier Heap und Minimum-Free-Heap werden im eingebetteten Device-Webinterface als Laufzeitwerte dargestellt, sind aus dieser statischen Analyse aber nicht bekannt.

## 4. Offene Analysefragen

1. Wie wird der HTTP/HTTPS-Stream geöffnet und kontinuierlich gelesen?
2. Welche Netzwerk- und Audio-Komponenten/Tasks, Queues oder Ringbuffer werden verwendet?
3. Welche Buffergrößen und Schwellenwerte werden für Prebuffering und laufende Wiedergabe verwendet?
4. Wie wird MP3 dekodiert (minimp3 ist als Third-party-Komponente genannt; genaue Einbindung und Konfiguration offen)?
5. Wie werden dekodierte PCM-Daten an den Audio-Ausgabepfad übergeben?
6. Welche Audio-Hardware-/Peripherieschnittstelle wird verwendet und mit welchen Parametern?
7. Wie funktionieren Playlist-Auflösung, Redirects, HTTPS, ICY-Metadaten und alternative Stream-Adressen?
8. Wie sind Reconnect, Timeout, Retry und Stream-Abbruch behandelt?
9. Welche Heap-/Stack-Anforderungen bestehen während des Betriebs? Ist PSRAM für den Receiver tatsächlich entbehrlich?
10. Woher stammt das beim Praxistest hörbare leichte Rauschen? Vergleichstests mit Antenne ab/angeschraubt, verschiedenen Sendern, Lautstärke und möglichst lokaler/anderer Audioquelle sind erforderlich.

## 5. Geplanter ATS-Mini-V4-Entwicklungsweg nach JS8-NORMAL

- Zuerst bestehende ATS-Mini-V4-Audioausgabe, WLAN-Verwaltung, Speichergrenzen und Nebenläufigkeit prüfen.
- Eine isolierte Internet-Radio-Komponente entwerfen; bestehende Empfangs-/Demodulatorpfade nicht beeinträchtigen.
- MP3-Stream-Verarbeitung, begrenzte Pufferung und kontrollierte Reconnect-Logik planen.
- Ressourcenbedarf auf dem konkreten ESP32-S3-Gerät messen; keine PSRAM-Freiheit voraussetzen, bevor sie auf unserer Firmware-/Hardwarekombination nachgewiesen ist.
- Audioqualität und mögliche HF-/Versorgungs-/Software-Störquellen gezielt testen.
- Erst nach Architekturprüfung und Testplan mit Implementierung beginnen.

## 6. Validierungsstatus

- [x] Diamond Radio Internet Radio auf ATS Mini ohne Hardware-Modifikation praktisch gestartet.
- [x] Senderwiedergabe „Dorozhnoe Tikhvin“ beobachtet.
- [x] Leichtes Rauschen als Beobachtung dokumentiert.
- [x] Diamond-Anleitung und Release-Funktionsumfang aus Nutzer-Screenshots dokumentiert.
- [x] Firmware-Header und ausgewählte Strings statisch untersucht.
- [ ] Ursache des leichten Rauschens geklärt.
- [ ] Tatsächliche Task-/Queue-/Ringbuffer-Architektur ermittelt.
- [ ] Puffergrößen, Decoder-Konfiguration und Audio-Ausgabepfad ermittelt.
- [ ] Speicher- und Laufzeitverhalten auf ATS Mini V4 gemessen.
- [ ] Eigene ATS-Mini-V4-Implementierung geplant und implementiert.

**Nächster Meilenstein:** JS8-NORMAL abschließen. Danach dieses Handoff wieder aufnehmen und Diamond-Radio-Internetradio als technische Referenz vertiefen.


## 7. Zusätzliche Live-Beobachtungen – Stream-Info und Change Local FM

**Vom Nutzer während weiterer Tests beobachtet:**

### Stream-Informationen – Sender RNZ National
- Sender: **RNZ National**
- Status: PLAYING
- Angezeigte lokale FM-Frequenz: **63.58 MHz**
- MP3-Bitrate: **64 kbps**
- Samplingrate laut Display: **24.000 Hz (24 kHz)**
- Lautstärke: 20
- Angezeigter Buffer: **4814 ms**
- Reconnects: **0**
- Underruns zunächst: **2**, später während fortgesetzter Wiedergabe auf **6** gestiegen.
- Noch nicht geklärt, ob die Underruns hörbare Aussetzer verursachen oder ob sie sich auf die wahrgenommene leichte Rauschkulisse auswirken.

### Funktion „Change Local FM“
- Im Internet-Radio-Aktions-/Einstellungsmenü gibt es die Funktion **Change Local FM**.
- Nach Auswahl wird keine weitere Frequenzliste angezeigt; stattdessen ändert sich die Local-FM-Frequenz im Stream-Infofenster.
- Die Umstellung dauert nach Nutzerbeobachtung ungefähr **2–3 Sekunden**.
- Der Internet-Radio-Stream scheint dabei weiterzulaufen.
- Nach der Frequenzänderung verändert sich das hörbare Rauschen: je nach gewählter Frequenz ist es anschließend stärker oder schwächer.
- Der Nutzer beobachtet damit einen zeitlichen und frequenzabhängigen Zusammenhang zwischen der Local-FM-Einstellung und dem Rauschen im laufenden Internet-Radio.

### Antennenhinweis / mögliche Erklärung
- Für den Internet-Radio-Betrieb soll die Teleskopantenne laut Anleitung **abgeschraubt** werden, um mögliche HF-Einstrahlung bzw. Störungen durch den normalen Radioempfang zu reduzieren.
- Die frequenzabhängige Änderung des Rauschens nach „Change Local FM“ könnte darauf hindeuten, dass der FM-Tuner bzw. ein FM-bezogener Signalpfad während des Internet-Radio-Betriebs weiterhin aktiv ist oder Einfluss auf den Audiopfad hat.
- Dies ist ausdrücklich nur eine **Arbeitshypothese**. Die Anzeige könnte auch lediglich eine virtuelle/gespeicherte Frequenzzuordnung ändern. Weder ein parallel aktiver Tuner noch eine konkrete HF-Einkopplung ist bislang nachgewiesen.
- Der Zusammenhang zwischen Antennenanschluss, Local-FM-Frequenz und Rauschen muss mit kontrollierten Vergleichstests überprüft werden.

### Konsequenzen für unsere spätere Analyse
1. Prüfen, ob beim Internet-Radio der SI4732/FM-Tuner tatsächlich weiter abgestimmt wird oder ob „Local FM“ nur einen Anzeigewert setzt.
2. Beobachten, ob sich die Rauschänderung unmittelbar nach Frequenzwechsel reproduzieren lässt und ob sie mit Antenne abgeschraubt bestehen bleibt.
3. Underrun-Zähler über längere Wiedergabe beobachten und mit hörbaren Aussetzern vergleichen.
4. Bufferanzeige (4814 ms) und Zählerstände mit unterschiedlichen Sendern/Bitraten vergleichen.
5. Audioausgabe und FM-Empfangspfad in der eigenen Implementierung möglichst sauber voneinander isolieren.

**Wichtig:** Die angezeigten 4814 ms sind eine vom Gerät gemeldete Buffer-Zeit. Daraus allein lässt sich keine konkrete RAM-Puffergröße in Bytes ableiten.
