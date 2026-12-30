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

## Automatic Steam updates

The [Steam updates workflow](https://github.com/kt-nyx/CargoBoxSell/actions/workflows/update.yml) checks the public Steam branch every six hours. An unchanged build stops after the metadata check. Everything runs on GitHub-hosted runners. The maintainer's PC and Steam library can be offline.

1. A Windows runner downloads the public Windows depot for Steam app 5335510. The Steam client confirms the public build number against the initial metadata check. The runner also downloads BepInEx, ModEngine and MoonFramework and checks their SHA-256 hashes.
2. The workflow increments the plugin patch version, adds release notes and regenerates the game references from the downloaded build. It compiles the DLL, runs offline tests and starts an isolated copy of Moon Sweepers with the packaged plugin. The probe checks all three hooks, the Interact binding, cargo slots, cargo and silo prompts and the wallet formatter. It exits before loading a world.
3. A separate Linux runner receives only the mod ZIP and release record. It recreates the source changes from the previous version, compares the checksum, inspects the ZIP and checks Steam again. If main has moved or any check fails, the release stops.
4. A passing new build gets a Git commit, tag and GitHub release. The workflow calls the Nexus workflow directly because a release made with GitHub's own token does [not normally trigger another workflow](https://docs.github.com/en/actions/how-tos/write-workflows/choose-when-workflows-run/trigger-a-workflow).

Compatible changes are handled by rebuilding against the new game types. If the game removes functions or changes behavior, the checks may fail and require a source or dependency update. The tests cannot verify a real sale or save and reload. Inspect failed runs in Actions before retrying. No game files, Steam sessions or dependency archives belong in the release.

## Credentials and maintenance

- Restrict the GitHub environment `steam-build` to the `main` branch. Use a dedicated Steam account that owns Moon Sweepers when possible. A Steam session can access other games owned by the account.
- For initial setup or an expired session, run `dotnet run --project tools/SteamLogin -c Release` on Windows with the .NET 10 SDK and GitHub CLI signed in. Approve the QR code with Steam Guard. The helper sends the new account name and session directly to the environment secrets `STEAM_ACCOUNT` and `STEAM_REFRESH_TOKEN` in kt-nyx/CargoBoxSell. It never needs the Steam password. Revoke the session through Steam if access is no longer needed.
- The [Steam session workflow](https://github.com/kt-nyx/CargoBoxSell/actions/workflows/steam-session.yml) reads the login expiry daily. During the last 30 days it asks Steam for renewal every day until Steam issues a replacement. Steam can refuse renewal or revoke a session. If that happens, use the QR sign-in above.
- To store a renewed session, set `STEAM_SECRET_WRITER` in the same environment to a fine-grained GitHub token restricted to CargoBoxSell with Environments read/write and required Metadata read access. Before requesting renewal the job creates and deletes a temporary `STEAM_RENEWAL_PROBE` secret to check access. Manual runs outside the renewal window test GitHub write access and Steam login without requesting rotation.
- The repository secret `NEXUSMODS_API_KEY` needs download access to the two Nexus dependencies and permission to update Moon Sweepers mod 225. If a dependency changes, review the new release and update its file ID and checksum in `scripts/dependencies.ps1`.
- GitHub can [disable scheduled workflows after 60 days of inactivity](https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows#schedule). The [daily activity check](https://github.com/kt-nyx/CargoBoxSell/actions/workflows/keepalive.yml) makes an empty commit when the latest commit on `main` is at least 50 days old. Any new commit restarts the count. The check runs independently of Steam and leaves all files and releases unchanged.

## Testing and recovery

Use **Actions → Steam updates → Run workflow** with publishing unchecked to rehearse the entire build on the current game version. This leaves main, release tags and Nexus untouched. Checking the publishing option still requires a newer Steam build.

For local reproduction, use Python 3.11+ and PowerShell 7.4+ in a clean checkout. Run `python scripts/steam.py` to check the public version or `./scripts/check-game.ps1 -GameDir 'D:\SteamLibrary\steamapps\common\Moon Sweepers'` to run the isolated test on an installed game.

The Nexus workflow checks the tag, ZIP and changelog before updating the primary download. It preserves the file description and moves the previous file to Old versions. If verification times out after upload, check the public page. Use the two Nexus version IDs in the Nexus workflow's manual form to verify the existing upload without posting a second copy. If only the GitHub release exists, use the Nexus publish option after confirming that its tag still points to main.
