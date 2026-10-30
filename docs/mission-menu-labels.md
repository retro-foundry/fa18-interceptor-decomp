# Selectable mission labels, 2026-10-29

The selectable-missions screen now draws F2–F6 alongside F1 for an earned,
fully unlocked pilot. This repairs the typed reconstruction's table
representation; mission availability, function-key handling and saves retain
their existing behavior.

The original C1017E queue builder reads five word selectors at C3ED00:
`004D 004E 004F 0050 0051`. F1 is already part of heading selector `0040`.
The typed source still declared the five optional words as ten big-endian
bytes, then read them through a native word pointer. On little-endian desktop
and WASM this queued `4D00 4E00 4F00 5000 5100`, so the sequencer did not find
the optional labels. This reproduced the reported F1-only screen with the
existing earned-pilot fixture.

The table is now five native `uint16_t` values at the same offsets and size.
The diagnostic leaf map includes those words, preserving the original byte
order in normalized dumps. The producer advances its selector index only for
enabled condition bytes, as the original does. The 2026-10-30 follow-up bounds
the queue at its five optional labels. If all six tested bytes are nonzero,
the original's sixth read is the adjacent C3ED0A directory word `0424`, which
is not a valid message selector. Previously preserving that read produced
stray green text at the screen edges and displaced the return prompt for a
fully completed pilot. F1 already belongs to the heading, so no sixth optional
label is needed. The [follow-up checks](menu-and-launch-audio.md) cover this
completed-pilot case without modifying its unlocks or save.

Focused validation:

- The new `fa18_native_menu_available` check covers all 64 availability masks,
  queue ordering, clear/callback ownership, terminator, bounds and unchanged
  pilot bytes.
- `fa18_native_diagnostic_image` verifies the original twelve bytes covering
  the optional selectors and adjacent directory word.
- Four desktop menu renders cover vanilla/enhanced with the retained
  `final-mission-earned-pilot.json` and `new-pilot-tour-result.json` saves.
  Each draws all six mission rows; all six function keys still select modes
  3–8. The saved pilot files remain byte-for-byte unchanged.
- The release WASM renders both retained pilots in Chromium. Its complete
  menu PPMs match the enhanced desktop output; the pilot file and browser
  localStorage remain unchanged, with no browser errors.
- The shared table also passes a focused GCC/LTO RTG-040 Amiga build and its
  ABI, Fast-Hunk and arithmetic audits.

The [receipt](mission-menu-labels.json) records the browser build and pixel
hashes. Local before/after images, replay inputs and logs are retained in
`build/mission-menu-labels/`. This is menu/selection validation, not a new
full-flight or uninterrupted-campaign qualification.
