# SPDX-License-Identifier: GPL-3.0-or-later
param([Parameter(Mandatory)][string]$GameDir)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

function Install-VerifiedZip([string]$Url, [string]$Digest, [string]$Name) {
    $zip = Join-Path $env:RUNNER_TEMP "$Name.zip"
    try {
        if (([Uri]$Url).Scheme -ne 'https') { throw 'HTTPS required' }
        Invoke-WebRequest -Uri $Url -OutFile $zip -MaximumRetryCount 2 -TimeoutSec 120
    } catch { throw "Download failed for $Name." }
    if ((Get-FileHash $zip).Hash -ne $Digest) { throw "Unexpected archive checksum for $Name." }
    Expand-Archive -LiteralPath $zip -DestinationPath $GameDir -Force
}

function Install-NexusFile($ModId, $FileId, $Digest, $Name) {
    $api = "https://api.nexusmods.com/v1/games/moonsweepers/mods/$ModId/files/$FileId/download_link.json"
    try {
        $links = Invoke-RestMethod $api -Headers @{ apikey = $env:NEXUSMODS_API_KEY } -MaximumRedirection 0 -TimeoutSec 30
    } catch { throw "Could not obtain $Name from Nexus. Check the Nexus key and Premium download access." }
    Install-VerifiedZip $links[0].URI $Digest $Name
}

Install-VerifiedZip 'https://builds.bepinex.dev/projects/bepinex_be/791/BepInEx-Unity.IL2CPP-win-x64-6.0.0-be.791%2Bb782da4.zip' 'bb1c510909b69522733791f3a0817a487379a52da6468a492f1c9c19b3ec6f9a' 'BepInEx'
Install-NexusFile 9 172 '70e212cabc67bf6a7b3a9858c204d32a53c818be32a78f35dc139dcf156937a2' 'ModEngine'
Install-NexusFile 41 588 '5ba153f2984303c464a2e81c90f3bd4333b04db3cc214b8f767fc34c58a8bc18' 'MoonFramework'
