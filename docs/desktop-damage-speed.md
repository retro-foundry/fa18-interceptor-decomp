# Damaged aircraft speed slew — 2026-10-14

The C23A7E damaged-aircraft branch moves speed +0x6C toward 0x1200 by
0x90 words per original update and copies it to +0x6E. That increment was
unscaled in the 50/60 Hz path. It therefore reached its endpoint about
eight times faster at 60 Hz than the calibrated original model.

The branch now scales its signed constant increment with the existing
integer timestep LUT, then applies the original endpoint clamp. Scaling the
already clamped difference would introduce an exponential tail; that initial
trial was rejected. The inactive adapter retains the exact source step.
There is no new gameplay division, floating point, 64-bit arithmetic, storage
or reference feedback.

`native_damage_speed_test.c` captures the enemy's actual damaged record from
the calibrated source demo. It checks the original inactive step, then checks
seven initial speeds at both 50 and 60 Hz for two seconds each. Mirrored speeds
and one-word offsets exercise both slew directions and the endpoint clamps.
Every fine result equals the independent elapsed-time oracle. The test's wide
arithmetic belongs exclusively to the desktop diagnostic.

The complete records probe reproduces all 2,087 unchanged source RAM updates
and all 2,051 reference boundaries, with zero allocation violations. A freshly
linked desktop executable matches all 17,563 fine observer boundaries and
reports 60 Hz simulation with presentation interpolation. The original pinned
desktop executable also matches its reference. These are native baseline
checks, not a new original-CPU qualification.

The correction leaves every player record unchanged at all 17,563 boundaries
relative to the preceding accepted model. The hit remains at sample 645,
enemy removal at 764 and the return crash at 1632, compared with reference
637, 739 and a safe landing at 1922. Complete gameplay qualification still
fails and its gates remain unchanged. The slew fix corrects a specific
elapsed-time bug; it does not resolve the coupled flight errors.

Artifact hashes and executable checks are in
[desktop-damage-speed.json](desktop-damage-speed.json). Reproduce focused checks:

```powershell
cmake --build build/native-cmake --config Release --target fa18_native_damage_speed_test --parallel 8
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_damage_speed$' --output-on-failure
```
