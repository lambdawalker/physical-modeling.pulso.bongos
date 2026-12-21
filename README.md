# Dueto

**Download Dueto** · [Windows x64 (.exe)](https://lambdawalker.github.io/physical-modeling.pulso/download/Dueto/windows/) · [macOS universal (.dmg)](https://lambdawalker.github.io/physical-modeling.pulso/download/Dueto/macos/) · [Debian / Ubuntu amd64 (.deb)](https://lambdawalker.github.io/physical-modeling.pulso/download/Dueto/linux/)

Physical execution profiles now own playing contact, motion and support-hand pressure. Bongos and campana have separate banks; native and HTML views share draft/save/cancel behavior. See [execution ownership and sound-recall changes](docs/Execution.md).

**[▶ Play Dueto in your browser](https://lambdawalker.github.io/physical-modeling.pulso.bongos/play/)** · [Download desktop plug-ins](https://github.com/lambdawalker/physical-modeling.pulso.bongos/releases/latest)

[Open the Dueto guide](https://lambdawalker.github.io/physical-modeling.pulso.bongos/) · [All Pulso instruments](https://lambdawalker.github.io/physical-modeling.pulso/)

Play the bongo family as a stereo VST3, a multi-output VST3 or a standalone instrument. Choose from **16 pairs of bongos** and **six campanas**. Each hit excites vibrating head, shell or bell modes in real time. No sample library is required.

[Listen to eight bars](Demos/Dueto.wav) · [Get the MIDI](Demos/Dueto.mid) · [Compare four pairs](Demos/Pairs.wav) · [Hear the strokes](Demos/Strokes.wav) · [Player guide](Source/standalone/PLAY.txt) · [Sound model and references](docs/Model.md)

![Dueto with the Studio II pair and Bronze Son bell, surface controls, hand gesture selector and playable keyboard](Screenshots/Viewport.png)

[Model + I/O and output pairs](#modeling-and-capture) · [Pulso feature guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/roadmap.md)

## Microphones, effects and 3D navigation

Open **Mic + FX** in the upper left of the viewport. The microphone follows the selected slot and shares its controls with the mixer.

- **Dynamic** emphasizes the impact and body of a hit.
- **Condenser** brings out the first edge and high-frequency detail.
- **Ribbon** rounds the attack and adds warmth at close range.

Start at the same distance and angle when comparing models. Turn a knob by dragging vertically or click its number, type a value and press Enter. Use **Bypass FX** to compare processing while keeping the mic and the existing room sound.

Low cut, tone and compression operate on each source with shared settings. Reverb adds a stereo tail with adjustable decay. Echo has time in milliseconds and feedback. Both returns start at zero. In either split mode, listen to the Room output for the returns. The new controls are available for host automation.

In 3D, drag the middle mouse button to orbit, hold Shift while dragging it to pan, and use Ctrl with the middle button or the wheel to zoom. Home resets the view when the editor has keyboard focus. Left and right buttons retain the playing gestures.

### Virtual studio

**Mics** gives each selected source two microphone paths. On paired engines the controls apply to both channels. A starts on Classic and B starts off. With Radiation enabled, Classic A uses an omnidirectional reference. For placement, select Omni, Cardioid, Supercardioid or Figure 8. The model controls the capsule color independently. Start with Cardioid at 24 cm and a 0° angle. Drag the polar plot horizontally for azimuth and vertically for elevation. Shift-drag changes the distance. These edits move the capsule in the 3D view. Orbiting the camera never changes the mix.

- Azimuth 0° faces the player. Positive angles move right. Elevation +90° is above the source. Angle rotates the capsule off axis. Face away reverses the aim. On the 2D plot the bright dot shows placement and amber indicates negative polarity. In the 3D overlay amber identifies A, teal identifies B and lavender indicates reversed polarity.
- Select a pickup pattern on B to enable the second mic. Try a close dynamic and a more distant ribbon. Mute either channel to hear the other. Flip B changes polarity. With two physical patterns, Align delays each earlier path to the corresponding later arrival. The pair feeds the existing source pan and bus.
- **Shape** controls attack and sustain, drive, a peaking EQ with adjustable frequency and Q, compression and a stereo-linked sample peak limiter. The limiter is off at 0 dB. A negative ceiling enables it. The input compressor is the same control as on Strip.
- **Space** selects Booth, Wood, Stone or Hall. Raise Early for the first wall reflections and IR mix for the later synthetic stereo response. Reverb adds a separate diffuse tail. Set Echo above zero, then choose Free for milliseconds or a tempo division. T means triplet and D means dotted. The clock follows host tempo when available, then the internal tempo or 120 BPM. Bypass FX leaves the microphones and original instrument ambience active.
- **Compare** switches between two editor memories for the current source and shared effects. Switch to B, edit, then click A to return. Copy overwrites the other memory. Level match uses a smoothed RMS estimate for each source before the room returns. It cannot match a muted mic or compensate for a deep polar null. Allow several hits to settle.
- Save and load three user slots separately for All, Mics, Inserts or Space. Saved presets are shared across Pulso editors on the same account. Only the current settings live in host automation. A/B scratch memories last until the editor closes. No operation changes a tuning, note map or execution profile.

With **Radiation** enabled, each capsule receives separate contributions from the parts of the instrument that produce sound. Distance and angle affect their arrival and tone. The drawing compresses long distances. Built-in rooms are synthetic. **Custom IR** uses a WAV you supply.

## Execution profiles

Click the small rectangle above a key to edit it without playing it. Scroll to reach any MIDI note from 0 to 127. The color at the tip matches the destination in the instrument selector. Play the key itself to audition the result.

**Studio** starts with the live controls. **Rock**, **Cha-cha**, **Salsa** and **Timba** each suggest a different fingering for C2–B2 (MIDI 36–47). They are editable maps. You supply the rhythm. Changing an assignment affects only the current layout.

Select Macho or Hembra for hand gestures, pressure and release. Campana has a separate bank of bell gestures, grip and release. In **Cha-cha**, A2 plays the mouth of the bell and B2 plays its body.

**Edit on the 3D model.** With the key editor open, the amber point marks the saved offset before MIDI movement. The teal area shows the variation shape, radii and angle from **Position**. Click or drag on the assigned drum or bell to move the point without playing a note. A new click can select another playable face. A drag stays on the face where it started. Middle-drag to orbit, Shift + middle-drag to pan and scroll to zoom. If the point is hidden, rotate the model to bring it into view. Use **Copy** first to edit just this key.

![A custom execution projected onto the 3D instrument and its square position map](Screenshots/Execution.png)

- Select a destination or execution with the arrows to assign it, or click **Assign** to accept the displayed pair. **Silence** disables a key. **Default** restores that layout's original behavior for the key.
- Slots 01–08 per bank start with factory executions. Edits affect every key using that execution, even in another layout. **Copy** assigns a free slot from 09–16 to the selected key for independent editing. **Rename** accepts up to 12 printable ASCII characters. Press Enter to save. Click **Reset** twice to restore the shared execution.
- On **Position**, drag the point or set each coordinate from 0 to 127. Choose an ellipse or rectangle, adjust the two radii independently and rotate the area. Zero fixes an axis before rotation. Both radii at zero disable position variation. Each note adds the channel's signed movement to the offset, then samples within both the area and the playable bounds.

### MIDI input for assigned keys

| Mode | X | Y |
| --- | --- | --- |
| Switches (default) | CC102, negative if CC112 ≥ 64 | CC103, negative if CC113 ≥ 64 |
| Bipolar | CC102 − 64 | CC103 − 64 |
| Separate | CC102 − CC112 | CC103 − CC113 |

Select the mode on **MIDI input**. It applies to every layout in the instance. CC121 resets movement on that channel. The host saves the maps and profiles with the project. Standalone keeps the mappings with the kit.

## Editing controls

The top bar shows the full preset name and an abbreviation on each numbered slot. The piano shows note names and octaves alongside the typing shortcuts. MIDI note 60 is C4. Dim keys without a plus sign are outside the three playable parts.

Drag a knob up or down. Click its number once to type in the displayed unit. Press **Enter** to apply or **Esc** to cancel. A dim **CC --** is unassigned. Click any CC badge, type a controller number from 0 to 119 and press **Enter**. Press **Delete** while editing a badge to clear its override and restore any available factory mapping.

Drag the amber center up or down to change a value. Drag the teal outer ring to change its variation, or click either number to type. At 0% the ring is off. A depth of 25% on a 0–100 control allows 60 to range from 35 to 85. The engine picks a new value for each strike or movement and leaves the knob at its base setting.

Use Gesture, X, Y and Pressure to the left of the piano. Gesture selects the hand shape. X and Y place the strike. Pressure sets the damping. Set Velocity on Surface, Decay on Play and Microtiming on Groove. The release controls stay independent. Playing Campana replaces these controls with Stroke, X, Y and Grip. Play a bongo to return to its hand controls.

### Surface point

Drag the amber point beside the piano. Click X or Y to type a coordinate. The arrow opens a larger view with separate sliders for X and Y variation. Click either teal percentage to type it or its badge to assign a controller. Right-click the pad to center it. Right-click a slider to reset that axis.

Choose the ellipse for a rounded area or the rectangle for independent X and Y movement. The teal area stays within the current surface. Set one slider to zero to move along a line, or both to zero to repeat the same target.

## Hand gestures

Select a drum and use **Hand gesture** beside the piano. Click its name to hear it. Keep the target fixed and switch between Palm and Slap, then keep Slap and move from the center to the edge. For a muted slap, raise Pressure and lengthen Hold on **Release**. Switching gestures leaves the radius, X/Y target, resting hand and pressure envelope alone.

Send **CC110** on the drum channel (1–2) before playing the first key of its octave. The fixed notes below play that gesture directly on the drum channel, regardless of the current selection.

| Dial | Gesture | CC110 | Fixed note | Contact |
|---|---|---|---|---|
| 1 | Flat fingers | 0–15 | 16 | Even finger contact, a good starting sound |
| 2 | Palm | 16–31 | 17 | A wide, soft contact that favors low modes |
| 3 | Heel | 32–47 | 18 | A compact strike with the base of the palm |
| 4 | Fingertips | 48–63 | 19 | Narrow, light contact |
| 5 | Slap | 64–79 | 20 | A sharp attack with a delayed finger snap |
| 6 | Press | 80–95 | 21 | Reapply pressure to a ringing head without a new attack |
| 7 | Rub | 96–111 | 22 | A short series of friction pulses controlled by Slide speed |
| 8 | Thumb | 112–127 | 23 | A rounded thumb contact |

**Press** needs a sounding head and some pressure. Try 70% Pressure, a short Hold, a 50 ms Release and zero Final pressure. Play note 16, then note 21 a moment later. A press on a silent drum stays silent.

**Compatibility.** The host parameter *Hand gesture* uses zero to follow the original stroke parameter. The initial open tone is shown as Flat fingers. CC26 recalls a classic stroke with its original placement and damping. Use the gesture arrows or CC110 to resume independent control. Fixed strokes and factory phrases still play as recorded. New kits store gestures and edited steps in version 2 and can load version 1. Surface takes and exported steps use fixed notes, so later selections leave them intact.

## Play the surface

Select or play **Campana** and the panel beside the piano switches to **Front**, **Bend**, **Side** and **Strike**. Drag X and Y or click a number to type it. Set Velocity on **Surface**. Click **Strike** to play the target or right-click for a muted hit. Play **Macho** or **Hembra** to bring back that drum's hand gestures. Dueto remembers the bell target when you switch back.

Incoming MIDI follows the last hit in this panel while leaving the main editor and typing shortcuts on your selected part. The compact controls share the bell target with **Surface**, where **Stroke** sets the bell articulation and its CC assignment.

Open **Surface** and choose **Head**, **Rim** or **Shell** to focus the camera. Click the instrument or set X, Y and Velocity and press **Strike**. On a head, X runs left to right and Y runs near to far, relative to the drum. The center is (64, 64). Coordinates outside the disk land on its edge. On the rim and shell, X wraps around the drum with the seam at the back and Y runs bottom to top. Drag to orbit without triggering a stroke.

The teal ring marks the target and amber shows a hit. Rotation and Spread turn and separate the four modeled finger contacts. The gesture determines how the hand contacts the selected surface. **Place damper** lets you click a separate point on the head (purple). Click **Aim strike** to return to hitting. Try holding Pressure high and moving Damp X during a ringing hit, then vary hold and release on the Release page. Right-click the placement button to clear the point.

On **Campana**, the three buttons select **Front**, **Bend** and **Side** on the outside of the bell. Y runs from lip (0) to crown (127). To sweep across the fold, move X from 0 to 127 on Side, then Bend, then Front. The shared edges meet at the same sound. Right-click to mute. Grip replaces the resting hand on metal.

| Factory MIDI | Action |
|---|---|
| CC104 | 0–42 Head, 43–84 Rim, 85–127 Shell (Front, Bend, Side on Campana) |
| CC102, CC103 | Strike X and Y, each 0–127. Any of CC102–104 enables positioning on the note channel. |
| CC108, CC109 | Finger rotation and spread on the head. Defaults are 64 and 48. |
| Note On | Velocity sets impact strength. Send coordinates before each note that changes location. |
| CC106, CC107 | Damp X and Y on the drum's own channel. CC1 controls pressure. |
| CC20, CC121 | CC20 returns to the original position control. CC121 clears the channel's target and damper. |

Try CC104 = 0, CC102 = 29, CC103 = 81, then note 36 at velocity 105 on channel 1. Send CC106 = 80 and CC107 = 86 with pressure applied to change the tail. Without position messages, existing MIDI uses the original model. Surface coordinates travel in MIDI and are independent of the saved gesture.

**Record MIDI** captures editor strikes, hand placement and pressure. **Stop & save** writes `~/.dueto/surface1.mid` for library slot 1, replacing that slot's previous take. Play it with the same kit, preserve channels and enable factory CCs. Learned assignments take priority. This recording is separate from the Steps pattern.

## First minute

1. Play **R E Q W R E A W** as eighth notes. R gives you a short accent, E a fingertip, Q an open high tone, W a thumb and A the low answer. Play the E and W notes gently on a velocity-sensitive keyboard.
2. Press **X** to hear a two-bar martillo. Press **M** for the bell phrase. Some DAWs reserve letter keys. The on-screen piano works there too.
3. Select **Macho** or **Hembra**, click the profile name and try [Mini Wood or Dandy Nine](Screenshots/Profiles.png). **Pair linked** changes both profiles together in the editor. Unlink to combine heads. A host can automate the two profiles independently. Campana has its own picker.
4. On a bongo, drag the Hand gesture knob and click the gesture name to audition it. Drag the outer ring of a Play control or set it to zero. Try thumb pressure at 80%, final pressure at zero and a 45 ms release. Compare 5 and 180 ms of hold. Move CC1 during a hit to take over.
5. Rotate the view by dragging, zoom with the wheel and click the skins, rims and bell. Right-click for alternate contacts. Drag a mic to change distance and angle. Toggle the cube for pads. Vibration, hands and mics have their own switches.

## Install

Starting with **1.3.0**, each release has its own VST3 ID and filename. After a rescan, select **Dueto 1.3.0** or **Dueto Multi 1.3.0** in your DAW. Keep the previous pair during setup so projects can reopen the plug-ins they used. Choose removal only if you no longer need that pair. Older releases share the original IDs, so keep one unversioned pair for those projects. The standalone app updates in place.

See [all Dueto releases](https://github.com/lambdawalker/physical-modeling.pulso.bongos/releases) for older versions and portable packages. The release includes `SHA256SUMS` for package verification.

Open a successful [build on main](https://github.com/lambdawalker/physical-modeling.pulso.bongos/actions/workflows/release.yml) and download the relevant artifact while signed into GitHub. `dueto-packages` contains Linux and Windows installers, a Linux VST3 archive and the portable apps. `dueto-macos-installer` contains the Mac DMG. `listening-guide` contains a single HTML file that works offline. Version tags also publish [release downloads](https://github.com/lambdawalker/physical-modeling.pulso.bongos/releases).

| System | Plug-ins and application |
|---|---|
| Debian or Ubuntu x86-64 | Run `sudo apt install ./Dueto-1.3.0-Linux-amd64.deb`. Choose the VST3 path during installation or run `sudo dpkg-reconfigure dueto-bongos`. Launch `dueto`. For a local install, extract the two bundles from the VST3 ZIP into `~/.vst3` and unpack the portable tarball separately. Keep the SDL library alongside the application. |
| Windows x64 | Run the unsigned Setup executable. Choose a writable plug-in path scanned by your host. Launch Dueto from the Start menu. The portable ZIP includes its required DLL. |
| macOS 11+ on Apple silicon or Intel | Open the DMG and run Install Dueto. Choose a VST3 directory. The default is `~/Library/Audio/Plug-Ins/VST3`. The application goes in `~/Applications`. Mac binaries are ad hoc signed and unnotarized. |

Rescan your DAW for **Dueto** (one stereo mix) or **Dueto Multi** (macho, hembra, campana and room in By instrument mode). Enable the extra outputs on the instrument track when using Multi. For the standalone, connect MIDI before launch.

## Play and sequence

| Part | MIDI range | Controller channel | Computer keys |
|---|---|---|---|
| Macho · high | 36–47 | 1 | Q W E R T Y U I O P |
| Hembra · low | 48–59 | 2 | A S D F G H J K L Z |
| Campana · bell | 60–71 | 3 | Q W E R T Y U I O P with the bell selected |
| Two-bar triggers | 30–35 | Any | X C V B N M |

The three chromatic ranges work on any channel. Optional General MIDI mode in Library maps channel 10 notes 60, 61 and 56 to open macho, hembra and bell. Note-off lets the part ring. Choke cancels scheduled contacts as well as damping the voice.

| Classic CC26 index | MIDI key | Bongo | Bell |
|---|---|---|---|
| 0 | Range start, follows selector | Open tone | Mouth |
| 1 | +1 | Thumb | Muted mouth |
| 2 | +2 | Fingertip | Half mouth |
| 3 | +3 | Martillo accent | Body |
| 4 | +4 | Center | Back |
| 5 | +5 | Muted finger | Muted body |
| 6 | +6 | Open slap | Muted back |
| 7 | +7 | Ghost | Dead lip |
| 8 | +8 | Rim | Edge |
| 9 | +9 | Choke | Choke |
| 10 | +10 | Press bend | Glance |
| 11 | +11 | Flam | Flam |
| 12 | 24 on part channel | Muted slap | Half body |
| 13 | 25 on part channel | Shell tap | Shoulder |
| 14 | 26 on part channel | Finger roll | Roll |
| 15 | 28 on part channel | Left open | Side tap |

Note **27** on the part channel always plays open. CC26 uses bands of eight values per classic stroke, starting at 0–7. CC1 controls pressure or grip, CC20–21 position and angle, CC22–25 release duration, delay, final pressure and curve, CC27–29 hand, cup and snap, CC7 level and CC10 pan. CC64 and aftertouch add damping. **Library → MIDI Learn** stores up to 16 assignments. A learned CC works across channels and takes priority over factory mappings.

The six triggers play **Martillo, Son 2-3, Son 3-2, Bolero, Repique and Campana**. Select a loop or follow DAW transport in Groove. On the [Steps page](Screenshots/Steps.png), click empty cells to add the current stroke and right-click to erase. Adjust the timing and velocity for each hit across 32 sixteenths. An edited pattern plays through Groove. The six trigger notes always call the factory phrases. Export writes a two-bar MIDI file. Preserve channels when importing it. Kits and exports live in `~/.dueto`. Save a kit before loading a factory arrangement from Library.

## Build and verify

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) for the Python tools. Run scripts with `uv run`. The first run can download the interpreter and dependencies declared in each script.

Clone with submodules. Linux needs a C++20 compiler, GNU Make, pkg-config, Cairo, X11/XCB, Xext, Xrandr, OpenGL and EGL development files. The Linux graphics build targets SSE4.2. The [workflow](.github/workflows/release.yml) lists the Ubuntu dependencies.

```sh
git submodule update --init --recursive
make -C Source -j2 vst3
make -C Source -j2 MULTI=1 vst3
scripts/test.sh
uv run scripts/check-vst3.py bin
uv run Source/tools/demo.py
scripts/site.sh
```

The C++ tests cover the profiles, strokes, control endpoints, timing, sample rates, coupling, MIDI, kit recall, editor geometry and Linux VST3 buses. Additional checks are available with `uv run Source/tests/host.py bin/Dueto-1.3.0.vst3` (Pedalboard, mido, NumPy) and `uv run Source/tools/measure.py` (NumPy, SciPy).

For portable builds use the workflow toolchain and `uv`, set `DEPS` to a new temporary directory, then run `Source/standalone/setup.sh`, `scripts/build.sh` and `packaging/linux-windows.sh`. The native macOS job builds both VST3s and the universal DMG. A matching version tag publishes release assets. The Pages deployment is manual. Run `scripts/site.sh` to produce `_site` and `Downloads/Dueto-Listening-Guide.html`.

The [DPF](https://github.com/DISTRHO/DPF) plug-in uses [bgfx](https://github.com/bkaradzic/bgfx) for the Linux 3D view. Portable editors and SDL2 standalone apps draw the shared mesh in software. See [LICENSE](LICENSE) and the package notices.

## Shared Pulso dependencies

After cloning or pulling, run `git submodule update --init --recursive` from this repository. The product pins [Common](https://github.com/lambdawalker/physical-modeling.pulso.common) for DSP, MIDI, editor and build code and [Art](https://github.com/lambdawalker/physical-modeling.pulso.art) for procedural 3D models. Both are build-time dependencies under `Source/vendor/pulso/`. No separate library installation is needed to play the instrument.

## Modeling and capture

Open **Model + I/O** beside **Mic + FX** in Dueto 1.2.0. Start with the factory map. To compare one control, keep velocity fixed and turn off Player humanization and variation.

- **Compare the heads.** With the room and mic bleed down, hit the macho. Listen to the hembra return as you enable Sympathetic and raise coupling.
- **Try metal.** Play MIDI 60 while changing Wall in Bodies. Return to the heads for Tension. The bridge couples the two drums and leaves the bell independent.
- **Inspect the bell.** Set damper Pressure to zero and select Part 3 in Bodies. In Inspect, cycle Mode to compare the approximate bell shape with the membranes on Parts 1 and 2.

**Two hands** enables separate strength, scatter and touch. **Alternate** changes hand choice during quick repetitions. A key's execution profile still selects the gesture. Turning off **Persistence** restarts the struck resonators on the next hit.

**Inspect** shows the spectrum and a slow-motion illustration of a mode. Switch on **Pickup 3D** under Outputs to see how each microphone faces the source. For a measured room, choose **Import WAV** in the plug-in or drop a WAV on the standalone window. Enable **Custom IR** and raise **IR level**.

### Dueto Multi routing

Open **Outputs**, leave **Independent outs** on and click the route name. Each number below is a stereo pair in your DAW.

| Route | What to connect |
| --- | --- |
| One mix | Pair 1 carries the complete mix by default. The standard VST3 and standalone always use stereo. |
| By instrument | Macho, hembra and campana use pairs 1, 2 and 3. Room uses pair 4. |
| By mic | A stays on the original part pairs. B uses pairs 5–7 in the same order. Room stays on 4. |

Select **Live stage** on the current strip to activate B. If the host shows fewer than 7 pairs, rescan Multi and enable the additional returns. To restore the older split layout, select **By instrument**.

[Physical model](docs/Model.md) · [Controls and IR formats](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/f1bfca321ae8fd6445d8994f867cba9ade7dd336/docs/Modeling.md) · [Compare takes in Escenario](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/escenario.md#compare-and-listen)

## CLAP and browser builds

The shared build produces stereo and Multi CLAP alongside VST3 (`make -C Source clap-versioned` and `make -C Source MULTI=1 clap-versioned`). Installers include CLAP in the platform standard location; separate CLAP ZIPs are also produced.

For the browser build, activate Emscripten 4.0.22 and run `scripts/web.sh --sdk /path/to/webaudiomodules-sdk`. Serve `dist/web/Dueto` over HTTPS or localhost, then open `index.html`. Compatible WAM 2 hosts load `index.js`. Choose Native UI for the full portable editor, or HTML + WebGL (preview) for responsive concentric HTML knobs (amber value / teal variation) and GPU-rendered Art models. Both views use the same AudioWorklet and retain sound settings when switching. Direct links accept `?view=native` and `?view=html`. Hardware MIDI, WAV import and shared JSON presets are available; native profile pickers, pattern editing and browser-local kits remain in Native UI. The earlier plain HTML editor remains at `wam.html`; WAM hosts still use its accessible controls. See [web build details](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/f1bfca321ae8fd6445d8994f867cba9ade7dd336/docs/Web.md).

After the Pages workflow deploys this revision, [play Dueto in your browser](https://lambdawalker.github.io/physical-modeling.pulso.bongos/play/).

The HTML editor follows the native concentric-knob and piano design, with separate CC assignments and a visible Web MIDI input selector. Hover the piano or 3D scene to use computer-keyboard shortcuts. In both the VST and web editors, hold Shift when starting a drag on the inner knob to adjust its outer variation ring.

