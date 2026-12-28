# Dueto execution profiles

Macho and Hembra share a bank of hand execution profiles. Each MIDI key chooses a part and a profile. Copy a profile to edit a single assignment, or save the shared profile to update every assignment that uses it.

| Scope | Controls |
|---|---|
| Per key | Instrument, profile, and whether the key is enabled |
| Execution profile | Strike surface and position, scatter, velocity, finger and palm contact, angle, motion, and supporting hand pressure |
| Drum body | Tuning, decay, dimensions, materials, skin mass and stiffness, opening, and lug imbalance |
| Recording | Microphone settings, routing, and effects |

Ctrl-click a piano key to edit it. Press **Space** or click **Audition draft** to hear it before saving. Key repeat does not retrigger the hit. Space remains available when entering a profile or layout name. Cancel and Escape discard changes.

**Edit on 3D instrument** lets you place and audition the draft on its assigned drum. The head is a disk, the rim is an annulus, and the shell uses a rectangular chart. The physical display follows these surfaces without rewriting the stored coordinates. Fresh Mic A pickups start at 65° elevation above both heads. A host or kit can recall a saved elevation of 0°.

The finger and palm masses excite the drum's membrane, cavity, and shell modes through compliant unilateral contacts. The support hand independently shapes grip, closing, and release. A choke changes live damping without injecting a strike. Travel speed is measured in centimetres per second along the selected surface.

The two dice buttons vary body settings while leaving execution profiles intact. The single die affects the selected body. The double die varies both bodies by up to 20% from each current value, within the parameter limits. A zero value stays at zero.

## Two-drum format

The two-drum build changes the parameter layout, kit format, and Multi output count. Multi routes Hembra first and Macho second, followed by Room and the two B microphone returns in drum order. The Studio map starts Hembra at MIDI 36 and Macho at 48.

Run `scripts/test.sh` to check the physical controls, routing, draft isolation, layout and profile editing, kit recall, and the exported VST3 buses. The browser suite also checks Space audition and the dice button placement.
