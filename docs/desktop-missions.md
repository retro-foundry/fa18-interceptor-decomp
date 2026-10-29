# Full desktop mission checks, 2026-10-14

Historical qualification for the binaries recorded below. After PR #6, the
[2026-10-29 repair](mission-regression.md) qualifies all six complete missions
at 50/60 Hz, with playable replay and earned saves. The earlier six-mission seals remain
unchanged.

All six ordinary missions complete at 50 Hz and the default 60 Hz rate with
presentation interpolation enabled. Demo assistance is disabled throughout
these flights. Each route takes off, raises gear, reaches the original objective,
lowers gear, lands, stops, earns and saves its result, returns to the menu, and
cold-loads the next mission. The final mission wraps back to mode three.

The diagnostic pilot emits normal keyboard inputs and observes game state.
It cannot write aircraft positions, velocities, AI, weapon hits, damage,
objectives or result flags. Availability comes from actual earned 78-byte pilot
logs. The new qualification save is obtained by replaying the existing original
enlistment and qualification inputs; no flight state is supplied.

## Completed 60 Hz flights

| Internal mode | Covered objective | Physics steps | Simulation seconds through menu return | Outcome |
| ---: | --- | ---: | ---: | --- |
| 3 | Patrol | 28,770 | 799.867 | Runway landing, result and next mission |
| 4 | Escort | 41,460 | 915.983 | Carrier arrest, result and next mission |
| 5 | Stolen aircraft proximity sequence and combat | 50,833 | 1,072.983 | Carrier arrest, result and next mission |
| 6 | Rescue pod deployment and site contact | 38,160 | 868.383 | Carrier arrest, result and next mission |
| 7 | Cruise missile interception | 37,377 | 836.983 | Carrier arrest, result and next mission |
| 8 | Final patrol aircraft sequence | 74,487 | 1,457.383 | Carrier arrest, sixth result and next-mission wrap |

The six routes cover 271,087 fine physics steps and 5,951.583 seconds of
simulation. These are unpaced desktop tests, rather than measurements of
visible frame performance or real hardware.

The actual executable replays each generated input sequence with the same
complete final 1 MiB game RAM, all 78 saved pilot bytes, physics-step count and
simulation timestamp. All six sealed sequences have then been replayed again
with the same results. Their controls and expected hashes are retained in
[`desktop-missions-60-missile-damping`](../tools/native/fixtures/desktop-missions-60-missile-damping/qualification.json).
Every successful executable run reports zero game heap violations, SDL
allocation failures, queued input and crash resets.

A separate full patrol run uses 16:9 rendering, a 144 Hz presentation clock and
the default demo-correction setting. Its final RAM and save match the ordinary
60 Hz reference exactly: normal missions receive no demo pose corrections,
and the extra presentation frames leave simulation unchanged.

The earlier original-timing native tour reproduced enlistment,
qualification, all six original recorded mission inputs, saves and the final
wrap with its established pilot-log hashes. That historical check covers
unadapted behavior separately from the current finer-rate routes; it is not an
independently executed original Amiga whole-flight comparison.

The [missile damping/turn lookup](missile-retiming.md), missile-speed and
[gun timestep fixes](gun-retiming.md) are qualified
by these fresh complete routes, with full RAM/save agreement and cold progression.
The preceding `desktop-missions-60-missile-slew` version is also preserved. The older
`desktop-missions-60` inputs/hashes remain sealed historical evidence, available
with `--fixtures tools/native/fixtures/desktop-missions-60`. The diagnostic pilot
uses earlier carrier descent in mode five and a descending glide target with
feedforward in the rescue route; it supplies keyboard input only. Failed
approaches remain retained, and no landing or mission gate was changed.

## Completed 50 Hz flights

