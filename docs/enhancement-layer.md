# Vanilla reconstruction and enhancements

PR #6's typed reconstruction (`cababe51`, merged as `4efaab0`) is the shared
game core. The enhancement reference is the preceding main revision `2e53448`.
The restoration adapts its features to the typed core rather than restoring
the earlier address-based implementation.

## Profiles

Desktop and browser play default to enhanced. The browser launcher offers
**Enhanced** and **Original** before starting the game.

```console
build/native/fa18_native.exe --profile vanilla
build/native/fa18_native.exe --profile enhanced
build/native/fa18_native.exe --profile enhanced --simulation-hz 50 --aspect 21:9
```

Vanilla selects original flight cadence, the original bitmap at 4:3, and
keyboard/mouse input. It disables interpolation, expanded rendering, fog,
controller input, native graphics options and demo assistance. Its presentation
and widescreen allocation counters are both zero. `--aspect original` selects
square-pixel diagnostic output instead. Conflicting enhancement options are
rejected. Recorded lockstep execution always uses the vanilla core.

Enhanced retains the original fine-rate adapter with a default of 60 Hz;
50 Hz and the diagnostic x7 rate remain selectable. Presentation follows the
display independently and can interpolate or show the latest endpoint.
Desktop monitor/window aspect selection, browser automatic fullscreen/resizing,
arbitrary ratios within the reserved raster, original cockpit/HUD artwork,
optional fog/altitude sky, pixel scaling, fullscreen shortcuts, controller
learning, separate USB throttles, direct HOTAS actions and the live controller
overlay are restored. Existing browser pilot saves and synchronized tab/audio
suspension remain in place. These are deliberate enhancements, not original
parity claims.

The [enemy carrier submarine](carrier-sub.md) can also be sunk in enhanced
F6 play. Confirmed weapon hits trigger a sinking hull and a shower of sparks.
This optional target leaves the aircraft objectives and friendly landing
carrier intact; vanilla retains its original behavior.

## Typed state boundary

`GameImage` is a singleton with native values and pointers. A copied pointer
still addresses the original image or the live frontend's buffers. Binding a
copied frontend as though those pointers were relative would corrupt live
storage or read the wrong data.

`render/presentation.c` reserves five complete owners at startup: two pose
endpoints, output work, a pre-HUD state and a saved live state. Each isolated
draw saves the original owner, copies in its selected snapshot, draws at the
same native addresses, retains the result, and restores the complete live
owner and bindings. It does not scan/rewrite pointers or run another live
simulation. Numeric reads use the reconstructed record members. Entity birth
and camera-cut guards, held-message glyph coverage and HUD composition retain
their existing responsibilities.

`native_record_pose_position` (C22C80) and `set_record_orientation` (C2D954)
publish interpolated poses. The original C0F138 HUD owners and C330FE glyph
footprints supply the overlays. `input/analog_flight.c` feeds C1B27E's existing
response ramp; command/modifier ownership stays outside the original dynamics.
Simulation carry keys are pointers to the actual typed numeric fields.

The signed C2D868-C2D8A4 stall response from `f2eeac6` is restored: integrate
the signed increment before the original endpoint clamp, and canonicalize
negative turns only in fine-rate operation. The unscaled path retains its
negative word. This prevents the canonical-angle assertion reached by the
previous damaged/stalled-aircraft regression.

The cockpit loader publishes typed pointers and retains all five loaded ILBM
planes. C30752's table explicitly names the instrument plane-pointer cells.
The outline uses the original decoded four-plane colour cache. Planar panel
copies use complete checked CPU views with signed row offsets; indexed screen
components retain their existing adapter. The implementation preserves forward
word order, including overlap and the blitter's zero-height encoding.

Storage range/span lookups take original-numbered addresses. Native pointers
are converted exactly once at their callers. This matters in WASM: its typed
image can reside below 512 KiB, overlapping the numeric low-buffer namespace.
The PR's repeated conversion redirected audio sample writes into game tables
and broke menu selection. The storage boundary regression runs on both x86 and
WASM/Node; browser checks also enter Free Flight through the actual menu.

## Validation scope

