# Validation

[Version guide](docs/STATUS.md) · [Build checksums](docs/current-release.json) · [Build guide](BUILD_STEAM_DECK.md)

## Regular 200

The downloaded Steam Workshop pack matched the verified PC pack byte for byte. The PC player reported a successful playtest. Individual features, every campaign mode and Steam Deck gameplay still need separate confirmation.

| Offline checks | Result |
| --- | --- |
| Package and component checks | 20 passed |
| Native checks | 11 passed on stock and 1 on the alternate engine |
| Simulated input and camera cases | 96 input and 75 camera cases passed |
| HUD layout | Meter centered at 1280 × 720, 1280 × 800, 1920 × 1080 and 3840 × 2160 |

The movement regression test used a 250-tick recording with reconstructed formation headings. The old code covered 28.6 metres, the revised code covered 49.9 metres and the formation pace implied 51.4 metres. These are offline simulation results.

## Gameplay checks

### First-person HUD and movement

1. Enter first person on foot and on horseback. Check the minimap and top-center meter at 1280 × 800 and your usual desktop resolution. Confirm that neither covers the unit cards, orders, crosshair or melee prompts.
2. Walk, turn and give your unit an order. Compare the map with the battlefield. Check how the meter changes as the battle progresses. Cycle K or tap View on Deck. Both displays should disappear with the possession HUD and return together.
3. Walk and sprint in the same direction as your formation on a level stretch. Check for drift over a minute with Follow Me both on and off. Keep moving while nearby allies fight, then repeat in direct contact with an enemy.
4. Exit possession and check the original overhead interface.

### Rifle orders and kneeling

In a Fall of the Samurai land battle, select rifle infantry with Kneel Fire. Try each fire order standing and kneeling, with the ability both on and off. Aim before and after toggling the ability, and change stance while holding aim. Confirm a personal shot costs one round, reloads normally and leaves the unit order unchanged. With Hold Fire, the rest of the unit should stay silent. With Fire on Command, raising or cancelling should leave the unit waiting until a shot is fired.

### Fire at Will

Possess a bowman or rifleman in a line already firing at an enemy in range. Stay near the formation and hold your shot, then shoot once. Watch the other soldiers through your reload. Repeat with Kneel Fire and confirm that the unit still follows Hold Fire and Fire on Command.

### Ranged takeover

Enter an archer while the unit fires and a rifleman while Kneel Fire is active. Hold aim through the remaining reload. Check for a stable pose at rest, one projectile per release and a normal second raise. Repeat mounted, during an order change and after leaving possession. Compare the unit’s ammunition and shooting behavior. Live acceptance is pending.

### What Testing 192 showed

A saved Testing 192 multiplayer battle contained 22,932 shared commands. Both seats sent movement, shots and QTE responses without a break in command sequence. Median movement delivery gaps were 11 and 5 simulation ticks. These include game scheduling and replay numbering. They cannot measure internet ping, establish the visible animation or prove both players saw the same final result.

Testing 192 also entered first in 1,024 of 1,024 controlled wall trials with a closer NPC waiting. Testing 191 entered first in zero of those cases. The fixtures supplied path and terrain data. That saved battle contained no climb request. Live wall traffic still needs testing.

### Regular 200 battle checks

- Compare walking and running alongside an ordered unit on a forested slope. Repeat with Follow Me on and off.
- Compare friendly, visible enemy and camera markers in RTS and possession. Check the larger top-center meter, HUD cycling and return to RTS at 1280×720, 1280×800, 1920×1080 and 3840×2160.

- Check wall entry at the foot, flush against the stones and at the edge of the prompt. Check that nearby soldiers wait and the player stays on the selected section. Confirm the same behavior in a matched multiplayer battle and a saved solo replay.

- Keep the same soldier through a crowded melee and temporary camera interruptions. Check first and third person near walls. Verify the overhead camera returns above the last soldier position on death and manual exit.

Use matching Regular 200 packs, engines, game versions, data, mods and load order. Disable Testing and restart every game. Use a separate campaign save. Check the following on PC and Deck, including both hosting directions where applicable.

