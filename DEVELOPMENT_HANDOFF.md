# ATS Mini Development Handoff

## Cleanup – 2026-12-11
- Removed the JS8 source module and JS8-specific Makefile configuration from `development`.
- Repository remains MIT-oriented; no JS8Call/GPL component or JS8-specific implementation reference is retained in the current handoff.
- Independent decoder work and later changes are preserved. Backup branches remain untouched.
- This cleanup does not establish JS8 as the cause of the FT8/FT4 speaker-mute/ADC issue; hardware verification remains pending.
- No build, GitHub Actions run, flash, or hardware test was started.



Last updated: 2026-12-09 — Amberwave FT8 now has an independent screen command, UI controller and menu/input routing on development; firmware build and device validation pending.
Repository: https://github.com/firetvstick2k2-afk/ats-mini-dev
Active branch: `development` only. Never modify `main` unless the user explicitly says “Bitte Main überschreiben”.
Current development HEAD at handoff update: see current GitHub branch ref.

## Amberwave FT8 four-view UI port — 2026-12-09

- User-approved target: preserve the independent Original FT8 decoder and provide the Amberwave engine with four native views: SPLIT, WATERFALL, LOG, MAP. Keep decoder/UI/settings/data isolated; prioritize stability and upstream parity.
- Upstream source pinned for review: `hoanb1/amberwave` commit `d0432971ad00b7cd3ffe877794bb8151ca4905f3`. Its `Layout-FT8.h` defines the four view IDs (0–3); its renderer implements the four layouts. Upstream root LICENSE is MIT; preserve the copyright/license notice with any copied substantial source.
- The target Makefile includes `src/ftx/*.h` and `src/ftx/*.cpp`; new top-level FTX modules are discovered automatically. Do not edit `src/ftx/FtxUi.cpp` (protected after the stable rollback) or the Original decoder/library.
- First isolated integration artifact committed: `ats-mini/src/ftx/AmberwaveFtxPresentation.h` in commit `cf09849f08dce751eaeecb5842336e5bd923a6a6`. It copies the selected service's published decoded messages, waterfall, audio level and decoder counters into a presentation-only snapshot. It does not own, start, stop, or mutate decoder state.
- The adapter is groundwork only: no four-view renderer, map data, UI event routing, persisted Amberwave settings, or menu integration has been added yet. The adapter has not been compiled. GitHub Actions lookup for the adapter commit currently returned no runs; do not claim a green build.
- Follow-up source inspection on 2026-12-09 confirmed every adapter API it calls is public in `FtxDecoderService.h`: `kResultCapacity`, `copyResults`, `copyWaterfall`, `audioLevel`, slot/block counters, `decoderBlocks`, `decoderMaxBlocks`, `decoderCollecting`, and `active`. This is source-level API validation only, not compilation.
- The current `FT8 WATERFALL` menu item still calls `ftxUiOpen(..., FtxEngine::Experimental)` and sets `CMD_FTX_DECODER`; therefore it is not yet a separate Amberwave UI. Safe integration path identified: allocate a distinct command value after `CMD_MORSE_REMOTE` (currently `0x4F00`), add an independent Amberwave UI module, route menu item 5 to its open function, and add separate Draw/main-loop input/tick/exit dispatch. Leave `FtxUi.cpp` unchanged. The existing `sharedAudioCapture()` can be reused as the low-level ADC producer while the new screen owns a separate `FtxDecoderService` instance; avoid starting a second ADC sampler on GPIO 11.
- The adapter calls only public `FtxDecoderService` snapshot/getter APIs. Next work: validate adapter compilation, then implement the independent renderer and view state in new `Layout-*.cpp/.h` modules and route the Amberwave selection without touching `FtxUi.cpp`. Review all three menu language templates together if menu routing needs changes.
- First renderer milestone committed on 2026-12-09: `ats-mini/src/ftx/AmberwaveFtxLayout.h/.cpp` (`f9a934f` and `eac03ed`). It provides isolated SPLIT, WATERFALL, LOG, and MAP view selection/rendering from the adapter snapshot. MAP plots decoded Maidenhead locators on a simple graticule. This is a first-pass native renderer, not yet a full-fidelity upstream Amberwave port: exact upstream palette/scale/controls, persisted settings, locator/database enrichment and action overlay remain open.
- The renderer is not yet wired to `Draw.cpp`, menu selection, or the main input loop; no new screen command has been allocated yet. `FtxUi.cpp` remains untouched. No firmware compile, Actions run, flash, or device validation has been performed for these renderer commits.
- The current service's waterfall API is a copied snapshot; the view layer must keep all expensive drawing and map work on the UI/main task and avoid blocking the audio/decoder worker.

- Independent UI-controller milestone committed on 2026-12-09: added `ats-mini/src/ftx/AmberwaveFtxUi.h/.cpp`. The module owns a separate `FtxDecoderService` instance configured for `FtxEngine::Experimental`, subscribes to the existing `sharedAudioCapture()` producer (no second GPIO11 sampler), snapshots published messages/waterfall, and controls the independent four-view layout. It uses UTC synchronization, stops/restores the configured network mode on entry/exit, and restores the speaker mute/amplifier state without changing the user's volume.
- Allocated `CMD_AMBERWAVE_FTX = 0x5000`. The `FT8 WATERFALL` menu entry now opens this independent screen; `FT8 ORIGINAL` remains routed through the existing `CMD_FTX_DECODER` and `FtxUi.cpp`. Added separate draw, encoder rotate, click/actions, tick and long-press exit dispatch. Actions overlay offers NEXT VIEW, EXIT and BACK. German, English and Italian menu templates were updated together.
- Source-level integration checks on 2026-12-09 confirmed all three menu templates include and route the new UI, Draw/main-loop dispatch contains the new command handlers, the command is defined, and `FtxUi.cpp` retains its protected pre-A/B blob SHA `908b70a911548314ffd85d7e64bac8e5958030e0`. These checks are not a compiler or runtime test.
- **Not yet verified:** firmware compilation, GitHub Actions, flash, display rendering, decoder reception, menu interaction or device-level audio/network restoration. No build was started by this change. The new controller and the first-pass renderer must be compiled and tested on the ATS Mini before treating the Amberwave UI as working.

## Binding current task — Multi Spectrum

- Multi Spectrum is an additional selectable UI layout at index 9. Existing layout indexes and the fresh-install default (TEF6686, index 5) remain unchanged.
- New modules: `ats-mini/MultiSpectrumCapture.h/.cpp`, `ats-mini/Layout-MultiSpectrum.cpp`, and the already isolated `AudioDisplayControl.h/.cpp`.
- Multi Spectrum uses its own capture task, ADC reads, sample frame, spectrum analyzer and history buffer. It does **not** use, subscribe to, or modify `AudioCaptureService`.
- FT8/FT4 decoder, DSP, decoder service, FFT libraries, CW/RTTY decoder implementations and all shared decoder interfaces remain strictly off-limits. No files in those decoder paths or `src/audio/AudioCaptureService.*` were changed in this feature.
- Multi Spectrum's top bar is HOME, VOLUME, SPECTRUM, X. Press encoder to enter selection (HOME initially), rotate to move, press to activate. SPECTRUM cycles 3D Ridge → Filled → Neon Bars → exit to the previous radio layout. VOLUME opens the existing volume control. HOME exits Multi Spectrum before opening the main menu; closing the menu manually or by timeout returns to the normal radio layout. X exits directly.
- Multi Spectrum capture is currently disabled for `LILYGO_SI473X` builds because GPIO 11 is used by that board's display interface. The target standard ESP32-S3 Mini Dev uses the dedicated GPIO 11 audio input.
- Documentation updated in `docs/source/development.md`; Towncrier fragment: `changelog/+multi-spectrum.added.md`.
- Host-side controller logic was exercised with a standalone C++ test harness. This is not a firmware compile or hardware test.
- **No firmware compile, prek check, GitHub Actions run, flash, or hardware test has been performed.** User starts the Run and reports its result. Do not claim the feature is build-verified or device-verified yet.

## Binding menu-language parity rule (2026-12-07)

- Every menu change must be applied to **all three** source templates in the same development change: `ats-mini/Menu_german.cpp.src`, `ats-mini/Menu_english.cpp.src`, and `ats-mini/Menu_italian.cpp.src`.
- The three templates must remain structurally and behaviorally identical: same menu entries, ordering, item counts, indices, submenus, command routing, encoder/click handling, guards, and back-navigation. Only user-visible strings may differ by translation.
- Never implement or expose a menu feature in only one language. Do not treat the currently narrowed OSPI-DE routine build matrix as permission to omit EN/IT source updates; all three language files remain maintained even when only German is built for routine testing.
- For every menu feature, review the three templates together before committing and record parity/source review in this handoff. If a language-specific build is not part of the current CI matrix, state that explicitly rather than implying it was compiled.

## RF-Monitor initial port — 2026-12-07

- Added a dedicated RF-Monitor submenu below `PROGRAMME/PROGRAMMES/PROGRAMMI` in all three menu templates: `Menu_german.cpp.src`, `Menu_english.cpp.src`, and `Menu_italian.cpp.src`. All three have the same five programme rows (Decoder, RF Monitor, HF Bandmonitor, FM-DX, Back) and four RF submenu rows (RF Waterfall, Signal History, Band Monitor, Back); only labels are localized.
- Added isolated `RfMonitor.cpp/.h` and wired it into the Makefile, drawing dispatch, and main-loop encoder/button/tick handling. It uses the existing SI473x receiver and ATS frequency/restore APIs; it does not change the global radio tuning implementation or other layout files.
- Initial RF views follow the phys1cs r0.13 visual language and signal palette: RSSI/SNR history (200 ms sampling, 60-second view), frequency waterfall, and minute-column band monitor (300-minute history). The sweep uses the existing receiver's tune/status/RSSI APIs, temporary mute, and explicit carrier/BFO restoration. Waterfall/BandMonitor now also have the upstream four sweep speeds (Detail/Balanced/Fast/Turbo), three span choices, per-speed settle delays, and the two-field settings overlay. Applying changed settings recenters on the selected cursor frequency and clears the old image/history. Signal History follows the upstream short-click clear / long-click pause behavior.
- The RF screen also bypasses the post-draw Eco-Waterfall frame overlay so that the monitor graph retains the full sprite.
- **Verification status:** source changes only. No firmware build or device test has been completed for this port. Run the current OSPI-DE workflow and then test all three tools, speed/span selection, pause/exit, frequency/mode restoration, and existing radio functions. English/Italian source parity was reviewed, but those variants are not in the routine build matrix.

## Non-negotiable project rules

- Work only on `development`; no new branches. Never modify `main` unless the user explicitly says **“Bitte Main überschreiben”**.
- Before changing an existing file, fetch its current GitHub content and Blob SHA.
- Keep both handoff files current at meaningful milestones.
- Preserve MIT licensing. Verify provenance and license compatibility for every new dependency or copied implementation; do not introduce GPL or unclear-origin code.
- Prefer isolated duplicate code for new features over modifying stable shared services.
- User starts ATS firmware builds, GitHub Actions, flashing and hardware tests unless explicitly requested otherwise.
- The latest user-confirmed working baseline before this feature was Build #98; the current development commits are not yet user-validated as a new stable build.

## Historical bugfix: FT8/FT4 logging in offline mode (2026-11-21)
- User-reported issue: FT8 Actions > Logging stayed OFF and could not be enabled.
- Root cause: `ftxLogStart()` rejected offline synchronization and required a valid UTC date; `ftxLogMessage()` also discarded messages without valid UTC. Switching to offline mode additionally stopped and cleared the active log.
- Fixed in commit `4b3a3e8d46e6061235349d15bf4cad9e4bf8d84e`: logging can start without UTC, uses a unique `FT8_UNTIMED` / `FT4_UNTIMED` filename when no date is available, writes unknown timestamps for offline receptions, and remains active across online/offline sync changes.
- Changelog fragment: `changelog/+ft8-offline-logging.fixed.md`.
- Source review only. No compile, GitHub Actions run, or hardware test was performed; user must verify Logging ON, actual file creation, offline reception entries, and online/offline switching on device.

## Working agreement
- Keep this file current after every meaningful feature or code change. Use it as the handoff reference when starting a new chat.
- **Bugfix priority:** when the user reports a bug during planned feature work, pause the roadmap and handle that bug first; after the fix, resume the currently agreed decoder/layout task.
- New features must be isolated from existing features wherever practical. If implementing a feature would require changing shared feature-specific logic, duplicate that logic into a new module/state/handler for the new feature rather than refactoring the established feature.
- Preserve Dual RX, existing Web Spectrum behavior, Clean Layout and especially Layout-TEF6686 unless a change is explicitly required.
- Shared low-level radio/scanning primitives may be reused only after checking their side effects and compatibility.
- Branch policy (user-confirmed 2026-11-21): use only `development` for all development. Do not create feature/test branches. The user intends to keep only `main` and `development`; old branches are not sources for recovery/merging—if something is needed later, recreate it in `development`.
- Main-branch rule (latest explicit user instruction): never modify `main` unless the user explicitly says “Bitte Main überschreiben”. No automatic promotion, even after a successful feature.
- Build workflow: pushes to `development` trigger the OSPI-DE BIN build; `workflow_dispatch` remains available. Do not claim a build/device test passed unless verified.

## Previous task: native VHF Spectrum Scanner
### Intended user experience
1. Main menu has XXL `SPECTRUM` category.
2. Spectrum submenu has `VHF Spectrum` and `ALL Band Spectrum`. The all-band item is a future implementation and must not accidentally start the VHF scan.
3. VHF scanner asks for start frequency and end frequency sequentially with its own keypad/input flow.
4. Valid range: 88.00–108.00 MHz, end frequency strictly greater than start.
5. Invalid input shows an error and does not start scanning or change the receiver.
6. Show a visible “SCANNING SPECTRUM” status/range before the sweep.
7. Show graph; encoder rotation selects a point, short click accepts the selected frequency and exits.
8. Cancel exits cleanly and should not tune/change the receiver as a side effect.
9. Match the dark-blue/cyan/green TEF6686 visual style.

### Isolation requirements
- Do not alter Dual RX's `dualRxSetupStage`, keypad functions, or click behavior to implement the scanner.
- Do not reuse `CMD_FREQ_KEYPAD` for the scanner. Add a dedicated scanner-input command/state and separate keypad handling/drawing, ideally in scanner-specific module(s).
- Existing `FreqKeypad.cpp/.h` is used by radio tuning and Dual RX. Treat it as protected.
- Existing web scan engine is in `Scan.cpp`; the native VHF scanner now uses a separate private sample buffer and sweep implementation in `SpectrumScanner.cpp` to avoid overwriting web scan results.
- `Network.cpp` should not be changed unnecessarily; existing web-spectrum functionality must remain intact.
- Scanner code must explicitly prevent the `ALL Band Spectrum` menu item from invoking the VHF scan until all-band support is implemented.

### New UI requirements confirmed on 2026-10-28
- VHF Spectrum keypad must visually match the existing native frequency keypad: same compact black panel, blue double frame, frequency field, fixed-position FM indicator, 4x4 key geometry, cyan selection state, and font treatment.
- VHF keypad is FM-only and MHz-only. No selectable modulation control and no kHz toggle. The FM indicator and MHz key are fixed informational/entry labels, not mode/unit switches.
- Future ALL Band Spectrum keypad must be a separate mode: offer only USB, LSB, AM (no FM) and allow kHz entry only (no MHz). Do not implement or expose these options on the VHF keypad.
- The native VHF keypad drawing function was updated in commit `4414b3ccb32d93a313916a2ec1237cfa47232afe` to use the existing keypad's geometry/colors/fonts and fixed FM/MHz labels. This is source-only; no build or device test has been run.
- The VHF keypad close button label was aligned with the existing keypad (`CLOSE`) in commit `9a4d9c2fbda1796ed48e7e301c9c2a9b843aafd5`.
- Native scanner tuning finds an FM band that covers the requested range, configures FM before the sweep, and restores the previously selected band/frequency/mode/BFO after scanning. Accepting a graph point explicitly switches to the FM band covering that frequency. Graph long-press exits without tuning. Commits: `827091d16d4f46625f5ad989e7a3ebb3bccc5305`, `42f34a90788a0c6f5d971ad76174f29323873381`, `0cae2833afec6acf20bb44e3740996af079a11b1`, `d7b79986eeab993828456faf633750e4769cf07b`.
- Native VHF Spectrum now has its own 201-point RSSI/SNR sample buffer and isolated sweep loop in `SpectrumScanner.cpp`; it no longer uses or overwrites the Web Spectrum's `Scan.cpp` sample buffer. The native loop keeps its own data and tunes the shared physical receiver only while scanning. Commits: `ff0ed62319b51e75ccf2e509808491abd9216a2a`, `5e55a3ae099c768afdd9b153ab547a0d9c6a3fe3`, `dca1574dd612a8f95cd402ade25287dad77bb0a4`, `bc350911571369583d39e77ef5d3e67bf9f2bd8`, `07bac5f4b21d4ca70bdb6e62a74071758360e425`.

## Current repository state observed on 2026-10-28
- Branch: `development`.
- `ats-mini/SpectrumScanner.cpp/.h` now contain scanner-owned input state and a dedicated numeric keypad for start/end frequencies; the existing `FreqKeypad.cpp/.h` is not modified.
- Native scan sample storage/sweep is now isolated from Web Spectrum; only the physical SI4735 receiver is necessarily shared.
- `CMD_SPECTRUM_INPUT` is a separate command. `Draw.cpp` renders its own input screen and `ats-mini.ino` dispatches its own encoder input, outside the Dual RX block.
- The VHF input accepts 88.00–108.00 MHz, accepts dot or comma decimals up to two decimal places, and rejects an end frequency that is not greater than the start. The scan graph no longer tunes on encoder rotation; a short click tunes only the accepted point, while long press exits without tuning.
- `Menu_german.cpp.src` localizes the Spectrum submenu. The all-band placeholder is guarded so it does not start VHF scan.
- `Network.cpp` ignores pending web spectrum commands while native spectrum input is active.
- Source review completed on 2026-10-28: delimiter-balance check passed, no calls remain to the shared web-scan APIs in `SpectrumScanner.cpp`, and the workflow remains `workflow_dispatch` only. The first manual build (run 40781905177, job `build ospi-de`) failed because `SpectrumScanner.cpp` called `muteOn(MUTE_TEMP, ...)` without including `Utils.h`, where both are declared. Fixed by adding `#include "Utils.h"` and clarified the keypad input condition's operator parentheses in commit `db8c1f7fe7ab23911d7a65ea53b779ebb893f8c3`. A new build is still required; no successful compile or hardware test is confirmed.
- `Menu.h` defines `CMD_SPECTRUM` and `CMD_SPECTRUM_MENU`.
- English/German menu templates include Spectrum and submenu entries; the click handler currently starts the VHF scanner only for submenu index 0, so index 1 must be handled safely.
- `Draw.cpp` routes `CMD_SPECTRUM_MENU` to the full-screen menu and `CMD_SPECTRUM` to `drawSpectrumScanner()`.
- `ats-mini.ino` has dedicated encoder/click handling for `CMD_SPECTRUM_INPUT` and `CMD_SPECTRUM`; it stays outside the Dual RX block. Short click accepts a graph point; long press exits without tuning.
- `FreqKeypad.cpp/.h` implements the existing radio/Dual RX keypad and must remain unchanged for this feature.
- Native VHF scanning no longer calls `Scan.cpp`; the web scanner's existing global result buffer is untouched.
- GitHub Actions workflow was changed earlier to `ubuntu-24.04` for both jobs after an Ubuntu runner/Python issue. Do not revert without a reason.

## Immediate next steps
1. User launches the manual GitHub Actions workflow on `development` and checks all four OSPI/QSPI × German/English builds.
2. After the fix commit `db8c1f7fe7ab23911d7a65ea53b779ebb893f8c3`, rerun the manual workflow on `development`. If another build fails, use the exact compiler output to fix only the affected code and update this handoff.
3. After a successful build, flash/test the ATS Mini V4: start/end entry, invalid range, cancel without retune, full sweep/status, graph navigation, short-click tune, long-press exit, and confirm Web Spectrum + Dual RX still work.
4. Do not merge/copy to `main` unless the user explicitly asks.

## Validation checklist (must be checked before asking user to build)
- [x] VHF start and end are entered in separate scanner-owned stages (source reviewed).
- [x] Dot/comma decimal parsing works up to two decimal places (source reviewed).
- [x] Range and ordering validation reject invalid values before radio changes (source reviewed).
- [x] Input cancel/validation errors do not retune; scan restores prior state before graph navigation (source reviewed).
- [x] Encoder navigation and short-click selection are wired to scanner-specific handlers (source reviewed; hardware test pending).
- [x] Long press cancels keypad or exits graph without tuning; Dual RX handling block remains unchanged (source reviewed).
- [x] ALL Band submenu item cannot start VHF scanning (source reviewed).
- [x] Existing Dual RX-specific keypad and state logic were not modified for the scanner (source review; hardware regression test pending).
- [x] Native scanner no longer shares Web Spectrum sample buffer (source reviewed; hardware regression test pending).
- [ ] Native sweep tune-complete polling and timeout behavior reviewed against existing scan loop.
- [x] First build failure fixed at source level: `Utils.h` is now included for `muteOn` and `MUTE_TEMP`; rebuild pending.
- [x] Native sweep configures a covering FM band and restores previous band/frequency/mode/BFO after scanning (source reviewed; hardware test pending).
- [x] German and English menu templates have VHF/All Band labels and guarded click handling (source reviewed).
- [x] VHF keypad uses matching geometry/colors/fonts and `CLOSE` label (visual confirmation requires device test).
- [x] VHF keypad exposes only fixed FM and MHz; no mode or kHz switching (source reviewed).
- [x] Future ALL Band requirement is documented; implementation is intentionally not present yet.
- [x] Build workflow uses `workflow_dispatch`; no workflow was triggered by the assistant.
- [x] Handoff updated with actual changes and remaining build/device validation.

## Changes made in this session
- Added `DEVELOPMENT_HANDOFF.md` on `development` (initial handoff commit `bee78177301f4d2be6759f40f5de46ed0c55522f`).
- Added `CMD_SPECTRUM_INPUT` and scanner-specific keypad API/state.
- Added independent VHF start/end frequency entry and basic range validation in `SpectrumScanner.cpp`.
- Added keypad drawing dispatch in `Draw.cpp`; added encoder input dispatch in `ats-mini.ino` without changing the Dual RX block itself.
- Updated English/German menu click handling so only VHF item starts scanner; German submenu localized.
- Updated `Network.cpp` to ignore web-spectrum command processing during native scanner input.
- Additional commits: `b1b657d3355526920328069a31735eeab1babfa3` (corrected label line breaks), `1c6861a7427736b7670afbe82a870d7892e174f1` (web-spectrum command isolation), `7d5d86e1a54f7db04ad28709a180c4ec0fac5c5d` (consume menu-opening click so it cannot enter a keypad digit). The handoff itself was updated in `90effb849c89d8b4c867808c5aaf6e13a572ebbd` before these final edits.
- Still required before user build: finish the source-level review of the isolated native sweep and all encoder/UI state transitions. No compile or hardware test has been run.

## Build readiness
- First manual build attempt failed in `build ospi-de` on undeclared `muteOn`/`MUTE_TEMP`; the fix is committed as `db8c1f7fe7ab23911d7a65ea53b779ebb893f8c3` (added `Utils.h`, clarified a warning-prone condition). Rerun the manual workflow on `development` before flashing.
- Ready for the user to click **Run workflow** on the `development` branch.
- The workflow matrix builds OSPI/QSPI firmware in both German and English (four builds).
- This is a source-level review only. Do not describe the build as passing until GitHub Actions completes successfully.
- Current relevant source commit: `07bac5f4b21d4ca70bdb6e62a74071758360e425`; latest handoff updates continue after it.

## Future layout reference: GNBD miniradio (requested 2026-10-28)
- User wants to recreate the screenshot's receiver layout as close to 1:1 as possible in the ATS Mini V4 firmware, using the reference source at https://github.com/GNBD/ats-mini-dualboot/tree/main/GNBD%20miniradio.
- The supplied screenshot is the visual target: dark near-black background, compact top status bar with time/signal/battery, VHF FM heading, large frequency digits, RSSI/SNR horizontal meters, right-side compact receiver settings, large RDS panel at bottom-left, and small SIG graph panel at bottom-right.
- Specific adjustment requested: raise the “MHz” unit slightly higher relative to the frequency digits.
- This is a future layout task, not part of the current VHF Spectrum Scanner build fix. Before implementing, inspect the reference repository's actual source files and map the target drawing to the user's current layout architecture. Keep Layout-TEF6686.cpp and Clean Layout protected unless the user chooses the destination layout.

## Layout default change (requested 2026-10-28)
- User wants Layout-TEF6686 to be the standard/default layout, including on a fresh installation.
- In both English and German menu source templates, `uiLayoutIdx` now initializes to `5` (TEF6686), and the layout formerly labeled `Default` is now labeled `Original`.
- In `Draw.cpp`, the invalid/unrecognized layout-index fallback now draws `Layout-TEF6686` rather than `Layout-Default`.
- Commits: `8eca92ce3358c38ebf60950a06836a1de3a746e8` (English default/label), `0adefb7ac7154f7bd627de7d6c562d472e45dc80` (German default/label), `ffb2b1cc284564090e306f0419591db3afabc195` (render fallback).
- Existing devices with a saved `UILayout` preference will keep that saved choice; fresh installs/reset preferences should initialize to TEF6686. Build and hardware confirmation pending.

## VHF scanner keypad hang fix (2026-10-29)
- User reported the ATS Mini V4 hung while rotating the native VHF Spectrum keypad from the MHz key toward CLOSE (photo showed the input screen stuck at `--- MHz`).
- Root cause found in `spectrumScannerInputRotate()`: when the next key index was the intentionally blank slot 14, a `do/while(next == 14)` loop never changed `next`, causing an infinite loop and a hard UI freeze.
- Fixed on `development` in commit `e35a2081c69861e71b284a4193f7ef7201ced944`: advance one additional step when landing on slot 14, with wrap-around handling. This directly addresses the freeze path without touching Web Spectrum, Dual RX, or existing layouts.
- Not yet compiled or device-tested. Rerun the manual workflow on `development`; then test rotating in both directions across `.`, MHz, blank slot and CLOSE, plus OK/BS and cancel behavior.

## Future layout reference: lsongdev/tinyradio (requested 2026-10-29)
- User wants the additional display layout shown near the bottom of https://github.com/lsongdev/tinyradio added to the project's layout TODO list. User jokingly notes they are a layout fan.
- The repository is an AM/FM/SSB SI4732 receiver firmware project for ATS Mini and GeekNest V5A. Inspect the specific screenshot/image near the bottom of the linked repository page and its corresponding implementation before planning a port.
- Treat this as a separate future layout option, not a replacement for the TEF6686 default layout or the previously requested GNBD miniradio-inspired layout. Preserve existing layouts and isolate the implementation where possible.
- Priority: after current VHF Spectrum scanner build and menu/input bugs are resolved. Confirm which exact bottom-of-page layout the user means if the repository page contains multiple candidates.

## VHF Spectrum scanner device-test findings and patch (2026-10-29)
- User confirmed on ATS Mini V4 that native VHF scanning completes and displays a graph for 88.00–108.00 MHz, and selecting a point tunes the chosen frequency on the main layout correctly.
- Encoder keypad hang is no longer observed in the user's current build.
- User requested: (1) Spectrum submenu must appear on the first click, with VHF Spectrum and ALL Band Spectrum plus start-frequency guidance; (2) after entering start frequency, clearly explain that end frequency is next; (3) dark Web Control Spectrum style, subdued waveform and vivid red peak tips; (4) encoder moves from peak to peak rather than every 100 kHz.
- Patch adds start/end guidance to the scanner keypad, submenu rendering and a menu hint in both languages, and excludes CMD_SPECTRUM_MENU from the generic command timeout. It darkens the graph, marks local maxima in vivid red and changes encoder navigation to select local peaks, falling back to adjacent points if no peaks are detected.
- Source-only change; manual GitHub Actions build and device regression tests are required. Verify first-click submenu behavior, input-stage instructions, graph contrast, peak-to-peak selection, and existing Web Spectrum/Dual RX behavior.

## Follow-up fix after VHF scanner test (2026-10-29)
- User confirmed the scanner graph runs and clicking a frequency tunes the main layout correctly. The encoder keypad hang is gone.
- Native VHF scanner source already includes start/end-frequency instructions, dark graph styling, vivid red local-peak markers, and peak-to-peak encoder navigation with adjacent-point fallback.
- Found why the Spectrum submenu may disappear: the generic command timeout exempted the graph and keypad but not `CMD_SPECTRUM_MENU`. The timeout now also exempts the submenu so it stays open while the user reads/selects VHF Spectrum or ALL Band Spectrum.
- Menu hint is present in both English and German. The start/end keypad text is present.
- Next: manual build and device test. Verify first click on SPECTRUM opens and stays on the submenu; selecting VHF Spectrum opens the keypad; entering start frequency prompts for end frequency; graph colors/peak navigation; selecting a peak still tunes correctly. Source changes are not build-verified yet.

## VHF Spectrum UI polish before next manual build (2026-10-29)
- Commit `782a1f3985bd3ddcee04b1e262bcb7a3af7b63d2` adjusts the scanner keypad geometry so the instruction text is no longer drawn over the frequency field. The first stage explicitly says ENTER START FREQUENCY; the second stage shows the accepted start frequency and ENTER END FREQUENCY above the field.
- Native graph panel and grid were darkened toward the near-black navy Web Spectrum aesthetic; trace color is a very dark blue-gray and peak tips remain vivid red.
- Encoder peak navigation now uses a lower local-peak threshold (5% of the RSSI span) and, if the trace has no qualifying local peak, jumps to the strongest remaining sample in the requested direction instead of advancing by a single 100 kHz point.
- The earlier timeout exemption for `CMD_SPECTRUM_MENU` remains in `ats-mini.ino` (commit `29f2865d193b3ef3ffb2132607c069cc24964414`).
- Next step: manual build and device verification. These latest changes have not been built or tested on hardware yet.

## VHF Spectrum keypad click-dispatch regression (2026-10-29)
- User clarified that before the Spectrum submenu was introduced, selecting Spectrum opened the keypad immediately; confirming the start frequency opened the end-frequency keypad; confirming the end frequency ran the scan successfully. The current regression appeared after the submenu and follow-up UI changes.
- Root cause found in `ats-mini/ats-mini.ino`: a click while `currentCmd == CMD_SPECTRUM_INPUT` was first sent to the generic `clickHandler()`. Since that handler has no `CMD_SPECTRUM_INPUT` case, it returned false and the generic fallback changed `currentCmd` to `CMD_NONE` before the dedicated `spectrumScannerInputClick(true)` block could run. This breaks keypad confirmation/state progression and can make the keypad appear frozen or exit unexpectedly.
- Targeted fix committed on `development` as `b37791abdb8b28d9ab83d24df9493fac8f182e56`: exclude `CMD_SPECTRUM_INPUT` clicks from the generic click handler so the existing dedicated scanner input handler receives them. No Spectrum scanning algorithm, menu source, layout source, or Dual RX code was changed.
- Verification: source-level root cause confirmed and targeted edit committed. Manual build and hardware test are still required; do not claim compile/device success yet. Test menu -> VHF Spectrum -> enter/confirm start frequency -> enter/confirm end frequency -> scan; also verify Back/Close and that normal radio keypad and Dual RX still behave as before.

## Restore direct VHF Spectrum menu flow (2026-10-29)
- User requested reverting the new Spectrum submenu flow because the encoder confirmation still crashed/hung. The main menu now labels the item `VHF SPEKTRUM` / `VHF SPECTRUM` and selecting it opens the existing native scanner start-frequency keypad directly, restoring the pre-submenu interaction sequence.
- The main menu shows a short hint that the start frequency is required after clicking. Closing/canceling the keypad returns to the main menu instead of the removed submenu.
- The spectrum graph, scanning logic, Web Spectrum, Dual RX and radio layout files are unchanged. The legacy submenu code remains unreachable as a conservative minimal change; ALL Band Spectrum is not exposed as a menu choice.
- No build or hardware test has been run for this change yet.

## Apply the three remaining VHF Spectrum requests without restoring the submenu (2026-10-29)
- Kept the direct main-menu flow: selecting `VHF SPEKTRUM` / `VHF SPECTRUM` opens the start-frequency keypad immediately. The submenu remains bypassed and ALL Band Spectrum is not exposed.
- After the start frequency is confirmed, the same dedicated scanner keypad is now explicitly redrawn immediately in its end-frequency stage, rather than relying on a later background refresh or routing through a separate prompt/menu. Commit: `96f1c537b273165f4cdd9a8ff14feef02fe2a430`.
- Preserved the already-implemented Web-Control-inspired graph treatment: near-black/dark-navy background, subdued dark blue-gray waveform/grid, and vivid red peak tips.
- Preserved peak-to-peak encoder navigation, including fallback selection of the strongest remaining sample when no qualifying local peak is found; it does not intentionally step through every 100 kHz sample.
- German and English main-menu hints remain localized. No changes to Dual RX, existing radio keypad, or layout files.
- Source-only update. No build or hardware test has been run; run the manual GitHub Actions workflow on `development` and test start confirmation -> immediate end-frequency keypad, graph appearance, and peak-to-peak navigation.

## Make scanner keypad instructions explicit (2026-10-29)
- User pointed out that the end-frequency instruction should also be visible inside the pop-up keypad, not only in the main menu.
- Start keypad now displays `ENTER START FREQUENCY (MHz)` above the value field. End keypad displays the accepted start frequency on its own line and `ENTER END FREQUENCY (MHz)` on a second line.
- Moved the frequency display down slightly and the key grid down 5 px to make room while keeping the keypad within the screen frame. Commit: `e24c2967d4e278e21750d2093e82f63bfe15ee4c`.
- No build or hardware test has been run; verify both keypad stages visually on the device.

## VHF Spectrum visual fixes and peak-tune follow-up (2026-10-29)
- User tested the current build successfully: start/end frequency keypads now transition correctly and the native VHF graph appears.
- Requested keypad refinement: on the end-frequency keypad, show only `ENTER END FREQUENCY (MHz)`; remove the repeated start-frequency line and use the same bright cyan as the keypad labels. Committed to `development` in `60b9177cf669ef68f2c237d7e911c5e7406561f2`.
- Requested graph refinement: waveform/vertical peak stems should remain subdued dark blue-gray; only the small peak-tip triangles should be vivid red. Changed the vertical stems from red to the subdued waveform color in the same commit.
- Remaining reported behavior: turning the encoder to select a peak updates the frequency shown on the graph, but clicking does not tune to that selected peak and instead retains the frequency that was already shown on the main radio layout. This must be traced through the actual encoder/click dispatch before patching; do not assume `spectrumScannerSelect()` is being called correctly until verified.
- Build/device status: the previous build confirmed the keypad transition and graph on hardware. The latest visual-only patch has not yet been built or tested. Peak-selection tuning bug remains open.

## VHF Spectrum live peak preview (2026-10-29)
- Clarified user intent: rotating the encoder from peak to peak should immediately tune the ATS Mini receiver to that selected peak so the user can listen before deciding to accept it. Encoder click then accepts the current frequency and exits the scanner.
- Added `spectrumTuneSelectedPeak()` in `ats-mini/SpectrumScanner.cpp`; both local-peak navigation and strongest-sample fallback now tune the selected frequency live via the existing FM-band selection and `updateFrequency(freq, false)` path.
- Commit on `development`: `7763294a9c94fc10f51f7e0af476a239202f17c6`.
- Not yet built or tested after this change. Verify encoder rotation audibly tunes each selected peak, and encoder click leaves the selected station in the main layout. Also verify existing cancel/exit behavior because live preview changes the receiver before the final click.

## VHF Spectrum red dot peak markers (2026-10-29)
- Added a small filled vivid-red circle at each detected peak tip, on top of the red triangular marker, so peaks are easier to spot at a glance. Trace and vertical stems remain subdued dark blue-gray; selected peak remains marked in green.
- Commit on `development`: `9ce4dff617820a1e8268246216cdb05502edbbd7`.
- This visual change has not yet been built or checked on hardware.

## VHF trace color and peak clipping (2026-10-29)
- User confirmed the red peak-dot version looks good, but the trace/stems were too dim to see.
- Changed the VHF spectrum trace and peak stems to bright keypad cyan (`0x07FF`). Peak markers are now red circles only; removed the red triangles so only the dots remain red.
- Dot Y coordinate is clamped inside the graph area so strong peaks/markers do not protrude above the graph's top border.
- Commit on `development`: `2a35a96ef48903e76c051dacaff567b6419edcec`.
- New user-reported bug to investigate: while Dual RX is active, a short encoder click should stop the scan, exit Dual RX and return to the layout, but currently Dual RX keeps scanning. Not fixed yet; trace encoder click/short-press dispatch and Dual RX state transitions before changing code.
- This latest visual change has not yet been built or tested on hardware.

## Dual RX encoder stop responsiveness (2026-10-29)
- Traced the dedicated encoder handler in `ats-mini/ats-mini.ino`, `Button.cpp`, and the Dual RX functions in `Menu_german.cpp.src`.
- `dualRxTick()` was called before remote-input merging and before the dedicated Dual RX click handler. It may enter `selectBand()`, which performs DSP patch loading and retuning and can block the main loop. During weak-signal alternation, the 250 ms switching cadence makes this a plausible contributor to missed short clicks; the physical button tracker emits click events on release.
- Minimal source change committed to `development`: moved the Dual RX tick until after the current loop has handled the click/long-press input, and skip starting a band switch while the physical encoder button is held. This gives stop input priority and reduces the chance that a retune blocks an in-progress press.
- Commit: `f8efb9a52e0eea85c63d981bc43a7ac750aeb550` (`Prioritize encoder clicks during Dual RX switching`). Re-fetched the file and confirmed exactly one `dualRxTick(currentTime)` call remains in the new position.
- This is a targeted mitigation, not yet a hardware-confirmed root-cause fix. No build/test run has been executed from this session. Next: run the manual GitHub Actions build on `development`, then on hardware test short-click stop repeatedly during both A RX/B WAIT and A WAIT/B RX; verify long-press dim/wake keeps Dual RX scanning. Do not merge to `main` until confirmed.

