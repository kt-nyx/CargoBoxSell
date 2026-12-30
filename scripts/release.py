# SPDX-License-Identifier: GPL-3.0-or-later
"""Prepare against a verified Steam download, then verify the exact same archive in CI."""
import argparse
import hashlib
import json
import re
import subprocess
import xml.etree.ElementTree as ET
from pathlib import Path
from zipfile import ZipFile

from steam import ROOT, public_build
from nexus_release_metadata import release_changelog

PROJECT = ROOT / "src/CargoBoxSell.csproj"
MANIFEST = ROOT / "release.json"
NOTES = ROOT / "CHANGELOG.md"


def version():
    value = ET.parse(PROJECT).findtext("PropertyGroup/Version")
    if not re.fullmatch(r"\d+\.\d+\.\d+", value):
        raise ValueError("Invalid project version")
    return value


def archive():
    return ROOT / "dist" / f"CargoBoxSell-{version()}.zip"


def checksum():
    return hashlib.sha256(archive().read_bytes()).hexdigest()


def verify():
    manifest = json.loads(MANIFEST.read_text())
    if version() != manifest["version"] or checksum() != manifest["sha256"]:
        raise ValueError("Archive does not match the tested release")
    release_changelog(NOTES, version())
    prefix = "BepInEx/plugins/CargoBoxSell/"
    with ZipFile(archive()) as package:
        expected = [prefix + n for n in ("CargoBoxSell.dll", "LICENSE.txt", "README.md")]
        if sorted(package.namelist()) != expected or package.testzip():
            raise ValueError("Unexpected archive contents")
        if not package.read(expected[0]).startswith(b"MZ"):
            raise ValueError("Missing plugin")
        for entry, source in zip(expected[1:], ("LICENSE", "README.md")):
            if package.read(entry) != (ROOT / source).read_bytes():
                raise ValueError("Documentation differs from source")
    print(f"Verified {archive().name} for Steam build {manifest['steamBuild']}")


def installed(game):
    text = (game.parents[1] / "appmanifest_5335510.acf").read_text(encoding="utf-8-sig")
    values = dict(re.findall(r'"(\w+)"\s+"(\d+)"', text))
    build = int(values["buildid"])
    if values["appid"] != "5335510" or values["StateFlags"] != "4" or int(values["TargetBuildID"]) != build:
        raise ValueError("Steam update incomplete")
    return build, game_version_of(game)


def game_version_of(game):
    info = json.loads((game / "MoonSweepers_Data/StreamingAssets/MoonDiagnostics.json").read_bytes())
    if not re.fullmatch(r"\d+(?:\.\d+){1,3}", info["version"]):
        raise ValueError("Unexpected game version")
    return info["version"]


def next_version(last, build, game_version):
    old = last["version"]
    base, patch = old.rsplit(".", 1)
    new = f"{base}.{int(patch) + 1}"
    if version() == old:
        project = PROJECT.read_text()
        PROJECT.write_text(project.replace(f"<Version>{old}</Version>", f"<Version>{new}</Version>"), newline="\n")
        notes = NOTES.read_text(encoding="utf-8")
        entry = f"## Version {new}\n\n- Updated for Moon Sweepers {game_version} (Steam build {build}).\n\n"
        NOTES.write_text(notes.replace("## Version ", entry + "## Version ", 1), encoding="utf-8", newline="\n")
    if version() != new:
        raise ValueError("Unexpected version in working tree")
    release_changelog(NOTES, new)
    return new


def prepare(game, downloaded=None, rehearsal=False):
    last = json.loads(MANIFEST.read_text())
    build = public_build()
    if build == last["steamBuild"] and not rehearsal:
        print("Already tested this Steam build.")
        return
    if build < last["steamBuild"]:
        raise ValueError("Refusing to publish against an older build")

    def identity():
        if downloaded is not None:
            return downloaded, game_version_of(game)
        return installed(game)

    local, game_version = identity()
    if local != build:
        raise ValueError(f"Waiting for Steam build {build}. Installed build is {local}.")
    new = next_version(last, build, game_version)
    subprocess.run(["pwsh", "-NoProfile", "-File", ROOT / "scripts/check-game.ps1", "-GameDir", game], check=True)
    if identity() != (build, game_version) or public_build() != build:
        raise ValueError("Steam changed while testing")
    result = dict(version=new, steamBuild=build, gameVersion=game_version, sha256=checksum())
    MANIFEST.write_text(json.dumps(result, indent=2) + "\n", newline="\n")
    verify()


def accept_candidate(path, expected, rehearsal):
    # Reconstruct the only source changes allowed in an automatic release.
    # The build runner supplies only a ZIP and numeric version metadata.
    last = json.loads(MANIFEST.read_text())
    candidate = json.loads(path.read_text())
    if expected != public_build() or expected < last["steamBuild"]:
        raise ValueError("Candidate no longer matches Steam")
    if expected == last["steamBuild"] and not rehearsal:
        raise ValueError("This build was already released")
    game = candidate["gameVersion"]
    if not re.fullmatch(r"\d+(?:\.\d+){1,3}", game):
        raise ValueError("Invalid Moon Sweepers version")
    new = next_version(last, expected, game)
    result = dict(version=new, steamBuild=expected, gameVersion=game, sha256=checksum())
    if candidate != result:
        raise ValueError("Unexpected release record")
    MANIFEST.write_text(json.dumps(result, indent=2) + "\n", newline="\n")
    verify()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prepare", type=Path, metavar="GAME_DIR")
    parser.add_argument("--steam-build", type=int)
    parser.add_argument("--candidate", type=Path)
    parser.add_argument("--rehearsal", action="store_true")
    args = parser.parse_args()
    if args.prepare:
        prepare(args.prepare.resolve(), args.steam_build, args.rehearsal)
    elif args.candidate:
        accept_candidate(args.candidate, args.steam_build, args.rehearsal)
    else:
        verify()
