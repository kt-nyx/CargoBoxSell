# SPDX-License-Identifier: GPL-3.0-or-later
#requires -Version 7.4
param([Parameter(Mandatory)][string]$GameDir, [string]$FrameworkDir)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$game = (Resolve-Path -LiteralPath $GameDir).Path
if (!$FrameworkDir) { $FrameworkDir = "$game\BepInEx\plugins" }
$info = Get-Content "$game\MoonSweepers_Data\StreamingAssets\MoonDiagnostics.json" -Raw | ConvertFrom-Json
if (Get-Process MoonSweepers -ErrorAction SilentlyContinue) { throw 'Game running. Try again later.' }
if ($info.modified -or $info.channel -ne 'release') { throw 'Expected a release build.' }
foreach ($name in 'GameAssembly.dll','UnityPlayer.dll') {
    if ((Get-FileHash "$game\$name").Hash -ne ($info.modules | Where-Object name -eq $name).sha256) {
        throw "Game files do not match MoonDiagnostics.json ($name)"
    }
}
$stage = Join-Path ([IO.Path]::GetTempPath()) "CargoBoxSell-test-$([guid]::NewGuid())"
Write-Host "Checking Moon Sweepers $($info.version) in $stage"
$plugins = "$stage\BepInEx\plugins"
[void][IO.Directory]::CreateDirectory($plugins)
foreach ($file in 'MoonSweepers.exe','GameAssembly.dll','UnityPlayer.dll','winhttp.dll','doorstop_config.ini',
    'baselib.dll','dstorage.dll','dstoragecore.dll','MoonSweepers_Data','dotnet','BepInEx\core','BepInEx\patchers\MoonSweepers.ModEngine') {
    $dest = Split-Path "$stage\$file"
    [void][IO.Directory]::CreateDirectory($dest)
    Copy-Item -LiteralPath "$game\$file" -Destination $dest -Recurse
}
Copy-Item -LiteralPath "$FrameworkDir\MoonFramework.dll" -Destination $plugins

function Invoke-StartupTest([bool]$Smoke) {
    Write-Host "Starting isolated test (packaged plugin = $Smoke)"
    dotnet build "$root\probe\Probe.csproj" -c Release "-p:GameDir=$stage" "-p:Smoke=$Smoke" --no-incremental
    if ($LASTEXITCODE) { throw 'Probe build failed.' }
    Copy-Item "$root\probe\bin\Release\net6.0\Probe.dll" $plugins -Force
    if (Get-Process MoonSweepers -ErrorAction SilentlyContinue) { throw 'Game running.' }
    $process = Start-Process "$stage\MoonSweepers.exe" -WorkingDirectory $stage -WindowStyle Hidden -PassThru -Environment @{
        CARGO_BOX_TEST_ROOT = $stage
    } -ArgumentList '-batchmode -nographics -noUpm -logFile test.log'
    if (!$process.WaitForExit(240000)) {
        $process.Kill()
        throw 'Test startup timed out.'
    }
    Write-Host "Game process exited with code $($process.ExitCode)."
    $log = Get-Content "$stage\BepInEx\LogOutput.log" -Raw
    # On a clean install the stock generator fails on this game's metadata
    # before ModEngine supplies the real references. Only allow that recovery.
    if (!$Smoke -and $log -match 'MoonSweepers ModEngine\] Interop assemblies generated') {
        $log = $log -replace '\[Error\s*:InteropManager\] Failed to generate Il2Cpp interop assemblies: Cpp2IL.Core.Exceptions.LibCpp2ILInitializationException', ''
    }
    if ($Smoke -and (!$log.Contains("Cargo box controls ready. Moon Sweepers $($info.version).") -or
        !(Select-String -LiteralPath "$stage\test.log" -SimpleMatch "Cargo Box Sell probe passed on $($info.version)."))) {
        throw "Wrong version or missing cargo test result. Inspect $stage"
    }
    if ($process.ExitCode -or !(Test-Path "$stage\passed") -or $log -match '\[(Error|Fatal)\s*:') {
        throw "Startup failed. Inspect $stage\BepInEx\LogOutput.log"
    }
    Rename-Item "$stage\passed" -NewName "passed-$Smoke"
}

try {
    # Generate fresh references without launching a world, then test the packaged DLL.
    Invoke-StartupTest $false
    & "$root\package.ps1" -GameDir $stage
    $version = ([xml](Get-Content "$root\src\CargoBoxSell.csproj" -Raw)).Project.PropertyGroup.Version
    Expand-Archive -LiteralPath "$root\dist\CargoBoxSell-$version.zip" -DestinationPath $stage
    Invoke-StartupTest $true
    Write-Host "Startup and cargo prompt checks passed for $($info.version)."
} catch {
    # The hosted VM disappears after this job. Include startup diagnostics
    # without uploading the game directory or interpreting workflow commands.
    if ($env:GITHUB_ACTIONS -eq 'true') {
        $marker = [guid]::NewGuid().ToString()
        Write-Host "::stop-commands::$marker"
        foreach ($file in 'test.log','BepInEx\LogOutput.log','BepInEx\ErrorLog.log') {
            if (Test-Path -LiteralPath "$stage\$file") {
                Write-Host "Last lines of $file"
                Get-Content -LiteralPath "$stage\$file" -Tail 22 | ForEach-Object { Write-Host $_ }
            }
        }
        Write-Host "::$($marker)::"
    }
    throw
}
# Only remove this script's unique, disposable copy after a successful run.
$actual = (Resolve-Path -LiteralPath $stage).Path
if ($actual -eq $stage -and (Split-Path $actual -Leaf) -match '^CargoBoxSell-test-[0-9a-f-]{36}$' -and
    (Test-Path -LiteralPath "$actual\passed-True")) {
    Remove-Item -LiteralPath $actual -Recurse -Force -ErrorAction Continue
}
