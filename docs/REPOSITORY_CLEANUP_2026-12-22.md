# Repository-Bereinigung – 22.12.2026

## Anlass
Bei der Gegenprüfung zwischen dem modularen Zielprojekt Galaxy-OS und dem Referenzrepository `ats-mini-dev` wurde festgestellt, dass am 22.12.2026 Galaxy-OS-Arbeiten versehentlich im Referenzrepository `firetvstick2k2-afk/ats-mini-dev` auf `development` gelandet waren.

## Rücknahme
- [x] Nicht-blockierenden WLAN-Lifecycle aus `ats-mini/Network.cpp` entfernt und den Dateiinhalt auf den Stand vor dem versehentlichen Commit `b00b4c1cd2bc744d4aac7f44cc14cf8c62405a9d` zurückgesetzt.
- [x] Veraltete `WiFiMulti`-Bereinigung ebenfalls rückgängig gemacht; der Referenzcode entspricht wieder dem Stand vor der Galaxy-OS-WLAN-Änderung.
- [x] Galaxy-OS-bezogene WLAN- und NTP-Notizen aus `DEVELOPMENT_HANDOFF.md` entfernt.
- [x] Bereits zuvor zurückgesetzte NTP-Codeänderungen in `ats-mini/Network.cpp` und `ats-mini/ats-mini.ino` bleiben zurückgesetzt.
- [x] `main` und andere Branches wurden nicht verändert.

## Betroffene versehentliche Änderungen
- WLAN-Code: `b00b4c1cd2bc744d4aac7f44cc14cf8c62405a9d`
- Entfernung des alten WLAN-Pfads: `ec8f5bd087ba936abe108762db0bb4f9e699e9bc`
- WLAN-Dokumentation: `ca21bb73f703c7013a749f94235c620739dea2b4`, `934cb63560062ebe2065b5bd42621255dd95def0`
- NTP-Code/Dokumentation: `16efa57f0720cce7da68bbbb465620f6b8343a98`, `b6b3fdb735464ce3b5de080d213bdb0fe36d8dd6`, `1fb7cbb2ebb47ad9c6b789716096538a8c55ee5b`, `9de1093502d1c906a43da28c53984f5988d9a94c`, `0363b88ab36f1a026ea8e6fdde031740d417a478`, `f1767034141401b0e9cedaf792f6d06642f67c68`

## Wiederherstellungs-Commits
- [x] WLAN-Code auf den vorherigen Referenzstand zurückgesetzt: 92da7422009ff19c3b86712a7a99e632eb20e7b3
- [x] Galaxy-OS-Fremdnotizen aus dem Referenz-Handoff entfernt: 2b23b955e169b344f656af4d4db2cf9604d5e0dc

## Grenzen / Status
- Diese Bereinigung betrifft nur `ats-mini-dev` auf `development`.
- Frühere, bereits vor dieser Fehlzuordnung vorhandene ATS-Mini-Arbeiten bleiben erhalten.
- Keine Builds, GitHub Actions, Flash-Vorgänge oder Hardwaretests gestartet.
- Galaxy-OS bleibt das Zielprojekt. Die dortige Umsetzung ist separat im Zielrepository zu prüfen und fortzuführen.
