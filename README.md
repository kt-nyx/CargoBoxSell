# Cargo Box Sell

**Sell the entire contents of a cargo box** directly from where you're standing, without having to transfer everything into your inventory one stack at a time.

Resources are sold at their normal value, as if they were delivered to a station by conveyor.

Supports **keyboard** and **gamepad**, with configurable binds.

*It seems like DragDrop kinda vibe-coded the new inventory system and didn't think this cargo box/footlocker thing through all the way. I personally am pretty frustrated when I destroy a machine and then have to lug dust canisters from the spot one-by-one to the station. I'm sure they'll patch this soon, but for now enjoy this mini QoL patch <3*

## Usage

Look at a cargo box and use your regular **Interact** key or button. By default this is the E key or (△) / (Y) / (X).

- **Tap** to take a stack as usual.
- **Hold for 1 second** to sell everything in the box.

You can modify the config to change these binds or tap (rather than hold) to sell. See details below.

## Requirements

- [BepInEx 6 build 791](https://builds.bepinex.dev/projects/bepinex_be/791/BepInEx-Unity.IL2CPP-win-x64-6.0.0-be.791%2Bb782da4.zip) (Unity IL2CPP, Windows x64)
- [MoonSweepers BepInEx Patcher](https://www.nexusmods.com/moonsweepers/mods/9) v1.0.2 or later
- [Moon Framework](https://www.nexusmods.com/moonsweepers/mods/41) for your game version (1.1.21 for Moon Sweepers 1.1.2)

## Installation

1. Install the requirements listed above.
2. Download and extract the mod.
3. Copy the contents into your Moon Sweepers installation folder, alongside **MoonSweepers.exe**.
4. Launch the game normally.

To find your installation folder, right-click Moon Sweepers in Steam and select **Manage → Browse local files**.

**Upgrading from v0.5.1 or earlier?** Remove `scripts\CargoBoxSell.asi` and make sure you're using BepInEx's `winhttp.dll`. Leave `scripts\CargoBoxSell.ini` in place so the mod can import your settings on first launch.

The mod tries to run on newer game versions. If the sell prompt disappears after an update, check that MoonFramework supports your game version and look for **Cargo Box Sell** in `BepInEx\LogOutput.log`.

## Configuration

After the first launch, settings can be changed in `BepInEx\config\ktnyx.CargoBoxSell.cfg`.

```ini
[Controls]
# Key used to sell. Blank uses your Interact key (E by default).
Keyboard =
# Button used to sell. Blank uses your Interact button (△ / Y / X by default).
Gamepad =
# How long to hold the key or button to sell, in seconds.
HoldSeconds = 1
```

Available bindings are listed next to their respective settings in the config file.

- Setting `HoldSeconds` to `0` allows you to **sell with a single press**.
- Setting either `Keyboard` or `Gamepad` to `Off` **disables selling** for that device.
- If you set `HoldSeconds` to `0` and leave `Keyboard` or `Gamepad` blank, **selling will completely replace the normal Take action** on that device.

## [GitHub](https://github.com/kt-nyx/CargoBoxSell)

Released under GNU GPL v3.0 or later.

## Credits

- [BepInEx](https://github.com/BepInEx/BepInEx) and [HarmonyX](https://github.com/BepInEx/HarmonyX)
- [MoonSweepers BepInEx Patcher](https://www.nexusmods.com/moonsweepers/mods/9) by boverson777
- [Moon Framework](https://www.nexusmods.com/moonsweepers/mods/41) by tylerun

The standalone releases through v0.5.1 used [Ultimate ASI Loader 10.1.4](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v10.1.4) by ThirteenAG and [MinHook 1.3.4](https://github.com/TsudaKageyu/minhook/tree/v1.3.4) by Tsuda Kageyu.
