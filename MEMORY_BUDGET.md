# Firmware Memory Budget – Baseline and Diagnostics

**Last updated:** 2026-12-19  
**Branch:** `development`  
**Baseline commit:** `dbc1b086826bb8268889244f7c034898226c5832`  
**Baseline GitHub Actions:** [Run #7 – successful](https://github.com/music4ever2026-collab/uv-k5-egzumer-modified/actions/runs/50478156027)

This document records verified target-memory usage and the diagnostic process for attributing flash/RAM consumption. The linker map and symbol/section reports are generated as build artifacts; they are not committed into the source tree.

## 1. Target memory limits

From `firmware.ld`:

| Region | Configured size |
| --- | ---: |
| Flash | 60 KiB = 61,440 bytes |
| RAM | 16 KiB = 16,384 bytes |
| Minimum reserved stack | 128 bytes |
| Minimum heap | 0 bytes |

These are linker-script limits for the current firmware target, not the size of the Git repository or the packed download file.

## 2. Verified baseline build usage

Successful Actions run #6 printed:

```text
   text    data     bss      dec      hex
  56004      44    3096    59144    e708
```

### Flash

Initialized image usage is `text + data`:

- Used: **56,048 bytes**
- Configured: **61,440 bytes**
- Remaining: **5,392 bytes**
- Utilization: **91.2%**
- Headroom: **8.8%**

### RAM

- Initialized data: 44 bytes
- BSS: 3,096 bytes
- Static RAM total: **3,140 bytes**
- Minimum stack reservation: 128 bytes
- Nominal remaining after static RAM and minimum stack: **13,116 bytes**

Peak stack use has not yet been measured. The nominal remainder is not a guaranteed safe allocation for new buffers or decoder state.

## 3. Existing size optimizations and enabled features

The baseline already uses `-Os`, `-flto=auto`, linker `--gc-sections`, `--specs=nano.specs`, and the Cortex-M0 target.

Enabled baseline features include Spectrum, Broadcast FM, UART, AM Fix, faster channel scanning, RSSI bar, audio bar, scan ranges, wide RX, large frequency display, and flashlight.

**Preservation rule:** do not remove or regress Spectrum, Broadcast FM, UART, audio/MicBar display, AM Fix, or the established scan behavior to save space without explicit user approval.

## 4. New build diagnostics

The diagnostic build now produces three additional reports:

| Artifact | Purpose |
| --- | --- |
| `firmware.map` | Linker map with cross-reference information; shows linked sections, object contributions, and symbol placement |
| `firmware-sections.txt` | Section-by-section size report from `arm-none-eabi-size -A` |
| `firmware-symbols.txt` | Defined symbols sorted by size, including symbol sizes and addresses |

These files are uploaded alongside the firmware binaries in the GitHub Actions artifact named `firmware`. They are generated during CI and are not part of the radio firmware image.

The map is enabled through `-Wl,-Map=firmware.map,--cref`. The additional reports are read-only diagnostics and do not alter firmware features or runtime behavior.

## 5. Repository size is not device memory

A prior recursive Git tree inventory found 3,425 tracked files and about 52.95 MiB in the working tree. Most of that is vendored CMSIS material and documentation/media; it is not automatically linked into the radio firmware.

## 6. Next analysis after the diagnostic run

Once the first successful diagnostic artifact is available:

1. Rank the largest linked functions and object contributions.
2. Separate code (`text`), constants (`rodata`), initialized data, and BSS.
3. Identify duplicate or unexpectedly large routines for review.
4. Propose optimizations with estimated savings and regression risk before changing implementation.
5. Keep a conservative flash reserve; do not plan against every remaining byte.
6. Measure stack high-water usage separately before treating nominal free RAM as available.

No feature code or feature flags are changed by this diagnostics commit. No feature has been removed or disabled.
