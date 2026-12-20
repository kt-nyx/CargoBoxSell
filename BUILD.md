# Build Cargo Box Sell

The plugin builds without a game installation. You need Visual Studio 2022 or newer with the C++ desktop workload, MSVC and a Windows SDK. MinHook source is included.

1. Open an **x64 Native Tools Command Prompt** at the repository root.
2. Run `build.cmd`. It builds `build\CargoBoxSell.asi` and runs the offline tests. The plugin links the C++ runtime statically.
3. For a full installation ZIP, run `powershell -NoProfile -File .\package.ps1` from the same prompt. Packaging runs the build and tests, fetches the pinned loader archive on first use and verifies its SHA-256 checksum. To use an existing download, supply `-LoaderArchive C:\path\to\Ultimate-ASI-Loader-NoPDB_x64.zip`. The ZIP goes into `dist`.

The tests cover timing, input settings, prompt text, mixed cargo, refused transactions and repeat presses. They simulate station responses. For a gameplay check, use a small cargo box. Verify normal pickup, hold cancellation and a single payout after a completed sale. Check the box stays gone after a normal save and reload.

## How the mod works

The game identifies the box under the crosshair and checks whether the player can reach it. The plugin runs during MoonStorageInteraction.Update. MinHook redirects that method and two shared methods while the game is running. Only the calls to MoonActionPromptCard.Show and Binding.get_Pressed from the cargo box branch change behavior. Other prompts and inputs pass through unchanged. The sell hint goes on a second line. When Interact sells immediately, the prompt instead shows a single Sell cargo line with the original separator and weight.

The plugin checks the current box again before selling. It quotes every nonempty resource slot against one StationCredit value. Only after the station accepts the whole load does it call CommitStationCredit once, empty the box and request a normal save. The game handles automatic station payout. No physical conveyor capsules are spawned or counted as deliveries.

## Updating game support

The game compiles its C# code into native machine code using Unity IL2CPP. A game update can change both the addresses of methods and the locations of fields inside objects. The two file hashes in `src/GameBuild.h` prevent a mismatched version from loading. To support another build, verify the methods, field layout, call sites, control codes, cargo order and station accounting before replacing the hashes. The input and prompt logic is in `src/Controls.h` and `src/Logic.h`. The integration and startup checks are in `src/CargoBoxSell.cpp`.

## Third-party components

- The MinHook sources in `third_party/minhook` come from commit `c3fcafdc10146beb5919319d0683e44e3c30d537` (v1.3.4). Their original license applies.
- The separately packaged Ultimate ASI Loader is unmodified except for its filename. The loader binary is excluded from Git. Its upstream license is in `third_party/ultimate-asi-loader`.

Cargo Box Sell is licensed under GPL-3.0-or-later. Include the matching source link with each published binary. For release updates, keep the startup version, README links and package version in sync.