## Dual RX encoder stop fix confirmed on hardware (2026-10-29)
- User confirmed the fix works: Dual RX exits with a short encoder click both during active VFO switching and when one VFO is receiving (RX).
- Fix commit: `f8efb9a52e0eea85c63d981bc43a7ac750aeb550`; the change moves `dualRxTick()` after button handling and skips starting a band switch while the physical encoder button is held.
- User's device test confirms the reported stop bug is resolved. Long-press dim/wake behavior was not separately reconfirmed in this message; keep that behavior as a regression check if further Dual RX code changes are made.
- Main remains untouched; do not merge unless the user explicitly asks.

## ALL Band Spectrum implementation (2026-10-29)
- Added a separate `AllBandSpectrum.cpp/.h` module and dedicated commands for ALL Band Spectrum input and graph, without reusing the VHF scanner buffers or keypad state.
- Added `ALL Band Spectrum` as a separate main-menu entry in English and German. Menu hint identifies AM/USB/LSB and the maximum scan width of 1000 kHz.
- Input uses kHz and a dedicated MODE key cycling AM / USB / LSB. Start and end are validated before selecting the broad ALL tuner band or starting a scan. End must exceed start, width must be <= 1000 kHz, and the span must align to 5 kHz steps; larger ranges show a red invalid-input/scan-width hint and do not start scanning.
- Scanner uses its own 201-point RSSI/SNR buffers, 5 kHz steps, and separate graph/input rendering. Web Spectrum and the existing VHF Spectrum source were not edited in this feature.
- Source implementation is committed on `development`; it has **not been compiled or hardware-tested**. Before the manual build, review encoder click routing, tuner mode setup/restore behavior, and verify `AllBandSpectrum.cpp` compiles under all four OSPI/QSPI × German/English matrix targets. Test 2000–3000 kHz accepted and 2000–3100 kHz rejected, plus AM/USB/LSB selection and VHF/Web/Dual RX regression.

### ALL Band Spectrum source review update (2026-10-29)
- Reviewed the native VHF sweep lifecycle and the ALL Band input/graph routing.
- Corrected ALL Band radio restore order so the saved ALL-band modulation is restored before reinitializing the receiver. This matters if the radio was already on the broad ALL band when the scanner starts.
- Added the same abort checks used by the native VHF sweep so an encoder/button/remote abort can stop the blocking sweep, while restoring frequency and mute/delay state.
- Removed duplicate ALL Band click/long-press handler blocks from the main loop; one dedicated handler path remains.
- Reduced keypad button height so the fourth row no longer overlaps the bottom instruction.
- Follow-up commits on `development`: `7581598` (remove duplicate click handlers), `5495957` (restore/abort handling), `c42433a` (keypad spacing).
- Re-check confirmed the GitHub Actions workflow compiles the full `ats-mini` sketch directory, so the new `AllBandSpectrum.cpp` is included in the workflow build even though the legacy Makefile source list is not maintained for this module.
- Final source pass completed: verified dedicated draw/encoder/button paths, command timeout exclusions, English/German menu wiring, and the full-sketch GitHub Actions compilation path. Found and fixed a compile blocker where scanner buffers named `rssi`/`snr` conflicted with globals; the buffers are now `allBandRssi`/`allBandSnr`.
- Current source is ready for the manual build, but it is **not yet compiled or hardware-tested**. Next: user may start the manual GitHub Actions build on `development`; if it succeeds, hardware-test accepted/rejected widths, AM/USB/LSB, radio restore, encoder peak selection/accept, and VHF/Web/Dual RX regression. Do not touch `main`.

### WLAN-Menübezeichnung (2026-10-29)
- In den englischen und deutschen Menüquellen sind die sichtbaren WLAN-Modus-Beschriftungen korrekt zugeordnet: `AP Only` wird als `WEB CTRL` angezeigt; `AP+Connect` wird als `WEB+Conn` angezeigt. Es wurden nur Labels geändert, die WLAN-Logik blieb unverändert.
- Es wurde ausschließlich der Text in `wifiModeDesc[]` geändert; WLAN-Modus-Index und AP-/Connect-Logik bleiben unverändert.
- Noch nicht kompiliert oder am Gerät verifiziert. Auf `development`; `main` bleibt unangetastet.

### ALL Band Spectrum STEP label and hint readability (2026-10-29)
- Renamed the keypad button from `MODE` to `STEP`; its click handler now keys off `STEP` and still cycles the existing scan-step choices.
- The `STEP: n kHz` hint now uses the same cyan color as the other keypad labels and a larger bold font. Validation errors remain red.
- Updated on `development`; not yet rebuilt or hardware-verified. `main` untouched.

### Web Control ALL Band Scanner (2026-10-29)
- Work is being done on `development` only. No change to `main` is intended.
- Added dedicated `AllBandWebScanner.cpp/.h` with its own sample buffer and API; it supports AM/USB/LSB, 150–30000 kHz, configurable step, range validation, and restores the prior radio band/mode/frequency/BFO after the scan.
- Added independent `/all-spectrum/start` and `/all-spectrum.json` endpoints in `Network.cpp`, sharing the radio-operation lock with the existing spectrum scan to prevent simultaneous receiver scans.
- Added an ALL BAND SCANNER panel directly below the existing FM/VHF Spectrum Scan in `PageStatus.h`, matching the existing dark-blue/cyan style and offering clickable signal peaks.
- **Not yet built or hardware-tested.** Next: inspect compile diagnostics, run the manual build workflow on `development`, then hardware-test AM/USB/LSB, radio-state restoration, invalid ranges, clickable peaks, and regressions for VHF scanner/Web Control/Dual RX.
- A temporary branch was created accidentally during setup; user explicitly requested no additional branches. Work was copied onto `development`; remove the temporary branch `all-band-web-scanner` if repository permissions/actions allow. Do not create any further branches and do not touch `main`.

## Current status and release workflow (2026-10-30)

### Repository roles
- **Private development workspace:** https://github.com/firetvstick2k2-afk/ats-mini-dev
- **Public releases:** https://github.com/13HN2709/ats-mini
- Continue development in the private repository's `development` branch. Keep `main` for approved public release snapshots; do not copy changes to public `main` unless the user explicitly approves.
- The private repository currently contains the `development` branch at source snapshot `ace95a45979dfe0b88fd002029aa86c727487d4c`. This is the development snapshot that was synced to public `main` for V1.31 preparation. The public `main` has additional release-only commits: version bump to 1.31 and README feature/release documentation. Do not blindly replace private `development` with public `main`; keep the branch roles clear.
- Preserve existing branches and backups. Do not delete branches or create temporary branches without asking the user first.

### V1.31 release preparation
- Public `main` has `VER_APP 131` in `ats-mini/Common.h`.
- Public README documents the custom extensions in English, Italian and German, including the native VHF/UKW Spectrum Scanner, Web VHF/FM and ALL Band scanners, Waterfall Layout, TEF6686 Layout, Clean Layout, Dual RX, Keypad, VFO A/B, BFO, memory handling and UI/RDS improvements.
- On 2026-10-30, the user started the manual release/build workflow on public `main`. **Result is pending at the time of this handoff update.** Do not claim a successful build or published release until the user confirms the workflow result.
- After a green build, verify the generated artifact, then publish GitHub Release/tag `v1.31`. If the build fails, inspect the exact Actions log and fix only the responsible code before rerunning.
- Keep the public release source and private development work separate. Existing public commits and published assets cannot be made private retroactively.

### Web ALL Band Spectrum scanner — current intended behavior
- The Web ALL Band scanner is a separate module and must remain isolated from the native VHF scanner and Dual RX.
- Frequency range: 150–30000 kHz; maximum scan span: 1000 kHz; maximum 201 sample points. Supported modes: AM, USB and LSB; FM is intentionally not offered in this ALL Band panel.
- Supported step choices include 5, 10, 25, 50, 100, 250, 500 and 1000 kHz. Reject too-small ranges that provide fewer than 5 measurement steps (6 points minimum) and show a clear validation message instead of starting a scan.
- Scan uses its own buffer, blocks conflicting radio controls during the sweep, mutes audio while scanning, and restores radio state afterward. Clickable peaks tune the receiver while the plotted graph remains visible.
- The browser shows a running-scan status and elapsed time while polling for up to 100 seconds; scan work can take roughly 70 seconds for 201 points.
- Start/end fields should be blank by default and cleared after a scan. Range/mode/step changes schedule receiver tuning after a short delay; before scan submission, synchronize the receiver to the selected start frequency/mode. If tuning fails, do not start the scan.
- These behaviors are the latest intended/implemented state from development. Continue to use the user's manual Actions build and hardware confirmation as the source of truth for release readiness.

### Latest user-confirmed test notes
- The user reported that the firmware's overall operation and ATS hardware tests looked very good.
- Native Dual RX short-click stop is confirmed working during switching and receiving states; preserve the fix in `ats-mini/ats-mini.ino`.
- Native VHF Spectrum, Web VHF/FM Spectrum and Web ALL Band Spectrum are intended to remain separate. Avoid modifying shared scanner state or changing `Layout-TEF6686.cpp` unnecessarily.
- When the user reports a new issue, first reproduce the exact state from the relevant source/logs and make a narrowly scoped fix. Never claim a new build or test passed unless the workflow/hardware result is actually available.

### Immediate next actions
1. Wait for the user's public `main` release workflow result.
2. If green, check the artifact and publish `v1.31` only when the user is ready.
3. Continue future feature work in private `ats-mini-dev` → `development`.
4. Keep this handoff current after every meaningful code change, test result or release decision.

## Italian menu language added (2026-10-30)

- Added `ats-mini/Menu_italian.cpp.src` on the private `development` branch.
- Updated `.github/workflows/build.yml` so the build matrix now includes `it` alongside `de` and `en`; the workflow copies the Italian source to `ats-mini/Menu.cpp` for Italian builds.
- Main menu and settings strings are translated to Italian. The small menu-entry limit was checked: main menu max 9 characters, settings max 10 characters, spectrum submenu max 9 characters.
- Only the menu-language source and build workflow were changed for this task. No firmware build has been run or verified yet; the Italian build still needs to be tested in GitHub Actions before considering it ready.
- File: https://github.com/13HN2709/ats-mini-dev/blob/development/ats-mini/Menu_italian.cpp.src

## V1.31 release build handoff update (2026-10-30)

### User-confirmed features and tests
- User confirmed that the Italian menu build looks correct and that the XXL labels are fully readable; CW and RTTY decoder work remains paused and must not be advertised as available features.
- User tested the layout-selection correction on hardware: **Original** selects the original Default layout, **TEF6686** selects the custom TEF6686 layout, and a reset returns to TEF6686 as requested.
- User tested the compact EiBi status indicator in Layout-TEF6686.cpp: `Downloading...` appears in the top status area between the band label and Wi-Fi/battery area during EiBi loading, then disappears automatically after completion.
- The user confirmed both changes work correctly on the device.

### Layout and EiBi commits
- Draw.cpp correction: default/fallback drawing now routes to drawLayoutDefault() for the original layout rather than incorrectly routing both menu entries to TEF6686. Explicit TEF6686 selection and the fresh-install default index remain TEF6686. Commit: 610619929e2dbb75a1e655f0574cdfb02599aaf0.
- Layout-TEF6686.cpp: compact EiBi download status indicator. Commit: ccc5278e712abb710b77a24eb5f4f0412a319c01.
- User reports the new build/device tests passed for these two changes. This is user-confirmed hardware testing, not an independently observed Actions run.

### V1.31 release changelog scope
Only list features actually present and available to users in the exact V1.31 firmware build. Do not list paused or unfinished CW/RTTY decoders or other planned features.

Approved English feature summary for the release notes:
- Numeric keypad for direct frequency entry; VFO A/B and frequency transfer; adjustable tuning step; memory management.
- Display layouts: Original (the former Default layout), custom TEF6686 layout, Clean Layout, and Waterfall Layout.
- TEF6686 is the default layout on a fresh installation/reset.
- Improved frequency and RDS PS/RT presentation, status indicators, and EiBi download status feedback in the TEF6686 layout.
- Native VHF/FM Spectrum Scanner and Web Control Center spectrum scanning, including ALL Band scanning only if the exact release build contains the corresponding implementation.
- Web Control Center over Wi-Fi, including AP Only (WEB CTRL) and AP+Connect (WEB+Conn) modes.
- Dual RX, integrated BFO, Bandplan Assistant and available frequency/mode hints.
- German, English, and Italian menu languages.
- Updated OTA repository URL to the official 13HN2709/ats-mini repository, provided the exact release binary was built after the OTA URL fix commit.

### Current release workflow
- User is about to launch the V1.31 manual build on public main and add the release text. Wait for the actual workflow result before stating that the build passed or that release assets were published.
- Verify the official build matrix includes German, English, and Italian for both OSPI and QSPI before calling the release ready.
- After the build, verify all generated artifacts and confirm the OTA URL fix is included in those binaries. Then prepare/update the GitHub Release only when the user is ready.
- CW and RTTY are paused and inactive; exclude them from README, changelog, and release assets descriptions.
- Keep development in private ats-mini-dev → development. Only copy approved release source/text to public ats-mini when explicitly requested.

## Public Main status — checked 2026-10-30 (private handoff only)

### Repository separation — user instruction
- This `DEVELOPMENT_HANDOFF.md` belongs **only** in the private repository `13HN2709/ats-mini-dev`, branch `development`.
- Never copy this handoff/protocol into the official public repository `13HN2709/ats-mini`. The public repository must not contain `DEVELOPMENT_HANDOFF.md` or another internal development handoff document.
- Public `main` is for official firmware source, public-facing README/changelog, workflows, and release assets only. Keep internal test notes, pending work, and handoff details private.
### Official public repository snapshot
- Repository: https://github.com/13HN2709/ats-mini
- Branch: `main`
- Latest public HEAD observed in this session: `97650103e92a9a6bee2a6038a278f768e33f6b97` — “Show compact EiBi download status in TEF6686 layout”.
- The public source contains the V1.31 preparation changes discussed with the user, including:
  - `Draw.cpp` layout-selection correction: **Original** selects the former Default layout; **TEF6686** is the fresh-install/reset default.
  - `Layout-TEF6686.cpp` compact `Downloading...` indicator while EiBi data is loading.
  - `Menu_italian.cpp.src` and workflow language matrix for German, English, and Italian.
  - `Common.h` OTA firmware URL pointing to the official public repository `https://github.com/13HN2709/ats-mini`.
  - Build workflow matrix for OSPI and QSPI variants across `de`, `en`, and `it`, plus runner disk-space cleanup.
- The user has confirmed the layout selection/reset behavior, EiBi status indicator, and Italian menu appearance on device.
- The public source-code sync is **not proof that the current public-main workflow passed**. At the time of this update, the user was preparing/running the manual V1.31 build; its result and final release artifacts still need to be confirmed. Do not mark V1.31 release-ready until the actual Actions result and artifacts are checked.
- The existing V1.31 release assets mentioned earlier may predate the OTA URL correction; verify the binaries actually generated from current public `main` before publishing/replacing assets.
- CW and RTTY decoders remain paused/inactive and must not be advertised as available features.
- The approved public release changelog may include Waterfall Layout, but only features confirmed present in the exact release binaries should be described as available.

### Public Main links
- Source branch: https://github.com/13HN2709/ats-mini/tree/main
- Commit history: https://github.com/13HN2709/ats-mini/commits/main
- Build workflow: https://github.com/13HN2709/ats-mini/blob/main/.github/workflows/build.yml
- TEF6686 layout: https://github.com/13HN2709/ats-mini/blob/main/ats-mini/Layout-TEF6686.cpp
- Release v1.31: https://github.com/13HN2709/ats-mini/releases/tag/v1.31

### Next release checks
1. Confirm the public `main` manual workflow completes successfully for all six matrix combinations (OSPI/QSPI × German/English/Italian).
2. Inspect the produced artifacts and verify they include the OTA URL fix and the intended layout/EiBi/Italian changes.
3. Only then update or publish the official V1.31 release assets and release notes, when the user is ready.
4. Keep this protocol and future handoff updates exclusively in private `ats-mini-dev` → `development`.

## User update and build-failure fix (2026-10-30)

### Confirmed by user
- Web ALL Band Spectrum scanner is working well. Remove it from the active TODO list; do not spend further work on it unless a new issue is reported.
- Native VHF Spectrum work is complete. Remove it from the active TODO list; do not reopen it unless a new issue is reported.
- After the next public Main build succeeds, continue with the planned new layouts: GNBD miniradio-inspired layout and the lsongdev/tinyradio-inspired layout. Keep these separate from existing TEF6686 and Clean Layout code.

### Public Main workflow failure diagnosed and fixed
- Failed workflow run: https://github.com/13HN2709/ats-mini/actions/runs/40991869262
- Failed job: `build qspi-it`; other matrix jobs were cancelled because `fail-fast: true`.
- Exact error: `cp: cannot stat 'ats-mini/Menu_italian.cpp.src': No such file or directory`.
- Cause: public `main` workflow already selected Italian builds and attempted to copy `ats-mini/Menu_italian.cpp.src`, but that source file had only been added to the private development repository and was missing from public `main`.
- Fix committed directly to public `main`: added `ats-mini/Menu_italian.cpp.src` copied from the tested private development source, without changing the workflow or scanner/layout code.
- Fix commit: `7ddcc5d524abdefc352d20a225c54bd0a21d571a`.
- Verified after commit: the Italian source exists on public `main` (66,272 characters), and the workflow's `cp ats-mini/Menu_italian.cpp.src ats-mini/Menu.cpp` path matches it.
- This fixes the diagnosed missing-file failure, but **a new successful build has not yet been run**. Wait for the user to run the public Main workflow and confirm all six matrix jobs before marking V1.31 ready or publishing assets.

### Active immediate plan
1. User runs the public `main` manual build again after the Italian source fix.
2. If green, inspect artifacts and OTA metadata/URL, then finish V1.31 release when the user is ready.
3. After the build/release checks, work on the two planned new layouts in private `ats-mini-dev` → `development`.
4. Keep this handoff private. Do not add it to public `main`; do not create or delete branches without asking.

## Private-only layout rule — confirmed 2026-10-30

The user explicitly requires that the two new custom layouts remain private and must never be transferred into the official/public firmware repository.

- **Layout 1:** current TinyRadio-inspired layout (ats-mini/Layout-TinyRadio.cpp).
- **Layout 2:** the new custom layout shown in the user's uploaded photos/video on 2026-10-30. It is based on the original ATS Mini layout and is to be recreated as a separate layout option, not as a replacement for Original, TEF6686, Clean, Waterfall, or TinyRadio. Visual targets: large seven-segment-style main display; FM/AM mode and station name; when a valid RDS clock is received, replace the large frequency display with the RDS time, otherwise show the frequency; left-side pair of changing signal curves/bars, using **red and blue** in our version (the reference uses yellow and blue); bottom frequency ruler with a highlighted tuned-frequency marker; compact signal/stereo/status indicators. The exact data source for the two curves is unconfirmed: inspect the source/reference implementation and current radio APIs before deciding whether they represent RSSI/SNR or other values.
- Both layouts and their layout-specific code must remain in the private repository 13HN2709/ats-mini-dev.
- The user permits these two layouts to be included in the private development/mainline build (“Dev Main”), but **they must never be copied, cherry-picked, merged, synced, or otherwise transferred into the official/public repository 13HN2709/ats-mini or its main branch**.
- This exclusion also applies during every future upstream integration, release sync, new-feature transfer, merge, cherry-pick, or bulk file copy. Do not assume that a general feature transfer permits either layout to move across the private/public boundary.
- When transferring unrelated improvements to the official repository, explicitly exclude both layout files and any layout-specific registration/menu/build changes that would expose or compile them. Inspect the resulting diff before committing.
- Keep this rule in this private DEVELOPMENT_HANDOFF.md so new chats inherit it. Never copy this handoff document to the public repository.
- Do not change branch strategy or copy either layout anywhere without following this rule. If a future transfer is ambiguous, stop and ask the user first.

### TinyRadio current state
- The active TinyRadio layout is based on the lsongdev/tinyradio reference.
- Commit b474ebef061d16ce5161e072362d41e7bd74ed92 on private development changed the active BT selector styling to cyan.
- The intended active WEB selector styling should follow the user's reference image (cyan, not neon green); WEB should indicate active WEB CTRL or WEB+Conn. Do not claim this WEB color behavior has been changed unless the source is inspected and a commit confirms it.
- Do not modify shared RDS processing (including Station.cpp) to fix missing umlauts; any future fix must first be shown to be safely local to TinyRadio, otherwise leave it alone.
- The BT color change has not been independently confirmed by a successful build/device test in this handoff. The user will run the manual build and test it.

## Waterfall research and future NewWater layout (2026-10-30)

### User's explicit plan
- Preserve the existing Waterfall layout exactly as it is. Do not redesign, replace, or modify its rendering just to experiment with smoother animation.
- After the HJB layout has been implemented and tested, investigate a separate second waterfall layout, provisionally named **NewWater**.
- Keep NewWater in its own layout file and isolate its registration/drawing code as much as practical. Existing layouts, especially Waterfall, TEF6686, Clean, Original and TinyRadio, must continue to work unchanged.
- The user's desired inspiration is the very fluid waterfall demonstration they shared. Investigate whether its smoothness can be reproduced through efficient row updates, partial redraws, optimized color mapping, or other source-supported techniques; do not assume the cause before inspecting code.
- Agreed order: **HJB first; NewWater/waterfall experiments afterwards**.
- No implementation or build/device test for NewWater has been performed as part of this note.

### GitHub projects to inspect for NewWater
1. **sirruf/ats-mini-pro** — https://github.com/sirruf/ats-mini-pro  
   Interesting for its LVGL-based interface and spectrum/waterfall bandscope. Check hardware/display assumptions and porting compatibility before reusing ideas.
2. **gorucommit/ats-mini_custom** — https://github.com/gorucommit/ats-mini_custom  
   Inspect the `waterfall-experiment` branch as well as the main branch; it may contain an experimental waterfall implementation.
3. **Ho52198/ats-mini-monster** — https://github.com/Ho52198/ats-mini-monster  
   Review spectrum-analyzer and UI changes for ideas that could apply to a separate waterfall layout.
4. **G8PTN/ATS_MINI** — https://github.com/G8PTN/ATS_MINI  
   Older/original firmware reference. Existing notes indicate its frequency scale was removed, so it is not currently a confirmed match for the target layout.
5. **esp32-si4732/ats-mini** — https://github.com/esp32-si4732/ats-mini  
   Upstream/reference implementation to compare with the current firmware architecture.

These are inspiration/research candidates, not confirmed source matches for the user's fluid-waterfall video. Inspect relevant branches, history, and actual implementation before selecting any code or claiming a match. Prefer adapting concepts over copying code wholesale, and check licenses/compatibility.

### Current search status
- No exact source repository for the waterfall shown in the user's video has been confirmed yet.
- Continue searching forks, branches and older commits when the HJB task resumes or when the user asks to continue the source hunt.
- Do not let this research delay the agreed HJB-first priority.

## HJB layout — isolated implementation pass (2026-10-31)

- HJB is being implemented only in the private development repository, branch `development`.
- Separate renderer: `ats-mini/Layout-HJB.cpp`; declared in `Draw.h`, registered as layout index 7 in `Draw.cpp`, and listed in English, German and Italian menu source templates.
- The renderer currently draws a large seven-segment tuned-frequency readout, station name, FM RadioText and PTY, a left-side red/blue current RSSI/SNR level display, right-side RSSI/SNR bars and stereo/mono status, date when the firmware clock provides a valid date, and a bottom frequency ruler with a red tuned marker.
- Important correction: the firmware clock may be set by NTP, so it must not be mistaken for a received RDS clock. The main readout therefore remains the tuned frequency in this first build candidate. Do not add clock-as-RDS behavior unless a dedicated RDS-CT validity/source can be verified.
- AF remains omitted until the exact alternative-frequency API/data is verified. Do not guess a library method.
- Web Control's RDS JSON endpoint confirms the intended data sources: `getStationName()` for PS, `getRadioText()` for RT and `getProgramInfo()` for PTY. The shared RDS pipeline has not been modified for HJB.
- Recent isolated layout commits include: `415d74a`, `43ba269`, `6b4913f`, `fc879f0`, `da6a794`, `61f3f7c`, `f67abfc`, and `80d0cdd`.
- Before the first build, the source still needs compilation against the exact installed SI4735/LovyanGFX APIs. No build has run and no device test has been performed. Once the source review is complete, the user will run the manual GitHub Actions workflow on private `development`; do not trigger it without explicit confirmation.
- First device checks after a successful build: FM with and without PS/RT/PTY, FM frequency/unit alignment, SW/AM frequency and ruler, marker movement, date placement, RSSI/SNR indicators, and stereo/mono behavior.
- HJB remains private and must not be copied to public `13HN2709/ats-mini` unless the user explicitly approves a future public release.

## FT8/FT4 decoder port — initial source import (2026-11-20)

### Scope and branch
- Work is being performed only in private `ats-mini-dev` → `development`, sourced from `Mini_OS` → `dev/first-build-preparation`.
- User confirmed that the audio input and hardware compatibility are already verified on their device. Treat GPIO11 audio capture compatibility as user-confirmed; do not reopen it as a blocker.
- No changes to `main`, public `13HN2709/ats-mini`, or other branches.

### Imported source
- Added `src/ftx/FtxDecoder.h/.cpp` and `src/ftx/FtxDecoderService.h/.cpp`.
- Added `src/audio/AudioCaptureService.h/.cpp`.
- Imported the full FT8 library source tree under `src/ftx/ft8_lib/`, including common monitor, KISS FFT, FT8 encode/decode, LDPC, CRC, message and text modules and their license files.
- Adapted only the service include paths to the ATS Mini Dev directory layout.
- Added `src/ftx/FtxDiagnostics.h` as a serial-only adapter for the Mini OS `BootDiagnostics` calls. This avoids importing Mini OS storage/LittleFS dependencies.
- Updated Makefile dependency lists to include the imported C/C++ sources and headers under `src/audio` and `src/ftx`.

### Not yet integrated / not yet verified
- This is the decoder/audio/DSP source import only. No menu, decoder page, display, or user-facing activation has been connected yet.
- The original Mini OS test vectors have not yet been ported or executed in ATS Mini Dev.
- No firmware build, GitHub Actions workflow, or hardware flash/test was run by the assistant. User performs those checks manually.
- Offline UTC synchronization still needs source-level review. The capture service timestamps samples using `gettimeofday()`; before enabling slot processing, confirm the ATS Mini Dev system clock is set accurately without Wi-Fi, preferably from the existing RDS CT path if that path can safely set system UTC.
- Preserve all upstream FT8/KISS FFT license files.
- Keep the imported decoder isolated from existing radio layouts and scanner features.

### UTC clock review — completed 2026-11-20
- Reviewed `Station.cpp`: when a valid RDS CT epoch arrives, `showRdsTime()` marks RDS CT valid. If NTP is unavailable and the system clock is not already set, it calls `clockSetEpoch(epoch)`.
- Therefore the existing RDS CT path can establish the system epoch offline; the decoder must still wait until `clockAvailable()` is true before entering its UTC slot scheduler.
- NTP remains optional. Do not require Wi-Fi for offline FT8/FT4 when a valid RDS CT time has set the clock.
- This is source-level confirmation only. Validate the actual UTC offset/epoch behavior on the user's device before claiming slot timing is hardware-confirmed.

