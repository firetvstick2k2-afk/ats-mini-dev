# WLAN-, NTP-, Status-Popup- und FT8-Audit

Stand: 22.12.2026  
Repository: `firetvstick2k2-afk/ats-mini-dev`  
Arbeitsbranch: `development`  
Status: Quellcode-Audit, noch keine Firmwareänderung

## Verbindliche Leitplanken

- [x] Ausschließlich `development` verwenden; `main` bleibt unangetastet.
- [x] Vorhandene FT8-Decoder-Algorithmen nicht verändern.
- [x] Keine Builds, GitHub Actions oder Flash-Vorgänge durch diese Arbeit starten.
- [ ] Änderungen erst nach vollständiger Prüfung der Abhängigkeiten umsetzen.
- [ ] Nach jeder Implementierung Quellcodeprüfung dokumentieren; Hardwaretest bleibt Aufgabe des Benutzers.

## 1. WLAN-Verbindungsaufbau

Geprüfte Datei: `ats-mini/Network.cpp`

- [x] Beim Start wird `netInit(wifiModeIdx)` aufgerufen; der gespeicherte WLAN-Modus wird somit grundsätzlich wiederhergestellt.
- [x] Der Hostname ist `mini-os`; mDNS wird als `mini-os.local` eingerichtet.
- [x] Bei erfolgreicher Verbindung zeigt der bestehende Status SSID, IP-Adresse und `mini-os.local`.
- [x] Der vorhandene Verbindungsversuch verwendet bis zu 30 Sekunden `WiFiMulti`-Wartezeit.
- [x] `wifiConnect()` ruft `drawScreen()` auf und wartet anschließend synchron in einer Schleife. Der Ablauf ist damit nicht nicht-blockierend.
- [ ] Prüfen, wie die Radio-Ansicht während des gesamten Start-/Reconnect-Vorgangs zuverlässig sichtbar bleibt.
- [ ] WLAN-Verbindungszustände (Start, Verbinden, Erfolg, Fehler/Timeout, Abbruch) als nicht-blockierenden Ablauf entwerfen.
- [ ] Webserver und mDNS erst passend zum erreichten Verbindungszustand starten; bestehende AP-/AP+STA-Modi erhalten.

## 2. NTP und UTC

Geprüfte Dateien: `ats-mini/Network.cpp`, `ats-mini/Utils.cpp`, `ats-mini/ats-mini.ino`

- [x] System-Zeitzone wird beim Setup auf UTC gesetzt (`TZ=UTC0`).
- [x] `ntpSyncTime()` synchronisiert nur bei `WL_CONNECTED`.
- [x] `netInit()` versucht nach WLAN-Verbindung bis zu zehnmal NTP mit jeweils 500 ms Pause.
- [x] Im Hauptloop ist ein regelmäßiger NTP-Prüfzyklus von 60 Sekunden definiert.
- [x] Die interne Uhr unterscheidet zwischen gültiger Systemzeit (`clockAvailable()`) und lokal dargestelltem UTC-Offset.
- [ ] NTP-Warte-/Erfolgs-/Fehlerzustände sichtbar machen, ohne den Hauptloop zu blockieren.
- [ ] Prüfen, ob die regelmäßige NTP-Aktualisierung nach dem Start tatsächlich wie vorgesehen ausgeführt wird und ob sie während FT8 erreichbar bleiben muss.
- [ ] UTC-Offset-Persistenz nach Neustart und manuelle Datum-/Uhrzeiteingabe am Gerät verifizieren.

## 3. FT8-Einstiege und Decoder-Service

Geprüfte Dateien:
- `ats-mini/src/ftx/FtxUi.cpp`
- `ats-mini/src/ftx/AmberwaveFtxUi.cpp`
- `ats-mini/src/ftx/FtxDecoderService.cpp`

