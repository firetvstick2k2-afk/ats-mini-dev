# ATS Mini Dev — Übergabe für neuen Chat

## Aktueller Bereinigungsstand – 11.12.2026
- JS8-bezogene Firmwaredateien und Build-Einbindungen wurden vollständig aus `development` entfernt.
- Das Repository bleibt auf MIT-Basis; keine JS8Call-/GPL-Komponenten oder JS8-spezifischen Implementierungsreste verbleiben.
- Unabhängige Decoder und spätere Entwicklungsarbeiten bleiben erhalten. Backup-Branches bleiben unverändert.
- FT8/FT4-Speaker-Mute-/ADC-Problem ist durch diese Bereinigung noch nicht als gelöst oder ursächlich erklärt. Hardwaretest nach manuellem Build steht aus.
- Kein Build, keine GitHub Action und kein Hardwaretest durch diesen Bereinigungsschritt gestartet.



Stand: 28.11.2026 — Multi Spectrum ist auf `development` integriert, aber noch nicht vom Nutzer gebaut oder auf Hardware geprüft.
Repository: `firetvstick2k2-afk/ats-mini-dev`
Branch: `development` — `main` bleibt tabu, außer der Nutzer schreibt ausdrücklich „Bitte Main überschreiben“.

## Verbindlicher aktueller Stand: Multi Spectrum

- Neues zusätzliches UI-Layout **Multi Spectrum**, Layoutindex 9. Bestehende Indizes bleiben unverändert; TEF6686 (Index 5) bleibt Standard.
- Eigener Capture-Pfad: `MultiSpectrumCapture.h/.cpp` mit eigener Task, ADC-Erfassung, Sample-Puffer, Spektrumanalyse und Historie.
- Multi Spectrum verwendet **nicht** `AudioCaptureService`, hängt sich dort nicht als Subscriber an und verändert diesen Dienst nicht.
- Keine Änderungen an FT8/FT4-Decoder, DSP, Decoder-Service, FFT-Bibliotheken, CW/RTTY-Decodern oder gemeinsam genutzten Decoder-Schnittstellen. Die Dateien `src/audio/AudioCaptureService.*` sowie Decoder-Dateien wurden in diesem Feature nicht verändert.
- Bedienung: Encoder drücken → Auswahlmodus (HOME vorausgewählt); drehen → HOME / VOLUME / SPECTRUM / X; drücken → Aktion.
- SPECTRUM wechselt 3D Ridge → Filled → Neon Bars → zurück zum vorherigen Radio-Layout. VOLUME verwendet den bestehenden Lautstärke-Dialog. HOME beendet Multi Spectrum vor Öffnen des Hauptmenüs; manuelles Schließen oder Timeout führt zum normalen Radio-Layout zurück. X beendet direkt.
- Capture ist für `LILYGO_SI473X` bewusst deaktiviert, weil GPIO 11 dort zur Display-Schnittstelle gehört. Ziel ist das Standard-ESP32-S3-Mini-Dev-Board mit separatem Audioeingang auf GPIO 11.
- Dokumentation: `docs/source/development.md`; Changelog: `changelog/+multi-spectrum.added.md`.
- Controller-Logik wurde mit einem separaten Host-C++-Test-Harness geprüft. **Kein Firmware-Build, kein prek, kein GitHub Actions Run, kein Flash und kein Hardwaretest durchgeführt.**
- Nächster Schritt: Nutzer startet den Firmware-Run und liefert das Ergebnis. Erst nach erfolgreichem Build und Hardwareprüfung darf Multi Spectrum als stabil bezeichnet werden.

## Unveränderliche Leitplanken

- Ausschließlich Branch `development`; niemals `main` ändern, außer der Nutzer schreibt exakt „Bitte Main überschreiben“.
- Vor jeder Änderung an bestehenden Dateien zuerst Inhalt und SHA aus GitHub abrufen.
- FT8 ist der stabilste Decoder und bleibt absolut unangetastet. Lieber neuen Code isoliert kopieren als einen bestehenden Dienst oder Decoder verändern.
- MIT-Lizenz bewahren; keine GPL- oder unklar lizenzierten Komponenten übernehmen.
- Nutzer startet Builds, Actions, Flash und Hardwaretests, sofern er nichts anderes ausdrücklich beauftragt.

---

Stand: 26.11.2026 — Build #98 stabil; CW-Tonfilter-Upgrade committed, Build #99 durch Nutzer ausstehend.
Repository: `firetvstick2k2-afk/ats-mini-dev`
Arbeitsbranch: `development`
Stabile Referenz: **Build #97** (vom Nutzer als neuester stabiler, vollständig funktionierender Stand bestätigt).

## 1. Verbindliche aktuelle Absprachen

- Ausschließlich im privaten Repository `firetvstick2k2-afk/ats-mini-dev` auf Branch `development` arbeiten.
- **`main` niemals ändern**, außer der Nutzer schreibt ausdrücklich: **„Bitte Main überschreiben“**. Keine automatische Promotion.
- Vor jeder Änderung einer bestehenden Datei zuerst den aktuellen Inhalt und SHA direkt aus GitHub auf `development` abrufen.
- Änderungen klein, isoliert und sauber direkt auf `development` committen. Keine neuen Feature-/Testbranches.
- Beide Handoff-Dateien nach jeder sinnvollen Änderung aktuell halten.
- Der Nutzer startet Builds/GitHub Actions und führt Flash-/Hardwaretests selbst aus, sofern er nicht ausdrücklich etwas anderes beauftragt. Keine Tests als erfolgreich darstellen, wenn sie nicht bestätigt/verifiziert sind.
- **MIT-Lizenz erhalten:** Herkunft und Lizenz jeder neuen Bibliothek, Abhängigkeit, Codekopie und jedes Assets prüfen. Keine GPL-Komponenten integrieren, keine unklaren Lizenzen übernehmen. Bei Unklarheit vor Integration stoppen.
- **Decoder strikt schützen:** FT8/FT4 ist stabil und bleibt unangetastet. Keine Änderungen an Decoder-DSP, Decoder-Services, AudioCapture, Decoderzuständen, Timern, Interrupts oder gemeinsam genutzter Decoderlogik.
- Wenn eine neue Funktion Hilfslogik benötigt, die Decoder beeinflussen könnte, diese für die neue Funktion privat kopieren oder unabhängig neu implementieren. Lieber mehr isolierter Code als ein Risiko für funktionierende Decoder.
- Bugfixes haben Vorrang, wenn der Nutzer einen Fehler meldet; danach zur aktuell vereinbarten Aufgabe zurückkehren.

## 2. Aktueller Projektstand und nächster Auftrag

- **Build #97 ist die neue stabile Referenz.** Build #96 ist abgelöst und nur noch Historie.
- **CB- und RTTY-Decoder-Oberflächen sind fertig und vom Nutzer als perfekt bestätigt.** Aktuell keine offenen UI-Korrekturen.
- **Nächste Aufgabe: HF Bandmonitor.**
  1. Zuerst den entsprechenden Stand auf `backup/development-2026-11-24` untersuchen und die tatsächliche Implementierung/Abhängigkeiten verstehen.
  2. Verhalten gezielt mit dem aktuellen Build-#97-Stand vergleichen.
  3. Bandmonitor in eigenen `.cpp`- und `.h`-Dateien kapseln.
  4. Decoder und gemeinsam genutzte Decoderpfade nicht verändern. Erforderliche Helfer notfalls separat kopieren/implementieren.
  5. Schrittweise integrieren; keine komplette Backup-Rückholung.
- Newsticker bleibt entfernt und wird nicht wieder eingeführt, sofern der Nutzer dies nicht ausdrücklich neu beauftragt.
- `backup/development-2026-11-24` ist eine Referenzquelle zum gezielten Prüfen/Portieren, nicht die neue Basis und kein Anlass für einen vollständigen Restore.

## 3. Aktuelle Schutz- und Qualitätsregeln

- FT8/FT4 nicht anfassen („Finger weg“); der funktionierende Decoder hat Vorrang vor Featureumfang.
- CB-/RTTY-UI als abgeschlossen betrachten.
- Keine Änderungen an AudioCapture, ADC-Konfiguration, CPU-Takt, Partitionstabelle oder bestehenden Decodern, sofern nicht ausdrücklich beauftragt und technisch zwingend.
- Gemeinsame Funktionen nur verwenden, wenn ihre Unabhängigkeit und Nebenwirkungsfreiheit nachweisbar sind.
- Keine Lizenzannahmen: MIT-Kompatibilität jeder neuen Komponente prüfen und dokumentieren.

## 4. Technische Langzeitdokumentation

`DEVELOPMENT_HANDOFF.md` ist die ausführliche technische Historie und enthält frühere Implementierungsdetails. Die nachfolgenden älteren Abschnitte bleiben als Archiv erhalten. **Ihre damaligen Baselines, offenen Aufgaben und Prioritäten sind nicht automatisch aktuell.** Maßgeblich für die nächste Arbeit sind Build #97, abgeschlossene CB-/RTTY-UI und HF Bandmonitor als nächster Schritt.

## 3. Layouts in ATS Mini Dev

Layout-Indizes (bestehende Indizes erhalten):

| Index | Layout |
|---:|---|
| 0 | Original / Layout-Default |
| 1 | S-Meter |
| 2 | NewUI |
| 3 | Waterfall / Decoder |
| 4 | Clean |
| 5 | TEF6686 |
| 6 | TinyRadio |
| 7 | HJB |
| 8 | DAB Style (nur UKW) |

- Frische Installation: TEF6686 bleibt Standard (Index 5).
- DAB Style (Index 8): FM → DAB Style; Nicht-FM → TinyRadio.
- Alle anderen Layouts einschließlich TEF6686 verwenden normale Systemvorgabe.
- Keine bestehenden Layout-Indizes verschieben.

## 4. DAB Style / Logos

- Renderer: `ats-mini/Layout-DABStyle.cpp`; Routing in `ats-mini/Draw.cpp`; Datei in `ats-mini/Makefile` eingetragen.
- DAB Style zeigt Sendername, PI-zugeordnetes lokales PNG-Logo, Frequenz, MHz, PTY und RadioText.
- Logos werden aus LittleFS-Verzeichnis `/Logos/` geladen; Dateinamen werden anhand der vierstelligen RDS-PI gesucht.
- `logosInit()` in `Storage.cpp` legt `/Logos/` an und verschiebt PNGs aus dem LittleFS-Root dorthin, ausgenommen `/splash.png`. Bestehende Zieldateien werden nicht überschrieben; bei Kollision bleibt die Quelldatei liegen.
- Kein Netzwerk-Logoabruf. Nicht-FM braucht kein festes Senderlogo.
- Der aktuelle DAB-Code verwendet `0x07FF` für blaue Akzente und `0xFFFF` für die Frequenz.
- Hardwareprüfung nach dem Build: FM-Logo/PTY/RadioText, Wechsel FM → All Band/Nicht-FM → FM, TinyRadio-Fallback und Farbwirkung prüfen.

## 5. Build-Regeln (aktualisiert)
- Builds/GitHub Actions nur starten, wenn der Nutzer es ausdrücklich beauftragt.
- Nutzer startet den Build und meldet Ergebnis/Compilerfehler. Bei Fehlern nur anhand des konkreten Logs gezielt korrigieren.
- Build #97 ist die stabile Referenz; frühere Build-Nummern sind Historie.
- `main` wird niemals automatisch aktualisiert. Nur die ausdrückliche Formulierung **„Bitte Main überschreiben“** erlaubt Änderungen an `main`.

## 6. Weitere wichtige integrierte Funktionen

### Spectrum Scanner
- Separater nativer VHF-Scanner mit eigenem Eingabe-/Keypad-Flow und eigenem Sample-Buffer, getrennt vom Web Spectrum.
- VHF-Bereich 88–108 MHz, Start/Ende getrennt, Validierung; Peak-Auswahl und Klick zum Abstimmen.
- Dual RX und Web Spectrum sind geschützte Bestandsfunktionen.
- All Band Spectrum ist als eigener Bereich/Platzhalter vorgesehen; nicht versehentlich VHF-Scan starten.

### FT8/FT4
- FT8/FT4 Decoder-/Audio-/DSP-Quellen und UI-Service sind integriert; eigener Decoder-Bildschirm, Audio-Capture-Service, UTC-Gate, Wi-Fi-Aus-/Wiederherstellungslogik.
- FT8/FT4 öffnen den FT8/FT4-Decoder. CW startet den CW-Decoder; RTTY startet den RTTY-Decoder. RTTY besitzt im laufenden Decoder ein eigenes Preset-Untermenü (siehe unten).
- UTC kann offline über gültige RDS CT gesetzt werden; Decoder-Einstieg wartet auf `clockAvailable()`.
- Decoder-Waterfall ist noch nicht implementiert.
- Empfang/Decodierung auf echter Hardware ist nicht bestätigt. Timing, Audio-Pfad und UTC müssen nach erfolgreichem Build weiter geprüft werden.

### Decoder-Frequenzkatalog
- 11 Kategorien und 75 Presets sind importiert.
- Navigation: Kategorien → Presets; 2-Sekunden-Vorschau stimmt Frequenz ab.
- FT8/FT4-Presets öffnen den Decoder, normale Presets kehren zur aktiven Layoutanzeige zurück.
- Keine Presets stillschweigend entfernen oder die Quellanzahl auf 74 ändern.

## 7. Korrigierte verbindliche Entwicklungsreihenfolge — 2026-11-21

   - Ausschließlich Empfang: keine Sendefunktion, kein Encoder, keine PTT, kein TX-Menü und keine TX-Hardware.
   - Vorhandenen Audio-Datenpfad nach Prüfung abonnieren; keinen zweiten ADC-Sampler starten. LILYGO-GPIO11/SPI-Ausschluss erhalten. FT8/FT4, CW, RTTY und vorhandene Layouts schützen.
2. **FM DX** – eigener Menümodus mit den real unterstützten SI4735-Bandbreiten und AUTO, Fokus auf Selektivität. Keine nicht unterstützten TEF6686-Bandbreiten vortäuschen.
   - Danach separater Audio-FFT-Prototyp als eigenes Testlayout: weiße schmale Peaks, schnelle Reaktion, weicher Abfall; auch demoduliertes FM-Audio untersuchen. Erst den echten Audio-Datenpfad prüfen und vorhandene Samples nutzen, keinen zweiten ADC-Capture starten.
3. **Wetter portieren** – aus Mini_OS, Branch `dev/first-build-preparation`.
4. **Newsticker portieren** – aus Mini_OS, demselben Quellbranch.
5. **Mondphase portieren** – aus Mini_OS, demselben Quellbranch.
6. **NAVTEX** – eigener SITOR-B/CCIR-476-Decoder mit FEC, Synchronisation, Nachrichtenrahmen, 518/490/4209.5-kHz-Presets, Live-Text und LittleFS-Archiv; vollständige/unvollständige Nachrichten unterscheiden und Duplikate erkennen.
7. **Übrige Decoder** – danach WEFAX, DSC, SSTV, PSK31/63, Olivia/Contestia und weitere geeignete Empfangsmodi.

## 9. Ton und Zusammenarbeit

Der Nutzer arbeitet aktiv mit GitHub, lässt Builds manuell laufen und testet auf dem ATS Mini V4. Er erwartet konkrete Änderungen im Repo, wenn er „übernehmen“ oder „bauen“ sagt, sowie eine ehrliche Aussage dazu, was wirklich committed, gebaut oder auf Hardware geprüft wurde. Antworten auf Deutsch, freundlich und direkt. Vorhandene Informationen aus diesem Dokument nicht erneut abfragen.

## 10. Build-Fehlerbehebung und Workflow — 2026-11-20
- Nutzer bestätigt ausdrücklich: gearbeitet wird ausschließlich auf Branch `development`; nicht auf `main`.
- Fehlgeschlagener Run #3 (Run-ID `44800260714`) wurde auf `development` ausgeführt. Compilerfehler: `Layout-DABStyle.cpp` kann `getCurrentBand`, `CMD_NONE`, `CMD_SCAN`, `CMD_FREQ` und `drawSideBar` nicht auflösen; außerdem LovyanGFX `drawPngFile(LittleFS,...)` in Sprite wegen abstrakter `DataWrapperT<LittleFSFS>`.
- Fix committed: `ats-mini/Layout-DABStyle.cpp` bindet `LittleFS.h` vor LovyanGFX-/Projekt-Headern ein, inkludiert `Menu.h` für Band-/Command-/Sidebar-Deklarationen und decodiert PNG-Logos über einen geöffneten LittleFS-`File`-Stream mit `spr.drawPng(&logoFile,...)`, statt der nicht kompatiblen FS-Überladung.
- Workflow `.github/workflows/build.yml` auf `development` vereinfacht: nur OSPI-DE + Deutsch; keine OTA-Metadatenprüfung, keine OTA-Datei, keine Partitions-/Bootloader-Uploads, kein Sketch-Report und kein ZIP-Archiv. Ein einzelnes, nicht archiviertes Firmware-Artefakt `Mini_OS_#${{ github.run_number }}.bin` (`archive: false`, direkter BIN-Download); bei explizitem Release-Tag wird die rohe BIN zusätzlich als GitHub-Release-Asset hochgeladen.
- Commits: Code `188f0cb7ba75b99b8cb6c7a7cc160d0396f04d1c`; Workflow `9b38c9c954999269e00cb16a59014975a6e0c4a4`.
- Nach dem Commit wurden beide Dateien auf `development` erneut abgerufen und die Änderungen verifiziert. Kein Build, keine Actions und kein Flash durch den Assistant. Der korrigierte Code ist noch nicht compiler-verifiziert; Nutzer soll den nächsten Build manuell starten.

## 10. Future idea: NAVTEX — firmware only, no hardware mods
- User wants NAVTEX support explored later only if it works on the stock ATS Mini V4. No soldering, extra microphone, external sound card, or board modification.
- User has successfully tested CW, RTTY, and FT8 decoding on the unmodified V4 using HJ Berndt and Diamond Radio firmware. This confirms the existing digital-audio path is available, but does not by itself prove SITOR-B compatibility.
- NAVTEX needs a dedicated SITOR-B decoder with FEC; ordinary RTTY decoding is not sufficient to assume NAVTEX support.
- Future investigation: reuse the existing internal audio/DSP path, isolate a SITOR-B/FEC decoder from the existing CW/RTTY/FT8 functions, and display received NAVTEX messages on-screen. Start by investigating 518 kHz; other NAVTEX frequencies can be considered later.
- This is backlog only, not implemented or build-tested. Do not begin until the user reopens the topic and the agreed core stability/storage priorities are addressed. If firmware-only decoding proves impractical on stock hardware, stop without proposing hardware modifications.

## 11. FT8 reset diagnosis (2026-11-20)
- Android USB serial capture works at 115200 8N1; PC is not required.
- Exact crash: `Stack canary watchpoint triggered (ftx-decoder)` on Core 1. Latest run completed two 93/93 FT8 slots, then reset during the third. User recalls an earlier reset around block 91/95 on the first pass.
- Source finding: FT8 worker stack was 8192 bytes; `decodeSlot()` and nested FT8/LDPC decode use local stack buffers.
- First diagnostic patch committed on `development`: worker stack raised to 16384 bytes; free stack high-water mark logged before/after each decode. Commit `21d6db3756f1d7332eb4f48d7da2c83dd541ba21`.
- Build/device test pending. Do not call this fixed until several slots have been tested. Watch `[FTX][STACK]` serial lines.

## Verbindliche Portierungsquelle — Mini_OS → ATS Mini Dev (2026-11-20)
- Alle relevanten übernommenen Funktionen und Layouts portieren wir aus `firetvstick2k2-afk/Mini_OS`, Branch **`dev/first-build-preparation`** (exakter Branchname; der Nutzer bezeichnete ihn versehentlich als „first-build-reparation“).
- Ziel ist `firetvstick2k2-afk/ats-mini-dev`, Branch **`development`**. Ausschließlich dort Änderungen vornehmen.
- Beispiele bereits portierter Mini_OS-Bestandteile: **DAB Style**, **FT8-Decoder** und weitere importierte Funktionen. Mini_OS ist die Quell- und Referenzbasis.
- Bei jeder weiteren Portierung zuerst die Implementierung im Mini_OS-Quellbranch ansehen, dann mit dem ATS-Mini-Dev-Stand vergleichen und die Integration gezielt fertigstellen.
- Nicht annehmen, dass ein importiertes Feature automatisch vollständig integriert ist: Status pro Feature als vollständig / teilweise / offen festhalten.
- `main` im Zielrepo und das öffentliche ATS-Mini-Repository nicht verändern, außer auf ausdrückliche Anweisung.

## FT8-Anzeige — 20.11.2026
- Die FT8/FT4-Decoderseite wurde optisch neu aufgebaut; **CW wurde weiterhin nicht importiert**.
- Oben links steht die Frequenz, oben rechts `DEC n ERR n` (Nachrichtenanzahl und aufsummierte LDPC-Fehler der erfolgreich dekodierten Nachrichten).
- Darunter läuft ein cyanfarbener Fortschrittsbalken anhand der empfangenen Decoder-Blöcke des Slots.
- Die unteren drei großen Zeilen zeigen die letzten empfangenen Nachrichten auf abwechselnden dunklen/mittleren Blautönen. Links erscheint eine Länderflagge, wenn das Rufzeichenpräfix erkannt wird; rechts die Entfernung.
- Entfernung: Maidenhead-Locator aus der Nachricht gegen den QTH-Locator `JO31TV`. Bei fehlendem/ungültigem Locator steht `---`. Unbekannte Rufzeichenpräfixe bekommen bewusst keine erfundene Flagge.
- Die Präfix-/Flaggenzuordnung deckt derzeit häufige Länder ab, ist aber noch keine vollständige DXCC-Datenbank.
- Nur `FtxUi.cpp` wurde für die Darstellung und die Anzeigehistorie geändert; Decoder-DSP, Audio-Capture und Slot-Timing blieben unverändert. Die ERR-Zahl zählt nur LDPC-Fehler, die an erfolgreich dekodierten Nachrichten gemeldet wurden, nicht alle fehlgeschlagenen Kandidaten.
- Commits: `c2af7005bc4c70a4a7c36821a83f1fc020a1288f`, `2eac7c1ea2a11a7fc23313db7bf76a0a96bb911a`.
- Noch kein Build und kein Hardwaretest. Als Nächstes OSPI-DE manuell auf `development` bauen und anschließend Darstellung, Locator-Distanz, Flaggen, Ladebalken sowie FT8/FT4 prüfen.

## FT8: Audio boost and persistent messages — 20.11.2026
- User reports the decoder has now successfully decoded two FT8 messages on hardware.
- On entry to FT8/FT4, receiver volume is temporarily raised to at least 50/63 (unless already louder) so monitoring is audible; the original volume is restored when leaving the decoder. No digital gain is applied to the captured samples or decoder DSP.
- Empty decode slots no longer overwrite the last successful published result set with an empty array. The three-message UI history therefore retains prior successful messages while later slots fail to decode.
- Commits: `4e6d9c8caf325e336cf32ef56e36b484dc442c48` and `c0b3a3111d76410bb27bfff7dc5a1c635ee95d0d`.
- Not yet built or hardware-tested; user starts OSPI-DE manually on `development`. Verify louder monitoring, restore of previous volume, and message persistence after an empty slot.

## FT8/FT4 decoder display polish — 21.11.2026
- Unmapped country flags now appear as dark-blue badges with cyan borders and bold cyan country-code text (e.g. `CN`) instead of subdued gray-looking labels.
- The empty message-history placeholder is now bold cyan: `Waiting for FT8/FT4 decodes...`.
- UI-only change in `ats-mini/src/ftx/FtxUi.cpp`; decoder/audio/timing logic unchanged.
- Commit: `6bec9ae62e3ef7858b6ebf513fc694e463a24c8d`. Build and device test pending; user runs OSPI-DE manually on `development`.

## Aktueller RTTY-Port-Stand (2026-11-21)
- Nutzer hat den bisherigen ATS-Mini-RTTY-Decoder als nicht funktionsfähig verworfen und einen sauberen Neuimport des MIT-Decoders von `joaquimorg/ham_decoder` verlangt.
- Neu importiert nach `ats-mini/src/rtty/`: `RttyDecoder.cpp`, `RttyDecoder.h`, `LICENSE.md`. DSP-Rate isoliert auf 4 kHz gesetzt, passend zum bestehenden GPIO11-Audio-Capture. Makefile nimmt `src/rtty/*.cpp/.h` auf.
- Commits: `52632c6318c81df19a57eef037d0618ef445a6ee`, `e398a85f65ceeb037d82423c27adfa70a106e9e6`, `54f312dd6ee40cf254f67dc68bde6320e6c11043`, Makefile `e9f4c7e43d0a6d0359a8f3796808f608098ee871`, DEVELOPMENT_HANDOFF `7ab0a523641d6db91df1b8627cd777b9548a6219`.
- **Noch nicht fertig / nicht als funktionierend bezeichnen:** FSK-Tonpaar-Erkennung und -Tracking, Audio-Service-Anbindung, RTTY-Seite mit CW-Stil und vier Textzeilen, Frequenz links oben / Empfangsstatus rechts oben, Menüintegration.
- **FT8/FT4 bleibt strikt eingefroren.** Keine Änderungen unter `ats-mini/src/ftx/`; keinerlei Änderung an FT8/FT4-DSP, Audio-Capture, Slot-Timing, UI oder Einstellungen. RTTY getrennt halten.
- Ziel ausschließlich `firetvstick2k2-afk/ats-mini-dev` Branch `development`. Mini_OS und Joaquim-Repository nur als Quelle lesen. Nutzer führt Builds und Hardwaretests selbst aus; für den aktuellen Import wurde kein Build/Actions-Run/Flash durchgeführt.