## Decoder frequency catalog — imported (2026-11-20)
- Confirmed the current `development` HEAD before editing: `334d66e6083cd965f22376937aa65ad3e8c31cd9` (the FT8/FT4 foundation commit).
- Imported the original Mini_OS `DecoderFrequencyList.h` into `ats-mini/src/radio/DecoderFrequencyList.h`, adapted to ATS Mini Dev's existing `Common.h` modulation constants and directory structure.
- Added the eleven contiguous category ranges and German/English category labels; added `src/radio/*.h` to the Makefile header dependencies.
- Source count check found **75** preset rows, not 74: CW 9, FT8 10, FT4 8, RTTY 5, DWD/Pinneberg 9, NCDXF 5, time signals 6, shortwave broadcast 8, SSB QSO 7, signal/data 6, CB 2. Preserve all 75 source rows unless a specific duplicate/incorrect preset is identified; do not silently drop one to force the handoff's stated count.
- The source header marked CW rows as `DecoderKind::CW`; ATS Mini Dev's catalog now uses only `None`, `FT8`, and `FT4`. CW remains a normal listening preset, in accordance with the user's requirement that only FT8 and FT4 open a decoder page.
- Commits: `07bccfdbe84b9f67b8157a2a033deb6758b0d274` (catalog); `561ccdcd718115356f913d00aba931a9989cd1e0` (Makefile dependency); `f4fa722fdd0b264d6f5d75ac978cf4a1523c30ee` (use ATS Mini's `uint8_t` modulation representation).
- Still pending: native menu integration, 2-second tune preview, FT8/FT4-only click routing, decoder page/lifecycle, Wi-Fi restore, UTC readiness gate, documentation/changelog, source review. No build, Actions run, or hardware test was started.

## Permanent handover/documentation rule
- Keep this handover document current throughout all ATS Mini Dev work. It is the continuity source for future chats; do not rely on chat history alone.
- Document every meaningful change, investigation result, decision, planned task, discovered issue, correction, and remaining limitation as soon as it is made or agreed. Do not defer documentation until a feature is finished.
- For code changes, record the affected paths, behavior/change summary, commit SHA, and whether it is implemented, source-reviewed, built, or hardware-verified. Never imply a stronger verification level than actually completed.
- For plans, record the agreed behavior and constraints before implementation, then update the entry as work progresses or decisions change.
- At each handover point, record the exact repository, branch, current HEAD, completed work, in-progress work, next steps, known risks, and explicit tests not run.
- Keep all work on `development`; leave `main` untouched. User performs firmware builds, GitHub Actions, and hardware tests.

## Decoder frequency UI integration — in progress (2026-11-20)
### Agreed implementation plan
- Add a dedicated full-screen `CMD_DECODER_FREQUENCIES` screen without changing any radio layout or the TEF6686 renderer.
- Add the Decoder Frequencies entry to the English, German, and Italian main-menu source files; keep each menu's item indices stable and append the new item.
- First encoder click opens the eleven-category list; click on a category opens its preset list. Encoder rotation changes the highlighted category/preset. Long press backs out one level (or returns to the main menu).
- In the preset list, a two-second idle after the last encoder movement automatically tunes the selected preset for listening. Further rotation selects another preset and restarts the two-second timer.
- Tune using the narrowest existing non-FM band range that contains the preset frequency, changing only the selected band's mode/frequency/bandwidth as needed; keep the currently selected UI layout unchanged.
- Ordinary presets return to the active radio layout on click. FT8/FT4 presets are reserved for the dedicated decoder entry/page and service lifecycle, which remain a separate follow-up stage; do not start CW/RTTY decoders.
- No firmware build, GitHub Actions run, or hardware test is to be started by the assistant.

### Decoder frequency menu — first UI milestone committed (2026-11-20)
- Added `CMD_DECODER_FREQUENCIES` and its dedicated full-screen renderer in `Draw.cpp`; the active radio layout remains selected and is only redrawn when this command is exited.
- Added the new main-menu entry at index 20 in English, German, and Italian menu sources. The existing 20 item indices were preserved by appending the entry.
- Added category and preset navigation: main menu → 11 categories → presets. Encoder rotation changes selection; long press backs to the previous level or main menu.
- Added a 2,000 ms idle preview timer in the main loop. A preset is tuned after the encoder has stopped moving for two seconds; subsequent movement restarts the timer.
- Tuning selects the narrowest existing non-FM band that covers the preset, applies the preset modulation/frequency/bandwidth, then uses the existing `selectBand()` radio path. No radio layout source file was changed.
- Normal preset click returns to `CMD_NONE` (the currently selected layout). FT8/FT4 click currently reports that the decoder page is pending; it deliberately does not launch a partial decoder. Dedicated FT8/FT4 page, UTC/Wi-Fi lifecycle, and service connection remain the next implementation stage.
- Commits: `bb8aca0d031fad4782ed20dacccbf5f910190f01` (command/API); `ba1004b43279d9e33eac387c6665d240211b7baa` (draw dispatch); `d6ae5a87b8ff17a7322a8cbd6b79e5713f2315c8` (encoder/timer/back handling); `b92963444d6c20ab7227437107ad804fb9b49b24`, `ae490b302cc5f6263f34add2e5ea7437b4d73b47`, `a376b50d7285846753ec9cb102891cba1c71e8bc` (EN/DE/IT menu integration).
- Source-level review only. No build, Actions run, or hardware test was run.

### FT8/FT4 decoder page and service lifecycle — integrated (2026-11-20)
- Added `src/ftx/FtxUi.h/.cpp`; Makefile already includes `src/ftx/*.cpp` and `src/ftx/*.h`, so no build-list change was needed for these files.
- Added `CMD_FTX_DECODER` and dedicated page rendering in `Draw.cpp`. The page shows FT8/FT4 mode, UTC time, tuned frequency/modulation, audio level, slot/block state, decoded message text, decode count, and dropped audio blocks. It refreshes every 500 ms while active.
- FT8/FT4 preset click first ensures the selected preset is tuned, then opens the matching `FtxMode` through the existing `FtxDecoderService` and shared `AudioCaptureService`. No CW or RTTY decoder path is introduced.
- Entry requires `clockAvailable()`. When UTC is unavailable, the user receives an NTP/RDS CT prompt and the decoder is not entered. When UTC is valid, the code records the configured `wifiModeIdx`, calls `netStop()`, verifies the Wi-Fi mode is off, then starts the decoder service with Wi-Fi-off and UTC-ready flags.
- On service start failure, the decoder is exited and the configured network mode is restored. On encoder click or long press from the decoder page, the service is stopped, the configured network mode is restored via `netInit()`, and the previously active radio layout is displayed again.
- Preset tuning now applies the modulation-specific default step and the preset bandwidth (falling back to the mode's default bandwidth if needed). Clicking a preset before the two-second preview completes also tunes it immediately, so a quick confirm cannot leave the radio on the previous frequency.
- Relevant commits: `82689d682a2d26b219ce65319e5ec31e28f5e50f` (FTX UI header); `d80cc1c47556ceaa571e90085a3be4f89d78d79f` (FTX page and Wi-Fi/UTC/service lifecycle); `2f5f9091f17da2b1eb8f98597870c72e58b20e31` (decoder command); `fee72b19fb756e88255ceb7c03e28a13154b7789` (display dispatch); `b7242ee353219b9966f58d7ce775044a0add344c` (main-loop lifecycle/refresh/exit); `883c8271e7bd277a3cb1ab524209cc8af5f15bdb`, `e4400645a0d66cba97907deca630a7192e35e5bb`, `63785d0bc664c96c33017875cabc71a4d1d3fb63` (EN/DE/IT decoder start/stop routing); `17151c67ba3488278f094f23f5ae485624175956`, `c5629ac3f481aa9d993de55ccd450b02b6aff4a6`, `afe5272974f5855a2a66087dd46be7401447d437` (click-time tune and preview retry); `7adbe9ce9317810000c78b4f1daf6871052ee5e3`, `3cb47cedcb284490ad748d15ee5932c977057572`, `5d63cbb5f83fce343e2d23302436dfa747ca5177` (mode-specific band step/bandwidth defaults); `ef4867f7f0b7406920ba4407cf60028ba780af61` (show tuned frequency on decoder page).
- Known limitations / verification: the decoder page currently shows decoded text and service/audio diagnostics but does not yet render the decoder waterfall. Wi-Fi restoration follows the configured network mode, not a snapshot of transient AP client/connection state. Source-level review only; no firmware build, GitHub Actions run, or hardware test was performed. First FT8/FT4 hardware decoding remains unconfirmed.

### Decoder-menu long-press edge case — fixed (2026-11-20)
- Source review found that `ButtonTracker::isLongPressed` remains asserted while the physical button is held. Exiting the decoder screen/category list could therefore allow the generic long-press handler to toggle display sleep on the next loop iteration.
- Added a one-shot `decoderMenuLongPressHandled` latch in `ats-mini.ino`, reset only after button release. The same held press now performs exactly one back/exit action and cannot fall through into the generic sleep toggle.
- Commit: `6c56ae0adefcb54ffa69c517b4f07dcb8187a7b9`.

### Latest source review checkpoint
- Current `development` HEAD: `6c56ae0adefcb54ffa69c517b4f07dcb8187a7b9`.
- Verified the three localized main-menu source arrays contain 21 entries (the new decoder-frequency item is appended at index 20); the English, German, and Italian sources all route FT8/FT4 into the new page and route exit back to the radio screen.
- Verified all 11 catalog categories and all 75 source presets remain present.
- Compared `ats-mini/Layout-TEF6686.cpp` against the pre-integration tree at `f7667fc79d6f9a565c3ad0013676a21f27cefc86`: identical blob SHA `fe31d4fe0a3621334eda1aca08bde214712dcc2f`. No TEF6686 layout file was modified.
- `main` was not written to; all commits were made with branch explicitly set to `development`.
- No firmware build, GitHub Actions run, or hardware test was performed. The next useful development step is source-reviewing the decoder timing/audio path and adding a waterfall view to the decoder page if desired; then the user can perform their own build/hardware validation.

## GitHub Actions build narrowed to OSPI-DE (2026-11-20)

- User requested that once the currently running six-way build completed, future builds should generate only the German OSPI target. The manual run `44690333439` completed successfully before this change; all six matrix jobs succeeded, including `build ospi-de`.
- Confirmed uploaded OSPI-DE artifacts from run `44690333439`: `ats-mini-dev-v1.30-165-g54a7d0d-ospi-de`, `ats-mini-v1.30-165-g54a7d0d-ospi-de-ota.bin`, and `sketches-report-ospi-de`. The run produced 18 artifacts total across all six targets. Artifact retention reported expiry on 2027-02-18.
- Updated `.github/workflows/build.yml` on `development`: matrix language is now only `de`; board matrix retains only `esp32s3-ospi` with suffix `ospi`. QSPI, English and Italian matrix entries were removed. All build steps, artifact upload logic, manual trigger, and release logic were otherwise left unchanged.
- Workflow change commit: `fefad16d8f2c6ae5a8932528f1acff2cf68abc19`.
- Future manual workflow runs on `development` will execute one matrix job only: `build ospi-de`. This workflow edit does not rebuild the current firmware; it affects subsequent runs.
- No changes were made to `main`. Hardware flashing/testing remains the user's responsibility; the successful GitHub Actions compile is not a hardware test.

## Release / future build-matrix restoration note (2026-11-20)

- User's current testing requirement is **OSPI-DE only**. Keep the active GitHub Actions build matrix narrowed to `lang: [de]` and the single board profile `esp32s3-ospi`. Do not spend CI time building QSPI, English, or Italian for routine development/testing.
- This is a convenience reduction for development/testing, **not a permanent deletion or abandonment** of the other targets. When preparing a future release, restore the additional targets if the user wants the full release matrix.
- Exact previous matrix before narrowing (from the successful manual run `44690333439`):
  ```yaml
  matrix:
    lang: [de, en, it]
    board:
      - profile: esp32s3-ospi
        fqbn: esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PSRAM=opi,CPUFreq=80,USBMode=hwcdc,FlashMode=qio,PartitionScheme=custom,DebugLevel=none
        artifact-suffix: ospi
        cli-compile-flags: |
          - --profile
          - esp32s3-ospi
          - --export-binaries
      - profile: esp32s3-qspi
        fqbn: esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PSRAM=enabled,CPUFreq=80,USBMode=hwcdc,FlashMode=qio,PartitionScheme=custom,DebugLevel=none
        artifact-suffix: qspi
        cli-compile-flags: |
          - --profile
          - esp32s3-qspi
          - --export-binaries
  ```
- To restore the full matrix for a release, change `lang: [de]` back to `lang: [de, en, it]` and reinsert the exact QSPI board block above. Keep the OSPI board block. This produces the six combinations OSPI/QSPI × DE/EN/IT.
- The existing workflow file is `.github/workflows/build.yml`; its build, artifact upload, manual `workflow_dispatch` trigger, and release job logic were retained during narrowing. Restore only the matrix unless a separately reviewed release requirement calls for another change.
- The last full-matrix run `44690333439` completed successfully: all six build jobs passed, including OSPI-DE. It produced 18 artifacts total. OSPI-DE artifacts included `ats-mini-dev-v1.30-165-g54a7d0d-ospi-de`, `ats-mini-v1.30-165-g54a7d0d-ospi-de-ota.bin`, and `sketches-report-ospi-de`.
- Current active matrix is intentionally OSPI-DE only. This note preserves the exact prior settings for later restoration; it does not itself change the workflow.

### LittleFS logo directory preparation for DAB Style — implemented (2026-11-20)
- Added `logosInit()` in `ats-mini/Storage.cpp`, called immediately after the existing `diskInit()` startup call. It creates `/Logos/` when missing and verifies that an existing path is actually a directory.
- On startup it scans only files directly in the LittleFS root and collects PNG files case-insensitively. It excludes the existing splash path `/splash.png`; directories and non-PNG files are untouched.
- Root-level PNG files are moved into `/Logos/<filename>` using LittleFS rename. Existing destination files are never overwritten; on a name collision the root-level source is left untouched. The scan is collected before renaming to avoid skipping directory entries.
- The existing `diskInit()` mount/format behavior was not modified. The helper does not format, erase, or recreate LittleFS.
- This is storage preparation for the DAB Style logo integration; it does not yet add a DAB Style layout or change the logo renderer. The MiniOS repository currently contains planning/architecture documentation for layouts and storage rather than an executable implementation of this migration, so the behavior above is implemented directly in ATS Mini Dev.
- Source-level review only; no firmware build, Actions run, or hardware test has been performed.

### DAB Style FM layout port — integrated (2026-11-20)
- Ported the DAB-style FM screen structure from the user's ATS Mini OS development branch into ATS Mini Dev as the separate `ats-mini/Layout-DABStyle.cpp` renderer. The layout includes the band/header row, valid RDS clock, Wi-Fi/battery indicators, PI-matched local sender-logo viewport, station name, large FM frequency, MHz label, PTY badge and framed RadioText row.
- Local station PNG lookup uses the migrated `/Logos/` directory and searches filenames case-insensitively for the current four-character RDS PI code. It does not initiate network logo lookup. The image is drawn from LittleFS and is not copied into firmware resources.
- Added the layout as a new UI layout choice in English, German and Italian menu source files; existing layout indices 0–7 and the existing default (TEF6686, index 5) are unchanged. DAB Style is appended as index 8.
- Special routing: when DAB Style (index 8) is selected, FM uses DAB Style; any non-FM mode/band uses Layout-Clean as the universal fallback. Returning to FM automatically restores DAB Style. When any other layout (including TEF6686) is selected, the existing normal system layout dispatch remains unchanged.
- Added the new renderer to `Draw.cpp` and the Makefile source list. No TEF6686 renderer changes were made.
- No fixed logo is needed on non-FM bands: sender PI logos are FM/RDS-specific. The Clean fallback retains its bandplan guidance and does not display a stale FM logo.
- Source-level integration only. No firmware build, GitHub Actions run, or hardware test has been performed. User must run the manual OSPI-DE build and then test FM → non-FM/All Band → FM switching and local logo rendering.

### DAB Style alternative layout and color refinement — implemented (2026-11-20)
- User requested TinyRadio instead of Layout-Clean as the non-FM fallback while DAB Style (index 8) is selected. Updated the special dispatch in `ats-mini/Draw.cpp`: FM continues to use DAB Style; non-FM bands now use `drawLayoutTinyRadio()`. Returning to FM restores DAB Style automatically. Other selected layouts and their normal dispatch remain unchanged.
- Updated `ats-mini/Layout-DABStyle.cpp`: all former green accent elements (header accent, divider, badge frame/text and RadioText frame) now use bright cyan-blue RGB565 `0x07FF`, matching the vivid blue menu frame. The large frequency digits now use white `0xFFFF`, matching the menu text. The MHz label remains cyan-blue and the other white elements remain unchanged.
- Commits: `63354f1c598fc6ad35e14a6676e6e2095011a455` (TinyRadio fallback); `87a9c04ad1ff0710e68712f659c3e28a0ac5ac68` (DAB Style colors).
- Source changes committed on `development` only. No firmware build, GitHub Actions run, or hardware test was performed. User should test DAB Style on FM, switch to a non-FM band to confirm TinyRadio, then return to FM and confirm DAB Style is restored.

## Current handoff checkpoint — 2026-11-20 evening
- Repository: private `firetvstick2k2-afk/ats-mini-dev`; active branch: `development`; latest verified commit: `5d6aa64953f890707a9f3090b46e3d353a42c606` (handoff documentation commit). Keep `main` and the public release repository untouched.
- Latest code changes: `ats-mini/Draw.cpp` routes DAB Style (layout index 8) to DAB Style on FM and TinyRadio on non-FM bands; returning to FM restores DAB Style. `ats-mini/Layout-DABStyle.cpp` replaces green accents with RGB565 `0x07FF`, matching the bright cyan-blue used by the main-menu frame; frequency digits are white `0xFFFF`. Relevant code commits: `63354f1c598fc6ad35e14a6676e6e2095011a455` and `87a9c04ad1ff0710e68712f659c3e28a0ac5ac68`.
- `DEVELOPMENT_HANDOFF.md` has been updated with those changes. A separate `NEW_CHAT_HANDOVER.md` contains the concise startup brief for the next conversation.
- Build status for these latest DAB Style changes is **pending user confirmation**. User said they were starting the manual build; no run result has been reported in this chat. Do not assume success. If the build fails, request the exact failing log/error and fix only the affected source. If it passes, ask for device verification of FM → non-FM/All Band → FM, station logo, and the updated colors.
- Routine build target remains **OSPI-DE only** via manual `workflow_dispatch`. User starts builds and flashes/tests the ATS Mini V4; assistant must not trigger or claim a build/device test without evidence.
- No changes to TEF6686 layout, default layout index (5), main branch, or public release repo.
- Next broader development priorities already agreed: (1) Speicher-/Speichermanagement review, especially LittleFS/logo storage safety; (2) review and correctly complete half-finished ports/features instead of adding more features; (3) stabilize core functions before resuming optional decoder/waterfall polish. Preserve working LittleFS mount/format behavior; do not format or erase user data.

### OSPI-DE Build-Fehlerbehebung und Development-Workflow — 2026-11-20
- Nutzer bestätigt ausdrücklich, dass ausschließlich auf `development` gearbeitet wird; `main` darf nicht als Arbeitsbranch verwendet werden.
- Untersucht wurde GitHub Actions Run #3 / ID `44800260714` auf `development`. Fehlerursachen laut Compiler: fehlendes `Menu.h` in `Layout-DABStyle.cpp` (dadurch unbekannte `getCurrentBand()`, `CMD_NONE`, `CMD_SCAN`, `CMD_FREQ`, `drawSideBar()`) sowie LovyanGFX Sprite-/LittleFS-Inkompatibilität bei `spr.drawPngFile(LittleFS,...)`.
- `ats-mini/Layout-DABStyle.cpp` angepasst: `LittleFS.h` wird vor `Common.h`/LovyanGFX geladen; `Menu.h` liefert die fehlenden Deklarationen. PNG wird nun über ein geöffnetes LittleFS-`File` als Stream mit `spr.drawPng(&logoFile, ...)` dekodiert. Logo-Suche und Fallback-Anzeige bleiben erhalten.
- `.github/workflows/build.yml` auf `development` neu strukturiert: ausschließlich OSPI-DE und Deutsch; erzeugt/lädt nur `Mini_OS_#${{ github.run_number }}.bin` als nicht archiviertes Build-Artefakt (`archive: false`, direkter BIN-Download). OTA-Metadatenprüfung, OTA-BIN, Partitions-/Bootloaderdateien, Sketch-Report und ZIP-Erstellung entfernt. Bei manuell angegebener Release-Version bzw. passenden Tag-Events wird die rohe BIN als GitHub-Release-Asset bereitgestellt.
- Commits: Code `188f0cb7ba75b99b8cb6c7a7cc160d0396f04d1c`; Workflow `9b38c9c954999269e00cb16a59014975a6e0c4a4`.
- Beide geänderten Dateien wurden nach dem Commit erneut von `development` abgerufen und auf die erwarteten Inhalte geprüft. Kein Build/Actions-Run/Flash durch Assistant. Nächster Schritt: Nutzer startet den Build manuell auf `development`; erst danach Compiler- oder Hardware-Erfolg dokumentieren.

### Future feature: NAVTEX decoder without hardware modification — noted 2026-11-20
- User wants NAVTEX support considered for ATS Mini V4 only if it works with the stock, unmodified hardware. No soldering, extra microphone, external sound card, board changes, or other hardware modifications are acceptable.
- User confirms that their ATS Mini V4 already decodes CW, RTTY, and FT8 successfully without any hardware modifications, tested with both HJ Berndt and Diamond Radio firmware. Therefore, the existing hardware/audio path is available for software-based digital decoding; this is a user-confirmed hardware test.
- NAVTEX is a future firmware-only investigation, not implemented yet. It uses SITOR-B (FEC), so a conventional RTTY decoder cannot simply be assumed to decode NAVTEX. A dedicated SITOR-B decoder/framing and error-correction path will need to be researched or implemented.
- Initial target to investigate: 518 kHz international NAVTEX; consider 490 kHz national-language service and 4209.5 kHz only after the core decoder is proven. These are candidate frequencies, not a promise of current receiver coverage or successful decoding.
- Proposed scope: inspect the already-working internal audio/DSP path used by the existing decoders; determine whether it can feed a dedicated SITOR-B decoder without disturbing CW/RTTY/FT8; then display decoded NAVTEX message headers and text on the ATS Mini screen.
- Hard constraint: do not add or recommend hardware modifications as a prerequisite. If the stock V4 audio path cannot support reliable SITOR-B decoding in firmware, stop and report the limitation rather than asking the user to modify the device.
- Priority: backlog / later feature. Do not start implementation until the user explicitly brings NAVTEX back into scope and the agreed core stability/storage review priorities have been addressed.
- No source code changed, no build run, and no NAVTEX reception test has been performed. Feasibility remains to be established.

### FT8 reset diagnosis and first stack patch — 2026-11-20
- User captured a live Android USB-CDC serial log; no PC required. The FT8 worker ran with `wf_blocks=93/93` for two consecutive FT8 slots, then panicked during the next slot.
- Exact panic: `Guru Meditation Error: Core 1 panic'ed (Unhandled debug exception)` / `Stack canary watchpoint triggered (ftx-decoder)`. ESP32-S3 rebooted and the existing Recovery Boot returned to App1 successfully.
- User recalls an earlier run resetting around block 91/95 during the first slot. Keep both observations: one run failed during a slot near completion; the latest run completed two full slots and failed on the third. The current log proves a stack-canary violation in task `ftx-decoder`, but does not yet identify the exact overflowing call/frame.
- Source inspection on `development`: `ats-mini/src/ftx/FtxDecoderService.cpp` created `ftx-decoder` with an 8192-byte stack. The worker performs `decoder_.decodeSlot()` while holding the engine mutex. `FtxDecoder::decodeSlot()` in `FtxDecoder.cpp` allocates candidate, message/status, decoded text, offsets, and tone arrays on the task stack; library decode/LDPC calls add nested stack use. This is the first area to investigate.
- First diagnostic mitigation committed to `development`: increase the worker stack from 8192 to 16384 bytes and log `uxTaskGetStackHighWaterMark(nullptr)` immediately before and after each decode, including free words and bytes. Commit: `21d6db3756f1d7332eb4f48d7da2c83dd541ba21`.
- This is a targeted diagnostic/mitigation, not a confirmed final fix. No build or hardware test has been run for this patch. User should run the manual OSPI-DE build, then observe several FT8 slots over a longer period and capture the new `[FTX][STACK]` lines. If stack canary still triggers, inspect the backtrace and reduce large local stack allocations / move suitable work buffers to controlled heap or static task-owned storage; do not blindly keep increasing stack.
- USB serial capture via Android app Serial USB Terminal works at 115200 8N1 over USB CDC. This means PC is not required for future live logs. Keep LittleFS persistent crash logging as a fallback/future enhancement, not the immediate blocker.

### Development build workflow speed-up — 2026-11-20
- User reported that development firmware builds take close to 10 minutes and compared this with MiniOS at roughly 5–6 minutes.
- Reviewed `.github/workflows/build.yml` on `development`. The prior workflow fetched the full Git history and all tags, then ran a costly disk-cleanup step before compiling. Neither is needed for a normal manually dispatched development build.
- Updated the development workflow: shallow checkout (`fetch-depth: 1`, no tag fetch); use the short commit SHA as the fallback build slug (an explicitly supplied revision is still preserved); remove the disk-cleanup step; cache `~/.arduino15` so Arduino CLI packages, ESP32 platform files, and libraries can be reused across runs.
- Workflow commit: `d421dcc0f5ac2e1398435d7ffa6039cb5fa8d6bd`.
- This is an expected speed improvement, not yet measured. The first run after the change may still need to populate the cache; compare the next two successful OSPI-DE runs. Do not change `main`; user builds manually and does not want Actions triggered automatically.
- Earlier FT8 stack-size correction: commit `5552f57f7ca66acf46ca92fb6b2ee8d6657f47f8` fixed a malformed line-comment that had hidden the `kWorkerStackBytes = 16384` definition, and retained the before/after stack high-water diagnostics. The prior note's commit `21d6db...` was not the final corrected source state.

## Verbindliche Portierungsquelle Mini_OS → ATS Mini Dev — 2026-11-20
- **Grundsatz des Projekts:** Die Funktionen und Layouts, die wir in ATS Mini Dev übernehmen bzw. weiterentwickeln, stammen aus dem Repository `firetvstick2k2-afk/Mini_OS`, Branch **`dev/first-build-preparation`** (der tatsächliche Branchname; nicht `dev/first-build-reparation`).
- **Zielrepository:** `firetvstick2k2-afk/ats-mini-dev`, ausschließlich Branch **`development`**.
- Wir portieren die relevanten Mini_OS-Funktionen und -Layouts von diesem Quellbranch nach ATS Mini Dev / `development`. Dazu gehören ausdrücklich bereits übernommene Komponenten wie **DAB Style**, **FT8-Decoder** und weitere aus Mini_OS importierte Funktionen.
- Mini_OS ist damit die maßgebliche Herkunfts-/Referenzbasis für diese Portierungen. Bei Änderungen oder Fehleranalysen zuerst den entsprechenden Stand im Quellbranch prüfen und dann die ATS-Mini-Dev-Integration auf `development` abgleichen.
- Die Portierung bedeutet nicht, dass jede Mini_OS-Funktion automatisch vollständig oder identisch integriert ist: den jeweiligen Integrationsstatus weiterhin einzeln prüfen und als vollständig / teilweise / offen dokumentieren.
- **Branch-Schutz bleibt verbindlich:** Mini_OS-Quellbranch nur als Quelle lesen; ATS Mini Dev ausschließlich auf `development` ändern. `main` und das öffentliche Repository bleiben unangetastet, sofern der Nutzer nichts anderes ausdrücklich verlangt.

## FT8 decoder display redesign — 2026-11-20
- The FT8/FT4 decoder page was visually redesigned in `ats-mini/src/ftx/FtxUi.cpp`; no CW decoder files or CW integration were added.
- Top row: tuned frequency on the left; cumulative decoded-message count and summed LDPC error count on the right (`DEC n ERR n`).
- A cyan slot-progress bar shows collected decoder blocks against the slot maximum.
- Three alternating dark/medium-blue message rows show the most recent decoded messages in larger bold text. Each row has a small country flag when its callsign prefix is recognized, the message text, and the distance on the right.
- Grid locator distance is calculated from the configured QTH locator `JO31TV` to a 4- or 6-character Maidenhead locator found in the decoded message. Missing/invalid locator displays `---`; unknown callsign prefix does not invent a flag.
- Current country-prefix/flag mapping is intentionally a starter set of common DXCC prefixes, not a complete DXCC database. Expand only with a reliable prefix dataset if broader coverage is required.
- UI keeps the latest three messages across slots; the decoder DSP/audio/slot logic was not changed. The displayed error counter sums `ldpcErrors` reported on successfully decoded messages; it is not a count of every failed decode attempt.
- Source commits: `c2af7005bc4c70a4a7c36821a83f1fc020a1288f` (initial UI) and `2eac7c1ea2a11a7fc23313db7bf76a0a96bb911a` (slot-history fix).
- Source review only; no build or hardware test has been run. Next: manual OSPI-DE build on `development`, then verify actual flag glyph/graphics, row readability, QTH distance, progress bar, and FT8/FT4 behavior.

## FT8 audio monitoring and result retention — 2026-11-20
- User confirmed the FT8 decoder has now successfully decoded messages on hardware (the latest redesigned build was not yet tested at the time of this request; this confirmation refers to the running decoder behavior).
- While the FT8/FT4 decoder page is active, receiver output volume is temporarily raised to at least 50/63 via `rx.setVolume()` so the user can hear the received signal and the existing audio tap receives the higher output level. If the user's volume is already above 50, it is left unchanged. The exact previous volume is restored on decoder exit. The ADC sample buffer and decoder DSP path are not digitally amplified or modified.
- When a slot has zero decoded messages, `FtxDecoderService::decodeAndPublish()` now keeps the last non-empty published result set instead of replacing it with an empty array. This complements the UI's three-message rolling history so a weak/empty subsequent slot does not wipe the last successful decodes.
- Commits: UI/audio volume `4e6d9c8caf325e336cf32ef56e36b484dc442c48`; empty-slot result retention `c0b3a3111d76410bb27bfff7dc5a1c635ee95d0d`.
- No build or hardware verification was run for these two changes. User should manually run the OSPI-DE workflow on `development`, check audible volume during FT8, confirm volume restoration on exit, and verify that two prior messages remain visible when the next slot has no successful decode.

## FT8/FT4 decoder display polish — 2026-11-21
- Unknown/unmapped country flags are now displayed as a dark-blue badge with a bright cyan border and bold cyan country-code text, instead of the subdued fallback label.
- The empty-history placeholder now reads `Waiting for FT8/FT4 decodes...` in bold cyan rather than muted gray.
- Only `ats-mini/src/ftx/FtxUi.cpp` was changed; decoder DSP, audio capture, slot timing, and message retention are untouched.
- Code commit: `6bec9ae62e3ef7858b6ebf513fc694e463a24c8d`. Source-only change; no build or hardware test has been run. User should run the manual OSPI-DE workflow on `development`.

## RTTY decoder port — upstream engine imported (2026-11-21)
- User explicitly rejected the previous ATS Mini Dev RTTY decoder because it did not work and instructed a clean import from `https://github.com/joaquimorg/ham_decoder`, starting from zero. The prior RTTY implementation is not being reused.
- Imported the upstream MIT-licensed Baudot/ITA2 DSP engine into `ats-mini/src/rtty/RttyDecoder.cpp` and its public API into `ats-mini/src/rtty/RttyDecoder.h`. Added the upstream MIT license as `ats-mini/src/rtty/LICENSE.md`.
- The upstream project expects `DSP_SAMPLE_RATE`; this isolated adaptation defines it as **4000 Hz**, matching the existing ATS Mini `AudioCaptureService` GPIO11 stream. The upstream default is 45.45 baud, with its own configurable tone pair, baud rate (30–300), polarity auto/normal/reverse, squelch and ITA2 shift handling. No resampling was added.
- Added `src/rtty/*.cpp` and `src/rtty/*.h` to the ATS Mini Makefile's source/header wildcards so the imported engine is compiled with the firmware.
- This is **engine import only**, not a completed usable RTTY decoder page yet. Still required: integrate a reliable two-tone FSK detector / tone-pair tracking with the 4 kHz stream; create an isolated RTTY capture/service and connect it to the decoder; add the requested CW-style RTTY UI with four text rows, frequency upper-left and receive/status upper-right; wire menu/navigation and cleanly release audio capture on exit.
- The RTTY engine consumes float samples and requires a detected pair of audio tones. Do not feed raw ADC values or assume tone frequencies; normalize the existing 12-sample audio blocks and design/test a stable tone-pair estimator before claiming decode functionality.
- **Hard isolation rule:** do not modify any file under `ats-mini/src/ftx/`, do not modify FT8/FT4 DSP, capture, slot timing, UI, settings or menu behavior as part of RTTY. FT8/FT4 is frozen and must remain untouched.
- Target repo/branch: `firetvstick2k2-afk/ats-mini-dev`, branch `development` only. Source repo remains read-only. User starts Actions builds and hardware tests; no build, Actions run, or device test has been performed for this import.
- Commits: engine `52632c6318c81df19a57eef037d0618ef445a6ee`; API header `e398a85f65ceeb037d82423c27adfa70a106e9e6`; MIT license `54f312dd6ee40cf254f67dc68bde6320e6c11043`; Makefile integration `e9f4c7e43d0a6d0359a8f3796808f608098ee871`.

## RTTY decoder integration — 2026-11-21
- Corrected the case-sensitive include in `ats-mini/src/rtty/RttyDecoder.cpp` to `#include "RttyDecoder.h"` (commit `bb2e9cfff95596d6c4f00a4c0e140639c7b3a11d`). This matches the actual header filename and avoids a guaranteed include lookup failure on case-sensitive build environments.
- The RTTY engine remains an imported, standalone module only. It is not yet connected to `AudioCaptureService`, because it requires a robust two-tone FSK estimator/tracker before `rtty_process()` can be called with valid tones.
- Do not feed raw ADC samples to the engine. The capture stream is 4 kHz signed ADC data; a dedicated RTTY path must remove DC, normalize to float, estimate mark/space tone frequencies and confidence, then feed the engine. Keep this path isolated from all files and behavior under `ats-mini/src/ftx/`.
- CW reference UI source has not yet been located in the currently available `Mini_OS` branches/paths. Do not invent a substitute layout or copy the generic `Layout-Decoder.cpp` as if it were the CW reference. Need locate the exact existing CW layout in the correct Mini_OS source location before building the RTTY four-row screen.
- No build, GitHub Actions run, flash, or hardware test was performed for this correction.

## RTTY decoder — implementation update 2026-11-21

### CW reference recovered
- Exact reference found read-only in `firetvstick2k2-afk/Mini_OS`, branch `dev/first-build-preparation`, file `firmware/ats-mini-os/src/display/DisplayDriver.cpp`, function `drawLegacyCWPage()`.
- RTTY screen follows that visual layout: black/navy background, upper frequency/status bar, four alternating deep-blue text rows, RX indicator and bottom encoder hint. FT8/FT4 display is not changed.

### RTTY implementation on `development`
- Imported ITA2/Baudot engine remains in `ats-mini/src/rtty/RttyDecoder.cpp/.h`.
- Added `RttyService.cpp/.h`: separate GPIO11 ADC capture task at 8 kHz, independent of the shared 4 kHz FT8/FT4 audio capture; queue/worker separation; DC removal; Goertzel tone-pair search from 300–3500 Hz; automatic polarity; engine input normalization.
- 8 kHz is intentional: standard 2125/2295 Hz audio tones cannot both be represented by a 4 kHz sample stream. Do not change `AudioCaptureService` or any FTX files to accommodate RTTY.
- Added `RttyUi.cpp/.h`: four-row CW-style screen, receive indication, 45.45 / 50 / 75 baud selection by encoder rotation, click or long-press exit. Wi-Fi is paused while the decoder runs and restored on exit; playback volume is temporarily raised and restored.
- The RTTY decoder screen is a dedicated command and is not routed through the FT8/FT4 screen.

### Decoder Frequency presets
- `DecoderKind::RTTY` is now assigned to all five dedicated amateur RTTY presets (80/40/20/15/10 m).
- Also assigned to the Pinneberg DDH/DDK entries and the DWD RTTY entries (3.855 MHz is weather fax, not RTTY).
- DWD weather-fax presets (7.880 and 13.882 MHz) remain listen-only and are deliberately not sent to the RTTY decoder.
- The decoder-frequency menu opens the RTTY screen for entries tagged `DecoderKind::RTTY`; frequency preview/tuning remains the existing mechanism.

### Verification and limitations
- FT8/FT4 source files and existing capture implementation were not edited for RTTY. TEF6686 layout and LittleFS/storage code were not edited.
- Static source review only; no compiler build, GitHub Actions run, flash or on-air RF validation has been performed. The current GitHub integration exposes read operations and repository file commits but no workflow-dispatch action, so the OSPI-DE workflow was not started from this session.
- The Goertzel pair estimator and real RF decoding still require validation with an actual RTTY signal. The selected baud is manual (45.45 / 50 / 75); tone pair and polarity are automatic. The current implementation is a first build candidate, not yet a hardware-verified decoder.
- Next: user starts the manual OSPI-DE workflow on `development`; fix any compiler errors from its log before hardware reception testing.

## Correction: Pinneberg weather fax vs RTTY (2026-11-21)
- Corrected `DecoderFrequencyList.h`: 3.855 MHz (DDH3) is FAX, not RTTY. The preset is now `DWD FAX 3.855` with no RTTY decoder route.
- 7.880 MHz (DDK3) and 13.8825 MHz (DDK6) are also FAX and remain outside the RTTY decoder.
- Pinneberg RTTY presets are the text services: 147.3, 4583, 7646, 10100.8, 11039 and 14467.3 kHz. RTTY 147.3 kHz uses a narrower 85 Hz shift and needs a suitable detector configuration/test.
- Source checked: DWD maritime weather service frequency table and DWD RTTY transmission plan. Keep weather fax and RTTY as distinct decoder types.

## RTTY BFO control — 2026-11-21
- Added a three-state encoder control cycle on the RTTY page: **BAUD → BFO AUTO → BFO MANUAL → BAUD**. A short click changes the control mode; long press still exits the decoder.
- In BAUD mode, encoder rotation selects 45.45 / 50 / 75 baud as before. In BFO MANUAL mode, rotation changes the receiver's real SI4735 SSB BFO in 5 Hz increments. The manual range is limited to ±250 Hz from the BFO value present on decoder entry.
- BFO AUTO mode estimates the detected FSK pair's center and gently adjusts the radio BFO toward the conventional 2210 Hz audio center, with an 18 Hz deadband, 8 Hz maximum correction per adjustment, and a 500 ms adjustment interval. It is an initial automatic centering strategy and requires RF validation; non-standard tone plans (including the 85 Hz DDH47 shift) still need separate testing.
- The RTTY screen footer displays the active encoder mode and current BFO offset. On decoder exit, the entry BFO and original volume are restored. RTTY remains isolated from FT8/FT4; no FTX files, shared audio capture, TEF6686 layout, or LittleFS code were changed.
- Source-only implementation on development; no compiler build, Actions run, flash, or hardware test was performed. The automatic correction direction/response and audible result must be confirmed on the ATS Mini V4 with a known RTTY signal before calling this validated.

## RTTY preset baud defaults — 2026-11-21
- Added a recommended baud-rate field to each decoder frequency preset. The five amateur HF RTTY presets default to **45.45 baud**; all six DWD/Pinneberg RTTY presets (including DDH47) default to **50 baud**.
- When the user opens an RTTY preset, the selected preset's baud rate is passed into the RTTY UI, selected in the encoder's BAUD mode, applied to the decoder service immediately, and shown in the top-right RX/NO RX status (e.g. `NO RX 50.00Bd`). Encoder selection remains available for manual override.
- The RTTY decoder API retains a 45.45 baud default for any non-preset entry. No FT8/FT4 files, DSP, audio capture, TEF6686 layout, or LittleFS/storage code changed.
- Source-only change on `development`; no build, Actions run, flash, or hardware test performed. User starts the manual OSPI-DE workflow.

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
- Preview rollback also restores the target band's previous saved frequency/mode/step/bandwidth, not just the original active VFO, so browsing another band does not leave behind a modified band-memory frequency. If the radio reports a tune mismatch, the provisional tune is rolled back as well.
- Implementation is isolated to `ats-mini/src/ftx/FtxUi.cpp`; no FT8/FT4 DSP, audio-capture, slot timing, RTTY, main Decoder Frequencies menu, TEF6686, or LittleFS code was changed.
- Source-only review. No build, GitHub Actions run, flash or hardware test was started. User should manually build OSPI-DE on `development` and verify initial auto-preview, timer restart while scrolling, audible speaker override/restore, click-to-commit, and long-press restoration.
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

## DAB layout menu label (2026-11-21)
- The UI Layout menu entry at index 8 is now labeled simply **DAB** in German and English; the explanatory FM-only suffix was removed.
- The existing behavior is intentionally preserved: on FM the DAB Style renderer is used; on non-FM bands the existing TinyRadio fallback remains active.
- No renderer or fallback logic is changed by the label-only adjustment.

## DAB layout visual and logo corrections (2026-11-21)
- DAB layout accents now use RGB565 `0x001F`, matching the vivid blue main-menu frame instead of cyan.
- FM and PTY labels use centered text datum and the vertical center of their boxes. RDS RadioText is centered in its ticker frame.
- RDS clock moved down to the vertical center of the top status row. Wi-Fi indicator moved further left of the battery voltage/icon.
- Logo lookup now normalizes directory-entry paths to the `/Logos/<filename>` form before opening a PI-matched PNG. The existing LittleFS logo directory/migration logic is unchanged.
- Only `ats-mini/Layout-DABStyle.cpp` and these handoff notes were changed. Source-only; no build or device test performed. If logos still do not appear, check that the flashed LittleFS image contains PI-named PNG files in `/Logos/` and confirm the station's received PI code.

## DAB Style station logos — Mini_OS port (2026-11-21)
- Ported the Mini_OS `StationLogoClient` behavior from `firetvstick2k2-afk/Mini_OS`, branch `dev/first-build-preparation`, into ATS Mini development.
- Added `ats-mini/StationLogoClient.cpp/.h`: asynchronous FreeRTOS lookup task, mutex-protected RAM image buffer, PSRAM-first/internal-heap allocation, 220 KB image limit, PNG/JPEG signature validation, 5 s connect and 7 s request timeouts, strict redirects, and the same deliberately insecure TLS setting as Mini_OS.
- Lookup order: local PI match in `/logos/`; if absent and Wi-Fi is already connected, FM-DX Station Logo lookup for D-prefixed PI (program-suffixed PNG candidates from expected name, RDS station name and RadioText, then PI PNG/JPG/JPEG); finally Radio Browser Germany fallback with exact normalized station-name match and PNG/JPEG favicon.
- Successful HTTPS remote logos are cached in `/logos/<PI>_REMOTE.png|jpg`; image bytes are held in RAM for rendering. The DAB layout renders PNG/JPEG proportionally in the existing logo viewport and shows SEARCHING / NO LOGO / LOGO ERROR states.
- ATS Mini-specific directory rule confirmed by user: `/logos/` lowercase only. At every boot, `logosInit()` scans LittleFS root for PNG files, skips `splash.png` case-insensitively, and renames other root PNGs into `/logos/`. Existing destination files are not overwritten. The logo client itself searches only `/logos/` (no `/Logos` or root fallback).
- Startup initializes the logo client after LittleFS migration. The initial offline lookup can still load a local logo; if Wi-Fi becomes available afterward, the same station key is retried immediately rather than waiting for the 60-second online retry interval.
- Changed: `ats-mini/StationLogoClient.cpp/.h`, `ats-mini/Layout-DABStyle.cpp`, `ats-mini/Storage.cpp`, `ats-mini/ats-mini.ino`.
- Source-only port. No GitHub Actions build, flash, or hardware/network test was started. User should manually run the OSPI-DE build on `development`, then test local PNG/JPG/JPEG display, root PNG migration (including splash exclusion and duplicate handling), online FM-DX lookup, Radio Browser fallback, offline behavior, cache persistence and station changes.

## CW decoder port — 2026-11-21
- Ported the Mini_OS CW Goertzel DSP core from `firetvstick2k2-afk/Mini_OS`, branch `dev/first-build-preparation`, reference SHA `924bc6c6c38bf6eaa9eccc738b159b921cac7ab6`, into `ats-mini/src/cw/CwDecoder.h`.
- Ported `CwDecoderService` from Mini_OS reference SHAs `30af4436dc8ef5705db17d9848014885b2886b73` (header) and `8a2c29ae72cf38473fe214bd5a26d2fce9093dc9` (implementation). Added a mutex-protected tone-frequency setter and decoder reset.
- Added `CwUi.h/.cpp`: dedicated 320×170 decoder page, live text, RX/no-RX state, WPM, ADC level, default 700 Hz tone, selectable tone choices (400–900 Hz), actions for tone, clear text, reset, back and exit.
- The CW service subscribes to the existing 4 kSamples/s `AudioCaptureService`; it creates no additional ADC sampler. A singleton accessor was added and FT8/FT4 now use that same capture instance, allowing CW and FT8/FT4 to share the one GPIO11 capture task without running simultaneously.
- Added `DecoderKind::CW`, tagged all nine existing CW presets, routed CW preset selection into the CW page, and added direct CW Decoder menu entries in German and English. Added `CMD_CW_DECODER` and encoder rotate/click/long-press/tick/display dispatch.
- **Existing architecture discrepancy found during source review:** current `RttyService.cpp` still owns a separate 8 kSamples/s ADC capture task; it does not subscribe to the 4 kSamples/s `AudioCaptureService` despite the earlier handoff description. RTTY was deliberately left unchanged to avoid risking its working demodulator. CW itself adds no new sampler; CW and FT8/FT4 share the 4 kSamples/s singleton.
- Changed files: `ats-mini/src/cw/CwDecoder.h`, `CwDecoderService.h/.cpp`, `CwUi.h/.cpp`, `ats-mini/src/audio/AudioCaptureService.h/.cpp`, `ats-mini/src/ftx/FtxUi.cpp`, `ats-mini/src/radio/DecoderFrequencyList.h`, `ats-mini/Menu.h`, `ats-mini/Menu_german.cpp.src`, `ats-mini/Menu_english.cpp.src`, `ats-mini/Draw.cpp`, `ats-mini/ats-mini.ino`.
- Source-only implementation. No GitHub Actions build, local firmware build, flash or hardware test was run. User must build OSPI-DE and test CW reception, tone selection, WPM/level display, clear/reset, CW preset launch, direct menu launch, long-press exit, and restoration of configured Wi-Fi. Also regression-test FT8/FT4 and RTTY separately.
- Commits: `25775d1dfba9519ce04be67e05903340a5b4a54d`, `401eb98d99d5f2219e57496d8d64f9f4b9e44ab3`, `3dbdad4d9925ddd737aa6a18c2f1b55ebb5a965d`, `2d917e58a06943fcf39c68941a6ee169658da470`, `a764c87925b5e0387e234de4ebc5e962ad5f83fb`, `9ac9dc1633ff2c21c73b1d92802a64a2dc239a25`, `965adc959e29ddacf222934c4a6883fd01d3b4d8`, `bbed86448b7b99f61ca02df08d0cef07f32d312c`, `2559340c50e8444459ebc7346da96131a089222d`, `e970b9cf5a71e8e85e5a01ca687bfce9967e3ac2`, `cbda87aa0f2b404b69e34be4bae752644916f09f`, `cdbff5f06915a8934237464aa67b1f1da6dc5a92`, `9b98c518ce01848e2922f3ae69af4b4dad5b1538`, `04d595c9c5205d0dadf5e99a8dc438ff72ef911a`, `9de4ceda973e6e25c1060eaf74670a3bedfddd97`, `faff7cd6ff8695ae5511935d6a9240388d7f4a09f`, `256098b22d8572f5a1d4f309971f816f113f2610`, `866a7798908eafe729a34b03b9489b0b53b4e2a7`.

## RTTY quick presets submenu — 2026-11-21
- Added a dedicated **RTTY PRESETS** entry inside the already-running RTTY decoder's encoder-click action menu. This is separate from the top-level `Decoder Frequencies` browser; that global browser is not modified by this task.
- The submenu filters the shared `kDecoderFrequencyPresets` list by `DecoderKind::RTTY`. It exposes all 11 currently tagged RTTY entries: five amateur-band presets (80/40/20/15/10 m) and six DWD/Pinneberg RTTY frequencies (147 kHz DDH 47, 4583 DDK 2, 7646 DDH 7, 10101 DDK 9, 11039 DDH 9, 14467 DDH 8). Weather-FAX-only entries are not tagged RTTY and are intentionally excluded.
- Preset browser behavior follows FT8: encoder rotation changes the selection; after 2 seconds without further rotation, the receiver provisionally tunes to that preset and displays WAIT/LISTEN. The preview remains until another rotation or click. Rotating again restores the original VFO/band/BFO before scheduling the next preview. A short click commits the selected frequency, applies that preset's recommended baud (45.45 or 50 Bd), resets RTTY polarity to AUTO and resets the decoder. If clicked before the 2-second preview, it applies the selected preset immediately.
- During preview, speaker mute is temporarily released and the external amplifier is temporarily enabled when required; the prior speaker/amp state is restored on preview cancel or acceptance. Exiting the RTTY decoder while previewing also restores the original receiver state.
- RTTY action menu now uses the FT8 action-menu geometry, dark-blue panel (`0x1036`), cyan border (`0x07FF`), blue selection row (`0x0359`), white selected text and cyan headings. The RTTY decoder receive page itself is unchanged.
- Source-only change in `ats-mini/src/rtty/RttyUi.cpp`. No build, Actions run, flash or hardware test was started. User should run OSPI-DE build on `development` and test all 11 presets, 2-second preview, audible speaker audition, rotate-to-cancel/next, click-to-commit, baud selection (45.45/50 Bd), BFO restoration, and decoder exit. Re-test FT8/FT4 and CW for regressions.
- Code commits: `5941a11ea95a2c0f12ce0f8d28c030dda44036ba` (submenu/preview), `d9361fd80c40b7852e78780a3ceb7d2c4eaab1a3` (scope correction), `5c8cbdbdee7047b3875f9e28316578cbc8627b06` (speaker/amplifier preview handling), `b036dbcd234f7fc5577b46d7bfc4335a205fe19a` (preserve RTTY tone-pair status in the FT8-style action menu).

## RTTY 147 kHz low-band workaround and USB preset (2026-11-21)
- Added an experimental 147 kHz handling path only inside the running RTTY decoder's `RTTY PRESETS` submenu. The shared top-level `Decoder Frequencies` list and `DecoderFrequencyList.h` were deliberately left unchanged.
- The existing `PINNEBERG DDH 47` 147 kHz AM preset now selects the receiver's normal 150 kHz lower-edge band, temporarily lowers that band's minimum to 147 kHz, initializes the receiver at 147 kHz USB, then reselects the same band at 147 kHz AM. The original band minimum is restored immediately after initialization. This approximates the USB-then-AM workaround reported by the user; it is experimental and requires device validation.
- Added a separate local-only `PINNEBERG DDH 47 USB` 147 kHz USB preset immediately after the AM preset. Both presets use 50 baud and the existing two-second WAIT/LISTEN preview/commit flow. The extra USB entry is generated locally in `RttyUi.cpp` and does not change the shared frequency catalog or main menu.
- The preview rollback still restores the complete original target-band snapshot, including its original 150 kHz minimum. On commit, the temporary minimum is already restored.
- Changed only `ats-mini/src/rtty/RttyUi.cpp` for the implementation. No RTTY DSP/capture, other decoders, top-level Decoder Frequencies menu, FT8/CW, layouts, Wi-Fi, LittleFS or Web UI behavior was changed.
- Code commit: `6f041ec34c24f462e3a9ac1d3e8961800df6b62e`.
- Source-only change. No GitHub Actions run, build, flash or hardware test was started. User should manually build OSPI-DE on `development` and test both 147 kHz entries: confirm the AM entry actually produces audio after USB→AM initialization, confirm the USB entry can receive/decode RTTY, and verify preview cancellation restores the previous band and 150 kHz floor.

## FT8 country-code fallback styling (2026-11-21)
- In `ats-mini/src/ftx/FtxUi.cpp`, the fallback for countries without a drawn flag now paints over the generic flag outline and displays only the cyan two-letter country code (for example `PL`). No surrounding rectangle/badge remains.
- Actual drawn flags retain their existing border and appearance.
- Only the unknown-flag fallback rendering changed. No country mapping, message parsing, FT8 DSP, slot timing, or Actions menu behavior changed.
- Code commit: `5605a3b672421f6b450f326a4cb7cc53c93e25eb`. Source-only; no build or hardware test performed.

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

## Korrigierte verbindliche Entwicklungsreihenfolge — 2026-11-21

   - Ausschließlich Empfang: keine Sendefunktion, kein Encoder, keine PTT, kein TX-Menü und keine TX-Hardware.
   - Bestehende Audio-Infrastruktur nach Prüfung verwenden und abonnieren, keinen zweiten ADC-Sampler starten. LILYGO-GPIO11/SPI-Ausschluss erhalten.
   - FT8/FT4, CW, RTTY und bestehende Layouts schützen.
2. **FM DX**
   - Eigener FM-DX-Menümodus mit den tatsächlich vom SI4735 unterstützten Bandbreiten und AUTO.
   - Fokus auf bestmögliche Selektivität/Trennschärfe; keine nicht unterstützten TEF6686-Bandbreiten vortäuschen.
   - Im Anschluss separater Audio-FFT-Prototyp: weiße, schmale Peaks auf dunklem Hintergrund, schnelle Reaktion und weicher Abfall. Eigenes Testlayout, vorhandene Layouts unverändert lassen. Auch demoduliertes FM-Audio (Sprache/Musik) untersuchen. Erst den tatsächlichen Audio-Datenpfad prüfen und vorhandene Samples wiederverwenden, keinen zweiten ADC-Capture starten.
3. **Wetter portieren** – aus Mini_OS, Branch `dev/first-build-preparation`.
4. **Newsticker portieren** – aus Mini_OS, demselben Quellbranch.
5. **Mondphase portieren** – aus Mini_OS, demselben Quellbranch.
6. **NAVTEX** – eigener SITOR-B/CCIR-476-Empfangsdecoder mit Synchronisation, FEC, Nachrichtenrahmen, 518/490/4209.5-kHz-Presets, Live-Text und LittleFS-Archiv. Vollständige und unvollständige Nachrichten unterscheiden; Duplikate erkennen.
7. **Übrige Decoder** – danach WEFAX, DSC, SSTV, PSK31/63, Olivia/Contestia und weitere geeignete Empfangsmodi.

### Verbindliche Arbeitsregeln
- Ausschließlich `firetvstick2k2-afk/ats-mini-dev`, Branch `development`; `main` bleibt unangetastet.
- Keine NAVTEX- oder weiteren Decoderarbeiten vor den Punkten 1–5.
- Nutzer startet Builds/Actions manuell und testet auf dem ATS Mini V4. Assistant startet keine Builds/Actions und behauptet keine Hardwareprüfung.
- Nach jedem wesentlichen Arbeitsschritt beide Handoff-Dateien aktualisieren.

- Rechecked the live `development` branch, `AGENTS.md`, development guide, Makefile, shared audio capture and FT8 engine/UI before continuing.
- Confirmed the official USB-only and timing requirement: the receive window is aligned to 15/10/6/30-second frame boundaries; an error greater than roughly two seconds can prevent decoding. No synthetic UTC or guessed timing will be used.
- Added the requested receive-screen behavior to the plan: line-by-line incoming text, automatic upward scrolling in live-follow mode, pause/resume and manual history scrolling. Reception and optional logging must continue independently of the visible scroll position.
- No compile, GitHub Actions run, flash, or hardware test was performed.

- AUTO/MULTI speed detection remains a planned feature after individual modes are validated. Accept a speed only after mode-specific synchronization, channel decode and CRC validation. Benchmark parallel mode decoding against a lower-cost candidate scheduler; do not overload the ESP32-S3.

- NORMAL at 4 kHz is 640 samples/symbol, 160 ms/symbol, eight orthogonal tone bins spaced 6.25 Hz. Confirm the receiver's actual audio center/passband and GPIO11 capture response on the hardware; a center near 1 kHz is only an initial measurement target, not an assumed setting.
- A 15-second mono int16 raw ring window is 120,000 bytes. Keep AudioCaptureService callbacks producer-only and short; DSP, sync search, LDPC and parser belong in a worker. Count overruns and reject frames with audio gaps.
- Source-only documentation update. No firmware code, build, Actions, flash or hardware test performed.

- Inspected the actual AudioCaptureService implementation. GPIO11 uses software-timed analogRead(), not I2S/DMA; 4 kHz is the scheduler target, not yet a verified low-jitter hardware sample clock.
- Blocks contain 24 samples (nominally 6 ms). The callback timestamp is wall-clock gettimeofday() back-calculated at delivery, not a per-sample monotonic timestamp. The capture task yields and resets its timing base every 2,000 samples.
- Keep the callback producer-only; do analysis in a worker. Do not alter the shared sampler or existing FT8/CW/RTTY consumers before measurements. Preserve the LILYGO GPIO11/SPI exclusion.

- Nutzer bat um kurze Übergabe, da der Chat träge/voll wird. Beim nächsten Chat direkt hier fortsetzen; keine erneute Grundsatzplanung nötig.
- Aktive Arbeit ausschließlich im Repository firetvstick2k2-afk/ats-mini-dev, Branch development. Main bleibt unangetastet.
- Letzte Handoff-Commits: DEVELOPMENT_HANDOFF.md 29f6ed05530332acfbf305e91aaef273e064fe64; NEW_CHAT_HANDOVER.md 4a96910b5c75ca9e0c1c711e6dca10f4cb38aa1b. Diese beiden Dateien werden mit dieser Übergabe erneut aktualisiert.
- Wichtiger Befund: GPIO11 wird softwaregetaktet per analogRead() abgetastet, nicht I2S/DMA. 4 kHz ist nur der Sollwert. 24 Samples/Block (nominal 6 ms), gettimeofday()-Zeitstempel bei Übergabe, yield und Zeitbasis-Neustart alle 2.000 Samples. Jitter/Drift sind noch nicht gemessen.
- Vor Messdaten keine Änderungen am gemeinsamen Sampler und keine Eingriffe in FT8/FT4, CW oder RTTY. LILYGO GPIO11/SPI-Sperre erhalten. Kein zweiter ADC-Sampler.
- Danach erst DSP/Synchronisation, LDPC/CRC und Protokollparser unabhängig testen; UI, Presets, Offline-Timing und Logging später. Kein GPLv3-Code direkt in MIT-Repo kopieren.

- begin() attaches only after the shared capture service is running; the existing LILYGO_SI473X GPIO11/SPI guard is preserved.
- The capture callback records a monotonic esp_timer_get_time() observation, copies at most one 24-sample block into a bounded 96-block FreeRTOS queue, updates minimal callback/drop counters, and returns. It ignores the wall-clock utcStartMicros for cadence measurement.
- A separate low-priority worker measures callback-to-callback interval min/max/mean, estimates effective output rate from delivered block cadence and sample counts, detects long gaps/missing-block estimates, and computes per-window ADC min/max, mean/DC, AC RMS and near-rail sample count. It also retains the newest 4,096 raw samples (about 1.024 s at nominal 4 kHz) in a PSRAM-first ring buffer (internal-heap fallback) for a later spectral-analysis stage.
- Important measurement limit: callback cadence estimates the scheduler's delivered block rate; it cannot measure the individual analogRead interval or intra-block sample jitter. Do not call the sample clock stable based on these metrics alone.
- Source-only review; no build, repository checks, GitHub Actions run, flash or hardware measurement was performed. The service is not yet compiler-verified or device-tested.

- Playback is generated at the nominal 4 kHz input rate, with 79 symbols of 640 samples each (160 ms / 6.25 baud), eight tones spaced 6.25 Hz apart around a 1 kHz audio center, and ADC-style unsigned-offset samples centered near 2048. The monitor temporarily unsubscribes only its own live GPIO11 subscriber, processes generated blocks in its existing worker, then resumes live capture automatically.
- Commits: monitor API 25d2723c6a97e92b48671481b1395b279d73d16f; playback worker b889bd8d3dbc36917097823ce79365110b969762; monitor UI controls 0ed599949f1ed0b5f428b36ec501bdad7e9db337; ADC-range correction fa04aa000084fd63524753addd412689600e8436; UI header fd822658bd84d152f8b299ed13788fb266b4343e.
- Scope remains development only. No build, GitHub Actions run, flash or hardware test was started. The new code is not compiler-verified.

- UI follow-up: while the synthetic source is active, the monitor now labels it SYNTH / NOMINAL 4 kHz instead of implying GPIO11 is being sampled (commit 6f659ff205a64b6922ee772c5a882e0fe26fb927).

- Pre-build source review checked the current AudioCaptureService contract, monitor queue/worker, menu dispatch, display route, Makefile wildcards and board guard. The capture task uses GPIO11 analogRead at a nominal 4 kHz and delivers 24-sample blocks; its callback wall-clock timestamp is ignored by the monitor. The displayed rate is inferred from block delivery timestamps and known block sizes, not per-sample timing. The test playback's 6 ms worker pacing is scheduler-based, not a precision sample clock.
- Best-case synthetic-playback display: source label SYNTH / NOMINAL 4 kHz; estimated output rate near 4,000 Hz; block interval near 6,000 µs; ADC min/max roughly 848/3248; DC mean near 2048; AC RMS near 849; DROP=0, GAP=0, CLIP=0. These are approximate expectations for the generated sine and scheduler-paced blocks, not strict acceptance thresholds. Short-term interval min/max may vary with scheduling.
- Build is still pending and must be started manually by the user on development; do not run Actions or touch main. If the screen reports capture failure, metrics never become valid, or the synthetic values are substantially outside the expected range, photograph the display and report whether it was LIVE or SYNTH. If queue drops/gaps or clipping persist, report the counters and values before proceeding to decoder DSP.

- Lifecycle hardening (commits a9ed0983ed0cbe25f4d5d3a8e2676cbc44bad4bd and 917491b5a01dd728d47cc3c0084a6b008dbefd66): each queued audio block carries a source-generation tag. Source switches invalidate in-flight/stale callbacks so a GPIO11 block cannot be mistaken for synthetic playback or leak into the resumed live stream. This is source-reviewed only; no concurrency stress test or build has been run.

- Follow-up to the source-generation guard: generation reads/increments are now serialized with the monitor's portMUX critical section so the UI stop action and worker auto-completion cannot lose a concurrent increment. Commits b707dc93a9b195a934576154d486655e361cf747 and df014139b7e3311072749fdced86d2e8c6ebbfd9. Still source-reviewed only; compile/runtime validation remains pending.

- Commit: 959e58308b4982fa96e3a754c7bc4f0249b55597.
- Keep all work on development; do not touch main. No compile, Actions run, flash or hardware test was performed for the UI change. User starts any build manually.

- No firmware code, build, GitHub Actions run, flash or hardware test was performed in this research step. Work remains on development; main untouched.
- Documentation commit: 746dac66148af67abd18e196d08afc66924c70de.

- Result reports expected-tone/best-tone and expected-tone/total-tone ratios, minimum pilot ratio, pilot energy and number of strong pilot matches. It is deliberately only a candidate metric; it does not search time/frequency, decode data symbols, LDPC/CRC or emit messages.
- Next: host C++ tests with timing/frequency offsets, gain/noise and negative cases; then design a 50,560-sample (12.64 s / about 101 kB int16) bounded receive window. The existing 4,096-sample diagnostic ring is too short for a complete NORMAL frame.
- LDPC/CRC/message decode remains blocked until an exact interoperable LDPC construction is lawfully available from an independent source. Preserve MIT; no GPL-derived tables.
- No build, Actions, flash or hardware test. Code is not yet compiler-verified on ESP32. Commit sequence: `ce29d934a06c25cf7b7a55b89901dc4d3eaa3575` (header), `3fa1917feb7e169d259f202763e26844253ff9f2` (implementation), `963e83b7bc715a6d212547a36686a7c0b69ca205` (decoder-plan update).

- Next: trigger the existing OSPI-DE workflow on a development push after the workflow trigger update. Artifact remains a single raw `Mini_OS_#<run>.bin`, with no partition files and no release on branch pushes. Then user manually flashes and follows the first monitor/firmware validation steps. Decoder remains sync-metric-only; no message decode claim.

- Internal test playback contains the NORMAL Costas sequence at symbols 0–6, 36–42 and 72–78, with deterministic non-protocol tones in data positions. The completed local frame is evaluated at its known start and nominal frequency using the existing independent Costas metric.
- This milestone does not implement blind live-air acquisition, LDPC/CRC validation, or received-message decoding. GPIO11 audio quality, PSRAM, timing and display behavior still require hardware testing.

- Internal test playback contains the NORMAL Costas sequence at symbols 0–6, 36–42 and 72–78, with deterministic non-protocol tones in data positions. The completed local frame is evaluated at its known start and nominal frequency using the existing independent Costas metric.
- This milestone does not implement blind live-air acquisition, LDPC/CRC validation, or received-message decoding. GPIO11 audio quality, PSRAM, timing and display behavior still require hardware testing.

## FT8/FT4 display polish (2026-11-21)
- FT8/FT4 message-row fills changed to black while retaining the blue row outlines and the blue outer display frame.
- Frequency is now left-aligned first, followed by the kHz label on the same top row.
- The receive progress indicator is rendered as separated blue equalizer-style blocks instead of a continuous blue bar.

## Diamond-style menu redesign (2026-11-21)
- Main menu, Settings and Decoder now use a consistent compact scrolling list: dark navy/black background, thin blue separators, cyan accents, white selected text, item numbers, position counter and a narrow scroll indicator.
- Settings now has a Back row and retains its existing settings actions; the previously skipped Zoom entry remains skipped.
- Selecting Volume opens a compact overlay slider immediately. Encoder rotation adjusts volume; encoder click returns to the same main-menu selection.
- Existing radio layouts and decoder implementations are not intentionally changed by this menu work.

## Menu follow-up from hardware photos (2026-11-21)
- Main/settings/decoder/spectrum menu now shows three larger rows at a time, with scrolling and a clearer footer to prevent the last row from colliding with instructions.
- Full-screen menu labels and German text use the explicit UTF-8 umlaut renderer (Ä/Ö/Ü/ä/ö/ü and ß rendered as ss).
- Removed the unexplained "DR /" placeholder from the header; the small product subtitle now reads "ATS MINI".
- Brightness now opens a dedicated full-screen slider popup. Encoder rotation adjusts the existing brightness value; encoder click returns to Settings.

## FT8/FT4 hardware display refinement — 2026-11-21
- Removed the three inner message boxes; only the outer display frame remains.
- Expanded the recent-message buffer and display to four newest-first decoded-message rows.
- Recolored the 37-block receive progress meter: green for blocks 0–24, yellow for 25–31, red for 32–36; inactive blocks remain dim.
- Preserved the frequency/speaker/counter header and message metadata layout.
- Build #19 (run 44939322581) completed successfully on development at commit 968585b3b1e241321c9ab463165d8be0d77754aa.
- This change is committed for OSPI-DE Build #20; hardware validation is pending.

## Hardware feedback: complete Settings submenu redesign — 2026-11-21
- Build #20 (run 44940230714) completed successfully for OSPI-DE on branch development at commit 6b1558539ee1c442e919f8df943e2eb90946cd07.
- User hardware photos confirmed the Settings landing page and brightness popup were modernized, but selecting entries such as USB PORT still fell through to legacy drawSideBar() widgets.
- Added a shared full-screen Settings popup renderer for the remaining settings commands; it presents the setting name and current value in the new dark/blue/cyan style while retaining existing encoder handlers and setting logic.
- Routed Settings subcommands through the shared renderer in Draw.cpp, keeping the dedicated Volume and Brightness popups.
- Applied the UTF-8 umlaut-aware text renderer to popup headings and labels in both German and English menu sources; German Volume/Brightness labels are localized consistently.
- This commit is intended for the next OSPI-DE hardware-test build. Build result and remaining menu/umlaut audit findings must be appended after CI.

## Recovery: complete development tree restored — 2026-11-21
- Root cause: commit `b5d1dfd36bb6d8e494b548dc3adc625c95aa800f` was created from an incomplete tree and unintentionally removed 31,894 lines across the project. This was an assistant-side Git tree construction error.
- Recovery commit `0d3a7c5b0cfc1676e146d94d5b5fdb3d04f272cd` rebuilt the tree from the complete 238-entry tree of the preceding valid development state (`6b1558539ee1c442e919f8df943e2eb90946cd07`) and reapplied the five intended menu/handoff file changes from the faulty commit.
- The recovery was committed on `development` only. `main` was not modified.
- Recovery commit triggered OSPI-DE Build #21, run `44941837830`; status was in progress at the time of this entry. Build result/artifact must be appended after completion.
- Outstanding work: inspect the restored settings-menu implementation against all command handlers, finish the UTF-8 menu audit, and implement RDS-CT automatic RTC/UTC-offset synchronization with minute precision before claiming those tasks complete.

## Build #21/#22 compiler correction — 2026-11-21
- Build #21 (run 44941837830) failed; Build #22 (run 44941872277) also failed during OSPI-DE compilation. Build #22 confirmed the restored 238-entry source tree was present; the compiler stopped at a linkage mismatch in the new Settings popup.
- Root cause: `drawSettingsPopup(uint16_t)` was declared with external linkage in `Menu.h`, but defined as `static` in the German and English menu source templates. The German build generated `Menu.cpp` from the German template and failed with “declared extern and later static”.
- Correction: remove `static` from the function definition in both `Menu_german.cpp.src` and `Menu_english.cpp.src`, matching the declaration in `Menu.h`. No settings behavior or radio logic is changed.
- Correction committed to `development` only. Build #23 is triggered by this push; compilation and artifact availability remain unverified until CI completes.
- Main remains untouched. The full source tree is preserved; verify recursive tree entry count after the commit.

## Settings popup follow-up: UTF-8, centering and date/time selection — 2026-11-21
- Updated `ats-mini/Menu_german.cpp.src` in commit `d7a7ecbbbd75d7e5bb01e3423a4ed64e1910c9a1`.
- Updated `ats-mini/Menu_english.cpp.src` in commit `8800f4146202525c6dfba10b4a4d580d21425dd1`.
- Added a UTF-8-aware text-width measurement helper alongside the existing UTF-8 renderer. Popup labels and values are now centered using measured rendered glyph widths; right-side instructions are aligned by their measured width instead of relying on the raw draw datum.
- Routed the remaining German and English menu/footer instructions through the UTF-8-aware renderer. Corrected the English Volume popup footer from the stray German text to `CLICK: CONFIRM`.
- Restored a visible active-field highlight in the new Date/Time popup by reusing the existing `dateTimeField` state and its six-field index mapping (year, month, day, hour, minute, second). The established encoder/click handlers were not changed.
- Kept the existing dark popup, cyan frame/accent, and white text design. No radio-layout, TEF6686, RDS PS/RT, or decoder behavior was intentionally changed.
- Both commits were pushed to `development` only. Their commit messages include `[skip ci]` because the Development workflow runs automatically on branch pushes; no firmware build was started. Build #24 remains pending separate user authorization.
- Build #23 (run `44942466083`) was subsequently verified successful: OSPI-DE compile, single firmware binary preparation, and artifact upload all completed successfully; release job was skipped.
- Hardware verification of the three popup corrections remains outstanding. Check all six Date/Time fields, German umlauts at the footer, popup title/value centering, and the English template on hardware.
- `main` remains untouched.

## UTF-8 umlaut mark visibility refinement — 2026-11-21
- German template renderer refinement committed as `1f98aa65645800603ca9c534f41fd68c88ce0097`.
- English template renderer refinement committed as `1e53847a40e7ceac5f73ce318f2bb2af0ef55818`.
- Moved the two diacritic dots for Ä/Ö/Ü and lowercase variants above the base glyph instead of drawing them into the upper part of the letter. This makes the umlaut marks visibly distinct on the small menu fonts as well.
- Both commits were pushed to `development` with `[skip ci]`; no build was started. Hardware verification remains pending.

## FT8/FT4 callsign country identification expansion — 2026-11-21
- Expanded the callsign-prefix-to-country-code mapping in `ats-mini/src/ftx/FtxUi.cpp`. Explicit fixes include `LZ...` → `BG` (Bulgaria) and Russian `R...` calls such as `R4CJA` → `RU`; the existing `SP...` → `PL` mapping remains.
- Added a broad set of commonly encountered DXCC prefixes across Europe, Asia, Africa, the Americas, and Oceania. Unrecognized or ambiguous callsigns still remain unlabelled rather than being assigned a guessed country.
- Existing flag drawings are retained for countries with implemented graphics. For every other recognized country, the existing fallback draws the two-letter ISO country code (for example `BG`, `RU`, `PL`) in cyan in the flag position. No blank flag slot is shown when a country code is known.
- The message parser, decoded text, FT8/FT4 DSP, audio capture, synchronization, slot timing, logging format, and message history are unchanged.
- Source changes are in commits `d8e211950c5642cfeafa3b0db8a0385d80491726` and `e395890a49d7f7455eeb8e73c4d664bcf33391bc`; both target `development` only. The source commits used `[skip ci]` so the automatic workflow would start exactly once after this handoff update.
- This handoff update is intentionally pushed without `[skip ci]` to start the OSPI-DE Development workflow. Build and hardware behavior must be confirmed from the resulting run; no compile result is claimed yet.
- `main` remains untouched.

## FT8/FT4 distance fallback without locator — 2026-11-21
- Extended `ats-mini/src/ftx/FtxUi.cpp` so decoded messages use the existing Maidenhead locator distance whenever a valid locator is present. Locator-based distance has priority and remains unchanged (QTH reference: JO31TV).
- When no locator is present but the callsign resolves to a country code, calculate a fallback great-circle distance from the approximate geographic center of that country to JO31TV. A country-center table covers the countries and territories represented by the current callsign-prefix mapping where coordinates are available.
- Estimated distances are explicitly prefixed with `~` on the FT8/FT4 display and in the session log. Exact locator distances remain unprefixed. If neither a locator nor a supported country center is available, the display continues to show `---`.
- The fallback is a country-level estimate, not a claimed station position: portable/mobile operation, remote operation, and callsign exceptions can make the actual station location differ substantially. No estimate is fabricated for unknown country codes.
- The common great-circle calculation is shared by locator and country-center paths. No decoder DSP, audio capture, synchronization, slot timing, message parsing, or receiver behavior was changed.
- Source commits: `8235e369a294b0bc8bb22d25721cd8fc74ecbcbd` (distance fallback) and `32727561cc70a70ed9c632a8b081e26452f67072` (coordinate correction). Both were pushed to `development` with `[skip ci]` so the workflow starts once after this handoff update.
- Static source checks confirmed the JO31TV reference remains in use, both display and log mark estimated values with `~`, all metadata call sites use the extended signature, braces are balanced, and no temporary coordinate placeholder remains. No local firmware compilation was run.
- The user confirmed the preceding country-prefix/flag-code build worked successfully. This handoff update is pushed without `[skip ci]` to start the next OSPI-DE Development build for the distance fallback.
- `main` remains untouched.

## Dual-Boot APP1 identity (2026-11-21)
- User wants the APP1 card in the GNBD ATS Mini Dualboot manager to show **Mini OS** and **Version BETA**, replacing the generic Arduino values (previously `arduino-lib-builder` and a short build hash).
- User's installed manager reports version 4.2.2 DES; About page confirms APP1, ESP32-S3, ESP-IDF v5.5.5, 16 MB flash.
- Research in `GNBD/ats-mini-dualboot` v3.2.1 confirmed the manager boots APP0/APP1 by ESP partition subtype. The card identity is carried in the ESP-IDF application descriptor (`esp_app_desc_t`), not our radio firmware's `VER_APP` constant.
- Reference implementation: Espressif Arduino-ESP32 contains a strong `esp_app_desc` definition that overrides the weak prebuilt-library descriptor named `arduino-lib-builder` (reference file `variants/kodedot/kode_app_desc.cpp`). Applied the same linker-level approach to our sketch.
- Added `ats-mini/mini_os_app_desc.cpp`: strong descriptor in `.rodata_desc`, `project_name = "Mini OS"`, `version = "BETA"`; preserves ESP-IDF compatibility fields (magic word, IDF version, efuse revision limits, MMU page size, build date/time). Does not change partitions, APP0, recovery, radio/DSP behavior, or internal `VER_APP`.
- Source commit: `9aa0b87921c5bccdeb7c5a05977efe3b252ed99a` (intermediate commit with `[skip ci]`).
- Final handoff commit will trigger the OSPI-DE build. Build and hardware verification are pending; confirm the APP1 card shows Mini OS / Version BETA after flashing.

## FM-DX adaptive FM filter and dedicated screen — 2026-11-21

- Temporarily changed `.github/workflows/build.yml` on `development` to `workflow_dispatch` only. Push events no longer start the firmware workflow; the OSPI-DE build remains manually startable. Workflow change commit: `e14df4ad19c661cca25eaceb3a1d210cf3ea7751`. `main` was not changed.
- Added `ats-mini/src/radio/FmDxController.h/.cpp`: FM-only adaptive bandwidth control. It saves the current hardware bandwidth, starts at 60 kHz, and uses consecutive RSSI/SNR samples plus a 6-second dwell interval to select 40 kHz (strong signal), 84 kHz (weak signal), or return to 60 kHz. It restores the saved hardware bandwidth on stop and does not overwrite the band's saved bandwidth preference.
- Added `ats-mini/src/radio/FmDxUi.h/.cpp`: separate 320×170 FM-DX screen with dark navy panels, cyan framing, neon-green frequency/status, live RSSI/SNR, and current filter width. Short click toggles auto control/pause; long press exits and restores the saved filter. Existing TEF6686 and other radio layouts are untouched.
- Added the FM DX entry at the end of the German, English, and Italian main menus, preserving all previous menu indices. Added `CMD_FM_DX`, drawing dispatch, encoder/button lifecycle, inactivity exclusion, RSSI/SNR sampling hook, and stop-before-band-switch handling. Makefile source wildcard now includes `src/radio/*.cpp`.
- Static source checks: balanced braces in the modified main sketch and three menu sources and new radio files; no accidental literal newline escapes remain; FM DX is present in all three main menu arrays. No compiler/build/Actions/flash/hardware test was run. This code is not yet compiler-verified; the user will start the build manually.
- Known tuning note: the adaptive thresholds are an initial software heuristic based on the existing receiver RSSI/SNR values, not calibrated RF measurements. Validate actual thresholds and audio behavior on hardware before treating them as final.
- All changes are on `development`; `main` remains untouched.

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

## UI-Menü-Rückholung nach Build #27 — Fortschritt 2026-11-25

- Die zuvor geplante UI-Rückholung wurde auf development begonnen und in einem ersten zusammenhängenden Pass umgesetzt. Ausgangsbasis bleibt der bekannte stabile Build-#27-Quellstand. main und backup/development-2026-11-24 wurden nicht verändert.
- Hauptmenü in Englisch, Deutsch und Italienisch neu geordnet: Volume, Keypad, Band, Mode, BFO, Steps, Seek, Scan, Memory, Squelch, Bandwidth, Frequency, AGC/ATTN, AVC, SoftMute, Dual RX, VFO A/B, VHF Spectrum, All Band Spectrum, UI Layouts, Programmes, Settings, Back.
- Das Programmes-Untermenü enthält bewusst nur die vorhandenen Programme: Decoder, FM-DX und Back. Es wurden keine nicht implementierten Programme als Platzhalter erfunden.
- Die Menü-Navigation für Programme und Decoder wurde in allen drei Sprachdateien ergänzt. Die Decoder-Untermenüs führen mit Back zurück zum Programmes-Menü; Back im Programmes-Menü führt zurück zum Hauptmenü.
- Die UI-Quick-Return-Navigation wurde wiederhergestellt: UI Layouts sowie Bestätigungen für Mode, Steps, AGC/ATT, Bandwidth, SoftMute, BFO und Band kehren zum Radio-Bildschirm zurück. Der Volume-Popup bestätigt zurück ins Hauptmenü an derselben Auswahl. Die vorhandenen Kurz-/Langdruck-Aktionen von Seek, Scan, Memory, AVC und Squelch wurden nicht umgebaut.
- Die gemeinsamen Vollbild-Popups für Radio-Regler und Einstellungs-Untermenüs sind jetzt in Englisch, Deutsch und Italienisch verfügbar. Italienisch erhielt außerdem die fehlenden Volume-, Brightness- und Settings-Popup-Renderer sowie die dazugehörigen XXL-Text-/Datum-Hilfsfunktionen.
- Die gemeinsame Datei ats-mini/src/DecoderMenuUi.h ist der rein visuelle Renderer für CW-, RTTY- und FT8/FT4-Aktions-/Preset-Menüs. CW erhielt zusätzlich ein Frequenz-Preset-Untermenü mit verzögerter Vorschau; die CW-Anzeigeseite nutzt das aktuelle CwDecoderService-API (Signal, WPM, Ton und Pegel). RTTY und FT8/FT4 verwenden die vollständigen Action-/Preset-Menüs aus dem Backup-Stand. Decoder-DSP und Audio-Capture-Services wurden nicht verändert.
- ats-mini/Draw.cpp dispatcht jetzt auch CMD_PROGRAMMES zum Vollbild-Menü und Radio-Regler zu drawRadioMenuPopup(). ats-mini/Menu.h enthält die zugehörige Command-Definition und Renderer-Deklaration.
- Die Layout-Quelldateien wurden gegen Build #27 geprüft. Layout-HJB.cpp und Layout-TEF6686.cpp enthalten bewusst neuere Designänderungen als Build #27 und wurden aus dem aktuellen development-Stand erhalten; Layout-Clean.cpp, Layout-DABStyle.cpp, Layout-Decoder.cpp, Layout-Default.cpp, Layout-NewUI.cpp, Layout-SMeter.cpp und Layout-TinyRadio.cpp entsprechen dem Build-#27-Stand. Das Makefile verfolgt jetzt alle Layout-*.cpp-Dateien sowie src/cw/*.cpp, src/cw/*.h und src/DecoderMenuUi.h als Build-Abhängigkeiten.
- Schutzprüfung: ats-mini/src/ftx/FtxDecoderService.cpp hat weiterhin denselben Blob-SHA wie Build #27 (7ce2c390b6105e449a9842215d7d95d9c61bea0c). Der FT8/FT4-Decoder-Kern wurde nicht geändert.
- Es wurde kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet. Der Nutzer baut und testet nach Abschluss der UI-Rückholung manuell.
- Statischer Quell-Audit: CW-, RTTY- und FT8/FT4-UI-Funktionen sind vorhanden; die verwendeten Service-Aufrufe passen zu den aktuellen Service-Headern. Alle geänderten Quell-Dateien haben ausgeglichene Klammern. Die drei Sprachvarianten enthalten die erforderlichen Menü-Routen und Popup-Renderer. FtxDecoderService.cpp ist bytegenau auf Build-27-Stand; CwDecoderService und RttyService wurden nicht verändert. Das ersetzt keinen Compilerlauf.
- Der statische Funktions-/Integrationsaudit des UI-Passes ist abgeschlossen. Es wurde kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet; die Workflow-Datei ist auf manuellen Dispatch ausgelegt. Nächster Schritt ist der vom Nutzer gestartete OSPI-DE-Build und anschließend der Hardware-Härtetest. Erst nach erfolgreichem UI-Test werden die übrigen Funktionen und Änderungen aus dem Backup schrittweise zurückintegriert; nach jeder Integration FT8 gezielt auf Resets testen, bis der auslösende Commit/die auslösende Änderung eingegrenzt ist.
- Vor jeder weiteren Dateiänderung zuerst den aktuellen GitHub-Inhalt und Blob-SHA abrufen. Alle Arbeiten bleiben auf development; main und der Backup-Branch bleiben unangetastet.

## WLAN- und EiBi-Status-Pop-ups — 2026-11-25
- WLAN-Info wurde als read-only Overlay wieder integriert: Auswahl „WLAN-Info“ im WLAN-Menü öffnet ein kompaktes zentriertes Fenster über dem aktuellen Radiolayout; Modus, Verbindungsstatus, SSID, IP, AP-Clients bzw. RSSI und Hostname werden angezeigt. Ein Klick führt zurück zur WLAN-Auswahl. Die Anzeige verändert den WLAN-Zustand nicht.
- Allgemeine Statusmeldungen (darunter EiBi-Lade-/Ergebnisstatus) werden wieder als zentrierte, in der Breite an den Text angepasste Pop-ups über dem aktuellen Bildschirm gezeichnet. Der Radiountergrund bleibt außerhalb des Fensters sichtbar. Lange Zeilen werden für die Fensterbreite gekürzt.
- Die Anzeige ist in EN/DE/IT-Menüquellen verdrahtet. WLAN-Info wird vom Inaktivitäts-Timeout ausgenommen, bis der Nutzer per Klick zurückgeht.
- Volume-, Helligkeits- und sonstige Einstellungs-Pop-ups wurden nicht verändert. EIBI.cpp, FT8/FT4-Decoderlogik, AudioCapture und Layout-Renderer wurden nicht geändert.
- Änderungen: Draw.cpp, Menu.h, Menu_english.cpp.src, Menu_german.cpp.src, Menu_italian.cpp.src, ats-mini.ino.
- Nur Quelltextintegration und statische Plausibilitätsprüfung; kein Build, keine GitHub Action, kein Flash und kein Hardwaretest. WLAN-Panel, EiBi-Statusdauer/-darstellung und Klick-zurück müssen vom Nutzer auf dem Gerät geprüft.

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

- User requested the CW and RTTY receive pages to use the same FT8/FT4 visual layout: frequency position/font, top status and text counter, segmented green/yellow/red meter, and four borderless decoded-text rows with matching spacing and colors.
- Added `ats-mini/src/DecoderPageLayout.h` as a presentation-only helper. CW and RTTY now use the same 320x170 page geometry and row positions as FT8/FT4. Their decoder services, audio capture, DSP, tune behavior, presets, and action menus were not changed.
- CW meter uses its existing audio-level metric. RTTY currently exposes only a signal-present flag in its service API, so its shared meter is a signal-presence indication (empty while searching, filled while receiving), not an audio-amplitude measurement.
- FT8/FT4 decoder implementation and service files were not modified. No firmware build, GitHub Actions run, flash, or hardware test was performed. User must build and verify CW/RTTY rendering and ensure FT8/FT4 remains stable.

## Decoder-Preset-Vorschau bleibt beim Encoder-Drehen bedienbar — 2026-11-25
- Einheitliches Verhalten für CW-, FT8-, FT4- und RTTY-Presets sowie für die Preset-Auswahl unter Decoder → Decoder-Frequencies.
- Beim Weiterdrehen während einer hörbaren Vorschau wird der Lautsprecherpfad sofort stummgeschaltet. Die eigentliche Rückabstimmung wird nicht mehr bei jedem Encoder-Schritt synchron ausgeführt.
- Die neue Frequenz wird nach zwei Sekunden Encoder-Ruhe abgestimmt und die Vorschau wieder hörbar gemacht. Beim Bestätigen während dieser Wartezeit wird direkt das aktuell markierte Preset übernommen.
- Bei CW/FT8/FT4/RTTY bleiben ursprünglicher VFO, BFO und die vorherigen Band-Speicherwerte bis zum Bestätigen bzw. Verlassen gesichert. Beim Wechsel zwischen Presets wird nur der vorherige temporäre Band-Speicher zurückgesetzt; die Rückkehr zum ursprünglichen VFO erfolgt erst beim Abbrechen/Verlassen.
- In der allgemeinen Decoder-Frequency-Auswahl wird die alte Vorschau beim Drehen sofort stummgeschaltet und nach dem zweisekündigen Abstimmen der neuen Auswahl wieder in den vorherigen Lautsprecherzustand zurückgesetzt.
- Geändert: `ats-mini/src/ftx/FtxUi.cpp`, `ats-mini/src/cw/CwUi.cpp`, `ats-mini/src/rtty/RttyUi.cpp` sowie die Menüquellen EN/DE/IT.
- Nur UI-/Preset-Vorschau-Steuerung und Lautsprecher-Mute; keine Änderungen an FT8/FT4-DSP, Decoder-Service, Audio-Capture oder FT8/FT4-Decodierlogik.
- Quelltextänderungen committed auf `development`; statische Quelltextprüfung noch ausstehend. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest durchgeführt.

## About-/Über-Menü aus Backup wiederhergestellt — 2026-11-25
- Die zweitseitige About-Ansicht aus `backup/development-2026-11-24` wurde in `ats-mini/About.cpp` wieder eingesetzt (ATS Mini Receiver, Firmware-/Build-/Geräteangaben, Projektadresse `github.com/firetvstick2k2-afk`, Credits).
- Ursache, warum die Ansicht nicht sichtbar war: `Draw.cpp` leitete `CMD_ABOUT` fälschlich bereits an `drawSettingsPopup()` weiter (`<= CMD_ABOUT`), sodass der spätere Aufruf von `drawAbout()` nie erreicht wurde.
- Korrektur: Settings-Popup-Bereich endet jetzt exklusiv vor `CMD_ABOUT` (`< CMD_ABOUT`); dadurch wird die dedizierte About-Ansicht gerendert.
- Geändert: `ats-mini/About.cpp`, `ats-mini/Draw.cpp`. Nur `development`.
- Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest durchgeführt.

## Current status — Build #97 / HF Bandmonitor (2026-11-25)
- Build #97 is the user's confirmed stable baseline.
- CB and RTTY decoder UI are complete and approved.
- HF Bandmonitor is the next task; start by inspecting the backup branch and isolate it in dedicated source/header files.
- Keep decoder internals and FT8/FT4 untouched. Preserve MIT compatibility.
- No code changes, build, Actions run, flash, or hardware test are authorized/claimed by this status update.

## HF Bandmonitor integration — 2026-11-25 (implementation committed; build pending)
- The user confirmed the intended data model and estimates are deliberate (including UKW/FM derived from 2m); preserve the backup's interpretation without reinterpretation.
- Integrated the dedicated `ats-mini/src/radio/BandOpeningService.cpp/.h` module on `development`, based on `backup/development-2026-11-24`.
- Added `HF BANDMONITOR` under `PROGRAMME` in German, English, and Italian; the menu order is Decoder, HF Bandmonitor, FM-DX, Back.
- Added the dedicated display and controls: encoder rotates the 15 pages, click requests a refresh, long press exits.
- The service uses the existing Wi-Fi state read-only (`getWiFiStatus() == 2`); it does not call or modify `netInit()`, `netStop()`, or existing Wi-Fi management.
- No logging was added: all backup-specific debug/standard logger calls and logger dependency were removed.
- Added ArduinoJson 7.4.2 to both build profiles in `ats-mini/sketch.yaml`; dependency is MIT licensed.
- Existing decoder implementations, decoder services, audio capture, timers, and interrupts were not intentionally changed.
- Files changed: new `ats-mini/src/radio/BandOpeningService.cpp/.h`; updated `ats-mini/Menu.h`, three language menu sources, `ats-mini/Draw.cpp`, `ats-mini/ats-mini.ino`, and `ats-mini/sketch.yaml`.
- Changes are committed directly to `development`. Static source review remains in progress. No build, GitHub Action, flash, or hardware test was run; compilation and device behavior are not yet verified.

## HF Bandmonitor — statischer Vorab-Audit (25.11.2026)
- Vor dem ersten Build zwei konkrete Integrationsfehler gefunden und direkt auf `development` korrigiert: `fetchConditions()` deklariert jetzt lokal `using Status = BandOpeningService::Status;`; `ArduinoJson (7.4.2)` ist nun auch im Profil `esp32s3-qspi` eingetragen.
- Korrektur-Commits: `eff1c57276e635ce305b1b0145ca713a46afaafe` (Status-Typ), `28b701ae7f59df138986f1baa00f9a6c58a3643a` (QSPI-Abhängigkeit).
- Statisch erneut geprüft: Menüaktion in DE/EN/IT ruft `bandOpeningUiOpen()` auf; Draw-Dispatch vorhanden; Encoder-Seitenwechsel, Klick-Refresh, Langdruck-Exit und Timeout-Ausnahme vorhanden.
- Keine Aufrufe von `netInit()`/`netStop()` im Bandmonitor-Service; keine Logger-Aufrufe. Bestehende Decoder-/Audio-Dateien wurden nicht geändert.
- Noch offen: echte Compilerprüfung und Laufzeit-/Hardwareprüfung. Kein Build, keine Action, kein Flash und kein Hardwaretest wurde gestartet.

## Maßgeblicher aktueller Stand — Build 98 (25.11.2026)
- **Build #98 ist die neue stabile Referenz.** Der Nutzer hat den Build selbst gebaut und auf dem ATS Mini V4 getestet und bestätigt: „Alles läuft mega, Bandmonitor auch“. Damit sind Firmware-Build und Laufzeit des integrierten HF Bandmonitors vom Nutzer erfolgreich bestätigt.
- Build #97 ist abgelöst und nur noch historische Referenz.
- **HF Bandmonitor ist integriert und erfolgreich auf Hardware bestätigt.** Die zuvor offenen Build- und Laufzeitprüfungen für diese Integration sind damit erledigt.
- Nächster vereinbarter Entwicklungsauftrag: gezielte Qualitätsverbesserungen am CW-Decoder anhand des hochgeladenen RESONIK-Quellcodes. Vorläufige Analyse: Decoderkern ist bereits praktisch identisch; besonders relevant sind die dynamische Tonfrequenz passend zum SI4735-CW-Filter, Prüfung des ADC-/Samplingpfads unter Beibehaltung der gemeinsamen AudioCaptureService-Architektur, Untersuchung möglicher Sample-Block-Verluste am Mutex sowie Übernahme/Integration synthetischer Host-Tests.
- **CW-Arbeiten erst nach Bestätigung von Build #98** – diese Voraussetzung ist jetzt erfüllt. Noch keine CW-Datei geändert; zunächst gezielte Implementierung auf Basis des aktuellen development-Stands.
- Danach als mögliche, noch nicht beauftragte RESONIK-Anregungen prüfen: Band View/Auto-Store, Beacon Tracker/Propagation, Signal Logger, Backup/Restore und CAT-Steuerung. Diese sind Ideen für spätere Priorisierung, keine bereits freigegebenen Implementierungen.
- Schutzregeln bleiben unverändert: ausschließlich development; main nur nach ausdrücklicher Formulierung „Bitte Main überschreiben“; vor jeder Änderung bestehender Dateien aktuellen Inhalt und SHA aus GitHub abrufen; FT8/FT4 und andere funktionierende Decoder nicht unnötig anfassen; MIT-Kompatibilität und Herkunft prüfen; Handoff-Dateien aktuell halten.
- Der Nutzer startet Builds, Actions, Flash und Hardwaretests selbst, sofern nicht ausdrücklich anders beauftragt. Keine Build-/Hardware-Ergebnisse ohne Bestätigung behaupten.

## CW-Decoder-Upgrade — RESONIK-Vergleich (26.11.2026)
- Build #98 bleibt die vom Nutzer bestätigte stabile Referenz; HF Bandmonitor läuft auf Hardware.
- CW gezielt verbessert, ohne das Layout oder die Bedienung zu verändern: Decoder-Tonfrequenz folgt jetzt dem tatsächlich aktiven SI4735-SSB-Filter. Mapping anhand der in `Menu_english.cpp.src` und `Menu_german.cpp.src` verifizierten Device-Indizes: SSB-Filterindex 4 (0.5k) → 500 Hz; Index 5 (1.0k) → 1000 Hz; alle anderen Filter → 700 Hz. Gilt für USB/LSB; außerhalb davon bleibt 700 Hz.
- Ton wird beim Öffnen der CW-Seite und nach dem Anwenden eines CW-Frequenz-Presets gesetzt; beim Abbrechen einer Preset-Vorschau wird der Ton passend zum wiederhergestellten Originalfilter erneut gesetzt. Bei tatsächlicher Tonänderung werden Goertzel-Zustände, angezeigter Text, WPM und Signalstatus zurückgesetzt, damit keine Zeichen aus dem vorherigen Filterzustand weiterlaufen.
- Änderungen: `ats-mini/src/cw/CwUi.cpp`, `ats-mini/src/cw/CwDecoderService.cpp`; Commits `646c994a162286fd0dac7335821c3f84cf270ae5` und `6036bf31a94911b97960740e2bf3f35a6e2f1350`.
- Neuer Host-Test `ats-mini/tests/TestCwDecoder.cpp`: synthetische 4-kHz-CW-Signale mit 500/700/1000-Hz-Tönen plus 30-WPM-Test. MIT-Attribution für RESONIK ist enthalten. Commits `eba5656324a86bc3413e6542d857aabfafc26390`, `78fc7ac4602ee49fc7670ff37a14b77c6da052d9`, `e0d255adb9687cea09afdfeeec326614703a843c`.
- Sampling: RESONIKs separate ADC-OneShot-Sampler-Task wurde bewusst **nicht** übernommen. Unsere gemeinsame `AudioCaptureService`-Architektur bleibt unverändert, damit andere Decoder nicht durch einen zweiten GPIO11-ADC-Zugriff gestört werden.
- Der nicht blockierende Mutex in `consumeSamples()` bleibt vorerst ebenfalls unverändert: ein blockierendes Warten im Callback würde die gemeinsame Sampling-Task selbst anhalten. Sample-Verlust-Quantifizierung bzw. eine lock-freie Übergabe bleibt ein separater möglicher Folgepunkt und ist nicht als gelöst zu betrachten.
- **FT8/FT4 strikt unangetastet:** keine FT8/FT4-Datei, kein `FtxDecoderService`, keine AudioCaptureService-Datei und keine Decoder-Shared-Pfade geändert. Keine UI-/Layoutänderung.
- Validierung: GitHub-Quelltext nach den Commits erneut gelesen und Mapping/Einbaupunkte statisch geprüft. Kein Firmware-Build, keine GitHub Action, kein Flash und kein Hardwaretest durch den Assistenten; Host-Test wurde hier nicht ausgeführt. Nutzer baut und prüft Build #99.

## RTTY-Decoder-Upgrade nach RESONIK R5 — 2026-11-26
- Nutzerauftrag: RTTY-Decoder gezielt so umbauen, dass der eigentliche Demodulator/Framer wie RESONIK R5 arbeitet; bisher auf dem Gerät weder CW noch RTTY erfolgreich dekodiert.
- Referenzquelle aus dem Nutzerarchiv `resonik-ats-mini-2.46-r5.zip`: `ats-mini/DigiDecoders.h`, Klasse `Digi::Rtty`. Die RTTY-Kernlogik wurde aus dieser Implementierung abgeleitet: bitlange kohärente Tonfilter, pro Ton unabhängige gleitende Peak-Normalisierung, zwei gleichzeitig laufende Framer für normale und invertierte Polarität, laufende Qualitätsbewertung anhand gültiger Stopbits/Framingfehler und ITA2 mit Unshift-on-Space.
- Unser Decoder verarbeitet weiter den bestehenden 8-kHz-Floatstream und die bereits ermittelten zwei Tonfrequenzen. Die Sample-Rate/Task-/Queue-Architektur wurde nicht auf RESONIKs separate 6-kHz-Samplerarchitektur umgestellt.
- `RttyDecoder.cpp/.h` ersetzt den bisherigen differentiellen Detektor, das globale AUTO-Mark-Mehrheitskriterium und die alte Framing-/Qualitätslogik durch den RESONIK-R5-Ansatz. AUTO wählt die Polarität anhand der Framingqualität; NORMAL/REVERSE bleiben manuell verfügbar.
- `RttyService.cpp/.h`: Signal wird nach erkannter FSK für bis zu acht 1024-Sample-Fenster (rund eine Sekunde) gehalten, damit kurze Fades die Zeichenerkennung nicht abrupt unterbrechen. Decoder wird nur während dieses Signalhaltefensters mit Samples versorgt.
- Neuer synthetischer Hosttest `ats-mini/tests/TestRttyDecoder.cpp`: sendet ITA2-Text TEST bei 45.45 Bd / 170 Hz Shift mit normaler und invertierter Polarität. Der Test wurde hinzugefügt, aber noch NICHT kompiliert oder ausgeführt.
- Geänderte Dateien: `ats-mini/src/rtty/RttyDecoder.cpp`, `RttyDecoder.h`, `RttyService.cpp`, `RttyService.h`, neuer `ats-mini/tests/TestRttyDecoder.cpp`.
- Commits: `df768e4eb91fbe9d404e24a3d9a42f876895faf0` (Header), `90019ea70cbb94694883afe0af947a257d62b0f7` (Decoderport), `01f7564e36a2ebe3f6f943482e04bcf49c9a5249` (ITA2-Figurenkorrektur), `665f731f19e08b8848c5935d85c0ebfe5c048da8` (Signalhaltefeld), `f9502b6dc07951be331024910faa84d780df5851` (Fade-Hold), `2403ee94b2aa48975dd95025d6ddda91c793f9a2` (Hosttest), `18576c44b1448f717eff36fe8b407f8894687bb2` (Statusanzeige).
- MIT-Herkunft von RESONIK ist im vorhandenen `ats-mini/src/rtty/LICENSE.md` dokumentiert. Kein vollständiges RESONIK-Projekt und keine fremde Sampling-/UI-Architektur übernommen.
- FT8/FT4, CW, AudioCaptureService und dessen Sampling/ADC-Pfad blieben unangetastet. RTTY-Service verwendet weiterhin seine bisherige separate 8-kHz-Capture-Task.
- Kein Firmware-Build, kein Hosttestlauf, keine GitHub Action, kein Flash und kein Hardwaretest durch den Assistenten. Build #98 bleibt die letzte vom Nutzer bestätigte stabile Referenz; RTTY-Upgrade wartet auf Build-/Gerätetest.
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
- DAB Style now uses the exact original-layout battery and Wi-Fi position constants (`BATT_OFFSET_*` and `WIFI_OFFSET_*`), including the original fallback Wi-Fi position when no battery voltage is shown. Only the DAB header icon placement changed; original layout and radio/decoder behavior are untouched.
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
- Layoutindex 9 heißt jetzt „Neon Bars“. Die neun vorhandenen Layouts und der TEF6686-Neustartstandard (Index 5) bleiben unverändert.
- Neon Bars verhält sich wie ein normales Radio-Layout: Drehgeber stimmt direkt ab; ein normaler Klick öffnet das normale Hauptmenü. Die frühere HOME/VOL/SPEC/X-Auswahlsteuerung wurde aus dem Hauptloop entfernt.
- Kopfbereich: Band und Modulation in getrennten Rahmen, gültige RDS-Uhr mittig, WLAN und Batterie rechts. Darunter Frequenz/Einheit links und RDS-PS-Sendername rechts. Darunter der klassische Equalizer mit farbigen Balken und langsam fallenden orange/roten Peak-Markierungen auf schwarzem Grund.
- Capture startet nur bei aktivem Layout 9 und wird beim Wechsel weg davon gestoppt; CPU-Takt wird angehoben und anschließend wiederhergestellt. Bei Capture-Initialisierungsfehler sowie ungültigem gespeicherten Layout erfolgt Rückfall auf TinyRadio (Index 6). Layoutauswahl wird beim Bestätigen gespeichert.
- Keine Decoder-/AudioCaptureService-Dateien geändert. Source-only; kein Build/CI/Flash/Hardwaretest durch den Assistenten.

## Neon Bars – Einfarbige EQ-Balken und Live-Refresh (29.11.2026)
- Nach Hardwarevideo-Kontrolle: Die vorherigen vierfarbigen Füllsegmente wurden entfernt. Jetzt 32 breite, einfarbige Cyan-Balken (8 px), die vom unteren Rand nach oben wachsen; sichtbare Pegel werden um Faktor 2,4 verstärkt.
- Orange/rote horizontale Peak-Hold-Markierungen bleiben ausdrücklich erhalten und fallen weiterhin langsam ab.
- Hauptloop erzwingt für Layoutindex 9 bei normalem Radio-Bildschirm eine Aktualisierung alle ca. 33 ms (ca. 30 FPS), statt auf die allgemeine 5-Sekunden-Leerlaufaktualisierung zu warten.
- Änderungen: `ats-mini/Layout-MultiSpectrum.cpp`, `ats-mini/ats-mini.ino`. Decoder und AudioCaptureService unverändert.
- Commits: `bc035f7fbcdd2ea121281267a408caded39500f2`, `374dae0aa86bac7d8984c76686c62d41130a626c`.
- Source-only; neuer Firmware-Build und Hardwaretest stehen noch aus.

## Neon Bars – Pegel wie beim ersten Equalizer, etwas ruhigere Reaktion (29.11.2026)
- Nutzerpräzisierung: ursprüngliche kräftige Pegel-/Ausschlaghöhe beibehalten, Animation nur leicht verlangsamen.
- Künstliche Pegelverstärkung (2,4x) entfernt. Bei den 32 breiten Balken wird pro Balken der höhere Wert des zugehörigen Bin-Paars verwendet, damit keine Spitzen durch das Halbieren der Balkenzahl verloren gehen.
- Attack/Release leicht ruhiger auf 45/250 ms angepasst; 8-px-Cyan-Balken, orange/rote Peak-Hold-Markierungen und 33-ms-Live-Refresh bleiben.
- Commit: `5d3ec40383f5dccaa7026a5c4a973ce446263a08`. Source-only; Build und Hardwaretest offen.

## Neon Bars – kräftige, lebendige Ausschläge (29.11.2026)
- Nach dem aktuellen Hardwarefoto: Balken waren zu niedrig und wirkten fast wie ein durchgehender flacher Streifen. Ziel ist wieder ein deutlich sichtbarer, dynamischer Ausschlag nach oben (bei Musik gern bis etwa zur halben nutzbaren Plot-Höhe), ohne die unnatürlich hektische Erstreaktion.
- Renderer jetzt mit 24 statt 32 Balken, je 11 px breit; weiterhin einfarbig Cyan. Jeder Balken fasst 2–3 FFT-Bins zusammen und nimmt deren Maximum, damit Peaks nicht verloren gehen.
- Pegelanzeige 3,6x skaliert; Attack 28 ms / Release 145 ms als Kompromiss zwischen lebendigem Anstieg und natürlicherem Rückgang. Orange/rote Peak-Hold-Ticks bleiben.
- Commit: `3950bdcf18ef4a729c67e9fb2a7ec264e3466769`. Source-only; Build und Hardwareprüfung offen.

## Neon Bars – Retro-Blockdarstellung (29.11.2026)
- Nutzerwunsch: sichtbare digitale Kästchen statt glatter Linien/Balkenflächen; bewusstes Retro-Equalizer-Gefühl. Keine starke Glättung.
- 24 breite Balken bleiben; Darstellung jetzt aus 5 px hohen Cyan-Rechtecken mit 2 px schwarzem Zwischenraum aufgebaut. Kurze Hüllkurve (Attack 18 ms / Release 95 ms) erhält die lebendige Bewegung, ohne die Ausschläge stark zu glätten.
- Pegelverstärkung und orange/rote langsam fallende Peak-Hold-Striche bleiben bestehen.
- Commit: `a67086d732b6bca6e4eaf0dfac073f02896915e1`. Source-only; Build/Hardwaretest offen.

## Neon Bars – Typografie der Frequenzzeile vereinheitlicht (29.11.2026)
- MHz-Einheit und RDS-Sendername verwenden jetzt beide `FreeSansBold12pt7b` statt 9pt; gemeinsame untere Text-Baseline bei y=76 bleibt bestehen.
- Frequenz selbst und obere Band-/Modulationskästchen unverändert.
- Commit: `25cc50596fc1ea4a1d2a4f2ed139f8e96232c498`. Source-only; Build/Hardwarekontrolle offen.

## Neon Bars – Sättigung der Balken korrigiert (29.11.2026)
- Hardwarefoto zeigte alle Kästchen bis zum oberen Anschlag gefüllt und eine durchgehende Peak-Markierung oben. Ursache war die zu starke Pegelverstärkung `visualGain = 3.6`; die Höhenbegrenzung kappte dadurch fast alle Bins bei `maxHeight`.
- Verstärkung auf `1.5` reduziert. Blockstil (5 px Block / 2 px Lücke), 24 Balken à 11 px, Farbe, schnelle Attack/Release-Hüllkurve sowie orange/rote Peak-Hold-Markierungen bleiben unverändert.
- Commit: `18a4ea2279b2402ca0256209535ac4a4918ff425`. Source-only; Firmware-Build und Hardwaretest stehen aus.

## Neon Bars – originales Akku-/Ladesymbol übernommen (29.11.2026)
- Das selbst gezeichnete vereinfachte Akku-Rechteck wurde aus `Layout-MultiSpectrum.cpp` entfernt.
- Stattdessen wird `drawBattery(282, 3)` verwendet. Damit nutzt Neon Bars dieselbe hardwarebasierte Spannungsmessung und originale Ladeblitz-Anzeige wie die übrigen Layouts.
- Prüfung aller Layout-Quelldateien: Clean, DABStyle, Decoder, Default, HJB, NewUI, SMeter und TEF6686 rufen bereits `drawBattery()` auf; TinyRadio ebenfalls. Keine weiteren selbst gezeichneten Akkuanzeigen gefunden.
- Commit: `a9556515e238b6a048dee8d2ac0a75976f90c06c`. Firmware-Build/Hardwaretest ausstehend.

## TEF6686 – MHz/kHz-Einheitenbox neu positioniert (29.11.2026)
- FM: MHz-Box sitzt rechts direkt unter WEB; linke Box bleibt für MO/ST.
- Alle Nicht-FM-Modi: kHz-Box sitzt links in der bisherigen MO/ST-Box; die separate Einheitbox rechts entfällt.
- Damit überlappt MHz nicht mehr den Dezimal-Frequenzanteil (.xx); bei HF/AM/SSB steht kHz passend beim .000-Suffix.
- Nur `Layout-TEF6686.cpp` geändert. Commit `5661c3cf386ee8bbd41f9a0d2daa27561bb59935`. Build/Hardwaretest ausstehend.

## Decoder-Schutz bei GPIO-11-Konflikt mit Multi-Spectrum (29.11.2026)
- Beim Versuch, FT8, FT4, CW oder RTTY direkt aus einem aktiven Multi-Spectrum-/Neon-Bars-Layout zu starten, wird der Decoder-Einstieg jetzt blockiert.
- Hinweis auf dem Display: **“Please change layout first”** / **“GPIO 11 is used by Multi-Spectrum”**.
- Gemeinsame Prüffunktion `decoderInputBlockedByLayout()` in `MultiSpectrumCapture.h`; die vier Decoder-Einstiege prüfen sie vor Netzwerk-, Audio- oder Decoder-Initialisierung.
- Damit bleiben `AudioCaptureService`, Decoder-Services und DSP unverändert. Für weitere Layouts mit gemeinsam genutztem GPIO kann die zentrale Prüffunktion erweitert werden.
- Geändert: `MultiSpectrumCapture.h`, `src/ftx/FtxUi.cpp`, `src/cw/CwUi.cpp`, `src/rtty/RttyUi.cpp`.
- Source-only; kein Build und kein Hardwaretest in dieser Änderung. Erst nach Nutzerfreigabe bauen.

## Quick Menü – erste Implementierungsstufe (29.11.2026)
- Long-Press aus dem normalen Radio-Bildschirm öffnet ein zentriertes Quick-Menü als Overlay; das aktive Radio-Layout bleibt sichtbar im Hintergrund.
- Short-Press-Verhalten des normalen Radio-Bildschirms bleibt unverändert.
- Auswahl per Drehgeber, Öffnen per Druck; erneuter Long-Press schließt das Quick-Menü.
- Einträge: Decoder, Volume, Band, Modulation, Keypad, Settings.
- Die Auswahl übergibt an bestehende Ansichten/Commands: Decoder-Menü, Volume-Popup, Band-Popup, Modulations-Popup, Frequenz-Keypad, Settings-Menü.
- Multi-Spectrum bleibt ein normales Radio-Layout; das Quick-Menü liegt auch dort als Overlay über dem Layout. Keypad bleibt wie vereinbart eine Vollbildansicht.
- Geändert: `ats-mini/Draw.h`, `ats-mini/Draw.cpp`, `ats-mini/ats-mini.ino`.
- Source-only; kein Build und kein Hardwaretest. Encoder-/Button-Verhalten und die optische Darstellung müssen am Gerät geprüft werden.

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

- AudioMonitor abonniert ausschließlich den bestehenden `sharedAudioCapture()`-Datenstrom. Kein eigener ADC-Sampler, keine GPIO-Konfiguration, keine Änderung an `AudioCaptureService.*`. Der Subscriber-Callback kopiert nur den kleinen Block in eine eigene Queue; Ringpuffer und Kennwerte werden in einer eigenen Worker-Task verarbeitet.
- Geschützte Pfade `src/audio/AudioCaptureService.cpp/.h` und alle `src/ftx/*` blieben unverändert.

- Weiterhin keine UI-/Menüintegration und kein Nachrichten-Decodierer. Keine Änderung an FT8, AudioCaptureService, CW oder RTTY.
- Kein Build, Actions-Run oder Hardwaretest gestartet.

- Kein Build, Actions-Run oder Hardwaretest. FT8 und AudioCaptureService weiterhin unverändert.

- Neue API `copySlotSamples(slotStartUtcMicros, out, capacity)` liefert die 50.560 Samples der NORMAL-Wellenform ab 500 ms nach einer UTC-15-s-Slotgrenze. Die API wartet auf ausreichend vollständige und zeitlich zusammenhängende Samples.

- Die UTC-Zeitstempel des bestehenden Capture-Dienstes werden blockweise aus `gettimeofday()` gebildet und können kleine Laufzeit-/Scheduler-Schwankungen enthalten. Deshalb wird die Sample-Kontinuität nicht mehr anhand einer engen UTC-Toleranz bewertet.
- Sequenzzugriffe sind getrennt und korrekt synchronisiert: Callback-Sequenz unter dem Metrics-Critical-Section, Worker-Sequenz unter dem Sample-Mutex; ein separates Valid-Flag behandelt auch den uint32-Überlauf.

- Ablauf: kontinuierliches Slot-Samplefenster → begrenzte Zeit-/Frequenzsuche → Costas-Sync-Prüfung → 174 Soft-LLR-Werte. Schwache/unsynchronisierte Slots werden als gültiges „kein Decode“-Ergebnis zurückgegeben; ungültige Eingaben separat als Fehler.

- Die C++-Implementierung wurde in einem separaten Host-Harness gegen `boost::augmented_crc<12, 0xC06>` geprüft: 1.000 deterministische Payload-Vektoren stimmen exakt überein; zusätzlich bestanden 1.000 systematische Extraktions-/CRC-Prüfungen. **Kein Firmware-Build** ausgeführt.
- Die CRC-Hilfe ist noch nicht mit dem Receiver verbunden, weil der interoperable LDPC(174,87)-Graph weiterhin fehlt. Keine GPL- oder aus GPL-Quellen maschinell abgeleiteten Tabellen übernommen.
- Kein Firmware-Build, keine GitHub Action, kein Flash und kein Hardwaretest. FT8/FT4, `AudioCaptureService`, CW, RTTY und `main` unverändert.

- Separater Host-C++-Harness bestanden: 1.000 synthetische gültige Frames korrekt extrahiert, 1.000 Ein-Bit-Korruptionen abgewiesen, nicht-endliche LLRs abgewiesen. Kein Firmware-Build und kein Hardwaretest.

- Öffentliche Protokollinfos abgeglichen: sechs Frame-Typen werden durch die obersten drei Bits von `msg72` klassifiziert: 000 Heartbeat, 001 Compound Callsign, 010 Compound Directed, 011 Directed, 100 Data Huffman, 110 Data Dictionary/JSC; 101 und 111 bleiben Unknown/reserviert.
- Die drei separaten Übertragungsbits sind `i3`: Bit 0 = TX_FIRST, Bit 1 = TX_LAST, Bit 2 = TX_DATA (Fast-Mode-Datenmarker). Sie sind nicht mit dem Frame-Typ zu verwechseln.
- Noch nicht implementiert: vollständige Typdecoder, Callsign-/Grid-Packung, Huffman-Decoder, JSC-Dictionary-Decoder, Directed-Command-Parser und Multi-Frame-Reassembly.
- Keine Änderungen an `AudioCaptureService.*`, `src/ftx/*`, CW, RTTY oder gemeinsamen DSP-Schnittstellen. Kein Firmware-Build, Actions-Run, Flash oder Hardwaretest. Der No-FEC-Hard-Decision-Pfad bleibt experimentell und ist nicht funkinteroperabilitätsbestätigt.

- Transmission flags `i3` bleiben getrennt: TX_FIRST=0x01, TX_LAST=0x02, TX_DATA=0x04. Flagvalidierung weist Werte außerhalb der drei Bits zurück.

- Der 16-Bit-Zusatzwert wird verlustfrei als `value16` ausgegeben; zusätzlich wird Bit 15 als CQ-Markierung und der untere 15-Bit-Wert separat als `grid15` bereitgestellt. Das 50-Bit-Callsign bleibt absichtlich numerisch; kein Callsign-Alphabetdecoder und keine Grid-Koordinatenumrechnung wurden hinzugefügt.
- `decodeHardDecision()` füllt diese Felder nur nach erfolgreicher CRC-Prüfung und nur bei Frame-Typ Heartbeat. Die bisherige 12-Zeichen-Darstellung bleibt Diagnosematerial.

- Wichtig: Der 16-Bit-Rohwert im Heartbeat ist nicht pauschal als numerischer SNR-/PWR-Wert zu interpretieren. Die offizielle Übersicht ordnet dem Heartbeat den Gridwert zu; Grid-/SNR-/PWR-Sonderwerte gehören abhängig vom Frame-Typ in andere Compound-Teilframes. Das bestehende `value16`, `isCq` und `grid15` bleiben daher zunächst unveränderte Roh-/Bitfeldansichten, bis sämtliche Sonderwerte sauber spezifiziert sind.
- Die ältere Beschreibung weiter oben, nach der die Typen `100` und `110` als einzelne Typen gelten und `101/111` unbekannt seien, ist überholt. Maßgeblich ist die spätere Korrektur: `10x` = Huffman, `11x` = JSC/komprimiert.
- Keine Firmware-Dateien geändert. Kein Build, Actions-Run, Flash oder Hardwaretest.

- Heartbeat-Extraktion liefert zusätzlich `gridAvailable` und `grid[5]`. Nur Werte 0–32399 werden als reguläre Maidenhead-Grids ausgegeben. 32400–32767 bleiben reservierte/sonstige Werte und werden nicht als Locator angezeigt; damit wird insbesondere der No-Grid-Wert nicht als Fantasie-Grid decodiert.
- Unabhängiger Python-Mathematikcheck bestanden: alle 32.400 Werte round-trip encode/decode; Grenzvektoren AA00=0, EM73=8583, RR99=32399; 32400 und 32767 werden abgewiesen. **Das ist kein C++-Compile oder Firmware-Test.**

- Externer, bit-exakter Referenzvektor: `msg72 = 0x0a2fb3a3ee2ee6ea58`, `i3=3`, Klartext `KN4CRD: @ALLCALL CQ CQ CQ EM73`. Extrahierter Zusatzwert `0xDD4B`, CQ-Bit gesetzt, Grid-Rohwert `23883`; der korrigierte Codec decodiert exakt `EM73` und encodiert `EM73` wieder zu `23883`.
- Die vorherige Roundtrip-Prüfung allein war nicht ausreichend, da Encoder und Decoder denselben Orientierungsfehler teilten. Nach Korrektur erneut 32.400/32.400 mathematische Roundtrips; 0..32399 gültig, 32400..32767 reserviert.
- Nächster Schritt: prüfen, ob weitere unabhängig belegte Callsign-50-Bit-Vektoren/Spezifikationen verfügbar sind; erst danach Compound-Callsign-Decoder implementieren. Keine GPL-Implementierung oder daraus abgeleitete Tabellen übernehmen.

- Ein einzelner Heartbeat-Referenzframe bestätigt das bereits extrahierte 50-Bit-Rohfeld für KN4CRD, reicht aber nicht aus, um einen interoperablen allgemeinen Decoder zu spezifizieren.
- Daher noch keine Compound-Callsign-Codeänderung. Nächster Schritt: eine unabhängige, lizenzkompatible Spezifikation oder mehrere veröffentlichte Testvektoren mit eindeutigem Rohwert/Callsign-Paar finden. Erst dann implementieren.

- `HeartbeatFields` liefert zusätzlich `callsignAvailable` und `callsign[12]`; `extractHeartbeat()` füllt diese Felder direkt aus dem bereits extrahierten 50-Bit-Rohwert.
- Referenzframe: `msg72=0x0a2fb3a3ee2ee6ea58`, `i3=3`; erwartete und erhaltene Callsign-Zahl `358399795381724` (`0x145F6747DC5DC`) → `KN4CRD`. Derselbe Frame liefert `value16=0xDD4B`, CQ gesetzt, Grid-Rohwert 23883 → `EM73`.
- Zusätzliche Host-Harness-Fälle: `KN4CRD/P` und `@ALLCALL` (selbst erzeugte Roundtrip-Testwerte); Werte an/oberhalb der Repräsentationsgrenze abgewiesen.
- Erweiterter Standalone Host-C++-Harness mit `g++ -std=c++11 -Wall -Wextra -Werror -pedantic` bestanden: 72-Bit-Referenzframe → 174 LLR-Hard-Decision → CRC-12 (`0x1DE`) → Heartbeat-Extraktion → Callsign `KN4CRD` + CQ + Grid `EM73`. Der Harness verwendete ein synthetisches systematisches 174-Bit-Wort; die 87 LDPC-Paritätsbits wurden nicht validiert. Es war kein vollständiger Repo-/Firmware-Build.
- Kein Firmware-Build, GitHub Actions, Flash oder Hardwaretest. Keine Änderungen an AudioCaptureService, FT8/FT4, CW oder RTTY.
- Lizenz-/Provenienzgrenze: keine GPL-Implementierung oder Quelltext-/Tabellenkopie übernommen; die ATS-Implementierung ist eine eigenständige arithmetische Dekodierung. Der öffentlich dokumentierte Feldaufbau und ein veröffentlichter Referenzframe wurden zum Abgleich verwendet. Vor einer breiteren Interoperabilitätsbehauptung sind weitere unabhängige Callsign-Referenzvektoren erforderlich.

- Der 16-Bit-Wert und die letzten 3 Bits bleiben bewusst Rohwerte. Grid-/SNR-/PWR-/Command-Bedeutung wird noch nicht interpretiert und es gibt noch keine Frame-Paar-Reassembly.
- Extraktion folgt dem dokumentierten Compound-Frame-Schema und der öffentlich dokumentierten API-Form; keine GPL-Quelltextblöcke oder Tabellen übernommen. Die numerische Semantik braucht weiterhin unabhängige Funk-/Referenzvektoren.

- Deshalb wird das 50-Bit-Feld in `CompoundFields` ab jetzt nur noch roh gespeichert. Die bisherige 50-Bit-Vollcallsign-Dekodierung wird dort ausdrücklich nicht mehr angewendet; sie bleibt nur für Heartbeat-Felder bestehen.
- Exakte interne Bitgrenzen und die Zusammenführung des Basis-Calls mit Prefix/Suffix bleiben offen, bis sie unabhängig und lizenzsauber belegt sind. Keine GPL-Quelltexte oder daraus generierten Tabellen übernommen.

## Zukunftsidee: Mini-OS-Control-Center für Android (Ideensammlung, 2026-11-30)
Status: ausdrücklich nur vorgemerkt / Konzept. Keine Implementierung beauftragt oder begonnen. Dieses Vorhaben gehört als spätere, separate Android-Begleit-App zum ATS Mini Ökosystem; es ist nicht Teil der aktuellen Firmware-/Decoder-Arbeit.

### Grundidee
- Eine eigenständige Android-App soll den ATS Mini später lokal über WLAN koppeln und als Live-Anzeige sowie optionale Fernbedienung dienen.
- Die bestehende Kurzwellenfreunde-App bleibt davon getrennt: sie ist Empfangsberater/Senderdatenbank. Eine direkte Frequenzübernahme in den ATS Mini ist dort ausdrücklich nicht erforderlich.
- Eine spätere Mini-OS-Control-Center-App kann dagegen gezielt mit der Firmware kommunizieren. Kopplung und Fernsteuerung sind Zukunftsfunktionen, keine aktuelle Anforderung an Kurzwellenfreunde.

### Vorgemerkte Ansichten und Funktionen
1. **Live-Radio-/Statusansicht:** aktuellen Zustand des Mini anzeigen, z. B. Frequenz, Band, Betriebsart und relevante Empfangswerte.
2. **FT8-Live-Ansicht:** auf dem Handy möglichst live sichtbar machen, was der ATS Mini im FT8-Bildschirm darstellt – insbesondere dekodierte Stationen, Rufzeichen, Locator, SNR, Frequenz und Zeit. Ein Wasserfall-/Spektrum-Bild wäre optional, sofern ein geeigneter und ressourcenschonender Datenstrom technisch sinnvoll bereitgestellt werden kann.
3. **Locator-/DX-Karte:** einen im Decoder angezeigten Locator oder ein Rufzeichen antippen und die Station auf einer Karte darstellen. Eigener Standort/Locator und Gegenstation verbinden; Entfernung in km sowie Richtung anzeigen. Bei Bedarf Maidenhead-Locatorfelder/Grids visualisieren.
4. **Weitere Decoder-Ansichten:** perspektivisch Live-Ergebnisse für CW, RTTY und weitere digitale Betriebsarten anzeigen. Keine neuen Decoder voraussetzen, solange die jeweilige Firmware-Funktion nicht stabil vorhanden ist.
5. **Optionale Fernsteuerung:** Frequenz, Band und Betriebsart später über eine ausdrücklich freigegebene Schnittstelle ändern. Diese Funktion ist getrennt von der reinen Live-Anzeige zu planen und benötigt klare Zustands-/Fehlerbehandlung.

### Architektur- und Sicherheitsleitplanken
- Bevorzugt lokale Kommunikation im selben WLAN; Protokoll/API erst nach Prüfung der bestehenden Firmware-Architektur festlegen.
- Firmware soll nur strukturierte, versionierte Status-/Decoderereignisse bereitstellen. Keine dauerhafte Übertragung eines kompletten Bildschirms als erste Wahl; echte Datenereignisse sind effizienter. Wasserfall-/Spektrumdaten nur bei Bedarf und mit begrenzter Datenrate.
- Zunächst read-only Live-Anzeige und Locator-Karte planen. Schreibende Fernsteuerbefehle später separat, mit Bestätigung, Statusrückmeldung und sicherem Verhalten bei Verbindungsabbruch.
- Keine Decoder/DSP-Implementierungen oder AudioCaptureService für die Android-Anbindung umbauen. Bestehende FT8/FT4-, CW- und RTTY-Pfade bleiben geschützt. Falls Telemetrie nötig ist, ausschließlich eine isolierte, nicht-invasive Ausgabeschnittstelle prüfen.
- Keine Änderung an main; Entwicklung ausschließlich auf development gemäß Projektregeln.
- Lizenzregeln bleiben verbindlich: MIT-Kompatibilität und Herkunft jeder übernommenen Bibliothek/Protokollimplementierung prüfen; keine GPL-Codeübernahme.

### Sinnvolle spätere Reihenfolge (noch nicht gestartet)
1. Bestehende Firmware-Kommunikationsmöglichkeiten und Datenmodell untersuchen.
2. Read-only WLAN-Kopplung und Statusanzeige entwerfen.
3. FT8-Dekodierereignisse als strukturierte Live-Daten anzeigen.
4. Locator-Auflösung und Kartenansicht mit Entfernung/Richtung ergänzen.
5. Weitere Decoder-Ansichten ergänzen.
6. Fernsteuerung erst danach und nur mit expliziter, abgesicherter API planen.

Hinweis: Das ist eine Ideensammlung des Nutzers vom 2026-11-30, keine Freigabe, geschützte Decoder- oder Audio-Komponenten zu ändern. Bestehende Firmware-Aufgaben und aktuelle Build-/Testprioritäten haben Vorrang.

## Aktueller Port-Handoff: phys1cs.com RADIO r0.13 (2026-12-07)

### Verbindlicher Arbeitsrahmen
- Quelle: Benutzerarchiv `phys1cs.com-RADIO-r0.13-source.zip`.
- Ziel: `firetvstick2k2-afk/ats-mini-dev`, ausschließlich Branch `development`.
- phys1cs-Oberfläche als zusätzlich auswählbares Layout; bestehende Layouts, Indizes und gespeicherte Auswahl bleiben erhalten.
- Bestehende Decoder-Oberflächen und Programme bleiben erhalten. phys1cs-Funktionen kommen ergänzend hinzu; vorhandene Implementierungen werden nur nach Funktionsvergleich und ohne Regression ersetzt/wiederverwendet.

- Build und Hardwarevalidierung stehen aus; nicht als erfolgreich getestet darstellen.

### Port-Reihenfolge und Funktionsumfang
1. Boardprofile, Pinbelegung, Displaybus, PSRAM/DRAM, Speicher- und CPU-Verhalten gegen ATS Mini V4 OSPI/QSPI abgleichen. Keine Änderungen an Partitionierung, OTA-Layout oder Boardkonfiguration ohne zwingenden Grund.
2. phys1cs-Layout als zusätzliche auswählbare Layoutoption integrieren; vorhandene Layouts unverändert lassen.
3. RF-Waterfall und BandMonitor sind Pflichtumfang: Darstellung und zugrunde liegende RF-Historie/Erfassung übernehmen, soweit ATS-Mini-Hardware dies unterstützt.
4. phys1cs-Decoder/DSP einzeln portieren (CW/Morse, RTTY, SSTV, Wetterfax, NAVTEX und zugehörige DSP-Bausteine) und Status als funktioniert / teilweise portiert / benötigt Anpassung dokumentieren.
5. Audio-Eingang separat behandeln: r0.13 dokumentiert noch keinen aktivierten Live-Audio-Capture-Treiber für ATS Mini. Decoder-Algorithmen allein bedeuten keine Live-Decodierung. GPIO11/Audio-Brücke und V4-Adapter nur anhand verifizierter Hardwareunterlagen und gezielter Tests anbinden; keine T-Embed-I2S-Pins auf Mini übernehmen.
6. Eigenständiges Zusatzprogramm unter Hauptmenü PROGRAMME, vorläufig **„Ausbreitung & Informationen“**. Es ersetzt keine vorhandenen Einträge. Inhalt: NOAA-Kp, SFI/Solar Flux, Weltraumwetter, UTC-Uhr, ungefähre Empfangszeiten/Ausbreitungsfenster, Wetter, Nachrichten und EiBi „What’s On“.
7. Vorhandene Funktionen möglichst wiederverwenden: insbesondere `BandOpeningService`, EiBi-Daten/Abfragen und bestehende Netzwerk-/NTP-Dienste. Keine unnötigen Doppelimplementierungen.
8. Port-Testmatrix und offene Hardwareabhängigkeiten laufend fortschreiben.

### Erhaltenswerte bestehende Funktionen
- PROGRAMME enthält aktuell DECODER, HF BANDMONITOR, FM-DX und ZURÜCK; neues Informationsprogramm zusätzlich ergänzen.
- Vorhandener HF Bandmonitor/`BandOpeningService`, EiBi-Integration und Frequenz-/Programmsuche.
- Bestehende Decoder-Menüs und Decoder-Layouts.
- Vorhandene Layouts einschließlich TEF6686, Clean, DABStyle, HJB, TinyRadio und Multi Spectrum.

### Bekannte Portgrenze aus phys1cs r0.13
- Laut `ATS-MINI-PORT-GUIDE.txt` und `BUILD-AND-VALIDATION.txt` enthält der Quellstand Decoder und DSP, aber Live-Audio-Capture auf ATS Mini ist noch nicht aktiviert.
- Dokumentierte Builds für OSPI, QSPI und T-Embed bestätigen keine Live-Empfangsfunktion auf ATS Mini V4.
- NOAA/SFI, Wetter, News, UTC und EiBi-Übersichten sind Netzwerk-/Datenfunktionen und getrennt vom Live-Audioeingang zu bewerten.
- Keine Hardwaretests oder Firmware-Builds behaupten, solange sie nicht tatsächlich ausgeführt und bestätigt wurden.

### Stand bei diesem Handoff-Update
- Entwicklungsregeln und `docs/source/development.md` gelesen.
- Branch-HEAD vor den Änderungen: `575d539769c7a0a858091ac72aeefb4da4368f55`.

## phys1cs r0.13 – Layout-Port, Stufe 1 (2026-12-07)
- Die Typografie-/Grafikgrundlage wurde aus dem unveränderten Tag `phys1csgamez/phys1cs-radio:r0.13` übernommen: `ats-mini/Phys1csGraphics.h/.cpp`, `ats-mini/Phys1csFontData.h` sowie die zugehörige Roboto-OFL-Lizenzdatei.
- Die Fontdaten liegen als PROGMEM-Daten vor; der Renderer verwendet einen kleinen lokalen RGB565-Mischfarben-Puffer und zeichnet Glyphen über die vorhandene Sprite-Oberfläche.
- Die Grafikbasis ist damit im Zielrepository vorhanden, aber noch nicht in `Draw.cpp` oder dem Layout-Auswahlmenü registriert. Die phys1cs-Layoutdatei und Bedienlogik sind noch nicht portiert.
- Nächster Schritt: die Quell-Layoutfunktionen gegen die ATS-Mini-APIs abgleichen und fehlende Aufrufe gezielt adaptieren; danach als zusätzliche Layoutoption anbinden, ohne vorhandene Layoutindizes zu verschieben.
- Kein Firmware-Build und kein Hardwaretest ausgeführt. Diese Stufe ist daher noch nicht als kompilier- oder gerätevalidiert bestätigt.

### phys1cs r0.13 – Layout-Port, Stufe 2 (2026-12-07)
- Neue Datei `ats-mini/Layout-Phys1cs.cpp`: erste ATS-Mini-adaptierte Darstellung auf Basis der r0.13-Optik mit eigener Schrift, Band-/Modusanzeige, Lautstärkefeld, SNR-/RSSI-Metern, Frequenzziffern und sieben visuellen Bedienbereichen.
- Das Layout ist als zusätzlicher Eintrag `phys1cs` (Index 10) im vorhandenen Layoutwähler registriert. Vorhandene Indizes 0–9 wurden nicht verschoben; der bestehende DAB-Sonderfall bei Index 8 bleibt bestehen.
- `Draw.cpp` wählt bei Index 10 den neuen Renderer; `Draw.h` enthält den Prototyp. Die bestehende ATS-Mini-Menü-/Encoderlogik bleibt zuständig; die sieben phys1cs-Bedienbereiche sind in dieser Stufe noch visuelle Markierungen, keine neue phys1cs-eigene Eingabesteuerung.
- Quellabhängigkeiten aus dem Original-fork, die im Ziel nicht vorhanden sind (u. a. eigene VFO-/Battery-/Footer-/Hold-/Phys-Command-APIs), wurden in dieser ersten Stufe nicht übernommen. Die Darstellung nutzt vorhandene ATS-Mini-Zustände und -Helfer.
- Build- und Hardwarevalidierung wurden nicht ausgeführt. Vor Gerätetest müssen die Frequenzformatierung, Theme-Farbzuordnung, Menü-Overlay-Geometrie und die Layoutumschaltung auf OSPI/QSPI geprüft werden.

## phys1cs r0.13 – sieben Bereiche: Encoder-Grundintegration

- Neue ATS-Mini-adaptierte `Phys1cs.cpp/.h` implementieren die Auswahl von Lautstärke, fünf Frequenzstellen und Seek.
- Drehencoder im Ruhezustand wechselt bei aktivem `UI_PHYS1CS` die sieben Auswahlbereiche, statt direkt die Frequenz zu verstellen.
- Klick öffnet den gewählten Bearbeitungsmodus; erneuter Klick schließt ihn. Die eigentliche Lautstärke-, Frequenz- und Seek-Bedienung bleibt bei den vorhandenen ATS-Mini-Kommandos.
- Auswahlbereich wird in der unteren Markerleiste hervorgehoben.
- Die Anpassung verwendet vorhandene ATS-Mini-Frequenzschritt-Funktionen; keine fremden Preset-/VFO-/RadioTools-Abhängigkeiten wurden übernommen.
- **Status: implementiert, nicht gebaut und nicht auf Hardware getestet.** Encoder-Gesten und Frequenzstellen müssen nach dem ersten Build am Gerät geprüft werden.

## phys1cs r0.13 – Batterieanzeige und Frequenz-Editierfeedback

- Batterie-/USB-Anzeige aus dem Original-Layoutprinzip ergänzt und auf die ATS-Mini-Funktion `batteryMonitor()` gelegt.
- Bei aktiver Frequenzbearbeitung wird die ausgewählte Ziffer hinterlegt; die Auswahl folgt dem vorhandenen `CMD_FREQ`-/Frequenzschritt-Zustand.
- Vorhandene Batterie-Farbwerte und Frequenz-Hervorhebungsfarbe aus dem aktuellen Theme werden verwendet.
- Footer bleibt als nächster Portschritt offen: Quelltext r0.13 nutzt mehrere Zusatzinformationen; Ziel-APIs sind teilweise vorhanden (Sendername/Programminfo), weitere Statusfelder müssen gezielt abgeglichen werden.
- **Status: implementiert, nicht gebaut und nicht auf Hardware getestet.**

## phys1cs r0.13 – Informations-Footer

- Unterhalb der Empfangsanzeige wird jetzt ein kompakter Informations-Footer gezeichnet.
- FM priorisiert Sendername, Programminformation und RadioText; falls keine Broadcast-Metadaten vorliegen, zeigt der Footer UTC-/Uhrzeitinformation, Bandbreite und VFO A/B.
- Es werden ausschließlich bereits im ATS-Mini-Baum deklarierte Schnittstellen verwendet (`getStationName()`, `getProgramInfo()`, `getRadioText()`, `clockGet()`, `getCurrentBandwidth()`).
- Lange Texte werden aktuell passend zur verfügbaren Breite gekürzt; der originale r0.13-Laufschriftmechanismus ist noch nicht übernommen.
- **Status: implementiert, nicht gebaut und nicht auf Hardware getestet.**

### RDS-Footer: mehrzeiliger RadioText

- Der FM-Footer verarbeitet jetzt alle NUL-getrennten RadioText-Zeilen aus `getRadioText()` und verbindet sie mit lesbaren Trennzeichen.
- Damit geht nicht mehr alles nach der ersten RDS-Zeile verloren.
- Lange Inhalte werden weiterhin auf die Footer-Breite gekürzt; der zeitgesteuerte Marquee-Lauftext und die vollständigen r0.13-Hold-Aktionen sind noch offen.
- **Status: Code ergänzt, nicht gebaut und nicht auf Hardware getestet.**

### Korrektur: RadioText-Pufferformat

- Beim Abgleich mit `Station.cpp` wurde bestätigt: `getRadioText()` liefert einen einzelnen NUL-terminierten Textpuffer (bis 100 Byte), keine Folge eigenständiger NUL-terminierter Strings.
- Die vorherige versuchsweise Mehrfachzeilen-Iteration wurde entfernt, da sie über das Pufferende hinaus hätte lesen können.
- Der Footer hängt den Text jetzt innerhalb des Zielpuffers zeichenweise an und ersetzt eingebettete Zeilenumbrüche durch Leerzeichen.
- **Status: korrigiert, weiterhin ohne Build-/Hardwaretest.**

### Build-Vorbereitung und Pufferkorrektur

- `getRadioText()` wurde anhand von `Station.cpp` geprüft: ein einzelner NUL-terminierter Textpuffer, keine NUL-separierte Stringliste. Die Footer-Iteration wurde entsprechend korrigiert; Zeilenumbrüche werden als Leerzeichen dargestellt.
- `Makefile` führt `Phys1cs.cpp` und `Phys1csGraphics.cpp` jetzt explizit in den Abhängigkeiten sowie die zugehörigen Header auf.
- Towncrier-Eintrag `changelog/+phys1cs-layout.added.md` ergänzt.
- **Build noch nicht ausgeführt.** Das vorhandene GitHub-Workflow ist ausschließlich manuell startbar; in der aktuellen GitHub-Verbindung steht keine Aktion zum Starten des Workflows zur Verfügung. Lokales Kompilieren ist in dieser Laufumgebung mangels Arduino CLI und Netzwerkzugriff nicht möglich.

### Build #114 – Compilerfehler im phys1cs-Footer (2026-12-07)
- GitHub Actions Run #114 (`47723015144`) auf Commit `24673ab10e18d32bb0b9d84c47b4ae707376e1ab` ist beim Schritt „Compile OSPI-DE firmware“ fehlgeschlagen.
- Ursache laut Compiler-Log: In `Layout-Phys1cs.cpp` waren die Zeichenvergleiche versehentlich als Mehrzeichen-Konstanten `'\\\\n'`/`'\\\\r'` geschrieben. Außerdem befand sich eine überzählige schließende Klammer im FM-Footer-Block; dadurch lagen nachfolgende `if`-/`while`-Anweisungen außerhalb der Funktion.
- Korrektur in Commit `67b3d6fa231828f6f5f591284ad5cdcffcac9028`: korrekte `'\\n'`/`'\\r'`-Vergleiche, zeichenweises Anhängen über einen lokalen `piece[2]`-Puffer und bereinigte Klammerstruktur.
- Der korrigierte Stand ist noch nicht neu gebaut. Nächster Schritt: GitHub Actions → Build Firmware → Run workflow auf Branch `development` starten und das nächste Compiler-Log prüfen.

## phys1cs r0.13 – MINI-OS / Betreiberkennung im Layoutkopf (2026-12-07)
- Im phys1cs-Layoutkopf steht links jetzt **MINI-OS** statt des globalen `RECEIVER_NAME`-Textes „ATS-Control-Center“.
- Rechts steht **13HN2709** statt „PHYS1CS“.
- Der Eintrag im Layout-Auswahlmenü bleibt unverändert **phys1cs** – als Anerkennung des ursprünglichen Entwicklers.
- Schriftart, Schriftgrößen, Positionen und Layoutgeometrie wurden nicht verändert.
- Die Farbdarstellung bleibt an das aktive ATS-Mini-Theme gebunden: das Layout verwendet weiterhin die vorhandenen `TH.*`-Farbwerte; es werden keine eigenen festen Farbwerte eingeführt.
- Änderung: Commit `88d88b736a5b8e7a6b06d3c324be3e4b1771f3b6`.
- Frequenzdarstellung und Eingabesteuerung sind damit noch nicht korrigiert; nächster Schritt bleibt die Anbindung der vorhandenen ATS-Mini-Frequenzlogik unter Beibehaltung der phys1cs-Typografie.
- Kein Build und kein Hardwaretest für diese Änderung ausgeführt.

## phys1cs r0.13 – Originalpalette layout-lokal übernommen (2026-12-07)
- Die Originalquelle `phys1csgamez/phys1cs-radio`, Tag/Branch `r0.13`, enthält in `ats-mini/Themes.cpp` einen eigenen Theme-Eintrag namens `phys1cs.com`.
- Dessen vollständige RGB565-Farbwerte wurden in `ats-mini/Layout-Phys1cs.cpp` als lokale konstante `ColorTheme PHYS1CS_LAYOUT_THEME` übernommen.
- Sämtliche direkten `TH.*`-Farbzugriffe dieses Layouts verwenden nun diese lokale Palette. Die globale Theme-Auswahl, `Themes.cpp`/ `Themes.h` und alle anderen Layouts wurden nicht verändert.
- Typografie, Schriftgrößen, Positionen, Layoutgeometrie sowie die MINI-OS/13HN2709-Kopfzeile bleiben unverändert.
- Commit: `c97c81a5405370252110e0ab5d54b5ae85c6f8f7` (`Apply original phys1cs palette locally to layout`).
- Noch kein Build und kein Gerätetest für diesen Commit bestätigt.

## phys1cs r0.13 – Frequenz-/BFO-Anzeige und VOL-Menü korrigiert (2026-12-07)
- Die fünf Frequenzziffern zeigen jetzt direkt `currentFrequency` in den ATS-Mini-Einheiten an: kHz für AM/SSB und 10-kHz-Schritte für FM. Die zusätzliche Division, die aus 7074 fälschlich `00007` machte, ist entfernt.
- Die kleine SSB-Nebenanzeige verwendet ausschließlich `currentBFO`; der Rest der Hauptfrequenz wird nicht mehr als vermeintlicher BFO angezeigt. Negative BFO-Werte behalten ihr Vorzeichen.
- Die Auswahl der fünf sichtbaren Stellen wird auf die vorhandenen `getFreqInputStep()`-/`doSelectDigit()`-Schritte abgestimmt. Die eigentliche Abstimmung bleibt bei `CMD_FREQ` und dem ATS-Mini-Encoderpfad (`doDigit()`).
- Der VOL-Bereich öffnet jetzt mit `CMD_MENU` das vollständige ATS-Mini-Hauptmenü statt des Lautstärke-Popups. Von dort bleiben die vorhandene Frequenz-Tastatur und der BFO-Menüpunkt erreichbar.
- Geändert: `ats-mini/Phys1cs.cpp`, `ats-mini/Layout-Phys1cs.cpp`.
- Commits: `cc0018119d5b1df4685e4cd74dcd0bd6f08cd396`, `240d5128cd2e01539e59c3693ab1f2f66117fb94`.
- **Noch nicht gebaut und nicht am Gerät getestet.** Besonders FM-Ziffernauswahl sowie positiver/negativer BFO müssen im nächsten Build und am ATS Mini geprüft werden.

## phys1cs – Korrektur der Ziffernauswahl (2026-12-07)
- Gerätetest bestätigt: Anzeige `07074`, BFO `.000` und VOL-Hauptmenü funktionieren.
- Ursache für die nicht wechselnde Ziffer: `doSelectDigit()` zieht sein Argument von `freqInputPos` ab. Die phys1cs-Auswahl hatte die Richtung beim Anfahren der Zielstelle umgekehrt und konnte dadurch die gewünschte Eingabeposition nicht erreichen.
- Beide Auswahlpfade (kurzer/langer Druck) verwenden jetzt die korrekte Richtung.
- Die Ziffern-Schrittweiten sind in allen Modi dieselben Dezimalstellen; FM unterscheidet sich nur durch seine 10-kHz-Basiseinheit. Die bisherige Sondertabelle für FM wurde entfernt.
- Commit: `545579531c13f4e1614b734254e95f665668f907`.
- Noch nicht gebaut/getestet. Gerätetest: jede Stelle 0–4 anwählen, Encoder drehen und prüfen, dass genau diese Stelle geändert wird; danach Frequenz-Tastatur und BFO im Hauptmenü prüfen.

## phys1cs – Hauptfrequenz und BFO getrennt abstimmen (2026-12-07)
- Gerätetest: Auswahl aller fünf Stellen funktioniert; Drehen änderte jedoch ausschließlich den BFO-Nebenwert.
- Ursache: Der allgemeine ATS-Mini-Pfad `doDigit()` leitet in USB/LSB jede Ziffernstelle an `updateBFO()` weiter. Das ist für phys1cs falsch, da die fünf sichtbaren Stellen ausdrücklich die ganze kHz-Trägerfrequenz darstellen und der BFO separat angezeigt/bedient wird.
- Lösung: Layout-spezifischer Handler `phys1csDoDigit()` addiert/subtrahiert die zur ausgewählten sichtbaren Stelle gehörige kHz-Schrittweite über `updateFrequency()`. BFO bleibt dabei getrennt; beim Ändern der Trägerfrequenz setzt der vorhandene Radio-Kern einen aktiven BFO wie vorgesehen zurück.
- Nur wenn `uiLayoutIdx == UI_PHYS1CS` wird dieser Handler für `CMD_FREQ` verwendet. Alle anderen Layouts behalten unverändert `doDigit()`.
- Geändert: `ats-mini/Phys1cs.h`, `ats-mini/Phys1cs.cpp`, `ats-mini/ats-mini.ino`.
- Commits: siehe die drei Änderungen direkt vor diesem Handoff-Update.
- Noch nicht gebaut/getestet. Bei 40 m sind die Stellen 10-kHz/1-kHz zusätzlich durch die Bandgrenzen beschränkt; Änderungen außerhalb 7.000–7.300 kHz werden vom vorhandenen Radio-Kern abgelehnt.

## RF-Monitor – Sweep und Bedienung nach erstem Gerätetest (2026-12-08)
- Gerätetest zeigte extrem langsamen/kaum sichtbaren Wasserfallaufbau sowie fehlende Long-Press-Reaktion.
- RF-Monitor wird im Hauptloop nun explizit über den vorhandenen 2-s-Long-Press-Ereignispfad bedient; das Flag wird wie bei den übrigen Anwendungen nach Loslassen zurückgesetzt.
- Verhalten: Long Press pausiert/setzt den Scan fort; im Einstellungsfenster wechselt Long Press zwischen den Feldern. Bei pausierter Ansicht beendet ein kurzer Klick den RF-Monitor und stellt den Radioempfang wieder her.
- Sweep-Wartefenster bei fehlendem Tune-Complete wurde von 500 ms auf 140 ms begrenzt; RSSI wird nach der eingestellten Settling-Zeit auch dann gelesen, wenn das Statusbit nicht rechtzeitig gemeldet wurde. Das soll den extrem langsamen Zeilenaufbau verhindern; Messqualität und tatsächliche Geschwindigkeit müssen am Gerät geprüft werden.
- **Wichtig zur Originaltreue:** Im r0.13-Original schaltet Long Press im Waterfall/Monitor zwischen Pause und Live um; es gibt dort keinen separaten 2-s-Long-Press zum Verlassen dieser Ansichten. Der zusätzliche kurze Klick bei pausiertem Monitor ist die ATS-Mini-Ergänzung für ein sicheres Beenden ohne Ausschalten.
- Commits: `7be0dea8`, `a2bfe696`, `2c99d564`.
- Noch kein Build und kein erneuter Gerätetest bestätigt.

### RF-Waterfall – enger Testbereich als erster Praxistest (2026-12-08)
- Auf Wunsch des Nutzers wurde der Standard-Sweep für AM/SSB vorläufig auf **50 kHz Gesamtbreite** gesetzt (25 kHz oberhalb und unterhalb der aktuellen Mittenfrequenz, soweit die Bandgrenzen es zulassen).
- Die AM/SSB-Span-Auswahl lautet nun 25/50/100 kHz; Standard ist 50 kHz. Die FM-Spannen bleiben 1/2/4 MHz und sind unverändert.
- Fehlerursache der bisherigen zu breiten Anzeige: sampleCount wurde trotz gewünschter Span aus der gesamten Bandbreite berechnet. Es wird jetzt aus der gewählten Span berechnet. Bei 50 kHz AM/SSB entstehen damit 51 Messpunkte im 1-kHz-Abstand statt eines über die ganze Bandbreite verteilten Sweeps.
- Damit sollte der Wasserfall deutlich schneller eine Zeile aufbauen und der Cursor in 1-kHz-Schritten durch den engeren Bereich laufen. Die Sweep-Geschwindigkeit hängt weiterhin von den Tune-/Settling-Zeiten der Hardware ab.
- Die manuelle Eingabe von Start-/Endfrequenz ist ausdrücklich noch nicht enthalten; diese folgt erst, wenn der Nutzer den schmalen Bereich am Gerät beurteilt.
- **Status:** Quelländerung auf development, noch kein Build oder Gerätetest nach dieser Änderung. Erst Build und Live-Test bestätigen tatsächliche Geschwindigkeit und Messqualität.
- Commits: 38f6e1d0 (50-kHz-Fenster und korrekte Sampleanzahl), f3ad9039 (Sweep-Initializer beibehalten).

### RF-Monitor – BandMonitor-Span und Long-Press-Exit (2026-12-08)
- Der enge AM/SSB-Scanbereich wird über die gemeinsame `calculateBounds()`-Logik auch für den BandMonitor verwendet. Damit gilt dort ebenfalls standardmäßig 50 kHz Gesamtbreite (25 kHz je Seite der Mittenfrequenz), mit den Span-Optionen 25/50/100 kHz. Die Darstellung bleibt beim BandMonitor zeitlich horizontal von links nach rechts; die Frequenzverteilung liegt in den vertikalen Messzeilen.
- Long Press wird jetzt direkt am Anfang des Hauptloops für `CMD_RF_MONITOR` verarbeitet, bevor Encoder-/Menüpfade die Taste verbrauchen können.
- Long Press in einer Live-Ansicht beendet Waterfall, Signal History und BandMonitor sauber und stellt Frequenz/BFO/Empfang wieder her. In der RF-Einstellungsansicht wechselt Long Press weiterhin zwischen den Einstellfeldern; kurzer Klick übernimmt und schließt die Einstellungen.
- Die Bedienhinweise im RF-Monitor wurden an die neue Bedienung angepasst.
- **Status:** Commits `849e8d2f`, `7aa7ab8f`, `ec0de743`; noch kein Build nach diesen Änderungen und kein Gerätetest. Nutzer soll prüfen, ob Long Press alle drei Ansichten zuverlässig verlässt.

- **Idee:** danach prüfen, ob ein zusätzlicher FT2-Modus für den ATS Mini V4 umgesetzt werden kann. Als technische Open-Source-Referenz wurde **DECODIUM 4.0 Core Shannon** gefunden: https://github.com/iu8lmc/Decodium-4.0-Core-Shannon . Das Projekt enthält einen eigenen FT2-Decoderpfad (u. a. `lib/ft2/`); es ist jedoch kein fertiger ATS-Mini-Port.
- **Quellenlage:** DIAMOND RADIO ATS Mini bietet FT2 laut Produktbeschreibung, veröffentlicht aber keinen entsprechenden Quellcode; das Repository enthält Release-Dateien statt des Decoder-Quelltexts. Daher ist es keine derzeit nutzbare Open-Source-Portierungsquelle.

## CW Academy / browser-based CW Trainer — initial remote-control foundation (2026-12-08)

- User-selected architecture: the ATS Mini is only the paddle/remote and status display; the integrated web page is the training cockpit. The browser handles lesson selection, audio tone generation, decoding/evaluation, feedback, session counters, and the visible training log. The ATS Mini's existing CW receive decoder and audio/DSP paths must remain untouched.
- Reviewed the uploaded phys1cs Radio r0.13 source archive. Its original `MorseTrainer.cpp` is a device-side lesson engine with a phone-follow page; that is not the final architecture requested by the user, so the new remote-control path is separate rather than reusing the device-side trainer.
- Added `MorseRemote.h/.cpp`: a dedicated `CMD_MORSE_REMOTE` screen, web-presence heartbeat, debounced encoder-button press-duration capture, and a small critical-section-protected paddle event queue. Paddle events are forwarded to the browser as durations; no receiver audio, decoder service, or hardware pins are changed.
- Added `PageMorseRemote.h`: a responsive, dark/cyan CW Academy interface for PC and mobile. Current first slice includes a starter K/M set, beginner A/N/T/E/I set, full letters, numbers, mixed alphanumeric and punctuation; listen/transmit or visual mode; WPM, tone pitch and browser volume controls; audio generation in the browser; green/red evaluation; retry-until-correct behavior; session counters and a visible in-session log.
- Added authenticated local routes `/morse`, `/morse/paddle.json` (browser heartbeat plus queued paddle duration), and `POST /morse/exit`. The browser polls the existing ATS web server; no WebSocket dependency or cloud service is introduced. Existing Wi-Fi authentication is respected.
- Added CW TRAINER as a programme entry in all three templates: German, English and Italian. Menu order and click routing are aligned across all three.
- Wired the command into the main loop, screen renderer and Makefile. The encoder button's debounced press duration is captured only while `CMD_MORSE_REMOTE` is active. Long holds are treated as paddle input rather than as the old decoder exit gesture; closing is requested from the web page.
- Static checks performed: embedded browser JavaScript parses successfully; all three programme menus were fetched and compared for matching item order and routing.
- **Not yet performed:** firmware compilation, CI build, flash or physical ATS Mini / phone test. The browser paddle timing threshold and screen status must be validated on the device. Treat this as an initial integration slice, not a finished trainer.
- Next validation priorities: compile on the supported ATS Mini target; test `/morse` from both AP and STA network modes; confirm connection heartbeat, paddle event timing and browser audio on phone/PC; then tune dot/dash classification and expand course content (words, callsigns, Q-codes, mixed radio messages and persistent progress/log export) based on device testing.

## Amberwave – wichtige ATS-Mini-Decoder-Referenz und spätere Empfangsprüfung (2026-12-08)

- **Vom Nutzer ausdrücklich als wichtige Referenz markiert; unbedingt für die weitere Decoder-Arbeit aufbewahren:** https://github.com/hoanb1/amberwave
- Projektbeschreibung: Amberwave ist eine ATS-Mini-basierte Firmware für ESP32-S3/ESP32 mit SI4732. Das öffentliche Repository steht unter MIT-Lizenz (Lizenztext vor jeder Übernahme weiterhin konkret prüfen).
- Erste Quellbaumprüfung auf `main` bestätigt eigenständige Module für:
  - CW: `ats-mini/CwDecoder.cpp/.h`
  - RTTY: `ats-mini/RttyDecoder.cpp/.h`
  - SSTV: `ats-mini/SstvDecoder.cpp/.h`, `SstvRx.cpp/.h`, `SstvAuto.cpp/.h`
  - Wetterfax/WEFAX: `ats-mini/WefaxDecoder.cpp/.h`, `WefaxRx.cpp/.h`
  - NAVTEX: `ats-mini/NavtexDecoder.cpp/.h`
  - FT8: `ats-mini/Ft8Map.cpp/.h`, `Ft8Sync.cpp/.h`, `Ft8Tx.cpp/.h` sowie `libraries/ft8_lib/`
- Der Nutzer hat im Video insbesondere Wetterfax in Aktion gesehen. Die WEFAX-Quelldateien sind tatsächlich im Repository vorhanden; das beweist noch nicht, dass die Funktionen ohne Anpassung auf unserem ATS-Mini-Ziel laufen.
- **Arbeitsreihenfolge des Nutzers:** CW Academy / CW Trainer zuerst fertigstellen. Danach Amberwave als technische Referenz gezielt untersuchen, insbesondere CW, RTTY, SSTV, Wetterfax/WEFAX und NAVTEX sowie die übrigen Decoder.
- **FT8-Empfangsbeobachtung des Nutzers:** Unser FT8 funktioniert grundsätzlich gut, aber bei anderen Geräten/Firmwares füllt sich die Decode-Anzeige deutlich schneller bzw. es scheinen mehr Stationen decodiert zu werden. Das ist als konkrete spätere Analyseaufgabe festgehalten, nicht als bereits diagnostizierter Fehler.
- Nach Abschluss des CW Trainers FT8-Empfangsleistung systematisch mit Amberwave und ggf. weiteren ATS-Mini-Implementierungen vergleichen. Vor Änderungen zuerst dieselben Empfangsbedingungen möglichst angleichen (Band/Frequenz, Zeitpunkt, Antenne, Signalbedingungen, Modus und UTC-Zeit) und dann die gesamte Empfangskette untersuchen: Audioquelle/-pegel und AGC, Abtastrate/Filterung, FFT/Frequenzauflösung, Synchronisation und Kandidatensuche, Zeit-/Frequenzfenster, Decoder-Schwellen/LDPC sowie CPU-/Task-Zeit und verlorene Samples. Mehr angezeigte Decodes können sowohl von Empfindlichkeit/Algorithmen als auch von Empfangsbedingungen oder Anzeige-/Filterregeln abhängen.
- Ziel ist nicht, blind Werte zu lockern oder den stabilen FT8-Decoder umzuschreiben. Erst Quellvergleich und Messdaten; anschließend mögliche Verbesserungen isoliert testen. Bestehende FT8/FT4-Funktion muss erhalten bleiben.
- **Status:** Repository-Link und Modulübersicht dokumentiert; noch kein Decoder-Port, keine FT8-Änderung und kein Build-/Gerätetest aus dieser Referenz erfolgt.

## Amberwave decoder source snapshot archived locally (2026-12-08)

- Created an offline, decoder-focused source snapshot under `reference/amberwave/` on `development`, copied from upstream `hoanb1/amberwave` branch `main` on 2026-12-08.
- Archived upstream `LICENSE` and `README.md`, CW decoder, RTTY decoder, SSTV receive/decoder/auto-detect modules, WEFAX decoder/receive modules, NAVTEX decoder, FT8 support modules, and the FT8 library source subset with its own README and LICENSE.
- `reference/amberwave/ARCHIVE_README.md` explains provenance, snapshot scope, and that this is a selected source snapshot rather than a complete repository mirror.
- **Important:** all archived files are reference-only. Do not add them to the firmware build, include paths, or Makefile. Do not edit the snapshot in place. Any port must be implemented separately after dependency, hardware/audio-path, and license review. Upstream remains authoritative.
- Next work order remains: finish CW Academy first; then inspect CW, RTTY, SSTV, WEFAX, NAVTEX and other decoder paths. After that, compare FT8 receive performance under controlled identical conditions.
- **FT8 issue to investigate:** the user's current FT8 works, but competing firmware/device demonstrations appear to populate the decode list faster / decode more stations. No cause has been established; compare signal chain, sampling/audio level, AGC, FFT, synchronization/search windows, decoder thresholds/LDPC, scheduling and dropped samples before making isolated changes.

## CW Academy – zweite Ausbaustufe (2026-12-08)

- Die erste Remote-Grundlage bleibt erhalten: ATS Mini als Paddle/Statusgerät, Browser als Trainingscockpit; bestehender CW-Empfangsdecoder und Audio-DSP-Pfad bleiben unberührt.
- Browseroberfläche auf Deutsch lokalisiert (inklusive Verbindungsstatus, Trainingshinweise, Bedienelemente und Protokoll).
- Morse-Lernfolge erweitert: Start E/T, danach A/N/I/M, S/O, R/K/D/U; zusätzlich komplette Buchstaben, Zahlen, gemischte Buchstaben/Zahlen, Satzzeichen und deutsche Umlaute Ä/Ö/Ü/ß.
- Übungsstatistik wird lokal im Browser über localStorage gespeichert und bleibt über Seiten-Neuladen erhalten. Es werden keine Trainingsdaten an einen Cloud-Dienst übertragen.
- Audioausgabe über Web Audio verbessert: jeder Tonlauf besitzt jetzt seinen eigenen Oszillator; ein verzögertes Ende eines vorherigen Signals kann dadurch nicht versehentlich einen neu gestarteten Ton abschalten. Pause beendet die laufende Tonausgabe.
- Geänderte Datei: ats-mini/PageMorseRemote.h (Commits fbee2891d2be267fd32e68ac94a75653e316f627 und 109e770438acaa80908766bd05b0fb3c7fd77626).
- Noch offen / nicht bestätigt: Firmware-Build nach diesen Änderungen, Bedienung auf echtem ATS Mini, Paddle-Dot/Dash-Kalibrierung, Browser-Audio auf Android/PC. Die derzeitige Workflow-Datei ist ausschließlich workflow_dispatch; ein Workflow-Dispatch-Werkzeug steht in dieser Sitzung nicht zur Verfügung. Der letzte sichtbare erfolgreiche Build #122 lief auf einem älteren Commit und bestätigt diese CW-Seitenänderungen daher nicht.
- Nächste Schritte: Build mit manuellem Workflow auslösen, Gerätetest durchführen; anschließend Zeichenabstände/Timing und Mehrzeichenübungen (Wörter, Rufzeichen, Q-Codes) mit sauberer Erkennung von Zeichen- und Wortpausen ergänzen.

## FT8 A/B simultaneous decoder comparison (2026-12-09)

- Added `FtxEngine::Compare` as a separate FT8 session. The existing Original and Experimental selections remain available; the production `FtxDecoder` implementation and original FT8 library sources are not modified.
- In A/B mode, both decoder engines are initialized and receive the same captured `AudioChunk` samples and aligned FT8 slot boundaries from the single existing audio subscription/worker queue. Decoding runs sequentially in the existing worker task; no second ADC capture path, message list, or extra display visualization is added.
- The A/B display is intentionally minimal: two labels (`ORIGINAL`, `AMBERWAVE`) and only the number of successful decodes from the most recently completed slot. Counts reset at the start of each slot. No decoded message text is rendered in this mode.
- Added `FT8 A/B` to the Decoder menu in German, English and Italian templates; the three menus now expose matching Original / Experimental / A/B entries and route to the same engine modes.
- A/B is FT8-only and requires UTC synchronization; offline signal-derived sync remains available only to the Original engine. The A/B worker uses the existing 16 KiB task stack; stack high-water logging remains active and a concise `[FTX][AB]` diagnostic records per-engine decode counts.
- **Verification:** source changes only. No firmware compile, GitHub Actions run, flash or hardware test has been performed. User starts the manual workflow. On-device validation should confirm both counters update for the same slot, compare receive sensitivity under identical audio, and monitor worker stack margin / dropped audio blocks.

## FT8 audio level and persistent startup volume (2026-12-09)

- Confirmed boot sequence already loads `volume` from the existing `settings` Preferences namespace (`prefsLoad(SAVE_SETTINGS|SAVE_VERIFY)`) and `Storage.cpp` already saves it as the `Volume` setting.
- Root cause of lost startup volume: `ats-mini.ino` immediately overwrote the restored setting with a hard-coded `volume = 30`. Removed that override. The existing `DEFAULT_VOLUME` is 35 and is now used only for a first/default configuration; valid saved volume is retained across reboot.
- FT8 monitoring boost changed from 50 to 35 for the normal FT8/FT8 Experimental page. FT4 retains its former 50 boost. A/B does not alter the user's selected volume.
- Manual volume changes made from the FT8 Actions menu now request persistence through the existing delayed Preferences save mechanism.
- A/B speaker output is enabled on entry while preserving the previous mute/amplifier state for restoration on exit. Other decoder pages keep their existing silent-on-entry behavior.
- **Status:** source changes only; not compiled, flashed or device-tested. Original production decoder implementation and its library sources remain untouched.

## Decoder volume – one shared user setting, no automatic overrides (2026-12-09)

- User clarified the required behavior: the receiver's current volume is the only source of truth across the normal radio UI, FT8/FT4/Experimental/A-B decoder pages, and reboot. Example: set radio volume 20 -> every decoder starts at 20; change it to 25 in the decoder Actions menu -> leaving the decoder and rebooting both retain 25.
- Removed all automatic decoder-start volume boosts and decoder-exit volume restoration from `FtxUi.cpp`. No fixed 35/50 target remains in any decoder mode. The decoder uses the current `volume` value without changing it on entry or exit.
- Manual volume adjustment in the decoder Actions menu continues to call `rx.setVolume(volume)` and `prefsRequestSave(SAVE_SETTINGS)`, so the same global setting is applied immediately and persisted through the existing Preferences mechanism.
- Startup no longer overwrites the restored setting with a hard-coded value. Existing `DEFAULT_VOLUME` 35 is only the initial default when no stored setting exists.
- A/B speaker-path behavior is independent of the volume value; the audio mute/amplifier handling remains unchanged by this volume-only cleanup.
- **Status:** source changes only; compile, firmware flash and device validation still required. Original production decoder implementation and its library remain untouched.

## FT8 A/B – unabhängige Slot-Bereitschaft und Diagnose (2026-12-09)

- Erster gezielter A/B-Fix: Original und Amberwave müssen einen FT8-Slot nicht mehr gemeinsam erfolgreich starten. Wenn einer startet und der andere fehlschlägt, läuft der verfügbare Decoder weiter; beide Startresultate werden protokolliert.
- Im A/B-Modus wird nicht mehr mitten im Slot beendet, sobald beide Decoder gleichzeitig `slotReady()` melden. Beide erhalten weiter denselben Audiostrom; am Slotende wird jeder Decoder unabhängig geprüft und nur dann dekodiert, wenn sein eigener Waterfall bereit ist. Damit kann ein Decoder mit abweichender Block-/Waterfall-Grenze den anderen nicht mehr vom Ergebnis abschneiden.
- Pro Slot wird eine strukturierte Diagnose über die vorhandene BootDiagnostics-Seriellog-Ausgabe geschrieben: Ready-Status, gesammelte/maximale Waterfall-Blöcke, Dekodieranzahl je Engine, Audio-RMS, empfangene/verlorene Audioblöcke und Worker-Stackreserve.
- Wichtig: Eine erfolgreiche Dekodierung wird weiterhin anhand der Decoder-Ergebnisanzahl gezählt. Es ist keine Display- oder Textausgabe erforderlich.
- **Status:** Quelländerung auf development; noch nicht kompiliert, gebaut, geflasht oder am Gerät getestet. Diagnose wird zunächst über den vorhandenen seriellen Diagnosepfad ausgegeben, nicht als Roh-Audio in LittleFS geschrieben. Ein kompakter, dauerhaft gespeicherter A/B-Log kann nach dem ersten Build-/Gerätetest ergänzt werden, falls die vorhandenen Diagnosewerte dafür nicht bequem genug abrufbar sind.
- Originaler Produktionsdecoder und seine Bibliothek bleiben unverändert.

## FT8 A/B – identischer Slot-Mitschnitt und getrennte Live-Ergebnisse (2026-12-09)

- Umsetzung von Variante B auf `development`: Im A/B-Modus wird ein FT8-Slot einmalig in einem gemeinsamen PSRAM-Puffer (bis zu 60.000 Samples / 15 Sekunden) aufgenommen. Am Slotende wird exakt derselbe Sample-Puffer zuerst an den Original-Decoder und danach an Amberwave übergeben. Während der Aufnahme laufen keine parallelen Decoder-Pushes.
- Ein Slot mit erkanntem Audio-Queue-Verlust, Zeitlücke oder Pufferüberlauf wird als ungültig markiert und nicht als fairer A/B-Vergleich gewertet. Der Drop-Zeitstempel wird dem betroffenen UTC-Slot zugeordnet.
- Separate Ergebnislisten für Original und Amberwave werden über die Service-Schicht bereitgestellt; die A/B-Anzeige zeigt kumulative A-/B-Zähler seit Testbeginn und jeweils die letzten zwei Texte in getrennten oberen/unteren Bereichen.
- **Schutzregel:** Es wurden ausschließlich `FtxDecoderService.h/.cpp` und `FtxUi.cpp` geändert. `FtxDecoder.cpp/.h`, die Original-FT8-Bibliothek und die Audio-Capture-Implementierung wurden nicht geändert. Die Original-Engine wird nur über ihre bestehende öffentliche API aufgerufen.
- **Commits:** `e5b255ae`, `850e8952`, `77736e3c`, `9b854b61`, `11385d2c`, `d2910297`, `cd62d617`.
- **Status:** Quelländerungen committed, aber noch nicht kompiliert, durch GitHub Actions bestätigt oder am Gerät getestet. Insbesondere PSRAM-Verfügbarkeit, 15-Sekunden-Puffergrenze, Queue-Verluste während der sequentiellen Dekodierung, Live-Textanzeige und Zähler müssen im Build und am ATS Mini geprüft werden.
- **Noch offen:** ein separater LittleFS-A/B-Textlog mit A/B-Kennung, UTC-Slot, SNR, Frequenz und Nachricht; bislang ist die Anzeige umgesetzt, aber kein neuer dauerhafter A/B-Log ergänzt.

### FT8 A/B – Live-Anzeige und LittleFS-Protokoll ergänzt (2026-12-09)
- Die A/B-Seite zeigt jetzt oben die kumulativen Zähler `A: n | B: n` seit Testbeginn. Darunter stehen die letzten zwei Nachrichten von A / Original im oberen und die letzten zwei von B / Amberwave im unteren Anzeigebereich.
- Das vorhandene Menü `LOGGING` startet im A/B-Modus eine eigene Datei mit Präfix `FT8_AB_`. Jede Zeile enthält Decoderkennung A/B, UTC-Slotzeit, Empfangsfrequenz, SNR, Audiofrequenz und dekodierten Nachrichtentext. Die normale FT8-Logging-Datei bleibt davon getrennt.
- Die Textanzeige und das Schreiben nach LittleFS laufen im UI-Aktualisierungspfad, nicht im Audio-Capture-Callback.
- **Aktueller Stand:** Variante B, getrennte Ergebnislisten, Live-Anzeige und A/B-Textlog sind committed. Noch kein Build/CI-Run und kein Gerätetest; ein Push-Run wurde für die bisher geprüfte Commit-ID nicht gefunden. Die manuelle Workflow-Auslösung ist in dieser Sitzung nicht verfügbar.
- **Unverändert:** `FtxDecoder.cpp/.h`, `ExperimentalFtxDecoder.cpp/.h`, Original-FT8-Library und Audio-Capture-Dateien wurden von diesen Änderungen nicht angefasst.

### FT8 A/B – letzter Schutz-Fix (2026-12-09)
- Die Kennzeichnung von Audioverlusten verwendet nun 32-Bit-UTC-Slot-IDs statt 64-Bit-Zeitstempel in gemeinsam genutzten Callback-Daten. Slots, die von bekannten Queue-Verlusten betroffen sein können, werden konservativ aus dem Vergleich ausgeschlossen.
- Der gemeinsame Samplepuffer besitzt eine zusätzliche Blockreserve für die Sample-/Slotgrenzen.
- Diese letzten Änderungen betreffen weiterhin nur den A/B-Service. Originaldecoder und Audio-Capture-Code bleiben unverändert.

### FT8 A/B – Bedienung und Nachrichtenkennzeichnung (2026-12-09)
- Die A/B-Ansicht hat jetzt ein eigenes, erreichbares Aktionsmenü mit `LOGGING`, `BACK` und `EXIT A/B`. Logging kann während des Tests ein- und ausgeschaltet werden; die Datei wird unter `FT8_AB_...` in LittleFS geführt.
- Jede angezeigte Nachricht ist zusätzlich mit `A:` oder `B:` gekennzeichnet.
- **Änderungsumfang seit dem A/B-Diagnose-Commit:** nur `FtxDecoderService.h/.cpp`, `FtxUi.cpp` und `DEVELOPMENT_HANDOFF.md`. Keine Änderungen an `FtxDecoder.cpp/.h`, `ExperimentalFtxDecoder.cpp/.h`, der FT8-Bibliothek oder Audio-Capture-Dateien.
- **Buildstatus:** weiterhin nicht gebaut. Für den aktuellen Commit wurde kein automatischer Push-Run gefunden; in der verfügbaren GitHub-Verbindung ist keine Workflow-Dispatch-Aktion vorhanden. Bitte den vorhandenen manuellen Firmware-Workflow in GitHub starten.

## FT8 A/B rollback and Amberwave UI restoration plan (2026-12-09)

- User approved restoring `ats-mini/src/ftx/FtxUi.cpp` to its exact pre-A/B state from commit `578435d2f3924bdf605851ffeb716b9adc985efc`. This was done; current blob SHA is `908b70a911548314ffd85d7e64bac8e5958030e0`. Do not modify `FtxUi.cpp` again without explicit permission.
- Removed the A/B comparison implementation from `FtxDecoderService.h/.cpp` by restoring their pre-A/B versions from the same stable commit. Original and Amberwave/Experimental remain separately selectable; the original decoder implementation and its library were not changed.
- Decoder menu labels now identify the two choices as `FT8 ORIGINAL` and `FT8 WATERFALL` (Amberwave) in German, English and Italian. Menu routing sends Original to `FtxEngine::Original` and Waterfall to `FtxEngine::Experimental`.
- Amberwave source reference checked: `https://github.com/hoanb1/amberwave`. Its native FT8 UI is implemented in the large `ats-mini/Layout-FT8.cpp/.h` subsystem. The source defines SPLIT, WATERFALL, LOG and MAP views; it also includes dedicated ADC/resampling, FFT/STFT, waterfall history and decoded-traffic presentation. This is a separate integrated UI subsystem, not a small skin that can safely be copied into our existing `FtxUi.cpp`.
- **Not yet ported:** Amberwave's complete native FT8 layout/waterfall has not yet been integrated into our firmware. The current menu label is prepared, but the Amberwave UI port requires a separate, isolated design that does not alter `FtxUi.cpp` or the Original decoder. Do not claim the original Amberwave layout is already active.
- The user also requested a comprehensive set of country flags for the Original FT8 decode list; this remains a separate follow-up task and must not affect decoder logic.
- No firmware build, flash or device validation has been performed after this rollback.

## Amberwave FT8 actions menu – receiver controls and band probe (2026-12-09)

- Expanded only the isolated `ats-mini/src/ftx/AmberwaveFtxUi.cpp` controller. The Actions menu now contains FT8 Frequencies, FT4 Frequencies, decoder-local Speaker ON/OFF, shared receiver Volume, Next View, Back and Exit.
- FT8/FT4 frequency selection uses the existing `DecoderFrequencyList.h` preset table. Selecting a frequency schedules a 2-second probe tune so the operator can listen before confirming; confirming keeps the selected frequency, while cancelling/restoring the preview returns to the previous VFO/band state.
- Volume adjustment uses the existing global `volume` variable, immediately calls `rx.setVolume(volume)`, and requests persistence via `prefsRequestSave(SAVE_SETTINGS)`. No decoder-specific volume shadow value is introduced in the Amberwave UI.
- Speaker mute is deliberately local to the Amberwave decoder session: GPIO3 is switched independently, speaker output starts enabled, and decoder exit releases mute so normal radio audio returns. The amplifier remains powered for the GPIO11 decoder capture path and its previous enable state is restored on exit.
- **Protected source:** `ats-mini/src/ftx/FtxUi.cpp` was not changed; its current blob SHA remains `908b70a911548314ffd85d7e64bac8e5958030e0`. The original decoder and FT8 library remain untouched.
- **Important remaining integration decision:** the current protected Original decoder source still contains its historical automatic volume-50 boost and restores its previous value on exit. Therefore the single-global-volume behavior is implemented in the Amberwave menu, but is not yet unified across the protected Original decoder until the user explicitly authorizes changing that protected file or a separate shared volume-control design is approved.
- **Validation:** source edits only. No firmware compilation, GitHub Actions run, flash or device test has been performed. The user starts the manual firmware workflow. Verify the preview rollback/commit path, band-memory behavior, speaker release, and persistent volume on device.

## Shared receiver volume – Original FT8 and Amberwave (2026-12-09)

- User explicitly authorized removing the automatic Volume 50 boost from the Original FT8/FT4 decoder. In `ats-mini/src/ftx/FtxUi.cpp`, removed the entry-time raise to 50 and removed exit-time restoration of the pre-decoder volume. The Original decoder now starts with the current shared system receiver volume and leaves any user adjustment in place when exiting.
- The Original decoder's own volume menu now requests `prefsRequestSave(SAVE_SETTINGS)` after a volume change, matching the Amberwave control. Both decoder menus therefore edit the same global `volume` value and persist it through the existing settings mechanism.
- Decoder-local Speaker ON/OFF remains separate: the Original decoder retains its own temporary speaker mute behavior and releases/restores it on exit; Amberwave has its independent local speaker mute. Speaker state is not made a global setting.
- **Original source updated with explicit user approval:** `ats-mini/src/ftx/FtxUi.cpp` new blob SHA `729b770a1b4f4534591bf59862e18cc99ab18b15`. Prior protected SHA was `908b70a911548314ffd85d7e64bac8e5958030e0`.
- **Validation:** source-only commits. No firmware compile, Actions run, flash or device test has been performed. Check persistence after reboot and confirm both decoder menus reflect the same receiver volume. User normally starts the manual firmware workflow.

## Restore the last selected UI layout at boot (2026-12-09)

- User clarified the requirement: do not force Phys1cs or any other fixed default. On every boot, restore the layout the user last selected.
- Existing persistence was already present: `Storage.cpp` writes `uiLayoutIdx` as `UILayout` in the settings namespace, and `prefsLoad(SAVE_SETTINGS)` restores it during startup. The normal layout selector is handled through the standard sidebar path, which requests `SAVE_ALL` after interaction.
- Found an integration gap: German already listed Phys1cs at index 10, but English and Italian omitted it; storage validation still rejected every saved index above 9 and fell back to TinyRadio. Added Phys1cs as index 10 to English and Italian lists and raised the valid persisted layout maximum to 10. German already had the matching entry and was left unchanged.
- No fixed default was changed. Existing valid saved choices 0–10 remain restored; only invalid values above 10 fall back to TinyRadio (index 6). Fresh-install default remains unchanged.
- Commits: English selector `c789c6a5b382f120513afdf4a0822694cce9bda5`; Italian selector `fb94b2cd455315e6fcef56062f5909ef4e0101dc`; storage validation `a230863c3cbcd22c9fa6c2d3663d6e37f4e80009`.
- Validation: source review only; no compile, Actions run, flash or device test. Verify by selecting Phys1cs, rebooting, and checking that it returns; repeat with another layout.

## UI layout persistence and Phys1cs default (2026-12-09)

- The selected radio layout remains a persistent user preference: `Storage.cpp` already writes `uiLayoutIdx` to the `UILayout` NVS key and restores it during `prefsLoad(SAVE_SETTINGS)`. Changing the layout through the UI follows the normal settings save path.
- Added Phys1cs (index 10) to the English and Italian layout selectors; German already listed it. All three language templates now expose the same 11 layout choices.
- Increased the valid saved-layout upper bound from 9 to 10, so Phys1cs is accepted and restored after reboot instead of being reset to TinyRadio.
- Changed the initial in-memory layout default to index 10 (Phys1cs) in German, English, and Italian menu templates. This is the fresh-install default only: an existing valid saved `UILayout` value still overrides it during settings load, preserving each user's last selected layout.
- No firmware build, GitHub Actions run, flash, or device test was started/performed for these changes.

## Build fix – FT8 settings persistence include (09.12.2026)
- GitHub Actions Run #135 failed during OSPI-DE compilation because `FtxUi.cpp` called `prefsRequestSave(SAVE_SETTINGS)` without including the declarations from `Storage.h`.
- Added the direct `../../Storage.h` include to `ats-mini/src/ftx/FtxUi.cpp`; no runtime behavior or decoder logic changed.
- Fix commit: `159f9fe8d5bcd1f10a1285314ae8aa0af8eaf785`.
- A new firmware build has not yet been started; compilation remains unverified until the next Actions run.

## Original FT8 country flags – expanded display and DXCC prefixes (2026-12-09)

- User approved expanding country recognition and showing real flag graphics only in the Original FT8 decode list. Amberwave, its MAP/LOG views, and all decoder-engine/library files are explicitly out of scope.
- Updated `ats-mini/src/ftx/FtxUi.cpp` only: added compact 22×14 flag drawings for a wider set of countries (including Russia, Ukraine, Bulgaria, Ireland, Portugal, Greece, Romania, Hungary, the Baltic states, Israel, Turkey, India, Brazil, Argentina, China, Taiwan, South Africa, and others). The old two-letter ISO-code badge fallback is removed; truly unresolved calls now receive a neutral globe marker rather than a potentially misleading country code.
- Fixed longest-prefix handling for special callsign prefixes that were previously unreachable with the two-character parser, including `3B8`, `3B9`, `VP9`, `PJ2`, `PJ4`, `PJ5`, `PJ7`, `VP5`, `ZD7`, `ZD8`, `3D2`, and additional island/territory prefixes.
- Commits: `1f22041d7505256ebc275fe0018ef1d762c77dde` (flag graphics and initial mapping); `e487585b8c243bba41a2eb4fdd1bd4a973ba5c7b` (extended prefix handling).
- Current `FtxUi.cpp` blob SHA: `9f110c33a3f50f10778d79354868b352fe876ed8`.
- **Validation:** source edits only. No compile, GitHub Actions run, flash, or device test was started by the assistant. The user starts the manual firmware workflow. Confirm the new flag rendering and representative DXCC prefix mappings on-device after a successful build.

### Original FT8 flag coverage follow-up (2026-12-09)
- Added simplified native flag renderers for the remaining entities already returned by the Original FT8 callsign-prefix table, including the Nordic and Central European flags, additional African/Asian/American countries, and common island entities.
- Source review confirms all 187 distinct ISO-style entity codes currently returned by `countryForCall()` now have a corresponding flag-rendering branch or an explicitly grouped territory flag renderer. This is source-level coverage only; visual accuracy at 22×14 pixels and the DXCC prefix table still require on-device review.
- Follow-up commits: `823190e0ceaca2985688131afcf46e1db937ae97` (expanded flag set); `d0b54a92e4ae6434e2168fec1ad739303109500c` (additional entity flags); `87a930583a3f0cedd942f13d1a8bff2db8f5845c` (renderer branch-structure correction).
- Current `FtxUi.cpp` blob SHA: `9dd6876dbeb1a650e6c5d228ed3fc44b4fc367f9`. A lexical source check confirms balanced braces; no compile was run.
- No Actions run was started by the assistant. The latest branch-head commit should be checked for an automatically triggered push run; if none exists, the user can start the usual manual firmware workflow.

## Amberwave FT8 display and QTH locator update — 2026-12-09
- User-approved display scope: align SPLIT/MAP/LOG view labels with the kHz baseline; remove the SNR column from SPLIT; use the available rows in SPLIT and LOG as rolling recent-message lists; show country flags in LOG; centre MAP on the configured QTH and plot only decoded Maidenhead locators.
- Added a persistent six-character MY QTH LOCATOR editor to Amberwave Actions. It defaults to the existing Original FT8 QTH value JO31TV and stores edits immediately in a dedicated Preferences/NVS namespace `amberwave`, key `QTH`. It does not alter Original FT8 settings or UI.
- LOG reuses the Original FT8 country-prefix recognition and compact 22x14 flag renderer through a new isolated `AmberwaveFtxFlags` module. Original `FtxUi.cpp`, decoder core, libraries, audio path and hardware configuration remain unchanged.
- MAP is now a QTH-centred local locator plot. It uses actual 4/6-character locators parsed from decoded message text; no synthetic reception coordinates are created. LOG distance uses a real decoded locator only and displays `---` if none is present.
- Source review only. No firmware build, Actions run, flash or device verification was performed; user starts the firmware build manually.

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


## 2026-12-11 – Decoder-Frequenzvorschau: Rückstellung der gemeinsamen Preset-Liste abgesichert
- Nutzerumfang bestätigt: laute/klare Amberwave-Hörprobe für sämtliche Decoder-Preset-Wege: FT8 Original, Amberwave/FT8 Waterfall, CW, RTTY, NAVTEX, WEFAX sowie Programme → Decoder → Decoder-Frequenzen mit allen Kategorien und Einträgen.
- Quell-Audit auf `development`: CW, RTTY, FT8 Original, Amberwave, NAVTEX und WEFAX besitzen bereits eine verzögerte 2-Sekunden-Vorschau mit Lautsprecher-/Verstärkerfreigabe. Die gemeinsame Decoder-Frequenzliste in Deutsch/Englisch/Italienisch hatte ebenfalls die 2-Sekunden-Vorschau und Audiofreigabe.
- Dabei wurde eine Lücke in der gemeinsamen Liste gefunden: Beim Abbrechen/Zurückgehen wurde die temporär abgestimmte Frequenz nicht vollständig auf den ursprünglichen VFO/BFO und den vorherigen Band-Speicher zurückgesetzt. Außerdem wurden Band-/Frequenzspeicher schon während jeder Hörprobe persistiert.
- Korrektur in allen drei Sprachquellen: ursprünglichen VFO/BFO sichern, temporären Zielband-Speicher je Vorschau sichern und beim Abbrechen bzw. Zurückgehen vollständig wiederherstellen. Beim Scrollen bleibt die Vorschau stumm und die Abstimmung erfolgt erst nach 2 Sekunden Encoder-Ruhe; vorherige Zielband-Snapshots werden vor der nächsten Vorschau zurückgesetzt. Beim Bestätigen bleibt das ausgewählte Preset erhalten und wird erst dann gespeichert.
- Unverändert: Preset-Definitionen, Routing, empfohlene BFO-/Baud-Werte, Decoder-DSP, Decoder-Services, AudioCaptureService, GPIO11/ADC-Capture und Amberwave-Audiopfad. Die Amberwave-Scrollkorrektur bleibt enthalten; keine Änderung an Amberwave vorgenommen.
- Code-Commit auf `development`: `4553db4023cf8ca864b27025e5a63f24d6d4dd33` – [GitHub-Commit](https://github.com/firetvstick2k2-afk/ats-mini-dev/commit/4553db4023cf8ca864b27025e5a63f24d6d4dd33).
- Geänderte Dateien: `ats-mini/Menu_german.cpp.src`, `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_italian.cpp.src`.
- Verifikation: Quelltextänderungen und Ersetzungsstellen statisch geprüft; kein Firmware-Build, kein Actions-Run, kein Flash und kein Hardwaretest ausgeführt. Die Vorschau und Wiederherstellung müssen nach dem Nutzer-Build am Gerät getestet werden. Insbesondere Abbrechen, mehrfaches Scrollen, direktes Bestätigen vor Ablauf der 2 Sekunden, CW/RTTY/FT8/NAVTEX/WEFAX-Routing und Rückkehr zur vorherigen Frequenz prüfen.
- `main` blieb unangetastet.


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


## SEEK / SCAN – Layout behavior (2026-12-12)
- On the actual SEEK operation, `uiLayoutIdx` is set to `UI_DEFAULT` (layout 0 / Original).
- At SCAN start, the layout is also switched to `UI_DEFAULT` before the first `drawScreen()` call.
- After SEEK or SCAN, the radio remains on Default; the previous layout is neither saved nor automatically restored.
- The user can select another layout manually at any time.
- The SCAN graph remains on the Default layout; other layouts are not overlaid.
- The shared firmware logic and DE/EN/IT menu templates were updated consistently.
- SEEK behavior against Max Arnold's reference (AM/FM hardware seek, SSB step behavior, schedule seek, abort/frequency reconciliation) and SCAN hardware verification remain outstanding.
- No builds, GitHub Actions, or hardware tests were started.


### SEEK – AM/FM hardware station seek (2026-12-12)
- `doSeek()` now routes normal AM/FM SEEK to a dedicated `seekStation(bool up)` routine; SSB remains incremental BFO tuning.
- A stale `seekStop` request is cleared before the sweep, and newly pending user input is checked before starting the hardware seek.
- Progress display and frequency values intentionally remain in this target firmware's receiver-native units (AM/SSB kHz, FM 10-kHz units); upstream's Hz conversion is not copied blindly.
- After the sweep, the final hardware frequency is read via `rx.getCurrentFrequency()` and reconciled through `updateFrequency()` to synchronize software and band state.
- SSB BFO stepping and schedule seek remain separate paths.
- Code was saved to `development` and fetched again for verification. No builds, Actions, or hardware tests.


### SCAN – neutralize SSB BFO during measurement sweep (2026-12-12)
- Comparison with Max Arnold's reference exposed a missing SSB-specific step: the local SCAN previously retained the active BFO/band-calibration offset while measuring sweep points.
- Fixed in `ats-mini/Scan.cpp`: for SSB, the hardware BFO is temporarily set to 0 before the sweep so measurements correspond to the actual dial frequency.
- After the sweep, the saved VFO frequency is retuned and the original BFO, including USB/LSB band calibration, is restored through `updateBFO(savedBFO, true)`. The software value `currentBFO` remains unchanged during the sweep.
- AM/FM behavior, scan step size, measurement collection, web-spectrum interface, and layout remain unchanged.
- Static flow review confirms the SSB offset is neutralized before the sweep and restored after frequency restoration, before unmuting. No firmware build, Actions run, flash, or hardware test was started.


### SCAN – responsive abort during receiver tuning (2026-12-12)
- Abort requests are now checked on every SCAN polling pass, including while the receiver is still tuning to the next frequency.
- Encoder movement and pending button/BLE/serial/TCP abort requests are therefore no longer deferred until after a complete RSSI/SNR measurement.
- An abort exits the sweep through the common cleanup path. The saved frequency and, for SSB, the original BFO plus band calibration are restored before unmuting.
- Fully measured points remain available as a partial result. An abort before the first measurement leaves the valid point count at 0.
- Static flow review and a fresh source fetch completed. No build, Actions run, flash, or hardware test.


### SCAN graph – frequency scaling reviewed (2026-12-12)
- Compared `drawScanGraphs()` in `ats-mini/Draw.cpp` with Max Arnold's upstream implementation.
- The local renderer uses receiver-native units rather than Hz: kHz for AM/SSB and 10-kHz units for FM. Its division by 10, 10-unit tick spacing, and sample lookups are mathematically equivalent to upstream's 10-kHz ticks for AM/SSB and 100-kHz ticks for FM.
- The center-marker offset accounts for the frequency remainder and places the current frequency at the center. The 41 graph columns cover 20 ticks on either side; the wider scan sweep supplies the data points.
- Band edges are respected while drawing. RSSI/SNR getters read completed SCAN data only and return 0 when data is unavailable.
- Result: no change to `Draw.cpp` is required; the current scaling is consistent with the local step-10 scan. The graph remains restricted to the Default layout while `CMD_SCAN` is active.
- Static review, upstream comparison, and fresh source fetch completed. No build, Actions run, flash, or hardware test.

### SEEK / SCAN screen-flow correction (2026-12-13)

- SEEK (previous attempt): `doSeek()` cleared `currentCmd` to leave the SEEK popup. This also ended SEEK mode, so subsequent unpressed encoder turns fell through to `doTune()` instead of invoking `doSeek()` again. The corrective change removes that line.
- SCAN: `clickScan()` leaves the menu state before showing progress, draws the clean Default radio screen, and performs a full redraw after the synchronous scan completes.
- SCAN renderer: `CMD_SCAN` is excluded from the generic radio-menu popup branch in `Draw.cpp`. This makes the `Layout-Default.cpp` spectrum graph branch reachable; previously the early popup return prevented it from drawing.
- Changed files: `ats-mini/ats-mini.ino`, German/English/Italian menu source templates, and `Draw.cpp`.
- No build, GitHub Actions run, flash, or hardware test was performed. Manual user build remains pending.


### SEEK – correction: keep SEEK mode active (2026-12-13)
- Cause of the reported behavior: the local `currentCmd = CMD_NONE` line in `doSeek()` ended the SEEK command on the first encoder movement. The next rotation was therefore handled as normal tuning through `doTune()`.
- Corrected on `development`: removed only that local line and its popup comment. `currentCmd` now remains `CMD_SEEK`, allowing the main loop to route subsequent unpressed encoder turns back through `doSeek()`. `uiLayoutIdx = UI_DEFAULT`, AM/FM hardware seek, SSB BFO stepping, schedule seek, and abort/frequency reconciliation remain unchanged.
- Reference clarification: Max Arnold's original v2.42 does not clear `CMD_SEEK` in `doSeek()`. The SEEK popup remains part of the stock UI. A hidden search screen while preserving active SEEK is a separate UI task; it is not achieved by clearing `currentCmd` globally.
- SCAN files and SCAN logic were not changed in this correction.
- No build, GitHub Actions run, flash, or hardware test was started. The user starts builds manually; device testing remains pending.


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


## Wetteroberfläche – Rückkehr zum MiniOS-Originalaufbau (20.12.2026)

- Referenz: `firetvstick2k2-afk/Mini_OS`, Branch `dev/first-build-preparation`, `modules/weather/README.md` (Blob-SHA: `b275863752e72f3917a3817daa999f00ff76d27a`).
- Die Referenz beschreibt den freigegebenen Aufbau für das ATS Mini V4-Display (320 × 170): schwarzer Hintergrund, blauer Außenrahmen RGB565 `0x001F`, weiße kontrastreiche Schrift, lokal gezeichnete Wettersymbole.
- Seite „Heute“ neu angeordnet: Ort und Aktualitätsstatus im Kopfbereich, große Temperatur und Wettersymbol, kurze Wetterbeschreibung sowie vier kompakte Werte (Luftfeuchte, Wind, Niederschlag, Luftdruck) im unteren Bereich.
- Seite „Nächste Tage“ auf fünf kompakte Tageskarten in einer horizontalen Reihe umgestellt; je Karte Wochentag, lokales Wettersymbol, Höchst-/Tiefsttemperatur und Niederschlagswahrscheinlichkeit.
- Animierte Symbole und der dazugehörige periodische Redraw wurden aus der Wetteransicht entfernt; Symbole werden lokal und statisch gezeichnet.
- Ausschließlich `ats-mini/src/weather/WeatherUi.cpp` geändert. Wetterdaten-Service, PLZ-Konfiguration, Menürouting und Mondberechnung blieben unverändert.
- Aktueller Datei-Blob-SHA nach erneutem Abruf: `7180087117a9cfc234d498b3a11a37107ec6852a`.
- **Abgrenzung:** Die MiniOS-Referenz enthält nur Wetteranforderungen und Layoutvorgaben, keine fertigen Icon-Bitmapdateien. Die Wettersymbole bleiben daher lokal gezeichnet und sind an die dokumentierte Darstellung angepasst; eine pixelgenaue Übernahme nicht vorhandener Originalgrafiken wird nicht behauptet.
- **Mondkalender:** In den geprüften zugänglichen MiniOS-Dateien wurde bislang nur die Berechnungslogik, keine originale Mondkalender-Oberfläche bzw. Icon-Grafik gefunden. Die aktuelle Mondoberfläche wurde deshalb bewusst nicht verändert. Für eine echte 1:1-Wiederherstellung ist eine weitere historische Quelle oder ein Screenshot erforderlich.
- **Verifikation:** Datei nach Commit erneut von `development` abgerufen und Blob-SHA bestätigt. Kein Firmware-Build, kein GitHub-Actions-Run, kein Flash und kein Hardwaretest gestartet. Der manuelle Nutzer-Build und ATS-Mini-Gerätetest stehen aus.
- Branch-Regel: ausschließlich `development`; `main` blieb unangetastet.


## Mondkalender – Wiederherstellung des historischen ATS-Mini-Original-Layouts (20.12.2026)

- Historische Originalansicht gefunden: Repository `firetvstick2k2-afk/ats-mini-dev`, Datei `ats-mini/Draw.cpp`, Commit `8fc4067c5e94ff1996d562eed271a3f4627d82d8` (damaliger Blob-SHA `21a1e8a1d4eae5e8d1d3af49fef9ab2dead3767b`).
- Ursprüngliche Gestaltung rekonstruiert: schwarzer Hintergrund, blauer Außenrahmen, goldener Mond links (Radius 34 px, Mittelpunkt x=54/y=77), Phasenname und Beleuchtung rechts, Vollmond-/Neumondtermine unten.
- Die historische gekrümmte Terminator-Zeichnung wurde wiederhergestellt.
- Umsetzung in die aktuelle modulare Datei `ats-mini/src/moon/MoonUi.cpp` übertragen; aktuelle `MoonCalendar::Snapshot`-Berechnung und Übersetzungsschlüssel bleiben erhalten.
- Aktueller Datei-Blob-SHA nach Commit: `5b7ae691f7309a218819a4e09a786e4630f75fa1`.
- Die Berechnungslogik `MoonCalendar.cpp` wurde nicht geändert. Insbesondere bleibt die Korrektur erhalten, dass ein heute stattfindendes Vollmond-/Neumondereignis nicht als nächstes zukünftiges Ereignis ausgegeben wird.
- Kein Build, kein GitHub-Actions-Run, kein Flash und kein Hardwaretest gestartet. Nutzer-Build und Gerätetest stehen aus.
- Ausschließlich Branch `development` bearbeitet; `main` blieb unangetastet.


## Zeitbasis, FT8-Netzwerk und sichtbarer WLAN-Startstatus – Quellcode-Audit (22.12.2026)

### Bestätigte Befunde

- [x] Das richtige aktive Repository ist `firetvstick2k2-afk/ats-mini-dev`; gearbeitet wird ausschließlich auf `development`.
- [x] Der Sketch setzt die System-Zeitzone beim Start mit `setenv("TZ", "UTC0", 1)` und `tzset()`. Die interne Systemuhr ist damit UTC-basiert; der einstellbare UTC-Offset wird separat für lokale Anzeige/Kalenderberechnungen addiert.
- [x] `ntpSyncTime()` aktualisiert die Systemuhr nur bei `WiFi.status() == WL_CONNECTED`. Im Hauptloop wird die Funktion periodisch alle 60 Sekunden aufgerufen.
- [x] Beim Start ruft `setup()` nach dem Radio- und Displayaufbau `netInit(wifiModeIdx)` auf. Die gespeicherte WLAN-Betriebsart wird daher grundsätzlich beim Start wiederhergestellt.
- [x] `wifiConnect()` zeigt bereits `Connecting to WiFi network...` an und zeichnet den Bildschirm, wartet dann jedoch synchron/blockierend auf `WiFiMulti` (bis zum konfigurierten Timeout). Danach folgt in `netInit()` eine weitere synchrone NTP-Wiederholungsschleife. Das ist noch kein nicht-blockierender, zentral verwalteter Verbindungsstatus.
- [x] `statusShow()` und `statusTick()` verwalten bereits Statusmeldungen mit optionaler Ablaufzeit. Die bestehende WLAN-Meldung wird aktuell nicht als eigener, durchgängiger Verbindungszustand geführt.
- [x] Beide FT8-Einstiege (`ftxUiOpen` / Original und `amberwaveFtxUiOpen` / Experimental) rufen `netStop()` auf und stellen den vorherigen WLAN-Modus beim Verlassen wieder her.
- [x] `FtxDecoderService::enter()` lehnt den Start aktuell ab, wenn der Parameter `wifiOff` nicht `true` ist. Der Servicevertrag erzwingt damit ausdrücklich WLAN-Aus.
- [x] Beide Decoder-Engines werden über denselben Service-Aufrufpfad ausgewählt (`Original` bzw. `Experimental`); die Engine-Adapter für Startslot, Samples und Dekodierung sind getrennt. Die Decoder-Algorithmen werden für die geplante WLAN-/Zeitkorrektur nicht verändert.
- [x] UTC-Verfügbarkeit wird vor dem Start der synchronisierten FT8-Modi geprüft. Der normale FT8-Betrieb erhält UTC-Slotgrenzen aus der Systemuhr; die optionale Offline-Signalsynchronisation ist ein eigener Pfad und nur für Original-FT8 zugelassen.

### UTC-Menü und manuelle Zeit

- [x] Die Einstellungsdefinition enthält getrennte Einträge für `DATUM-ZEIT` und `UTC OFFSET`; beide besitzen eigene Commands (`CMD_DATETIME`, `CMD_UTCOFFSET`) und eigene Encoder-/Zeichenroutinen.
- [x] Die UTC-Offset-Liste enthält Viertelstundenwerte von UTC-12 bis UTC+14. Der aktuelle Offset wird bei Uhrzeit-/Datumsanzeigen zusätzlich zur UTC-Systemzeit angewendet.
- [ ] Noch nicht abschließend verifiziert: Persistenz von `utcOffsetIdx` über Neustarts und die tatsächliche Bedienbarkeit beider Einstellungs-Untermenüs auf dem Gerät.
- [ ] Noch nicht abschließend verifiziert: ob manuelle Datum-/Uhrzeiteingabe in allen Fällen korrekt als UTC interpretiert und anschließend vom Decoder verwendet wird.
- [ ] Der gemeldete Fehler „Untermenü lässt sich nicht öffnen“ muss anhand der vollständigen Settings-Menü-Navigation und eines Gerätetests reproduziert werden. Die isolierten Command-/Draw-Routinen sind vorhanden; daraus allein folgt noch nicht, dass die Navigation im Gerät funktioniert.

### Geplante Korrektur – vor Implementierung weiter prüfen

- [ ] FT8 benötigt eine gültige, stabile UTC-Zeitbasis. WLAN darf nicht allein deshalb abgeschaltet werden, weil ein Decoder gestartet wird, wenn der Nutzer WLAN aktiviert hat und NTP verfügbar bleiben soll.
- [ ] Vor Änderung des Servicevertrags prüfen, ob Audioaufnahme/ADC, Decoder-Worker oder die Hardware bei aktivem WLAN Einschränkungen haben. Danach den `wifiOff`-Zwang in `FtxDecoderService::enter()` gezielt auflösen und beide UI-Einstiege konsistent anpassen.
- [ ] Für beide FT8-Versionen sicherstellen: Start erst bei gültiger UTC-Zeit; NTP-Synchronisierung kann bei bestehender WLAN-Verbindung weiterlaufen; Decoder-Slotgrenzen bleiben UTC-basiert; Offline-Sync bleibt unverändert und auf den bisherigen Original-FT8-Pfad begrenzt.
- [ ] NTP-Initialisierung vom blockierenden `netInit()`-Pfad entkoppeln. Verbindungsaufbau, NTP-Synchronisierung, Erfolg, Fehler und Timeout als nachvollziehbare Zustände führen.
- [ ] Zentrale visuelle Statusanzeige entwerfen: beim Boot bzw. WLAN-Einschalten gut sichtbar „Verbinde mit Netzwerk …“; bei Verbindung automatisch ausblenden bzw. kurz „Verbunden“ anzeigen; bei Fehler/Timeout verständlich informieren. Die Anzeige darf Radio-Layout, Encoder-Eingaben und Hauptloop nicht blockieren.
- [ ] Bestehende `statusShow/statusTick`-Nutzung und Zeichnung untersuchen, bevor ein zentraler Dialog ergänzt wird, damit Statusmeldungen anderer Funktionen nicht überschrieben werden.
- [ ] Erst nach Quellprüfung gezielte Änderungen an Zeit-/Menüführung, WLAN-Lifecycle und Anzeige vornehmen. Decoder-Algorithmen und funktionierende FT8-Engines bleiben unangetastet.

### Verifikation / Grenzen

- Quellcode wurde auf `development` gelesen; die obigen bestätigten Punkte sind Codebefunde, keine Hardwarebeobachtung.
- In diesem Audit wurden keine Firmwaredateien geändert.
- Kein Build, keine GitHub Actions, kein Flash und kein Gerätetest gestartet.
- `main` blieb unangetastet.


## Bedienkonzept ATS Mini Dev als Referenz für Galaxy-/ATS-Mini-Weiterentwicklung (22.12.2026)

### Vom Nutzer gewünschtes Verhalten

- [x] Referenz ist das vorhandene Bediengefühl in ATS Mini Dev; Funktionen sollen anhand des bestehenden Systems abgeglichen und gezielt übernommen werden, nicht durch eine pauschale Neuentwicklung ersetzt werden.
- [x] Encoder-Einmaldruck auf Lautstärke soll ein kompaktes Popup öffnen. Drehen ändert den Wert direkt, die Änderung wird unmittelbar übernommen und die Anzeige kehrt ohne weitere Menüschritte zum Radio-Layout zurück.
- [x] WLAN-Verbindungsaufbau soll sichtbar sein, ohne dass der Nutzer wiederholt den Encoder betätigen oder Menüs öffnen muss.
- [x] Nach erfolgreicher WLAN-Verbindung soll eine klare Erfolgsmeldung mit Netzwerkname und IP-Adresse bzw. lokalem Hostnamen (in ATS Mini Dev aktuell `mini-os.local`) erscheinen.
- [x] Gleiches Prinzip für weitere längere Vorgänge: verständliche Rückmeldung über „läuft gerade“, Erfolg und Fehler; keine unnötigen Eingaben und keine blockierenden Wartephasen.

### Im Quellcode bestätigte Referenzpunkte

- [x] Lautstärke-Popup ist in `ats-mini/Menu_german.cpp.src` als `drawVolumePopup()` vorhanden; die Hauptschleife wechselt bei Encoder-Klick in `CMD_VOLUME`. Der Wert wird über `doVolume()` direkt an `rx.setVolume(volume)` übergeben.
- [x] WLAN-Erfolgsmeldung wird in `Network.cpp/netInit()` mit SSID, lokaler IP und `mini-os.local` vorbereitet.
- [x] WLAN-Startmeldung und Erfolgsanzeige nutzen bereits `statusShow()`; der Verbindungsaufbau selbst ist aber noch synchron/blockierend und Statusphasen sind nicht als ein durchgängiger Lifecycle modelliert.
- [x] Beim Boot wird die gespeicherte Betriebsart `wifiModeIdx` durch `netInit(wifiModeIdx)` wiederhergestellt.

### Dokumentationsentscheidung README

- [x] Die aktuelle `README.md` wurde geprüft. Sie beschreibt ATS Mini V4 / SI4732 / ESP32-S3, nennt Custom-Firmware V1.31 und enthält konkrete projektspezifische Funktionen sowie ein Bild aus dem Projektbestand.
- [ ] README nicht allein aufgrund eines vermuteten Alters löschen. Vor einer Löschung muss geprüft werden, ob Versionsstand, Build-/Installationshinweise und Funktionsliste tatsächlich veraltet sind und ob eine aktuelle Ersatzdokumentation vorhanden ist. Bis dahin bleibt sie erhalten.

### Nächste Schritte

- [ ] Popup-Steuerung und Encoder-Ereignisfluss vollständig nachverfolgen (Öffnen, Drehen, Bestätigen/Timeout, Rückkehr zum vorherigen Layout), damit das Muster sicher auf weitere Statusmeldungen übertragen werden kann.
- [ ] WLAN-Verbindungszustände nicht-blockierend und zentral führen; Popup während „Verbinde …“ anzeigen, bei Erfolg SSID/IP/Hostname anzeigen und automatisch schließen; Fehler und Timeout sichtbar behandeln.
- [ ] Zeit-/NTP-Status in dasselbe Rückmeldekonzept integrieren: „Warte auf WLAN“, „Synchronisiere UTC“, „Zeit synchronisiert“ bzw. verständlicher Fehler. Decoderstart erst mit gültiger Zeitbasis für UTC-synchronisierte FT8-Modi.
- [ ] Zeit-/UTC-Menübedienung und Persistenz separat reproduzieren und verifizieren.
- [ ] Erst nach dem Referenz-Audit Implementierung planen. Vorhandene ATS Mini Dev Popups und Statusanzeigen möglichst wiederverwenden; keine parallele zweite Statusverwaltung einführen.

Keine Firmwaredateien wurden in diesem Schritt geändert. Kein Build, keine Actions, kein Flash und kein Hardwaretest gestartet. Ausschließlich Branch `development`; `main` blieb unangetastet.


## Lautstärke-Popup – Bedienentscheidung (22.12.2026)

- [x] Lautstärke-Popup bleibt unbegrenzt geöffnet, bis der Nutzer den Encoder-Knopf selbst drückt.
- [x] Encoder-Drehung ändert die Lautstärke sofort; der abschließende Klick führt zurück zur Radioansicht („Back to Layout“).
- [x] Kein automatischer Timeout und kein automatisches Schließen bei längerer Inaktivität. Hintergrund: Bei Kurzwellen-Funkgesprächen können längere Sprechpausen auftreten; der Nutzer wartet im geöffneten Popup auf den passenden Moment zur Lautstärkeanpassung.
- [x] Eine erneute Menü-Navigation nach Gesprächspausen muss vermieden werden.


## Lautstärke-Popup: Timeout-Korrektur (22.12.2026)

- [x] `CMD_VOLUME` aus dem globalen `ELAPSED_COMMAND`-Menütimeout ausgenommen. Das Popup schließt nicht mehr selbstständig nach Inaktivität.
- [x] Drehung ändert Lautstärke unmittelbar; Encoder-Klick bestätigt „Back to Layout“.
- [ ] Hardwaretest bei längerer Kurzwellen-Sprechpause durchführen.
- [x] Commit: `4f1ce31b65d1e4c607163f79e46401b7b09bcb3b` auf `development`.


## Kontextuelle Popup-/Overlay-Bedienung für Menüpunkte (22.12.2026)

### Nutzerentscheidung
- [x] Grundsatz: Geeignete Menü-Unterpunkte sollen direkt als kompaktes Popup/Overlay über dem weiterhin sichtbaren Radio-Layout bedient werden, statt mehrere vollständige Menübildschirme bzw. unnötige Untermenüebenen zu öffnen.
- [x] Lautstärke: Auswahl im Hauptmenü soll direkt das mittige Volume-Popup über dem Radio-Layout zeigen. Das separate Zwischenmenü (bisheriger Bild-2-Zustand) entfällt. Optische Referenz für den Kasten ist Bild 3 des Nutzers.
- [x] Der Overlay-Hintergrund darf nicht den gesamten Bildschirm mit einer leeren Menüseite ersetzen; das Radio-Layout bleibt sichtbar.
- [x] Beispiele für weitere geeignete Anwendungen: Helligkeit sowie WLAN-Statusmeldungen wie „Verbinde mit WLAN …“ und „Verbunden mit WLAN …“.
- [x] Die Regel gilt kontextabhängig: Nur dort, wo eine kompakte Overlay-Bedienung oder Statusmeldung sinnvoll ist. Komplexe Menüs/Einstellungen, die echte Auswahl- oder Eingabeschritte benötigen, bleiben eigenständige Ansichten, sofern ein Popup keinen besseren Bedienablauf bietet.
- [x] Ziel ist eine flache, direkte Bedienung mit möglichst wenigen Encoder-Klicks und ohne unnötige Menüebenen.

### Umsetzung noch offen
- [ ] Zuerst vorhandene Volume-Zeichenroutine und Command-/Draw-/Encoder-Fluss prüfen; das vorhandene Timeout-Fix-Verhalten beibehalten.
- [ ] Lautstärke-Auswahl direkt in das Overlay über dem Radio-Layout routen; Zwischenmenü entfernen bzw. überspringen, ohne Lautstärkeregelung oder Rückkehrverhalten zu beschädigen.
- [ ] Helligkeitssteuerung und weitere passende einfache Werteinstellungen auf Eignung für dasselbe Overlay-Muster prüfen.
- [ ] WLAN-Verbindungs- und Erfolgsmeldungen als nicht-blockierende Status-Overlays über dem Radio-Layout anzeigen; Statusphasen und automatische Rückkehr nach Erfolg/Fehler berücksichtigen.
- [ ] Alle drei Menüvorlagen (DE/EN/IT) auf identische Struktur und Command-Routing prüfen, sofern Menüdefinitionen geändert werden.
- [ ] Gerätetest durch den Nutzer; kein Build/Actions/Flash durch ChatGPT starten.

Diese Ergänzung dokumentiert die neue UI-Anforderung; in diesem Schritt wurden keine Firmwaredateien geändert. Ausschließlich Branch `development`; `main` blieb unangetastet.


## Kompakte Volume-/Helligkeits-Overlays über dem Radio-Layout (22.12.2026)

### Umsetzung auf `development`
- [x] `drawVolumePopup()` zeichnet jetzt nur noch eine kompakte mittige Karte mit Lautstärke-Wert und Fortschrittsbalken. Die bisherige Vollbild-Hintergrundlöschung, Menü-Kopfzeile und Vollbild-Fußzeile wurden entfernt.
- [x] `drawBrightnessPopup()` verwendet dasselbe kompakte Kartenlayout.
- [x] `drawScreen()` zeichnet zunächst das normale aktive Radio-Layout und malt anschließend Volume bzw. Helligkeit als Overlay darüber. Das Radio-Layout bleibt dadurch außerhalb der Karte sichtbar.
- [x] Die direkte Encoder-Bedienung bleibt erhalten: Volume wird bei Drehung sofort über `rx.setVolume(volume)` gesetzt; Encoder-Klick beendet `CMD_VOLUME`. Der bestehende Timeout-Ausschluss für `CMD_VOLUME` wurde nicht verändert.
- [x] Helligkeit bleibt über den bestehenden `CMD_BRT`-Dreh-/Klickpfad bedienbar; nur die Darstellung wurde auf die kompakte Overlay-Karte umgestellt.
- [x] Änderungen liegen ausschließlich auf `development`; `main` blieb unangetastet.

### Geänderte Dateien / Commits
- [x] `ats-mini/Menu_german.cpp.src` – Commit `0df0bc2ee45b473470155f59b16d7024eb8591a5`.
- [x] `ats-mini/Draw.cpp` – Commit `019af023efb04c1eea71db7e9f728dab82f30fd7`.

### Noch offen
- [ ] Quellcode-/Buildprüfung durch den Nutzer und Sichtprüfung am ATS Mini V4: Radio-Layout muss rund um die Karte sichtbar bleiben; Werte und Balken müssen bei Encoder-Drehung sauber aktualisieren.
- [ ] Prüfen, ob weitere einfache Radio-/Settings-Werte denselben Overlay-Pfad erhalten sollen. Komplexe Menüs bleiben eigenständige Ansichten.
- [ ] WLAN-Verbindungs- und NTP-Status-Overlays separat in den nicht-blockierenden Netzwerk-Lifecycle integrieren; diese Statusmeldungen sind mit diesen beiden UI-Commits noch nicht umgebaut.
- [ ] Übersetzungs-/Sprachdatei-Abgleich für alle vorhandenen Sprachvarianten vor breiter Ausrollung durchführen.

### Verifikation / Grenzen
- [x] Vor jeder Änderung wurde der aktuelle Datei-Blob-SHA abgerufen und für das Update verwendet.
- [ ] Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest durch ChatGPT gestartet. Der Gerätetest steht aus.


## WLAN-Status im kompakten ATS-Mini-Overlay (22.12.2026)

- [x] Bestehende Statusdarstellung wiederverwendet: `statusShow()` verwaltet die Meldung, `drawStatusOverlay()` zeichnet den kompakten mittigen Kasten über dem aktiven Bildschirm. Keine zweite WLAN-Popup-Optik eingeführt.
- [x] Verifiziert: `clickWiFiMode()` setzt vor `netInit()` bereits `currentCmd = CMD_NONE`; der Verbindungsstatus wird damit über dem Radio-Layout statt über dem WLAN-Menü gezeichnet.
- [x] Während des Verbindungsversuchs zeigt der Kasten jetzt zwei Zeilen: „Connecting to WiFi network…“ und „Please wait…“. Die Meldung bleibt während des synchronen Verbindungsversuchs sichtbar.
- [x] Bei erfolgreicher Verbindung nutzt `netInit()` weiterhin denselben Overlay-Kasten für SSID und IP/Hostname. Bei Fehlschlag wird derselbe Statusweg verwendet.
- [x] Commit: `29e6e8ee2e27d28751b8244af8c5079d7bd0a769` auf `development`.

### Noch offen
- [ ] Netzwerkverbindung später in einen echten nicht-blockierenden Lifecycle überführen; die aktuelle WLAN-Verbindung wartet weiterhin synchron in `wifiConnect()`.
- [ ] Statusphasen am Gerät prüfen: Startmeldung, lange Verbindungssuche, Erfolg mit SSID/IP, Fehler/Timeout und AP-Fallback.
- [ ] Kein Build, keine Actions, kein Flash und kein Hardwaretest durch ChatGPT gestartet. `main` blieb unangetastet.


## Galaxy-OS Netzwerkname / mDNS (22.12.2026)

- [x] WLAN-DHCP-Hostname von `mini-os` auf `galaxy-os` geändert.
- [x] mDNS-Dienst startet jetzt mit `MDNS.begin("galaxy-os")`; Zieladresse ist `http://galaxy-os.local`.
- [x] WLAN-Statusmeldungen für Client- und Access-Point-Modus zeigen jetzt `galaxy-os.local`.
- [x] Änderung ausschließlich auf `development`; `main` blieb unangetastet.
- [ ] Am Gerät prüfen: DHCP-Hostname im Router, mDNS-Auflösung `galaxy-os.local` und HTTP-Zugriff im Client-/AP-Betrieb.
- [ ] Kein Build, keine Actions und kein Flash durch ChatGPT gestartet.
- Commit: `6d532d6d528c07e35be1e28a1d115c5982f96f84`.


## WLAN-Statusanzeige abschließen – Galaxy OS (22.12.2026)

- [x] Zentrale Statusanzeige geprüft: `statusShow()` und `statusTick()` werden im Haupttask verwaltet; `drawStatusOverlay()` zeichnet die Meldung über dem aktiven Radio-Layout. Dieselbe Anzeige wird auch über den relevanten Vollbild-Menüs eingeblendet.
- [x] Verbindungsstart, Erfolg und Fehler verwenden den vorhandenen kompakten Statuskasten; es wurde keine parallele Statusverwaltung eingeführt.
- [x] WLAN-Informationsoverlay geprüft: Modus, Verbindungsstatus, SSID, IP, Signalstärke bzw. AP-Clientzahl werden dargestellt.
- [x] Veralteten Hostnamen im WLAN-Informationsoverlay korrigiert: `atsmini.local` → `galaxy-os.local`. DHCP/mDNS und die Verbindungs-Statusmeldungen verwenden bereits `galaxy-os` bzw. `galaxy-os.local`.
- [x] Änderung in `ats-mini/Draw.cpp`, Commit: `d1d67111b998b7c5f865ec069835df16cca0af87`.
- [ ] Gerätetest: WLAN-Info im Client-, AP- und AP+Client-Modus; SSID/IP/Hostname, Signalstärke und AP-Clientzahl prüfen.
- [ ] Gerätetest: Verbindungsstart, Erfolg, Fehler/Timeout und AP-Fallback auf dem Display kontrollieren.
- [ ] Der Verbindungsaufbau in `wifiConnect()` bleibt derzeit synchron/blockierend. Nächster Implementierungsschritt ist ein nicht-blockierender WLAN-Lifecycle mit zentralen Zuständen und Statusübergängen; bestehende Webserver-/AP-Funktionen müssen erhalten bleiben.
- [ ] Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest durch ChatGPT gestartet. Ausschließlich `development`; `main` blieb unangetastet.


## Nicht-blockierender WLAN-Verbindungsaufbau – erste Lifecycle-Stufe (22.12.2026)

### Umsetzung auf `development`
- [x] Den synchronen `WiFiMulti.run()`-Wartepfad entfernt; WLAN startet jetzt über `WiFi.begin()` und wird in `netTickTime()` schrittweise überwacht.
- [x] Bis zu drei gespeicherte SSIDs samt Kennwörtern werden weiterhin aus den Network-Preferences geladen und nacheinander versucht.
- [x] Pro Zugang gilt ein 10-Sekunden-Versuchsfenster, insgesamt maximal 30 Sekunden. Keine Warteschleife und keine künstlichen `delay()`-Pausen im Verbindungsaufbau.
- [x] Encoder-Abbruch wird im zentralen Tick berücksichtigt.
- [x] AP-only startet AP und Webserver/mDNS ohne STA-Verbindungsversuch; AP+STA behält den Access Point bei und zeigt bei fehlgeschlagenem STA-Versuch weiterhin dessen Zugangsdaten.
- [x] Bei erfolgreicher STA-Verbindung werden NTP-Updateintervall und Clock-Reset vorbereitet; Webserver und mDNS starten nur einmal und nicht im NET_SYNC-Modus.
- [x] Hostname bleibt `galaxy-os`, mDNS-Adresse `galaxy-os.local`.
- [x] FT8-Einstiege und Decoder-Engines wurden nicht geändert.

### Noch offen / nächste Stufen
- [ ] NTP-Lifecycle separat nicht-blockierend umsetzen: initiale Synchronisierung, Wiederholungen, Erfolg/Fehler/Timeout und regelmäßige Aktualisierung.
- [ ] NET_SYNC nach erfolgreicher UTC-Synchronisierung gezielt herunterfahren. Bis zur NTP-Stufe bleibt die Verbindung nach erfolgreichem WLAN-Aufbau bestehen, damit sie nicht vor der Zeitsynchronisierung getrennt wird.
- [ ] Hidden-SSID-Option (`wifiscanhidden`) im neuen Ablauf gezielt verifizieren; gespeicherte SSIDs werden direkt an `WiFi.begin()` übergeben, der WiFiMulti-Scanpfad entfällt.
- [ ] Automatische Wiederverbindung nach späterem Verbindungsverlust ergänzen bzw. prüfen.
- [ ] Nutzer-Build und Gerätetest: drei gespeicherte Netze, falsches Passwort/Timeout, versteckte SSID, AP-only, AP+STA, Abbruch, Webserver und mDNS.

### Verifikation / Grenzen
- [x] Aktueller Blob-SHA vor Änderung abgerufen und für das Update verwendet.
- [ ] Noch keine Build- oder Compilerprüfung; keine GitHub Actions, kein Flash und kein Hardwaretest durch ChatGPT gestartet.
- [x] Ausschließlich Branch `development`; `main` blieb unangetastet.
- Code-Commit: b00b4c1cd2bc744d4aac7f44cc14cf8c62405a9d


### Nachkorrektur / Abschlussprüfung der WLAN-Stufe
- [x] Nach dem ersten Code-Commit den alten, nun ungenutzten synchronen `wifiConnect()`-Rest samt `WiFiMulti`-Abhängigkeit entfernt.
- [x] Aktueller Netzwerk-Code-Commit: `ec8f5bd087ba936abe108762db0bb4f9e699e9bc` (vorherige Lifecycle-Implementierung: `b00b4c1cd2bc744d4aac7f44cc14cf8c62405a9d`).
- [x] Nachkontrolle des aktuellen `Network.cpp`: keine `WiFiMulti`-Referenzen, keine alte `wifiConnect()`-Funktion; `wifiConnectStart()` und `wifiConnectionTick()` vorhanden; keine `delay()`-Warteschleife im neuen Verbindungsabschnitt.
- [ ] Compilerprüfung bleibt offen. Der alte Verbindungsweg ist aus dem Quelltext entfernt; erst der Nutzer-Build bestätigt die tatsächliche Kompilierbarkeit auf den verwendeten ESP32-Profilen.


## Galaxy OS – Übergabe NTP-Lifecycle (22.12.2026)

### Verbindlicher Ausgangspunkt
- Repository: `firetvstick2k2-afk/ats-mini-dev`
- Arbeitsbranch: ausschließlich `development`; `main` bleibt unangetastet.
- Systemname: **Galaxy OS**
- DHCP-Hostname: `galaxy-os`
- mDNS-Adresse: `galaxy-os.local`
- Diese Übergabe baut auf dem zuletzt geprüften WLAN-Lifecycle auf. Vor jeder weiteren Änderung Dateien erneut aus dem aktuellen Branch abrufen und deren aktuelle Blob-SHAs verwenden.

### Bereits umgesetzt – WLAN und Status
- [x] Kompakte Statuskarte für WLAN-Verbindungsstart, Erfolg und Fehler über dem Radio-Layout; bestehende Statusverwaltung wird wiederverwendet.
- [x] WLAN-Informationsanzeige verwendet `galaxy-os.local`.
- [x] Blockierender `WiFiMulti.run()`-Verbindungsweg entfernt.
- [x] WLAN-Verbindungsstart über `WiFi.begin()`; Fortschritt wird im Hauptloop über `netTickTime()` / `wifiConnectionTick()` verarbeitet.
- [x] Bis zu drei gespeicherte Zugangsdaten werden nacheinander versucht; 10 Sekunden je Zugang, maximal 30 Sekunden insgesamt.
- [x] AP-only und AP+STA werden berücksichtigt; Webserver/mDNS werden nach erfolgreichem Verbindungsaufbau passend gestartet.
- [x] Die beiden FT8-Decoderalgorithmen und ihre Einstiegspunkte wurden in dieser WLAN-Stufe nicht geändert.

### Relevante Commits
- `b00b4c1cd2bc744d4aac7f44cc14cf8c62405a9d` – erste nicht-blockierende WLAN-Lifecycle-Stufe.
- `ec8f5bd087ba936abe108762db0bb4f9e699e9bc` – ungenutzten synchronen WiFiMulti-Verbindungsweg entfernt.
- `934cb63560062ebe2065b5bd42621255dd95def0` – Dokumentations-/Prüfkorrektur.
- Frühere WLAN-/Galaxy-OS-Status-Commits sind in den Abschnitten weiter oben dokumentiert.

### Letzter bekannter Quellstand vor der nächsten Arbeit
- `ats-mini/Network.cpp` Blob-SHA: `bfdc0ee0b7d761a949903d08d453bf98f90c2dee`
- `DEVELOPMENT_HANDOFF.md` Blob-SHA vor dieser Übergabe: `2250d1b4ec1d4decf11e6667f334fee09add0cfb`
- Diese SHAs sind historische Anker und dürfen nicht ungeprüft für weitere Änderungen verwendet werden. Vor dem nächsten Edit den aktuellen GitHub-Stand erneut abrufen.
- Der aktuelle Stand wurde in diesem Übergabeschritt auf `development` aus GitHub abgerufen; die vorstehende Dokumentation wird mit diesem Commit ergänzt.

### Nächster Arbeitsschritt: NTP-Lifecycle
- [ ] Zuerst aktuellen Stand von `Network.cpp`, `Utils.cpp`, `ats-mini.ino` sowie benötigten Zeit-/Storage-Dateien auf `development` abrufen und relevante APIs/SHAs prüfen.
- [ ] Bestehenden UTC-Zeitpfad vollständig nachverfolgen: `ntpSyncTime()`, `clockReset()`, `clockAvailable()`, `clockSetEpoch()`, NTPClient und Aufrufe im Hauptloop.
- [ ] Die alte synchrone NTP-Warteschleife aus dem früheren `netInit()`-Ablauf nicht wieder einführen.
- [ ] Eine nicht-blockierende NTP-Zustandsmaschine implementieren: warten auf WLAN, Synchronisierung starten, Ergebnis/Timeout auswerten, begrenzte Wiederholungen und regelmäßige spätere Synchronisierung.
- [ ] Statusphasen über die vorhandene kompakte Statuskarte anzeigen: z. B. „Synchronisiere UTC …“, Erfolg „Zeit synchronisiert“ und verständliche Fehler-/Timeoutmeldung.
- [ ] `NET_SYNC` darf WLAN erst nach bestätigter erfolgreicher UTC-Synchronisierung abschalten. Bei Fehler/Timeout muss der Zustand eindeutig und ohne Hängenbleiben enden.
- [ ] UTC bleibt die interne Systemzeit (`TZ=UTC0`); UTC-Offset wird separat auf lokale Anzeige angewendet.
- [ ] Vor Änderungen prüfen, wie NTP-Client und ESP32 Arduino Core 3.3.12 zusammenspielen; keine ungeprüften Upstream-APIs übernehmen.
- [ ] Automatische WLAN-Wiederverbindung und Hidden-SSID-Verhalten im Zusammenhang mit NTP berücksichtigen, aber den NTP-Schritt klar isolieren.

### FT8 – wichtige Schutzbedingungen
- [x] Beide FT8-Decoderalgorithmen bleiben unverändert.
- [x] Beide FT8-Einstiegspfade verlangen derzeit gültige UTC-Zeit für synchronisierten Betrieb.
- [ ] Vor jeder Änderung am bisherigen WLAN-Aus-Verhalten prüfen, ob ADC-/Audioaufnahme oder Decoder-Worker WLAN tatsächlich ausschließen müssen.
- [ ] Nicht einfach den `wifiOff`-Zwang in `FtxDecoderService::enter()` entfernen. Erst Hardware-/Task-Konflikte und die gewünschte Betriebsart klären.
- [ ] Offline-Signalsynchronisation darf nicht als echte UTC-Systemzeit ausgegeben werden.
- [ ] Ziel: beide Decoder erhalten dieselbe zuverlässige UTC-Zeitbasis; Decoderalgorithmen selbst bleiben unangetastet.

### Datum/Uhrzeit und Persistenz – danach
- [ ] Prüfen, ob manuell gesetzte Zeit über Neustarts gespeichert und wiederhergestellt wird.
- [ ] Persistenz und Anzeige von `utcOffsetIdx` prüfen.
- [ ] Zusammenspiel von manueller Zeit, NTP und RDS-CT untersuchen.
- [ ] Datum-/Uhrzeit-Menüs und UTC-Offset-Menüs am Gerät durch den Nutzer testen lassen.

### Bekannte Risiken / noch nicht verifiziert
- [ ] Hidden-SSID-Einstellung `wifiscanhidden`: wird noch gelesen, aber der neue direkte `WiFi.begin()`-Pfad ersetzt den früheren WiFiMulti-Scanmechanismus. Verhalten gezielt prüfen.
- [ ] Reihenfolge der gespeicherten WLAN-Zugangsdaten ist jetzt sequenziell und nicht zwingend nach Signalstärke sortiert.
- [ ] Automatische Wiederverbindung nach späterem Verbindungsverlust ist noch nicht abgeschlossen.
- [ ] ESP32-Core-Kompatibilität von `WiFi.disconnect(false, false)`, Hidden-SSID-Verhalten und Statusübergänge muss durch Nutzer-Build und Gerätetest bestätigt werden.
- [ ] Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest durch ChatGPT durchgeführt. Die bisherige Arbeit ist Quellcode-/Dokumentationsarbeit, keine Gerätevalidierung.

### Arbeitsauftrag für den neuen Chat
**Bitte direkt mit dem NTP-Lifecycle weitermachen. Zuerst den aktuellen GitHub-Stand auf `development` abrufen, die relevanten Dateien und APIs prüfen und danach die nicht-blockierende NTP-Zustandsmaschine implementieren. Vor jeder Dateiänderung aktuelle Blob-SHAs abrufen. Änderungen und offene Punkte fortlaufend in dieser Datei dokumentieren. Keine Builds und keine GitHub Actions starten.**


## Galaxy OS – Nicht-blockierender NTP-Lifecycle (22.12.2026)

### Umsetzung auf `development`
- [x] Den blockierenden `NTPClient::update()`-Pfad und die alte 60-Sekunden-Abfrage aus `ats-mini.ino` entfernt.
- [x] NTP läuft jetzt über ESP-IDF SNTP mit `configTime()`; die Radio-Hauptschleife wartet weder auf DNS noch auf UDP-Antworten.
- [x] Synchronisierungsergebnis wird über `sntp_set_time_sync_notification_cb()` signalisiert und im regulären `netTickTime()`-Tick ausgewertet.
- [x] UTC wird nur nach einem tatsächlichen SNTP-Callback und einer plausiblen Epoch-Zeit ab 2026 als verfügbar markiert. `clockSetEpoch()` und die bestehende UTC-interne Zeitbasis bleiben erhalten.
- [x] Drei Server konfiguriert: `0.pool.ntp.org`, `1.pool.ntp.org`, `time.google.com`.
- [x] Initiales Zeitfenster: 45 Sekunden; danach maximal zwei Neustarts über `sntp_restart()` (insgesamt drei Versuche).
- [x] SNTP-Folgeabgleich auf vier Stunden gesetzt.
- [x] Statuskarte zeigt Synchronisierungsstart, Wiederholungsversuche, Erfolg und endgültigen Fehler. Die WLAN-Erfolgsmeldung wird vor dem NTP-Overlay gesetzt, damit der NTP-Status anschließend sichtbar bleibt.
- [x] `NET_SYNC` trennt WLAN erst nach Callback und bestätigter gültiger UTC-Zeit. Bei endgültigem Fehler bleibt WLAN aktiv und der Fehler wird sichtbar gemeldet.
- [x] FT8-Decoder, Audio-/ADC-Dienste und Menüvorlagen wurden für diesen NTP-Schritt nicht geändert.

### Geänderte Dateien / Commits
- [x] `ats-mini/Network.cpp` – NTP-Zustandsmaschine, SNTP-Callback, begrenzte Wiederholungen und Vier-Stunden-Intervall. Commits: `b6b3fdb735464ce3b5de080d213bdb0fe36d8dd6`, `9de1093502d1c906a43da28c53984f5988d9a94c`, `0363b88ab36f1a026ea8e6fdde031740d417a478`.
- [x] `ats-mini/ats-mini.ino` – alte zeitgesteuerte `ntpSyncTime()`-Abfrage aus dem Hauptloop entfernt. Commit: `1fb7cbb2ebb47ad9c6b789716096538a8c55ee5b`.

### Verifikation / Grenzen
- [x] Vor jeder Änderung aktuelle Datei und Blob-SHA aus `development` abgerufen.
- [x] Quelltext nachverfolgt: NTP-Lifecycle wird im zentralen Netzwerk-Tick verarbeitet; kein `NTPClient::update()` mehr im Loop.
- [x] Espressif-Dokumentation bestätigt die verwendeten SNTP-Mechanismen: Callback, Synchronisierungsintervall und `sntp_restart()`.
- [ ] Compilerprüfung / Nutzer-Build steht aus. Insbesondere die Verfügbarkeit der SNTP-Header/API im festgelegten ESP32 Arduino Core 3.3.12 muss im Nutzer-Build bestätigt werden.
- [ ] Gerätetest: Start mit NET_SYNC, erfolgreicher UTC-Abgleich und anschließendes WLAN-Abschalten.
- [ ] Gerätetest: keine Antwort, drei Zeitfenster, sichtbarer Fehler und WLAN bleibt bei NET_SYNC-Fehler verbunden.
- [ ] Gerätetest: regulärer WLAN-Modus, UTC-Anzeige, Vier-Stunden-Folgeabgleich und Verhalten nach WLAN-Verlust/Wiederverbindung.
- [ ] Datum/Uhrzeit-Menüs, manuelle Zeit und RDS-CT bleiben separate Folgeprüfung.
- [ ] Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest durch ChatGPT gestartet. Ausschließlich `development`; `main` blieb unangetastet.

### Hinweise für die Fortsetzung
- Die SNTP-Bibliothek führt den periodischen Vier-Stunden-Abgleich selbstständig aus. Die Zustandsmaschine verwaltet den initialen Abgleich und die begrenzten Neustarts.
- `ntpIsAvailable()` fragt jetzt die bestehende Systemuhr-Verfügbarkeit über `clockAvailable()` ab.
- Die alte Funktion `ntpSyncTime()` bleibt als kompatibler Tick-Einstieg erhalten; die Hauptschleife ruft sie nicht mehr separat auf.