All six 50 Hz routes also reproduce their complete final RAM, earned save and
cold Next Mission in the actual executable. Patrol, escort, rescue and cruise
interception use fresh adaptive routes. Stolen-aircraft and final-patrol checks
use preserved ordinary cannon inputs independently reverified on the current
build. The fresh automatic pilot fails those two routes; those failed captures
remain under `build/missile-physics/final-missions50`. They are not substituted
with supplied flight states or outcomes. The successful version is sealed in
[`desktop-missions-50-missile-damping`](../tools/native/fixtures/desktop-missions-50-missile-damping/qualification.json).

The final-patrol diagnostic permits a bounded hour-long run so that a late
combat completion has time to return. The successful 60 Hz route completes in
24 minutes. Test-only gun navigation separates world-heading turns from local
sight feedback, estimates projectile intercepts, and preserves ground-attack
clearance. The carrier input uses the actual arrestor geometry and a more
precise final approach. None of this pilot code is linked into the game.

## Bugs exposed by the checks

`graphics_menu_row` could abort on desktop after cold loading a pilot or changing
screens, because it tried to draw the native row before the menu colours were
available. All platforms now wait for that palette, as the browser already did.

Fine updates could advance the camera through context states three and four
between the slower source-stage polls. `C1064C` waited forever for state three,
blocking mission entry. `C10970` had the corresponding state-four wait. Those
two state waits now poll every fine update, while their countdown and mission
clock owners retain their existing cadence. The fix adds no physics arithmetic.

The validation pilot also needed elapsed-time derivative gains, countermeasure
conservation, visits to the original patrol regions, a gun fallback and more
precise carrier approaches. Those changes are confined to test tools and are
not linked into the playable executable.

## Historical additional rate checks

The routes below predate the missile-speed and gun timestep fixes and remain
historical evidence. Current 50/60 Hz qualification is described above. Exact
x7 remains a complete-demo/local-physics diagnostic, not a newly qualified
six-mission rate.

| Mode | 60 Hz | 50 Hz | Exact x7 / 50.409254 Hz |
| ---: | --- | --- | --- |
| 3 | Complete | Complete | Complete |
| 4 | Complete | Carrier arrest not completed | Carrier arrest not completed |
| 5 | Complete | Combat objective not completed | Complete |
| 6 | Complete | Carrier arrest not completed | Complete |
| 7 | Complete | Complete | Complete |
| 8 | Complete | Combat objective not completed | Carrier arrest not completed |

Successful lower-rate routes also reproduce exact final RAM and saved logs in
the actual desktop executable. Failures include missed carrier wires, landing
collisions, incomplete combat and an enemy destruction of the player. Their
compressed telemetry, input sequences and final RAM remain under
`build/desktop-full-missions/qualification` and
`build/desktop-full-missions/qualification-low-rates`.

These historical lower-rate results do not qualify all missions at 50 Hz or x7. They do not
yet distinguish inadequate automatic-pilot inputs from timestep errors in the
failed routes. Those rates retain their existing implementation and require
further investigation. No failure predicate, weapon rule, damage rule or
mission-success gate was relaxed to produce the completed 60 Hz results.

## Repeat the desktop regression

From the native repository root, using a Release executable:

```powershell
python tools/native/check_desktop_mission_regression.py --runner build/native/fa18_native.exe --out build/desktop-full-mission-regression
```

`fa18_native_desktop_full_missions` registers the same check with CTest. It
retains a fresh output directory for each run and fails on any final RAM,
saved-log, simulation-count, menu or next-mission difference. Compressed
controls contain no captured game RAM or original game media.

For further read-only flight-pilot investigations:

```powershell
cmake --build build/native-cmake --config Release --target fa18_native_mission_flight_check_test --parallel 8
python tools/native/check_full_missions.py --runner build/native/fa18_native.exe --out build/desktop-full-missions-new --rates 60 50 x7 --seconds 1800 --verify-playable
```

The diagnostic keeps failures and continues through all requested missions.
It samples all sixteen record cores at events and at least once per second,
caps each telemetry file at 32 MiB, compresses final RAM and traces, and observes
the existing 512 MiB capture and 4 GiB artifact limits. Desktop was the only
runtime tested in this batch. These are repeated individual mission routes,
consistent with the accepted mission criterion; no uninterrupted campaign is
required.

