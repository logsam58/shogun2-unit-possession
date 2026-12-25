# Changelog

[Player guide](README.md) · [Version guide](docs/STATUS.md) · [Validation](VALIDATION.md)

## Regular 200 · Multiplayer update · December 24, 2026

### Campaign multiplayer

- Possess soldiers independently in land battles. Try co-op, competitive campaigns and drop-in battles.
- In co-op, wait for a gifted unit to transfer, then select a soldier in it.
- Use ranged weapons and respond to melee prompts while playing together.

Multiplayer is experimental. Both players need matching game versions, mods and load order. [Multiplayer setup](README.md#land-multiplayer)

### Quality of life

- See friendly units, visible enemies and the camera marker on the possession minimap. The larger battle meter sits at the top center.
- Keep pace with your unit while walking and running over uneven ground.
- Start a climb at the nearby wall entrance you face, even when troops are waiting.
- Pick an individual soldier from overhead or let the game choose when you have no clear target.
- Check the updated PC and Steam Deck control hints in battle.

[Report bugs or regressions on Steam](https://steamcommunity.com/workshop/filedetails/discussion/3825625050/564798191048897978/)

## Development history

The entries below describe intermediate builds. Use the current Workshop version for multiplayer.

## Regular 199 · Previous candidate

- Added an upper-left minimap and Shogun’s balance-of-power bar at the top center to the first-person HUD. Both follow the existing HUD controls.
- Updated the Commander prompt and the PC and Deck order legends.
- Adjusted walking and running to match small differences in the pace of a moving formation. Follow Me orders are unchanged.
- Limited combat steps to personal contact so a nearby fight alone does not take over walking.

## Regular 198 · Previous candidate

- Start a climb at the nearby entrance you face. Waiting soldiers follow once there is space. Live verification is pending.

## Regular 197 · Previous candidate

- Keep the same soldier when the camera temporarily loses its target. Check obstacles between the soldier and the camera and return overhead near the last known position on death or exit. Live testing is pending.

## Regular 196 · Previous candidate

- Keep a possessed soldier’s reload from delaying the rest of the firing line. Live battle verification remains open.

## Regular 195 · Previous candidate

- Keep the unit’s volley from repeatedly changing a possessed soldier’s ranged stance. Recover from a turn or idle occupying the end of a shot or reload.
- Live battle verification remains open.

## Regular 194 · Previous candidate · 2026-12-24

- Raise and fire a rifle while the unit holds fire or waits for your command. The other soldiers keep their orders. Fire on Command opens a volley when your shot leaves the weapon.
- Kneel or stand independently of the unit’s Kneel Fire stance on supported infantry. Hold Ctrl on PC or toggle B on Deck. A shot in progress and its reload keep their animation.
- Use matching 194 packs for multiplayer. [Live checks](VALIDATION.md) remain open.

## Regular 193 · Previous candidate · 2026-12-24

- Bring land multiplayer from Testing 192 to the regular line. Use the exact same Regular 193 pack on both clients. Disable Testing before launch. [Joining a battle](README.md#land-multiplayer)
- Possess soldiers in units you control, including gifted units after transfer. Check **MP linked** in the orders panel. Shogun still schedules shared orders, so input can feel delayed.
- Watch new single-player land replays through the recorded soldier’s eyes. Switch back overhead at any point.
- Take the next free turn at a castle wall ahead of waiting soldiers. Anyone already on the wall continues to climb. A second tap cancels the pending approach.
- Keep naval possession on Testing. Naval battles use normal Shogun controls in Regular 193.

[Open issues](docs/KNOWN_ISSUES.md) include intermittent stuck walking poses, multiplayer timing and large-battle performance. [Live checks](VALIDATION.md) remain open. The verified regular Workshop download remains 156.

## Revision 188 · Previous candidate · 2026-12-23

- Keep walking, running or sneaking when troops around you repeatedly ready their weapons.
- Time the native stride to movement across the ground, including strafing, diagonals and backing up.
- Keep the original personal aim, reload, paired combat and impact animations. [Test results](VALIDATION.md)

## Revision 187 · Previous candidate · 2026-12-22

- Walk, sneak or sprint through friendly troops while they fight or fire. Your soldier can leave a stationary combat pose even after its clip has ended.
- Keep your own aiming and reloading animations while moving. Feet can still slide during these actions on a rig without a moving version.
- Retains the movement speeds from regular 185, Follow Me, paired fights and attack and defense QTEs. [Movement checks](VALIDATION.md)

## Revision 185 · Local candidate · 2026-12-22

- Your possessed soldier now walks and runs at their own native pace, including within the ranks and while using Follow Me.
- A local contact can slow the current step. It no longer drains acceleration repeatedly on an otherwise clear path. Terrain, unit effects, fatigue, weapon restrictions and physical collisions remain in effect.

## Revision 184 · Local candidate · 2026-12-22

- **Your pace stays yours.** Follow Me lets the formation run to catch up. Keep walking with WASD or the left stick, hold Shift to sprint on PC, or click L3 to toggle sprint on Deck.
- **The first new QTE press counts.** A wrong button or both buttons together fail the prompt. A button held before the prompt opens needs to be released and pressed again.
- **Campaign menus.** The mod checks for a live battle camera before hiding or centering the cursor. Opening or closing a campaign panel cancels a Deck drag and lets the right pad move while you release the trigger.

## Revision 180 — local candidate, 2026-12-14

- Restore automatic attack prompts in ordinary melee. Press RT or left click on green. An opening tap to request a specific opponent is optional.
- Keep defense prompts, committed charges, routing and both soldier selection modes from Revision 179.

## Revision 179 — local candidate, 2026-12-14

- Restore random possession from the selected unit when the cursor is hidden or has no eligible soldier under it. A direct hit still picks that exact soldier at any zoom.

## Revision 178 — local candidate, 2026-12-14

- Possess only the soldier under the cursor at any zoom on PC and Deck. A miss leaves you in overhead view.
- Keep Commander available when one or more units are still leaving an AI assignment after possession. Recheck control every update and keep unrelated formations under their existing orders.
- Allow recall during a roster change. Skip units still under outside control and restore Commander when a temporary restriction clears.
- Remember a Deck L1 release while the AI is returning a possessed formation so the next order still works.

## Revision 177 — local candidate, 2026-12-14

- Keep a held trigger or deployment selection through a brief delay between Steam Input and the game. Late clicks are discarded. A sustained interruption still cancels the gesture.
- Keep existing Commander assignments during a later wave's arrival orders. Drop outdated requests and honor manual recalls during the interruption.
- Preserve a pending shot when a crouch-walk ends while aiming.
- Reserve a straight sprint hold for charging. A short tap still targets the opponent under the dot when the button went down.
- Correct the Deck sprint hint and restore the bow release instruction.

## Revisions 172–176 — local gameplay changes

- Center the dot on an enemy and tap attack to select them. Attack and defense both use the timing meter in the regular build. Hold attack for half a second while stationary away from enemies to cheer.
- Walk while aiming or reloading. Where supported, move while crouched to sneak. The native aim or reload pose is kept when no matching walking animation exists.
- Let a Matchlock soldier recover from a stuck idle when nearby members of the unit are fighting. An active personal melee exchange still takes priority.
- Open Commander while reinforcing an allied clan. Delegate your own troops and check the Mixed indicator when command is split.

## Revision 171 — 2026-12-12

Changes on `main` since Revision 157. The [last verified Workshop download](docs/STATUS.md) remains Revision 156.

### Possession and orders

- Ending possession on a wall lets the individual soldier return to their place without sending a move order to the entire unit.
- On-foot aim now suspends inherited sprinting and checks the soldier’s standing or kneeling pose before firing. Releasing aim cancels a pending shot.
- An interrupted bow release no longer blocks the next draw. Canceling formation placement on Deck leaves the next L1 press available.
- Updated the HUD, unit cards, localization and ability handling.

### Steam Deck

- Keep one Steam Input reader as campaign gives way to troop deployment. Wait for the battle layout to become active and recover when Steam replaces its input handles.
- Prevent a timing race from dropping held inputs during a handoff between threads.

[Offline tests and Deck staging](docs/public-release/REVISION171_VALIDATION.json) passed. Live gameplay confirmation is pending.

## Revision 157 — 2026-12-05

- Recover local Steam Deck controls after temporary Steam Input startup or binding failures at battle entry.
- Preserve castle-wall assignments when exiting possession, including when the soldier is away from their formation.

Offline checks passed. A live Deck test is pending. [Revision 157 validation](docs/public-release/REVISION157_VALIDATION.json).

## Revision 156 — 2026-11-18

- Added Steam Remote Play support. Streaming from a Windows PC to a Deck uses the Deck controls, HUD and prompts with a 1280 × 800 render size.
- Improved how quickly the controller responds when entering battles and how reliably it returns to campaign during the same stream.
- Smoothed campaign map navigation on Deck and adjusted cursor rendering in streamed menus and campaign.
- Fixed units abandoning castle walls when possession ends. The soldier rejoins the formation and the unit follows new player orders.

[Revision 156 validation](docs/public-release/REVISION156_VALIDATION.json).

## Revision 150 — 2026-11-16

- Hover over a soldier at any zoom level to possess them, even mid-fight.
- Sprint toward an enemy and hold attack to charge alongside your unit.
- Tap attack while idle to cheer. Sprint to cancel.
- Improved walking and turning, restored sneaking in forests, and hid the movement arrows during Follow Me.

[Revision 150 validation](docs/public-release/REVISION150_VALIDATION.json).

## v0.38 — 2026-11-15

- Fixed startup with the original Last Alliance 0.5.2 pack set. Case-only duplicate texture paths no longer stop the scan. Improved modded portrait lookup and fallback.
- Fixed recovery from a stale campaign handoff on Steam Deck. Improved startup when the game is installed in a language other than English. Non-English gameplay feedback is welcome.
- Moved the keyboard Commander wheel to Right Alt. Key 3 pauses and resumes, and key 4 toggles slow motion and normal speed.
- Added Deck formation-preserving drag and group frontage adjustment. R4 cycles slow motion, pause and normal speed during possession.
- Added a middle-mouse icon for the arrow camera on PC and a contextual R3 hold on Deck.

[Release notes and validation](docs/releases/v0.38.md).

## v0.37 — 2026-11-09

- Restored the original tooltips on the Custom Battle army setup screen.
  The owner confirmed the fix on PC.

[Release notes and validation](docs/releases/v0.37.md).

## v0.36 — 2026-11-09

- Added the experimental AI Commander wheel for the army, assigned groups and the possessed unit. The wheel hands orders to Shogun 2's battlefield AI.
- Revised the possession HUD, command wheel and unit portraits. The wheel redraws more smoothly, and its arrowhead follows the selected direction.
- Added an arrow-follow camera and a bow draw meter. Bows, firearms, rockets and hand mortars have distinct sights. Revision 125 tightens ranged spread at the low-accuracy end.
- Improved aiming and firing with modded units by reading their loaded weapon data. The owner confirmed aiming and firing with Bo-Hiya launchers and Korean Pirates in Revision 124.
- Improved melee timing, charging, mounted movement and returning a released soldier to formation. Updated the Steam Deck controls guide, campaign cursor, tooltips and formation controls.

[Release notes and validation](docs/releases/v0.36.md).

## v0.34 follow-up — 2026-11-03

- Fixed a QTE candidate-cleanup leak that could leave soldiers marked busy and unable to enter further melee, becoming especially visible among late-battle survivors.
- Scoped extra QTE reservations to the current possession so returning to RTS no longer preserves that suppression.
- Corrected Deck UI compatibility with Faster Load Times / Shogun2 Loader 0.5.2 while retaining the native UI checks; the external loader is not included or required.

Revision39 passed a full build and the owner reported success after installation.
This updates GitHub source only; no new binary release or Workshop upload.
[Validation](docs/public-release/V0_34_MELEE39_VALIDATION.json).

## v0.34 - 2026-11-02

Changes since public v0.33. Public main now contains the combined implementation;
this source push does not upload Steam or create a binary release.

### Steam Deck integration + possession improvements
One Unit Possession mod for PC and Steam Deck. The mod now detects your device and loads the appropriate controls and UI. Existing subscribers use this same Workshop item.

### Steam Deck
- Fixed the clipped Start Game footer in Steam Deck campaign setup by fitting the native campaign screen as well as its outer canvas. Owner accepted the correction.
- Separate, automatic control schemes for menus, campaign, Battle RTS and possession, labelled in Steam as “Unit Possession Layout.”
- Thumbstick camera controls, smooth campaign and battle zoom, faster campaign panning with L3, and a visible right-trackpad cursor in campaign menus.
- Y enters/leaves possession. Hold L3 to run; hold R3 to switch first/third person. RT selects in menus, campaign and battles.
- Hold View for an in-game controls guide, with labelled Deck buttons and pages. Compact hints replace the large permanent legend.
- A four-section R1 command wheel for Follow Me, Stop, Hold Here and Fire Orders, using local Shogun artwork and your unit’s clan mon.
- Larger Deck HUD, melee prompts and map UI. Large campaign windows fit to the screen, although some still use smaller text.
- Battle selection improvements: steadier clicks, L3/L5 add/remove selection, L4 range selection/queued orders, hold D-pad to assign groups, double RT to focus a unit, and L4 + R4 to select all.
- Battle A shows formations/ranges, X toggles run/walk, and LB/RB smoothly zoom in/out. Right-trackpad click is disabled.
- Campaign shortcuts for Arts, Finances, Diplomacy and Clan Management; held Y ends the turn. Campaign controls recover after returning from battle. The redundant news panel is removed on Deck.
- Moving the cursor to the screen edges no longer moves or rotates the map on Deck.


### Possession, camera and combat
- PC K and Deck View now share the same HUD cycle: hide RTS HUD, hide both HUDs, restore both. Melee timing prompts stay available.
- Reworked personal infantry/cavalry charging and native contact animations. PC: hold W + Shift + LMB. Deck: push forward with L3 + RT held. Use melee mode and do not hold aim/ready.
- Wall climbing can be requested by your soldier without first ordering the whole unit up the wall. Stalled approaches cancel instead of trapping you; the unsupported “Climb Down Wall” entry/prompt is removed.
- Smoother right-stick looking in first and third person, including aiming, plus steadier forward movement.
- Third-person framing moves the soldier away from the aiming marker and adjusts with camera distance and scrolling.
- Fixed reproduced infantry and cavalry movement-animation cases where the soldier or horse slid while appearing idle.
- Corrected possession unit-card proportions and reduced weapon/fire-order display flicker.
- Additional enemy-targeting work is included, but the latest test still left a lone possessed soldier ignored. This issue remains unresolved.


**Still known:** intermittent wall-climb/charge failures, small text in some Deck campaign panels, occasional controller failures during campaign-to-battle transitions, visual bugs, crashes and severe slowdown in very large battles. Naval possession and multiplayer are not supported.

[Build and validation](docs/releases/v0.34.md) · [Steam copy](docs/workshop/README.md)


## v0.33 - 2026-10-28

- Support the reviewed Bugfix engine and compatible engine edits through shared native checks; conflicting code or hooks still refuse safely.
- Keep the HUD visible for custom units without stock artwork.
- Read supported older PFH2/PFH3 packs and improve enabled UI-mod handling.
- Allow compatible localized fonts and make the English friendly-fire voice optional.
- Restore stock menu callbacks after an early startup failure and show a bounded startup error.
- Remove F12 as a mod-disable/possession-release key. F10 and Escape still return to RTS.

Packages the exact Test173 build; no new gameplay rebuild or Steam upload.
Test172 was accepted in game. Test173 has offline checks, with live acceptance
still pending. No installer downloads. [Release notes](docs/releases/v0.33.md).

## v0.32 - 2026-10-24

- Move the player release to Steam Workshop with automatic owned-game resource preparation.
- Start in third person, with P to switch views; remove the installer and startup chooser from the current player route.
- Disable routine gameplay/input/QTE/startup disk logs and remove live receipts on process exit.
- Share compatible resource caches with verified copy fallback and preserve unknown files.
- Retain the accepted gameplay, HUD, unit controls, abilities, cropped voice and Miles audio guard.

Uses the exact accepted Test166 Workshop pack. Charging, climbing, crashes,
clipping and Ultra crowd slowdowns remain open. [Release notes](docs/releases/v0.32.md).

## v0.28 - 2026-10-21

- Add third person with P, camera distance on the wheel, and middle-mouse orbit while moving.
- Pick a specific soldier under the mouse cursor at closest RTS zoom, including Generals, officers, flag bearers and musicians with their own equipment.
- Improve native wall approach/climbing and whole-unit mount/dismount with M.
- Keep third-person camera position through melee encounters and death; limit first-person combat look around the animated face.
- Keep possession through broken/shattered morale until death and carry K Hide UI across RTS/possession.
- Retain unit orders, formation firing, abilities, bow strength, charges and performance/audio guards.

Crashes remain under investigation. [Player notes](docs/releases/v0.28.md) - [Technical details](docs/releases/v0.28-technical.md).

## v0.27 - 2026-10-21

- Complete the charging checkpoint with the user-accepted Test149 gameplay.
- Start a personal native charge with W+Shift, retaining the game's target approach, paired attacks and defensive outcomes.
- Fix native charge alignment and stop ordinary melee prompts from taking over that contact.
- Carry K Hide UI between RTS and first person while keeping melee prompts visible.
- Preserve v0.26 unit abilities, bow strength, native audio and all existing unit controls.

[Player notes](docs/releases/v0.27.md) - [Technical details](docs/releases/v0.27-technical.md).

## v0.26 - 2026-10-20

- Add whole-unit T/G abilities, friendly-target Inspire and variable bow strength.
- Restore native bow audio and retain the melee aiming dot, dismount continuity and Hold Here corrections.

[Player notes](docs/releases/v0.26.md).

## v0.25 - 2026-10-20

- Join native infantry and cavalry charges while possessed.
- Let native charge contact and horse jumps take priority over the ordinary melee prompt.
- Keep the accepted HUD, unit orders, independent formation firing, native melee toggle and Rapid Advance behavior.

Charging is improved but still buggy; the player accepted it with that caveat. First-person weapon clipping, Ultra crowd slowdowns and other crashes remain open. [Player notes](docs/releases/v0.25.md) - [Technical details](docs/releases/v0.25-technical.md).

## v0.24 - 2026-10-20

- Match Rapid Advance sprinting to the unit's boosted pace while keeping walking available.
- Target enemy units through friendly troops more reliably.
- Toggle the whole unit's native melee mode with **1**, using the game's own mode indicator. **2** no longer switches weapons.
- Keep the accepted melee combat presentation and restore ordinary movement animations.
- Correct one captured crash in a detached soldier's native advance task.
- Preserve independent formation firing, unit orders, HUD and QTE behavior.

The player accepted this checkpoint after a verified in-battle test. First-person weapon/arm poses and clipping still need work. Other crashes and Ultra crowd slowdowns remain unresolved. [Player notes](docs/releases/v0.24.md) - [Technical details](docs/releases/v0.24-technical.md).

## v0.23 â€” 2026-10-19

- Let the rest of your unit form up and fire while your possessed soldier moves independently. Leaving possession restores normal squad control.
- Face the soldier's direction on entry and carry walking/running movement into possession.
- Follow the opening combat animation before allowing limited head-look during melee prompts.
- Stop repeated Follow Me voice acknowledgements as the unit moves and catches up.
- Retain the HUD, QTE, weapon behavior and crowd optimizations.

The player accepted Test130 gameplay and reported a crash in the same session. Its cause remains unresolved. [Player notes](docs/releases/v0.23.md) Â· [Technical notes](docs/releases/v0.23-technical.md).

## v0.22 â€” 2026-10-19

- Keep the latest crowd-performance improvements, cleaner HUD and friendly-fire callout.
- Skip more work for unrelated melee encounters while preserving full checks for the player's combat.
- Guard a reproduced zero-sample audio fault. Other crash causes remain under investigation.
- Preserve the player-confirmed smooth Large-unit, one-army-per-side, maximum-graphics DX11 configuration. Ultra units with heavy army presence can still cause severe slowdown.

See [release notes](docs/releases/v0.22.md) for controls and installation, and [technical notes](docs/releases/v0.22-technical.md) for implementation and evidence.

## v0.21 - 19 October 2026

- Improved first-person performance in large infantry and cavalry fights by reducing repeated checks for unrelated soldiers.
- Keeps the updated HUD, melee prompts, unit controls and cropped "SHAMEFUL DISPLAY!" friendly-fire callout.
- Packages the exact Test122 gameplay selected after a successful playtest. That session ended in a crash; crash safety remains unresolved.
- Updated installer with verified upgrades and interrupted-install rollback from v0.20 and Test122.

[Release notes](docs/releases/v0.21.md) Â· [Technical details](docs/releases/v0.21-technical.md).

## v0.20 - 18 October 2026

- Cleaner HUD, with commands down the right side and less clutter around the weapon information.
- Smaller top-centre melee meter and larger mouse-button prompts.
- Tighter QTE click handling and fewer repeated checks in crowded melee. The occasional severe battle slowdown is still being investigated.
- Cropped original SHAMEFUL DISPLAY callout when you shoot an ally.
- Updated installer, with the existing possession, weapons, unit orders, cavalry and siege features.

Crashes, mounted-bow visuals and some clipping remain open problems. [Player release notes](docs/releases/v0.20.md) Â· [Technical notes and test details](docs/releases/v0.20-technical.md).

## v0.19 - 18 October 2026

Promotes the exact accepted Test109 gameplay with the existing possession, combat, command and siege systems.

- Less cluttered native-style HUD: unchanged bottom-left soldier card, vertical right-edge Q/E/Z/C/R legend and relevant-only bottom-centre context.
- Compact top-centre QTE with a larger mouse-button cue, retained INTERRUPTED feedback and unchanged accepted timing/input authority.
- Original cropped SHAMEFUL DISPLAY callout for verified direct personal projectile hits on allies; the routing lead-in is excluded. Playback runs asynchronously in the HUD process.
- Exact gameplay binaries/source retained. Fresh release loader and full installer fixtures cover Test109 and published-v0.18 upgrades, seven interrupted rollbacks each and repeat-install retention.

The player accepted Test109 without sending READY; automatic recording verifies the build and capture retrospectively. That session crashed with blood disabled through a distinct invalid DirectSound virtual call. Originating corruption, possible mod involvement and the relationship to earlier effects/Miles crashes remain unresolved. No crash fix is included. [Release notes](docs/releases/v0.19.md) and [validation](docs/releases/v0.19-validation.json).

## v0.18 - 18 October 2026

Promotes the accepted Test107 gameplay with the full v0.17 possession and unit-control feature set.

- Existing HUD, QTE and death artwork now has native DirectX9/11 presentation, retaining the Windows fallback and 1080p layouts. HUD visibility was accepted in1920Ã—1080 fullscreen DirectX11 play.
- Current proven simulation-clock anchors keep the QTE marker moving between combat callbacks. Pause, native authority, response deadlines and submitted-image click judgement are preserved.
- A shared owned-infantry animation reset correction and consistent current aim identity address reproduced personal firing lifecycle failures while retaining independent unit firing.
- Exact accepted gameplay binaries/source are retained. Fresh release loader/installer checks include exact Test107 and published-v0.17 upgrades, interruption rollback and repeat-install backup retention.

The user reported Test107 "worked great" after verified loaded hashes and actual recording. Full roster/device/death-overlay coverage, hardware latency and the effects crash remain open. [Release notes](docs/releases/v0.18.md) and [validation](docs/releases/v0.18-validation.json).

## v0.17 - 17 October 2026

Promotes the accepted Test104 gameplay into a versioned release package.

- Native Q/E/Z/C/R unit commands, contextual walk/run/charge orders and stock formation dragging.
- Follow Me catches up at a run, then matches walking/running pace without stationary mouse-look restarting orders; Z captures one position/facing for walk or double-tap run.
- Improved owned first-person near clipping and eye-relative infantry weapon/arm look, with preserved native pose caches and exact restoration.
- Current native Q targeting excludes the possessed formation from the aim ray. Manual movement stays locked through knockdown and the complete get-up animation.
- FPS roster overrides stay inside camera work, protecting ordinary native unit consumers; exact current holder lookup and a guarded UI followed-actor write reduce reproduced possession-drop paths.
- Horizontal and vertical head-look continue through QTE and native kill-animation handoff.
- The exact accepted adapter, HUD and QTE binaries are retained. Release metadata is 0.17; loader/installer integrity and exact Test104 upgrade/rollback checks are freshly run.

The user accepted Test104 after verified loaded hashes and automatic crash/input/memory/hardware capture. This does not certify all maps/units or fix the unresolved effects crash and mounted-bow presentation. [Release notes](docs/releases/v0.17.md) and [validation](docs/releases/v0.17-validation.json). The GitHub release includes the installer, Windows package, source archive and checksums.

## v0.16 - unpublished development series, 17 October 2026

- Q remaps native contextual move/attack: single-tap walk, double-tap run/charge, and hold/drag native formation placement with first-person aim active.
- E stops; Z captures Hold Here with guard, single-tap walk or double-tap run; C follows beside/around the player and runs to catch up before matching the player's native pace.
- R cycles Hold Fire, Fire at Will and Fire on Command after an actual successful personal shot. Independent native AI/firing remains in charge outside that policy.
- Stationary mouse-look no longer restarts follow goals. Near clipping and infantry arm/weapon look use the owned first-person camera/current eye, with exact restoration and preserved native head/shoulder caches.
- Native unit pathfinding, formation geometry, run eligibility, fatigue, equipment, accuracy, QTE, RTS return and siege foundations are retained.

Historical development builds Test102 through Test104; superseded by v0.17. Test104 received user playtest acceptance before promotion. [Release notes](docs/releases/v0.16.md).

## v0.15 - 17 October 2026

First packaged GitHub release of Shogun 2 First-Person Possession. This release brings the complete native possession experience together:

- First-person control of a selected living soldier, native movement/running/fatigue and animated camera/death behavior.
- Personal bow, firearm and recognized projectile handling, native ammunition/reload, melee/ranged equipment selection and supported crouched firing.
- Native effective-accuracy muzzle cone, dynamic firearm spread reticles and descending non-firearm aiming dashes.
- Native paired melee QTEs with readable left/right prompts, at least three active seconds plus one full cycle, timestamped input and interruption feedback.
- Cavalry possession with separate steering/look, independent unit AI/firing and halt/advance/follow orders.
- Native-speed siege wall ascent/descent/hold, crest animation and possession continuity into landing.
- Saved RTS camera restoration and a contextual HUD using the game's visual language.
- Integrated loader/setup with exact predecessor recognition, transactional interruption rollback, reinstall handling and guarded cache cleanup.
- Maintained C++ source, build/regression tooling, diagnostic source, component manifests and player checksums.

The release retains the verified gameplay component build; release-specific code changes are product metadata and exact predecessor installer support. See [release notes](docs/releases/v0.15.md), [validation](docs/releases/v0.15-validation.json) and [known issues](docs/KNOWN_ISSUES.md). Extended-play crashes and mounted-bow presentation remain unresolved.
