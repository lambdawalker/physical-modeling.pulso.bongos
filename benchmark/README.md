# Dueto · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-28T03:41:24.183769+00:00 · source `957724ae4913` · plug-in SHA-256 `82554547fc5b886b6b2bf89a24b451b4c86e6116a85ebd9333f28886245aede9`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 4 | 0.0808 | 0.0764 | -0.0045 | 0.1138 | 0.0479 | 0.32 |

[Interactive report](index.html) · [Listen to the two builds](../Demos/Contact-AB.wav) · [Previous measurements](previous-acoustics.json)

## Contact and resonance

The first distance table compares with the original baseline. The table below compares the immediately preceding sound (`e23d656d`) with `957724ae`. Lower errors are better. The extra velocities use three takes each from the same sampler presets. We reserved them for checking this revision. Earlier fits may have used the same samples. A separate recording session would provide a stronger test.

| Mean error | Main takes (43, 85, 113) | Extra takes (57, 99) |
|---|---:|---:|
| Time and frequency | 0.20517 → 0.19879 | 0.26426 → 0.25605 |
| First 20 ms | 0.25575 → 0.24454 | 0.28105 → 0.27066 |
| Compressed auditory bands | 0.21169 → 0.20357 | 0.22504 → 0.21612 |
| Peak frequencies (Hz) | 7.22777 → 6.83369 | 10.28773 → 10.17007 |
| Band decay (dB) | 4.63914 → 4.55662 | 4.06713 → 4.03758 |
| Variation between hits | 0.07932 → 0.07787 | 0.05308 → 0.05546 |

All 4 strokes and 12 main velocity measurements passed the 0.13 limit. The largest distance was 0.11334 for bongos-set-1 Bongo high open at velocity 113. The main collection contains 36 recordings. The 24 additional recordings contribute only to the extra checks. Stereo readings are descriptive because the original mic positions are unknown.

The listening comparison plays the previous build followed by the revised build at velocity 85, with matched RMS levels. You hear the high then low open stroke from Sol de Cuba 1, followed at three seconds by the same two strokes from Sol de Cuba 2. The high drum now screens the beginning of the attack while the hand lifts. The low drum varies how strongly the strike excites each vibration phase. Both Hembra distances rose slightly, by less than 0.002, while the attack errors fell. The gap in repeated-hit variation increased on the extra velocities.

[Earlier MIDI map and calibration](history/macho-first/index.html) · [Hembra listening guide](../docs/Model.md#hembra-calibration)

## Strokes

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| bongos-set-1 | 60 | Bongo high open | 48 | Macho Sol de Cuba 1 | verified | 0.1105 | -0.0025 | 902 → 913 | 20 → 20 | 0.0809 | 0.0404 |
| bongos-set-2 | 60 | Bongo high open | 48 | Macho Sol de Cuba 2 | verified | 0.0930 | -0.0175 | 905 → 915 | 15 → 15 | 0.0765 | 0.0392 |
| bongos-set-1 | 48 | Bongo low open | 36 | Hembra Sol de Cuba 1 | verified | 0.0524 | +0.0008 | 388 → 380 | 25 → 30 | 0.1918 | 0.0404 |
| bongos-set-2 | 48 | Bongo low open | 36 | Hembra Sol de Cuba 2 | verified | 0.0495 | +0.0013 | 563 → 542 | 35 → 30 | 0.1748 | 0.0700 |

## Reproduce

Run `Pulso/tools/benchmark/run Dueto` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)

From this repository, run `uv run ../Pulso/tools/benchmark/limit.py Dueto --limit 0.13` to check each verified stroke and velocity in the saved report. · [Extra checksums](check.json)
