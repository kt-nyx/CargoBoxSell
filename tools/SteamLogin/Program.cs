// SPDX-License-Identifier: GPL-3.0-or-later
using System.Diagnostics;
using QRCoder;
using SteamKit2;
using SteamKit2.Authentication;

internal static class Program
{
    private const string Repo = "kt-nyx/CargoBoxSell";

    [STAThread]
    private static void Main()
    {
        ApplicationConfiguration.Initialize();
        using var window = new Form
        {
            Text = "Cargo Box Sell • Steam sign-in",
            ClientSize = new Size(500, 565), StartPosition = FormStartPosition.CenterScreen,
            MaximizeBox = false, FormBorderStyle = FormBorderStyle.FixedDialog
        };
        var instructions = new Label
        {
            Text = "Scan with Steam Guard on an account that owns Moon Sweepers. " +
                   "Approving saves a reusable Steam session to GitHub Actions for " + Repo +
                   " (steam-build). Steam access can extend to other games on this account.",
            Bounds = new Rectangle(24, 16, 452, 96), Font = new Font("Segoe UI", 10)
        };
        var qr = new PictureBox { Bounds = new Rectangle(65, 112, 370, 370), SizeMode = PictureBoxSizeMode.Zoom };
        var status = new Label { Bounds = new Rectangle(20, 488, 460, 70), TextAlign = ContentAlignment.MiddleCenter };
        window.Controls.AddRange([instructions, qr, status]);
        using var cancel = new CancellationTokenSource(TimeSpan.FromMinutes(8));
        window.FormClosed += (_, _) => cancel.Cancel();
        window.Shown += async (_, _) =>
        {
            var client = new SteamClient();
            try
            {
                status.Text = "Connecting to Steam…";
                client.Connect();
                using var timeout = new CancellationTokenSource(TimeSpan.FromSeconds(45));
                while (!client.IsConnected) await Task.Delay(100, timeout.Token);
                var session = await client.Authentication.BeginAuthSessionViaQRAsync(new AuthSessionDetails
                {
                    DeviceFriendlyName = "Cargo Box Sell GitHub Actions",
                    IsPersistentSession = true
                });
                void Draw()
                {
                    using var generator = new QRCodeGenerator();
                    using var data = generator.CreateQrCode(session.ChallengeURL, QRCodeGenerator.ECCLevel.M);
                    using var code = new PngByteQRCode(data);
                    using var stream = new MemoryStream(code.GetGraphic(7));
                    using var image = Image.FromStream(stream);
                    qr.Image?.Dispose();
                    qr.Image = new Bitmap(image);
                }
                session.ChallengeURLChanged = () => window.BeginInvoke(Draw);
                Draw();
                status.Text = "Waiting for Steam Guard approval. Close this window to cancel.";
                var login = await session.PollingWaitForResultAsync(cancel.Token);
                cancel.Token.ThrowIfCancellationRequested();
                qr.Image?.Dispose();
                qr.Image = null;
                status.Text = "Setting the two GitHub environment secrets…";
                await SetSecret("STEAM_ACCOUNT", login.AccountName);
                await SetSecret("STEAM_REFRESH_TOKEN", login.RefreshToken);
                status.Text = "GitHub confirmed both secrets. You can close this window.";
            }
            catch (Exception error)
            {
                status.Text = $"Sign-in did not complete ({error.GetType().Name}). Close and retry.";
            }
            finally { client.Disconnect(); }
        };
        Application.Run(window);
    }

    private static async Task SetSecret(string name, string value)
    {
        var start = new ProcessStartInfo("gh.exe")
        {
            ArgumentList = { "secret", "set", name, "--repo", Repo, "--env", "steam-build" },
            UseShellExecute = false, CreateNoWindow = true, RedirectStandardInput = true,
            StandardInputEncoding = new System.Text.UTF8Encoding(false)
        };
        using var gh = Process.Start(start) ?? throw new InvalidOperationException();
        await gh.StandardInput.WriteAsync(value);
        gh.StandardInput.Close();
        await gh.WaitForExitAsync();
        if (gh.ExitCode != 0) throw new InvalidOperationException("GitHub secret update failed.");
    }
}
