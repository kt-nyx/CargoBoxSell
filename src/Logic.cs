// SPDX-License-Identifier: GPL-3.0-or-later
using System.Globalization;

namespace CargoBoxSell;

internal static class Controls
{
    public const int Follow = -1;
    public const int Off = 0;
    public static readonly string[] Buttons =
        { "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Menu", "View", "LS", "RS", "Up", "Down", "Left", "Right" };

    public static string ControlName(string name, bool gamepad)
    {
        var s = name.Trim().ToUpperInvariant();
        if (s is "" or "INTERACT") return "Interact";
        if (s == "OFF") return "Off";
        if (gamepad)
            return Array.Find(Buttons, b => b.Equals(s, StringComparison.OrdinalIgnoreCase)) ?? "";
        if (s.Length == 1 && s[0] is >= 'A' and <= 'Z') return s;
        if (s.Length == 1 && s[0] is >= '0' and <= '9') return "Digit" + s;
        for (int i = 1; i <= 12; i++)
            if (s == $"F{i}") return s;
        return "";
    }

    public static float Seconds(string value)
    {
        if (!float.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out float n)
            || !float.IsFinite(n) || n < 0) return 1;
        // An underflowed positive number must not enable instant sales.
        if (n == 0 && value.Split('e', 'E')[0].Any(c => c is >= '1' and <= '9')) return 1;
        return n;
    }

    public static Dictionary<string, string> LegacySettings(IEnumerable<string> lines)
    {
        var settings = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        bool controls = false;
        foreach (string raw in lines)
        {
            string line = raw.Trim();
            if (line.StartsWith('[')) controls = line.Equals("[Controls]", StringComparison.OrdinalIgnoreCase);
            int split = line.IndexOf('=');
            if (controls && split > 0 && line[0] is not (';' or '#'))
                settings[line[..split].Trim()] = line[(split + 1)..].Trim();
        }
        return settings;
    }

    public static string Prompt(string original, string custom, float seconds, double kg)
    {
        if (seconds > 0 || custom.Length > 0)
            return original + "\n" + (seconds > 0 ? "Hold " : "") +
                (custom.Length > 0 ? custom + " " : "") + "to sell";

        // The game draws the Interact icon separately. Keep its localized separator and weight.
        const string take = "Take cargo";
        if (original.StartsWith(take, StringComparison.Ordinal) && original.Length > take.Length)
            return "Sell cargo" + original[take.Length..];
        int i = original.LastIndexOfAny(new[] { '·', '•', '–', '—', '|', ':' });
        if (i > 0 && i + 1 < original.Length)
        {
            while (i > 0 && char.IsWhiteSpace(original[i - 1])) i--;
            return "Sell cargo" + original[i..];
        }
        int digit = original.IndexOfAny("0123456789".ToCharArray());
        return digit >= 0 ? "Sell cargo " + original[digit..] : $"Sell cargo · {kg:G8} kg";
    }
}

internal enum Decision { None, Pickup, Sell }
internal readonly record struct Target(IntPtr Interaction, IntPtr World, int Box, int Button);

internal sealed class Gesture
{
    public Target Target { get; private set; }
    public int Frame { get; private set; }
    public double Elapsed { get; private set; }
    public bool Tracking { get; private set; }
    private bool pickupOnTap;

    public void Cancel() => Tracking = false;

    public Decision Poll(Target target, int frame, float delta, float seconds, bool down, bool held,
                         bool released, bool shared)
    {
        if (seconds == 0)
        {
            Cancel();
            return down ? Decision.Sell : Decision.None;
        }
        if (target != Target || frame != Frame + 1) Cancel();
        Frame = frame;
        if (down)
        {
            Target = target;
            Tracking = true;
            pickupOnTap = shared;
            Elapsed = 0;
        }
        if (!Tracking) return Decision.None;
        if (!held)
        {
            Cancel();
            return pickupOnTap && released ? Decision.Pickup : Decision.None;
        }
        if (!down && delta > 0) Elapsed += Math.Min(delta, 0.1f);
        if (Elapsed < seconds) return Decision.None;
        Cancel();
        return Decision.Sell;
    }
}

internal enum Result { Ok, Invalid, Full, Refused }

internal static class Station
{
    public static Result Transfer(Span<double> kg, double stored, Func<int, double, bool> quote,
                                  Func<double> quotedMass, Action commit)
    {
        double total = 0;
        foreach (double mass in kg)
        {
            if (!double.IsFinite(mass) || mass < 0) return Result.Invalid;
            total += mass;
        }
        if (!double.IsFinite(stored) || stored < 0 || !double.IsFinite(total) || total <= 1e-8)
            return Result.Invalid;
        if (total > 1_000_000d - stored) return Result.Full;
        for (int i = 0; i < kg.Length; i++)
            if (kg[i] > 0 && !quote(i, kg[i])) return Result.Refused;
        if (quotedMass() != total) return Result.Refused;

        commit();
        kg.Clear();
        return Result.Ok;
    }
}
