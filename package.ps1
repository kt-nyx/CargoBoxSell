# SPDX-License-Identifier: GPL-3.0-or-later
[CmdletBinding()]
param([string] $LoaderArchive)

$ErrorActionPreference = 'Stop'
$version = '0.5.0'
$loaderUrl = 'https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/v10.1.4/Ultimate-ASI-Loader-NoPDB_x64.zip'
$archiveHash = 'D16E0FCCF13B92C07BAF41EF5B3394A085A03027F07186A1FC44085C574CA461'
$loaderHash = 'BADC560E509EB3DC416B9C0AA9D17541AB297FB38D2FDFAE52D9699D8C8AED1B'

& "$PSScriptRoot\build.cmd"
if ($LASTEXITCODE) { throw 'Build or tests failed.' }
if (!$LoaderArchive) {
    $LoaderArchive = "$PSScriptRoot\build\Ultimate-ASI-Loader-10.1.4-x64.zip"
    if (!(Test-Path -LiteralPath $LoaderArchive)) {
        Invoke-WebRequest -UseBasicParsing -Uri $loaderUrl -OutFile $LoaderArchive
    }
}
if ((Get-FileHash -LiteralPath $LoaderArchive).Hash -ne $archiveHash) {
    throw 'Expected Ultimate ASI Loader 10.1.4 x64 NoPDB. Check the archive checksum.'
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$loader = "$PSScriptRoot\build\winhttp.dll"
$archive = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $LoaderArchive).Path)
try {
    [IO.Compression.ZipFileExtensions]::ExtractToFile($archive.GetEntry('dinput8.dll'), $loader, $true)
} finally {
    $archive.Dispose()
}
if ((Get-FileHash -LiteralPath $loader).Hash -ne $loaderHash) { throw 'Loader checksum mismatch.' }

# List the exact files so a local config, test executable or log cannot slip into the ZIP.
$files = [ordered]@{
    'winhttp.dll' = $loader
    'CargoBoxSell.md' = "$PSScriptRoot\README.md"
    'scripts/CargoBoxSell.asi' = "$PSScriptRoot\build\CargoBoxSell.asi"
    'scripts/CargoBoxSell.ini' = "$PSScriptRoot\CargoBoxSell.ini"
    'scripts/CargoBoxSell-LICENSE.txt' = "$PSScriptRoot\LICENSE"
    'scripts/MinHook-license.txt' = "$PSScriptRoot\third_party\minhook\LICENSE.txt"
    'scripts/Ultimate-ASI-Loader-license.txt' = "$PSScriptRoot\third_party\ultimate-asi-loader\LICENSE.txt"
}
$dist = [IO.Directory]::CreateDirectory("$PSScriptRoot\dist")
$destination = Join-Path $dist.FullName "CargoBoxSell-$version.zip"
$stream = [IO.File]::Create($destination)
try {
    $zip = [IO.Compression.ZipArchive]::new($stream, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($item in $files.GetEnumerator()) {
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $item.Value, $item.Key)
        }
    } finally {
        $zip.Dispose()
    }
} finally {
    $stream.Dispose()
}
Get-FileHash -LiteralPath $destination