## Practice ENTER crash correction, 2026-10-22

The practice reposition owner C23228 already requested `FA_CLONE_MESSAGE`
and `FA_CLONE_PROJECTION`, but the playable record dispatcher implemented
neither child. ENTER at the ready boundary aborted with
`native record action child unavailable: 5`. The dispatcher now connects
C232B6's C25704 message call and C232FA's C091E0 local-to-world call. The
latter uses the lead record and its inverse orientation after the original
pointer exchange. The existing owner retains the original record copy,
weapon selection, `(9, 1, -97)` offset and coordinate stores.

`fa18_native_practice_reposition_50` and `_60` enter practice through the
normal menu, select only the stream-end readiness latch, and execute eight
ENTER commands each. They check the copied record, full/coarse coordinates,
height, preserved weapon byte and zero gameplay heap violations before the
following physics step. The same test aborts on the preceding dispatcher.

A Chromium check of the existing browser build independently reproduces the
missing-child abort. Rebuilding the browser with this correction completes
the bounded check without an abort or allocation violation. That browser
check also selects the readiness latch; it does not qualify a complete
training flight or an original-emulator replay. No gameplay substitute or
failure suppression was added.

```powershell
cmake --build build/native-cmake --config Release --target fa18_native_practice_reposition_test fa18_native --parallel 8
ctest --test-dir build/native-cmake -C Release --output-on-failure -R '^fa18_native_practice_reposition_'
```

## AF1 landing report investigation, 2026-10-22

The reported terrorist-missile failure after AF1 lands remains **unreproduced**.
No AF1 gameplay or outcome rule was changed. The parent reconstruction's
original instructions at C09EC4-C0A000 confirm that a surviving landed AF1
selects success; an inactive AF1 selects the original failure family.
The missing practice callbacks above are independent of that scheduler.

Fresh 60 Hz checks cover standalone escort, mission-list selection after
patrol, and Next Mission after patrol without reopening the game. The latter
also passes with gun-only combat. These checks start from the ordinarily
earned qualification log and use normal keys throughout. AF1 reaches its
original landed-success state at PAL tick 60,776 in both Next Mission routes,
at height 10.546875 and with its destruction flag clear. Each route then
lands the player on the carrier, earns the second result, saves and returns
to the menu, with zero crash resets or gameplay allocation violations.

The [retained controls and result manifest](../tools/native/fixtures/escort-landing-2026-10-22/qualification.json)
contain the new patrol prefix and complete missile/gun routes. They contain
no game media or captured RAM. Replaying the missile route in both the
playable desktop executable and Chromium reproduces the diagnostic's complete
final 1 MiB RAM and all 78 saved pilot bytes. Chromium uses the normal 500-pixel
wide presentation at 60 Hz simulation and a reduced 10 Hz presentation rate
to bound this headless check; this is not a visible performance measurement.
No new original-emulator flight comparison was performed.

The mission diagnostic accepts `prefix=FRAMES,E9K` to replay an earned route
before selecting the requested mission in the same frontend lifetime. It uses
Next Mission when that selects the requested mode, otherwise the mission list.
Its optional
`gun` argument still selects cannon combat and can accompany the prefix.
For these fixtures, initialize the save directory with `initial_config_hex`
from the manifest and decompress `patrol-prefix.e9k.gz`, then run:

```powershell
build/native-cmake/native/Release/fa18_native_mission_flight_check_test.exe local/media/fa18.adf <save-directory> 60 4 2200 <output-prefix> prefix=40399,<patrol-prefix.e9k>
```

Add `gun` to exercise the second route. Reports and compressed failing
investigations remain in ignored `build/mission-bugs`. A failing input
sequence, the affected pilot log or more precise reproduction steps are
still needed to identify the reported AF1 divergence.

### Both scripted MiGs before AF1 touchdown