The subsequent [regression audit](enhancement-audit.md) fixes mission selection,
postflight state/save handling, missing view callbacks and map address handling.
The [2026-10-29 repair](mission-regression.md) also fixes region/collision
accesses, clearance timing and a scripted-sound pointer. All six complete
missions now pass at both rates, including playable replay and earned saves;
all six 60 Hz flights also pass in release WASM.

Focused native checks exercise both 50 and 60 Hz for 35 seconds of the actual
disk demo, including fog. Repeated world/HUD draws must preserve every live
frontend and image byte, model continuation, input/audio state and clock
requests. The same checks require real blended aircraft poses, one continuous
world pass, exact endpoint output with interpolation off and zero gameplay
heap violations. Separate checks cover signed stall endpoints, planar panel
copy order/overlap/stride, full-deflection analog equality with the original
digital ramps, direct actions, throttle ownership and virtual SDL device
disconnect/reconnect.

Browser checks use the release WASM in an installed Chromium-family browser.
`check_web_profiles.py` checks both launcher modes, their allocations and audio
clocks. `check_web_auto_aspect.py` checks automatic, screen and fixed ratios
through fullscreen, ultrawide and portrait transitions. The flight-stick check
uses read-only stage/context getters to deliver real SDL keys at actual menu
boundaries; old fixed delays no longer describe the reconstructed menus.
Synthetic devices qualify the routing, not physical HOTAS hardware.

`tools/native/lockstep_replay.py` compares the retained original-game recording
in `tests/recordings/demo1.fa18rec` with a native peer. Picture equality and
reported RAM differences are separate results. RAM differences and the longer
original-comparison gaps documented in `LOCKSTEP_RECORDED_DEBUGGING.md` remain
open. No whole-game or complete campaign parity is claimed. Earlier mission,
audio and hardware performance reports apply to their recorded revisions;
Amiga hardware and Linux were not newly qualified in this Windows restoration.

The Windows planar and indexed peers each matched all 1,000 sampled demo
pictures. Every compared step still reported RAM differences. Repeated runs
of the preserved merge baseline also varied; its final RAM sample differed
from the restored binary in message/group scratch containing native addresses.
These results establish sampled picture equality, not complete state parity.

Reproduction commands, from this repository:

```console
python scripts/build_native.py --sdl3-source-dir <SDL3-source>
python scripts/build_native.py --lockstep --sdl3-source-dir <SDL3-source>
python tools/native/lockstep_replay.py tests/recordings/demo1.fa18rec --peer build/native/fa18_native_lockstep.exe --adf local/media/fa18.adf --save-dir build/vanilla-replay --demo --steps 1000
python tools/native/check_web_profiles.py --browser <Chromium-executable> --output build/profile-check
python tools/native/check_web_auto_aspect.py --browser <Chromium-executable> --output build/aspect-check
python tools/native/check_web_flightstick.py --browser <Chromium-executable> --case direct-burner --output build/hotas-check
```

Enable `BUILD_TESTING` in a configured 32-bit native cache and build/select
`fa18_native_panel_copy`, `fa18_native_enhanced_state_50`,
`fa18_native_enhanced_state_60`, `fa18_native_gamepad`,
`fa18_native_sdl_gamepad`, `fa18_native_storage_range` and
`fa18_native_stall_rate` CTests. Test executable
targets have the `_test` suffix; both state rates share one executable.
Run focused checks while iterating; the full suite remains an explicit request.

## Build and storage ownership

The recovered layouts require 32-bit pointers. The Windows build script uses
LLVM clang-cl, Ninja and the Visual Studio x86 SDK, with separate native and
indexed-peer caches. Linux retains its `-m32` build; Emscripten is already
32-bit. Overlapping image views require alias-compatible compiler settings.
Linux-only read-trap diagnostics fail explicitly when requested elsewhere.

The 166 MB polygon snapshot diagnostic is allocated only for lockstep, inside
the 512 MiB capture budget. Ordinary desktop/browser play does not reserve it.
The native `.githooks/pre-push` gate checks actual build bytes without pruning
and rejects unreadable trees. Enable it with `git config --local core.hooksPath
.githooks`. The framework manifest also includes this checkout's build roots
in its configured 4 GiB checks. Compiler/IDE browse caches may be regenerated;
recordings, source, failures and runtime DLLs are retained. Push commits carry
`[skip ci]` and no workflow is dispatched.
