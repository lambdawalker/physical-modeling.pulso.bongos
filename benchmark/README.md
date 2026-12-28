# Dueto · reference comparison

[Explore the nine-axis radar](index.html) · [Reference mapping](cases.json)

Each axis measures a separate gap. The center means a match. The distance below summarizes spectrum, envelope and velocity response only. Stereo measurements are descriptive.

Measured 2026-12-28T18:41:58.344743+00:00 · source `0dbfbaad94ff` · plug-in SHA-256 `82554547fc5b886b6b2bf89a24b451b4c86e6116a85ebd9333f28886245aede9`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 4 | 0.0764 | 0.0764 | +0.0000 | 0.1138 | 0.0479 | 0.32 |

## Strokes

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| bongos-set-1 | 60 | Bongo high open | 48 | Macho Sol de Cuba 1 | verified | 0.1105 | +0.0000 | 902 → 913 | 20 → 20 | 0.0809 | 0.0404 |
| bongos-set-2 | 60 | Bongo high open | 48 | Macho Sol de Cuba 2 | verified | 0.0930 | +0.0000 | 905 → 915 | 15 → 15 | 0.0765 | 0.0392 |
| bongos-set-1 | 48 | Bongo low open | 36 | Hembra Sol de Cuba 1 | verified | 0.0524 | +0.0000 | 388 → 380 | 25 → 30 | 0.1918 | 0.0404 |
| bongos-set-2 | 48 | Bongo low open | 36 | Hembra Sol de Cuba 2 | verified | 0.0495 | +0.0000 | 563 → 542 | 35 → 30 | 0.1748 | 0.0700 |

## Reproduce

Run `Pulso/tools/benchmark/run Dueto` from the workspace parent with uv and a C++20 compiler available. [Benchmark guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/benchmark.md) · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json) · [Extra checksums](check.json)

Check the main stroke and velocity limits with `uv run ../Pulso/tools/benchmark/limit.py Dueto --limit 0.13` from this instrument folder. The additional velocities 57 and 99 use the same sampler collection.
