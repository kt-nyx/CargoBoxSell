// SPDX-License-Identifier: GPL-3.0-or-later
using BepInEx;
using BepInEx.Unity.IL2CPP;
using HarmonyLib;
using MoonCleaners;
using MoonFramework;

namespace CargoBoxSell;

[BepInPlugin(Id, "Cargo Box Sell", Build.Version)]
[BepInDependency(FrameworkPlugin.Guid)]
[BepInProcess("MoonSweepers.exe")]
public sealed class Plugin : BasePlugin
{
    internal const string Id = "ktnyx.CargoBoxSell";
    private readonly Harmony harmony = new(Id);
    internal static Plugin Instance { get; private set; } = null!;
    internal int Key, Pad;
    internal string KeyLabel = "";
    internal float Seconds;
    internal readonly Gesture Gesture = new();

    internal bool Ready { get; private set; }
    private string gameVersion = "unknown";

    public override void Load()
    {
        Instance = this;
        try
        {
            gameVersion = UnityEngine.Application.version;
            if (File.Exists(Path.Combine(Paths.GameRootPath, "scripts", "CargoBoxSell.asi")))
            {
                Log.LogError("Remove scripts/CargoBoxSell.asi and restart to avoid duplicate sales.");
                return;
            }

            Compatibility.CheckReferences();
            Configure();
            harmony.PatchAll(typeof(Plugin).Assembly);
            Ready = true;
            Log.LogInfo($"Cargo box controls ready. Moon Sweepers {gameVersion}.");
        }
        catch (Exception error)
        {
            Disable("startup", error);
            RemovePatches();
        }
    }

    // Leave installed hooks inert if the game changes under us. Unpatching
    // from inside an active IL2CPP callback can invalidate its return path.
    internal void Disable(string operation, Exception error)
    {
        Ready = false;
        Gesture.Cancel();
        Log.LogError($"Selling disabled for this session during {operation} on Moon Sweepers {gameVersion}. " +
                     $"Check for mod and dependency updates. {error}");
    }

    private void RemovePatches()
    {
        try { harmony.UnpatchSelf(); }
        catch (Exception error) { Log.LogWarning($"Could not detach inactive hooks. {error}"); }
    }

    public override bool Unload()
    {
        Ready = false;
        Gesture.Cancel();
        RemovePatches();
        return true;
    }

    private void Configure()
    {
        var oldFile = Path.Combine(Paths.GameRootPath, "scripts", "CargoBoxSell.ini");
        bool migrate = !File.Exists(Config.ConfigFilePath) && File.Exists(oldFile);
        var old = migrate ? Controls.LegacySettings(File.ReadLines(oldFile)) : null;
        Config.SaveOnConfigSet = false;
        var keyboard = Config.Bind("Controls", "Keyboard", "",
            "Blank follows Interact. A-Z, 0-9, F1-F12 or Off to disable keyboard selling.");
        var gamepad = Config.Bind("Controls", "Gamepad", "",
            "Blank follows Interact. A B X Y LB RB LT RT Menu View LS RS Up Down Left Right or Off.");
        var hold = Config.Bind("Controls", "HoldSeconds", 1f,
            "Seconds to hold for either device. Zero sells on press and replaces Take on a shared binding.");
        if (old != null)
        {
            keyboard.Value = old.GetValueOrDefault("Keyboard", "");
            gamepad.Value = old.GetValueOrDefault("Gamepad", "");
            hold.Value = Controls.Seconds(old.GetValueOrDefault("HoldSeconds", "1"));
            Log.LogInfo("Imported controls from scripts/CargoBoxSell.ini.");
        }
        Config.SaveOnConfigSet = true;
        Config.Save();

        void Refresh(object sender, EventArgs args)
        {
            Gesture.Cancel();
            KeyLabel = keyboard.Value.Trim().ToUpperInvariant();
            Key = ReadControl(KeyLabel, false);
            Pad = ReadControl(gamepad.Value, true);
            Seconds = float.IsFinite(hold.Value) && hold.Value >= 0 ? hold.Value : 1;
        }
        Refresh(null, EventArgs.Empty);
        Config.SettingChanged += Refresh;
    }

    private int ReadControl(string name, bool gamepad)
    {
        string code = Controls.ControlName(name, gamepad);
        if (code == "Interact") return Controls.Follow;
        if (code == "Off") return Controls.Off;
        if (gamepad && Enum.TryParse<MoonInput.PadButton>(code, out var button)) return (int)button;
        if (!gamepad && Enum.TryParse<UnityEngine.InputSystem.Key>(code, out var key)) return (int)key;
        Log.LogWarning($"Invalid {(gamepad ? "gamepad" : "keyboard")} control. Selling disabled on that device.");
        return Controls.Off;
    }

    internal void Sell(MoonStorageInteraction self, MoonWorld world, int id)
    {
        string message = Sale.Execute(self, world, id);
        Log.LogInfo(message);
        try { MoonHudNotice.For(self)?.Show(message, 2.4f); }
        catch (Exception error) { Log.LogWarning($"Could not display cargo notice. {error}"); }
    }
}
