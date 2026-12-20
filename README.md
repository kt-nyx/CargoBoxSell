# Cargo Box Sell

Sell everything in a Moon Sweepers cargo box without carrying it to a station one stack at a time. Aim at the box in first person and **hold Interact for one second**. Tap the same control to take a stack as usual. Look away to cancel a hold.

The prompt keeps the Interact key or controller icon beside the cargo weight and shows the sell instruction on a second line. A progress bar fills as you hold. The mod uses the station's normal pricing and automatic payout. If the station cannot accept the full contents, the box stays intact. Only the solo player or multiplayer host can sell. Guests keep normal pickup.

## Requirements

- Moon Sweepers **1.1.1**, Windows x64, Steam build **27529147**. The plugin checks the game code and metadata on startup and disables itself on a mismatch.
- The full release ZIP includes the loader. There are no separate mod or runtime downloads. You do not need BepInEx.

## Install or update

1. Close Moon Sweepers. In Steam, right-click the game and select **Manage > Browse local files**.
2. Open the release ZIP. Copy its contents into the folder containing MoonSweepers.exe. Merge the scripts folder if it already exists.
3. Launch normally. Check scripts\CargoBoxSell.log for "Ready. Moon Sweepers 1.1.1." if the prompt does not appear.

**Already have winhttp.dll?** Keep it in place. If it is already Ultimate ASI Loader x64, install only the scripts folder and the guide. If another mod uses that filename, check loader compatibility before installing. Keep only one CargoBoxSell.asi active. When updating, keep your existing CargoBoxSell.ini to preserve your controls.

## Controls

Edit scripts\CargoBoxSell.ini while the game is closed. Leave either binding blank to follow that device's Interact binding. Set it to Off to disable selling on that device. Both devices use HoldSeconds, which accepts fractional seconds.

| Sell binding | HoldSeconds | How it works |
| --- | --- | --- |
| Blank | 1 (default) | Tap Interact to take a stack or hold it for one second to sell. |
| Blank | 0 | Interact sells immediately. The prompt changes to a single line such as **Sell cargo · 9 kg** beside the Interact icon. |
| Separate key or button | Above 0 | Hold the configured control to sell. Interact takes a stack. |
| Separate key or button | 0 | Press the configured control once to sell. Interact takes a stack. |

For example, set Keyboard=K and Gamepad=RB to use K and the right bumper. The configuration file lists supported controls. Other actions bound to those controls may still fire. To keep pickup available when HoldSeconds=0, choose a control different from Interact.

## Remove

Close the game. Remove scripts\CargoBoxSell.asi to disable the mod. You can also remove its .ini, .log, guide and license files. Remove winhttp.dll only if it came from this mod and no other mod needs it. Sales are saved normally. Uninstalling does not undo previous transactions.

## Source and credits

[Cargo Box Sell 0.5.0 source and build instructions](https://github.com/kt-nyx/CargoBoxSell/tree/v0.5.0) are available under the **GNU General Public License, version 3 or later**. See LICENSE in the repository or scripts\CargoBoxSell-LICENSE.txt in the full release. See [BUILD.md](https://github.com/kt-nyx/CargoBoxSell/blob/v0.5.0/BUILD.md) to compile the plugin.

- [Ultimate ASI Loader 10.1.4](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v10.1.4) by ThirteenAG loads the plugin. The included winhttp.dll is the official self-signed x64 NoPDB binary, renamed for this game. Its MIT license is included.
- [MinHook 1.3.4](https://github.com/TsudaKageyu/minhook/tree/v1.3.4) by Tsuda Kageyu is compiled into the plugin. Its license and the disassembler notices are included.

This is an unofficial mod. No game files are distributed.
