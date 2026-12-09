# Experimental FT8 decoder — faithful Amberwave source copy

This directory is an isolated research and integration copy. The production
decoder under `ats-mini/src/ftx/` is the protected baseline and must not be
edited as part of this experiment.

## Source provenance

- `ft8/`: copied byte-for-byte from
  `reference/amberwave/libraries/ft8_lib/src/ft8/`.
- `common/monitor.c` and `common/monitor.h`: copied from the Amberwave
  upstream repository, including its `WF_NIBBLE` waterfall implementation
  and ESP32 memory-allocation helpers.
- `fft/`: Amberwave's modified KISS FFT implementation, including the
  generated `kiss_fft960_tables.h` used for the 960-point real FFT.
- The unchanged supporting files and license notices are retained alongside
  the copy. Upstream Amberwave source: https://github.com/hoanb1/amberwave
- Amberwave FT8 library notes are archived in
  `reference/amberwave/libraries/ft8_lib/README.md`.

## Important integration state

This is a faithful source snapshot, **not yet the compiled second decoder**.
It is intentionally outside the production `src/ftx/` source glob. The next
integration stage must give every C/C++ symbol, global, state object and scratch
buffer a separate experimental identity before compiling both decoders into
one firmware. In particular, Amberwave's `g_ft8_dspFrame`, `ftx_*` APIs,
waterfall representation and FFT symbols must not collide with the baseline.

## Comparison rules

1. Keep `ats-mini/src/ftx/` unchanged.
2. Preserve Amberwave optimizations as-is wherever the ATS-MINI ESP32-S3
   target permits.
3. Make only required ATS-MINI interface, memory and namespacing adaptations;
   record each one explicitly.
4. Do not mix in additional local algorithm optimizations before the first
   A/B comparison.
5. Compile and test the experimental path independently before adding a menu
   selector or running both decoders against the same captured audio.

## License

The Amberwave FT8 library is MIT licensed; KISS FFT carries its own BSD
license notices. Retain all notices in this experimental copy and re-check
the upstream license files before redistribution.


## Experimental monitor isolation

- `common/ExperimentalMonitor.h` and `common/ExperimentalMonitor.cpp`
  are the Amberwave monitor implementation in an isolated C++ translation
  unit for the ATS-MINI experimental path.
- Its monitor types and public entry points use the
  `experimental_monitor_*` namespace; the baseline `monitor_*` API remains
  separate and unchanged.
- The algorithm body is preserved; only public symbol names and include
  paths are adapted. This source-isolation step is not yet proof that the
  experimental decoder links or runs on hardware.
- The experimental decoder must use these APIs explicitly before this monitor
  is part of the firmware build. Keep the baseline monitor unchanged.
