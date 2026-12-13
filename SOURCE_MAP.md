# Source map

[Developer guide](docs/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Build and test](BUILD_STEAM_DECK.md) · [Native entry points](native/README.md)

The numbered directories are stable build paths. Some names say `outputs`, `work` or `preview` even though they contain maintained source. Use the [version guide](docs/STATUS.md) to identify a release.

## Start with the behavior

| Area | Source | Responsibility |
| --- | --- | --- |
| Possession | [Adapter](native/outputs/shogun2-accuracy90-preview/src/adapter.cpp) | Own one soldier, move, update the camera and coordinate the game’s animations |
| Wall release and orders | [Detachment](native/outputs/shogun2-accuracy90-preview/src/unit_detach130.h) · [Orders](native/outputs/shogun2-accuracy90-preview/src/native_commands100.h) | Separate the individual’s return from orders to the formation |
| Steam Deck | [Device detection](native/deck/device192.h) · [Steam Input](native/deck/steam_input174.h) · [Remote Play](native/deck/remote_input155.h) | Identify the controller, read actions and recover input |
| Deployment | [Campaign](native/deck/campaign181.h) · [Battle](native/deck/battle181.h) · [Transition tests](tools/deck/verify_deployment170.cpp) | Carry controller state across changes in game mode |
| Commander | [Commander](native/deck/commander76.h) · [Wheel](native/deck/commander_wheel84.h) | Assign and reclaim control of groups |
| Melee prompts | [Playable runtime](native/outputs/shogun2-authentic-hud80-preview/qte-src/playable_runtime.cpp) | Time prompts against the active pair of combatants |
| HUD | [Renderer process](native/outputs/shogun2-ammunition83-preview/hud-src/hud.cpp) · [Shared state](native/common/hud_lifetime161.h) | Read published state and display the overlay |

## From launcher to battle

1. The [Workshop entry](tools/workshop/entry165.cpp) and [Lua bootstrap](tools/workshop/bootstrap165.lua) restore the original front end from the owned game. The [campaign wrapper](tools/deck/adapt_frontend181.py) handles campaign startup.
2. The [worker](native/work/autoload99-preview/integrated.h) validates components and starts the runtime. [Local assets](native/work/autoload99-preview/workshop_assets165.h) and [storage](native/common/runtime_storage166.h) handle resources and caches.
3. The [shared headers](native/outputs/shogun2-possession-cleanup-v46/src) and [common code](native/common) define component messages and identity checks. [Engine compatibility](docs/public-release/WORKSHOP172.md) uses a [shared contract](native/common/engine_contract172.h) and [registry](tools/data/engine-contract172.json).

## Build and maintenance

| Task | Location |
| --- | --- |
| Compile and package | [Build command](tools/build.py) · [Input snapshot](tools/build_frontend.py) · [Native build](tools/native_build.py) · [Workshop builder](tools/workshop/build_workshop165.py) |
| Check inputs | [Derived records](tools/data) · [Tables](tools/generate_tables.py) · [Roles](tools/generate_roles.py) |
| Prepare resources | [Local extractor](tools/installer/prepare_local_assets159.cpp) · [Reference pipeline](tools/prepare_resources.py) · [Pack reader](tools/game_packs.py) |
| Review optional diagnostics | [Diagnostics guide](tools/diagnostics/README.md) |
| Research older versions | [Installer](native/work/installer-siege99) · [Development notes](docs/development/README.md) · [Release history](docs/releases/README.md) |

The original implementation and research are preserved in [the baseline commit](https://github.com/logsam58/shogun2-unit-possession/commit/24d31a2f5e5c2cf84a42c459a69bdcd9bd86c600).
