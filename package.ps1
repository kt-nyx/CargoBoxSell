# SPDX-License-Identifier: GPL-3.0-or-later
[CmdletBinding()]
param([Parameter(Mandatory = $true)][string]$GameDir)

$ErrorActionPreference = 'Stop'
$GameDir = (Resolve-Path -LiteralPath $GameDir).Path
dotnet build --no-incremental "$PSScriptRoot\src\CargoBoxSell.csproj" -c Release "-p:GameDir=$GameDir"
if ($LASTEXITCODE) { throw 'Plugin build failed.' }
dotnet run --project "$PSScriptRoot\tests\Tests.csproj" -c Release
if ($LASTEXITCODE) { throw 'Tests failed.' }

$plugin = "$PSScriptRoot\src\bin\Release\net6.0\CargoBoxSell.dll"
$version = [Reflection.AssemblyName]::GetAssemblyName($plugin).Version.ToString(3)
$dist = [IO.Directory]::CreateDirectory("$PSScriptRoot\dist")
$destination = Join-Path $dist.FullName "CargoBoxSell-$version.zip"

# Only the plugin and its documentation belong in the release. Never bundle
# the player's config, BepInEx, game assemblies or a replacement loader.
Add-Type -AssemblyName System.IO.Compression.FileSystem
$files = [ordered]@{
    'CargoBoxSell.dll' = $plugin
    'README.md' = "$PSScriptRoot\README.md"
    'LICENSE.txt' = "$PSScriptRoot\LICENSE"
}
$stream = [IO.File]::Create($destination)
try {
    $zip = [IO.Compression.ZipArchive]::new($stream, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($item in $files.GetEnumerator()) {
            $entry = $zip.CreateEntry("BepInEx/plugins/CargoBoxSell/$($item.Key)")
            $entry.LastWriteTime = [DateTimeOffset]::UnixEpoch.AddYears(30)
            $target = $entry.Open()
            try {
                $source = [IO.File]::OpenRead($item.Value)
                try { $source.CopyTo($target) } finally { $source.Dispose() }
            } finally { $target.Dispose() }
        }
    } finally { $zip.Dispose() }
} finally { $stream.Dispose() }
Get-FileHash -LiteralPath $destination
