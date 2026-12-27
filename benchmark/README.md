# Dueto · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-26T23:56:51.081201+00:00 · source `d5225f97ab36` · plug-in SHA-256 `5f5320c291994e93ae61081ad0982046c00170f4a2c5894e38b493003bfefc27`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 4 | 0.1419 | 0.1419 | +0.0000 | 0.2044 | 0.1052 | 0.34 |

## Strokes

36 private takes at velocities 43, 85 and 113. Sorted by distance, largest first. The baseline records the factory stereo mix and the parameters in the mapping. A provisional stroke is a candidate match. Confirm its gesture before adjusting the sound.

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| bongos-set-1 | 48 | Bongo low open | 48 | Hembra Sol de Cuba 1 | verified | 0.1840 | +0.0000 | 388 → 418 | 25 → 35 | 0.1918 | 0.0404 |
| bongos-set-2 | 48 | Bongo low open | 48 | Hembra Sol de Cuba 2 | verified | 0.1600 | +0.0000 | 563 → 657 | 35 → 40 | 0.1748 | 0.0700 |
| bongos-set-1 | 60 | Bongo high open | 36 | Macho Sol de Cuba 1 | verified | 0.1130 | +0.0000 | 902 → 900 | 20 → 20 | 0.0809 | 0.0404 |
| bongos-set-2 | 60 | Bongo high open | 36 | Macho Sol de Cuba 2 | verified | 0.1105 | +0.0000 | 905 → 923 | 15 → 15 | 0.0765 | 0.0392 |

## Reproduce

Run `Pulso/tools/benchmark/run Dueto` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)