- [x] Beide FT8-Oberflächen prüfen vor dem Start, ob eine gültige UTC-Zeit verfügbar ist (bei Original-FT8 zusätzlich abhängig von der Offline-Signal-Sync-Einstellung).
- [x] Beide FT8-Einstiege sichern den bisherigen WLAN-Modus, rufen `netStop()` auf und stellen das Netzwerk beim Verlassen wieder her.
- [x] Beide rufen den Decoder-Service mit `wifiOff=true` auf.
- [x] `FtxDecoderService::enter()` lehnt den Start ab, wenn `wifiOff` nicht wahr ist.
- [x] Beide Varianten verwenden den gemeinsamen Audio-Capture-Pfad; der Experimental-Einstieg nutzt den Experimental-Engine-Adapter.
- [ ] Technisch klären, ob WLAN nur vor FT8 zum NTP-Sync benötigt wird oder ob die Synchronisierung während des Empfangs weiterlaufen muss.
- [ ] Falls WLAN während FT8 aktiv bleiben soll: Auswirkungen auf Audio-Capture, ADC, Worker-Task, Timing, Speicher und Funkstörungen untersuchen, bevor die `wifiOff`-Vertragsbedingung geändert wird.
- [ ] Beide FT8-Einstiege und den Service konsistent anpassen, falls die technische Prüfung eine Änderung rechtfertigt.
- [ ] Keine Änderungen an den eigentlichen FT8-Decodieralgorithmen.

## 4. Statusmeldungen und Lautstärke-Popup

Geprüfte Dateien: `ats-mini/Utils.cpp`, `ats-mini/Draw.cpp`, `ats-mini/Menu_german.cpp.src`, `ats-mini/ats-mini.ino`

- [x] Gemeinsame Statusverwaltung mit `statusShow()` und zeitgesteuertem Ablauf über `statusTick()` vorhanden.
- [x] `drawStatus()` stellt zwei Statuszeilen dar.
- [x] Ein zentriertes Quick Menu mit Volume-Einstieg existiert.
- [x] Eine eigene Lautstärke-Popup-Zeichnung (`drawVolumePopup()`) ist vorhanden.
- [ ] Vollständigen Eingabe-/Zeichen-/Timeout-Lebenszyklus von `CMD_VOLUME` nachverfolgen.
- [ ] Prüfen, ob Encoder-Drehung die Lautstärke sofort anwendet und ob der Rücksprung zur vorherigen Radioansicht zuverlässig erfolgt.
- [ ] Bestehende Statusanzeige möglichst wiederverwenden, statt ein zweites Popup-System einzuführen.
- [ ] Einheitliches, gut sichtbares Feedback für WLAN, NTP und längere Aktionen definieren.

## 5. Menü Datum/Uhrzeit und UTC-Offset

Geprüfte Datei: `ats-mini/Menu_german.cpp.src`

- [x] Zeichnen der Datum-/Uhrzeit- und UTC-Offset-Popups ist vorhanden.
- [x] Die UTC-Offset-Auswahl und die Datum-/Uhrzeit-Felder besitzen eigene Menükommandos.
- [ ] Vollständige Navigation vom Einstellungsmenü in beide Untermenüs und zurück prüfen.
- [ ] Speichern, Laden und Neustart-Persistenz für UTC-Offset und manuelle Zeit nachvollziehen.
- [ ] Hardwareprüfung bleibt offen; vorhandene Draw-/Handler-Funktionen beweisen allein noch keine funktionierende Bedienung.

## Nächste Arbeitsschritte

1. [ ] `CMD_VOLUME` vom Encoder-Klick bis zur Rückkehr auf die Radioansicht vollständig nachverfolgen.
2. [ ] Status-Overlay und Refresh-/Timeout-Verhalten im Hauptloop prüfen.
3. [ ] NTP-Prüfzyklus im Hauptloop und dessen Verhalten bei WLAN-Ausfall/FT8 prüfen.
4. [ ] UTC-Offset- und manuelle Datum-/Zeit-Speicherpfade einschließlich aller drei Menüsprachen prüfen.
5. [ ] Erst danach einen nicht-blockierenden WLAN-/NTP-Zustandsablauf und die FT8-WLAN-Strategie implementieren.
6. [ ] Nach Änderungen dieses Dokument und `DEVELOPMENT_HANDOFF.md` aktualisieren.

