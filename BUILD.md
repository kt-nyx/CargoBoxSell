# Building Cargo Box Sell

The release contains one BepInEx plugin. Building it requires a Windows installation of Moon Sweepers, the three [requirements](README.md#requirements), and the .NET 8 SDK or newer.

1. Start Moon Sweepers with BepInEx, ModEngine and MoonFramework installed, then close the game. ModEngine generates the .NET versions of the game's types and methods under `BepInEx/interop`.
2. In PowerShell at the repository root, run the following command with the path to your game.

```powershell
.\package.ps1 -GameDir 'D:\SteamLibrary\steamapps\common\Moon Sweepers'
```

The script builds the .NET 6 plugin, runs the offline tests and writes the installation ZIP to `dist`. No game or dependency DLLs are copied into the ZIP. To run the tests on their own, use `dotnet run --project tests -c Release`. These tests use simulated station responses and need no game files.

## How it works

BepInEx loads the plugin after MoonFramework. Harmony lets both mods adjust the same game methods. During `MoonStorageInteraction.Update` we identify the component's own ready cargo box prompt. Only the next Interact press check in that update can start or finish a sale. Releasing a shared control early returns the normal pickup action to the game.

On a sale, MoonFramework and the game must both identify the player as the host or a solo player. The plugin checks the target, reach, save state and station capacity. It asks the game for one combined station credit and calculates the receipt using the game's sale prices and wallet format. Unknown resource slots or partial quotes cancel the sale. The station must accept the full mass before the game receives the credit and the box is cleared. The plugin then updates connected players and requests a normal save.

## Compatibility

The plugin resolves its compiled game and framework references before applying hooks. It logs the game version for troubleshooting. A missing method disables selling, and a failure during a sale cancels the gesture without retrying the transaction. The next interaction uses normal pickup. A game or framework crash outside these managed callbacks is beyond this protection.

## Updating for a Steam release

GitHub checks the public branch every six hours. The local maintenance job uses the same check and your licensed Steam installation to build the plugin. No game files, Steam credentials or public pull request jobs go to the Windows builder.

Run these commands in a clean checkout on Windows with PowerShell 7.4+, Python 3.11+ and the .NET SDK.

```powershell
python scripts/steam.py
python scripts/release.py --prepare 'D:\SteamLibrary\steamapps\common\Moon Sweepers'
```

An unchanged build does nothing. When the installed build matches a new public build, the script increments the patch version and adds a changelog entry. It copies the game and required plugins to an isolated temporary directory, generates new references through ModEngine and runs the offline tests. A second startup checks the packaged DLL, all three hooks, the cargo and silo prompts, cargo slots and the wallet formatter. The probe exits before loading a world. It stays out of the ZIP.

A failure leaves the previous release record intact. Resolve the reported incompatibility and repeat the preparation command. Review any changes to game input, station credit, multiplayer or save behavior before publishing. Startup checks cannot establish that a sale persists after reloading a world.

## Publishing

Only a passing check should update `release.json`. It records the Steam build, game version, plugin version and SHA-256 checksum of the tested ZIP. Use `python scripts/release.py` to verify the archive. Commit the source, release record and changelog together. Once the Compatibility workflow passes on main, tag that commit as `vX.Y.Z` and publish a GitHub release with `dist/CargoBoxSell-X.Y.Z.zip`.

The Nexus workflow checks the tag against main, runs tests and compares the archive to the release record. It uses the GitHub Actions secret `NEXUSMODS_API_KEY` to update the primary file on Moon Sweepers mod 225. It keeps the file description, moves the previous file to Old versions and verifies the public version and changelog. Manual dispatch defaults to checking Nexus metadata only. Check the live file before retrying a failed upload.
