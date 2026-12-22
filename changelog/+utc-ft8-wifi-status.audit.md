# UTC, FT8-WLAN und Startstatus – Audit

Datum: 22.12.2026  
Repository: `firetvstick2k2-afk/ats-mini-dev`  
Branch: `development`

- [x] NTP-Aufrufpfad geprüft: Synchronisierung erfolgt nur bei bestehender WLAN-Verbindung; der Hauptloop versucht sie periodisch.
- [x] Beide FT8-Einstiege geprüft: aktuell wird beim Öffnen `netStop()` aufgerufen; beim Verlassen wird der vorherige Netzwerkmodus wiederhergestellt.
- [x] Servicevertrag geprüft: `FtxDecoderService::enter()` verlangt derzeit ausdrücklich `wifiOff == true`.
- [x] UTC-Grundlage geprüft: Systemzeit läuft mit `TZ=UTC0`; UTC-Offset wird getrennt auf lokale Anzeigen angewendet.
- [x] Datum/Uhrzeit- und UTC-Offset-Menüdefinitionen sowie Command-Routing gefunden.
- [x] WLAN-Bootpfad geprüft: gespeicherter Netzwerkmodus wird in `setup()` über `netInit(wifiModeIdx)` gestartet.
- [x] WLAN-Statusmeldung geprüft: derzeit synchroner Verbindungsversuch mit Statusmeldung, kein durchgängiger nicht-blockierender Verbindungszustand.
- [ ] UTC-Offset-Persistenz und manuelle Zeitübernahme vollständig prüfen.
- [ ] Fehler beim Öffnen der Zeit-Untermenüs im Menüpfad reproduzieren.
- [ ] Auswirkungen von aktivem WLAN auf ADC/Audioaufnahme/Decoder-Service prüfen, bevor der WLAN-Aus-Zwang entfernt wird.
- [ ] Nicht-blockierenden WLAN-/NTP-Zustandsautomaten und zentrale Statusanzeige umsetzen.
- [ ] Beide FT8-Einstiege auf gültige UTC-Zeit und laufende NTP-Verfügbarkeit ausrichten, ohne die Decoder-Algorithmen zu ändern.
- [ ] Nutzer-Build und Gerätetest bleiben ausstehend.

Keine Firmwareänderung, kein Build, keine GitHub Actions und kein Flash in diesem Audit.