## Verifikation

- Quellcode auf Branch `development` geprüft.
- Keine Firmwaredatei geändert.
- Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest gestartet.
- `main` wurde nicht verändert.


## 6. Vergleich mit offizieller ATS-Mini-Original-Firmware

Referenz: `esp32-si4732/ats-mini`, Branch `main` (Quellcode-Stand beim Audit am 22.12.2026). Geprüfte Dateien: `ats-mini/Network.cpp`, `ats-mini/Utils.cpp`, `ats-mini/ats-mini.ino`, `ats-mini/Menu.cpp`, zusätzlich offizielle Dokumentation und Changelog.

### Architektur und Ablauf

- [x] Die Original-Firmware verwaltet WLAN mit einer expliziten Zustandsmaschine: `Idle`, `Scanning`, `Probing`, `Connecting`, `Dhcp`, `Retry`, `Online`.
- [x] `netInit(wifiModeIdx)` wird am Ende der Geräteinitialisierung aufgerufen. Es startet den Verbindungsablauf, wartet aber nicht synchron auf das Ergebnis.
- [x] `netTickTime()` ist für den Fortschritt im Hauptloop zuständig. Auch die vom Netzwerk-Callback gemeldete NTP-Synchronisierung wird dort in den Haupttask übernommen.
- [x] WLAN scannt gespeicherte Netzwerke, ordnet gefundene APs nach Signalstärke, kann versteckte Netzwerke prüfen und trennt Association und DHCP als eigene Phasen.
- [x] Verbindungsversuche haben eigene Zeitgrenzen (u. a. 5 Sekunden pro Versuch, bis zu 10 Sekunden DHCP und 30 Sekunden Gesamtzeit) sowie einen Retry-Pfad.
- [x] Erst nach bestätigter Verbindung richtet `wifiConnected()` SNTP ein, aktiviert die automatische Wiederverbindung und zeigt entweder den Verbindungsstatus mit SSID/IP/Hostname oder den NTP-Synchronisierungsstatus.
- [x] SNTP meldet die erfolgreiche Zeitsynchronisierung über einen Callback. Der Callback setzt nur ein atomares Signal; `netTickTime()` verarbeitet anschließend die Uhr im Haupttask.
- [x] Der reine Sync-Modus (`NET_SYNC`) beendet WLAN nach erfolgreicher Synchronisierung und meldet „Time synchronized“. Normale verbundene WLAN-Modi bleiben online.
- [x] Ein NTP-Timeout von bis zu 45 Sekunden berücksichtigt Startverzögerung und Fallback auf weitere Zeitserver.
- [x] Die aktuelle Original-Changelog-Version 2.51 (19.12.2026) dokumentiert einen zusätzlichen Fix für unterbrochene WLAN-Verbindungen beim Setup und längere DHCP-Zeit für die IP-Vergabe.

### Uhr und UTC-Offset

- [x] Die Original-Firmware hält die Systemuhr in UTC (`TZ=UTC0`).
- [x] UTC-Offset wird separat auf die Anzeige angewendet. Dadurch wird die Systemzeit nicht in lokale Zeit umgestellt und UTC bleibt als gemeinsame Zeitbasis verfügbar.
- [x] Die Offset-Tabelle umfasst Viertelstundenwerte einschließlich Sonderoffsets wie UTC+5:45 und UTC+8:45.
- [x] Das Datum-/Uhrzeit-Menü dient der manuellen Eingabe von UTC-Datum und UTC-Uhrzeit; die Bedienung wird in der Original-Bedienungsanleitung beschrieben.
- [x] Die Original-Changelog-Historie dokumentiert getrennt NTP/RDS-CT-Zeitsynchronisierung, manuelle Offline-Zeiteingabe und die Anwendung des UTC-Offsets auf die angezeigte Zeit.
- [ ] Im Dev-Fork die vollständigen Persistenz- und Menüpfade mit der Originalimplementierung Zeile für Zeile vergleichen.

