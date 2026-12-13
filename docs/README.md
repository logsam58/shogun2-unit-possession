# Developer guide

**[Playing the mod? Start with installation and controls.](../README.md)**

The same source builds the PC and Steam Deck runtime. [Version status](STATUS.md) distinguishes the source on `main`, the verified Workshop download and historical tags.

## Start here

| I want to… | Open |
| --- | --- |
| Find a component | [Source map](../SOURCE_MAP.md) · [Native entry points](../native/README.md) |
| Understand the runtime | [Architecture](ARCHITECTURE.md) · [Ownership and native interfaces](public-release/NATIVE_CONTRACTS.md) |
| Build or test a change | [Current build instructions](../BUILD_STEAM_DECK.md) · [Dependencies](LOCAL_DEPENDENCIES.md) · [Tool guide](../tools/README.md) |
| Track a regression | [Changelog](../CHANGELOG.md) · [Validation](../VALIDATION.md) · [Known issues](KNOWN_ISSUES.md) |
| Submit a change | [Contributing](../CONTRIBUTING.md) · [Git workflow](GIT_GUIDE.md) |

## Follow a feature into the code

- **Possession** starts in the [adapter](../native/outputs/shogun2-accuracy90-preview/src/adapter.cpp). See [formation detachment and return](../native/outputs/shogun2-accuracy90-preview/src/unit_detach130.h) for wall exits and [command input](../native/outputs/shogun2-accuracy90-preview/src/command_input100.h) for unit orders.
- **Deck controls** run through [Steam Input](../native/deck/steam_input174.h), [battle handling](../native/deck/battle181.h) and [Remote Play](../native/deck/remote_input155.h). The [deployment test](../tools/deck/verify_deployment170.cpp) covers transitions.
- **UI and combat prompts** use separate [HUD](../native/outputs/shogun2-ammunition83-preview/hud-src/hud.cpp) and [melee](../native/outputs/shogun2-authentic-hud80-preview/qte-src/playable_runtime.cpp) components. See [resources](public-release/RESOURCES.md) and [generated tables](public-release/DERIVED_DATA.md) for their inputs.

## Releases and history

Use [build identifiers](current-release.json), [release engineering](public-release/README.md) and [provenance](public-release/PROVENANCE.md) when preparing an update.

The [development notebooks](development/README.md) and [release notes](releases/README.md) retain evidence for earlier builds. Dates, paths and instructions in those records belong to the named build. Preserve their locations so older links and recorded hashes remain useful.
