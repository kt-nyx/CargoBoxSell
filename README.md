# Cargo Box Sell

**Sell the entire contents of a cargo box** directly from where you're standing, without having to transfer everything into your inventory one stack at a time.

Resources are sold at their normal value, as if they were delivered to a station by conveyor.

Supports **keyboard** and **gamepad**, with **configurable** binds.

*It seems like DragDrop kinda vibe-coded the new inventory system and didn't think this cargo box/footlocker thing through all the way. I personally am pretty frustrated when I destroy a machine and then have to lug dust canisters from the spot one-by-one to the station. I'm sure they'll patch this soon, but for now enjoy this mini QoL patch <3*

## Usage

Look at a cargo box and use your regular **Interact** key or button. By default this is the E key or (△) / (Y) / (X).

- **Tap** to take a stack as usual.
- **Hold for 1 second** to sell everything in the box.

You can modify the config to change these binds or tap (rather than hold) to sell. See details below.

## Installation

For Moon Sweepers 1.1.1 on Windows. Close the game before installing.

**Upgrading from 0.5.1 or earlier?** Remove `scripts\CargoBoxSell.asi`. Leave `scripts\CargoBoxSell.ini` in place for the first launch. If you still have the old Cargo Box Sell loader, replace it with BepInEx's `winhttp.dll`. Keep an existing working BepInEx installation.

1. Install [BepInEx 6 build 791 for Unity IL2CPP, Windows x64](https://builds.bepinex.dev/projects/bepinex_be/791/BepInEx-Unity.IL2CPP-win-x64-6.0.0-be.791%2Bb782da4.zip), [Moon Sweepers BepInEx Patcher 1.0.2](https://www.nexusmods.com/moonsweepers/mods/9) and [MoonFramework 1.0.5.2](https://www.nexusmods.com/moonsweepers/mods/41) if you don't already have them.
2. Extract the Cargo Box Sell ZIP into your Moon Sweepers game folder, alongside **MoonSweepers.exe**. The plugin goes in `BepInEx\plugins\CargoBoxSell\`.
3. Launch the game. The first startup can take longer while the patcher prepares the game files.

To find your game folder in Steam, right-click Moon Sweepers and select **Manage → Browse local files**.

Selling is available in single-player and to the co-op host. Follow MoonFramework's installation instructions for everyone in the crew.

## Configuration

After the first launch, edit `BepInEx\config\ktnyx.CargoBoxSell.cfg` with the game closed. The mod imports your old INI settings once when it creates this file.

```ini
[Controls]
Keyboard =
Gamepad =
HoldSeconds = 1
```

- Leave **Keyboard** or **Gamepad** blank to follow Interact on that device. Set a separate key or button to keep normal pickup on Interact. The config lists the available controls.
- Set either control to `Off` to disable selling on that device.
- **HoldSeconds** sets the hold time for both devices. Set it to `0` to sell with a single press.
- With `HoldSeconds = 0` and a blank binding, **selling replaces Take** on that device.

## [GitHub](https://github.com/kt-nyx/CargoBoxSell)

Released under GNU GPL v3.0 or later.

## Credits

- [BepInEx](https://github.com/BepInEx/BepInEx) and [HarmonyX](https://github.com/BepInEx/HarmonyX)
- [Moon Sweepers BepInEx Patcher](https://www.nexusmods.com/moonsweepers/mods/9) by boverson777
- [MoonFramework](https://www.nexusmods.com/moonsweepers/mods/41) by tylerun
