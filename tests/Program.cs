// SPDX-License-Identifier: GPL-3.0-or-later
using CargoBoxSell;
using static CargoBoxSell.Decision;
using static CargoBoxSell.Controls;

static void Check(bool ok, [System.Runtime.CompilerServices.CallerArgumentExpression("ok")] string? expression = null)
{
    if (!ok) throw new Exception("Failed: " + expression);
}

Check(ControlName("", false) == "Interact" && ControlName("Interact", true) == "Interact");
Check(ControlName("k", false) == "K" && ControlName("0", false) == "Digit0");
for (int i = 1; i <= 12; i++) Check(ControlName($"f{i}", false) == $"F{i}");
Check(ControlName("rb", true) == "RB" && ControlName("Y", true) == "Y");
Check(ControlName("Off", false) == "Off" && ControlName("off", true) == "Off");
Check(ControlName("K1", false) == "" && ControlName("unknown", true) == "");
Check(Seconds("0") == 0 && Seconds("0.00") == 0 && Seconds("1.5") == 1.5f);
foreach (string bad in new[] { "", " ", "bad", "0s", "-1", "NaN", "inf", "1e-100" })
    Check(Seconds(bad) == 1);
var legacy = LegacySettings(new[] { "[Controls]", "; Keyboard=F1", "Keyboard=K", " Gamepad = RB", "HoldSeconds=0.5", "[Other]", "Gamepad=Off" });
Check(legacy["Keyboard"] == "K" && legacy["Gamepad"] == "RB" && Seconds(legacy["HoldSeconds"]) == 0.5f);
Console.WriteLine("Controls and settings import passed.");

foreach (int device in new[] { 0, 4, 6 })
foreach (bool shared in new[] { true, false })
{
    var g = new Gesture();
    var target = new Target(IntPtr.Zero, IntPtr.Zero, 42, device);
    Decision Step(int frame, bool down, bool held, float seconds = 1f, float delta = .05f) =>
        g.Poll(target, frame, delta, seconds, down, held, !held, shared && down);
    Check(Step(1, true, false) == (shared ? Pickup : None));
    Check(Step(2, true, true) == None);
    Check(Step(3, false, false) == (shared ? Pickup : None));
    for (int i = 4; i < 24; i++) Check(Step(i, i == 4, true) == None);
    Check(Step(24, false, true) == Sell);
    Check(Step(25, false, true) == None && Step(26, false, false) == None);
    Check(Step(27, true, false, 0) == Sell && Step(28, false, true, 0) == None);
    Check(Step(29, true, true, 0) == Sell && Step(30, false, false, 0) == None);
    Check(Step(31, true, true) == None && Step(32, false, true, 1f, 5f) == None);
    target = target with { Box = 43 };
    Check(Step(33, false, true) == None && !g.Tracking);
    Check(Step(34, true, true) == None && Step(36, false, false) == None);
    Check(Step(37, true, true) == None);
    target = target with { Button = 10 };
    Check(Step(38, false, false) == None && !g.Tracking);
}
Console.WriteLine("Shared and custom controls, holds, taps, cancellation and instant sales passed.");

const string title = "Take cargo · 9 kg";
Check(Prompt(title, "", 1, 9) == title + "\nHold to sell");
Check(Prompt(title, "K", 1.5f, 9) == title + "\nHold K to sell");
Check(Prompt(title, "RB", 0, 9) == title + "\nRB to sell");
Check(Prompt(title, "", 0, 9) == "Sell cargo · 9 kg");
Check(Prompt("Prendre  ·  18,5 kg", "", 0, 18.5) == "Sell cargo  ·  18,5 kg");
Check(Prompt("Pickup", "", 0, 18.5) == "Sell cargo · 18.5 kg");
Console.WriteLine("Prompts and native weight separators passed.");

double[] cargo = { 1.5, 40, 0, 18.125, 0, 1200.25, .125 };
var original = cargo.ToArray();
int commits = 0;
Result Transfer(double stored, int reject = -1, double missing = 0)
{
    double sum = 0;
    return Station.Transfer(cargo, stored, (index, kg) =>
    {
        Check(kg > 0 && cargo[index] == kg);
        sum += kg;
        return index != reject;
    }, () => sum - missing, () => { Check(sum == 1260 && cargo[5] == 1200.25); commits++; });
}
Check(Transfer(999999) == Result.Full);
Check(Transfer(0, 5) == Result.Refused && Transfer(0, missing: 1) == Result.Refused);
Check(cargo.SequenceEqual(original) && commits == 0);
foreach (bool duringCommit in new[] { false, true })
{
    int attempts = 0;
    try
    {
        Station.Transfer(cargo, 0, (_, _) => duringCommit ? true : throw new MissingMethodException(), () => original.Sum(),
            () => { attempts++; throw new MissingMethodException(); });
        Check(false);
    }
    catch (MissingMethodException)
    {
        Check(cargo.SequenceEqual(original) && attempts == (duringCommit ? 1 : 0));
    }
}
Check(Transfer(0) == Result.Ok && commits == 1 && cargo.All(n => n == 0));
Check(Transfer(0) == Result.Invalid);
cargo[2] = -1;
Check(Transfer(0) == Result.Invalid);
cargo[2] = double.NaN;
Check(Transfer(0) == Result.Invalid && commits == 1);
Array.Resize(ref cargo, 50);
cargo[2] = 2;
cargo[49] = 3;
Check(Transfer(0, 49) == Result.Refused && cargo[2] == 2 && cargo[49] == 3 && commits == 1);
Console.WriteLine("Mixed contents, extended slots, full station, partial refusal and duplicate sales passed.");