## RTTY decoder — current continuation status (2026-11-21)
- Imported RTTY engine is present under `ats-mini/src/rtty/`; corrected its include to the actual case-sensitive filename `RttyDecoder.h` in commit `bb2e9cfff95596d6c4f00a4c0e140639c7b3a11d`.
- Still not a usable on-air decoder: two-tone FSK detection/tracking, isolated audio consumer/service, menu wiring and CW-style four-row UI remain outstanding.
- Preserve FT8/FT4 completely. No files under `ats-mini/src/ftx/` may be changed for this work.
- The exact CW reference UI has not yet been found in the available Mini_OS branches and guessed paths. Locate the true source before implementing the matching RTTY UI; do not approximate it with the generic decoder layout.
- No build or device test has been run.

## RTTY decoder — latest implementation state (2026-11-21)
- Exact CW visual reference recovered: `Mini_OS/firmware/ats-mini-os/src/display/DisplayDriver.cpp`, `drawLegacyCWPage()`, branch `dev/first-build-preparation`.
- RTTY screen now uses the same top frequency/status bar and four deep-blue text rows. Encoder rotates baud 45.45 / 50 / 75; click or long press exits.
- RTTY uses its own GPIO11 capture at 8 kHz and a separate worker/tone estimator. This is deliberately separate from the 4 kHz shared FT8/FT4 capture. No files under `ats-mini/src/ftx/` were changed for RTTY.
- Five amateur RTTY presets plus Pinneberg DDH/DDK and DWD FAX 3.855 are routed to RTTY. Weather-fax entries remain listen-only.
- RTTY frequency routing, UI, and service are committed on `development`. No build, Actions run, flash, or RF test has been completed. Workflow dispatch was not available through the connected GitHub actions in this session; user should manually start OSPI-DE build on `development`.
- First build candidate: Goertzel FSK tone pair detection (300–3500 Hz), automatic polarity, manually selectable 45.45/50/75 baud. Hardware/RF validation remains essential; do not describe decoding as proven until tested.
- Preserve FT8/FT4, TEF6686, LittleFS and all other protected areas.

## Correction: Pinneberg weather fax vs RTTY (2026-11-21)
- Corrected `DecoderFrequencyList.h`: 3.855 MHz (DDH3) is FAX, not RTTY. The preset is now `DWD FAX 3.855` with no RTTY decoder route.
- 7.880 MHz (DDK3) and 13.8825 MHz (DDK6) are also FAX and remain outside the RTTY decoder.
- Pinneberg RTTY presets are the text services: 147.3, 4583, 7646, 10100.8, 11039 and 14467.3 kHz. RTTY 147.3 kHz uses a narrower 85 Hz shift and needs a suitable detector configuration/test.
- Source checked: DWD maritime weather service frequency table and DWD RTTY transmission plan. Keep weather fax and RTTY as distinct decoder types.

## RTTY display alignment and contrast — 2026-11-21
- User reviewed the first on-device RTTY screen and supplied a photo. The baud/RX label was red and overlapped the activity dot; frequency glyphs sat too high in the header; the waiting placeholder was gray and too high in its row.
- Updated only `ats-mini/src/rtty/RttyUi.cpp`: header frequency vertically centered; RX/baud text white and shifted left with a smaller font; activity dot moved to the upper-right corner so it no longer covers the text; decoded rows and the waiting placeholder vertically centered inside their blue panels; waiting text and footer changed to white for contrast.
- Four decoded message rows retain their existing panel geometry and white bold text. No RTTY DSP/service, baud presets, FT8/FT4, shared audio, TEF6686, or LittleFS changes.
- Source-only visual adjustment. No build, Actions run, flash, or hardware test performed; user will inspect the next OSPI-DE build on device.

## RTTY long-press exit reliability — 2026-11-21
- User reported that holding the encoder while the RTTY screen was open did not exit; device required a restart.
- Moved the RTTY-specific long-press handling to immediately after the physical ButtonTracker sample in `ats-mini/ats-mini.ino`, before serial/BLE/TCP and encoder event handling. The handler is one-shot per physical press, clears pending short-click flags, calls `rttyUiExit()`, and refreshes the main screen/timers. The existing later generic RTTY long-press branch remains guarded by the same one-shot flag and therefore cannot double-exit.
- Scope is limited to RTTY exit dispatch; decoder DSP/service, baud presets, FT8/FT4, shared audio, TEF6686 and LittleFS are unchanged.
- Source-only fix; no build, Actions run, flash or hardware verification. On next device test, verify long press exits RTTY, restores BFO/volume/Wi-Fi, and returns to the normal radio screen; short click must still cycle BAUD/BFO modes.

## FT8/FT4 switchable speaker monitoring — 2026-11-21
- Added short encoder click on the FT8/FT4 decoder page to toggle speaker output while the decoder continues running. The header shows `SPK ON` / `SPK OFF`; default is the pre-entry amplifier state (normally ON).
- The toggle controls only `PIN_AMP_EN` (external speaker amplifier). It deliberately does NOT call `muteOn()`, `rx.setAudioMute()`, alter receiver volume, or change GPIO11 ADC capture, because GPIO11 is the live FT8/FT4 decoder audio tap. This keeps the receiver volume boost at 50 and preserves the captured audio path while the speaker amp is disabled.
- On decoder exit, the amplifier enable state present on entry is restored; the existing original receiver volume restore remains intact. Long press still exits FT8/FT4. No decoder DSP, slot timing, shared audio capture, RTTY, TEF6686, or LittleFS logic changed.
- Source-only implementation on `development`; no build, Actions run, flash, or hardware verification. Verify that short click toggles speaker audibility without affecting decodes, and long press restores the original speaker/volume state.

## FT8/FT4 actions overlay — 2026-11-21
- Added an on-screen actions overlay opened by short encoder click while the FT8/FT4 decoder remains active. Encoder rotation selects items; click activates the selected item. Long press remains the decoder exit.
- Menu deliberately has no waterfall item because the current FT8/FT4 layout does not display a waterfall. Items implemented: SPEAKER ON/OFF (external amplifier only; GPIO11 ADC path and decoder remain live), AUTO SCROLL ON/OFF (freezes/resumes the visible recent-message list), CLEAR STATIONS (clears displayed messages and counters), BACK (closes overlay only), EXIT FT8 + FT4 (ends decoder and restores original amp/volume/network state).
- The overlay is rendered after the underlying decoder page; the decoder service and its capture/slot worker continue running. No DSP, slot timing, RTTY, TEF6686, or LittleFS changes.
- Noise filter and volume adjustment are not exposed yet: they need safe receiver/audio-path behavior validation so they cannot disturb the FT8 ADC capture. Decoder volume remains at the existing boost level 50.
- Source-only change on development; no build, Actions run, flash, or hardware verification. Confirm menu navigation, background decoding while open, speaker toggle, clear, auto-scroll freeze/resume, BACK, and EXIT.

## FT8/FT4 log and display row color — 2026-11-21
- User confirmed the live FT8 screen and speaker toggle work. The middle message row appeared bright green; all three message row backgrounds are now explicitly drawn in the same deep blue (`0x1036`) to remove the unintended green-looking alternating row.
- Added a switchable per-session FT8/FT4 text log to the actions overlay: LOGGING ON/OFF. Enabling starts a new file in LittleFS root; disabling stops appends. Leaving the decoder also stops the current session. Each enable creates a unique dated file such as `FT8_21.11.26.txt`, then `FT8_21.11.26_1.txt`, etc.; FT4 sessions use an `FT4_` prefix.
- Each successfully decoded message is appended with UTC timestamp, frequency, mode, country prefix/code when recognized, Maidenhead locator, distance from QTH `JO31TV` in km (or N/A), SNR, and decoded text. Unknown country prefixes are labelled Unknown; no guessed location/distance is written.
- Added authenticated web log listing at `/radio/ft8-logs` and individual downloads at `/radio/ft8-log?name=...`. The list only exposes FT8_/FT4_ .txt files; download names are validated to prevent path traversal. This uses existing LittleFS and existing web-server authentication; no formatting, erasing, or reinitialization of LittleFS was added.
- The logger opens/appends/closes the file per decoded message and flushes each line. No decoder DSP, slot timing, audio capture, RTTY, TEF6686, or existing storage preferences were changed.
- Source-only implementation on `development`; no build, Actions run, flash, or hardware test. Verify green row is gone, logging toggles, repeated same-day sessions get numbered files, decoded rows contain metadata, files persist after reboot, and downloads work while Wi-Fi/web server is active.

## FT8 log behavior clarification — 2026-11-21
- Log filenames use the configured local calendar date via `clockGetDate()`; each message line is timestamped in UTC. A new logging session on the same date receives the next available suffix (`_1`, `_2`, ...).
- Auto-scroll only controls the visible three-message history. The periodic result poll always runs, and successful decoded messages are appended to the active log even while AUTO SCROLL is OFF.
- The decoder intentionally shuts Wi-Fi down while active to protect timing/CPU headroom. Therefore log files are stored during reception and can be listed/downloaded after leaving FT8/FT4 and restoring the configured Wi-Fi mode, at `/radio/ft8-logs` (or `http://atsmini.local/radio/ft8-logs` when mDNS is available).
- No LittleFS format/erase/mount behavior was changed. No build or hardware test performed.

## FT8 preset submenu — 2026-11-21
- User explicitly requested FT8 presets inside the FT8 actions overlay only. The main Decoder Frequencies menu and its category/preset contents are not changed. CW and RTTY are out of scope and untouched.
- Added an `FT8 PRESETS` submenu to the FT8 actions overlay. It dynamically lists every entry tagged `DecoderKind::FT8` in the existing `src/radio/DecoderFrequencyList.h` category (10 entries): 160m 1.840, 80m 3.573, 60m 5.357, 40m 7.074, 30m 10.136, 20m 14.074, 17m 18.100, 15m 21.074, 12m 24.915 and 10m 28.074 MHz; all USB.
- Selecting a preset chooses the narrowest existing receiver band covering that frequency, applies its preset frequency, USB mode and bandwidth index, and returns to the FT8 decoder screen. The FT8 decoder/audio worker remains active; no decoder/DSP/slot logic was edited. The broad ALL-SW band is deliberately avoided when a dedicated narrower band matches.
- No extra 6m/2m frequencies were invented because the receiver's current bands stop at 30 MHz. Generic HF data-hunt, beacon, broadcast, RTTY, FAX and FT4 entries are not FT8 presets and were not imported. No changes to the main Decoder Frequencies menu.
- Only `ats-mini/src/ftx/FtxUi.cpp` changed for this feature. No build, Actions run, flash or hardware test performed. Verify preset scrolling, band selection/tuning, USB mode, return to active FT8 decoder and subsequent decoding.

## FT8/FT4 preset menu extension — 2026-11-21
- Extended the FT8 actions overlay with a second submenu entry, `FT4 PRESETS`, directly below `FT8 PRESETS`. FT4 items are sourced dynamically from the existing `DecoderFrequencyList.h` entries tagged `DecoderKind::FT4` (8 entries: 80m 3.575, 40m 7.048, 30m 10.140, 20m 14.080, 17m 18.104, 15m 21.140, 12m 24.919 and 10m 28.180 MHz; all USB).
- Added two FT8 quick-preset-only 11m CB channels: channel 24 at 27.235 MHz USB and channel 25 at 27.245 MHz USB. They are local to the FT8 submenu and deliberately do not alter the shared `DecoderFrequencyList.h` or the main `DECODER FREQUENCIES` menu.
- Both submenus use the existing preset application path: select the narrowest receiver band containing the frequency, apply USB and bandwidth index 4, and return to the active decoder screen. The decoder worker remains active; no FT8/FT4 DSP, audio capture, or slot-timing code changed.
- Changed only `ats-mini/src/ftx/FtxUi.cpp` for the implementation. Handoff documents updated. No build, Actions run, or flash was started; user performs the OSPI-DE build and hardware tests.
- Hardware checks: confirm the two new 11m entries tune to 27.235/27.245 MHz; test all 10 FT8 amateur-band presets and all 8 FT4 presets; verify USB/bandwidth and that reception continues after selecting any preset.

## FT8/FT4 preset delayed preview listening — 2026-11-21
- Added a 2-second idle delay to the FT8 and FT4 preset submenus. Opening a preset submenu starts the delay for the initially highlighted row; every encoder movement restarts the delay for the newly selected row.
- After 2 seconds without encoder movement, the receiver automatically tunes to the highlighted preset using the existing narrowest-band selection, USB mode and bandwidth index. The preset list displays `WAIT` while waiting and `LISTEN` once preview tuning has succeeded.
- A short encoder click commits the currently previewed frequency and closes the overlay. Clicking before the 2-second preview delay still applies the highlighted preset immediately, preserving the previous quick-select behavior.
- If the user rotates to another preset after a preview has started, the radio is first restored to the exact pre-submenu VFO state (band, frequency, mode, step, bandwidth and BFO); the new 2-second delay then begins. A long press/decoder exit during preview also restores that original radio state before leaving.
- If the external speaker amplifier was OFF before preview, it is temporarily enabled so the user can hear the signal, then restored to its prior state when the preview is committed, changed, or cancelled. The receiver volume boost and GPIO11 capture path remain unchanged.
- Implementation is isolated to `ats-mini/src/ftx/FtxUi.cpp`; no FT8/FT4 DSP, audio-capture, slot timing, RTTY, main Decoder Frequencies menu, TEF6686, or LittleFS code was changed.
- Source-only review. No build, GitHub Actions run, flash or hardware test was started. User should manually build OSPI-DE on `development` and verify initial auto-preview, timer restart while scrolling, audible speaker override/restore, click-to-commit, and long-press restoration.

- Preview rollback also restores the target band's previous saved frequency/mode/step/bandwidth, not just the original active VFO, so browsing another band does not leave behind a modified band-memory frequency. If the radio reports a tune mismatch, the provisional tune is rolled back as well.
- Commits: `e558f93714321ebab74f0fed7ae2710bc3a3a89a`, `c9f0d8b96aebf08f56c13057fa53b3bcafc49971`, `07f79ccc00169fbbfba9ad166274c6f78d150e6c`, `aac467d07b01c93133b92146b735099d09338834`, `8ab686ff8627ce888a60bbce5d97bffea36660a8`, `4fc3e4a2552dc94c5c451be8beef0bdaef22e143`.

## Hauptmenü: neue Reihenfolge und direkter FT8/FT4-Einstieg (2026-11-21)
- Hauptmenü auf exakt 22 Einträge umsortiert. Deutsche Reihenfolge: LAUTSTÄRKE, KEYPAD, BAND, MODULATION, BFO, STEPS, SUCHE, SCANNEN, SPEICHER, RAUSCHSPERRE, BANDBREITE, FREQUENZ-LINE, AGC/DÄMPFUNG, AUTO-LAUTSTÄRKE, SOFT-MUTE, DUAL RX, VFO A/B, VHF SPEKTRUM, ALL BAND SPEKTRUM, DECODER-FREQUENZEN, FT8 /FT4 DEKODER, EINSTELLUNGEN.
- Der neue Menüpunkt FT8 /FT4 DEKODER startet direkt den bestehenden FT8-Decoder. Im vorhandenen Actions-Untermenü bleiben FT8 PRESETS und FT4 PRESETS verfügbar; FT4 kann dort wie bisher ausgewählt werden.
- Alle bestehenden Menüaktionen wurden auf die neuen symbolischen Indizes umgestellt; MENU_SETTINGS ist jetzt Index 21. menuIdx startet weiterhin auf KEYPAD. Die englische Menüdatei erhielt dieselbe Struktur mit englischen Bezeichnungen.
- Geändert: ats-mini/Menu_german.cpp.src und ats-mini/Menu_english.cpp.src.
- Code-Commits: 43afc499742ee4a7c96d8fa3770a3e16676e4dd1 (Deutsch), e1ff8b954fd796a7e2475c89fe4c9b424f6a1717 (Englisch).
- Source-only; kein GitHub Actions Build, kein Flash und kein Hardwaretest durch den Assistant. Nutzer startet den OSPI-DE-Build manuell auf development.

## RTTY actions menu and SWL-friendly defaults — 2026-11-21
- Replaced the old short-click BAUD/BFO mode cycle with a dedicated RTTY actions overlay. Short click opens the menu; encoder rotation selects an item; click activates it. Long physical press still exits immediately through the existing handler in `ats-mini.ino`.
- Default on every RTTY entry is beginner-friendly: use the selected frequency preset's recommended baud rate, BFO AUTO, and polarity AUTO. Amateur RTTY presets keep 45.45 baud; DWD/Pinneberg RTTY presets keep their configured 50 baud. Manual changes are session-only; reopening a preset reapplies its recommended baud.
- Actions: BFO MODE toggles AUTO/MANUAL; when MANUAL is selected, encoder rotation on the decoder page adjusts BFO in 5 Hz steps, bounded to ±250 Hz from entry. BAUD RATE opens an edit state for 45.45 / 50 / 75 baud. POLARITY opens an edit state for AUTO / NORMAL / REVERSE. CLEAR TEXT clears displayed and queued decoded text. RESET DECODER resets decoder framing/state while retaining the current baud, polarity and detected tone pair. BACK closes the overlay; EXIT RTTY leaves the decoder.
- The existing automatic BFO correction target/deadband/step limits and original-BFO restoration on exit are retained. Receiver volume restoration and Wi-Fi/network restoration are unchanged.
- Tone-pair detection remains automatic. The actions overlay displays the currently detected MARK and SPACE frequencies (or `TONE PAIR: SEARCHING...`). There is no manual tone-frequency editor or true automatic baud-rate detector in the current decoder, so neither is presented as a feature.
- Changed only `ats-mini/src/rtty/RttyUi.cpp`, `RttyService.h`, and `RttyService.cpp`. FT8/FT4 files and DSP, the main Decoder Frequencies menu, TEF6686, LittleFS, and shared audio capture were not changed.
- Source-only changes on `development`. No compile, GitHub Actions run, flash, or hardware test was performed. User must manually build OSPI-DE on `development`; test preset baud defaults, manual baud and polarity edits, AUTO/MANUAL BFO behavior, clear/reset, BACK/EXIT, and restoration of BFO, volume and Wi-Fi.

## Direct RTTY decoder main-menu entry — 2026-11-21
- Added a standalone `RTTY DECODER` entry directly after `DECODER FREQUENCIES` and before `FT8 / FT4 DECODER` in both German and English main menus.
- Selecting it starts the existing RTTY decoder directly at the currently tuned receiver frequency, with 45.45 baud as the general non-preset default, BFO AUTO, and polarity AUTO. The RTTY actions menu remains available immediately after launch.
- Existing RTTY frequency presets continue to pass their own recommended baud rate (amateur RTTY 45.45, DWD/Pinneberg 50); the new direct entry does not change preset routing.
- Shifted the main-menu indices for FT8/FT4 and Settings by one position to make room. Existing symbolic menu indices and settings handlers were kept aligned in both language files.
- Changed only `ats-mini/Menu_german.cpp.src` and `ats-mini/Menu_english.cpp.src`. No FT8/FT4 decoder implementation, RTTY service/UI logic, TEF6686, LittleFS, or frequency preset definitions changed in this addition.
- Source-only on `development`; no compile, Actions run, flash, or hardware test was performed. Verify that the main-menu order is Decoder Frequencies → RTTY Decoder → FT8 / FT4 Decoder and that the direct entry starts RTTY at the current frequency.

## FT8/FT4 speaker mute correction — 2026-11-21
- User tested the previous Speaker OFF implementation and found that FT8/FT4 stopped decoding when the external amplifier was disabled. The earlier assumption that `PIN_AMP_EN` was independent of the GPIO11 audio tap was therefore incorrect for the user's hardware.
- Corrected `ats-mini/src/ftx/FtxUi.cpp`: during FT8/FT4, keep `PIN_AMP_EN` enabled so the GPIO11 capture path remains powered. Speaker ON/OFF now toggles only the active-high `AUDIO_MUTE` line (GPIO3 on ATS Mini), documented as the L/R audio mute. It does not call `rx.setAudioMute()` and does not change receiver volume or decoder capture.
- On decoder entry, preserve the original amplifier and hardware-mute states; restore both on exit. Preset preview temporarily unmutes only the L/R speaker output and restores the prior speaker state afterward.
- Changed only `ats-mini/src/ftx/FtxUi.cpp` plus these handoff notes. No FT8/FT4 DSP, slot timing, ADC capture service, RTTY, TEF6686, or LittleFS code changed.
- Source-only correction on `development`, commit `3d00b9b7a6019ab0556763d97b95467d14e4b819`. No build, flash, or hardware verification performed. User should test: Speaker OFF must silence the speaker while FT8 decode counters/messages continue; Speaker ON restores audio; exit restores the prior mute/amplifier state.

## DAB layout fine-tuning (21.11.2026)
- Main-menu neon-blue frame color matched with RGB565 `0x001F` throughout the DAB layout.
- FM, PTY and RDS RadioText centered in their respective frames; RDS clock lowered; Wi-Fi icon moved left to avoid battery-voltage overlap.
- The initial local-only PNG lookup was superseded by the Mini_OS StationLogoClient port documented below; the final directory is lowercase `/logos/` with boot migration and online fallback.
- Changed only `ats-mini/Layout-DABStyle.cpp` plus handoff notes. Build/hardware validation pending.

## DAB Style station logos — Mini_OS port (2026-11-21)
- Ported the Mini_OS `StationLogoClient` behavior from `firetvstick2k2-afk/Mini_OS`, branch `dev/first-build-preparation`, into ATS Mini development.
- Added `ats-mini/StationLogoClient.cpp/.h`: asynchronous FreeRTOS lookup task, mutex-protected RAM image buffer, PSRAM-first/internal-heap allocation, 220 KB image limit, PNG/JPEG signature validation, 5 s connect and 7 s request timeouts, strict redirects, and the same deliberately insecure TLS setting as Mini_OS.
- Lookup order: local PI match in `/logos/`; if absent and Wi-Fi is already connected, FM-DX Station Logo lookup for D-prefixed PI (program-suffixed PNG candidates from expected name, RDS station name and RadioText, then PI PNG/JPG/JPEG); finally Radio Browser Germany fallback with exact normalized station-name match and PNG/JPEG favicon.
- Successful HTTPS remote logos are cached in `/logos/<PI>_REMOTE.png|jpg`; image bytes are held in RAM for rendering. The DAB layout renders PNG/JPEG proportionally in the existing logo viewport and shows SEARCHING / NO LOGO / LOGO ERROR states.
- ATS Mini-specific directory rule confirmed by user: `/logos/` lowercase only. At every boot, `logosInit()` scans LittleFS root for PNG files, skips `splash.png` case-insensitively, and renames other root PNGs into `/logos/`. Existing destination files are not overwritten. The logo client itself searches only `/logos/` (no `/Logos` or root fallback).
- Startup initializes the logo client after LittleFS migration. The initial offline lookup can still load a local logo; if Wi-Fi becomes available afterward, the same station key is retried immediately rather than waiting for the 60-second online retry interval.
- Changed: `ats-mini/StationLogoClient.cpp/.h`, `ats-mini/Layout-DABStyle.cpp`, `ats-mini/Storage.cpp`, `ats-mini/ats-mini.ino`.
- Source-only port. No GitHub Actions build, flash, or hardware/network test was started. User should manually run the OSPI-DE build on `development`, then test local PNG/JPG/JPEG display, root PNG migration (including splash exclusion and duplicate handling), online FM-DX lookup, Radio Browser fallback, offline behavior, cache persistence and station changes.

## CW-Decoder-Port (21.11.2026)
- Neuer eigener CW-Decoder auf `CMD_CW_DECODER`, direktes Hauptmenü in Deutsch/Englisch und Start aus allen neun CW-Presets in Decoder Frequencies.
- Mini_OS Goertzel-DSP-Kern übernommen; Service verwendet Subscriber am bestehenden GPIO11 AudioCaptureService mit 4.000 Samples/s. FT8/FT4 verwenden nun denselben Singleton-Capture-Service. Es wird kein zusätzlicher CW-ADC-Sampler erzeugt.
- Eigene 320×170 CW-Seite mit RX/SIGNAL, WPM, Audiopegel, Tonfrequenz (Standard 700 Hz), einstellbaren Tönen sowie Aktionen CLEAR TEXT, RESET DECODER, BACK und EXIT CW.
- Encoder: drehen navigiert/ändert Ton im Aktionenmenü; kurzer Klick öffnet/bestätigt; langer Druck beendet CW und stellt die zuvor konfigurierte WLAN-Betriebsart wieder her.
- Wichtiger Quellcodebefund: `RttyService.cpp` besitzt aktuell weiterhin einen eigenen 8-kSamples/s ADC-Capture-Task. Er wurde absichtlich nicht verändert, um RTTY nicht zu gefährden. Die frühere Annahme, RTTY nutze bereits den gemeinsamen 4-kSamples/s Subscriber, stimmt mit dem tatsächlich abgerufenen `development`-Code nicht überein.
- Keine Actions, kein Build, kein Flash und kein Hardwaretest durch ChatGPT. Nachfolgend Nutzer-Build und Gerätetest erforderlich.
- Relevante Code-Commits: `25775d1dfba9519ce04be67e05903340a5b4a54d`, `401eb98d99d5f2219e57496d8d64f9f4b9e44ab3`, `3dbdad4d9925ddd737aa6a18c2f1b55ebb5a965d`, `2d917e58a06943fcf39c68941a6ee169658da470`, `a764c87925b5e0387e234de4ebc5e962ad5f83fb`, `9ac9dc1633ff2c21c73b1d92802a64a2dc239a25`, `965adc959e29ddacf222934c4a6883fd01d3b4d8`, `bbed86448b7b99f61ca02df08d0cef07f32d312c`, `2559340c50e8444459ebc7346da96131a089222d`, `e970b9cf5a71e8e85e5a01ca687bfce9967e3ac2`, `cbda87aa0f2b404b69e34be4bae752644916f09f`, `cdbff5f06915a8934237464aa67b1f1da6dc5a92`, `9b98c518ce01848e2922f3ae69af4b4dad5b1538`, `04d595c9c5205d0dadf5e99a8dc438ff72ef911a`, `9de4ceda973e6e25c1060eaf74670a3bedfddd97`, `faff7cd6ff8695ae5511935d6a9240388d7f4a09f`, `256098b22d8572f5a1d4f309971f816f113f2610`, `866a7798908eafe729a34b03b9489b0b53b4e2a7`.

