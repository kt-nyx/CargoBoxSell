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

1. Download and extract the mod.
2. Copy the contents into your Moon Sweepers installation folder, alongside **MoonSweepers.exe**.
3. Launch the game normally.

To find your installation folder, right-click Moon Sweepers in Steam and select **Manage → Browse local files**.

There are **no separate dependencies** for this mod. Ultimate ASI Loader is included in the zip, and MinHook is compiled into the mod itself.

## Configuration

Settings can be changed in **scripts\CargoBoxSell.ini**.

```text
Keyboard= [Key used to sell. Default is blank, meaning the mod will use your interact key, E by default]
Gamepad= [Button used to sell. Default is blank, meaning the mod will use your interact button, (△)/(Y)/(X) by default]
HoldSeconds= [How long the key/button must be held to sell, in seconds. Default is 1]
```

Available bindings are listed next to their respective settings in the config file.

- Setting HoldSeconds to 0 allows you to **sell with a single press.**
- Setting either Keyboard or Gamepad to Off **disables selling** for keyboard/gamepad entirely.
- If you set HoldSeconds to 0 and leave Keyboard/Gamepad blank, **selling will completely replace the normal Take action**.

## [GitHub](https://github.com/kt-nyx/CargoBoxSell)

Released under GNU GPL v3.0.

## Credits

- [Ultimate ASI Loader 10.1.4](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v10.1.4) by ThirteenAG is included in the release zip
- [MinHook 1.3.4](https://github.com/TsudaKageyu/minhook/tree/v1.3.4) by Tsuda Kageyu is compiled into the mod