### Statusanzeige

- [x] Die Original-Firmware verwendet ebenfalls das gemeinsame `statusShow()`/`statusTick()`-System.
- [x] Statusänderungen markieren die Anzeige als dirty; der Hauptloop kann daraufhin neu zeichnen. Zeitbegrenzte Meldungen werden über `statusTick()` entfernt.
- [x] Verbindungs- und NTP-Status sind in denselben Statuskanal eingebunden, nicht als separate blockierende WLAN-Bildschleife.

### Unterschiede zum aktuellen ATS-Mini-Dev-Fork

- [x] Der Dev-Fork besitzt bereits Statusmeldungen und eine WLAN-/NTP-Grundfunktion, verwendet im geprüften Stand aber einen synchronen `wifiConnect()`-Ablauf mit Warte-/Retry-Schleifen.
- [x] Der Original-Firmware-Fork hat die WLAN-Logik seitdem deutlich weiterentwickelt: Zustandsmaschine, asynchroner Scan, Hidden-AP-Probing, getrennte DHCP-Phase, Retry, SNTP-Callback und eigener NTP-Timeout.
- [x] Die offizielle Original-Firmware hat in Version 2.46 die NTP-Server-/Intervallstrategie verbessert: `atsmini.pool.ntp.org`, bis zu 45 Sekunden für Sync Only und Synchronisierung alle vier Stunden im verbundenen Modus. Der aktuelle Network.cpp-Stand verwendet diese Strategie.
- [ ] Nicht den gesamten Original-Network.cpp blind kopieren: AP-/Hostname-/Webserver-Integration, Dev-Fork-Funktionen und Hardware-/Framework-Versionen müssen einzeln abgeglichen werden.
- [ ] Vor jeder Übernahme die Abhängigkeiten und API-Versionen vergleichen; besonders `WiFi.STA.connected()`, ESP-SNTP-Callbacks, atomare Flags, mDNS und bestehende Netzwerkmodi.
- [ ] FT8-WLAN-Strategie separat entscheiden. Die Original-Firmware enthält keinen FT8-Decoder-Service mit der Dev-Fork-Vertragsbedingung `wifiOff=true`; daraus folgt keine direkte Aussage, dass WLAN während FT8 problemlos aktiv bleiben kann.

### Empfohlene Übernahmereihenfolge

1. [ ] Originale Netzwerk-Zustandsmaschine als Architekturvorlage übernehmen und an die Dev-Fork-APIs anpassen.
2. [ ] Boot-Reihenfolge beibehalten: Funkgerät/UI initialisieren, gespeicherte Netzwerkparameter laden, Radioansicht zeichnen, WLAN-Scan/Verbindung im Hauptloop fortschreiben.
3. [ ] UTC als interne Zeitbasis erhalten; Offset ausschließlich bei Anzeige/Kalenderberechnung anwenden.
4. [ ] SNTP-Erfolg über Thread-sicheres Signal an den Haupttask melden; keine Display-/Radiozustände aus dem Wi-Fi-Event-Callback verändern.
5. [ ] Sync-Only und dauerhaft verbundene Modi sauber unterscheiden.
6. [ ] Statusmeldungen für Verbinden, DHCP, verbunden (SSID/IP/Hostname), NTP-Sync, Erfolg, Fehler und Retry an den bestehenden Statuskanal anschließen.
7. [ ] Erst nach stabiler Netzwerk-/Zeitbasis FT8-Integration untersuchen und testen; Decoderalgorithmen unangetastet lassen.

