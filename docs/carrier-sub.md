# Enhanced carrier-sub destruction

Enhanced mode permits sinking the enemy submarine in F6 / internal mode 8.
Three cannon hull contacts or one missile hull contact start a 12.5-second
sinking sequence, with a pitching, rolling hull and 192 repeating spark trails.
The original component and face collision routines decide whether a weapon
actually hits. Damage is accepted only from the player's cannon or missiles.

The submarine is **record 15, raw type $21**. Record 14 / raw type $20 is the
friendly aircraft carrier: `mission_pilot.c:carrier_wire_destination` reads its
actual arrestor vertices for the return landing. It cannot receive the added
damage. Earlier reports mentioning an unidentified class-$20 surface record
do not identify that record as the submarine.

Sinking the submarine is optional. It neither satisfies nor adds to C0A39E's
aircraft quota. The original objectives, result phases, landing and pilot-file
owner retain their existing rules. Removal does not increment the aircraft
expiry counter. Both scene admission paths and the record-model draw path
prevent the sunk hull from returning; the next scene resets the enhancement.
Vanilla and original-recording lockstep do not bind this rule.

`flight/carrier_sub.c` owns the extra damage and effect state. The frontend
stores it alongside the simulation and presentation owners, so snapshots also
retain the effect. C266AE's confirmed component contacts and C26EBE's confirmed
surface-face contacts feed it. The sinking clock uses the existing fine-rate
adapter, with eight fraction bits, independently of extra presentation draws.
Sparks use deterministic seeds, the loaded palette and the existing world
projection/line renderer; they consume no game randomness or heap allocations.
These are explicitly requested enhancements, not reconstructed original rules.

## Focused validation, 2026-10-29

`fa18_native_carrier_sub_test` loads the disk-backed hull, renders its cached
vertices and sends controlled cannon/missile projectiles through the original
collision geometry. It checks vanilla immunity, protected friendly carrier,
rejected enemy weapons, three cannon hits / one missile hit, pause, 12.5-second
sinking at both 50/60 Hz, unchanged mission counters, no respawn, scene reset,
visible deterministic sparks and byte-exact live-state preservation across
repeated interpolated world draws. The 35-second disk-demo isolation checks
also pass at both physics rates. Desktop and release WASM builds pass.

Complete F6 checks at both rates pass the normal objective, carrier wire,
earned save, menu return and cold progression. Their ordinary keyboard replays
match all sixteen record cores in the playable executable.

Separate complete F6 checks inject controlled submarine damage after mission
entry. The sub is removed before any aircraft expires, and both rates still
finish the original mission, land, increment completions from five to six,
save and return to the menu without allocation violations. The 50 Hz route
uses the existing qualified `gun` pilot option; 60 Hz uses its normal pilot.
These integration checks inject damage only: they do not seed aircraft poses
or objective/result state. They are separate from the hull-contact tests and
ordinary keyboard replay qualification. The unqualified 50 Hz missile-pilot
attempt did not complete and its trace is retained.

From this repository, with testing enabled in the native cache:

```console
ctest --test-dir build/native32-cmake -R "^fa18_native_(carrier_sub|enhanced_state_(50|60))$" --output-on-failure
python tools/native/check_enhanced_missions.py --probe <mission-probe> --runner <game> --rate 50 --modes 8 --output <fresh-directory>
python tools/native/check_enhanced_missions.py --probe <mission-probe> --runner <game> --rate 60 --modes 8 --output <fresh-directory>
<mission-probe> local/media/fa18.adf <eligible-pilot-directory> 50 8 3600 <output-prefix> gun sink-sub
<mission-probe> local/media/fa18.adf <eligible-pilot-directory> 60 8 3600 <output-prefix> sink-sub
```

The pilot directory needs the corresponding retained qualification's initial
78-byte config. `sink-sub` belongs only to the diagnostic executable; the
playable game requires actual weapon contacts. Browser execution and physical
Amiga hardware were not newly qualified for this effect. No full suite or CI
workflow was run.

## Rendered sinking preview

The visual follow-up corrected the original effect insertion point:
`UPDATE_DISPLAY_END` is an alternate buffer return, not completion of an
ordinary world draw. The shared scene wrapper now submits sparks after every
successful world pass, before canvas unbinding, and skips terrain-only passes.
The regression also compares ordinary world output with/without the effect,
so a manually invoked particle-only draw cannot qualify that integration.
Each burst starts at the hull's height at emission time; its subsequent
ballistic motion is independent, and underwater sparks are hidden.

The hull-contact diagnostic optionally captures 157 rendered frames at 12 Hz
from a fixed side camera. It uses the real damage, sinking and world renderer;
the camera and projectile contact are controlled diagnostic inputs.

```console
<carrier-sub-test> local/media/fa18.adf <scratch-pilot-directory> <existing-output-directory>/frame
ffmpeg -framerate 12 -i <output-directory>/frame-%03d.ppm -c:v libx264 -pix_fmt yuv420p <output-directory>/sinking.mp4
```

## Sea-plane clipping

The sinking hull is clipped against world height zero before perspective
projection. Polygons gain intersection vertices at the waterline, crossing
segments are shortened, and submerged point primitives are rejected. This is
bound only around the enhanced sinking sub's model commands, so it applies to
both indexed/planar and canvas rendering without masking unrelated scenery or
the friendly carrier. The original hull and its collision cache stay intact.

`render/model_clip.c` derives the plane using camera cofactors, including the
nonuniform row scales, pitch, yaw, bank and model LOD scale. Attached model
views use C1F158 / `view_transform`'s camera matrix and eye pivot, combined with
the record's actual orientation and height. No horizontal screen-space cutoff
or ocean-colour overpainting is used. Bindings and shared polygon/segment input
storage are restored at the end of each operation.

The analytic regression checks polygon and segment intersections, above/below
classification for multiple camera angles, row scales, LODs, reflected views
and attached cameras. The disk-backed scene test requires a fully submerged
hull to produce exactly the same image as hiding that hull; disabling the
enhancement exposes the underwater geometry and must produce a different
image. The refreshed preview shows the hull disappearing through the sea
instead of remaining visible underwater. Full F6 completion after controlled
sub damage still passes at both 50 and 60 Hz, including landing and saved
progress. Only focused checks were run.