| Trial | What to verify |
| --- | --- |
| Co-op | Confirm **MP linked**. Gift a unit, enter and exit as the guest, then re-enter. Return the gift. Check each player can only command their own troops. Hand an army to Commander and take it back after reinforcements arrive. |
| Drop-in | Wait for the assigned army. Enter one soldier, switch units, exit and join a new battle. Check previous orders, prompts and ownership have cleared. |
| Competitive | Compare movement and mounted turns. Test bows and matchlocks and answer both successful and deliberately failed melee prompts. Compare casualties and the result after returning to campaign. Save, reload and fight another battle. |
| Walking | Cross a friendly firing line and melee with Follow Me on and off. Walk, sprint, strafe and back up. Compare visible steps on each screen and in solo play. After aiming or reloading, check that normal walking resumes. |
| Siege | Approach an empty and a crowded entrance. Check player priority, spacing behind an attached soldier and the waiting NPC following. Cancel an approach. Exit possession on top and confirm the formation keeps its orders. |
| Solo replay | Record a fresh land battle. Switch between the soldier’s view and overhead. Compare movement, a shot, a duel, changing soldiers, casualties and the final result with the live battle. |
| Naval exclusion | Start a naval battle. Confirm normal fleet selection and orders. Possession controls must not take over a sailor, open a ship command wheel or attach a camera to a cannon. |

[Build instructions](BUILD_STEAM_DECK.md) · [Troubleshooting](docs/KNOWN_ISSUES.md)

## Revision 188 · Previous candidate

### What made the soldier slide

A formation could request combat readiness again every time a moving soldier returned to a walking stance. The game kept playing the beginning of the transition. The previous checks used an empty transition table. They covered idles and missed this loop.

A second issue could stop the feet after the game selected a walk or run. The animation clock used only the forward component of speed. Straight sideways or backward travel could reduce this value to zero.

Revision 188 lets the possessed infantryman leave the four standing or trained combat-ready transitions after a completed movement step. The character renderer uses the distance travelled across the ground to time the native walk, run or sneak. It changes one temporary speed sample. The actor’s speed, simulation, published render history and skeleton stay under game control.

### What the tests covered

The PC recording from Testing 187 showed two 16-tick gaps near a firing formation and three 9-tick gaps near a melee. The recording contains movement and pose events. It cannot show the player’s screen. The test rig reproduced the same timing with a 17-tick matchlock transition and a 10-tick spear transition.

| Offline check | Result per supported engine |
| --- | --- |
| Repeated readiness with walking, running, formation membership and Follow Me toggled | Testing 187 missed 1,200 of 1,296 moving poses. Revision 188 missed zero. Distances matched. |
| Four readiness transitions, eight directions and three gaits | All 11,520 animation samples advanced at 30 Hz. A separate 60 Hz run passed 23,040 samples. |
| Ownership and action checks | 44 cases plus an unrelated interpolation caller passed. They cover stale identities, impact, aiming, reloading and active clips. |

The native fixture `verify_ready_entry188` runs the game's movement, pose and rendering routines with synthetic world and rig data. The measurement stops at animation graph lookup, before drawing a character. Live visual confirmation on PC and Steam Deck remains open.

### Battle check

1. Use third person to walk and sprint through a friendly matchlock volley and across the edge of a friendly melee. Watch the legs for several seconds in each formation.
2. Keep the camera facing forward. Strafe, back up and move diagonally. Repeat in a forest at sneaking pace, then repeat with Follow Me enabled.
3. Stop moving. The soldier should settle into the normal standing pose. Aim and reload while walking. The original weapon pose can still slide when the game lacks a moving version. Release aim and check the first free step.
4. Let a duel or knockback finish. The next free step should restore movement without interrupting the combat animation.

## Revision 187 · Previous candidate

The in-game test exposed a recurring combat-ready transition that this revision missed. See Revision 188 above.

### Walking through a fight

The game can leave a soldier in a stationary ready, aim or reload stance after a group order. Its moving animation selector has no walk or run for those stances. Once the possessed infantryman actually moves, the mod can release the group's idle and return the soldier to the game's own walk, sneak or run. A separate check catches a lingering idle when the game has already restored the movement stance.

The fix leaves speed, leg positions and the animation clock under the game's control. Your own aim or reload keeps its original pose, including possible foot sliding on a rig without a walking variant. Paired combat, committed attacks and defenses, charges, falls, climbing, mounts and authored combat steps keep their usual control.

### How to check in a battle

1. Use third person on level ground. Walk and then sprint through a friendly firing line as it volleys. Use WASD and Shift on PC or the left stick and L3 on Deck. Watch the feet before, between and beyond the ranks.
2. Cross the edge of a friendly melee while your own soldier stays clear of a duel. Strafe, reverse direction and start and stop several times. Repeat with Follow Me on and off. Check that steps resume without having to leave the group.
3. Try a matchlock. Aim while walking, fire, and walk through a reload. The weapon should stay visible. Lower it and confirm that normal steps resume. Try an attack and a defense to check that the QTEs and their paired animations still finish.
4. Walk into cover with a soldier who can sneak, then sprint back out. Release the movement controls and check that the soldier can stand still.

