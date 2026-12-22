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
