# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the last tested build with the public Steam branch."""
import json
from pathlib import Path
from urllib.request import urlopen

ROOT = Path(__file__).resolve().parents[1]
APP = "5335510"


def public_build():
    with urlopen(f"https://api.steamcmd.net/v1/info/{APP}", timeout=30) as response:
        app = json.load(response)["data"][APP]
    build = int(app["depots"]["branches"]["public"]["buildid"])
    if build <= 0 or app["common"]["name"] != "Moon Sweepers":
        raise ValueError("Unexpected Steam metadata")
    return build


if __name__ == "__main__":
    tested = json.loads((ROOT / "release.json").read_text())["steamBuild"]
    public = public_build()
    print(json.dumps(dict(tested=tested, public=public, pending=public != tested)))
