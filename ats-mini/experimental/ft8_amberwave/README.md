# Experimental FT8 decoder — Amberwave research copy

This directory is an isolated research copy. The production decoder under
`ats-mini/src/ftx/ft8_lib/` is the protected reference implementation and
must not be edited as part of this experiment.

## Contents

- The supporting `common/` and `fft/` files are copied from the current ATS MINI
  FT8 library as a starting point.
- The files under `ft8/` are copied from
  `reference/amberwave/libraries/ft8_lib/src/ft8/`.
- This snapshot is intentionally outside PlatformIO's normal `src/` tree and
  is not linked into the firmware yet.

## Important integration constraints

Amberwave's FT8 sources are not a drop-in replacement for the current decoder.
They introduce a nibble-packed waterfall layout (`WF_NIBBLE`), ESP32-specific
byte access helpers, an external `g_ft8_dspFrame` scratch buffer, additional
AP-decoding APIs/status fields, and modified LDPC internals. These must be
adapted and namespaced in this experimental copy before it can be compiled
alongside the original decoder.

## Non-negotiable safety rule

Do not modify the production FT8 files in `ats-mini/src/ftx/ft8_lib/`.
The experimental decoder must use separate symbols, state, and buffers.