## RTTY-Preset-Untermenü im laufenden Decoder (21.11.2026)
- Beim kurzen Encoderklick auf der RTTY-Empfangsseite öffnet sich `RTTY ACTIONS`; erster Eintrag ist `RTTY PRESETS`. Das ist ausdrücklich nicht der Hauptmenüpunkt `Decoder Frequencies`.
- Die Liste zieht alle 11 mit `DecoderKind::RTTY` markierten Einträge aus `DecoderFrequencyList.h`: fünf Amateurfunk-Presets (80/40/20/15/10 m) und sechs DWD/Pinneberg-RTTY-Frequenzen (147, 4583, 7646, 10101, 11039, 14467 kHz). Reine DWD-FAX-Presets ohne RTTY-Markierung bleiben außen vor.
- Bedienung wie FT8: drehen wählt, nach 2 Sekunden wird die Frequenz probeweise abgestimmt (WAIT → LISTEN), erneutes Drehen stellt die vorherige Frequenz wieder her und wechselt zur nächsten Vorauswahl. Kurzer Klick übernimmt die Frequenz und setzt die zum Preset gehörige Baudrate (45.45/50 Bd), AUTO-Polarität und Decoder-Reset. Klick vor Ablauf der 2 Sekunden übernimmt direkt.
- Während der Vorschau werden Lautsprecher-Mute und Verstärker nur falls nötig temporär aktiviert und anschließend auf den vorherigen Zustand zurückgesetzt. Beim Verlassen während einer Vorschau wird auch der ursprüngliche VFO/BFO wiederhergestellt.
- Nur das RTTY-Aktions-/Preset-Untermenü wurde optisch an FT8 angepasst; die RTTY-Empfangsseite bleibt unverändert.
- Quellcode-Commits: `5941a11ea95a2c0f12ce0f8d28c030dda44036ba`, `d9361fd80c40b7852e78780a3ceb7d2c4eaab1a3`, `5c8cbdbdee7047b3875f9e28316578cbc8627b06`, `b036dbcd234f7fc5577b46d7bfc4335a205fe19a`.
- Build und Hardwaretest stehen noch aus. Nächster Schritt: manueller OSPI-DE-Build auf `development`; anschließend alle 11 Presets, 2-s-Vorschau, Audio, Auswahl/Abbruch, Baudrate, BFO- und Exit-Wiederherstellung testen.

## RTTY 147 kHz workaround / additional USB preset (21.11.2026)
- Latest code commit on `development`: `6f041ec34c24f462e3a9ac1d3e8961800df6b62e`.
- In the existing running RTTY decoder action submenu, `PINNEBERG DDH 47` at 147 kHz AM now uses an experimental USB-first, then AM reinitialization sequence. The selected receiver band's lower limit is temporarily set to 147 kHz only while the normal band initialization runs; the original 150 kHz limit is restored immediately afterward.
- Added `PINNEBERG DDH 47 USB` as a separate local-only RTTY preset directly after the 147 kHz AM entry. It uses 50 baud and the same two-second preview/commit behavior.
- Important scope: the USB preset is defined locally in `RttyUi.cpp`; `DecoderFrequencyList.h` and the top-level `Decoder Frequencies` browser are unchanged.
- Both 147 kHz paths are experimental and unverified on hardware. No build, Actions run or flash was performed. Next step is the user's manual OSPI-DE build on `development`, then test 147 kHz AM audio after USB→AM switching and RTTY decoding on 147 kHz USB. Also verify preview rollback restores the original band state and 150 kHz minimum.

## FT8 country-code fallback (21.11.2026)
- Latest UI styling commit: `5605a3b672421f6b450f326a4cb7cc53c93e25eb`.
- Country codes shown when no flag graphic exists (e.g. `PL`) are now plain cyan two-letter text without the surrounding frame. Actual flag graphics keep their prior styling.
- Changed only the fallback drawing branch in `ats-mini/src/ftx/FtxUi.cpp`; no FT8 decoding/timing behavior changed. No build or hardware test performed.

## FT8 offline signal-derived slot synchronization (21.11.2026)
- Added a persistent TIME SYNC choice to the FT8 Actions menu: ONLINE (existing UTC/NTP slot timing) or OFFLINE (slot phase recovered from successfully decoded FT8 transmissions). The selection is stored in ESP32 NVS using Preferences and survives decoder exit, firmware restart, and power-off. Default for devices without a saved preference is ONLINE.
- The setting is FT8-specific. FT4 keeps its existing UTC/NTP timing and still requires a valid system clock.
- Offline mode does not call NTP, does not require clockAvailable(), and keeps Wi-Fi off while the decoder runs, as before. It does not set or fake the system wall clock and cannot provide an absolute UTC date/time.
- Offline acquisition stores a rolling 15-second window of 4 kHz audio (60,000 int16 samples) in PSRAM and retries a signal scan every 2.5 seconds. A successful FT8 candidate supplies its measured symbol/time offset; that offset establishes the 15-second slot grid using the monotonic ESP timer. Normal per-slot decoding then follows that grid. After six consecutive empty slots, the decoder drops the lock and returns to rolling signal acquisition.
- The FT8 page displays SIG SCAN while searching and SIG LOCK after signal-derived synchronization. The Actions menu shows the saved online/offline choice. Switching modes while FT8 is open restarts the decoder service without leaving the page; selecting ONLINE requires an already-valid UTC clock. If UTC is not available, the selection is rejected with a status hint so the user can exit, restore Wi-Fi/NTP, and switch afterward.
- Offline messages carry a monotonic slot identifier and are never presented as UTC. UTC-based LittleFS logging is unavailable in offline mode; an active UTC log is stopped when switching to offline. Online logging behavior is unchanged.
- The FT8 country-code fallback frame removal remains intact.
- Source-only implementation on development. No build, GitHub Actions run, flash, or hardware test was performed. User must manually run the OSPI-DE build and test on the ATS Mini. Recommended checks: offline start with no UTC clock/Wi-Fi, wait for SIG LOCK and decode, verify re-acquisition after six empty slots, toggle modes, verify the choice survives decoder exit and full power cycle, and confirm FT4 still requires/uses UTC.
- Code commits: cb05e59bdbe85d5a95997f3341c1da0b2eeefc38, f4f8e85ac25d485610b6208f783a23fda5c2f35f, 7d0e62a1760e4ffa1074712ea46de3508150df76, 01b9b03b440e22455ef46357f7e9d5447829f96a, 236328d3b0008d71556175c5cb18534361013ffb, 8029b9a3c0cf6a21cf88306defce9d881180cc9e, b589bc7b3be69ee051ff26effb38d08ba87838c2, 88e5dec419bcc7af42d5c8453854308fa2626895, d9cd59c4911826b6c86b52afe7d3831d2477fce0, 0a4bd171c345d33150d5139f492e97ab63e59892, 7842c9dcc80387dcb52ba6ae8e76757c2a674ce7. Additional diagnostics and audio-gap recovery commits: b7e5ab7cea0435140dc4ac8f0fced0c17aa453c0, 44f5eb6c05c334cac318333450217fec823630e7.

- FT8 UI follow-up: moved the SPK ON/OFF indicator left from x=151 to x=126, closer to the frequency, and removed the SIG SCAN/SIG LOCK status text from the top row to avoid overlap. Offline synchronization remains active and selectable; only its redundant on-screen status label was removed. Code commit: 3f58403a146ae9232ab7ea18f5ecafd01edaabcb.

## RTTY 147 kHz removal and audio frame buffer fix (21.11.2026)
- User confirmed both Pinneberg DDH47 147 kHz RTTY presets (AM and the local USB variant) must be removed from the running RTTY decoder preset menu because neither starts/works on the receiver.
- Removed the local-only `PINNEBERG DDH 47 USB` entry and removed the shared 147 kHz AM preset's `DecoderKind::RTTY` classification. The 147 kHz AM receiver preset remains available in the general Decoder Frequencies browser as a receiver-only preset; it is no longer offered as an RTTY preset. Other Pinneberg RTTY presets remain unchanged.
- Removed the experimental 147 kHz band-floor override and USB-first/AM reinitialization workaround from `RttyUi.cpp`; all remaining RTTY presets now use the normal supported-band selection path.
- Corrected `RttyService.h` audio frame storage from 512 to 1024 floats, matching `kFrameSamples=1024` in `RttyService.cpp` and preventing out-of-bounds writes during tone analysis/decoding.
- Changed: `ats-mini/src/rtty/RttyUi.cpp`, `ats-mini/src/rtty/RttyService.h`, `ats-mini/src/radio/DecoderFrequencyList.h`.
- Source-only changes on `development`. No build, GitHub Actions run, flash, or hardware test was performed. User should run the OSPI-DE build and verify RTTY decoder startup plus all remaining amateur/DWD presets. The 147 kHz AM entry remains only as a general receiver preset and is not an RTTY decoder option.
- Code commits: c97847a6db4baf845934aa86689c453882238305, 2ea3ef75564f1b759f5f5d45e9da4c9b691a9b91, 2b8d510446b777511e1425f82cbe911f67978c75.

## Future feature: NAVTEX text receiver (planned after current ATS Mini Dev ports)
- User approved NAVTEX as a future standalone decoder feature to be ported only after the current ATS Mini Dev port work is completed. This is a handoff/planning item only; do not start implementation as part of the current ports.
- Target hardware remains ATS Mini V4 (ESP32-S3 + SI4732), using the existing supported 150 kHz–30 MHz receive range; no hardware modification is planned.
- UI is deliberately text-first: no waterfall or spectrum display. Show the incoming message as it is decoded, with new text appended and older text scrolling upward. Keep the page focused on readable message text and compact receiver/message status.
- Implement a separate NAVTEX/SITOR-B decoder path. NAVTEX is not plain RTTY: it requires SITOR-B/CCIR-476 character handling, synchronization and forward-error-correction (FEC), plus message framing and validation.
- Frequencies/presets requested: 518 kHz international NAVTEX (normally English), 490 kHz national/local-language NAVTEX, and 4209.5 kHz HF NAVTEX. Presets should be selectable from the NAVTEX Actions submenu; no separate manual Frequency item is currently required.
- Planned NAVTEX Actions submenu: START NAVTEX, STOP NAVTEX, NAVTEX PRESETS, MESSAGE LOG, CLEAR LOG, BACK. Presets contain the supported NAVTEX frequencies and their labels.
- Completed messages should be archived in LittleFS and remain readable after decoder exit/reboot. Live display and archive browsing are separate functions. Use message identifiers to detect duplicates; only mark a message complete after its NNNN end marker. Preserve/label incomplete receptions separately rather than presenting them as complete.
- Reuse existing receiver/audio infrastructure only after checking its sample-rate, bandwidth, capture ownership and lifecycle constraints. Do not assume the shared 4 kHz FT8/CW audio service or the separate 8 kHz RTTY capture is automatically suitable; do not modify existing CW, FT8/FT4 or RTTY behavior to make NAVTEX work.
- Keep the implementation isolated in NAVTEX-specific service, decoder and UI files, with localized German/English menu strings. No changes to TEF6686/Clean layouts or unrelated radio features.
- No code has been written, no build/Actions run, no flash and no hardware test performed. User will port/test after current ATS Mini Dev ports.

- Work only on `development`; leave `main` untouched. Do not compile or start Actions unless the user explicitly asks.
- Preserve existing FT8/FT4, CW, RTTY and all radio layouts/presets. Preserve the LILYGO GPIO11/SPI exclusion.

- USB und Slot-Synchronisation sind wesentlich. Mehr als ungefähr zwei Sekunden Zeitfehler können Decodierung verhindern. Keine erfundene UTC-Zeit und kein vorgetäuschter Slot-Lock.
- Anzeige: empfangene Nachrichten zeilenweise als Lauftext; neue Zeilen unten, ältere automatisch nach oben. Pause/Weiter und manuelles Zurückblättern. Empfang und Logging laufen unabhängig von der Anzeige-Scrollposition weiter.
- Kein Build, keine Actions, kein Flash und kein Hardwaretest durch den Assistant.

- AUTO/MULTI speed detection remains a planned feature after individual modes are validated. Accept a speed only after mode-specific synchronization, channel decode and CRC validation. Benchmark parallel mode decoding against a lower-cost candidate scheduler; do not overload the ESP32-S3.

- NORMAL at 4 kHz is 640 samples/symbol, 160 ms/symbol, eight orthogonal tone bins spaced 6.25 Hz. Confirm the receiver's actual audio center/passband and GPIO11 capture response on the hardware; a center near 1 kHz is only an initial measurement target, not an assumed setting.
- A 15-second mono int16 raw ring window is 120,000 bytes. Keep AudioCaptureService callbacks producer-only and short; DSP, sync search, LDPC and parser belong in a worker. Count overruns and reject frames with audio gaps.
- Source-only documentation update. No firmware code, build, Actions, flash or hardware test performed.

- Actual AudioCaptureService source inspected: software-timed analogRead() on GPIO11 (not I2S/DMA), nominal 4 kHz scheduler, 24-sample callbacks, periodic vTaskDelay(1) and timing-base reset every 2,000 samples.
- Callback timestamp uses gettimeofday() at block delivery and back-calculates a block start; it is not a monotonic per-sample hardware timestamp. Sample-rate stability/jitter remains unverified.

