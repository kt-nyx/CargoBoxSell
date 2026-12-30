// SPDX-License-Identifier: GPL-3.0-or-later
using BepInEx;
using BepInEx.Unity.IL2CPP;

// Only copied into the isolated test directory. Never ship in the plugin ZIP.
[BepInPlugin("ktnyx.CargoBoxSell.Probe", "Cargo Box Sell Probe", "1.0.0")]
public sealed class Probe : BasePlugin
{
    public override void Load()
    {
        string marker = Environment.GetEnvironmentVariable("CARGO_BOX_TEST_ROOT");
        if (marker == null || !Path.GetFullPath(Paths.GameRootPath).Equals(marker, StringComparison.OrdinalIgnoreCase))
            return;
        IL2CPPChainloader.Instance.Finished += () =>
        {
            try
            {
#if SMOKE
                Smoke.Run();
#endif
                File.WriteAllText(Path.Combine(marker, "passed"), "OK");
                Environment.Exit(0);
            }
            catch (Exception ex)
            {
                Log.LogError(ex);
                Environment.Exit(1);
            }
        };
    }
}
