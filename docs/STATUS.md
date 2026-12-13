# Which version am I using?

[Player guide](../README.md) · [Changelog](../CHANGELOG.md) · [Test results](../VALIDATION.md) · [Build identifiers and checksums](current-release.json)

| Where you got the mod | What it contains |
| --- | --- |
| [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3825625050) | **Revision 156** was the last download checked against the original pack, on December 5, 2026. Use this subscription to play on PC or Deck. |
| [GitHub main](https://github.com/logsam58/shogun2-unit-possession) | **Revision 171** is the current source. The test pack passed offline checks and matched on Deck. Gameplay confirmation is pending. |
| [Source tag v0.38](https://github.com/logsam58/shogun2-unit-possession/tree/v0.38) | **Revision 142** is an older snapshot. [Release notes](releases/v0.38.md) |
| [GitHub Releases](https://github.com/logsam58/shogun2-unit-possession/releases) | Historical builds. Use Workshop for the player download. |

A GitHub update does not update a Workshop subscription. The filename is reused across builds. For an exact comparison, match the SHA-256 of the pack with the [build record](current-release.json).

## What changed since the verified Workshop build?

- Exiting possession on a castle wall restores the individual soldier’s place without giving the formation a move order.
- Steam Deck keeps one input reader through deployment and can recover when Steam changes the active controls.
- The latest source addresses a lowered aim animation, missed held inputs, interrupted bow releases and the first unit order after a cancellation.

The [validation summary](../VALIDATION.md) explains how each change was tested. [Crashes, large-battle slowdowns and other limitations](KNOWN_ISSUES.md) remain open.