**Fortsetzen:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development` בלבד. `main` nicht ändern.

- Der Callback kopiert nur den 24-Sample-Block in eine begrenzte 96-Block-FreeRTOS-Queue, erfasst esp_timer_get_time() bei Callback-Eintritt und zählt Callback-/Queue-Drops. Er wertet keine Audiosamples aus und ignoriert den Wall-Clock-Zeitstempel für die Taktmessung.
- Ein separater Worker ermittelt Callback-Abstands-Min/Max/Mittelwert, eine aus Blockabständen geschätzte effektive Ausgaberate, längere Lücken/fehlende Blöcke sowie ADC-Min/Max, DC/Mittelwert, AC-RMS und Near-Rail-Clipping. Ein PSRAM-first-Ringpuffer (Fallback interner Heap) hält die letzten 4.096 Samples (nominal ca. 1,024 s) für spätere Spektralanalyse bereit.
- LILYGO GPIO11/SPI-Ausschluss bleibt erhalten. Bestehende FT8/FT4-, CW-, RTTY- und Layout-Dateien wurden nicht geändert.
- Noch kein Build, kein prek, keine GitHub Actions, kein Flash und keine Hardwaremessung. Code ist nicht compiler-verifiziert.

- Commits on development: 25d2723c6a97e92b48671481b1395b279d73d16f, b889bd8d3dbc36917097823ce79365110b969762, 0ed599949f1ed0b5f428b36ec501bdad7e9db337, fa04aa000084fd63524753addd412689600e8436, fd822658bd84d152f8b299ed13788fb266b4343e.
- No compile, Actions, flash or hardware test.

- UI follow-up: while the synthetic source is active, the monitor now labels it SYNTH / NOMINAL 4 kHz instead of implying GPIO11 is being sampled (commit 6f659ff205a64b6922ee772c5a882e0fe26fb927).

- No build/Actions/flash/hardware test was performed. Continue only on development; main untouched.

## FM-DX adaptive filter and screen — 21.11.2026

- Automatic firmware workflow disabled for push events on `development`; only `workflow_dispatch` remains. Manual build is available when the user chooses. Workflow commit: `e14df4ad19c661cca25eaceb3a1d210cf3ea7751`. No build was launched.
- FM-DX implementation added under `ats-mini/src/radio/`: `FmDxController.h/.cpp` and `FmDxUi.h/.cpp`.
- Controller is FM-only, saves/restores the actual current SI4735 FM bandwidth, starts at 60 kHz, then uses RSSI/SNR hysteresis and a 6-second minimum dwell to select 40/60/84 kHz. It does not modify the band's persisted bandwidth index, AGC, or existing SI4735 stereo blend.
- Dedicated screen is 320×170, dark navy/cyan/neon green, with frequency, RSSI, SNR and filter status. Short click pauses/resumes automatic filtering; long press exits/restores. Menu item appended in German, English and Italian. Existing layout renderers were not changed.
- Integration: `CMD_FM_DX` in `Menu.h`, draw dispatch in `Draw.cpp`, menu actions in all three menu sources, loop/button/encoder and RSSI hooks in `ats-mini.ino`, stop-before-band-switch, and `src/radio/*.cpp` Makefile wildcard.
- Static checks only (balanced braces and menu entries). No compilation, Actions, flash, or hardware validation. User starts the respective build manually. Initial RSSI/SNR thresholds need real receiver testing and may need calibration.
- Work only on `development`; do not touch `main`.

## FM-DX UI verification follow-up (2026-11-21)
- Reworked `ats-mini/src/radio/FmDxUi.cpp` into the compact 320x170 monochrome DX instrument screen: left-aligned frequency, station/RDS clock, 20-segment red/yellow/green RSSI meter, SNR, PI, PTY, two-line RadioText, filter and AUTO/PAUSE status.
- Static source audit confirmed the menu entries/actions exist in German, English and Italian; `CMD_FM_DX` dispatches to `drawFmDxPage()`; `fmDxUiTick()` requests 500 ms redraws; RSSI/SNR are sampled through the existing `processRssiSnr()`; the Makefile wildcard includes `src/radio/*.cpp/.h`.
- Confirmed FM bandwidth table indices: array positions map to device indices Auto=0, 110k=1, 84k=2, 60k=3, 40k=4. The controller's 40/60/84 device indices therefore match the existing table.
- Hardened lifecycle for external/remote band changes: the FM-DX page exits when the mode is no longer FM, and the controller no longer attempts to restore an FM filter while the receiver is in AM/SSB. Also made new UI variadic format arguments explicitly unsigned.
- Remaining validation limits: no compilation, GitHub Actions, flash or hardware test was run. Live stereo indication is now implemented using the inherited SI4735 FM_RSQ_STATUS pilot and blend getters (see the later FM-DX live stereo indication entry). RSSI/SNR thresholds and filter decisions still require real receiver testing/calibration; they are not validated performance thresholds.
- Work remains on `development` only; `main` was not targeted. User starts the build manually.

## FM-DX live stereo indication — 2026-11-21
- Research confirmed that the inherited PU2CLR SI4735 API exposes `getCurrentReceivedSignalQuality()`, `getCurrentPilot()` and `getCurrentStereoBlend()`. The SI4735 FM_RSQ_STATUS response reports the detected 19 kHz stereo pilot and blend percentage; this is a live receiver measurement, not the configured `fmStereoIdx` setting.
- `ats-mini/src/radio/FmDxUi.cpp` now polls FM_RSQ_STATUS on the existing 500 ms FM-DX refresh and displays `STEREO xx%`, `MONO`, or `MONO LOCK` when forced-mono mode is selected.
- The forced-mono setting is respected in the display even if a pilot is detected. In automatic mode, pilot presence and the chip's blend percentage are shown.
- Source change committed on `development`: `7898b6999726e7644c03688f7207c91b87171fcc`.
- No build, GitHub Actions run, flash or hardware test was performed. User should verify on a known mono station, a strong stereo station, a weak/blended station, and with forced mono enabled. No change to `main`.

## Quiet startup volume and silent FT8/FT4 monitoring — 2026-11-21
- On every boot, the runtime receiver volume is now forced to 10/63 after saved settings are loaded. This deliberately overrides the previous session's saved volume for startup only; the user can raise it manually after boot.
- FT8/FT4 still raises the SI473x output volume to 50/63 while the decoder is active, then restores the pre-decoder volume on exit. Decoder capture/DSP samples are unchanged.
- FT8/FT4 now always enters with the external speaker muted (speaker toggle OFF), while the amplifier remains powered for the existing GPIO11 decoder audio tap. The user can turn the speaker ON explicitly in the decoder Actions menu. On exit, the speaker mute/amplifier state from before entering the decoder is restored.
- Scope: `development` only. No build, GitHub Actions, flash or hardware test was run; user performs the OSPI-DE build and device verification. `main` remains untouched.

## Build #27 rollback and staged recovery plan — 2026-11-25
- User manually flashed the known-good Build #27 BIN through Recovery after the newer firmware continued resetting. FT8 was started immediately and ran continuously without a reset during the user's observation. This is a user-reported hardware result, not an assistant-run test.
- The user explicitly chose Build #27 as the new stable source baseline. The `development` branch was rolled back by a new commit that restores the complete Git tree from known-good Build #27 source commit `eaffd59bd1dea50ebe2fd56d223c04c3fcd7f5a7` (Build #27 run `44955265017`). Rollback commit: `58dc7ed9c9c1ec9ecf62c70a7b70ecf06ddb6982`.
- The rollback is on `development` only. `main` and `backup/development-2026-11-24` were not modified. The rollback commit preserves the prior development history as its parent while setting the source tree to the Build #27 tree.
- Do not restore recent features in bulk. Reintroduce changes one isolated step at a time, with user testing between steps. The first planned addition is the complete current menu/UI design only: main menu, all relevant submenus, decoder category/section and the FT8/FT4 decoder Actions menu, matching the current design one-to-one. This is a future step; it has NOT yet been applied to the Build #27 tree.
- Keep the Build #27 FT8/FT4 decoder implementation protected. Do not modify `ats-mini/src/ftx/FtxDecoderService.cpp` or decoder DSP/logic as part of menu restoration. Only menu presentation/navigation files may be considered, after inspecting exact Build #27 and pre-rollback source versions.
- No build or GitHub Actions run was triggered by the assistant. The user will initiate and flash builds manually. Before asking for the next build, inspect Actions history and identify the next run number.

## UI- und Layout-Rückholung auf Build-#27-Basis — 2026-11-25
- Ausgangsbasis bleibt der bekannte stabile Build-#27-Quellstand. Ausschließlich Branch `development`; `main` und `backup/development-2026-11-24` bleiben unangetastet.
- Erste reine Layout-Portierung abgeschlossen: `ats-mini/Layout-HJB.cpp` und `ats-mini/Layout-TEF6686.cpp` wurden auf den dokumentierten UI-Stand vor dem Build-#27-Rollback zurückgeführt. Referenz-Stand: `e045eff3c77fb6c20274cc833d2921ac8f51da09`.
- Commits: `a3bdfda3b3b9fa66d92fd92df68ad0c4894f4ebd` (HJB), `9887f8dd2284046bb187f575370c1fb4da65e976` (TEF6686).
- Die Änderungen betreffen die Layoutdarstellung; sie sind nicht kompiliert oder auf Hardware getestet. Kein Build und keine GitHub-Action wurde gestartet.
- UI-Portierung ist ausdrücklich noch NICHT vollständig. Als Nächstes Menü-Hauptansicht, Untermenüs, Decoder-Aktionsmenüs und weitere reine Darstellungsänderungen anhand der Commit-Historie prüfen und einzeln portieren. Keine vollständigen Mischdateien übernehmen, wenn sie gleichzeitig Audio-, Decoder- oder sonstige Funktionsänderungen enthalten.
- Frequenzdarstellung besonders prüfen: Positionierung der Ziffern/führenden Nullen sowie MHz/kHz-Einheiten und layoutbezogene Frequenzanker. Die bereits im Build-#27-Baseline vorhandene Änderung `011ec9d26f0b98fce1016f7e4b86eae5ddc55dc4` ist dort bereits enthalten; nicht doppelt anwenden.
- FT8/FT4-Decoderlogik und `ats-mini/src/ftx/FtxDecoderService.cpp` bleiben geschützt und unverändert. AudioCapture, ADC-Konfiguration, CPU-Takt und Partitionstabelle nicht ändern.
- Teststrategie: Nach jeder einzelnen UI-/Funktionsrückholung baut und testet der Nutzer manuell. FT8 nach jeder Änderung laufen lassen. Bei Reset nach zuvor stabilem Stand den zuletzt integrierten Commit direkt mit dem vorherigen stabilen Stand vergleichen; mögliche Wechselwirkungen anschließend gezielt isolieren.

- Zusätzliche reine Menüdarstellung portiert: In `Menu_german.cpp.src` und `Menu_english.cpp.src` wurde die Auswahlmarkierung der drei-zeiligen Vollbildmenüs auf den späteren Entwicklungsstand gebracht (doppelter blauer/cyanfarbener Außenrahmen, transparente Zeile mit Konturmarkierung, weiße Menütexte). Commits: `157975c8afd422c9d51038bb1adbec47da363275` (DE), `7d02e0420a6645b56f18350b6f77d1ad9a1981d8` (EN).

- Decoder-Aktionsmenüs visuell vereinheitlicht, ohne Menüaktionen oder Decoderzustände zu ändern: `ats-mini/src/ftx/FtxUi.cpp`, `ats-mini/src/rtty/RttyUi.cpp` und `ats-mini/src/cw/CwUi.cpp`. Auswahlzeilen sind jetzt konturiert statt vollflächig gefüllt; Menüfenster haben einen klareren doppelten Rahmen und die Einträge bleiben weiß. FT8/FT4-DSP und `FtxDecoderService.cpp` nicht geändert. Commits: `fd083cbbece5b8d03f4db5a1c626e3c4ecb14e96`, `2ef0197e9a633e9e3415a67b6d48aafee4886ce7`, `b6b6768b6d4a0041b80ead77735838584d940cec`.

- Italienische Haupt- und Einstellungsmenüs auf die scrollende Drei-Zeilen-Darstellung gebracht. Die italienischen Bezeichnungen und vorhandenen Menüaktionen bleiben erhalten; alle 22 Einstellungen bleiben sichtbar. Änderung ausschließlich in `ats-mini/Menu_italian.cpp.src`; Commits: `d46ba71c07e3ab6807ad756b3c15f6b18d74c39e`, `0466a273dd0c3940128344ad6ede40e3e851749c`.

## Aktueller Stand — UI-Menü-Rückholung abgeschlossen (2026-11-25)

Dieser Abschnitt ersetzt die älteren Planungsnotizen oben, die die Menü-Rückholung noch als offen beschreiben.

- Branch ausschließlich development. main und backup/development-2026-11-24 wurden nicht verändert.
- Hauptmenü in EN/DE/IT: Volume, Keypad, Band, Mode, BFO, Steps, Seek, Scan, Memory, Squelch, Bandwidth, Frequency, AGC/ATTN, AVC, SoftMute, Dual RX, VFO A/B, VHF Spectrum, All Band Spectrum, UI Layouts, Programmes, Settings, Back.
- Decoder-Frequenz-Back führt zurück in das Decoder-Untermenü. CW besitzt zusätzlich ein Frequenz-Preset-Untermenü mit Vorschau; RTTY- und FT8/FT4-Aktions-/Preset-Menüs verwenden den gemeinsamen DecoderMenuUi-Renderer.
- Die drei Sprachdateien enthalten die Vollbild-Menüs und Popup-Renderer. Italienische Einstellungen zeigen ebenfalls die Back-Zeile korrekt; DAB-Layoutname und XXL-Umlautpunkte wurden an EN/DE angeglichen.
- Radio-Regler, Volume und Brightness verwenden die Vollbild-Popups. Volume bestätigt zurück ins Hauptmenü; Mode, Steps, AGC/ATT, Bandwidth, SoftMute, BFO, Band und UI-Layouts kehren nach Bestätigung zum Radio-Bildschirm zurück.
- CW-, RTTY- und FT8/FT4-UI-Layouts wurden auf den gemeinsamen Renderer gebracht. CW-Langdruck beendet den Decoder passend zum Footer. RTTY-Interaktions-/Tick-/Displayfunktionen sind vollständig erhalten.
- Layout-Historie bewahrt: HJB und TEF6686 enthalten neuere Designänderungen als Build #27 und bleiben im aktuellen development-Stand. Clean, DABStyle, Decoder, Default, NewUI, SMeter und TinyRadio entsprechen dem Build-#27-Stand.
- Makefile verfolgt jetzt alle Layout-*.cpp-Dateien, src/cw/*.cpp, src/cw/*.h und src/DecoderMenuUi.h als Abhängigkeiten.
- Schutz: FtxDecoderService.cpp bleibt bytegenau auf Build-#27-Stand. CwDecoderService und RttyService wurden in diesem UI-Pass nicht geändert. Kein Decoder-DSP-/Audio-Capture-Kern wurde im Zuge der UI-Portierung geändert.
- Statischer Integrationsaudit abgeschlossen: Funktions-/Service-Aufrufe geprüft, alle verwendeten Service-Methoden sind in den aktuellen Headern vorhanden, Klammern ausgeglichen. Kein Compilerlauf, keine GitHub Action, kein Flash und kein Hardwaretest gestartet.
- Nächster Schritt: manueller OSPI-DE-Build durch den Nutzer, danach Hardware-Härtetest. Erst nach erfolgreichem UI-Test weitere Funktionsänderungen einzeln zurückholen und FT8 nach jedem Schritt auf Resets prüfen.

## WLAN- und EiBi-Pop-ups — 2026-11-25
- WLAN-Info als zentriertes, read-only Fenster über dem aktiven Radiolayout zurückgeholt; Klick schließt es zur WLAN-Auswahl. Menüoption in EN/DE/IT.
- Statusmeldungen (auch EiBi) erscheinen als kompakte, mittige Overlays statt als bloßer Text auf dem Layout. Radiohintergrund bleibt rundherum sichtbar.
- WLAN-Info bleibt bis zum Klick geöffnet. Volume/Helligkeit und andere Einstellungs-Pop-ups bleiben unverändert.
- FT8/FT4, AudioCapture, EIBI.cpp und Layout-Renderer nicht geändert. Nur Quelltextprüfung, kein Build/Flash/Hardwaretest.
- Änderungen auf development: Draw.cpp, Menu.h, Menu_english.cpp.src, Menu_german.cpp.src, Menu_italian.cpp.src, ats-mini.ino. DEVELOPMENT_HANDOFF.md ergänzt.

- Commitfolge der Rückholung: Draw.cpp f81a0fa6bfe20a874e47cf64bd039db4b89e5f5a; Menu.h a1faf412edc5d952c5ebe265701dbdaf0b57262b; EN 71e80086ab2760c8ae25097ae8a4d301f1c537ab; DE 1803624d9637e979d8111cd191ac64c9d8246d6e; IT c008db4bb75384868406dfbfe338a7ee0b5bc2f1; timeout a1417207dd4c651a30ec1f8de4deab528732a755; changelog 5abb99fbbed4ac1b2fd8287fb4a08c557ff9b54e.

## Volume- und Helligkeits-Rückkehr zum Radiolayout — 2026-11-25
- clickVolume() setzt nach Bestätigung jetzt currentCmd = CMD_NONE statt zurück ins Menü zu springen.
- Der Klick auf CMD_BRT bestätigt die Helligkeit und setzt ebenfalls currentCmd = CMD_NONE statt in die Einstellungen zurückzukehren.
- Die vorhandenen Volume- und Helligkeits-Dialoge sowie ihre Encoder-Bedienung bleiben unverändert. Nur das Ziel nach Bestätigung wurde geändert.
- In EN/DE/IT-Menüquellen identisch umgesetzt. WLAN-/EiBi-Overlays bleiben unverändert.
- FT8/FT4, AudioCapture, Decoder und Layout-Renderer nicht geändert.
- Quelltextänderung und statische Prüfung; kein Build, keine GitHub Action, kein Flash und kein Hardwaretest durchgeführt.

## WLAN-Hostname auf mini-os.local — 2026-11-25
- Die WLAN-Statusmeldungen für Client- und Access-Point-Verbindung nennen jetzt `mini-os.local` statt `atsmini.local`.
- Der mDNS-Dienst startet mit `MDNS.begin("mini-os")`, damit `http://mini-os.local` aufgelöst wird.
- Zusätzlich wird vor dem Verbindungsaufbau `WiFi.setHostname("mini-os")` gesetzt, damit der DHCP-Hostname im WLAN ebenfalls konsistent ist.
- Nur `ats-mini/Network.cpp` geändert; Menü-/Popup-Verhalten und FT8/FT4-Decoder unangetastet.
- Statische Quelltextprüfung durchgeführt; kein Build, keine GitHub Action, kein Flash und kein Hardwaretest durchgeführt.

## Aktueller Stand — 25.11.2026 (maßgeblich)
- Build #97 ist die vom Nutzer bestätigte neue stabile Referenz; Build #96 ist abgelöst.
- CB- und RTTY-Decoder-UI sind fertig und bestätigt; keine offenen UI-Korrekturen.
- Nächste Aufgabe: HF Bandmonitor. Zuerst Backup-Implementierung untersuchen, dann isoliert in eigenen .cpp/.h-Dateien integrieren.
- FT8/FT4-Decoder und gemeinsam genutzte Decoderpfade bleiben unangetastet. Hilfslogik bei Risiko privat kopieren/implementieren.
- MIT-Lizenz und Herkunft aller neuen Komponenten prüfen; keine GPL-Komponenten übernehmen.
- Ausschließlich development; main nur bei ausdrücklicher Anweisung „Bitte Main überschreiben“. Vor jeder Änderung aktuelle Datei und SHA abrufen.
- Keine Builds/Actions/Flash/Hardwaretests ohne ausdrücklichen Auftrag.

## HF Bandmonitor — Integration committed, build pending (25.11.2026)
- Nutzerbestätigung: Die vorhandenen Datenquellen, Bewertungen und Schätzungen sind genau so gewollt; insbesondere UKW/FM aus dem 2-m-Status. Fachliche Auswertung nicht verändern.
- Eigenständiges Modul `ats-mini/src/radio/BandOpeningService.cpp/.h` aus dem Backup selektiv in `development` integriert.
- Menüpunkt `HF BANDMONITOR` unter `PROGRAMME` in Deutsch, Englisch und Italienisch; Reihenfolge: Decoder, HF Bandmonitor, FM-DX, Zurück.
- Eigene Anzeige und Bedienung: Drehgeber blättert durch 15 Seiten, Klick fordert Aktualisierung an, langer Druck beendet den Monitor.
- WLAN wird ausschließlich über den vorhandenen Status (`getWiFiStatus() == 2`) gelesen. Keine Änderungen an `netInit()`, `netStop()` oder der bestehenden WLAN-Verwaltung.
- **Keine Logging-Geschichten:** Sämtliche übernommenen Debug-/Standard-Logger-Aufrufe und die Logger-Abhängigkeit wurden entfernt.
- ArduinoJson 7.4.2 wurde beiden Build-Profilen in `ats-mini/sketch.yaml` hinzugefügt (MIT-Lizenz).
- Decoder, Audio-Capture, Decoder-Timer und Interrupts wurden nicht absichtlich geändert.
- Geänderte Dateien: neue Service-`.cpp/.h`; geändert: `Menu.h`, drei Sprach-Menüdateien, `Draw.cpp`, `ats-mini.ino`, `sketch.yaml`.
- Änderungen sind direkt auf `development` committed. Statische Quelltextprüfung läuft noch. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest durchgeführt; Kompilierung und Geräteverhalten sind noch nicht verifiziert.

## HF Bandmonitor — static pre-build audit (2026-11-25)
- The pre-build review found and fixed two concrete integration issues directly on `development`: `fetchConditions()` now declares `using Status = BandOpeningService::Status;`; `ArduinoJson (7.4.2)` is now also listed in the `esp32s3-qspi` profile.
- Fix commits: `eff1c57276e635ce305b1b0145ca713a46afaafe` (Status type), `28b701ae7f59df138986f1baa00f9a6c58a3643a` (QSPI dependency).
- Static re-check: the DE/EN/IT menu action calls `bandOpeningUiOpen()`; Draw dispatch exists; encoder page navigation, click refresh, long-press exit, and timeout exemption are present.
- No `netInit()`/`netStop()` calls in the Bandmonitor service; no logger calls. Existing decoder/audio files were not changed.
- Still pending: actual compiler and runtime/hardware validation. No build, Actions run, flash, or hardware test was started.

## Maßgeblicher aktueller Stand — Build 98 (25.11.2026)
- **Build #98 ist die neue stabile Referenz.** Nutzerbestätigung nach eigenem Build und Hardwaretest: „Alles läuft mega, Bandmonitor auch“. HF Bandmonitor ist damit erfolgreich auf dem Gerät bestätigt.
- Build #97 ist abgelöst und nur noch Historie.
- Nächster vereinbarter Schritt: CW-Decoder gezielt anhand des RESONIK-Quellcodes verbessern. Noch keine CW-Datei geändert.
- Bekannte Ansatzpunkte aus dem bisherigen Vergleich: dynamische CW-Tonfrequenz anhand des tatsächlich gewählten SI4735-Filters statt fest 700 Hz; Sampling/ADC-Timing untersuchen, aber gemeinsame AudioCaptureService-Architektur erhalten; möglichen Verlust ganzer 24-Sample-Blöcke durch nicht blockierende Mutex-Abfrage prüfen; synthetische CW-Hosttests in unser Projekt übernehmen.
- Bestehendes CW-Layout und Bedienung beibehalten. FT8/FT4 und andere funktionierende Decoder schützen. Keine separate zweite ADC-Sampler-Task neben AudioCaptureService einführen.
- Spätere RESONIK-Ideen (noch nicht beauftragt): Band View/Auto-Store, Beacon Tracker/Propagation, Signal Logger, Backup/Restore, CAT-Steuerung.
- Weiterhin ausschließlich development; main nur nach ausdrücklicher Anweisung „Bitte Main überschreiben“. Vor jeder Änderung bestehender Dateien Inhalt und SHA aus GitHub abrufen. MIT-Lizenz und Copyright-Hinweise erhalten. Beide Handoff-Dateien nach sinnvollen Änderungen aktuell halten.
- Builds/Actions/Flash/Hardwaretests führt der Nutzer selbst aus, sofern nicht ausdrücklich anders beauftragt.

## CW-Decoder-Upgrade — Stand 26.11.2026
- Build #98 bleibt stabile Referenz; HF Bandmonitor vom Nutzer erfolgreich getestet.
- CW-Ton folgt jetzt dem aktiven SI4735-SSB-Filter: Device-Index 4 (0.5k) → 500 Hz; Index 5 (1.0k) → 1000 Hz; sonst 700 Hz. Für USB/LSB; bei Öffnen der CW-Seite, nach CW-Preset-Wechsel und beim Zurücksetzen einer abgebrochenen Preset-Vorschau gesetzt.
- Bei Tonänderung werden Decoderzustand und angezeigte CW-Daten zurückgesetzt. Layout und Bedienung bleiben unverändert.
- Geändert: `src/cw/CwUi.cpp`, `src/cw/CwDecoderService.cpp`; Commits 646c994a162286fd0dac7335821c3f84cf270ae5 und 6036bf31a94911b97960740e2bf3f35a6e2f1350.
- Host-Test hinzugefügt: `ats-mini/tests/TestCwDecoder.cpp` (synthetische 4-kHz-Signale mit 500/700/1000 Hz und 30 WPM); MIT-Attribution enthalten. Test wurde nicht ausgeführt.
- Keine separate RESONIK-ADC-Task übernommen; gemeinsame AudioCaptureService bleibt unverändert. Nonblocking-Mutex-Blockverhalten bleibt unverändert, weil Warten im Audio-Callback die gemeinsame Sampling-Task blockieren könnte.
- FT8/FT4 einschließlich Decoderkern und AudioCapture-Pfad unangetastet. Keine Firmware-Kompilierung/Action/Flash/Hardwareprüfung durch den Assistenten. Nächster Schritt: Nutzer-Build #99 und CW-Empfangstest mit 0.5k-, 1.0k- und breiterem Filter.

## RTTY-Decoder-Upgrade nach RESONIK R5 — 26.11.2026
- RTTY-DSP-Kern an RESONIK R5 `DigiDecoders.h` / `Digi::Rtty` angelehnt: bitlange kohärente Tonfilter, unabhängige Peak-Normalisierung, parallele Normal-/Reverse-Framer, Framingqualitäts-basierte AUTO-Polarität und ITA2/USOS.
- ATS Mini behält den bisherigen 8-kHz-Eingang und die vorhandene RTTY-Capture-/Queue-Architektur. Kein Wechsel auf RESONIKs separate 6-kHz-Audioarchitektur.
- RTTY-Signalhaltezeit: acht 1024-Sample-Fenster (ca. 1 s), um kurze Fades zu überbrücken.
- Neu: `ats-mini/tests/TestRttyDecoder.cpp` mit synthetischem TEST-Signal für beide Polaritäten bei 45.45 Bd / 170 Hz Shift. Noch nicht kompiliert/ausgeführt.
- Geänderte RTTY-Dateien: `src/rtty/RttyDecoder.cpp/.h`, `RttyService.cpp/.h`; FT8/FT4, CW und AudioCaptureService unangetastet. Bestehende MIT-Lizenzdatei `src/rtty/LICENSE.md` deckt die RESONIK-Herkunft ab.
- Commits: `df768e4`, `90019ea`, `01f7564`, `665f731`, `f9502b6`, `2403ee9`, `18576c4`; DEVELOPMENT_HANDOFF ergänzt.
- Kein Firmware-Build, Testlauf, Actions, Flash oder Hardwaretest durch den Assistenten. Build #98 bleibt letzte bestätigte stabile Referenz. Nutzer soll Build erstellen und RTTY mit 45.45 Bd, normal/invertiert sowie 50 Bd / DWD-Shift testen.
- Zusätzlicher Empfangs-Fix im Tonfinder: Die Eingangssamples sind in `processSamples()` auf ADC-Full-Scale normiert; die bisherige absolute Paar-Power-Schwelle 500 war damit unangemessen hoch. Schwelle auf 2.0 im normalisierten Power-Bereich angepasst. Commit `4a26403ec5450acbdb334eefef93ed91360577fb`. Diese Schwelle ist eine erste technische Skalierung und muss am Gerät auf Fehltrigger/Empfindlichkeit geprüft werden.

## CW/RTTY live spectrum — implementation 2026-11-26
- CW und RTTY erhalten je einen unabhängigen Actions-Menüpunkt SPECTRUM (ON/OFF); Standard bleibt S-Meter (OFF). Die Darstellung ersetzt ausschließlich den bisherigen S-Meter-Bereich.
- Die Spektrumanalyse verwendet einen begrenzten Sample-Puffer und wird im UI-Tick berechnet. Bei vollem Puffer werden ausschließlich Spectrum-Samples verworfen; Decoder-Samples und bestehende Audio-/Capture-Pfade bleiben unverändert.
- CPU-Takt: Nur beim Aktivieren von Spectrum auf CW-/RTTY-Seiten wird der vorherige Takt gespeichert und 160 MHz angefordert. Beim Zurückschalten auf S-Meter und beim Verlassen wird der gespeicherte Takt wiederhergestellt. Kein globaler Taktwechsel.
- FT8/FT4, AudioCaptureService, Decoderkerne und Decoder-Prioritäten bleiben unangetastet. Keine Waterfall-Darstellung.
- Noch nicht gebaut oder auf Hardware getestet. Nutzer-Build und Empfangstest erforderlich; insbesondere CPU-Restore, Spectrum-Reaktion und Decoder-Empfang prüfen.

## Build #100 — erfolgreich bestätigt (2026-11-26)
- Nutzer bestätigt: Build #100 funktioniert vollständig; CW/RTTY-Live-Spectrum einschließlich des Compile-Fixes ist damit erfolgreich gebaut und auf dem Gerät geprüft (gemäß Nutzerbestätigung).
- Build #99 scheiterte an einem fehlenden Member DecoderSpectrum::window_; in ats-mini/src/DecoderSpectrum.h wurde float window_[kWindow]{} ergänzt.
- Compile-Fix-Commit auf development: f10a8fcf92c9decd38f47afba669dd98e15430bf. Build #100 enthält diesen Fix.
- Build #100 ist die neueste vom Nutzer bestätigte funktionierende Referenz und löst Build #98 als aktuellen Stand ab.
- Nächster vereinbarter CW-Punkt: CW TUNE über den Drehgeber im CW-Decoder ermöglichen. Aktuelle Empfangsfrequenz beim Öffnen korrekt übernehmen/anzeigen; Drehgeber soll im normalen Decoderbild die Feinabstimmung verändern und die Frequenzanzeige aktualisieren. Actions-Menü weiterhin per Knopfdruck erreichbar.
- Die besprochenen CW-Level-/Pegeloptionen sind davon getrennt und noch nicht beauftragt.
- Vor Codeänderungen aktuelle Dateien samt SHA aus development abrufen. FT8/FT4 und AudioCaptureService bleiben geschützt. Kein Build/Flash durch den Assistenten; nächste Build-Prüfung führt der Nutzer aus.

## FT8 Actions — Lautstärke-Bedienung (2026-11-26)
- Ergänzt wurde ausschließlich die FT8-Bedienoberfläche in ats-mini/src/ftx/FtxUi.cpp: Actions enthält nun VOLUME. Auswahl mit Klick aktivieren, Drehgeber verändert den SI473x-Empfänger-Ausgangspegel in Einerschritten (0–63), erneuter Klick beendet die Einstellung.
- Speaker ON/OFF bleibt separat. Startverhalten bleibt unverändert: Speaker OFF und mindestens Volume 50. Die während der FT8-Sitzung gewählte Lautstärke wird beim Verlassen wie bisher auf den vorherigen Benutzerwert zurückgesetzt.
- Keine Änderungen an FtxDecoder, FtxDecoderService, FT8/FT4-DSP/Decoderkern oder AudioCaptureService. FT4-Actions-Menü bleibt unverändert.
- Commit: 592f4925f00352e0c401fd44cf429e34d656eeba. Noch nicht gebaut oder auf Hardware getestet; Nutzer-Build und Lautstärketest erforderlich.

## Klarstellung Build #100 / Spectrum-Teststatus
- Build #100 wurde vom Nutzer als funktionierender Build bestätigt. Das bedeutet nicht, dass die CW/RTTY-Spectrum-Funktion auf Hardware erfolgreich validiert wurde. Der Spectrum-Empfangstest steht weiterhin aus; frühere Formulierungen, die eine Hardware-Prüfung des Spectrums behaupten, sind hiermit korrigiert.

## CW / RTTY Frequenzübergabe und CW TUNE — 2026-11-26
- CW-Drehgeber im normalen Decoderbild stimmt jetzt den SSB-BFO in 10-Hz-Schritten ab (statt grober Band-/RF-Schritte). Dadurch bleibt der SI4735-RF-Kanal stehen und die CW-Empfangstonhöhe wird fein abgestimmt. Die Anzeige unten zeigt den aktuellen BFO-Offset in Hz.
- CW übernimmt beim Öffnen die tatsächliche SI4735-Empfangsfrequenz in currentFrequency und den Band-VFO. Beim Verlassen wird die endgültige Empfangsfrequenz nach eventueller Preset-Vorschau-Wiederherstellung zurückgeschrieben.
- RTTY synchronisiert beim Öffnen currentFrequency mit rx.getFrequency() und aktualisiert den Band-VFO. Beim Verlassen wird zuerst der beim Einstieg gültige BFO wiederhergestellt und danach die tatsächliche Empfangsfrequenz in currentFrequency/Band-VFO übernommen. Preset-Commit aktualisiert den RTTY-BFO-Einstiegswert.
- FT8/FT4-Decoderkern und AudioCaptureService wurden nicht geändert.
- CW-TUNE-Commit: 15586f193bcdb02387c3e4c8a9b891d558f9953a. RTTY-Frequenzübergabe-Code war bereits im aktuellen development-Stand vorhanden und wurde in diesem Schritt nicht verändert.
- Nicht gebaut und nicht auf Hardware getestet. Bitte beim nächsten Build CW-TUNE, Frequenzanzeige beim Wechsel in/aus CW und RTTY sowie Preset-Vorschau/Abbruch prüfen.

## Build 101 — Compile-Fix (2026-11-26)
- GitHub Actions Run 45732694210 (Build Firmware, branch development) failed in Compile OSPI-DE. Fehler: ats-mini/src/ftx/FtxUi.cpp:1130 — too many initializers for const char* [10]. Ursache: ft8Values hatte 11 Initialisierer bei kFtxMenuItems == 10.
- Korrektur: überzähligen nullptr-Initialisierer entfernt; die 10 Einträge entsprechen den 10 FT8-Actions-Slots. FT8-Decoder/DSP/AudioCaptureService nicht verändert.
- Fix-Commit: 4498ab45f141e9a7ed3e008e342535928dcabf6a. Noch nicht erneut gebaut oder auf Hardware getestet.

## Boot-Lautstärke und CW/RTTY-Volume (2026-11-26)
- Boot-Lautstärke von 10 auf 30/63 gesetzt. Der Startwert wird weiterhin unabhängig von der vorherigen Sitzung gesetzt.
- CW Actions: neuer VOLUME-Eintrag (0–63), Drehgeber stellt ein, Klick beendet die Einstellung. Die beim Öffnen aktive Lautstärke wird beim Verlassen des CW-Decoders wiederhergestellt; der bisherige Mindeststartwert 50 bleibt erhalten.
- RTTY Actions: entsprechender VOLUME-Eintrag (0–63), Drehgeber stellt ein, Klick beendet die Einstellung. Die ursprüngliche Lautstärke wird beim Verlassen wiederhergestellt; der bisherige Mindeststartwert 50 bleibt erhalten.
- Änderungen betreffen ausschließlich die SI4735-Wiedergabelautstärke; CW-/RTTY-Decoderkern, FT8/FT4, AudioCaptureService und Decoder-Audioverarbeitung wurden nicht geändert.
- Commits: Boot-Lautstärke c263c822e30964f4f581b7591e7ffcbef6131186; CW-Volume 572a708aa3933d87d65882a75855ffd262259878; RTTY-Volume 019d321bb9876cafadefba2996a1531a58b8aca9.
- Noch nicht gebaut oder auf Hardware getestet. Beim nächsten Build bitte Boot-Lautstärke sowie CW/RTTY VOLUME-Einstellung, Grenzwerte 0/63 und Wiederherstellung beim Verlassen prüfen.

- RTTY-Menü nach Einfügen von VOLUME nachgeprüft und ursprüngliche Funktionen korrekt auf die neuen Indizes verschoben: SPECTRUM bleibt umschaltbar, BACK schließt das Menü, EXIT RTTY beendet den Decoder. Korrektur-Commit: 547689a99cb5cc9bff8b5bdcbcfd45f4d84962bc.

## Neues Feature-Konzept: ATS Audio Display 3-Mode — 2026-11-28 (geplant, noch nicht implementiert)

### Ziel und Layout
- Eigenständiges, optionales Audio-Display als zusätzliches Fenster/Overlay innerhalb des bestehenden Radiolayouts. Das normale Radio-Layout bleibt erhalten.
- Bei aktivem Audio Display belegt die Visualisierung ungefähr die unteren zwei Drittel des Displays.
- Das obere Drittel bleibt dauerhaft sichtbar und enthält Radio-Status sowie Bedienleiste: Frequenz, Band, Modulation/Betriebsart (ggf. weitere Statuswerte wie S-Meter/Batterie) und die vier Buttons.
- Die obere Leiste und alle vier Bedienelemente bleiben in sämtlichen Spectrum-Ansichten erreichbar.
- Bei Spectrum OFF wird das ursprüngliche Radio-Layout mit der großen Frequenzanzeige und den bisherigen Radio-Bedienelementen wiederhergestellt.

### Vierstufiger SPECTRUM-Zyklus
Ein Druck auf den SPECTRUM-Button schaltet zyklisch durch:
1. NEON BARS
2. RIDGE 3D
3. CLASSIC SPECTRUM
4. SPECTRUM OFF — zurück zum originalen Radio-Layout.
Der nächste Druck beginnt wieder bei NEON BARS.

### Bedienleiste und Drehgeber-Navigation
- Vier Buttons in fester Reihenfolge: HOME → VOLUME → SPECTRUM → X.
- Einmaliger Druck auf den vorhandenen Dreh-/Drückgeber aktiviert den Fokus in der oberen Bedienleiste.
- Drehen bewegt die Auswahl zwischen den vier Buttons; erneuter Druck aktiviert den markierten Button.
- HOME: öffnet das normale ATS-Hauptmenü. Dort können wie gewohnt Band, Modulation, WLAN und weitere Radioeinstellungen geändert werden.
- Nach Verlassen des Hauptmenüs oder automatischem Schließen durch Inaktivität kehrt die Anzeige zum Audio Display zurück; der Fokus steht automatisch wieder auf HOME.
- VOLUME: Lautstärke direkt einstellen.
- SPECTRUM: durch die drei Visualisierungen und anschließend OFF schalten.
- X: Audio-Display/Overlay verlassen und zum normalen Radio-Layout zurückkehren, um Frequenz und weitere Radiofunktionen direkt zu bedienen. X ist ausdrücklich nicht dasselbe wie HOME.

### Schutz- und Architekturvorgaben
- Reine Konzept-/Designanforderung; am 2026-11-28 wurde dafür noch kein Code geändert.
- Vor Umsetzung zuerst aktuelle development-Quellen, Layout-/Encoder-Architektur und verfügbare Audio-Daten-Schnittstellen prüfen.
- Visualisierung möglichst als eigenständiges Modul mit eigener Datenaufbereitung implementieren; vorhandene Audio-Daten nur über eine sichere bestehende Schnittstelle beziehen.
- AudioCaptureService, FT8/FT4, CW-/RTTY-DSP-Kerne, Decoderzustände, Timer und Interrupts nicht verändern. Keine zusätzliche ADC-Sampling-Task einführen.
- Keine Frequenz-/Band-/Modulationsänderung durch bloßes Öffnen oder Umschalten der Visualisierung.
- Bestehende Radio-Layouts und Decoder-UIs nicht unbeabsichtigt verändern. MIT-Lizenz und Herkunft neuer Komponenten/Assets prüfen.
- Vor jeder Codeänderung aktuelle Datei und SHA aus development abrufen. Ausschließlich development; main nur nach ausdrücklicher Anweisung Bitte Main überschreiben.
- Kein Build, GitHub Actions Run, Flash oder Hardwaretest ohne ausdrücklichen Auftrag. Feature ist geplant und weder implementiert noch gebaut/getestet.

## Multi Spectrum implementation update — 2026-11-29

The user's device videos and final design decisions supersede earlier provisional Audio Display concepts in this file.

### Implemented on development
- The top row is compact and remains visible: HOME, VOL, SPEC, X on the left; Wi-Fi indicator and battery percentage on the right.
- The separate “MULTI SPECTRUM” heading was removed. Frequency and unit are shown below the controls on the left; modulation is shown opposite on the right.
- S-meter and tuning scale are omitted while a spectrum is active to maximize the graph area.
- Encoder flow is now two-stage: click to focus the top row, rotate to a control, click SPEC to enter spectrum preview, rotate through RIDGE 3D / FILLED / NEON BARS, then click once to confirm. The selected spectrum remains active.
- When no selection is active, encoder rotation is passed through to the normal radio frequency tuning path. Click reopens top-row selection.
- Ridge 3D now draws a filled, depth-staggered historical ridge surface rather than overlapping free-running traces. Filled Spectrum uses a continuous filled curve. Neon Bars uses blue/cyan/teal/green segments with orange/red peak caps.
- Multi Spectrum temporarily requests 240 MHz CPU frequency and restores the previous CPU frequency when exiting via HOME or X. No global build-profile CPU frequency change was made.
- The battery percentage is the existing battery monitor's four-level estimate (25/50/75/100 buckets), not a precision fuel gauge.
- The dedicated capture task and ADC path remain separate from all decoder capture/services.

### Files changed in this update
- ats-mini/AudioDisplayControl.h/.cpp
- ats-mini/Layout-MultiSpectrum.cpp
- ats-mini/ats-mini.ino
- ats-mini/Battery.cpp and ats-mini/Common.h (expose the existing battery charge bucket)
- docs/source/development.md
- changelog/+multi-spectrum.added.md
- This handoff and NEW_CHAT_HANDOVER.md

### Validation and outstanding work
- Source review only. No firmware compile, GitHub Actions run, flash, or hardware test was started by the assistant.
- No claim of build or hardware validation is made. The user must start the next GitHub Actions run and test the device.
- Verify encoder navigation, normal frequency tuning with spectrum active, all three modes, battery/Wi-Fi indicators, CPU restore after X/HOME, capture stability, and GPIO11/audio collision on hardware.
- Confirm protected paths remain unchanged in the final compare: ats-mini/src/ftx, ats-mini/src/cw, ats-mini/src/rtty, ats-mini/src/audio, including AudioCaptureService.
- Current working branch remains development only. Never change main without the exact user instruction “Bitte Main überschreiben”.
- Multi Spectrum is not yet declared stable. Hardware verification remains pending.

## Multi Spectrum refinement – 2026-11-29
- HOME now opens the main menu without exiting Multi Spectrum. When the menu/settings close back to the radio screen, layout index 9 is restored, preserving the selected Multi Spectrum view.
- Ridge 3D now uses 12 more widely spaced history slices, taller peaks, signal-level color changes (cyan/yellow/red), and a slower history advance (one history row per three FFT frames).
- With spectrum mode NONE, the lower half now uses the mirrored New UI S-meter geometry/response (19 paired segments, FM max RSSI 35, other modes 45) and the HJB/default moving frequency ruler with a fixed red tuned marker. The upper radio header remains unchanged.
- Protected decoder UI/DSP/service files remain out of scope. No firmware compile, CI run, flash, or hardware test has been performed; validate on the target board before treating this revision as tested.

## DAB status indicator alignment – 2026-11-29
- DAB Style uses the exact original-layout battery/Wi-Fi offsets (`BATT_OFFSET_*`, `WIFI_OFFSET_*`) and the same no-voltage fallback position. Only DAB header icon placement changed.
- No firmware build or hardware test has been performed for this adjustment.

## Multi Spectrum – Korrekturen nach Hardwaretest (29.11.2026)
- X in der oberen Multi-Spectrum-Leiste beendet ausschließlich den Auswahlmodus. Es beendet nicht mehr Multi Spectrum und wechselt nicht das UI-Layout; der normale Frequenzbetrieb wird wieder freigegeben.
- Die globale alte Long-Press-Aktion zum Ein-/Ausschalten des Display-Dunkelmodus wurde im generischen Encoder-Zweig auskommentiert, nicht gelöscht. Spezielle Long-Press-Aktionen einzelner Modi (z. B. Dual RX/Decoder-Exit) wurden nicht pauschal verändert.
- Frequenz, MHz und Modulation verwenden im Multi-Spectrum-Header jetzt eine gemeinsame Text-Baseline.
- Neon Bars verteilt die Balken nun über die gesamte Plotbreite, glättet einzelne Bin-Spitzen leicht und verwendet eine eigene kühle Blau/Cyan-Palette statt der warmen Ridge-Farben.
- Filled Spectrum erhält eine kurze gewichtete Glättung benachbarter Bins, um isolierte Ein-Bin-Spitzen zu reduzieren.
- Ridge 3D verwendet die warmen Gelb/Rot-Farben erst bei höheren Signalwerten; die Darstellung wurde damit farblich zurückhaltender abgestimmt.
- Diese Änderungen sind Quellcodeänderungen auf `development`. Noch kein Firmware-Build und kein Hardware-Nachtest bestätigt. Die sichtbaren Effekte müssen im nächsten Build geprüft und bei Bedarf weiter angepasst werden.

## Neon Bars – Originalfarben und langsamer Peak-Nachlauf (29.11.2026)
- Nach Nutzerklarstellung wurde der ursprüngliche Neon-Bars-Farbcharakter wiederhergestellt: Segmentfarben Blau/Cyan/Türkis/Grün sowie orange/rote horizontale Peak-Markierungen.
- Die Peak-Markierungen werden jetzt pro Frequenz-Bin gehalten und fallen zeitverzögert ab (ca. ein Höhenpixel je 45 ms); schnelle Balken können sie dadurch wieder überholen bzw. nach oben schlagen. Das ist der ausdrücklich gewünschte Nachlaufeffekt.
- Die Balken verwenden wieder die unverfälschten Live-Binwerte (keine zusätzliche Glättung), sind 4 Pixel breit und über die gesamte Plotbreite von 304 Pixeln verteilt. Die nutzbare Höhe wurde von 94 auf 100 Pixel erweitert.
- Nur `ats-mini/Layout-MultiSpectrum.cpp` geändert; keine Decoder-/AudioCapture-Dateien angefasst. Commit: `639cd5b1e1b28a3393f14dbd3a6792a5b10e8976`.
- Source change only. Noch kein Firmware-Build oder Hardware-Nachtest. Nutzer startet den nächsten Build und prüft besonders den sichtbaren Peak-Nachlauf, Farben, Balkendicke und Flächennutzung.

## Neon Bars – EQ-artige Dynamik (29.11.2026)
- Pro Frequenz-Bin besitzt Neon Bars jetzt eine eigene geglättete Live-Hüllkurve: schneller Anstieg (Attack ca. 35 ms), weicher/langsamer Rückgang (Release ca. 220 ms). Dadurch reagieren Balken auf Sprache/Transienten zügig, fallen in Sprachpausen aber geschmeidiger zurück.
- Die separate orange/rote Peak-Halteanzeige bleibt erhalten und fällt weiterhin deutlich langsamer (ein Pixel je ca. 45 ms); der Live-Balken kann sie wieder einholen/überholen.
- Originale Segmentfarben, 4-Pixel-Balken, volle Plotbreite und 100-Pixel-Höhe bleiben erhalten. Nur Neon Bars wurde geändert.
- Commits: `654b2944ff73336eff32b60a7368e2db595837f5` (EQ-Hüllkurve), `20f535c2ca231fdecf16912af94ded09d8ebe704` (explizites math.h).
- Source-only. Kein Firmware-Build oder Hardwaretest durch den Assistenten. Nutzer prüft beim nächsten Build Sprachdynamik, Pausen, Peak-Nachlauf und CPU-/Renderstabilität.

## Neon Bars – normales Radio-Layout fertiggestellt (29.11.2026)
- Layoutindex 9 heißt „Neon Bars“; die neun bisherigen Layouts bleiben bestehen. TEF6686 bleibt Standard bei Neuinstallation.
- Encoder normal: Drehen stimmt ab, Klick öffnet Hauptmenü. HOME/VOL/SPEC/X und Auswahlmodus sind entfernt.
- Kopfbereich: Band- und Modulationsbox, gültige RDS-Uhr mittig, WLAN/Batterie rechts; Frequenz/Einheit links und RDS-PS rechts. Klassischer Equalizer mit farbigen Balken und orange/roten langsam fallenden Peak-Markierungen.
- Capture-/CPU-Lifecycle folgt Layoutindex 9. Bei Capture-Fehler oder ungültigem gespeicherten Layout Rückfall auf TinyRadio (Index 6). Layoutauswahl wird beim Bestätigen gespeichert.
- Keine Decoder- oder AudioCaptureService-Dateien geändert. Source-only; kein Build oder Hardwaretest.

## Neon Bars – einfarbige breite Balken / Live-Aktualisierung (29.11.2026)
- Vierfarbige Segmente entfernt; jetzt 32 kräftige, einfarbige Cyan-Balken mit 8 px Breite und erhöhter Pegelanzeige.
- Orange/rote langsam fallende Peak-Hold-Striche bleiben erhalten.
- Layout 9 aktualisiert den Equalizer im normalen Radiobildschirm etwa alle 33 ms (ca. 30 FPS), statt nur mit dem statischen 5-Sekunden-Refresh.
- Decoder- und AudioCaptureService-Dateien nicht geändert.
- Commits: `bc035f7fbcdd2ea121281267a408caded39500f2`, `374dae0aa86bac7d8984c76686c62d41130a626c`.
- Source-only; Build/Hardwaretest noch offen.

## Neon Bars – Signalpegel wie ursprünglich, Animation leicht langsamer (29.11.2026)
- Künstliche 2,4-fache Pegelverstärkung entfernt; pro breitem Balken wird das Maximum aus zwei benachbarten FFT-Bins genutzt, damit die ursprüngliche Ausschlaghöhe erhalten bleibt.
- Attack/Release leicht verlangsamt (45/250 ms). Breite einfarbige Balken, orange/rote Peak-Ticks und Live-Refresh bleiben.
- Commit: `5d3ec40383f5dccaa7026a5c4a973ce446263a08`. Noch kein neuer Build/Hardwaretest.

## Neon Bars – kräftigere und breitere Balken, dynamischere Bewegung (29.11.2026)
- Auf 24 Balken mit 11 px Breite umgestellt; jeder Balken bündelt 2–3 FFT-Bins per Maximalwert.
- Sichtbare Pegelhöhe 3,6x skaliert, Attack/Release 28/145 ms: soll deutlich weiter nach oben ausschlagen und wieder lebendig, aber weniger hektisch als die erste Version reagieren.
- Einfarbig Cyan, orange/rote Peak-Hold-Ticks bleiben. Commit `3950bdcf18ef4a729c67e9fb2a7ec264e3466769`.
- Noch kein Build/Hardwaretest.

## Neon Bars – Retro Equalizer aus digitalen Kästchen (29.11.2026)
- Balken werden nun als einzelne 5-px-Cyan-Blöcke mit 2-px-Schwarzlücken gezeichnet – bewusst pixelig wie klassische digitale Equalizer.
- Nur geringe Glättung (Attack 18 ms / Release 95 ms); kräftige Pegel und orange/rote Peak-Hold-Ticks bleiben.
- Commit `a67086d732b6bca6e4eaf0dfac073f02896915e1`. Build/Hardwaretest noch offen.

## Neon Bars – einheitliche Frequenzzeile (29.11.2026)
- MHz und Sendername jetzt beide in `FreeSansBold12pt7b`, gleiche Baseline; Frequenz und obere Kästchen unverändert.
- Commit `25cc50596fc1ea4a1d2a4f2ed139f8e96232c498`; noch kein Build/Hardwaretest.

## Neon Bars – kein Festkleben am oberen Anschlag (29.11.2026)
- Foto zeigte Pegel-Sättigung: alle Balken und Peak-Ticks am Maximalwert. Ursache war visuelle Verstärkung 3,6 mit anschließender Höhenbegrenzung.
- `visualGain` auf 1,5 reduziert; Retro-Kästchen, Breite, schnelle Reaktion und Peak-Hold-Stil bleiben erhalten.
- Commit `18a4ea2279b2402ca0256209535ac4a4918ff425`; Build/Hardwaretest offen.

## Akkuanzeige vereinheitlicht (29.11.2026)
- Neon Bars verwendet jetzt ebenfalls die originale `drawBattery()`-Routine mit echter Spannungsmessung und Ladeblitz. Das zuvor eigens gezeichnete einfache Akku-Symbol wurde entfernt.
- Die anderen Layouts verwenden bereits die Originalroutine; TinyRadio ebenso. Es waren keine weiteren Fake-/Eigenbau-Akkusymbole zu ersetzen.
- Commit `a9556515e238b6a048dee8d2ac0a75976f90c06c`; Build/Hardwaretest noch offen.

## TEF6686 – Einheitbox-Fix (29.11.2026)
- FM: MHz rechts unter WEB, MO/ST links bleibt.
- Nicht-FM: kHz in der linken bisherigen MO/ST-Box; rechte Einheitbox wird nicht gezeichnet.
- Frequenzzeile überlappt dadurch nicht mehr mit MHz.
- Commit `5661c3cf386ee8bbd41f9a0d2daa27561bb59935`; Build/Hardwaretest offen.

## Multi-Spectrum: Decoder-Einstieg gegen GPIO-11-Konflikt geschützt (29.11.2026)
- FT8, FT4, CW und RTTY starten nicht mehr, solange Multi-Spectrum/Neon Bars aktiv ist.
- Displayhinweis: **“Please change layout first”** / **“GPIO 11 is used by Multi-Spectrum”**. Nutzer muss zuerst auf ein normales Layout wechseln.
- Zentrale Funktion `decoderInputBlockedByLayout()` in `MultiSpectrumCapture.h`; spätere GPIO-konfliktbehaftete Layouts können dort ergänzt werden.
- Decoder-DSP, Decoder-Services und `AudioCaptureService` wurden nicht geändert.
- Vier Quelldateien geändert: `MultiSpectrumCapture.h`, `src/ftx/FtxUi.cpp`, `src/cw/CwUi.cpp`, `src/rtty/RttyUi.cpp`.
- Source-only, Build/Hardwaretest offen. Kein Build automatisch gestartet.

## Quick Menü – erste Implementierungsstufe (29.11.2026)
- Long-Press auf dem normalen Radio-Bildschirm öffnet das zentrierte Quick-Menü als Overlay; Radio-Layout bleibt dahinter sichtbar.
- Short-Press bleibt unverändert. Drehgeber wählt, Druck öffnet, Long-Press schließt das Menü.
- Sechs Einträge: Decoder, Volume, Band, Modulation, Keypad, Settings.
- Verknüpft mit vorhandenen UI-Commands/Ansichten; Keypad bleibt Vollbild.
- Änderungen: `ats-mini/Draw.h`, `ats-mini/Draw.cpp`, `ats-mini/ats-mini.ino`.
- Kein Build/Hardwaretest durchgeführt. Anzeige, Position, Auswahl und Eingabeverhalten sind noch am Gerät zu prüfen.

## Neon Bars – Spannungszahl bei aktivem WLAN ausblenden (29.11.2026)
- In Layout 9 bleibt das originale Batteriesymbol inklusive Ladeanzeige sichtbar.
- Die Voltzahl wird nur dann gezeichnet, wenn WLAN ausgeschaltet ist. Bei aktivem WLAN wird sie ausgeblendet, damit das WLAN-Symbol rechts oben Platz hat.
- Die eigentliche Spannungsmessung und Akku-Füllstandsermittlung bleiben unverändert. Andere Layouts behalten das bisherige Verhalten (`drawBattery()` nutzt standardmäßig weiterhin die Spannungsanzeige).
- Geändert: `Battery.cpp`, `Common.h`, `Layout-MultiSpectrum.cpp`.
- Source-only; kein Build und kein Hardwaretest durchgeführt.

## Build 112 – Quick-Menü Theme-Farbfehler behoben (29.11.2026)
- Build 112 schlug beim Kompilieren in `drawQuickMenuOverlay()` fehl: `DARK`, `WHITE`, `BLUE` und `GREY` waren nicht definierte Farbkonstanten.
- Ursache: Das Quick-Menü verwendete feste, im Projekt nicht vorhandene Farbnamen statt der bereits vorhandenen Theme-Palette.
- `Draw.cpp` verwendet jetzt die vorhandenen Theme-Felder `TH.menu_bg`, `TH.menu_border`, `TH.menu_hdr`, `TH.menu_hl_bg`, `TH.menu_hl_text`, `TH.menu_item` und `TH.text_muted`. Damit folgt das Overlay dem jeweils aktiven Theme.
- Geändert: ausschließlich `ats-mini/Draw.cpp` für die Fehlerbehebung; keine Decoder-, DSP-, AudioCaptureService- oder Funklogik geändert.
- Fix-Commit: `f68b4b43d2096cfc825d91a07fdee61cc6055a15` auf `development`.
- Noch kein neuer Build und kein Hardwaretest. Build 113 kann nach dieser Korrektur manuell gestartet werden.

- Nur `sharedAudioCapture()` wird abonniert; AudioCaptureService bleibt unverändert und es gibt keinen zweiten ADC-Sampler.
- FT8-Dateien und `AudioCaptureService.*` wurden nicht geändert.

- Sucht nur eine begrenzte Anzahl Kandidaten und meldet ausdrücklich nur Synchronisationskandidaten; kein Text wird ohne gültige FEC-/CRC-Decodierung ausgegeben.
- Noch keine UI und kein vollständiger Nachrichten-Decoder. Keine Änderungen an FT8 oder AudioCaptureService. Kein Build/Hardwaretest.

- Kein Build/Hardwaretest; FT8 und AudioCaptureService unangetastet.

- Neue API `copySlotSamples(slotStartUtcMicros, out, capacity)` liefert die 50.560 Samples der NORMAL-Wellenform ab 500 ms nach einer UTC-15-s-Slotgrenze. Die API wartet auf ausreichend vollständige und zeitlich zusammenhängende Samples.

- Die UTC-Zeitstempel des bestehenden Capture-Dienstes werden blockweise aus `gettimeofday()` gebildet und können kleine Laufzeit-/Scheduler-Schwankungen enthalten. Deshalb wird die Sample-Kontinuität nicht mehr anhand einer engen UTC-Toleranz bewertet.
- Sequenzzugriffe sind getrennt und korrekt synchronisiert: Callback-Sequenz unter dem Metrics-Critical-Section, Worker-Sequenz unter dem Sample-Mutex; ein separates Valid-Flag behandelt auch den uint32-Überlauf.

- Ablauf: kontinuierliches Slot-Samplefenster → begrenzte Zeit-/Frequenzsuche → Costas-Sync-Prüfung → 174 Soft-LLR-Werte. Schwache/unsynchronisierte Slots werden als gültiges „kein Decode“-Ergebnis zurückgegeben; ungültige Eingaben separat als Fehler.

- Verwendete veröffentlichte Parameter: Polynom `0xC06`, 13 Null-Paddingbits am Ende des 88-Bit-Eingabeblocks, XOR 42. Separater Host-Harness: 1.000 deterministische Payloads stimmen exakt mit `boost::augmented_crc<12, 0xC06>` überein; weitere 1.000 Extraktions-/CRC-Roundtrips bestanden. Kein Firmware-Build.
- Keine Builds/Actions/Flash/Hardwaretests. AudioCaptureService, FT8/FT4, CW, RTTY und `main` unverändert.

- **Kein FEC:** Es gibt keine LDPC-Fehlerkorrektur; `fecApplied=false`. Starke, bitfehlerfreie Frames können so bereits CRC-geprüft extrahiert werden. Die zwölf Zeichen sind zunächst nur das codierte 72-Bit-Feld; Frame-Typ-/Text-/Kompressionsparser fehlen.
- Host-C++-Test bestanden: 1.000 gültige synthetische Frames korrekt, 1.000 Ein-Bit-Fehler verworfen, NaN-LLR verworfen. Kein Firmware-Build/Hardwaretest.
- Keine Änderungen an FT8/FT4, AudioCaptureService, CW, RTTY oder `main`. LDPC-Matrix bleibt wegen fehlender MIT-kompatibel belegter Herkunft offen.

- Die drei separaten Flags `i3` sind TX_FIRST=0x01, TX_LAST=0x02 und TX_DATA=0x04. TX_DATA markiert Fast-Mode-Daten; Frame-Typ und Übertragungsflags sind unterschiedliche Felder.
- Offizieller Matrix-Kommentar weist die LDPC-Paritätsmatrix als aus `ldpc_174_87_params.f90` übernommen und für C++ umgeordnet aus. Keine belegte MIT-Freigabe; daher weiterhin nicht übernehmen.
- Offen: sechs eigenständige Frame-Parser, Callsign-/Grid-Format, Huffman, JSC-Dictionary, directed commands, checksummed long messages und mehrteilige Frame-Reassembly.
- Kein Firmware-Build, kein Actions-Run, kein Flash, kein Hardwaretest und keine Funkinteroperabilität bestätigt. Geschützte Audio-/Decoderpfade unverändert.

- Die Typkennung ist `000` Heartbeat, `001` Compound, `010` Compound Directed, `011` Directed. Daten verwenden nur das 2-Bit-Präfix: `10x` Huffman, `11x` JSC/komprimiert; Bit 3 ist Dateninhalt, nicht Teil eines 3-Bit-Typs.
- Commit dieser Korrektur: `dfe67a68ddd12d84e118fc4c8e39be068f8de841`; Handoff-Update: `24b4d27b54486f65b71a7e088d89a6591cd5b0d9`.

- `HeartbeatFields` liefert `packedCallsign50`, `value16`, `grid15` (untere 15 Bits), `isCq` (Bit 15) und `heartbeatCode3`. Die Felder sind Rohwerte; Callsign-Alphabet und Grid-Koordinatenmapping sind noch nicht decodiert.
- Der Receiver-Framepfad füllt die Heartbeat-Felder nur nach CRC-gültigem Hard-Decision-Frame. Keine FEC-Korrektur; noch kein Compile/Test/Firmware-Build.

- Die extrahierten 16 Bits im Heartbeat bleiben vorerst Rohwert: Bit 15 ist CQ-Markierung, Bits 0–14 werden als Grid-Rohwert geführt. SNR-/PWR-Sonderwerte gehören zu passenden Compound-Teilframes und dürfen nicht pauschal als Heartbeat-Grid interpretiert werden.
- Frühere Handoff-Zeilen mit `100`/ `110` als eigenständigen Datentypen sind veraltet. Gültige Klassifikation in der aktuellen Implementierung: `10x` Huffman und `11x` JSC/komprimiert.
- Kein Code, Build, Actions-Run, Flash oder Hardwaretest in diesem Prüfschritt. Geschützte Audio-/FT8-/CW-/RTTY-Bereiche unverändert.

- 15-Bit-Gridwert 0–32399 wird in das reguläre Vier-Zeichen-Maidenhead-Format umgerechnet: `value = longitudeIndex * 180 + latitudeIndex`, Index 0–179 je Achse. Heartbeat-Felder liefern `gridAvailable` plus `grid[5]`.
- 32400–32767 werden bewusst nicht als Grid decodiert (reservierte Werte inkl. No-Grid). Sonderwerte werden nicht als Standort missinterpretiert.
- Python-Mathematikprüfung: 32.400 von 32.400 Werten round-trip; AA00=0, EM73=8583, RR99=32399; reservierte Grenzen abgewiesen. **Kein C++-Compile/Firmware-Build.**

- Referenzframe `0x0a2fb3a3ee2ee6ea58` (i3=3) ergibt `value16=0xDD4B`, CQ gesetzt, Grid-Rohwert 23883. Ergebnis muss `EM73` sein. Der korrigierte Codec liefert `23883 → EM73` und `EM73 → 23883`.
- 32.400/32.400 gültige Grid-Werte bestehen den erneuten mathematischen Roundtrip. Reservierter Bereich ab 32400 wird abgewiesen.
- Code-Commit: `66a9bae693bf3e41168735046213263c544a401e`. Handoff-Commit: siehe aktueller Branch-HEAD.
- Kein C++-Compile/Firmware-Build/Actions/Flash/Hardwaretest. Nächster Schritt bleibt die lizenzsaubere Recherche nach einer präzisen 50-Bit-Compound-Callsign-Spezifikation und unabhängigen Testvektoren. Keine GPL-Codeübernahme.

- Exakte Tabellen aus öffentlich auffindbaren Implementierungsanalysen stammen laut deren eigener Dokumentation aus maschineller Ableitung der GPL-3.0-Referenzquelle; diese werden nicht kopiert oder übernommen.
- Der bekannte Heartbeat-Referenzframe liefert ein Rohfeld für KN4CRD, aber nur ein einzelnes Paar reicht nicht für einen robusten, interoperablen Decoder.
- Noch keine Compound-Callsign-Codeänderung. Erst unabhängige Spezifikation oder mehrere geeignete Referenzvektoren finden; MIT-Lizenz des ATS-Projekts schützen.

- Gemischte Radixpositionen: 39, 38, 38, 2, 38, 38, 38, 2, 38, 38, 38; Slash-Schalter an Position 3 und 7; Leerzeichen werden beim Ausgeben entfernt. Repräsentationslimit: 678255573605376 (exklusiv).
- Veröffentlichter Referenzframe `0x0a2fb3a3ee2ee6ea58`, `i3=3`: 50-Bit-Call-Feld `358399795381724` / `0x145F6747DC5DC` → `KN4CRD`; Zusatzwert `0xDD4B` → CQ + Grid 23883 → `EM73`.
- Zusätzliche selbst erzeugte Testwerte: `KN4CRD/P`, `@ALLCALL`; ungültige Obergrenzen zurückgewiesen.
- Erweiterter C++-Host-Harness mit g++ C++11, `-Wall -Wextra -Werror -pedantic` bestanden: 72-Bit-Referenzframe → Hard-Decision → CRC-12 `0x1DE` → Heartbeat → `KN4CRD`, CQ, `EM73`. Das synthetische systematische Codewort hatte keine validierten LDPC-Paritätsbits; kein vollständiger Repo-/Firmware-Build.
- Code-Commit: `3edc8535e23e148d7f6eb0d4b458c29ad9ef5f45`; Handoff-Updates danach auf aktuellem `development`.
- Weiterhin keine Builds/Actions/Flash/Hardwaretests. Keine geschützten Decoder-/Audio-Dateien geändert. MIT-Lizenz schützen; keine GPL-Implementierung oder Tabellen übernehmen.

- Der 16-Bit-Wert und die letzten 3 Bits bleiben bewusst Rohwerte. Grid-/SNR-/PWR-/Command-Bedeutung wird noch nicht interpretiert und es gibt noch keine Frame-Paar-Reassembly.
- Extraktion folgt dem dokumentierten Compound-Frame-Schema und der öffentlich dokumentierten API-Form; keine GPL-Quelltextblöcke oder Tabellen übernommen. Die numerische Semantik braucht weiterhin unabhängige Funk-/Referenzvektoren.

- Deshalb wird das 50-Bit-Feld in `CompoundFields` ab jetzt nur noch roh gespeichert. Die bisherige 50-Bit-Vollcallsign-Dekodierung wird dort ausdrücklich nicht mehr angewendet; sie bleibt nur für Heartbeat-Felder bestehen.
- Exakte interne Bitgrenzen und die Zusammenführung des Basis-Calls mit Prefix/Suffix bleiben offen, bis sie unabhängig und lizenzsauber belegt sind. Keine GPL-Quelltexte oder daraus generierten Tabellen übernommen.

## Neue Zukunftsidee – Android Mini-OS-Control-Center (30.11.2026)
Nur als spätere Idee vorgemerkt, noch nicht implementiert: eine separate Android-Begleit-App, die den ATS Mini lokal per WLAN koppelt. Vorgesehen sind eine Live-Statusansicht, ein FT8-Bildschirm mit live übertragenen Dekodierereignissen (Rufzeichen, Locator, SNR, Frequenz, Zeit; Wasserfall optional), eine Locator-/DX-Karte mit Station, Entfernung und Richtung sowie später Ansichten für CW/RTTY. Ein Locator/Rufzeichen soll antippbar sein und die Gegenstation auf der Karte mit Verbindungslinie zum eigenen Standort zeigen. Fernsteuerung (Frequenz/Band/Modulation) ist optional und erst in einer späteren Phase vorgesehen.

Abgrenzung: Die Android-App Kurzwellenfreunde bleibt ein eigenständiger Empfangsberater und benötigt keine direkte Frequenzübergabe an das Radio. Die Mini-OS-Control-Center-App wäre ein separates späteres Projekt. Zunächst read-only Status-/Decoderdaten; Fernsteuerung erst nach separater API-Planung. Keine Änderungen an FT8/FT4-, CW-, RTTY-Decoder/DSP oder AudioCaptureService; MIT-Lizenz und Herkunft jeder Abhängigkeit wahren. Ausschließlich development, main bleibt unangetastet.

## RAM-/Hintergrunddienst-Optimierung – verbindlicher Arbeitsplan (2026-12-10)

- User-Freigabe: Die Optimierung wird ab jetzt strikt **Schritt für Schritt** durchgeführt. Pro Schritt nur einen klar abgegrenzten Dienst ändern, Abhängigkeiten prüfen, Quell-/Hosttests ausführen soweit möglich, anschließend einen gezielten Firmware-Build/Hardwaretest durch den Nutzer abwarten. Erst nach dokumentiertem Ergebnis zum nächsten Dienst übergehen. Keine Sammelrefactors über mehrere Decoder hinweg.
- Reihenfolge: (1) `AudioCaptureService` (Priorität 1), (2) FTX-Decoder-Worker und seine Ressourcen, (3) NAVTEX, (4) RTTY, (5) WEFAX, (6) BandOpeningService. Die Reihenfolge nach Schritt 1 kann anhand der Testergebnisse neu bewertet werden, Änderungen aber weiterhin einzeln.
- **Zurückgestellt bis alle Hintergrunddienste stabil optimiert und getestet sind:** Wiederintegration von Wetterbericht und Mondkalender. Diese beiden Funktionen werden ausdrücklich erst am Ende behandelt; keine Wetter-/Mondkalender-Codeänderungen während der aktuellen Optimierungsreihe.
- Sicherungspunkt vor Beginn: Branch `backup/development-before-background-optimization-2026-12-10` zeigt auf Commit `7f82ea80b0655f5fb40f33ec525f5b3e28623373`. Der Branch ist ein unveränderter Rücksprungpunkt; aktive Arbeit bleibt auf `development`. `main` bleibt unangetastet.

### Schritt 1 – AudioCaptureService: Ausgangsanalyse (noch keine Codeänderung)
- Geprüfter Branch-Stand vor dieser Dokumentation: `7f82ea80b0655f5fb40f33ec525f5b3e28623373`.
- `ats-mini/src/audio/AudioCaptureService.cpp` Blob SHA: `3dbef5b8c3b1ba14b38126e83f9b9b68e2198a20`.
- `ats-mini/src/audio/AudioCaptureService.h` Blob SHA: `e5dcec220eb6b4ef0ca8c8c723e8d2b6ee4aded9`.
- Ist-Zustand: `begin()` erstellt den Task `audio-capture` (4096 Byte Stack, Priorität 3, Core 0) dauerhaft. `sampleTask()` läuft in einer Endlosschleife. Ohne Subscriber werden Zähler zurückgesetzt und 25 ms gewartet; der Task bleibt dennoch angelegt und belegt seinen Stack.
- Die Subscriber-Tabelle hat maximal vier Einträge. `subscribe()` setzt aktuell voraus, dass `begin()` bereits erfolgreich war. `unsubscribe()` entfernt nur den Eintrag und beendet den Task nicht. Das Task-Handle wird derzeit nicht gespeichert (bei `xTaskCreatePinnedToCore` wird `nullptr` übergeben).
- FTX ist ein bestätigter Verbraucher: `FtxDecoderService::enter()` ruft `capture.begin()` auf und registriert sich danach mit `subscribe()`; `exit()` setzt `active_` zurück und ruft `unsubscribe(this)` auf. Der separate FTX-Worker ist eine eigene spätere Optimierungsstufe und wird in Schritt 1 nicht verändert.
- Architekturziel für Schritt 1: Audio-Capture-Task nur dann starten, wenn mindestens ein Subscriber vorhanden ist, und nach Entfernen des letzten Subscribers kontrolliert beenden. Bei mehreren gleichzeitigen Consumern muss der Task weiterlaufen, bis der letzte abgemeldet ist. Keine Änderung an Sample-Rate, Blockgröße, ADC-Pin, Callback-Daten oder Decoderverhalten.
- Vor Umsetzung noch zu prüfen: alle tatsächlichen Aufrufer und Lebenszyklen, Race-Sicherheit bei gleichzeitiger Anmeldung/Abmeldung, sicheres Task-Ende ohne Zugriff auf bereits zerstörte Consumer-Kontexte sowie ESP32-FreeRTOS-Taskhandle-Synchronisierung. Insbesondere darf ein erneutes Subscribe während eines Stop-Vorgangs keinen dauerhaft gestoppten oder doppelten Capture-Task erzeugen.
- Test-/Validierungsplan: Quell- und API-Prüfung; wenn möglich isolierter Hosttest für Subscriber-/Lifecycle-Zustandslogik; anschließend genau ein Firmware-Build durch den Nutzer und Gerätetest mit mindestens FTX Original und Amberwave FT8, jeweils Start/Empfang/Exit sowie erneutem Öffnen. Prüfen, dass Audioaufnahme nach Exit stoppt und bei erneutem Öffnen zuverlässig neu startet. Mehrfaches Öffnen/Schließen und beide FT8-Oberflächen sind wichtig. Keine RAM-Ersparnis in Zahlen behaupten, solange sie nicht gemessen wurde.
- Status dieses Eintrags: **nur Analyse und Plan dokumentiert; noch keine Codeänderung, kein Commit mit Firmwareänderung, kein Build/CI-Run und kein Hardwaretest.**

### Schritt 1 – AudioCaptureService: erste Umsetzung auf development (2026-12-10)
- Code-Commit: `2d48b4fd591270174206ca431ad7570eafe6de88` – [GitHub-Commit](https://github.com/firetvstick2k2-afk/ats-mini-dev/commit/2d48b4fd591270174206ca431ad7570eafe6de88).
- Geändert wurden ausschließlich `ats-mini/src/audio/AudioCaptureService.h` und `ats-mini/src/audio/AudioCaptureService.cpp`.
- Neue Blob SHAs: Header `3633397e2726715f4fed6e71d2856d59d0dde7d7`; Implementierung `50834e0725a46dfd25441eb562fa7dc9f7fc4830`.
- `begin()` initialisiert jetzt nur noch GPIO und einen kleinen Lifecycle-Mutex. Der FreeRTOS-Task `audio-capture` wird erst beim ersten erfolgreichen `subscribe()` gestartet; sein Task-Handle wird gespeichert.
- `unsubscribe()` entfernt den jeweiligen Consumer. Wenn nach einer kurzen Leerlaufwartezeit weiterhin kein Subscriber vorhanden ist, beendet sich der Capture-Task selbst und gibt damit seinen Task-Stack frei. Ein Lifecycle-Mutex serialisiert Start/Stop gegen neue Anmeldungen: kommt während des Stop-Fensters ein neuer Subscriber hinzu, bleibt der vorhandene Task aktiv; ist er bereits in den Shutdown gegangen, startet die neue Anmeldung einen frischen Task.
- Bei mehreren Consumern bleibt der gemeinsame Task aktiv, bis wirklich der letzte Subscriber entfernt wurde. Das bisherige Limit von vier Consumern bleibt bestehen.
- Unverändert: GPIO 11, 4000 Samples/s, 24 Samples pro Block, Callback-Signatur, Zeitstempelberechnung, ADC-Abtastung und Task-Priorität/Core/Stackgröße. FTX-Decoder-Worker und sämtliche Decoder bleiben in diesem Schritt unverändert.
- Quellebene-Nachprüfung: Änderungen an Start-/Stop-Pfad und Task-Handle im Commit-Diff geprüft; Konstanten und Callback-API im aktuellen Header gegengeprüft. Keine Firmware-Kompilierung, kein Actions-Run, kein Flash und kein Hardwaretest ausgeführt. Die statische Prüfung ist kein Compile-Nachweis.
- **Nächster Test (vor jedem weiteren Dienst):** Nutzer startet den regulären OSPI-DE Firmware-Build auf `development`. Nach grünem Build am Gerät beide FT8-Oberflächen separat prüfen: Original starten, Audio/Empfang beobachten, verlassen; erneut öffnen; dasselbe für Amberwave FT8. Zusätzlich mehrmals hintereinander öffnen/schließen und prüfen, dass der Decoder nach Exit keine Capture-Aktivität mehr erhält und beim nächsten Öffnen zuverlässig neu startet. Falls möglich, freien Heap/Task-Stack vor Aktivierung und nach Exit vergleichen. Keine konkrete RAM-Ersparnis behaupten, bevor gemessen.
- Erst nach Rückmeldung des Build- und Gerätetests wird Schritt 1 als bestanden markiert und die nächste Optimierung freigegeben. FTX-Worker-Ressourcen bleiben bis zu diesem separaten Schritt unverändert.

## 2026-12-10 – Hintergrundoptimierung Schritt 2: FTX-Worker-Lifecycle und Speicherdiagnose

### Ausgangslage und Nutzer-Rückmeldung
- Schritt 1 (AudioCaptureService: bedarfsgesteuerter Start und Selbstbeendigung nach 25 ms ohne Abonnenten) wird vom Nutzer im Gerätebetrieb als aktuell stabil gemeldet.
- Das gezeigte Foto zeigte den laufenden Original-FT8-Decoder; diese Zuordnung ist hiermit korrigiert.
- Ein Empfangssignal ist für die Worker-/Speicher-Lifecycle-Prüfung nicht erforderlich. Echte FT8-Decodierung bleibt ein späterer Empfangstest.

### Quellprüfung vor Änderung
- FtxDecoderService::begin() legte Queue, Engine-/Result-Mutex und einen 16-KiB-Worker an.
- workerTask() wartete unbegrenzt auf xQueueReceive().
- exit() deaktivierte den Dienst und beendete die Decoder-Engine, ließ Worker-Task, Queue und Mutexes jedoch dauerhaft bestehen.
- Original-FTX und Amberwave besitzen getrennte statische FtxDecoderService-Instanzen; beide verwenden sharedAudioCapture().

### Umsetzung in diesem Schritt
- Worker-Ressourcen werden beim Start aufgebaut und beim regulären exit() kontrolliert abgebaut.
- Der Worker erhält beim Stoppen ein Queue-Wakeup, erkennt stopRequested_, signalisiert über ein Completion-Semaphor das Ende und löscht sich selbst.
- Der Aufrufer wartet auf die Bestätigung, bevor Queue und Mutexes gelöscht werden. Bei Timeout bleiben Ressourcen absichtlich erhalten, um Use-after-free zu vermeiden.
- Decoder-Engine-Ende wird über engineStarted_ gegen doppelte bzw. nicht initialisierte end()-Aufrufe abgesichert.
- Offline-PSRAM-Puffer (60.000 Samples) erhält ALLOC/FREE-Protokoll.
- FtxDiagnostics protokolliert freien, größten zusammenhängenden und minimalen Heap für internen RAM und PSRAM.
- Lifecycle-Logs ergänzen Worker START, STOP_REQUEST, STOPPED, STOP_TIMEOUT, ALLOC_FAIL, FREE und Speicher-Snapshots. Queue-Tiefe, Itemgröße und kalkulierte Queue-Nutzdaten werden beim Start ausgegeben.
- FT8/FT4-Decodierkern und Sample-Verarbeitung bleiben unverändert.

### Noch zu verifizieren
- Quell-/Diff-Prüfung erfolgt vor Commit.
- Firmware-Build und Hardware-/Container-Test stehen nach Commit aus; kein grüner Build wird vor tatsächlichem CI-/Gerätenachweis behauptet.
- Testfolge ohne Empfang: Original öffnen/schließen, mehrfach wiederholen; Amberwave öffnen/schließen, mehrfach wiederholen; zwischen beiden wechseln; Logs auf WORKER START/STOPPED und zurückkehrende Heap-Werte prüfen.
- Danach mit echtem Signal die FT8-Decodierung separat testen.

## 2026-12-11 – FT8 Original: Lautsprecher-Mute / Empfangspfad-Diagnose und Web-Logging

### Ausgangsproblem und Nutzerbeobachtung
- Im **Original-FT8/FT4-Decoder** wurde beobachtet: Bei Speaker ON sind SNR-Werte normal und schwankend (ungefähr 40–70, zeitweise über 100), deutliche weiße Signalspuren im Waterfall sichtbar und FT8-Nachrichten werden decodiert.
- Bei Speaker OFF fällt SNR auf ungefähr 0/1; neue Decodes bleiben aus und die stärkeren weißen Signalspuren verschwinden. Der blaue Waterfall-Hintergrund läuft weiter. Nach erneutem Speaker ON kehren Signalspuren und Decodierung zurück.
- Der Nutzer bestätigte, dass dies bereits vor den jüngsten Änderungen an AudioCaptureService und Decoder-Worker-Lifecycle auftrat. Die am 21.11.2026 eingeführte Voreinstellung „FT8/FT4 startet stumm“ war zunächst funktionsfähig und ist nicht ohne Beleg als Ursache zu behandeln.
- Das Verhalten ist bislang **nicht erklärt**. Insbesondere ist noch offen, ob GPIO3/AUDIO_MUTE auf dem konkreten Gerät entgegen der beabsichtigten Trennung den ADC-/Decoder-Audiopfad beeinflusst oder ob ein anderer Teil des Pfads ausfällt.

### Historischer Audio-/Mute-Aufbau (wichtig für die Diagnose)
- Die frühere Korrektur vom 21.11.2026 trennte Lautsprecher-Mute und Decoder-Abgriff: AMP_EN bleibt für den GPIO11-Decoder-Tap eingeschaltet; die aktive HIGH-Mute-Leitung AUDIO_MUTE (GPIO3) soll nur den L/R-Lautsprecherausgang stummschalten.
- Commit der damaligen Trennung: `3d00b9b7a6019ab0556763d97b95467d14e4b819`.
- Commit für „Original FT8/FT4 startet standardmäßig stumm“: `503e90864a44dd3241403f4b98357e33e578d95d`. Der Nutzer bestätigte, dass diese Konfiguration nach der Änderung zunächst funktionierte.
- Separater Lautstärke-Boost-Commit: `4e6d9c8caf325e336cf32ef56e36b484dc442c48`; dieser temporäre Receiver-Volume-Boost ist bislang nicht als Ursache belegt.
- Der frühere FT8-Stack-Canary-/Worker-Stack-Fehler aus November ist eine separate historische Fehlerklasse. Nicht ohne Beleg mit dem aktuellen Speaker-OFF-/Signalverlustproblem gleichsetzen.

### Diagnoseinstrumentierung – Audio-Eingang
- Datei: `ats-mini/src/ftx/FtxDecoderService.cpp`.
- Commit: `60c27c1f1be61fb2594041e5637cd37b18184dad`.
- Blob SHA: `ed1ab162eee3b5f9add395433918ea8caf068851`.
- `onAudioSamples()` protokolliert ungefähr einmal pro Sekunde die ADC-Samplewerte vor dem Queueing. Format:
  `[FTX][AUDIO][1S] mean=... rms=... min=... max=... samples=... blocks=... queue=... dropped=... drop_delta=...`
- Damit werden Signalpegel, Sample-Spanne, Anzahl Samples/Blöcke, Queue-Füllstand und verworfene Blöcke erfasst, ohne die Samples für den Decoder zu verändern.
- Zweck: feststellen, ob das Eingangssignal bereits am ADC-/Capture-Eingang bei Speaker OFF verschwindet oder ob es erst nach dem Capture im Decoderpfad verloren geht.

### Diagnoseinstrumentierung – Speaker-Schalter
- Datei: `ats-mini/src/ftx/FtxUi.cpp`.
- Commit: `8f6f12efb9ddf6e0293e037af713145c5420fa40`.
- Blob SHA: `02cacd51c5ed50993dc8eba58493d2597ceb64ef`.
- Beide Speaker-Menü-Togglepfade protokollieren den Zustandswechsel und die Hardware-/Capture-Messwerte:
  `[FTX][SPEAKER][TOGGLE] from=... to=... mute_gpio=... amp_gpio=... capture_running=... audio_level=... received=... dropped=... gaps=... chunks=... last_delta_us=...`
- Es wurde durch diese Diagnoseänderung kein Speaker-Verhalten umgestellt; die Logs dienen nur der Beobachtung.

### Web-Logging auf LittleFS deaktiviert
- Nutzerpräzisierung: Gemeint war ausdrücklich das **Webseiten-/Web-Control-Diagnose-Logging**, nicht das FTX-/FT8-Nachrichtenlogging.
- Datei: `ats-mini/Network.cpp`.
- Commit: `406f2a23eea3079247fdb4c1452e015a625ecb04`.
- Blob SHA: `b1c7f5038dc2377ac4a74fb8151186e95bda657b`.
- `webDiagLog(const char *event)` ist jetzt ein No-op. Die bisherigen HTTP-/Web-Control-Aufrufstellen bleiben vorhanden, schreiben aber keine Ereignisse mehr in `/web-diagnostics.log` auf LittleFS.
- Das separate Browser-`/log`-Verhalten bleibt browserlokal. FTX-/FT8-Nachrichtenlogs und Decoderdiagnostik wurden nicht abgeschaltet oder verändert.
- Eine bereits vorhandene Datei `/web-diagnostics.log` auf LittleFS wird durch diesen Commit **nicht gelöscht**; lediglich neue Schreibvorgänge sind deaktiviert.

### Original-Decoder startet jetzt mit Speaker ON
- Nutzerwunsch: Der Original-Decoder soll beim Eintritt automatisch Speaker ON setzen, unabhängig vom zuvor gespeicherten/aktuellen Mute-Zustand; nach dem Verlassen soll der vorherige Hardwarezustand wiederhergestellt werden.
- Datei: `ats-mini/src/ftx/FtxUi.cpp`.
- Commit: `f84e9e5bd213f83ac8710e6be57c0c4deb1444dc`.
- Blob SHA: `125c8a028f4923a76858146f689ad2897ebe75a8`.
- Beim erfolgreichen Eintritt in den Original-FTX-Decoder werden AMP_EN eingeschaltet gehalten, `ftxSpeakerEnabled=true` gesetzt und AUDIO_MUTE (GPIO3, active HIGH) auf LOW gesetzt.
- Vorheriger AMP_EN- und AUDIO_MUTE-Hardwarezustand wird vor der Umstellung gespeichert und beim Verlassen wiederhergestellt. Der Nutzer kann Speaker nach dem Start weiterhin manuell OFF schalten.
- Diese Änderung betrifft die Original-FTX-UI; Amberwave wurde nicht umgestellt.

### Aktueller Teststatus / nächste Schritte
- Die drei Diagnose-/Verhaltensänderungen sind auf `development` committed und die betroffenen Dateien/Blob-SHAs sowie der Branch-Stand wurden nach den Commits erneut abgerufen und geprüft.
- Der Nutzer hat angekündigt, jetzt selbst den Firmware-Build zu starten und anschließend FT8 mit Speaker ON/OFF/ON im Serial-Log zu testen. **Zum Zeitpunkt dieses Handoff-Eintrags liegt noch kein Build-Ergebnis und noch kein neues Geräte-/Empfangstestergebnis vor.** Keinen grünen Build oder behobenen Fehler behaupten.
- Geplante Messfolge auf derselben Frequenz: Speaker ON ca. 20–30 s, Speaker OFF ca. 20–30 s, wieder Speaker ON ca. 20–30 s; vollständiges Serial-Log bereitstellen.
- Auswertung:
  - Bleiben `[FTX][AUDIO][1S]` RMS/min/max und Sample-/Blockzahlen bei OFF ähnlich, kommt das Signal am Capture-Eingang weiter an; dann Queue-/Decoder-/Slot-Timing und weitere Decoderdiagnostik prüfen.
  - Brechen RMS/Min/Max oder die Sample-/Blockaktivität bei OFF ein, ist der Verlust bereits am Capture-/analogen Eingang sichtbar; dann GPIO3-/Hardwarekopplung bzw. Audio-Routing untersuchen.
  - Steigen `dropped`, Queue-Füllstand oder Timing-Gaps, ist zusätzlich ein Queue-/Task-/Timingproblem zu prüfen.
  - Bleiben Audiopegel und Capture-Zähler stabil, aber Decodes aus, Decoder-Slot-Verarbeitung und UTC-/Slot-Timing anhand der Logs untersuchen.
- Vor neuen Codeänderungen zuerst die betroffenen aktuellen Dateien und Blob-SHAs direkt von `development` abrufen. Bis die Logs vorliegen, keine vorschnelle Änderung an ADC-Konfiguration, AudioCaptureService, DSP oder Decoder-Samplepfad vornehmen.
- Der Nutzer startet Builds/Actions/Flash selbst, sofern nicht ausdrücklich anders beauftragt. Build-Minuten sparen; keinen Build eigenständig auslösen.

### Aktuelle relevante Commits in Reihenfolge
1. Audio-Eingangsdiagnostik: `60c27c1f1be61fb2594041e5637cd37b18184dad`.
2. Speaker-Toggle-Diagnostik: `8f6f12efb9ddf6e0293e037af713145c5420fa40`.
3. Web-Diagnose-Logging auf LittleFS deaktiviert: `406f2a23eea3079247fdb4c1452e015a625ecb04`.
4. Original-FTX startet mit Speaker ON: `f84e9e5bd213f83ac8710e6be57c0c4deb1444dc`.

### Nachtrag – erster Build mit FT8-Mute-Diagnostik fehlgeschlagen (2026-12-11)
- Nutzer meldet: **Run Failed** beim Build nach den zuletzt integrierten Änderungen (Audio-Eingangsdiagnostik, Speaker-Toggle-Diagnostik, Web-Diagnose-Logging deaktiviert und Original-FTX startet mit Speaker ON).
- Run-ID, konkrete Workflow-Fehlermeldung und betroffene Build-Stufe liegen in dieser Meldung noch nicht vor. Ursache daher **unbekannt**; keine Zuordnung zu einer der Änderungen vornehmen.
- Firmware ist damit noch nicht auf Basis dieses Runs als erfolgreich gebaut oder getestet bestätigt. Kein Hardwaretest der ON/OFF/ON-Sequenz dokumentiert.
- Nächster Schritt: vollständiges Actions-Fehlerprotokoll bzw. Screenshot/Fehlertext vom fehlgeschlagenen Run einholen. Danach Fehlerstelle und betroffene Datei prüfen; vor jeder Codeänderung aktuellen Stand und SHA von `development` abrufen. Nutzer startet den nächsten Build selbst.

### Nachtrag – GitHub Actions Run 48681953093 analysiert und Compile-Fehler behoben (2026-12-11)
- Run: https://github.com/firetvstick2k2-afk/ats-mini-dev/actions/runs/48681953093
- Der Workflow wurde korrekt gestartet, hat `development` ausgecheckt und Commit `f84e9e5bd213f83ac8710e6be57c0c4deb1444dc` gebaut. Kein YAML-/Runner-/Workflow-Triggerfehler.
- Job `build ospi-de` scheiterte ausschließlich im Schritt `Compile OSPI-DE firmware`. Release-Job wurde danach übersprungen.
- Compilerfehler in `ats-mini/Network.cpp` Zeilen 501/502: `WEB_DIAG_PATH` nicht deklariert. Ursache: Beim Abschalten der Web-Diagnose-Schreibfunktion war die Pfadkonstante mit entfernt worden, obwohl die GET-Route `/radio/diagnostics.log` sie zum Bereitstellen eines vorhandenen Logs weiterhin referenziert.
- Korrektur: `WEB_DIAG_PATH = "/web-diagnostics.log"` wieder als Pfadkonstante definiert. `webDiagLog()` bleibt ein No-op; es werden weiterhin keine Web-Diagnoseereignisse nach LittleFS geschrieben. Die bestehende Download-Route kann ein bereits vorhandenes Diagnoseprotokoll weiterhin ausliefern. FT8/FT4-Logs unverändert.
- Korrektur-Commit auf `development`: `377d66f4b775d61866f29ac7e492d661cb9adf76`. `Network.cpp` Blob-SHA: `5b5f04418f53bcaa071a49973d25d726947182b6`; nach dem Commit erneut abgerufen und geprüft.
- Noch kein neuer Build gestartet und keine Build-Erfolgsbestätigung. Nutzer startet den nächsten Actions-Lauf selbst. Nächster Schritt: neuen Run abwarten und Status/Logs prüfen.


## 2026-12-11 – Speaker-ON/OFF-Menüeinträge ausgeblendet
- Nutzerentscheidung: Die separate Speaker ON/OFF-Bedienfunktion soll in allen Decodermenüs, in denen sie angeboten wird, nicht mehr erscheinen. Der bisherige Handler soll im Quellcode erhalten bleiben und bei Bedarf reaktivierbar sein.
- Betroffene Menüs im geprüften Quellstand: Original FT8/FT4-Actions in `ats-mini/src/ftx/FtxUi.cpp` sowie Amberwave-FT8-Actions in `ats-mini/src/ftx/AmberwaveFtxUi.cpp`. In den drei Hauptmenü-Sprachvorlagen wurde kein entsprechender Speaker-Menüeintrag gefunden.
- Umsetzung: Speaker-Optionen und Toggle-Handler sind aus den aktiven Actions-Menüs entfernt. Die bisherigen Handler sind in `#if 0`-Blöcken direkt bei den jeweiligen Switches erhalten. Menüindizes und Elementzahlen sind angepasst. Volume bleibt verfügbar.
- Hardware-/Audiopfad, GPIO3-Mute-Steuerung für interne Preview-/Restore-Abläufe, AMP_EN und GPIO11-Decoder-Capture bleiben bestehen. Entfernt wurde ausschließlich die manuelle Speaker-Menübedienung.
- Vor Änderung abgerufene development-Blob-SHAs: `FtxUi.cpp` `125c8a028f4923a76858146f689ad2897ebe75a8`; `AmberwaveFtxUi.cpp` `9b7b3b68041268e80135bed78bde9e83ded51fb5`.
- Menü-/Indexprüfung: FT8-Actions 10→9 Einträge, FT4 6→5, Amberwave 8→7. Sprachvorlagen unverändert, da die Decoder-Actions lokal in den beiden UI-Modulen gerendert werden.
- Verifikation: Menülabels/aktive Handler und Indizes statisch geprüft; kein Firmware-Build, kein GitHub Actions Run und kein Hardwaretest gestartet. Build/Hardwareprüfung erfolgt durch den Nutzer.


## 2026-12-11 – Amberwave-Audioverhalten auf sämtliche Frequenz-Presets übertragen
- Nutzerwunsch: Klarer, lauter, nicht dumpfer Amberwave-Hörton soll für sämtliche Frequenz-Presets gelten: Programme → Decoder → Decoder-Frequenzen (alle Kategorien/Einträge) sowie jedes Decoder-Actions-Untermenü mit Frequenz-Presets.
- Verbindliche Bedienung: Encoder-Auswahl wird sofort markiert; erst nach 2 Sekunden Stillstand erfolgt die Hörvorschau. Beim Durchdrehen keine Abstimmung/Retune pro Encoderschritt. Vorhandenes Scrollverhalten bleibt erhalten.
- Gemeinsame Decoder-Frequenzliste in allen drei Sprachquellen (German/English/Italian): Nach erfolgreicher 2-Sekunden-Abstimmung werden Speaker-Pfad (AUDIO_MUTE LOW) und vorhandener Verstärker (PIN_AMP_EN HIGH) für die Vorschau freigegeben. Vorheriger GPIO3-/GPIO10-Zustand wird einmalig gesichert und beim Verlassen/Wahl eines Decoders wiederhergestellt. GPIO11/ADC-Capture bleibt unverändert.
- Amberwave FT8: Beim Drehen während einer aktiven Vorschau wird nur der Speaker stummgeschaltet; VFO-Rückstellung/Neuabstimmung erfolgt nicht mehr pro Encoderbewegung, sondern erst beim Ablauf des 2-Sekunden-Timers. Vor der nächsten Vorschau wird nur der vorherige Zielband-Snapshot zurückgesetzt.
- NAVTEX und WEFAX: Actions-Untermenüs besitzen nun ebenfalls sofortige Auswahlmarkierung und 2-Sekunden-Vorschau mit Speaker-/Verstärkerfreigabe. Beim Übernehmen bleibt die gewählte Frequenz erhalten; beim Verlassen werden VFO und ursprünglicher Audiozustand wiederhergestellt.
- CW und RTTY besitzen bereits 2-Sekunden-Vorschau, verzögertes Abstimmen sowie AMP_EN/Speaker-Freigabe; Original FT8/FT4 ebenfalls 2-Sekunden-Vorschau und Speaker-Freigabe. Diese bestehenden, bereits passenden Pfade wurden bewusst nicht unnötig umgebaut. Kein Eingriff in AudioCaptureService, ADC-Samplepfad, DSP, GPIO11 oder Decoder-Services.
- Geänderte Dateien: `ats-mini/Menu_german.cpp.src`, `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_italian.cpp.src`, `ats-mini/src/ftx/AmberwaveFtxUi.cpp`, `ats-mini/src/navtex/NavtexUi.cpp`, `ats-mini/src/wefax/WefaxUi.cpp`.
- Vorherige SHAs: German `8e651a4e1e03b0ee42871304453afa050b2c7007`; English `257d96e151792b835293d21a5283199c593ce88a`; Italian `79a200ce872709674dd80466e964439580fde881`; Amberwave `9646cb9f3dfd652cd8be3149046b2a774ef2acfb`; NAVTEX `b727eb313ef86e51703c63089183645af44a8ea3`; WEFAX `403b9df162c866dc4f1b4699b288ad45ee6d0779`.
- Verifikation: Quelltext-/Ablaufprüfung und statische Prüfung der 2-Sekunden-Timer-/Menüpfade; kein Firmware-Build, kein GitHub Actions Run und kein Hardwaretest durch diesen Arbeitsschritt gestartet. GPIO-/Lautstärkeverhalten muss nach dem Nutzer-Build auf Hardware bestätigt werden.

- Ergänzender Listen-Audit: Die 16 WEFAX-Einträge in Programme → Decoder → Decoder-Frequenzen werden beim Übernehmen jetzt an `wefaxUiOpen()` / `CMD_WEFAX_DECODER` weitergereicht. `tuneDecoderFrequencyPreset()` übernimmt zusätzlich je Preset den empfohlenen BFO-Offset (`recommendedBfoHz`), insbesondere die exakten WEFAX-Dialkorrekturen.

- User-facing documentation updated in `docs/source/manual.md`; Towncrier fragment added at `changelog/+decoder-preset-audio-preview.changed.md`.


## Decoder-Preset-Audio-Vorschau – vollständiger Umfang und VFO-Rückstellung (2026-12-11)
- Zielumfang: Amberwave-Laut/klare Hörprobe für FT8 Original, Amberwave, CW, RTTY, NAVTEX, WEFAX und die komplette Liste Programme → Decoder → Decoder-Frequenzen.
- Bereits vorhanden und im Quellcode geprüft: 2-Sekunden-Hörvorschau in den einzelnen Decoder-Preset-Untermenüs von CW, RTTY, FT8 Original, Amberwave, NAVTEX und WEFAX sowie Audiofreigabe in der gemeinsamen Decoder-Frequenzliste.
- Nachgebessert wurde die gemeinsame Frequenzliste: Vorschau speichert jetzt ursprünglichen VFO/BFO und den Zielband-Speicher. Abbrechen/Zurück stellt diese Werte wieder her; Scrollen mutet nur die Hörprobe und wartet weiterhin 2 Sekunden, bevor die nächste Frequenz abgestimmt wird. Beim Bestätigen wird das ausgewählte Preset behalten und erst dann gespeichert.
- Commit: `4553db4023cf8ca864b27025e5a63f24d6d4dd33` auf `development`. Geändert: die drei `Menu_*.cpp.src` Sprachquellen. `main` unverändert.
- Kein Firmware-Build, Actions-Run oder Hardwaretest durchgeführt. Nutzer-Build und Gerätetest stehen aus; keine grüne CI behaupten.


## 2026-12-11 – OSPI-DE Build #160: FT8-Menü Syntaxfehler korrigiert
- Run #160: https://github.com/firetvstick2k2-afk/ats-mini-dev/actions/runs/48708422784, conclusion failure, gebauter HEAD `54c71c62f4a9eda06af01e9012501a13c5674708`.
- Im Job `build ospi-de`, Schritt `Compile OSPI-DE firmware`, meldet GCC `ats-mini/src/ftx/FtxUi.cpp:1460:52: error: expected ';' before 'case'`.
- Gezielter Fix: `case 0: ftxAutoScroll = !ftxAutoScroll; break` in `FtxUi.cpp` zu `... break;` korrigiert. Keine Änderung an Decoder-DSP, Hörproben, VFO-Rückstellung oder Menüstruktur.
- Vorherige Blob-SHA `FtxUi.cpp`: `0d3eb9f2343c2583e2a2af1e14382e44860c1e36`.
- Kein neuer Build gestartet; nach Commit OSPI-DE-Workflow manuell auf `development` ausführen und Ergebnis verifizieren. `main` unverändert.


## 2026-12-11 – CW-Preset-Bandbreite auf den vorgesehenen 500-Hz-Filter gesetzt
- Nutzergerätetest nach der vorherigen Audio-Vorschau-Änderung: Scrollen funktioniert wieder; Hörvorschau ist in den getesteten Decoder-Pfaden laut und klar, CW bleibt jedoch deutlich leiser/dumpfer und es war bislang kein Morse-Signal hörbar.
- Quellcode-Audit: Alle neun CW-Frequenz-Presets verwendeten bisher `bandwidthChoice = 0`. Sowohl die gemeinsame Liste Programme → Decoder → Decoder-Frequenzen als auch das CW-eigene Menü übernehmen denselben Preset-Bandbreitenwert.
- Maßgebliche SI4735-Dokumentation: SSB-AUDIOBW 0 = 1,2 kHz, 1 = 2,2 kHz, 2 = 3,0 kHz, 3 = 4,0 kHz, 4 = 500 Hz CW-Bandpass (bei USB 250–750 Hz, Mittenfrequenz 500 Hz), 5 = 1 kHz CW-Bandpass. BW3 ist daher kein schmaler CW-Filter; BW4 ist die dokumentierte 500-Hz-CW-Einstellung.
- Korrektur: Alle neun CW-Presets in `ats-mini/src/radio/DecoderFrequencyList.h` auf `bandwidthChoice = 4` gesetzt. Frequenzen, USB-Modulation und alle anderen Preset-Kategorien bleiben unverändert.
- Keine Änderung an CW-DSP/Decoder-Service, AudioCaptureService, ADC/GPIO11, Verstärkung oder Lautstärkeregelung. Die Korrektur betrifft ausschließlich die Preset-Bandbreite.
- Verifikation bisher: Quelltextänderung und Anzahl der neun CW-Einträge geprüft. Firmware-Build, Actions-Run, Flash und erneuter CW-Empfangstest stehen noch aus; nicht als erfolgreich getestet einstufen. Nach dem Build CW-Signale mit Morseinhalt testen; auf einer leeren Frequenz ist Rauschen normal.
- `main` blieb unangetastet.


## 2026-12-11 – Interessante Kurzwellen-Signalpunkte ergänzt
- Nutzerwunsch: Das Menü Programme → Decoder → Decoder-Frequenzen um weitere interessante, tatsächlich belegte Kurzwellen-Beobachtungspunkte erweitern.
- Vorhandene Liste geprüft: UVB-76 / The Buzzer (4625 kHz USB), V32 Numbers (7910 kHz USB) und V32 Alternate (7842 kHz USB) waren bereits enthalten. V32 ist der persischsprachige Zahlensender, der am 28.02.2026 im Zusammenhang mit dem Iran-Krieg erstmals beobachtet wurde.
- Ergänzt in der vorhandenen Kategorie „Signal / Datenfunk“:
  - The Pip tagsüber 5448 kHz USB und nachts 3756 kHz USB.
  - The Squeaky Wheel tagsüber 5367 kHz USB und nachts 3363,5 kHz; wegen der ganzzahligen kHz-Abstimmung des Empfängers ist der Presetwert 3364 kHz.
- Für die Sprach-/Markerbeobachtung wurde Bandbreitenwahl 3 (breites USB-Fenster) verwendet; die Frequenzen sind keine CW-Decoder-Presets.
- Quelle für die aktuelle Einordnung/Frequenzen: Priyom-Stationseinträge The Pip und The Squeaky Wheel, Stand 11.12.2026. Frequenzwechsel zwischen Tag und Nacht sind saisonabhängig; die Einträge sind feste Beobachtungspunkte und keine automatische Zeitsteuerung.
- Die vier neuen Einträge erweitern die Kategorie von 6 auf 10 Presets. Nachfolgende Kategorie-Startindizes wurden angepasst: CB 77, WEFAX 79, NAVTEX 95.
- The Goose wurde bewusst nicht aufgenommen, da Priyom die Station als inaktiv führt. Rotierende Zahlensender-Frequenzen wie E11/V13 wurden ebenfalls nicht als vermeintlich feste Kanäle eingetragen.
- Keine Änderung an Decoder-DSP, Empfangspfad, AudioCaptureService, GPIO/ADC oder Decoder-Services. Kein Build/Actions-Run gestartet; Nutzer startet den Build selbst. main bleibt unangetastet.


## 2026-12-11 – V32-Zahlensender im Menü als Iran gekennzeichnet
- Nutzerwunsch: Die Iran-bezogenen Frequenz-Presets sollen im Frequenzmenü ausdrücklich mit „IRAN“ gekennzeichnet sein.
- `V32 NUMBERS` (7910 kHz USB) und `V32 ALTERNATE` (7842 kHz USB) wurden in `IRAN V32 NUMBERS` und `IRAN V32 ALTERNATE` umbenannt.
- Frequenzen, Modulation, Bandbreite und Preset-Reihenfolge bleiben unverändert. Keine Änderung an Empfangs- oder Decoderlogik.
- Änderung ausschließlich auf development; main bleibt unangetastet. Kein Build gestartet; Nutzer startet Actions selbst.


## 2026-12-11 – Länderkennzeichnung und Tages-/Nachtkürzel im Frequenzmenü
- Nutzerwunsch: Bei allen Frequenz-Presets das Herkunftsland ergänzen, soweit belastbar bekannt; Tages-/Nachtfrequenzen kurz mit D bzw. N kennzeichnen.
- Länder ergänzt: Deutschland bei DWD/Pinneberg und DDK3; USA bei WWV/WWVH sowie NMC/KVM70; Japan bei JMH; China bei XSQ; Südkorea bei HLL2; Thailand bei HSW64; Australien bei VMC; Russland bei UVB-76/The Buzzer, The Pip und The Squeaky Wheel. NCDXF ist als WORLD markiert, da es ein internationales, rotierendes Beacon-Netz ist.
- The Pip und The Squeaky Wheel: DAY/NIGHT durch D/N ersetzt. D/N bezeichnet die jeweilige Betriebsfrequenz tagsüber bzw. nachts; die Umschaltzeiten sind saisonabhängig und nicht als feste Uhrzeit im Gerät hinterlegt.
- V32-Beschriftung präzisiert zu `V32 IRAN (DE)`: Die Aussendungen sind persischsprachig und Iran-bezogen; Priyom nennt als Sendestandort jedoch Stuttgart/Deutschland. Daher wird nicht behauptet, der Sender stehe im Iran.
- Internationale Amateurfunk-Bandpunkte, allgemeine Rundfunkband-Suchpunkte und NAVTEX-Kanäle haben kein einzelnes Herkunftsland und bleiben entsprechend ohne Länderpräfix.
- Quellenprüfung: Priyom (The Pip, Squeaky Wheel, The Buzzer, V32), NCDXF/IARU Beacon Project, NIST WWV/WWVH sowie Weatherfax station directories. Quellenstände am 11.12.2026.
- Nur Preset-Anzeigenamen geändert; Frequenzen, Modulationen, Bandbreiten, Decoderzuordnung, Reihenfolge und Kategorieindizes bleiben unverändert. Kein Eingriff in Empfangs-/Decoderlogik.
- Änderung ausschließlich auf development. Kein Build gestartet; Nutzer startet Actions selbst. main bleibt unangetastet.


## Letzter stabiler Stand – 2026-12-11 (vom Nutzer bestätigt)
- **Status: LETZTES STABILES BUILD / GERÄTETEST BESTÄTIGT.** Der Nutzer hat den aktuellen Firmware-Build geprüft und ausdrücklich bestätigt: „funktioniert wunderbar“.
- GitHub Actions: **Build Firmware #162**, Run-ID `48714790853`, Ergebnis `success`.
- Run: https://github.com/firetvstick2k2-afk/ats-mini-dev/actions/runs/48714790853
- Gebauter Commit/HEAD: `74675ceb9d51df98756bc3d144a24fd2b099821a` auf `development`.
- Job `build ospi-de`: `success`; Schritt `Compile OSPI-DE firmware`: `success`; Firmware-Binary vorbereitet und Artifact hochgeladen. Release-Job wurde übersprungen (nicht Teil der erfolgreichen Build-Prüfung).
- Enthält die zuletzt ergänzten Frequenz-Preset-Beschriftungen mit Ländern sowie D/N-Kürzeln und die vorherigen CW-BW4- und Signal-Preset-Ergänzungen.
- Diesen Stand als Rücksprung-/Vergleichsbasis behandeln. Bei späteren Problemen zuerst gegen diesen stabilen Stand vergleichen; keine nachfolgenden Änderungen ungeprüft als stabil einstufen.
- Stabilitätsbestätigung bezieht sich auf den vom Nutzer geprüften Build und sein Gerät. `main` bleibt unangetastet.


## Wetterbericht-Portierung – verbindlicher Service-Lifecycle (2026-12-11)
- Nutzeranforderung: Der Wetterdienst soll wie die Decoder-Dienste **bedarfsgesteuert** laufen: beim Öffnen/Starten der Wetterbericht-Funktion starten und beim Verlassen/Beenden der Wetterbericht-Funktion vollständig stoppen.
- Kein dauerhaft laufender Weather-Worker im Hintergrund und kein vorsorglich reservierter Task-Stack, solange die Wetteransicht nicht aktiv ist.
- Beim Stoppen laufende Abrufe kontrolliert abbrechen bzw. mit kurzem Timeout auslaufen lassen, HTTP-/JSON-/temporäre Puffer und lokale Ressourcen freigeben und den Worker-/Task-Lifecycle sauber beenden. Keine verwaisten Tasks, Timer oder Subscriber.
- WLAN selbst darf dabei **nicht** abgeschaltet werden, da es von anderen Diensten/Weboberfläche genutzt werden kann. Der Wetterdienst beendet nur seine eigenen Ressourcen.
- Wetterdatenabrufe bleiben asynchron und dürfen Radio, Decoder, Display-Rendering, Encoder oder Waterfall nicht blockieren. Standort bleibt über die WLAN-Weboberfläche konfiguriert; vorgesehener Wetteranbieter und Datenpfad sind vor dem Port anhand der tatsächlichen Quellimplementierung zu prüfen.
- Ein optionaler letzter Wetter-Snapshot darf nur klein und begrenzt gehalten werden; beim Verlassen hat RAM-Freigabe Vorrang vor unnötig im RAM gehaltenen Forecast-/JSON-Daten. Keine großen Antworten oder JSON-Dokumente dauerhaft im Speicher halten.
- Vor Implementierung zuerst die aktuelle Mini_OS-WeatherService-Implementierung, deren Start-/Stop-Aufrufstellen und die Ziel-App-Lifecycle-Hooks auf `development` prüfen. Danach einzeln portieren und Lifecycle explizit testen (Eintritt, wiederholtes Öffnen, Verlassen während Abruf, WLAN-Verlust, App-/Firmware-Shutdown).
- **Status:** Wetterbericht in `development` implementiert (erste Portierungsstufe); Firmware-Build und Hardwaretest stehen noch aus. Ausschließlich `development`; `main` bleibt unangetastet.


## Verbindliche Architekturregel – RAM und Dienst-Lifecycle (ab 2026-12-11)
- Für alle neuen Apps und eigenständigen Funktionen gilt standardmäßig: Dienste, Worker, Tasks, Timer, Subscriber und größere temporäre Puffer werden erst beim Öffnen der zugehörigen Funktion gestartet bzw. angelegt.
- Beim Verlassen der Funktion werden die eigenen Dienste kontrolliert gestoppt und temporäre Ressourcen freigegeben. Keine unnötig dauerhaft laufenden Worker oder reservierten Task-Stacks für inaktive Funktionen.
- Gemeinsame Systemdienste (z. B. WLAN, zentrale Uhr oder Radio-Grundbetrieb) dürfen nicht von einer einzelnen Funktionsansicht abgeschaltet werden. Ausnahmen von On-Demand sind nur für ausdrücklich benötigte zentrale Hintergrunddienste zulässig und müssen begründet dokumentiert werden.
- Abbruch laufender Netzwerk-/Dateioperationen muss kooperativ und sicher erfolgen; keine Tasks gewaltsam beenden, während sie Ressourcen verwenden. Timeouts begrenzen die maximale Wartezeit.


## 2026-12-11 – Wetterbericht aus Mini_OS portiert (Build ausstehend)
- Quelle: `firetvstick2k2-afk/Mini_OS`, Branch `dev/first-build-preparation`; Wetterdaten-Engine aus `firmware/ats-mini-os/src/weather/WeatherService.cpp/.h` übernommen und an ATS Mini Dev angepasst.
- Datenfluss: deutsche PLZ über OpenPLZ auflösen, Open-Meteo ausschließlich zur Orts-Geokodierung verwenden, aktuelle Bedingungen und Fünf-Tage-Vorhersage über Bright Sky / DWD beziehen. Im Wetterbildschirm wird die Datenquelle genannt.
- WLAN-Weboberfläche `/config`: neues optionales PLZ-Feld (fünf Ziffern); Einstellung wird persistent in der separaten Preferences-Namespace `weather` gespeichert. Das Speichern startet keinen Dienst.
- Menü `Programme → Wetterbericht`; zwei Ansichten: `Heute` und `Nächste Tage`. Encoder drehen oder drücken wechselt die Ansicht; langer Tastendruck beendet den Wetterbericht.
- RAM-Lifecycle: Worker startet ausschließlich beim Öffnen der Wetteransicht; kein dauerhaft laufender Wetter-Worker. Beim Verlassen wird Stop angefordert, der Worker beendet sich kooperativ, signalisiert sein Ende über ein Semaphore und gibt den Task-Stack nach Task-Löschung frei. HTTP-Timeout auf 3 Sekunden begrenzt die Wartezeit beim Verlassen während eines Abrufs. WLAN bleibt unangetastet.
- JSON-Antworten, HTTP-Clients und temporäre Strings/JSON-Dokumente sind lokale Abrufressourcen; sie werden nach dem Abruf freigegeben. Im globalen Dienst verbleibt nur der kleine, feste Snapshot; beim Verlassen wird er geleert.
- Sprachvarianten für Deutsch, Englisch und Italienisch ergänzt.
- Geänderte Bestandsdateien: `ats-mini/Menu.h`, `Menu_german.cpp.src`, `Menu_english.cpp.src`, `Menu_italian.cpp.src`, `Network.cpp`, `PageConfig.h`, `Draw.cpp`, `ats-mini.ino`, `Makefile`; neue Dateien unter `ats-mini/src/weather/`.
- **Verifikation:** GitHub-Dateien und Einbindungen nach dem Commit erneut abrufen und prüfen. Kein Actions-Run, Firmware-Build, Flash oder Hardwaretest durch diesen Arbeitsschritt gestartet. Nutzer startet den Build selbst; bis dahin nicht als compiler-verifiziert oder stabil einstufen. `main` bleibt unangetastet.


## 2026-12-12 – Datum/Uhrzeit: separates Speichern-Feld
- Nutzerwunsch umgesetzt: Im Datum-/Uhrzeit-Editor folgt auf Jahr, Monat, Tag, Stunde und Minute ein eigenes Feld „Speichern“ (EN: SAVE, IT: SALVA).
- Langer Encoderdruck wechselt die Auswahl bis zum Speichern-Feld. Ein kurzer Druck auf Jahr/Monat/Tag/Stunde/Minute löst keinen vorzeitigen Abschluss mehr aus; kurzer Druck auf Speichern übernimmt Datum und Uhrzeit und beendet den Editor.
- Sekunden bleiben in der Uhrzeitanzeige und werden beim Setzen der Uhrzeit mitgeführt, sind aber kein auswählbares/bearbeitbares Feld mehr.
- Speichern wird in der Editoransicht hervorgehoben und auch im Datum-/Uhrzeit-Popup angezeigt. Die Popup-Indexierung ist gegen das zusätzliche Feld abgesichert.
- Sprachdateien: `ats-mini/Menu_german.cpp.src`, `Menu_english.cpp.src`, `Menu_italian.cpp.src`.
- Umsetzung ausschließlich auf `development`; `main` blieb unangetastet. Kein Firmware-Build, kein GitHub Actions Run, kein Flash und kein Hardwaretest gestartet. Nutzer startet Builds manuell.


## SEEK / SCAN – Layout-Verhalten (12.12.2026)
- Beim tatsächlichen SEEK-Aufruf wird `uiLayoutIdx` auf `UI_DEFAULT` (Layout 0 / Original) gesetzt.
- Beim Start von SCAN wird ebenfalls vor dem ersten `drawScreen()` auf `UI_DEFAULT` umgeschaltet.
- Nach SEEK oder SCAN bleibt das Radio im Default-Layout; es wird kein vorheriges Layout gespeichert oder automatisch wiederhergestellt.
- Ein anderes Layout kann jederzeit manuell ausgewählt werden.
- Die SCAN-Grafik bleibt auf dem Default-Layout; andere Layouts werden nicht überlagert.
- Die Anpassung wurde in der gemeinsamen Firmware-Logik und in den DE/EN/IT-Menüvorlagen berücksichtigt.
- SEEK-Funktionsprüfung nach Max-Arnold-Vorbild (AM/FM-Suchlauf, SSB-Schrittverhalten, Schedule-Seek und Abbruch/Frequenzabgleich) sowie SCAN-Hardwareprüfung stehen weiterhin aus.
- Keine Builds, GitHub Actions oder Hardwaretests gestartet.


### SEEK – AM/FM-Hardware-Suchlauf (12.12.2026)
- `doSeek()` leitet den normalen SEEK-Modus für AM/FM jetzt an eine eigene `seekStation(bool up)`-Routine weiter; SSB bleibt beim schrittweisen BFO-Tuning.
- Vor dem Suchlauf wird ein alter `seekStop`-Wunsch zurückgesetzt. Ein neu anstehender Abbruch wird geprüft, bevor der Hardware-Suchlauf startet.
- Während des Suchlaufs bleiben Anzeige-Callback und Frequenzwerte in den lokalen Receiver-Einheiten des Ziel-Firmwarestands (AM/SSB kHz, FM 10-kHz-Einheiten); die upstream-Hz-Konvertierung wird bewusst nicht ungeprüft übernommen.
- Nach dem Suchlauf wird die finale Hardwarefrequenz über `rx.getCurrentFrequency()` gelesen und mit `updateFrequency()` wieder mit Softwarezustand/Band synchronisiert.
- SSB bleibt auf BFO-Schrittverstellung; Schedule-Seek bleibt separat.
- Code wurde auf `development` gespeichert und anschließend erneut abgerufen. Keine Builds, Actions oder Hardwaretests.


### SCAN – SSB-BFO während Messlauf neutralisieren (12.12.2026)
- Vergleich mit Max Arnolds Referenz ergab eine fehlende SSB-Sonderbehandlung: Der bisherige lokale SCAN ließ den aktiven BFO-/Kalibrieroffset während der Messpunkte bestehen.
- Korrektur in `ats-mini/Scan.cpp`: Bei SSB wird vor dem Sweep der Hardware-BFO vorübergehend auf 0 gesetzt, damit die Messpunkte die tatsächliche Dial-Frequenz abbilden.
- Nach dem Sweep wird die gespeicherte VFO-Frequenz wieder abgestimmt und der ursprüngliche BFO inklusive USB-/LSB-Bandkalibrierung über `updateBFO(savedBFO, true)` wiederhergestellt. Softwarewert `currentBFO` bleibt während des Sweeps unverändert.
- AM/FM-Verhalten, Scan-Schrittweite, Messwerterfassung, Web-Spektrum-Schnittstelle und Layout bleiben unverändert.
- Statische Ablaufprüfung: SSB-Offset wird vor dem Sweep neutralisiert und nach Frequenzrückstellung vor dem Entstummen wiederhergestellt. Kein Firmware-Build, kein Actions-Run, kein Flash und kein Hardwaretest gestartet.


### SCAN – Abbruch während des Abstimmens (12.12.2026)
- Die Abbruchprüfung wurde in den SCAN-Polling-Zyklus verlegt und erfolgt nun bei jedem Durchlauf, auch solange der Empfänger noch auf die nächste Frequenz abstimmt.
- Damit werden Encoderbewegung sowie bereits vorhandene Button-/BLE-/Serial-/TCP-Abbruchanforderungen nicht erst nach einer vollständigen RSSI/SNR-Messung erkannt.
- Bei Abbruch endet der Messlauf kontrolliert; die gemeinsame Aufräumsequenz stellt anschließend die gespeicherte Frequenz und bei SSB den ursprünglichen BFO samt Bandkalibrierung wieder her, bevor entstummt wird.
- Bereits vollständig gemessene Punkte bleiben als Teilergebnis verfügbar. Bei Abbruch vor dem ersten Messpunkt bleibt die Anzahl der gültigen Punkte 0.
- Statische Ablaufprüfung und erneutes Abrufen der Quelldatei durchgeführt. Kein Build, Actions-Run, Flash oder Hardwaretest.


### SCAN-Grafik – Frequenzskalierung geprüft (12.12.2026)
- `drawScanGraphs()` in `ats-mini/Draw.cpp` wurde mit Max Arnolds Original verglichen.
- Die lokale Darstellung rechnet mit den receiver-nativen Einheiten statt Hz: AM/SSB in kHz und FM in 10-kHz-Einheiten. Die lokale Division durch 10, der 10-Einheiten-Tickabstand und die Abfrage der Messpunkte entsprechen rechnerisch dem upstream-Modell mit 10-kHz-Ticks für AM/SSB bzw. 100-kHz-Ticks für FM.
- Der Mittelpunkt-/Marker-Offset berücksichtigt den Frequenzrest und positioniert die aktuelle Frequenz in der Mitte. Die 41 Grafikspalten decken den sichtbaren Bereich von 20 Ticks links bis 20 Ticks rechts ab; der breitere Messlauf liefert dafür Datenpunkte.
- Bandgrenzen werden beim Zeichnen berücksichtigt. RSSI/SNR werden nur aus abgeschlossenen SCAN-Daten gelesen; bei fehlenden Daten liefern die Getter 0.
- Ergebnis: Keine Änderung an `Draw.cpp` erforderlich; die bestehende Skalierung ist für den lokalen Schritt 10 konsistent. Die Grafik wird weiterhin ausschließlich im Default-Layout bei `CMD_SCAN` gezeichnet.
- Statische Prüfung, Vergleich mit upstream und frischer Abruf der relevanten Quelldateien. Kein Build, Actions-Run, Flash oder Hardwaretest.

### SEEK / SCAN – Bildschirmablauf korrigiert (13.12.2026)

- SEEK (vorheriger Versuch): `doSeek()` setzte `currentCmd = CMD_NONE`, um das SEEK-Popup zu verlassen. Dadurch wurde jedoch auch der SEEK-Modus beendet; weitere ungedrückte Encoderbewegungen liefen anschließend über `doTune()` statt erneut über `doSeek()`. Diese Zeile wird im Korrekturschritt entfernt.
- SCAN: `clickScan()` verlässt vor der Fortschrittsanzeige den Menü-Zustand, zeigt das saubere Default-Radiolayout und zeichnet nach dem synchronen Scan erneut vollständig.
- SCAN-Renderer: `Draw.cpp` nimmt `CMD_SCAN` ausdrücklich von der allgemeinen Radio-Menü-Popup-Behandlung aus. Damit kann `Layout-Default.cpp` den Graphen tatsächlich zeichnen; zuvor war dieser Pfad durch den frühen Popup-Return unerreichbar.
- Betroffene Dateien: `ats-mini/ats-mini.ino`, `Menu_german.cpp.src`, `Menu_english.cpp.src`, `Menu_italian.cpp.src`, `Draw.cpp`.
- Noch nicht gebaut und nicht auf Hardware getestet. Nutzer startet den Build manuell; Ergebnis steht aus.


### SEEK – Korrektur: SEEK-Modus aktiv halten (13.12.2026)
- Ursache des gemeldeten Fehlers: Die lokale Zeile `currentCmd = CMD_NONE` in `doSeek()` beendete den SEEK-Befehl bereits bei der ersten Encoderbewegung. Der nächste Drehimpuls wurde dadurch als normales Tuning (`doTune()`) verarbeitet.
- Korrektur auf `development`: Nur diese lokale Zeile samt Popup-Kommentar entfernt. `currentCmd` bleibt während SEEK aktiv; die Hauptschleife kann ungedrückte Encoderbewegungen weiterhin an `doSeek()` leiten. `uiLayoutIdx = UI_DEFAULT`, AM/FM-Hardware-Suchlauf, SSB-BFO-Schritte, Schedule-Seek und Abbruch-/Frequenzabgleich bleiben unverändert.
- Wichtige Referenzklärung: Max Arnolds Original v2.42 beendet `CMD_SEEK` in `doSeek()` nicht. Das SEEK-Popup bleibt Teil des Stock-UI. Ein unsichtbarer Suchlauf bei gleichzeitig aktivem SEEK ist daher eine separate UI-Aufgabe und wird nicht durch globales Löschen von `currentCmd` gelöst.
- SCAN-Dateien und SCAN-Logik wurden in diesem Korrekturschritt nicht geändert.
- Kein Build, kein GitHub Actions-Run, kein Flash und kein Hardwaretest gestartet. Nutzer startet den Build manuell; Gerätetest steht aus.


## Nutzer-Statuskorrektur – Decoder, Speaker-Menüs und Spectrum (13.12.2026)
- **Decoderbetrieb:** Der Nutzer bestätigt, dass die Decoder nach den vorgenommenen Änderungen insgesamt stabil laufen. Dieser aktuelle Geräte-Status ersetzt ältere offene Testvermerke, soweit sie den inzwischen stabilen Decoderbetrieb betreffen. Keine erneute Änderung an Decoder-DSP/Audio-Pfaden ohne konkreten neuen Fehler.
- **Speaker ON/OFF:** Die separaten Speaker-ON/OFF-Menüeinträge sind aus den aktiven Decoder-Actions-Menüs ausgeblendet/entfernt. Die bisherigen Handler bleiben im Quellcode in `#if 0`-Blöcken erhalten und können bei Bedarf wieder aktiviert werden. Das ist absichtlich kein Entfernen der internen Mute-/AMP-Steuerung: interne Preview-/Restore-Abläufe und der Decoder-Audio-/Capture-Pfad bleiben davon unberührt. Laut Nutzer ist dieser Menüstand bereits umgesetzt.
- **Punkt 5 / Multi Spectrum:** Multi Spectrum mit den vorhandenen Ansichten RIDGE 3D, FILLED und NEON BARS ist bereits im Projekt integriert. Nicht als neue offene Implementierungsaufgabe behandeln; nur bei einem konkret gemeldeten Fehler wieder anfassen. Der hier dokumentierte Nutzerhinweis bestätigt das Vorhandensein, nicht automatisch jeden einzelnen Hardware-Stabilitätstest.
- **Separates Audio-FFT-Testlayout / spezieller Wasserfall:** Diese ältere, eigenständige Idee ist weiterhin ein späterer Prototyp und nicht mit Multi Spectrum gleichzusetzen. Gewünscht war eine Darstellung mit schmalen weißen Peaks, sehr schneller Reaktion und weichem Abfall; zusätzlich sollte demoduliertes FM-Audio untersucht werden. Vor Umsetzung den realen vorhandenen Audio-Datenpfad prüfen und vorhandene Samples verwenden; ausdrücklich keinen zweiten ADC-Capture starten und keine Decoderpfade verändern.
- **Videoanalyse:** Frühere ATS-Mini-Gerätevideos wurden gemeinsam zur Beurteilung und Verfeinerung des Multi-Spectrum-Layouts herangezogen; die daraus entstandenen späteren Designentscheidungen sind in diesem Handoff unter „Multi Spectrum implementation update“ festgehalten. Ein konkreter Videodateiname bzw. eine separate Videoablage ist in der aktuellen Dokumentation nicht verzeichnet.
- **Begriffsabgrenzung:** „Decoder-Waterfall“ (FT8/FT4-Decoderansicht) und der geplante Audio-FFT-Testprototyp sind zwei verschiedene Themen. Die Aussage, dass ein Decoder-Waterfall noch nicht implementiert ist, wird durch den Audio-FFT-Prototyp nicht aufgehoben.


## SEEK / SCAN – tatsächliche UI-Korrektur (13.12.2026)

**Korrektur der vorherigen Handoff-Einträge:** Die frühere Aussage, beide optischen Aufgaben seien bereits umgesetzt gewesen, war falsch. Der Ausschluss von `CMD_SEEK` in `drawScreen()` allein reichte nicht aus: Das aktive Radio-Layout ruft weiterhin `drawSideBar()` auf, und dort wurde noch `drawSeek()` mit dem großen „SUCHE – STANDARD“-Fenster gezeichnet. Die frühere kompakte SCAN-Funktion war vorhanden, entsprach optisch aber noch nicht der gewünschten Gestaltung.

### SEEK – Seitenleisten-Grafik ausblenden
- In `drawSideBar()` der drei Sprachvorlagen DE/EN/IT wird für `CMD_SEEK` keine Seitenleisten-Grafik mehr gezeichnet.
- `CMD_SEEK` bleibt vollständig aktiv. `doSeek()`, die Encoder-Zuordnung, der Hardware-Suchlauf, SSB-/Schedule-Verhalten und die Abbruchlogik wurden nicht verändert.
- Das Radio-Layout bleibt dadurch sichtbar, während SEEK weiterhin über den Encoder bedient wird.

### SCAN – Fortschrittsfenster an Lautstärke-Design angeglichen
- `drawScanningPopup()` in `ats-mini/Draw.cpp` wurde optisch überarbeitet: kompaktes Overlay mit schwarzem/dunklem Hintergrund, cyanfarbener Außenkontur und Akzentleiste, blauer Innenkontur/Trennlinie sowie dunkler Innenfläche für „SCANNING… / PLEASE WAIT“.
- Das Fenster wird direkt über das bestehende Radio-Layout gezeichnet; es ersetzt nicht den gesamten Bildschirm.
- `clickScan()`, Scan-Engine, Messwerterfassung, RSSI/SNR, Frequenzschritte und Diagramm wurden nicht geändert.

### Geänderte Dateien und Commits
- `ats-mini/Draw.cpp` – SCAN-Overlay: Commit `b279cf3c8c90b7e7217b0f9cd5d170ba34fb4591`.
- `ats-mini/Menu_german.cpp.src` – SEEK-Seitenleiste: Commit `f61db6e2fd73aeb28151e7442178ab1ca29c8b89`; anschließende Kommentarformat-Korrektur: `4a31068ddaac14d378170df2914507f383013be7`.
- `ats-mini/Menu_english.cpp.src` – SEEK-Seitenleiste: Commit `52ebde28a2667a97eaaeb6d5e7cd654998b9f345`; anschließende Kommentarformat-Korrektur: `238fbe43fe780c5fbfab4a115afe131ab17f361d`.
- `ats-mini/Menu_italian.cpp.src` – SEEK-Seitenleiste: Commit `4ffe215987ac8c71c9542fd45950e7663e0f7dca`; anschließende Kommentarformat-Korrektur: `cf1c54c132943ba77dcf4a33e58013f34f07877c`.
- Die frühere reine Deklarations-/Formatkorrektur in `ats-mini/Draw.h` bleibt separat dokumentiert: Commit `60534254c6d93ad63398254e2c7f9bea2502aa4b`. `Draw.h` war für die jetzige UI-Korrektur nicht zu ändern.

### Verifikation und offener Test
- Alle vier geänderten Quellvorlagen/-dateien wurden nach den Commits erneut von `development` abgerufen. Die SEEK-Seitenleisten-Aufrufe sind in DE/EN/IT entfernt; die neue SCAN-Zeichenfunktion ist im aktuellen `Draw.cpp` vorhanden.
- Statische Quellprüfung durchgeführt; kein Firmware-Build, kein GitHub-Actions-Run, kein Flash und kein Gerätetest durch ChatGPT gestartet.
- **Nächster Schritt:** Nutzer baut manuell und prüft am ATS Mini V4: (1) SEEK: Radio-Layout bleibt sichtbar und Suchlauf/Encoder funktionieren weiter; (2) SCAN: kompaktes Fortschrittsfenster ist gut lesbar und das Layout bleibt erkennbar.
- Ausschließlich Branch `development`; `main` blieb unangetastet.


## SEEK / SCAN – Gerätetest bestätigt (14.12.2026)
- Der Nutzer hat den aktualisierten Firmwarestand auf dem ATS Mini V4 getestet und bestätigt: **„es funktioniert alles richtig gut“**.
- Damit sind beide UI-Aufgaben – SEEK ohne störende Seitenleisten-Grafik bei weiterhin aktiver Encoder-/Suchfunktion sowie das kompakte SCAN-Fortschritts-Overlay – vom Nutzer auf dem Gerät erfolgreich bestätigt.
- Status: **Implementierung und Gerätetest abgeschlossen.** Keine weiteren Änderungen an SEEK-/SCAN-Logik erforderlich, solange kein neuer Fehler gemeldet wird.
- Kein zusätzlicher Build oder GitHub-Actions-Run durch ChatGPT gestartet. `main` blieb unangetastet.


## Wetterbericht und Mondkalender – Portierung / Integration (14.12.2026)

### Wetterbericht
- Die bereits vorhandene Wetter-Portierung wurde erneut gegen den aktuellen Stand geprüft: Menüeintrag in DE/EN/IT, `CMD_WEATHER`-Routing, Anzeige, Makefile-Wildcards und PLZ-Konfiguration in der WLAN-Weboberfläche (`/config`) sind vorhanden.
- Die PLZ wird über `weatherpostal` gespeichert und von `WeatherService` beim Öffnen geladen. Ohne gültige fünfstellige PLZ wird kein Netzwerk-Worker gestartet; die Anzeige erklärt den Konfigurationsweg.
- Der Wetter-Worker startet bedarfsweise beim Öffnen der Wetterseite. Beim Verlassen fordert `stop()` den kooperativen Abbruch an und wartet auf das Worker-Ende. HTTP-Aufrufe haben 3-s-Timeouts; `http.end()` wird auf den geprüften Antwort-/Fehlerpfaden aufgerufen. Lokale Request-Strings und temporäre Objekte werden beim Verlassen des Worker-Scopes freigegeben.
- Die Wettertexte sind in Deutsch, Englisch und Italienisch vorhanden. Die Wetterfunktion ist weiterhin **nicht auf dem ATS Mini V4 gebaut oder getestet**; Quellcode-Prüfung ersetzt keinen Gerätetest.

### Mondkalender
- Die Berechnung aus `firetvstick2k2-afk/Mini_OS`, Branch `dev/first-build-preparation`, `firmware/ats-mini-os/src/system/MoonCalendar.cpp/.h`, wurde in `ats-mini/src/moon/` übernommen.
- Die originale synodische Monatsberechnung, Phasenklassifikation, Mondalter- und Beleuchtungsberechnung sowie die Ermittlung der nächsten Neu- und Vollmondtermine bleiben erhalten.
- **Behobener Datumsfehler:** Ein Vollmond-/Neumondereignis, das auf den heutigen lokalen Kalendertag fällt, wird nicht als „nächster“ Termin angezeigt. Der Termin wird auf den darauffolgenden Mondzyklus verschoben. Das gilt auch, wenn das Ereignis heute erst später am Tag stattfindet. Die Tagesprüfung verwendet den in ATS Mini konfigurierten UTC-Offset (`getCurrentUTCOffset()`).
- Anzeige: aktuelle Phase, Mondalter, Beleuchtung in Prozent, nächster Vollmond und nächster Neumond mit Datum/Uhrzeit. Übersetzungen sind in DE/EN/IT ergänzt.
- Die Mondberechnung ist rein lokal und benötigt keinen Worker. Sie wird beim Öffnen bzw. manuellen Aktualisieren ausgeführt; beim Verlassen wird der Snapshot zurückgesetzt. Es bleibt kein Hintergrunddienst aktiv.
- Der Eintrag „Mondkalender“ wurde im Menü PROGRAMME ergänzt; bestehende Einträge bleiben in ihrer Reihenfolge erhalten. Menüführung, Zeichnen, Long-Press-Exit und Makefile-Einbindung sind ergänzt.

### Verifikation und nächster Schritt
- Quelländerungen liegen ausschließlich auf `development`. `main` blieb unangetastet.
- Statische Quellprüfung und erneutes Abrufen der geänderten Dateien durchgeführt. **Kein Build, kein GitHub-Actions-Run, kein Flash und kein Gerätetest durch ChatGPT gestartet** (Build-Minuten bleiben unberührt).
- Nutzer baut manuell und testet am ATS Mini V4: Wetterseite öffnen/PLZ/WLAN prüfen, Wetterseite verlassen und Worker-Stopp kontrollieren; Mondphase und Termine prüfen, insbesondere den Fall, dass Vollmond oder Neumond auf den heutigen Kalendertag fällt.