## 7. Offizielle Referenzen

- Original-Repository: https://github.com/esp32-si4732/ats-mini
- Original-Network.cpp: https://github.com/esp32-si4732/ats-mini/blob/main/ats-mini/Network.cpp
- Original-Utils.cpp: https://github.com/esp32-si4732/ats-mini/blob/main/ats-mini/Utils.cpp
- Original-Menu.cpp: https://github.com/esp32-si4732/ats-mini/blob/main/ats-mini/Menu.cpp
- Original-Changelog: https://github.com/esp32-si4732/ats-mini/blob/main/CHANGELOG.md
- Benutzerhandbuch (Datum/Uhrzeit, UTC-Offset, NTP): https://esp32-si4732.github.io/ats-mini/manual.html

## Ergänzte Verifikation

- Offizielle Original-Firmware auf Branch `main` ausschließlich lesend untersucht; keine Änderungen am Original-Repository.
- Dev-Fork weiterhin ausschließlich auf Branch `development`.
- Keine Firmwaredatei geändert; nur dieses Audit-Dokument ergänzt.
- Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest gestartet.
- `main` im Dev-Fork wurde nicht verändert.


## Einordnung des Fork-Verhältnisses (Nutzerklärung vom 22.12.2026)

- [x] ATS Mini Dev ist ein direkter Fork der originalen ATS Mini OS-Firmware; zusätzliche Funktionen wurden im Dev-Fork ergänzt.
- [x] Beide Codebasen sind gleichwertige Referenzen für Architektur- und Implementierungsvergleiche. Die Original-Firmware ist kein unabhängiges oder nur entfernt verwandtes Projekt.
- [x] Vor jeder Übernahme konkrete Revisionen, Dev-Erweiterungen, Bibliotheks-/Framework-Versionen und API-Kompatibilität prüfen.
- [x] Keine pauschale Dateiüberschreibung: Änderungen gezielt integrieren und vorhandene Dev-Funktionen erhalten.

## Dokumentations- und Teststatus

- [x] Fork-Beziehung gemäß Nutzerklärung ergänzt.
- [x] Ausschließlich Branch `development` bearbeitet.
- [x] Original-Repository nur lesend verwendet.
- [x] Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest gestartet.
- [ ] Lautstärke-Popup-Lebenszyklus und vollständige Datum-/Zeit-Menünavigation abschließen.
- [ ] Nicht-blockierende WLAN-/NTP-Umsetzung nach vollständigem Abhängigkeitsvergleich vorbereiten.


## Ergänzende Detailprüfung: Volume und manuelle UTC-Zeit (22.12.2026)

### Lautstärke-Popup

- [x] Kurzer Encoder-Klick aus der Radioansicht setzt `currentCmd = CMD_VOLUME`.
- [x] Encoder-Drehung wird in `doSideBar()` an `doVolume(enca)` weitergereicht.
- [x] `doVolume()` begrenzt den Wert auf 0..63 und ruft unmittelbar `rx.setVolume(volume)` auf. Die Lautstärke wird somit während der Drehung direkt angewendet.
- [x] `clickVolume()` setzt `currentCmd = CMD_NONE`; ein weiterer Klick schließt das Popup und kehrt zur Radioansicht zurück.
- [ ] Im geprüften allgemeinen Encoder-/Hauptloop-Pfad ist noch kein dedizierter Inaktivitäts-Timeout für `CMD_VOLUME` nachgewiesen. Das gewünschte automatische Schließen nach dem Drehen ist daher noch offen.
- [ ] Vor Implementierung prüfen, wie ein Timeout mit `elapsedCommand`, kurzen/ langen Encoder-Klicks und den anderen Sidebar-Menüs zusammenspielt. Keine globale Timeout-Änderung, die andere Menüs unbeabsichtigt schließt.

### Manuelle Datum-/Uhrzeiteingabe

