# Shogun 2 Unit Possession

Command your army from above, then join the fight as a single soldier. Ride with the cavalry, shoot from the ranks or lead your unit up a castle wall in first or third person.

**[Subscribe on Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3825625050)** · [PC controls](#controls) · [Steam Deck controls](#steam-deck-controls) · [Report a bug](https://steamcommunity.com/workshop/filedetails/discussion/3825625050/564798191048897978/)

## New in Regular 200

**Campaign multiplayer is here.** Fight alongside a friend or face them in a land battle. Each player can possess a soldier independently. In co-op, you can also take control of a soldier in a unit your partner gives you.

> [!IMPORTANT]
> Multiplayer is experimental. Both players need the same game version, mod build and load order. Disable **Unit Possession Testing** and keep a separate campaign save. [Set up multiplayer](#land-multiplayer)

The possession HUD now shows the minimap and a larger balance-of-power meter at the top center. Press **K** or tap **View** on Deck to cycle the HUD.

[Update notes](CHANGELOG.md) · [Single-player replays](#single-player-land-replays) · [Troubleshooting](#troubleshooting)

## Installation

1. Close the game and launcher. [Subscribe on Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3825625050) and let Steam finish downloading the mod.
2. **On Steam Deck**, run the Windows game through Proton and choose **Unit Possession Layout** in Steam’s controller settings.
3. In the launcher, enable **Shogun 2 Unit Possession**, disable **Unit Possession Testing** and put the regular mod first. Restart through Steam after each update.

### Your first battle

Select a friendly unit in a land battle or siege. Point at the soldier you want, even if the unit is already fighting. You start in third person.

| Action | Windows PC | Steam Deck |
| --- | --- | --- |
| Take control | <kbd>Caps Lock</kbd> or <kbd>F9</kbd> | <kbd>Y</kbd> |
| Move and look | WASD and mouse | Left and right sticks |
| Change perspective | <kbd>Tab</kbd> or <kbd>P</kbd> | Hold <kbd>R3</kbd> when no arrow is active |
| Toggle the HUD | <kbd>K</kbd> | Tap <kbd>View</kbd> |
| Open unit orders | Hold **Right Alt**, then press **V** | Hold **R1** |
| Return to the overhead camera | <kbd>Caps Lock</kbd>, <kbd>F10</kbd> or <kbd>Esc</kbd> | <kbd>Y</kbd> |

**On Deck**, hold **View** for the in-game guide. Turn pages with **L1 / R1** and close it with **B**. Use the right trackpad in menus.

## Land multiplayer

Try co-op, competitive campaign or drop-in battles on land. Naval battles use Shogun’s normal controls.

1. **Match your setups.** Both players should have Regular 200, the same game and engine version, game data, gameplay mods and load order. [Compare versions](docs/STATUS.md).
2. **Finish deployment.** Select one unit you control and enter possession. In co-op, wait for the game to transfer any gifted unit to you. Your partner may stay overhead.
3. **Check the orders panel.** Keep the HUD visible and let any order confirmation clear. Look for **MP linked**. If you see **MP waiting** or **MP build mismatch**, [check both setups](docs/KNOWN_ISSUES.md#multiplayer).
4. **Fight as usual.** Walk, sprint, shoot or answer a melee prompt. The game chooses who attacks. Press **LMB / RT** for attack or **RMB / LT** for defense on green. Orders can take longer to arrive online.

Steam Remote Play streams a single game to a Deck. Joining a campaign as a second player uses a separate game client.

## Single-player land replays

Save a new land battle or siege with **Save Replay** after possessing a soldier. Open it with the same game version, mod build and load order. During playback, press **F9 or Caps Lock** on PC or **Y** on Deck to follow the recorded view. Return overhead with **F10** or **Y**. The camera returns overhead between possessions.

Older recordings may lack a camera track. Multiplayer replays do not provide this eye view.

<details>
<summary><strong>Requirements, upgrades and removal</strong></summary>

### Requirements

- Use the original Windows Steam game on a [supported engine build](docs/public-release/WORKSHOP172.md). The native Linux game is unsupported. PC uses the regular keyboard, mouse and interface at any resolution.
- Keep `data.pack` and your installed language pack. The mod prepares and caches fonts, artwork and audio from your game on first launch. You can keep your language. The HUD is in English and testing in other languages is incomplete.
- The friendly-fire voice needs English advisor audio and Windows media components. The mod skips the voice if either is unavailable.
- Workshop needs no installer, Python, compiler, camera chooser or custom Steam launch option.

### Upgrading from an older setup.exe release

Close the game, uninstall the old version and remove its camera-helper launch option **before** enabling Workshop. Running both loaders together can cause conflicts.

### Disabling or uninstalling

Close the game and disable the mod in the launcher or unsubscribe. Local caches and rollback backups can remain. Keep unfamiliar files until you know what created them.

</details>

## Features

- **Choose your soldier.** Point at a soldier in your selected unit at any zoom to possess that soldier. For a random soldier from the same unit, point at empty ground or enter possession with the cursor hidden. Generals, officers, musicians and flag bearers keep their own equipment.
- **Fight from the ranks.** Pick a nearby enemy with the center dot. Time your attack or defense when the marker reaches green. You can also switch ammunition and use unit abilities such as Inspire. Accuracy, morale, fatigue and cooldowns still matter.
- **Command while possessed.** Drag out a formation, set fire orders or call your unit to follow you. AI Commander lets the game handle selected groups or your army until you take control back.
- **Ride or dismount** with supported units.
- **Climb a wall.** On foot, face a climbable wall at the bottom and tap **F / A**. Hold forward to climb, let go to hold your position or move back to descend. The climb uses the entrance you face within 2.3 metres, including when you stand against the wall. You go ahead of waiting troops once there is room. Anyone already climbing keeps going. Tap again before attaching to cancel. [Climbing and charging can be intermittent](docs/KNOWN_ISSUES.md#combat-and-unit-orders).

## Quick reference

| Playing on | Jump to |
| --- | --- |
| PC | [Soldier and camera](#your-soldier-and-camera) · [Unit orders](#your-unit) |
| Steam Deck | [Campaign](#campaign) · [Deployment and battle](#battle-rts-including-deployment) · [Possession](#possession) |
| Streaming or using other mods | [Steam Remote Play](#steam-remote-play) · [Compatibility](#compatibility) |

<details>
<summary><strong>Show all controls, Remote Play setup and mod compatibility</strong></summary>

## Controls

These controls apply during possession unless stated otherwise. **LMB** means left mouse button and **RMB** means right mouse button.

### Moving on foot

- Move with **WASD** or the **left stick**. Moving cancels a cheer. You can walk, sidestep and back up while aiming or reloading.
- Your soldier keeps the game's original pose during aim and reload. Some poses have no walking animation, so the feet can slide until the action ends.
- Hold **RMB / LT** to aim. This suspends sprint. Once you release aim and finish reloading, held **Shift** or your **L3** sprint setting takes effect again.
- Walk in woods to sneak where supported. If your soldier can kneel, hold **Ctrl** or toggle **B** to sneak while moving and kneel when stopped. Your stance is independent of the unit’s Kneel Fire order.
- The game still controls your soldier during a paired melee exchange, committed charge, climb, fall or recovery.

### Personal melee

- **Normal melee.** Move into reach. Shogun chooses who strikes first. Attack and defense prompts open automatically in ordinary exchanges.
- **Attack.** Press **LMB / RT** when the attack marker reaches green.
- **Defend.** Press **RMB / LT** when the defense marker reaches green.
- **Your first new press decides the prompt.** Pressing the wrong button or both at once fails it. Release a held button before using it to answer.
- **Optional targeting.** Before a prompt opens, release aim, point the dot at an enemy in reach and tap **LMB / RT** to request that opponent. Release the button so you can answer the meter. A tap can't force the game to give you the first strike.
- **Charge** by sprinting straight toward an enemy in melee mode while holding **LMB / R2** with aim released. During a straight sprint in melee mode, a tap shorter than 150 ms selects the original target on release. A longer hold is reserved for charging.
- **Cheer** by holding **LMB / R2** for half a second while standing still, away from enemies and without aiming. A quick tap in open ground does nothing.
- **Fire a ranged shot** with **LMB / R2** while holding **RMB / L2** to aim. For bows, hold and release the attack button while keeping aim held.

### Reinforcing another clan

In a single-player land battle, tap **L3** in the overhead view or hold **Right Alt** on PC. Commander can open once the battle has started and Shogun has registered your army. If your roster is still empty, wait for your troops to appear before choosing **All**. It applies to your current units only. The allied clan keeps its own orders. When more units arrive, check the **Mixed** indicator. You can recall delegated troops while others finish an assignment. Commander skips units still busy handing back control. If a unit was skipped, wait for its orders to finish and check the indicator before delegating again.

### Aiming while your unit fights

If your Matchlock Ashigaru is clear of the fighting, hold **LT** to raise the gun and tap **RT** to fire. On PC, hold **RMB** and click **LMB**. Leave the unit's melee setting as it is. Your own soldier must finish any reload or paired melee exchange first.

### Your soldier and camera

Returning to RTS keeps your Commander assignments. **All** shows **AI** when Shogun controls the whole eligible army, **You** when you control it, and **Mixed** when command is split. To restore full AI control from Mixed, choose All once to take everyone back, then choose All again to delegate. Commander uses Shogun's normal battle planner. It has no separate difficulty selector.

| Key | Action |
| --- | --- |
| **Caps Lock / F9** | Point at a soldier to possess them at any zoom. With no eligible soldier under the cursor, you get a random soldier from the selected unit. |
| **Caps Lock / F10 / Escape** | Return to your previous RTS camera |
| **Hold Right Alt** | Commander. Click to assign or right-click to close. In possession, press V to switch to Unit Orders. WASD still moves your soldier while the wheel is open. Click Hold Here once to walk or twice to run. Follow Me adjusts its pace as you move. |
| **WASD** | Move |
| **Shift** | Run; hold **W + Shift + LMB** toward an eligible enemy to request a charge. Use melee mode; release RMB. |
| **Mouse** | Look around |
| **Tab / P** | Switch first/third person |
| **Mouse wheel** in third person | Move the camera closer or further away |
| **Hold middle mouse** in third person | Follow an arrow you just shot, or orbit your soldier when no arrow is available |
| **M** | Order the unit to mount/dismount, where supported |
| **Hold RMB** | Ready your personal ranged weapon, including while the formation is in melee mode |
| **LMB** | Click on green to answer an automatic attack prompt. An earlier click can request a specific opponent. Hold for half a second while still and away from combat to cheer. While aiming, fire or hold and release a bow shot. |
| **1** | Toggle the whole unit's native melee/ranged mode, where supported |
| **3** | Pause / resume the battle |
| **4** | Toggle slow motion / normal battle speed |
| **T / G** | Select an ability or special ammunition / use or end it; aim at friendlies for targeted abilities |
| **Hold Ctrl** | Crouch to fire, where supported |
| **RMB on defense** | Press when the marker reaches the highlighted zone |
| **F** near a wall | Request an independent climb; press again to cancel a pending approach |
| **W / S** while climbing | Climb up / down; release both to hold position |
| **K** | During possession: hide RTS HUD → hide both HUDs → restore both. In RTS: ordinary HUD toggle. Melee prompts remain visible. |

### Your unit

| Key | Order |
| --- | --- |
| **Q — Move / Attack** | Point at the ground to move, or an enemy or supported breakable target to attack. Tap to walk; double-tap to run or charge. Hold Q and drag left to right to set the formation, then release. |
| **E — Stop** | Stop the unit. |
| **Z — Hold Here** | Form up at your current position, facing the direction you're looking when you press Z. Tap to walk there; double-tap to run. |
| **C — Follow Me** | Your unit runs to catch up when needed, then matches your pace. You keep your current walk or sprint. When you stop, your men form up around you. Follow Me hides its movement arrows. |
| **Tap R — Fire orders** | Cycle **Hold Fire → Fire at Will → Fire on Command**. Hold Fire keeps the unit quiet while you shoot. Fire on Command lets the unit fire when you fire. |
| **Hold R — Skirmish** | Toggle the unit's Skirmish mode where supported. |

Unit orders are unavailable while you're locked in a melee animation, climbing or landing.

## Steam Deck controls

Use the **Windows** Steam game through Proton; **Proton 9.0-4** is the tested version. The native Linux build is not supported by these Windows hooks. Use the right trackpad in menus; RT selects and B backs out. Directional menu highlighting is unfinished.

Steam controller settings label the action sets as **Unit Possession Layout**. Hold **View** for the in-game guide; L1/R1 change pages and B closes it. Tap View in battle RTS to toggle the HUD; in possession it shares K’s three-step cycle.

Left stick pans the map or moves your soldier. Right stick turns/zooms in campaign, turns/tilts in battle and looks around during possession. Hold R3 while aiming a bow or while your arrow is in flight to follow it. Hold R3 when there is no arrow to follow to switch first/third person. Cursor position does not drive map movement on Deck.

To charge, toggle sprint with **L3**, push forward and hold **RT**, with your unit in melee mode and LT released. Sprinting alone does not request a charge. Hold R1 for the four-section command wheel and choose with the right stick. Press RT once to confirm. Double-press RT on Hold Here to run.

### Campaign

| Input | Action |
|---|---|
| R2 / L2 | Select or interact; double-tap to open native details / move or attack |
| R1 / L1 | Next / previous selection or city details; hold L1 and swipe the right pad to scroll a panel |
| A / B | Toggle movement speed (Space) / cancel or back |
| X | Zoom home |
| Y held | End turn, once after 600 ms |
| D-pad up / down / left / right | Mastery of Arts / Finances / Diplomacy / Clan Management |
| L3 held | Faster map pan; Ctrl add/remove selection |
| L5 held / L4 held | Ctrl add/remove selection / Shift range selection |
| R4 held | Quick-save, once after 600 ms; native CanSave required |
| R5 | Toggle character movement speed |
| View / Menu | Hold: in-game controls / game menu |

### Battle RTS, including deployment

| Input | Action |
|---|---|
| R2 | Select; hold and drag for box selection; double-tap a unit to focus it |
| L2 | Move or attack; hold and drag formation; double-tap for run or charge |
| R1 / L1 | Zoom out / zoom in |
| Tap L3 | Open Commander. Pick a slice with the right stick, press RT to confirm, or B to close. |
| B / X / Y | Cancel or deselect / toggle run-walk / possess the soldier under the cursor or a random soldier in the selected unit |
| R3 or right trackpad click held | Show formations and ranges |
| A | Halt selected troops |
| Left trackpad click | Click an edge to move in one of eight directions. Click the center and drag to rotate. Release to issue the order, holding L4 to queue it. |
| Both trackpad clicks held + slide both thumbs | Resize the selected group together in place. Spread your thumbs to widen its frontage or pinch to narrow it. Release to confirm. |
| Hold L3 + L2 and drag on the right trackpad | Move the selected troops while keeping their formation. |
| D-pad up / down / left / right | Tap: select group1 /2 /3 /4; hold: assign current selection |
| L4 held | Select card range or queue orders |
| L3 held + R2 | Add/remove one unit at the cursor; the point is held still until R2 releases |
| R4 | Toggle melee mode |
| L4 + R4 | Select all units |
| L5 | Tap to toggle fire at will. Hold to toggle skirmish mode. |
| R5 | Tap to group or ungroup. Hold to lock or unlock group formation. |
| View / Menu | Tap: hide/show HUD; hold: controls / game menu or skip a supported intro |

### Possession

| Input | Action |
|---|---|
| R2 | Tap on green to answer an automatic attack prompt. An earlier tap can request a specific opponent. Hold while stationary to cheer away from combat. With L2 held, fire or hold and release a bow shot. |
| L2 | Hold to aim. Press on the defense prompt when the marker reaches green. |
| R1 held | Orders wheel. Choose with the right stick and press RT to confirm. Double-press RT on Hold Here to run. A switches to Commander and B closes the wheel. The left stick still moves your soldier. |
| Wheel up / down / left / right | Follow Me / Stop / Hold Here / Cycle Fire Orders |
| L1 | Unit move/attack; hold for formation; double-tap for run/charge |
| A / B | Climb where prompted / toggle crouch where supported |
| X / Y | Native unit melee/ranged toggle / return to RTS |
| D-pad up / down | Cycle available ability/ammunition / use or end selected ability |
| D-pad left / right | Third-person distance closer / farther |
| Click L3 | Toggle sprint |
| L4 held | Orbit the third-person camera |
| Hold L5 | Toggle the unit's Skirmish mode where supported |
| R4 | Cycle slow motion, pause and normal speed |
| R5 | Pause / resume |
| View / Menu | Tap: cycle HUD; hold: controls / game menu while remaining possessed |


Large campaign panels currently reduce their scale to fit. Fully enlarged, reflowed layouts remain unfinished. Occasional campaign-to-battle controller failures remain under investigation.

## Steam Remote Play

Enable Unit Possession on the Windows host. With Shogun 2 closed on the host, choose **Stream** on the Deck. When Steam forwards the built-in Deck controller, the mod uses the Deck UI and button prompts and requests a 1280 × 800 render size. If the game was already open on the host, restart it through **Stream** to pick up the Deck profile.

## Compatibility

| Game mode or mod | Status |
| --- | --- |
| Single-player land battles and sieges | Intended use; bugs and crashes remain |
| Shogun 2, Rise of the Samurai and Fall of the Samurai weapons | Recognised, but not every unit, weapon or ammunition combination has been tested |
| Artillery | Uses the game's existing first-person mode |
| Naval battles | Possession and ship commands are not available |
| Campaign land multiplayer | Matching Regular 200 builds only. Co-op, competitive and drop-in play need live confirmation. |
| Recorded eye view | Single-player land battles and sieges with a recorded camera track |
| Unit and overhaul mods | Uses available custom and replacement portraits from enabled packs. Missing artwork leaves the rest of the HUD visible. Individual pack combinations still need testing. |
| Last Alliance: Total War 0.5.2 | The pack reader accepts its original texture paths. All nine packs were tested together on Steam Deck in Revision 139. |
| Morning Sun 3.0 | Campaign loading verified on PC in Revision 140. |
| Weierstrass Units for Vanilla | Possession and the selected unit’s portrait verified on PC in Revision 140. |
| Shogun 2 Bugfix engine / Shogun2 Loader | Reviewed compatibility checks and an owner-accepted Test172 combination; neither mod is required |
| Mods replacing the front-end root script entry | Can preserve one enabled root when our bootstrap runs; different competing roots can still conflict |
| Older DInput installation of this mod | Do not combine with Workshop |

</details>

## Troubleshooting

| What happened? | What to check |
| --- | --- |
| Multiplayer is waiting or mismatched | Compare the pack, game version, engine and enabled mods with the other player. [Connection checks](docs/KNOWN_ISSUES.md#multiplayer) |
| Possession won’t start | Select a living friendly unit. Check the launcher and restart the game after enabling the mod. |
| Deck cursor and buttons stop at deployment | Check the controller layout. Note whether holding **STEAM** restores control and whether you started from campaign or a custom battle. [Deck help](docs/KNOWN_ISSUES.md#steam-deck) |
| HUD or resources are missing | Check the installed language pack and `data.pack`. Save the exact startup warning. [Setup help](docs/KNOWN_ISSUES.md#workshop-setup-and-updates) |
| A battle crashes or slows down | Record the map, army count, unit size and nearby fighting. [Crash and performance notes](docs/KNOWN_ISSUES.md#crashes-and-slowdowns) |

## Known limitations

Movement can feel delayed online. A soldier can appear stuck in one pose while walking near fighting troops. Crashes and slowdowns remain possible, especially in large battles. First-person arms and weapons can clip. Mounted bow animations can look wrong. Enemies sometimes ignore a soldier away from the formation. See [known issues](docs/KNOWN_ISSUES.md) for details.

**[Report a bug on Steam](https://steamcommunity.com/workshop/filedetails/discussion/3825625050/564798191048897978/)** with your platform, mod version, unit, map, other mods and [steps to reproduce it](docs/KNOWN_ISSUES.md#reporting-a-problem).

## For developers

The [developer guide](docs/README.md) links each feature to the files that implement it. Start there to trace a wall exit or follow Deck input from campaign into battle.

[Source map](SOURCE_MAP.md) · [Build for PC and Deck](BUILD_STEAM_DECK.md) · [Test results](VALIDATION.md) · [Changelog](CHANGELOG.md) · [Contribute](CONTRIBUTING.md)

## Credits and license

An unofficial mod developed with AI assistance. Creative Assembly and SEGA have no affiliation with this project and do not endorse it. Game material belongs to its respective rights holders.

[MIT license for first-party code](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md)
