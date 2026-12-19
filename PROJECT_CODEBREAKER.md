# FUNKENSTEIN K5 — Project Codebreaker

Status: research and architecture notes; no scanner implementation integrated yet.
Target: Quansheng UV-K5 / Egzumer-derived firmware, development branch only.

## Project goal

Build one receive-only analysis tool that combines:

1. Fast, configurable frequency-range scanning (initial targets: 2 m and 70 cm).
2. Signal/code recognition on found carriers.
3. A deduplicated local log of observations and detected metadata.

The scanner must not transmit, respond to, acknowledge, inhibit, or remotely control other radios. It records protocol metadata only; it does not record voice/audio.

## Initial protocol inventory

| Family | What Codebreaker should identify | Initial feasibility |
|---|---|---|
| CTCSS | Sub-audible tone frequency | High: BK4819 already exposes CTCSS/CDCSS scan support |
| DCS / CDCSS | Codeword, 23/24-bit mode, polarity where available | High for standard hardware-supported values; validate raw/non-standard words |
| DTMF | Received tone sequence | Medium: hardware DTMF support exists; current application code is primarily calling/UI logic and needs a clean passive decoder path |
| 5-tone / 5-Tone Selective Calling | Detected code sequence / format | Medium: BK4819 API exposes a combined DTMF/5-tone code read; exact supported formats and timing need bench validation |
| MDC-1200 | Valid packet, opcode, argument, unit ID, CRC/FEC status | Promising: an existing UV-K5 implementation uses BK4819 FSK receive/interrupts |
| Kenwood FleetSync | Packet and unit/status fields | Research candidate; external desktop decoder exists, but embedded integration is unproven |
| Two-tone / Quick Call | Tone pair and timing | Research candidate; likely audio/DSP work, not assumed to be available from current chip API |
| Single-tone / long-tone / alert tones | Frequency, duration, cadence | Research candidate; could share a small tone-analysis engine |
| Bell 202 / AX.25 / APRS | Frame and callsign/packet metadata | Separate optional protocol module; not part of first scanner milestone |

Do not describe a protocol as supported until a real RF test confirms it on this hardware. A decoder that works on recorded audio or SDR samples is not automatically suitable for the UV-K5's limited MCU, RAM, audio path, or BK4819 interface.

## Findings in this firmware baseline

- `driver/bk4819.h` already declares:
  - `BK4819_GetCxCSSScanResult()`
  - `BK4819_GetCDCSSCodeType()`, `BK4819_GetCTCShift()`, `BK4819_GetCTCType()`
  - `BK4819_GetDTMF_5TONE_Code()`
  - `BK4819_PrepareFSKReceive()` and `BK4819_ResetFSK()`
  - `BK4819_GetFrequencyScanResult()`, `BK4819_EnableFrequencyScan()`, `BK4819_SetScanFrequency()`
- The existing channel/frequency scanner is in `app/chFrScanner.c`. With `ENABLE_FASTER_CHANNEL_SCAN`, it currently schedules about 90 ms per frequency/channel step. Its source comment warns that reducing this to around 60 ms or less can miss signals due to squelch response and/or PLL lock time. This is a useful baseline, not a proven optimum for a dedicated range scanner.
- Existing CSS hardware support should be evaluated before writing software tone detectors. Prefer chip-assisted CTCSS/DCS acquisition where reliable, then use software only for gaps such as unusual raw codewords.
- The current Makefile has no integrated MDC-1200 module/feature flag. The external OneOfEleven implementation reports an estimated 2.8 kB feature size in its Makefile; actual size in this branch must be measured only after an authorized build.
- The current branch keeps `ENABLE_DTMF_CALLING=0`. Codebreaker may still implement passive DTMF recognition separately; do not re-enable DTMF calling as a side effect.

## External projects and reference material

### 1. OneOfEleven — UV-K5 MDC-1200 implementation
- Repository: https://github.com/OneOfEleven/uv-k5-firmware-custom
- Relevant files: `mdc1200.c`, `mdc1200.h`, `radio.c`, `functions.c`, Makefile.
- Why it matters: this is the closest hardware-specific reference found. It contains an MDC-1200 packet decoder with sync detection, de-interleaving, FEC correction and CRC validation, and hooks into BK4819 FSK RX/interrupt handling.
- Its Makefile lists MDC-1200 as an optional feature and estimates about 2.8 kB.
- Repository metadata identifies Apache-2.0. Preserve upstream copyright/license notices and review the exact file history before porting any code. Do not copy code blindly; compare register setup and interrupt flow against this branch first.

### 2. atmatthewat — mdc-encode-decode
- Repository: https://github.com/atmatthewat/mdc-encode-decode
- Why it matters: standalone software modem implementation for Motorola MDC-1200; useful as a protocol/reference and possible test-vector source.
- License warning: README states GPL. Do not transplant its implementation into this Apache-2.0 firmware without a deliberate licensing decision. Use only as a study/reference source unless compatibility is resolved.

### 3. russinnes — fsync-mdc1200-decode
- Repository: https://github.com/russinnes/fsync-mdc1200-decode
- Why it matters: desktop/Linux decoder for FleetSync 1/2 and MDC-1200; useful for understanding packet formats and comparing captured test samples.
- License warning: the MDC decoder source identifies GPL-2.0 terms. Treat as reference only unless licensing is explicitly resolved.