- [x] Beim Öffnen initialisiert `dateTimeInit()` die Felder aus der aktuellen UTC-Systemzeit, sofern `clockAvailable()` wahr ist.
- [x] Die Datum-/Uhrzeitmaske erlaubt Jahr, Monat, Tag, Stunde und Minute; Sekunden werden beim Öffnen übernommen und bleiben im gezeigten Handler unverändert.
- [x] Die Eingabe wird als UTC interpretiert; die Anzeige kennzeichnet sie ausdrücklich mit `(UTC)`.
- [x] Nach Auswahl von „SPEICHERN“ validiert `clockUTCDateTimeToEpoch()` die Kalenderfelder und setzt die Systemzeit mit `clockSetEpoch()`.
- [x] Der geprüfte `clickDateTime()`-Pfad schreibt die manuell gesetzte Zeit nicht in Preferences. Er setzt die laufende Systemzeit; eine dauerhafte Speicherung der Uhrzeit über Neustart ist damit nicht belegt.
- [x] `utcOffsetIdx` wird dagegen unter dem Schlüssel `UTCOffset` in den Settings gespeichert und beim Laden wiederhergestellt.
- [ ] Prüfen, ob ein Neustart die Zeit aus NTP/RDS-CT erneut bezieht und wie eine manuell gesetzte Zeit ohne Netzwerk behandelt wird.
- [ ] Navigation zwischen Datum-/Uhrzeit- und UTC-Offset-Menü am Gerät testen; Quellcode allein bestätigt keine Hardware-Bedienbarkeit.

### Aktualisierter technischer Status

- [x] Hauptloop ruft `ntpSyncTime()` im 60-Sekunden-Zyklus sowie `netTickTime()`, `clockUpdate()` und `statusTick()` auf.
- [x] Settings-Persistenz für WLAN-Modus und UTC-Offset ist im geprüften `Storage.cpp` Save-/Load-Pfad vorhanden.
- [ ] WLAN-Verbindungsablauf in einen nicht-blockierenden Zustandspfad überführen, ohne AP-/STA-/Webserver-Funktionen des Dev-Forks zu verlieren.
- [ ] NTP-Zustand und Statusmeldungen in denselben Haupttask-Statuskanal integrieren.
- [ ] FT8-WLAN-Abschaltung erst nach Prüfung der Audio-/ADC-/Task-Abhängigkeiten neu bewerten.

Verifikation: Nur Quellcode gelesen und diese Dokumentation ergänzt. Keine Firmwaredatei geändert; kein Build, keine Actions, kein Flash und kein Hardwaretest.


## 8. Verbindliche Bedienentscheidung: Lautstärke-Popup (22.12.2026)

- [x] Nutzerablauf bestätigt: Menü öffnen → Lautstärke wählen → Popup bleibt sichtbar → Encoder drehen und Lautstärke wird unmittelbar angewendet → Encoder-Klick bestätigt „Back to Layout“.
- [x] Kein automatisches Schließen, kein Inaktivitäts-Timeout und kein selbstständiger Rücksprung. Das Popup muss auch während längerer Gesprächspausen auf Kurzwelle geöffnet bleiben.
- [x] Begründung: Der Nutzer wartet bei unterbrochenen Funkgesprächen auf den nächsten Sprachbeitrag und regelt erst dann die Lautstärke. Ein automatisches Schließen würde unnötige erneute Menünavigation erzwingen.
- [x] Die vorhandene Encoder-Klick-Bestätigung (clickVolume() setzt currentCmd = CMD_NONE) entspricht diesem Bedienkonzept; die Lautstärke wird durch doVolume() sofort über rx.setVolume(volume) gesetzt.
- [x] Punkt „Timeout-/Popup-Lebenszyklus weiter untersuchen“ entfällt; das Verhalten ist eine bewusste UX-Entscheidung und kein Fehler.


## 9. Vertiefter Architekturvergleich WLAN/NTP – 22.12.2026

### Aktueller Dev-Fork