### Offline evidence

Fresh Ghidra analysis of the owned game identified the motion update at 0x366a10, the stance selector at 0x3e3f50, the idle and movement classifiers at 0x3e4850 and 0x3e44f0, and animation completion at 0x3f0370. The fix uses the existing movement callback. It verifies the current soldier, measured movement, personal action state and animation identity before releasing an inherited static clip. The game still decides whether it can interrupt a clip.

The native fixture **verify_infantry_gait187** uses private actor data, synthetic rigs, real matchlock stance requests, the original animation clock and the game's gait selectors. **verify_melee_presentation137** covers the native motion caller. **verify_personal_pace185** checks travel distance and formation contact. These checks cannot judge the rendered result in a live battle.

## Revision 185 · Previous candidate

### Formation movement

Walk with WASD or the left stick. Hold Shift on PC or click L3 on Deck to sprint. Follow Me gives orders to the formation. Giving or canceling that order should leave your own gait and speed alone.

1. Walk straight past your own formation on open, level ground. Hold sprint, run back between the ranks and continue through a friendly unit. Repeat with both formations moving. Look for the run animation and compare the distance you cover each second.
2. Keep holding sprint and turn Follow Me on, off and on again. Your soldiers may hurry to catch up. Your pace should stay the same as they arrive. Release Shift or toggle L3 off. Check that you settle into a walk.
3. Start and stop inside the group. Turn around, run into a solid obstacle, then turn away. Check for clipping, sliding, a burst of speed or a delayed return to running.
4. Try a tired soldier or a slope. Keep the normal movement penalties. Foot aiming, reloading and crouching still restrict movement. Check an attack and a defense prompt, then leave possession and confirm the formation still accepts orders.

#### What the offline test measures

The test runs the native permission check, intent setter, movement integration and animation speed calculation. It supplies the actors, level ground, local contact forces and other map services. In one case a soldier with a run speed of 4.00 m/s and walk speed of 1.50 m/s ran at 1.56 m/s on 184 because two alignment factors multiplied the target by 0.65 and 0.60. The revised test measures 4.00 m/s with both orders in effect. These are fixture values. The original player battle did not supply movement samples during possession.

A correction from nearby bodies still acts on the current step. Only an exact match between expected and observed travel on the preceding step can carry acceleration into the next one. The game retains collision resolution and all unit-wide movement effects. Full battles with moving friendly troops, actual Steam Deck hardware and controller feel still need playtesting.

## Revision 184 · Previous candidate

## In-game checks for PC and Steam Deck

1. Defend a castle as Samurai Retainers. Walk forward and issue Follow Me with **C** or the top sector of the unit wheel. Check that you keep walking. Sprint, release Shift or toggle L3 off, then repeat the order during a sprint. Your men can run to catch up. Aim and reload with a ranged soldier to check the usual walk restrictions.
2. Wait for a defense prompt. Press LMB or RT, then immediately try RMB or LT. The first press should fail the defense. Reverse the buttons on an attack prompt and expect a blocked attack. Try both buttons together, then a correctly timed single press. Release any button used to select a target before answering.
3. On the campaign map, press Esc before a battle and after returning from possession. Move the mouse over several entries and close the menu. On Deck, repeat with Menu while dragging or holding a modifier and RT. The right pad should move immediately. Release the trigger before clicking again.

These checks still need live play. The original intermittent Esc freeze has not been reproduced in a running campaign.

## Revision 171

**Offline checks passed.** A second read of the test pack on Steam Deck matched the built pack. The original siege and deployment scenarios still need a live playtest. There was no Workshop upload.

| Area | Evidence |
| --- | --- |
| Native code | 160 tests passed across the adapter (101), melee prompts (51) and HUD (8). |
| Wall exits | 36 simulated releases produced zero orders to move the whole formation. Only a full siege can confirm how soldiers subsequently follow the wall paths. |
| Deck input | 19 runs across 14 programs passed with simulated local and streamed input. The separate standalone dispatch suite was excluded. |
| Controller recovery | After a simulated change of input handles, 1,132 of 1,200 samples were usable, including the recovery interval in the total. A separate timing test retained all 60 held inputs. |
| Aim and orders | Three simulated hold-through-reload cycles completed. Interrupted bow input and immediate order retries were also exercised. |
| Packaging | 17 base package checks passed. The final pack and its campaign wrapper passed readback. |
| Python | 45 tests passed and 7 historical tests were skipped. |

### What to check in game

