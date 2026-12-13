# Release engineering references

[Version guide](../STATUS.md) · [Current build](../../BUILD_STEAM_DECK.md) · [Test results](../../VALIDATION.md) · [Build identifiers](../current-release.json)

| Record | What it verifies |
| --- | --- |
| [Revision 171](REVISION171_VALIDATION.json) | Current source, offline results and Deck pack readback |
| [Revision 157](REVISION157_VALIDATION.json) | Earlier wall and controller recovery changes |
| [Revision 156](REVISION156_VALIDATION.json) | Build and PC siege results. The later [Workshop delivery](../current-release.json) matches the pack hash. |

## Maintained references

| Reference | Purpose |
| --- | --- |
| [Releasing](RELEASING.md) | Source updates and historical release procedure |
| [Native contracts](NATIVE_CONTRACTS.md) | ABI, ownership, forwarding, threading and shutdown boundaries |
| [Derived data](DERIVED_DATA.md) | Canonical inputs and generated outputs |
| [Resources](RESOURCES.md) | Independent local resource-reference pipeline |
| [Provenance](PROVENANCE.md) | First-party, vendor and game-material scope |
| [Historical tests](HISTORICAL_TESTS.md) | Optional archive-dependent compatibility suite |
| [GitHub presentation](GITHUB_PRESENTATION.md) | Repository identity and current navigation |

## Earlier implementation and evidence

- [Workshop165](WORKSHOP165.md) explains the bridge introduced before Test166.
  Its Test165 hashes, counts and live gate apply to that earlier build only.
- [Workshop166](WORKSHOP166.md) describes the storage changes introduced in that build.
- [Test166 receipt](TEST166_VALIDATION.json) records component/pack fixtures.
- [Engine compatibility](WORKSHOP172.md) describes the shared dependency and hook checks.
- [F12 removal](WORKSHOP173.md) and [Test173 receipt](TEST173_VALIDATION.json) describe that earlier build.
- [v0.33 receipt](V0_33_VALIDATION.json) separates release packaging from earlier build and gameplay evidence.

Test167–172 documents retain their build-time status statements. The current
release identity and validation summary supersede those historical statuses.

## Historical material

`PLAN.md`, `PUBLICATION_HANDOFF.md`, `STANDARD_SETUP.md`, and `STARTUP161`–`163`
describe the earlier source-kit and installer/chooser work. `WORKSHOP164.md`
records the inert entry investigation; it is not a current live-test checklist.
Their original bodies are retained below explicit historical notices.

`TEST162`–`TEST165`, `V0_29`–`V0_31`, `VALIDATION_RESULTS.json`,
`STANDARD_SETUP_VALIDATION.json`, `LOCAL_ASSETS159_VALIDATION.json`, and
`LEGACY_DOWNLOAD_CLEANUP.json` retain evidence for their named builds or tasks.
Do not combine their results into a claim that a later build passed those exact
checks. `native-inventory.json` is a generated source index, not an execution
receipt or proof of native semantics.

Historical plans, owner approvals and "current" statements apply to their
recorded session. Current work needs its own scope and validation; no old note
authorizes installation, recording, publication or a visibility change.