- [x] Network.cpp verwendet WiFiMulti und eine synchrone Schleife in wifiConnect(); die Schleife kann bis zu WIFI_MULTI_TOTAL_TIMEOUT (30 Sekunden) laufen und enthält zusätzliche Wartezeiten.
- [x] netTickTime() verarbeitet im aktuellen Dev-Fork im Wesentlichen den verzögerten Verbindungswunsch und otaTick(); die eigentliche WLAN-Verbindung läuft anschließend synchron in netInit()/wifiConnect().
- [x] Dev initialisiert NTPClient über WiFiUDP mit pool.ntp.org. ntpSyncTime() ruft ntpClient.update() auf und setzt bei verfügbarer Zeit clockSetEpoch().
- [x] Dev startet Webserver und mDNS nach netInit(); AP-only und AP+STA werden unterstützt. Diese Funktionen müssen bei einer Architekturänderung erhalten bleiben.
- [x] Dev hat eigene Webserver-Routen, Login-Konfiguration, Remote-Steuerung, Scanner-/Spectrum-Endpunkte, Upload-/OTA- und Diagnosefunktionen in Network.cpp. Network.cpp ist daher kein isoliertes WLAN-Modul.

### Original-Firmware

- [x] Original verwendet NetState (Idle, Scanning, Probing, Connecting, Dhcp, Retry, Online) und führt den Verbindungsfortschritt über netTickTime() fort.
- [x] Scan, optionale Hidden-SSID-Erkennung, Association und DHCP sind getrennte Schritte mit eigenen Zeitgrenzen.
- [x] Nach bestätigter Verbindung richtet wifiConnected() ESP-SNTP ein (configTime, Sync-Callback, vierstündiges Intervall). Der Callback setzt nur ein atomares Flag; die Hauptschleife verarbeitet die Synchronisierung.
- [x] NET_SYNC trennt nach erfolgreicher Synchronisierung oder Timeout; normale Netzwerkmodi bleiben verbunden.
- [x] Original verwendet receiverName/receiverHostname und dynamische Hostnamen. Dev verwendet derzeit mini-os/mini-os.local; die Dev-Identität soll erhalten bleiben.

### Portierungsrisiken und Entscheidungen

- [x] Die WLAN-Zustandsmaschine ist architektonisch übertragbar, aber kein Drop-in-Ersatz: Dev nutzt WiFiMulti/NTPClient, eigene AP-SSID, Login-Daten, Webserver-Instanz und umfangreiche HTTP-Routen.
- [x] Die NTP-API ist unterschiedlich (NTPClient gegenüber ESP-SNTP). Vor Umstellung müssen die tatsächlich installierte ESP32-Arduino-Core-Version und die verfügbaren SNTP-APIs im Build-Setup festgestellt werden.
- [x] Die Original-API WiFi.STA.connected(), esp_sntp_* und configTime() darf nicht ohne Versionsprüfung vorausgesetzt werden.
- [x] Der Original-Callback darf keine UI-/Radio-Funktionen aufrufen; das atomare Flag und die Verarbeitung im Hauptloop sind das zu bewahrende Muster.
- [x] Build-Konfiguration `ats-mini/sketch.yaml` gefunden: ESP32 Arduino Core 3.3.12; NTPClient 3.2.1; ESP Async WebServer 3.12.1; Async TCP 3.5.0. Diese konkreten Versionen sind Grundlage für den API-Abgleich.
- [ ] Dev-Webserver- und AP-Lebenszyklus gegen jeden Netzwerkzustand abgleichen; Server nicht mehrfach registrieren/starten.
- [ ] Entscheiden, ob die bestehende NTPClient-Abhängigkeit entfernt oder zunächst in einer Übergangslösung beibehalten wird.
- [ ] Danach WLAN-Zustandsmaschine in kleinen, prüfbaren Schritten integrieren; keine FT8-Vertragsänderung ohne separaten Audio-/Timing-Nachweis.

