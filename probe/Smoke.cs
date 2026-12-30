// SPDX-License-Identifier: GPL-3.0-or-later
using System.Reflection;
using BepInEx.Unity.IL2CPP;
using HarmonyLib;
using MoonCleaners;
using UnityEngine;

internal static class Smoke
{
    private const string Id = "ktnyx.CargoBoxSell";
    private const BindingFlags Static = BindingFlags.Static | BindingFlags.NonPublic;

    public static void Run()
    {
        var plugin = IL2CPPChainloader.Instance.Plugins[Id].Instance;
        var assembly = plugin.GetType().Assembly;
        var methods = Harmony.GetAllPatchedMethods().Where(m => Harmony.GetPatchInfo(m).Owners.Contains(Id))
            .Select(m => m.DeclaringType.Name + "." + m.Name).ToHashSet();
        if (!methods.SetEquals(new[] { "MoonStorageInteraction.Update", "MoonActionPromptCard.Show", "Binding.get_Pressed" }))
            throw new Exception("Missing cargo hooks.");
        if (MoonInput.Interact == null || new MoonBoxContents().kg.Length < (int)MoonCargo.GlassPanels + 1)
            throw new Exception("Missing Interact or cargo slots.");

        var obj = new GameObject("CargoBoxTest");
        obj.SetActive(false);
        var storage = obj.AddComponent<MoonStorageInteraction>();
        var card = new MoonActionPromptCard();
        storage.prompt = card;
        storage.AimedBox = 45;
        storage.shownKg = 9;
        var update = assembly.GetType("CargoBoxSell.Interaction+StorageUpdate");
        var show = assembly.GetType("CargoBoxSell.Interaction+BoxPrompt").GetMethod("Prefix", Static);
        object[] args = { card, "E", "Take cargo · 9 kg", true, 0f };
        update.GetMethod("Prefix", Static).Invoke(null, new object[] { storage });
        show.Invoke(null, args);
        update.GetMethod("Finalizer", Static).Invoke(null, null);
        if ((string)args[2] != "Take cargo · 9 kg\nHold to sell") throw new Exception("Missing sell prompt.");
        args[2] = "Open silo";
        show.Invoke(null, args);
        if ((string)args[2] != "Open silo") throw new Exception("Unexpected silo prompt.");
        if (MoonPlayerHud.FormatWalletBalance((Il2CppSystem.Decimal)1250) != "1.25K")
            throw new Exception("Unexpected wallet format.");
        Debug.Log($"Cargo Box Sell probe passed on {Application.version}.");
    }
}
