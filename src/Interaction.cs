// SPDX-License-Identifier: GPL-3.0-or-later
using HarmonyLib;
using MoonCleaners;
using MoonFramework;
using UnityEngine;
using UnityEngine.InputSystem;
using Binding = MoonCleaners.MoonInput.Binding;
using Button = MoonCleaners.MoonInput.PadButton;

namespace CargoBoxSell;

internal static class Interaction
{
    private static Plugin Mod => Plugin.Instance;
    // Storage also handles silos and supplies. Only arm the next Interact query when
    // this particular component draws its own ready cargo box prompt.
    [ThreadStatic] private static MoonStorageInteraction storage;
    [ThreadStatic] private static bool awaitingPress;

    [HarmonyPatch(typeof(MoonStorageInteraction), nameof(MoonStorageInteraction.Update))]
    private static class StorageUpdate
    {
        private static void Prefix(MoonStorageInteraction __instance)
        {
            storage = Mod.Ready ? __instance : null;
            awaitingPress = false;
        }

        private static void Finalizer()
        {
            storage = null;
            awaitingPress = false;
        }
    }

    [HarmonyPatch(typeof(MoonActionPromptCard), nameof(MoonActionPromptCard.Show),
        new[] { typeof(string), typeof(string), typeof(bool), typeof(float), typeof(bool) })]
    private static class BoxPrompt
    {
        // Bind by position so game parameter renames don't invalidate the hook.
        private static void Prefix(MoonActionPromptCard __instance, string __0, ref string __1,
                                   bool __2, ref float __3)
        {
            if (storage is null || !Mod.Ready) return;
            awaitingPress = false;
            string title = __1;
            float progress = __3;
            try
            {
                UpdatePrompt(__instance, __0, ref title, __2, ref progress);
                __1 = title;
                __3 = progress;
            }
            catch (Exception error)
            {
                awaitingPress = false;
                Mod.Disable("cargo prompt", error);
            }
        }

        private static void UpdatePrompt(MoonActionPromptCard __instance, string key, ref string title,
                                         bool ready, ref float progress)
        {
            var self = storage;
            if (self is null || !ready || self.AimedBox == 0 || self.prompt?.Pointer != __instance.Pointer
                || MoonCrew.Joined || !Moon.IsAuthority) return;
            awaitingPress = true;
            bool controller = MoonInput.UsingGamepad;
            int control = controller ? Mod.Pad : Mod.Key;
            if (control == Controls.Off) return;
            string custom = "";
            if (control != Controls.Follow)
            {
                custom = controller ? MoonInput.PadLabel((Button)control) : Mod.KeyLabel;
                if (controller && string.IsNullOrEmpty(custom)) custom = ((Button)control).ToString();
                if (Mod.Seconds == 0 && custom == key) custom = "";
            }
            title = Controls.Prompt(title, custom, Mod.Seconds, self.shownKg);
            var gesture = Mod.Gesture;
            if (Mod.Seconds > 0 && gesture.Tracking && gesture.Target.Interaction == self.Pointer
                && gesture.Target.Box == self.AimedBox && gesture.Frame + 1 == Time.frameCount)
                progress = (float)(gesture.Elapsed / Mod.Seconds);
        }
    }

    [HarmonyPatch(typeof(Binding), nameof(Binding.Pressed), MethodType.Getter)]
    private static class InteractPress
    {
        private static void Postfix(Binding __instance, ref bool __result)
        {
            var self = storage;
            if (!awaitingPress || self is null || !Mod.Ready) return;
            try
            {
                if (__instance.Pointer != MoonInput.Interact.Pointer) return;
                awaitingPress = false;
                bool vanilla = __result;
                // Once processing starts, never fall through to Take on an ambiguous sale.
                __result = false;
                __result = HandleInput(self, __instance, vanilla);
            }
            catch (Exception error)
            {
                awaitingPress = false;
                Mod.Disable("cargo input or sale", error);
            }
        }
    }

    private static bool KeyboardState(Binding binding, int state)
    {
        if (Mod.Key == Controls.Follow) return binding.Keys(state);
        if (Mod.Key == Controls.Off) return false;
        var keyboard = MoonInput.PlayKeyboard;
        return keyboard != null && Binding.State(keyboard.get_Item((Key)Mod.Key), state);
    }

    private static bool HandleInput(MoonStorageInteraction self, Binding binding, bool vanilla)
    {
        var walker = self.walker;
        var world = walker?.world;
        int box = self.AimedBox;
        var gesture = Mod.Gesture;
        if (world == null || box == 0 || walker.TestControlsActive || !Application.isFocused
            || Cursor.lockState != CursorLockMode.Locked || Time.timeScale <= 0 || MoonInput.Typing
            || world.LockerWaiting || world.GuestCopy)
        {
            gesture.Cancel();
            return vanilla;
        }

        if (Mod.Seconds == 0 && Mod.Key == Controls.Follow && Mod.Pad == Controls.Follow)
        {
            if (vanilla) Mod.Sell(self, world, box);
            return false;
        }

        Button interact = binding.Pad;
        Button button = Mod.Pad == Controls.Follow ? interact : (Button)Mod.Pad;
        bool keyDown = KeyboardState(binding, 0);
        bool padDown = button != Button.None && (button == interact ? binding.PadPressed : MoonInput.Pressed(button));
        if (!keyDown && !padDown && (vanilla || !gesture.Tracking))
        {
            gesture.Cancel();
            return vanilla;
        }

        bool keyboard = keyDown || (!padDown && gesture.Target.Button == 0);
        var target = new Target(self.Pointer, world.Pointer, box, keyboard ? 0 : (int)button);
        bool held = Mod.Seconds > 0 && (keyboard ? KeyboardState(binding, 1) :
            button == interact ? binding.PadHeld : MoonInput.Held(button));
        bool released = Mod.Seconds > 0 && !held && (keyboard ? KeyboardState(binding, 2) : MoonInput.Released(button));
        var action = gesture.Poll(target, Time.frameCount, Time.unscaledDeltaTime, Mod.Seconds,
            keyDown || padDown, held, released, vanilla);
        if (action == Decision.Sell) Mod.Sell(self, world, box);
        return action == Decision.Pickup;
    }
}