### Geprüfte Quellstände

- Dev Network.cpp: 90a305d8dba225ab33745bb99184b76273b97fb0
- Dev Common.h: 7c423524ead8839fcb361a19ad4a46a0f8056d33
- Dev Utils.cpp: 7fc2dad7d076f3258b2b372a7dfa062dbdc592a7
- Dev ats-mini.ino: 7e6080223c60184c54b2e540e22a1ad5b9d3bd80
- Original Network.cpp: 6c56a20653310554bcad37f32a2adb6296c94a61



## 10. Korrektur: Lautstärke-Popup gegen globalen Timeout absichern (22.12.2026)

- [x] Quellcodeprüfung des globalen `ELAPSED_COMMAND`-Timeouts ergab: `CMD_VOLUME` war nicht in der Ausnahmeliste enthalten. Damit konnte das Popup entgegen der Bedienentscheidung nach Inaktivität geschlossen werden.
- [x] `ats-mini/ats-mini.ino`: `CMD_VOLUME` zur Timeout-Ausnahmeliste ergänzt. Der Popup bleibt jetzt geöffnet, bis der Nutzer den Encoder-Klick ausführt; andere Menüs behalten ihren bisherigen Timeout.
- [x] Encoder-Drehung wendet die Lautstärke weiterhin sofort über `rx.setVolume(volume)` an; Encoder-Klick führt über `clickVolume()` zurück zum Radio-Layout.
- [x] Änderung auf `development`, Commit `4f1ce31b65d1e4c607163f79e46401b7b09bcb3b`.
- [ ] Hardwaretest: längere Funkpause im Lautstärke-Popup abwarten, Lautstärke verändern und per Encoder-Klick zurückkehren.
- [x] Kein Build, keine GitHub Actions, kein Flash gestartet.


## 11. Build-Manifest und nächste WLAN-Portierungsstufe (22.12.2026)

- [x] `ats-mini/sketch.yaml` auf `development` geprüft: ESP32 Arduino Core 3.3.12 in beiden ESP32-S3-Profilen; NTPClient 3.2.1; ESP Async WebServer 3.12.1; Async TCP 3.5.0.
- [x] Damit ist die zuvor offene Suche nach der Build-/Dependency-Konfiguration erledigt.
- [x] Originale WLAN-Zustandsmaschine vollständig in ihren Kernpfaden verglichen: asynchroner Scan, optionale Hidden-SSID-Probes, nach RSSI sortierte Versuche, getrennte Association-/DHCP-Phasen, Retry, Online-/SNTP-Status.
- [x] Dev-spezifische Anforderungen festgehalten: `RECEIVER_NAME` AP, feste AP-IP 10.1.1.1, drei gespeicherte SSIDs, Login-Konfiguration, `mini-os` Hostname, Webserver mit umfangreichen Routen, mDNS und OTA müssen erhalten bleiben.
- [x] Lautstärke-Popup Timeout-Fehler behoben; Details in Abschnitt 10.
- [ ] Nächster Code-Schritt: Original-Zustandsmaschine in Dev-Network.cpp gezielt adaptieren und NTP zunächst als getrennten Schritt behandeln; vor NTP-API-Wechsel Core-3.3.12-SNTP-Signaturen und Uhrzustandsfunktionen abgleichen.
- [ ] Nach Netzwerkumbau: NTP-Client entfernen oder ersetzen, Statusmeldungen im Hauptloop integrieren, `NET_SYNC` und AP+STA testen.
- [ ] FT8-WLAN-Konflikt bleibt separat offen; Decoder-Service und Algorithmen bis zum Nachweis unangetastet lassen.

Verifikation: Quellcode und Manifest gelesen; nur Dokumentation sowie die gezielte Timeout-Ausnahme für `CMD_VOLUME` geändert. Kein Build, keine Actions, kein Flash und kein Hardwaretest.
