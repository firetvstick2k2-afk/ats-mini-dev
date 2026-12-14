# ATS Mini – Wetter- und Mondkalender-Darstellung
Stand: 14.12.2026

Repository: https://github.com/firetvstick2k2-afk/ats-mini-dev
Arbeitsbranch: `development` (main bleibt unangetastet).

## Ziel
Die vorhandenen Wetter- und Mondfunktionen bleiben unverändert funktionsfähig; die zuvor textlastige Anzeige erhält wieder visuelle Elemente.

## Umgesetzt
- Wetteransicht: lokale, direkt mit LovyanGFX gezeichnete Symbole für Sonne, Wolken, Nebel, Regen, Schnee und Gewitter.
- Aktuelle Wetterseite: animierte Regentropfen, Schneefall und dezente Gewitter-Blitzbewegung.
- Wetteranimation wird nur auf der aktuellen Wetterseite und nur bei animierbaren Wettercodes getaktet. Der Animations-Takt löst keine zusätzliche Wetter-Netzwerkanfrage aus.
- Fünf-Tage-Vorschau: kleine Wettergrafiken je Tag.
- Mondkalender: grafische Mondscheibe mit Phasenschatten und dezenter Sternkulisse.
- Vorhandene Wetterdatenabfrage, Wettercode-Zuordnung, Mondphasenberechnung, lokale Zeitumrechnung und Texte bleiben erhalten.
- Keine externen Bilddownloads oder zusätzlichen Bilddateien; Grafiken werden aus einfachen Display-Primitiven gezeichnet.

## Geänderte Dateien
- `ats-mini/src/weather/WeatherUi.cpp`
- `ats-mini/src/weather/WeatherUi.h`
- `ats-mini/ats-mini.ino`
- `ats-mini/src/moon/MoonUi.cpp`

## Validierung / offen
- Keine Firmware-Kompilierung gestartet.
- Keine GitHub Actions gestartet.
- Keine Hardwareprüfung durchgeführt.
- Die Änderungen sind daher noch nicht als gebaut oder getestet bestätigt.
- Nächster Schritt: Benutzer startet den Firmware-Run und prüft auf dem ATS Mini insbesondere die Regen-/Schneebewegung, die Wetter-Vorschau und die Mondscheibe.
- Falls die Animation auf dem Display zu schnell/langsam wirkt oder einzelne Grafiken abgeschnitten sind, wird nur die Darstellung nachjustiert; Wetterdienst und Mondberechnung bleiben unangetastet.

## Projektregeln
- Ausschließlich `development`.
- `main` niemals verändern, außer bei ausdrücklicher Anweisung.
- Keine Builds oder GitHub Actions eigenständig starten.
