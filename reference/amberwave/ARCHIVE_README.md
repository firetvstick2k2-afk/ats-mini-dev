# Amberwave source reference archive

This directory contains a source snapshot copied from:

- Upstream: https://github.com/hoanb1/amberwave
- Upstream branch: `main`
- Snapshot date: 2026-12-08
- Upstream license: MIT (see `LICENSE`); the FT8 library has its own license file under `libraries/ft8_lib/LICENSE`.

The snapshot is for offline study and comparison only. It is not part of the ATS Mini build and must not be added to the firmware Makefile or include paths by accident.

## Included source groups

- `ats-mini/CwDecoder.*` — CW decoder
- `ats-mini/RttyDecoder.*` — RTTY decoder
- `ats-mini/Sstv*` — SSTV receive/decoder/automatic detection
- `ats-mini/Wefax*` — weather fax / WEFAX
- `ats-mini/NavtexDecoder.*` — NAVTEX
- `ats-mini/Ft8*` — FT8 support modules
- `libraries/ft8_lib/` — FT8 codec/library sources and its own license/readme

This is a selected decoder-focused snapshot, not a complete mirror of the Amberwave repository. Some modules may depend on additional upstream files that are not included here. Before porting anything, inspect the full dependency graph, hardware/audio interfaces, build flags, and license obligations. Keep all reference files unchanged; implement any ATS Mini adaptation in separate project files.

Upstream source and project remain authoritative: https://github.com/hoanb1/amberwave