The preceding low-progression routes encounter one scripted MiG plus a regional
enemy. A further check earns another patrol result through the normal mission
list, then uses Next Mission to enter escort at progression tier two. This
activates both scripted MiGs, slots eight and ten, without supplying flight
state or changing pilot difficulty. The diagnostic's `target=8 salvo` options
choose the initial target and allow two concurrent player missiles through
ordinary keyboard input. These options belong to the test pilot; no gameplay
rule or playable input handler changes.

Both scripted MiGs are destroyed and become inactive before AF1 touches down:

| Event | PAL tick |
| --- | ---: |
| MiG ten destroyed / inactive | 92,092 / 92,875 |
| MiG eight destroyed / inactive | 96,012 / 96,651 |
| AF1 touchdown, destruction flag clear | 98,801 |
| AF1 success phase | 99,041 |
| Player carrier landing, saved result and menu complete | 122,708 |

The [two-MiG controls and manifest](../tools/native/fixtures/escort-two-migs-2026-10-22/qualification.json)
retain the complete repeat-patrol prefix, successful escort and a separate
hostile-missile failure. Chromium reproduces the successful native run's entire
final 1 MiB RAM and all 78 saved pilot bytes, with zero browser errors or gameplay
allocation violations. It uses the same 60 Hz simulation / 10 Hz presentation
qualification settings described above. To regenerate the adaptive successful
route after decompressing the controls and initializing the same earned log:

```powershell
build/native-cmake/native/Release/fa18_native_mission_flight_check_test.exe local/media/fa18.adf <save-directory> 60 4 3000 <output-prefix> prefix=78672,<repeat-patrol.e9k> target=8 salvo
```

The separate gun-input route does not down either scripted MiG. AF1 lands at
tick 98,781; an actual missile in slot eleven, owned by MiG ten, strikes it at
100,675 and the original failure phase follows. This is an expected combat
failure and does **not** reproduce the reported loss after both MiGs were down.

The original resource messages 0x24/0x25 both describe a terrorist air-to-air
missile; their difference is whether the president was aboard. They do not
identify a separate post-landing terrorist event. Original instructions at
C22F60-C22F78 and C22FC4-C22FDC dispatch an already active paired missile
without requiring its launcher to remain active; C23F4A onwards advances its
own lifetime and guidance. A missile surviving its launcher is therefore a
possible explanation of the report, not a demonstrated reproduction. No new
AF1 defect or missing callback has been established, and no AF1 behavior has
been changed.

## Stall pitch crash correction, 2026-10-22

An old stolen-aircraft input recording reaches a healthy low-speed stall after
two crash/restart cycles under the current briefing timings. At simulation
step 33,823 the source pitch response is -60, pitch is zero, and the original
C2D868-C2D8A4 arithmetic produces the word -25. The fine timestep adapter tried
to treat that word as a canonical Euler target and aborted with
`simulation angle invalid: 00C461EA old=0 target=65511`.

The stall/damage pitch tail now integrates the signed response before applying
the source endpoint clamp. At fine rates it publishes the equivalent full-turn
angle before the next matrix identity correction, and avoids integrating pitch
twice. The inactive adapter retains the original negative word. This is a
correction to the native fine timestep policy, grounded in the original word
arithmetic; it is not a new original-emulator flight comparison.

`fa18_native_stall_pitch` checks the healthy stall and damaged-aircraft callers,
the unscaled -25 source result, equivalent 50/60 Hz pitch, response words and
the upper endpoint. It aborts on the preceding implementation. Chromium now
replays all 53,649 ticks of the formerly aborting recording and returns to the
menu without a runtime error or gameplay allocation violation. That recording
still loses the aircraft three times; it is a crash regression, not a completed
mission qualification.

```powershell
cmake --build build/native-cmake --config Release --target fa18_native_simulation_flight_test --parallel 8
ctest --test-dir build/native-cmake -C Release --output-on-failure -R '^fa18_native_stall_pitch$'
```

