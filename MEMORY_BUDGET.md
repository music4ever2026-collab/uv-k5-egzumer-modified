# Firmware Memory Budget – Baseline

**Measurement date:** 2026-12-19  
**Branch:** `development`  
**Measured commit:** `c0ea4862044d3682ac38a9ad0c044f820f8d70b8`  
**GitHub Actions:** [Run #6 – successful](https://github.com/music4ever2026-collab/uv-k5-egzumer-modified/actions/runs/50477969653)

This document records the first verified firmware flash/RAM baseline and separates target-device memory from the size of the source repository.

## 1. Target memory limits

From `firmware.ld`:

| Region | Configured size |
| --- | ---: |
| Flash | 60 KiB = 61,440 bytes |
| RAM | 16 KiB = 16,384 bytes |
| Minimum reserved stack | 128 bytes |
| Minimum heap | 0 bytes |

These are linker-script limits for the current firmware target. They are not the storage size of the Git repository.

## 2. Measured build usage

The successful Actions run #6 printed the following `arm-none-eabi-size firmware` result:

```text
   text    data     bss      dec      hex
  56004      44    3096    59144    e708
```

### Flash

The initialized image occupies `text + data` in flash:

- Used: **56,048 bytes**
- Configured: **61,440 bytes**
- Remaining: **5,392 bytes**
- Utilization: **91.2%**
- Headroom: **8.8%**

The `bss` section is zero-initialized RAM and does not occupy bytes in the firmware image stored in flash.

### RAM

- Initialized data: 44 bytes
- Zero-initialized data (`bss`): 3,096 bytes
- Static RAM total: **3,140 bytes**
- Minimum stack reservation: 128 bytes
- Static RAM plus minimum stack reservation: **3,268 bytes**
- Nominal RAM remaining after those figures: **13,116 bytes**

The actual peak stack use has not yet been measured. Therefore, 13,116 bytes is not a guaranteed safe allocation for new features; stack high-water usage and interrupt nesting still need to be measured or conservatively bounded.

## 3. Current build configuration

The successful run compiled with size optimization and dead-section removal:

- `-Os`
- `-flto=auto` (link-time optimization enabled)
- linker `--gc-sections`
- `--specs=nano.specs`
- Cortex-M0 target

Features enabled in this baseline include Spectrum, Broadcast FM, UART, AM Fix, faster channel scanning, RSSI bar, audio bar, scan ranges, wide RX, large frequency display, and flashlight.

Several optional features are already disabled in the Makefile, including Aircopy, NOAA, voice prompts, VOX, alarm, TX 1750 Hz, power-on password, and DTMF calling. Debug display options are also disabled.

**Preservation rule:** do not remove or regress Spectrum, Broadcast FM, UART, or the audio/MicBar display to save space without explicit user approval. Existing AM Fix and scan behavior are also important project goals and must not be casually traded away.

## 4. Source repository size (not device memory)

A recursive Git tree inventory at the measured commit found:

- 3,425 tracked files
- 55,520,848 bytes total in the current tree (about **52.95 MiB**)
- `external/`: 3,244 files, about **42.08 MiB**
- `images/`: 11 files, about **9.80 MiB**
- Firmware-related C/header/assembly/linker source outside `external/`: about **0.95 MiB**

Most of the repository's disk footprint is vendored CMSIS material and documentation/media. These files do not automatically become part of the radio firmware. The Makefile links a selected set of project objects; the external CMSIS tree is primarily used for headers and supporting material.

The Git tree inventory is a snapshot of the current tracked files, not a measurement of the full Git history or a downloadable checkout including metadata.

## 5. What this means for future features

Flash is the immediate constraint: only about **5.3 KiB** remains in the current baseline. A substantial decoder, richer UI, or persistent event log could exceed that budget if implemented without careful modularity.

The preferred approach for new work:

1. Keep new features independently compile-time optional.
2. Keep protocol decoders separate so unused protocol code can be removed by the linker.
3. Use bounded queues and compact records; avoid unbounded buffers and unnecessary strings.
4. Reuse existing BK4819 receive/FSK and scanner paths where technically appropriate rather than duplicating drivers or state machines.
5. Measure each feature's incremental flash, `data`, and `bss` cost against this baseline before combining features.
6. Generate a linker map and section/symbol report in a future diagnostic build to identify the largest actual contributors. No map file was produced by this baseline workflow.
7. Measure stack high-water usage before treating nominal free RAM as available for new buffers or decoding state.

Potential future savings should be investigated by measurement, not guessed from source-file size. The current build already uses `-Os`, LTO, section garbage collection, and newlib-nano, so those standard size optimizations are already active.

## 6. Status and next measurement

- [x] Record linker flash/RAM limits.
- [x] Capture the successful build's `arm-none-eabi-size` output.
- [x] Inventory tracked repository files separately from firmware memory.
- [ ] Produce a linker map and rank flash-consuming symbols/sections.
- [ ] Measure stack high-water usage.
- [ ] Establish per-feature size deltas using controlled builds only when the user authorizes those builds.

No firmware feature code was changed as part of this baseline measurement.
