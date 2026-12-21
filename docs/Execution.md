# Dueto execution profiles

Dueto resolves a key to a physical instrument and an execution profile. The two
bongos share a hand-profile bank; the campana has its own beater-and-grip bank.
Each bank has twelve factory recipes and four free user slots. Authored legacy
user slots remain occupied. Five factory layouts and eight user layouts share
these profiles.

## Ownership

| Owner | Controls |
|---|---|
| Bongo execution | Head/rim/shell, X/Y and scatter, contact velocity, finger/palm share, firmness, spread, angle, cup, striking hand, tangential motion, follow-through and withdrawal |
| Bell execution | Front/bend/side, X/Y and scatter, contact velocity, incident angle, beater hand, tangential motion, follow-through and withdrawal |
| Independent supporting hand | Surface, X/Y, contact area, target pressure, closing and release switches, delay/time/curve, remaining grip |
| Bongo body | Instrument model, tuning/decay, dimensions, shell/head materials, mass, stiffness, opening, imbalance and bridge coupling |
| Bell body and beater | Bell dimensions, metal, wall thickness/stiffness/opening/asymmetry; beater material, hardness, tip width, flex, mass, length and friction |
| Player | Common player timing, velocity and scatter; Dueto seed and left-handed arrangement |
| Recording | Level/pan/mute/solo, Common microphones, inserts, room returns and output routing |

Velocity remains a **From MIDI / Fixed** selector. Disabled closing/release
controls retain their values. The bell does not display finger or palm controls.
Changing between bongos preserves a draft; changing instrument family loads that
family's selected profile so finger settings cannot become bell construction.

## Sound model

Named strokes are initial physical configurations. Their names never select a
tone multiplier, a hidden damper or a prescribed second impulse in the solver.
Bongo fingers and palm use compliant contact masses. The bell uses the effective
beater tip mass and material/length/flex compliance. Common's unilateral contact
integrator returns nonnegative normal force, capped at 300 N per contact, with
bounded substeps. Each contact simulation lasts at most 120 ms. Dueto projects
that force onto its measured-fit membrane, cavity, shell or bell modes.

Tangential motion changes the local modal projection and friction. Its cm/s
scale uses bell mouth width versus length, or drum circumference versus wall
height, so the two chart axes retain their physical dimensions. Repeated
contacts emerge from the same contact dynamics; a Rebound recipe does not
promise an exact flam interval. Use two MIDI notes for a prescribed interval.
The supporting hand has a separate surface position and area, which weight the
modal losses. Closing and opening use the same equation in DSP and both pressure
graphs. Graph previews begin at zero pressure; a live closing begins at the
current pressure.

This is a bounded modal approximation, not a measured finite-element hand or
beater model. Old synthetic slap delay, snap and rebound settings have no output
multiplier replacement. Bell stick flex retains its physical construction role.

## Editing and parity

Ctrl-click a key, or touch and hold it, to edit. Native and HTML views use the
same C++ draft, validation, profile-bank ownership, copy/layout transaction and
pressure samples. Save changes all listed assignments of a shared profile.
Copy for key allocates an unused profile without overwriting an authored slot.
Copy layout materializes its resolved mappings. Duplicate names and full banks
are rejected before the first parameter write.

Audition and right-clicking the position map send an isolated physical recipe
through the bounded audio queue. They do not change host state. Cancel, Escape
and closing discard the draft. Position maps are circular on bongo heads and
rectangular on the bell; X/Y are projected to the playable surface immediately.
Signed MIDI displacement precedes bounded rotated scatter. Common player scatter
can then move the point; disable it for exact location comparisons.

HTML includes Studio, Player, Outputs, Inspect, microphones, recording effects,
room, Library, the native 32-step score and MIDI tools. Studio modes, spectra,
microphone polar curves and pressure graphs come from native data. Common owns
the shell, controls/search, profile views, workbench and shared panels. Dueto
supplies its physical descriptors, factory recipes and native actions. The MIDI
page records surface auditions and downloads the finished native MIDI take.

## Compatibility

- Published host indices are unchanged. Retired parameters and old profile words
  remain reserved and serializable, hidden from ordinary controls and search.
- Canonical profiles are appended after the old Common model fields. Raw zero
  means unauthored; physical values are stored as `value + 1`.
- Authored legacy gesture, position, pressure, release and names are imported
  lazily. Saving materializes the canonical recipe, after which hidden legacy
  controls cannot overwrite it.
- Kit version 6 appends both profile banks, user layouts and shared bell beater
  construction. Versions 1–5 remain readable. The complete file, including its
  tail, is validated before any state is applied.
- Factory CC7 and CC10 control level and pan. CC1 directly takes over the live
  hand pressure envelope. Retired technique CCs no longer alter a strike.
- Duplicate legacy room/send/bleed and player processors are retired; Common is
  authoritative. Old projects preserve indices and useful authored settings but
  **do not promise identical audio**. Keep the previous version for exact recall.

## Verification

`bash scripts/test.sh` exercises audible body/contact/beater controls, support
hand damping, 8–192 kHz stress, draft audition isolation, two-bank transactions,
legacy occupancy, native graphs and atomic kit files. Common separately tests
contact passivity and force caps. `make -C Source PORTABLE_UI=1 -j4` builds native
formats when the platform's UI dependencies are present.

`web/test-schema.mjs` checks the real compiled C++ presentation boundary.
`web/test-layout.cjs` runs the real browser editor, including bongo/bell switching,
panel restoration, private audition, shared/copy behavior and portrait/landscape
layouts. The shared CI also checks native/Wasm DSP equivalence and plugin buses.
Listening in a target DAW and on Android hardware remains release validation.

The physical-shape view preserves the stored surface chart: the head is a disk, the rim is an annular view of the rolled hoop (X around it, Y bottom to top), and the shell is unwrapped. Bell Front, Bend, and Side outlines follow the rendered sheet widths at all 17 longitudinal mesh rows. S1–S3 select the same surfaces in both interfaces. The native 2D view uses this map instead of the old gesture pads; its position and scatter are local audition settings. The physical-shape toggle changes only the view; ellipse/rectangle still selects the variation distribution.

Clicking the assigned instrument in the editor’s 3D view places and auditions the current draft. Other instruments do not change or play the draft. Right-click auditions the existing draft; orbit, pan, zoom, and view controls remain available. These display and preview changes do not alter stored recipes or the sound model. Bell microphone proxies use the rendered bell’s long axis and center; this visual correction does not change audio microphone placement.

Fresh Macho/Hembra Mic A pickups start at 65° elevation, above their heads, rather than the inherited 0° side pickup. Radiation is enabled in the default recording model, so this intentionally changes the fresh bongo recording balance. Saved elevation values, including 0°, still recall exactly; the bell’s default is unchanged. Bongo microphone graphics now use the same centimetre capsule positions as the audio engine, projected through Art’s separate radial and vertical scales.

The bell’s unchanged acoustic capsule coordinates are projected onto its tilted sheet frame, including the lip-to-crown axis. Fresh/reset kit and focused views include the actual capsule bodies; editing mic distance does not refit the camera or replace user zoom and pan.