### 4. TheGreatCodeholio — icad_tone_detection
- Repository: https://github.com/TheGreatCodeholio/icad_tone_detection
- Why it matters: covers two-tone/Quick Call, pulsed single tones, long tones, hi/low warble, MDC-1200/FleetSync and DTMF from scanner audio recordings.
- Limitation: heavy DSP is delegated to a bundled native binary and the wrapper targets desktop/Python audio workflows. It is a feature inventory and test-reference lead, not a drop-in MCU library. Audit the binary/source license before reuse.

### 5. fagci — k1-scaner
- Repository: https://github.com/fagci/k1-scaner
- Why it matters: UV-K1/K5/K6 + BK4819 range-scanner project with preset/custom ranges, scanlists, blacklist, deduplicated “loot” results, auto-save, and spectrum dumps.
- Useful design ideas: separate scanlists/ranges, skip lists, deduplication, and a persistent hit list. Its hardware/MCU variant and implementation must be compared before porting.

### 6. sdrtrunk — MDCDecoder
- Source: https://github.com/DSheirer/sdrtrunk/blob/master/src/main/java/io/github/dsheirer/module/decode/mdc1200/MDCDecoder.java
- Why it matters: readable high-level reference for the MDC-1200 receive chain: 1200-baud 2FSK/AFSK path, NRZ decoding, sync framing, fixed-length message processing. Java implementation is not suitable for direct firmware integration.

### 7. TA1JS APRS firmware
- Repository: https://github.com/bcanata/uv-k5-firmware-ta1js
- Why it matters: demonstrates on-radio software decoding using the BK4819 FSK engine, with a documented hardware register setup and frame-processing pipeline. APRS is a different protocol, but the hardware/FSK architecture may inform future work.

## Proposed Codebreaker architecture

Keep the feature modular and compile-time optional.

- `app/codebreaker.c/.h`: top-level state machine, start/stop, UI handoff.
- `app/codebreaker_scan.c/.h`: range scan, band presets, step size, dwell/lock timing, skip list and hit queue.
- `app/codebreaker_log.c/.h`: bounded, deduplicated observation records and later export/display.
- Protocol adapters, each independently enabled:
  - `codebreaker_ctcss_dcs`
  - `codebreaker_dtmf`
  - `codebreaker_5tone`
  - `codebreaker_mdc1200`
  - future tone/protocol adapters only after feasibility tests.
- A common observation structure should include frequency, protocol, decoded value/fields, RSSI, timestamp/tick, confidence/validation flags, repeat count, and last-seen time.
- Deduplication key: frequency + protocol + normalized decoded identity. Repeated receptions update count/last-seen/RSSI statistics rather than creating duplicate rows.
- Store only compact metadata. Begin with a bounded RAM queue; persistent storage format and EEPROM/flash budget require a separate design review.

## Scanner performance plan

1. Measure the current frequency-step path and PLL/squelch settling time on the actual radio.
2. Build a dedicated range scanner using the existing frequency setup primitives where possible, not a rapid loop that bypasses hardware settling.
3. Support configurable start/stop/step and named presets for 2 m and 70 cm. Band edges and steps must be configurable for region and use case.
4. Use a short carrier-detection stage first; only when a carrier is found should the scanner spend extra time on code/protocol recognition.
5. Add per-protocol decode windows and a timeout so a stuck/noisy carrier cannot freeze the scan.
6. Maintain a hit queue and deduplicate results.
7. Benchmark missed-hit rate against dwell time using repeatable test transmissions or lawful recorded test signals. Report scan speed and detection reliability separately.

## Suggested implementation order

1. **Baseline audit:** map current scanner, CSS scan, DTMF/5-tone, BK4819 FSK and interrupt paths.
2. **Range scanner prototype:** 2 m/70 cm range presets, configurable step/dwell, hit list; no protocol decoding yet.
3. **CTCSS/DCS logging:** use existing BK4819 CSS result APIs; validate 23/24-bit and polarity/raw code handling.
4. **MDC-1200 receive-only port study:** compare OneOfEleven register/interrupt integration with this branch; port only after code and license review.
5. **Passive DTMF and 5-tone recognition:** independent from calling/transmit features.
6. **Additional tone protocols:** two-tone and alert-tone detection if CPU/RAM/audio-path measurements permit.
7. **Unified UI and persistent log:** after memory/flash budget is known.

## Constraints and non-goals

- Do not modify `main`; development branch only.
- Do not remove or regress MicBar/audio bar, Spectrum, Broadcast FM, or UART without explicit approval.
- DTMF calling remains disabled. Passive decode is a separate feature.
- VOX remains disabled.
- No build or GitHub Actions run without explicit user permission.
- No transmit, remote-control, inhibit, revive, kill, or acknowledgement functions in Codebreaker. Decode/display/log receive metadata only.
- Do not store voice content. Avoid logging personal communications beyond protocol metadata needed for technical testing.
- Do not promise full protocol coverage: some protocols may require external SDR/audio capture or hardware changes beyond the UV-K5.

## Research date and baseline

Research captured: 2026-12-19.
Repository: `music4ever2026-collab/uv-k5-egzumer-modified`.
Target branch at documentation time: `development`.
Baseline commit: `c79c23327b723eeaa0254a3dfb00166b60eec097`.
No firmware source code was integrated as part of this research note.