The existing `fa18_native_simulation_flight` demo-control check fails at cursor
131,621 in its 60 Hz pass, control field one (2 versus 1). Rebuilding the preceding
runtime reproduces the identical failure. It remains separate from this fix;
the new focused stall check and ordinary browser mission checks establish their
own scope.

## Later-mission browser checks, 2026-10-22

The current browser build completes all four missions after escort, using fresh
ordinary keyboard routes from earned pilot logs. Each check includes takeoff,
the actual objective, player carrier arrest and stop, the earned result, menu
return, localStorage save/reload and cold Next Mission selection. Final patrol
wraps back to patrol as expected.

| Mission | Internal mode | Final PAL tick | Physics steps |
| --- | ---: | ---: | ---: |
| Stolen aircraft | 5 | 56,907 | 58,340 |
| Rescue | 6 | 40,119 | 37,719 |
| Cruise missile interception | 7 | 40,384 | 38,627 |
| Final patrol | 8 | 60,674 | 62,997 |

All four Chromium replays reproduce the diagnostic's entire final 1 MiB RAM
and all 78 pilot bytes, with zero crash resets, pending inputs, browser errors
or gameplay allocation violations. They run at 60 Hz simulation with 10 Hz
headless presentation and a 500-pixel source view. This is repeated individual
mission coverage, not a new uninterrupted-campaign or original-emulator proof.

[Controls and native expectations](../tools/native/fixtures/browser-missions-60-2026-10-22/qualification.json),
[browser results](../tools/native/fixtures/browser-missions-60-2026-10-22/browser-qualification.json)
and the separate [stall crash regression](../tools/native/fixtures/browser-missions-60-2026-10-22/stall-regression.json)
are retained without game media or captured RAM. Older sealed recordings remain
unchanged: their absolute control timings predate the current briefing pacing
and are not current playable mission qualifications. Failed automatic-pilot
attempts and compressed telemetry remain in ignored `build/mission-bugs`.

The final-patrol test pilot now gains 2,000 position units of height before
engaging. Its earlier low departure landed during combat; the revised pilot
completes all four regional aircraft and returns using ordinary keys. This
change is confined to diagnostic input generation. The stall correction above
is the only additional gameplay change from this later-mission investigation.

```powershell
python tools/native/check_web_mission_regression.py --browser <chromium-executable> --output build/web-later-missions-new
```

The checker defaults to these four current fixtures. Use `--directory <site>/fa18
--page index.html` to check the copied deployment, or `--modes 5 6 7` to select a
subset. Cold selection waits for the paced menu and checks mission entry at
tick 7,000; it does not bypass the credits or write mission state.

The practice and stall fixes were pushed to the native repository and deployed
to the static website as commits `76820f0` and `645031a` respectively. The
browser result manifest records the deployed WASM digest. AF1's reported false
failure remains unconfirmed as described above.

### AF1 recheck of the deployed release

After the stall correction, Chromium again completes the retained two-MiG
escort route through tick 122,708 and 97,958 physics steps. The complete final
RAM and pilot save match the preceding qualification exactly, with zero crash
resets, pending inputs, browser errors or gameplay allocation violations. The
live website's WASM matches the tested build. The
[release recheck](../tools/native/fixtures/escort-two-migs-2026-10-22/current-release-recheck.json)
records its digest and scope without changing the sealed earlier results.

Reviewing the separate hostile-loss trace identifies both launches at AF1:
MiG ten launches slot eleven at tick 100,469; MiG eight launches slot nine at
100,594. Both aircraft remain alive. The first missile destroys the already
landed AF1 at 100,675. This establishes the cause of that retained failure,
while the reported loss after both MiGs were down remains unconfirmed.

The remaining investigation is blocked on a failing replay/recording or an
affected pilot log with reproduction steps. Existing coverage starts from
ordinarily earned qualification logs; it does not prove a complete fresh
enlistment, qualification, patrol and escort in one frontend lifetime. No AF1
gameplay change is justified by the current evidence.
