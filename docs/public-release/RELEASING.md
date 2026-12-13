# Publishing source and releases

[Version guide](../STATUS.md) · [Current build](../../BUILD_STEAM_DECK.md) · [Test results](../../VALIDATION.md)

## Source updates

The [public repository](https://github.com/logsam58/shogun2-unit-possession) maintains the combined PC and Steam Deck source on `main`. Keep a source update separate from a tagged release or Steam Workshop upload.

1. Review the changes and [run the relevant checks](../../BUILD_STEAM_DECK.md#run-offline-checks). Record what passed offline and what was actually observed in game.
2. Update [source status](../current-release.json), the [changelog](../../CHANGELOG.md) and [validation](../../VALIDATION.md). Preserve the last verified Workshop delivery until a new download has been compared with its build.
3. Inspect the Git index and run `py -3.12 -B tools/audit_repository.py` before publishing. Exclude build outputs, extracted game resources and private local data.
4. Verify the resulting commit on GitHub. Keep repository identity, visibility, tags and earlier releases intact.

## Historical v0.33 release procedure

This procedure records the earlier Test173 package format. Installer downloads have been retired.

For native changes, build/test the isolated Workshop target and pack with
[BUILD_AND_TEST.md](../../BUILD_AND_TEST.md). Record build checks, Steam delivery
and owner acceptance separately. If only publishing an accepted build, verify
its exact pack hash and matching native source instead of rebuilding gameplay.
Never distribute build/fixture folders or locally extracted game resources.

Update VERSION, README, current-release.json, release notes and validation.
Review and commit the exact source; export/audit the clean source kit and verify
archive hashes and file closure. Tag the same commit. Current assets are a
Workshop ZIP of the exact pack with first-party instructions/notices, a source
ZIP, SHA256SUMS.txt and release-manifest.json. Verify every uploaded asset by
downloading and hashing it before completing the release. Preserve prior
release/tag metadata and repository identity/visibility.

Do not reuse tools/github_release.py's old fixed installer asset list for this
Workshop release. Its authenticated transport can be reused; credentials remain
in memory. A release must never edit Steam settings or install into the game.
Real installs need fresh CLOSED and verified rollback; live checks need fresh
READY/IN BATTLE and exact loaded hashes/hooks. Recording is a separate choice.

Keep naval/multiplayer, intermittent charge/climb, visual/gameplay bug and crash
notices. Resource exclusion does not establish legal clearance for native hooks;
see [provenance](PROVENANCE.md).
