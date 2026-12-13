# Validation

[Version guide](docs/STATUS.md) · [Revision 171 checksums and test counts](docs/public-release/REVISION171_VALIDATION.json) · [Build guide](BUILD_STEAM_DECK.md)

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
