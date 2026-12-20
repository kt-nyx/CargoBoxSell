# Building Cargo Box Sell

The release contains one BepInEx plugin. Building it requires a Windows installation of Moon Sweepers 1.1.1, the three dependencies in [Installation](README.md#installation), and the .NET 8 SDK or newer.

1. Start Moon Sweepers with BepInEx, ModEngine and MoonFramework installed, then close the game. ModEngine generates the .NET versions of the game's types and methods under `BepInEx/interop`.
2. In PowerShell at the repository root, run the following command with the path to your game.

```powershell
.\package.ps1 -GameDir 'D:\SteamLibrary\steamapps\common\Moon Sweepers'
```

The script builds the .NET 6 plugin, runs the offline tests and writes the installation ZIP to `dist`. No game or dependency DLLs are copied into the ZIP. To run the tests on their own, use `dotnet run --project tests -c Release`. These tests use simulated station responses and need no game files.

## How it works

BepInEx loads the plugin after MoonFramework. Harmony lets both mods adjust the same game methods. During `MoonStorageInteraction.Update` we identify the component's own ready cargo box prompt. Only the next Interact press check in that update can start or finish a sale. Releasing a shared control early returns the normal pickup action to the game.

On a sale, MoonFramework and the game must both identify the player as the host or a solo player. The plugin checks the target, reach, save state and station capacity. It asks the game for one combined station credit and calculates the receipt using the game's sale prices and wallet format. Unknown resource slots or partial quotes cancel the sale. The station must accept the full mass before the game receives the credit and the box is cleared. The plugin then updates connected players and requests a normal save.

## Testing a game update

The plugin checks the game version at startup. Before changing that check, rebuild with freshly generated game references and verify the prompt, input and station methods. Confirm that a short tap picks up one stack, changing targets cancels a hold, a completed sale pays only once, and a refused sale leaves the box intact. Check the sale message and save/reload behavior in a test world. Test both input devices and confirm that guests cannot sell.

The Nexus file labelled MoonFramework 1.0.5.2 reports 0.7.8 in the BepInEx log. The loader should report `Cargo box controls ready.` after MoonFramework loads. When releasing, keep the version in `Plugin.cs` and the project file in sync and provide the matching GPL source with the binary.