- Enter a siege from campaign. Before starting the battle, check the cursor, selection and camera, including after closing the Steam overlay.
- With a Matchlock Ashigaru on a wall, check the aim animation from idle and movement, then across a reload. Leave possession while aiming and check the formation stays on the wall.
- Interrupt a bow release and retry while still holding aim. Cancel a formation placement and check that the first new **L1** press works.

[Report a problem](docs/KNOWN_ISSUES.md#reporting-a-problem) with the version, device and exact sequence.

## Earlier revisions

[Revision 157](docs/public-release/REVISION157_VALIDATION.json) records earlier controller and wall tests. The [Revision 156 build record](docs/public-release/REVISION156_VALIDATION.json) and the later [Workshop download record](docs/current-release.json) contain the same pack hash.

### Revision 150

The owner confirmed immediate hover possession
during melee on PC. The [Revision 150 validation record](docs/public-release/REVISION150_VALIDATION.json)
records the offline build and fixture checks and the separate PC staging result.

<details>
<summary><strong>Validation records for v0.38 and earlier</strong></summary>

## Historical v0.38 Workshop validation

The v0.38 PC and Steam Deck source tag contains Revision 142. The Steam
Workshop upload and downloaded pack were verified by SHA-256. The
[Revision 142 validation record](docs/public-release/V0_38_VALIDATION.json)
distinguishes offline package and control checks from gameplay reports on
earlier revisions. The new Deck R3 binding and non-English gameplay still
need live testing.

### Historical v0.37 validation

The maintained PC and Steam Deck source is v0.37, Revision 126. The owner
confirmed the Custom Battle setup tooltip fix on PC after staging.
[Revision 126 validation](docs/public-release/V0_37_VALIDATION.json) separates
that report from the offline checks. Steam Deck hardware testing is pending.

### Historical v0.36 validation

The maintained PC and Steam Deck source is v0.36, Revision 125.
[Revision 125 validation](docs/public-release/V0_36_VALIDATION.json) records the
offline build and package checks, deployment hashes, and the earlier Revision 124
custom-weapon playtest separately. The final Revision 125 accuracy changes still
await a gameplay test.

### Historical v0.34 validation

The maintained combined PC/Steam Deck source is v0.34 revision39. Its fresh
full build passed 100 adapter, 51 QTE and 8 HUD executables, original-engine
candidate/reservation and renderer-coexistence tests, startup, resource, Lua,
campaign, package-reader and exact PC/Deck rollback checks.

Revision39 is installed and hash-verified on both devices. The owner reported
“success”; this is separate from the uncompleted formal revision39 running
hash/hook gate and does not establish all-feature or long-session stability.
See [current evidence](docs/public-release/V0_34_MELEE39_VALIDATION.json),
[release notes](docs/releases/v0.34.md) and [current identity](docs/current-release.json).
No Workshop upload or binary release is part of the source publication.

### Historical v0.33 validation

**v0.33 packages the exact Test173 build and its matching source.** No native
gameplay code was rebuilt for publication. Test173 removes F12's disable,
release and camera-yield paths from the accepted Test172 implementation.

The retained Test173 build passed 100 adapter, 50 QTE and 8 HUD executables,
resource extraction/format/render checks, and 16 Workshop build/package checks.
These include all 37 stock Lua callbacks, menu failure recovery, resource and
receipt lifetimes, UI-mod coexistence, actual compiled QTE startup and 48 shared
engine-contract controls. Eight isolated update/rollback checks passed.

Stock, reviewed Bugfix and controlled compatible engine edits passed offline
checks; critical engine edits and occupied hooks were refused. Test172 also
passed fresh-resource comparisons and isolated Loader source-patch checks.
See [engine details](docs/public-release/WORKSHOP172.md), the
[Test173 record](docs/public-release/TEST173_VALIDATION.json) and the
[release record](docs/public-release/V0_33_VALIDATION.json).

The owner reported Test172 worked in game. Its formal loaded-hash/hook gate
was not completed, and the report does not establish exhaustive feature or
long-term stability coverage. **Test173 has no live acceptance yet.** Offline
font fixtures are not real foreign-language installations; engine checks are
not universal DLL/mod compatibility or a security assessment of another mod.

Steam's Test172 upload and exact subscribed download were verified separately.
No Steam upload, game launch, game/settings change, recording or debugger start
is part of this GitHub release. Live checks require fresh readiness and exact
loaded identities/hooks. Old Test165/166 gates and versioned installer records
apply only to those historical builds.

Release checks cover Python tests, generated metadata, the exact Git source,
source/pack asset exclusions, archive closure and downloaded release hashes.
They do not establish all unit/map/driver cases, race freedom, leak freedom,
physical display latency or absence of crashes. Charging/climbing, clipping and
Ultra multi-army slowdown remain open.

</details>
