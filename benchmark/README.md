# Dueto · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-28T02:25:48.050032+00:00 · source `1cffad28045f` · plug-in SHA-256 `ae9c73e50c810f62a29677919da2b5fbb05914405362c9727d911e1cd232c8db`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 4 | 0.1419 | 0.0808 | -0.0610 | 0.1159 | 0.0583 | 0.30 |

[Interactive report](index.html) · [Hembra A/B](../Demos/Hembra-AB.wav) · [Listening guide](../docs/Model.md#hembra-calibration)

All four verified strokes and all 12 velocity measurements are within 0.13. The largest distance was 0.11671 for the Sol de Cuba 1 Macho at velocity 113. The Hembra fit used the benchmark takes. Scores apply to open tones on these two pairs.

## Strokes

The benchmark uses 36 private recordings at velocities 43, 85 and 113. The table lists the largest distances first.

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| bongos-set-1 | 60 | Bongo high open | 36 | Macho Sol de Cuba 1 | verified | 0.1130 | +0.0000 | 902 → 900 | 20 → 20 | 0.0809 | 0.0404 |
| bongos-set-2 | 60 | Bongo high open | 36 | Macho Sol de Cuba 2 | verified | 0.1105 | +0.0000 | 905 → 923 | 15 → 15 | 0.0765 | 0.0392 |
| bongos-set-1 | 48 | Bongo low open | 48 | Hembra Sol de Cuba 1 | verified | 0.0516 | -0.1325 | 388 → 381 | 25 → 30 | 0.1918 | 0.0404 |
| bongos-set-2 | 48 | Bongo low open | 48 | Hembra Sol de Cuba 2 | verified | 0.0483 | -0.1117 | 563 → 543 | 35 → 30 | 0.1748 | 0.0700 |

## Reproduce

Run `Pulso/tools/benchmark/run Dueto` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)

From this repository, run `uv run ../Pulso/tools/benchmark/limit.py Dueto --limit 0.13` to check each verified stroke and velocity in the saved report.
