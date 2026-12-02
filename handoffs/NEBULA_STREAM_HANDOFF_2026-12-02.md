# Handoff: Nebula Stream
**Stand:** 02.12.2026  
**Status:** Projektidee und technische Grundentscheidungen festgehalten; eigenes Repository wird noch vom Nutzer angelegt.  
**Zweck dieses Dokuments:** Temporäre Projekt-Übergabe. Dieses Dokument liegt vorübergehend in `ats-mini-dev` und soll später in das eigenständige Repository `Nebula Stream` übernommen werden. Es gehört fachlich nicht zum ATS-Mini-Projekt.

## Projektziel
Private, ausschließlich für das eigene Android-Smartphone gedachte Media-Center-App. Der Quellcode bleibt in einem privaten/persönlichen GitHub-Projekt; die App soll als installierbare APK bereitgestellt und langfristig aktualisierbar bleiben.

## Name
**Nebula Stream** (Arbeitsname / bevorzugter Name). Eine Verfügbarkeits- oder Markenprüfung ist für die private Nutzung zunächst nicht erforderlich.

## Vereinbarte technische Richtung
- Native Android-Entwicklung mit **Kotlin**.
- Benutzeroberfläche mit **Jetpack Compose**.
- Medienwiedergabe auf Basis von **AndroidX Media3**.
- Lokale Datenhaltung mit **Room**.
- Android-only; keine iOS-Zielplattform.
- Modulare, wartbare Architektur; Android-Kompatibilität und gepflegte Abhängigkeiten regelmäßig überprüfen.
- Installierbare APK und saubere Versions-/Update-Strategie.
- Android Application ID und Release-Signaturschlüssel nach Projektstart dauerhaft sichern und bei Updates unverändert beibehalten.
- `minSdk` und `targetSdk` bei Projektstart bewusst festlegen und im Lauf der Zeit gemäß Android-Anforderungen aktualisieren.

## Geplante Funktionen (noch nicht implementiert)
1. M3U/M3U8-Wiedergabelisten importieren (URL und lokale Datei).
2. Sendergruppen und Favoriten.
3. EPG / elektronische Programmzeitschrift.
4. Suche nach Sendern und Einträgen.
5. Vollbild-Wiedergabe.
6. Kleiner integrierter Browser für erlaubte/offizielle Streaming-Webseiten und gespeicherte Links.
7. Später optional VPN-Unterstützung.

## VPN – wichtige Klarstellung
- Nutzer möchte AVG Secure VPN perspektivisch loswerden und möglichst keine laufenden Kosten haben.
- Gewünscht ist eine kleine Auswahl nicht-deutscher VPN-Ausgangsländer; **Niederlande** ist ein erster Kandidat, weitere Länder sollen später geprüft werden.
- WireGuard ist nur die VPN-Technik/Software: Für einen ausländischen Ausgang wird zusätzlich ein erreichbarer VPN-Server in dem jeweiligen Land benötigt.
- Kostenlose Cloud-Angebote sind nicht garantiert dauerhaft verfügbar; Kosten, Limits, Verfügbarkeit, Datenschutz und Nutzungsbedingungen vor Einsatz prüfen.
- VPN ist optional und nicht Voraussetzung für den ersten Media-Center-Prototyp.
- AVG erst kündigen, wenn eine Alternative tatsächlich eingerichtet, getestet und zuverlässig nutzbar ist.

## GitHub-Arbeitsregeln
- Eigenes neues Repository für Nebula Stream wird vom Nutzer angelegt.
- Ausschließlich auf dem Branch `development` entwickeln.
- `main` niemals verändern, außer der Nutzer sagt ausdrücklich: **„Please overwrite main“**.
- Keine Änderungen an anderen Projekten im Rahmen der Nebula-Stream-Arbeit.
- Nach Änderungen GitHub Actions / Builds prüfen; Erfolg nur melden, wenn tatsächlich verifiziert.
- Nach abgeschlossenen Schritten den passenden GitHub Actions-Link bereitstellen.
- Dieses temporäre Handoff später in das neue Nebula-Stream-Repository übertragen; danach hier nicht als Projektdatei weiterpflegen.

## Nächster Schritt
Der Nutzer erstellt das neue GitHub-Repository und teilt den Repository-Link sowie den vorhandenen Branch-Stand mit. Danach:
1. Repository und Branches prüfen.
2. Projektgrundgerüst für Kotlin + Jetpack Compose auf `development` einrichten.
3. Android-ID, Signierung und Build-Konfiguration bewusst festlegen.
4. Minimalen Debug-Build und GitHub-Actions-Workflow einrichten und verifizieren.
5. Erst danach schrittweise Medienfunktionen integrieren.

## Kommunikations-/Arbeitsstil
Kurze, klare Statusmeldungen auf Deutsch. Bei fehlgeschlagenen Runs genügt zunächst eine knappe Fehlermeldung mit dem nächsten konkreten Schritt; lange Log-Ausgaben nur auf Nachfrage. Freundlicher, lockerer Ton ist willkommen.
