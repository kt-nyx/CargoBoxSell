// SPDX-License-Identifier: GPL-3.0-or-later
using MoonCleaners;
using MoonFramework;
using UnityEngine;
using Money = Il2CppSystem.Decimal;

namespace CargoBoxSell;

internal static class Sale
{
    public static string Execute(MoonStorageInteraction self, MoonWorld world, int id)
    {
        if (!Moon.IsAuthority || MoonCrew.Joined || world.GuestCopy)
            return "Only the host can sell cargo boxes.";
        var save = world.PendingSave;
        if (save == null || save.IsFaulted || world.saveHalted || world.Legacy ||
            world.LockerWaiting || world.IsRestoringRendering)
            return "Sale unavailable. Cargo box unchanged.";

        var player = self.inventory?.playerId;
        if (player == null || self.AimedBox != id || !(world.RecoveryBoxKilograms(id) > 0)
            || !world.recoveryBoxes.TryGetValue(id, out var box) || box == null || box.id != id)
            return "Cargo box unavailable.";

        float reach = world.CanisterReach(player);
        var relative = self.transform.position - world.transform.position;
        if (!float.IsFinite(reach) || reach <= 0 || !(Vector3.Distance(relative, box.position) <= reach))
            return "Move closer to the cargo box.";

        var kg = box.kg;
        if (kg == null || kg.Length < (int)MoonCargo.GlassPanels + 1 || kg.Length > 256)
            return "Unknown cargo layout. Sale cancelled.";

        // Require a complete quote for every nonempty slot before committing anything.
        MoonWorld.StationCredit credit = default;
        Money value = default;
        bool Quote(int index, double mass)
        {
            var cargo = (MoonCargo)index;
            if (!Enum.IsDefined(cargo) && Moon.CargoOf(cargo) == null) return false;
            if (!world.QuoteStationCredit(player, cargo, mass, ref credit)) return false;
            value += world.SaleWorth(player, cargo, mass);
            return true;
        }

        var result = Station.Transfer(kg.AsSpan(), world.StoredStationKilograms, Quote,
            () => credit.sold, () => world.CommitStationCredit(player, credit));
        if (result != Result.Ok)
            return result == Result.Full ? "Station full. Cargo box unchanged."
                                         : "Station refused cargo. Cargo box unchanged.";

        // The station has already been credited. Even if client notification
        // fails, request a save and let the outer guard prevent another sale.
        try
        {
            world.ApplyCrewBox(box);
            MoonCrewSession.BoxChanged(world, box);
        }
        finally { world.RequestSave(); }
        self.prompt?.Hide();
        return $"Cargo box sold (${MoonPlayerHud.FormatWalletBalance(value)})";
    }
}
