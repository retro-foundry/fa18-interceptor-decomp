# Completed-pilot menu and missile launch audio, 2026-10-30

The selectable-missions return prompt now remains below F6 when all six
availability bytes are nonzero. Missile launches now request the existing
sound-12 voice when the view follows the aircraft firing the weapon.

## Menu

`menu/menu_available.c:queue_available_menu_modes` implements C1017E. F1 is
included in heading selector 0x40; only five optional selectors, 0x4D–0x51,
exist. Reading a sixth word queues the adjacent message-directory offset
0x0424 as a selector. The earlier repair preserved that original table
overrun, which reproduced the reported green fragments at both screen edges
with a fully completed pilot. The queue now stops at the five valid labels,
then appends 0x806E and its terminator. Availability bytes, mission key
handling and saved pilot data retain their existing owners.

Original evidence is retained in the reconstruction project's
`analysis/routines/c1017e_build_selectable_missions_queue.md` and
`analysis/run029_key6_all_conditionals_display_probe.md`. The latter identifies
0x0424 as an out-of-inventory selector produced by the controlled six-byte
probe. Bounding that invalid text request is a deliberate repair of the
original table-boundary behavior.

## Launch voice

`flight/flight_record_actions.c:try_record_action` implements C2377E and the
C2374C selected-fire prefix. C237D8–C237F8 subtract CONTROL_RECORDS from the
source aircraft's original address, compare the resulting record offset to
VIEW_RECORD, and set FIRE_STATE=0xFB with an eight-tick alert countdown.
The native implementation had subtracted the original numeric address from
a relocated host pointer. Consequently the viewed-aircraft comparison failed.
It now uses `CONTROL_ADDR(source) - CONTROL_RECORDS`, consistently with the
other record-action owners.

C12950's existing control-action dispatch then selects C13176 and sound 12.
The original sample, voice program, period, envelope, sound-enable gates and
view ownership are retained. No replacement sound or gameplay event is added.
The launch still consumes its original store and increments the original
AIM-120 or AIM-9 firing counter.

## Focused validation

- All 64 availability masks retain valid selector ordering, bounds, the return
  prompt, callback and unchanged pilot state. Desktop vanilla/enhanced and
  release WASM render the same complete prompt for both an earned pilot and
  the controlled all-six case; saves and browser localStorage stay unchanged.
- Sixteen component launch cases cover both missile types, two source/view
  combinations and empty stores. Four viewed launches produce nonzero
  right-channel PCM; other-aircraft and empty-store cases remain silent.
  Restoring the old pointer comparison fails the launch-state assertion.
- Keyboard-driven mission-two prefixes select each missile type and fire one
  weapon. Each consumes one store, increments its corresponding firing
  counter, and requests the original 13,818-byte launch sample at tick 11001.
  The sample SHA-256 is
  `894561be833fb4e4c03a4461574a87d7d4f5c9a54d6a5cafab8807f4bdfa97a0`.
  Release WASM produces exactly the same 24,000 stereo launch frames and
  firing counters as desktop for each type, using the same input prefix.
  Browser presentation at 10 Hz and desktop at 60 Hz retain identical PCM.
- PCM and hardware-clock scheduling agree for 8,000 blocks each at 44.1/48 kHz.
  The comparison fixture now snapshots the separate global GameImage as well
  as low storage; restoring low storage alone did not restore voice state
  after the typed-image migration. Stream state, ordered requests, timestamps
  and both storage owners are compared.
- The voice-program and normalized diagnostic-image checks pass. A GCC/LTO
  RTG-040 build passes ABI, Fast RAM and arithmetic audits. The AudioWorklet
  device-output check matches its exact WAV samples, reports zero missed/late
  frames, and measures 70.7 ms peak endpoint separation.

The [receipt](menu-and-launch-audio.json) records retained output hashes.
Local screenshots, launch WAVs/traces, input prefixes, the negative check and
build logs are under `build/menu-launch-fixes/`. These are focused menu,
launch and audio-delivery checks, not new full-mission, campaign or physical
Amiga performance qualification. The existing Amiga distribution ZIP and
release tag remain the previously packaged release.
