# Which version am I using?

[Player guide](../README.md) · [Changelog](../CHANGELOG.md) · [Test results](../VALIDATION.md) · [Build identifiers and checksums](current-release.json)

**Regular 200** is the campaign multiplayer update for PC and Steam Deck. Use the regular version on both computers.

| Where | Version | What to use it for |
| --- | --- | --- |
| [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3825625050) | Regular 200 | Install the mod and play. |
| [GitHub main](../README.md) | Regular 200 | Read the source, controls and [build instructions](../BUILD_STEAM_DECK.md). |
| Unit Possession Testing | Separate development branch | Disable this entry when using Regular 200. |
| [Source tag v0.38](https://github.com/logsam58/shogun2-unit-possession/tree/v0.38) | Older snapshot | [Historical release notes](releases/v0.38.md) |

## How to compare builds

Regular packs reuse the filename `shogun2_unit_possession_workshop165.pack`. The Workshop item number identifies the release line. Neither the filename nor the internal build-tool candidate number 181 identifies the gameplay revision.

The Steam download for item 3825625050 matched the verified Regular 200 pack byte for byte. Its SHA-256 is `220bc6cca6d6c91c0b3b3dee02d76d31b728c046f4970512abee4a8963b3d4c3`. Compare the enabled file on both PCs in PowerShell.

    Get-FileHash -Algorithm SHA256 -LiteralPath "C:\path\to\shogun2_unit_possession_workshop165.pack"

Replace the example path with your file location. The [build record](current-release.json) lists the Steam manifest and pack size. A local rebuild can differ because the package includes the README and build metadata.

[Update notes](../CHANGELOG.md) · [Known issues](KNOWN_ISSUES.md) · [Test coverage](../VALIDATION.md)
