# SPDX-License-Identifier: GPL-3.0-or-later
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import release
import nexus_release_metadata as nexus


class ReleaseTests(unittest.TestCase):
    def test_no_update_does_not_build(self):
        tested = json.loads(release.MANIFEST.read_text())["steamBuild"]
        with patch.object(release, "public_build", return_value=tested), patch.object(release, "installed") as local:
            release.prepare(None)
            local.assert_not_called()

    def test_pending_steam_update(self):
        tested = json.loads(release.MANIFEST.read_text())["steamBuild"]
        with patch.object(release, "public_build", return_value=tested + 1), patch.object(release, "installed", return_value=(tested, "1.0")):
            with self.assertRaisesRegex(ValueError, "Waiting for Steam"):
                release.prepare(None)

    def test_build_failure_never_advances_manifest(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            project, notes, manifest = root / "project", root / "notes", root / "release"
            project.write_text("<Project><PropertyGroup><Version>0.1.2</Version></PropertyGroup></Project>")
            notes.write_text("## Version 0.1.2\n")
            original = '{"steamBuild": 100, "version": "0.1.2"}'
            manifest.write_text(original)
            with patch.multiple(release, PROJECT=project, NOTES=notes, MANIFEST=manifest,
                                public_build=lambda: 101, installed=lambda _: (101, "1.2.0")), \
                 patch("release.subprocess.run", side_effect=RuntimeError("failed")):
                with self.assertRaisesRegex(RuntimeError, "failed"):
                    release.prepare(None)
                self.assertEqual(original, manifest.read_text())
                self.assertEqual("0.1.3", release.version())
                self.assertIn("1.2.0", notes.read_text())

    def test_nexus_identity_and_duplicates(self):
        mod = dict(id="46273977647329", game_scoped_id="225", version="0.6.0", main_file_version=dict(id="100"))
        current = dict(id="100", file=dict(id="77"), game_scoped_id="98", position="1", category="main", version="0.6.0")
        responses = {
            "/v3/games/moonsweepers/mods/225": dict(data=mod),
            "/v3/mod-file-versions/100": dict(data=current),
            "/v3/mod-files/77/versions": dict(data=dict(versions=[current])),
            "/v1/games/moonsweepers/mods/225/files/98.json": dict(file_id="98", description="Keep<br />instructions"),
        }
        read = responses.__getitem__
        snapshot = nexus.prepare("0.6.1", read)
        self.assertEqual("77", snapshot["file_id"])
        self.assertEqual("Keep\ninstructions", snapshot["description"])
        for duplicate in ("0.5.9", "0.6.0"):
            with self.assertRaises(ValueError):
                nexus.prepare(duplicate, read)
        mod["game_scoped_id"] = "2"
        with self.assertRaises(ValueError):
            nexus.prepare("0.6.1", read)


    def test_nexus_primary_still_processing(self):
        def read(path):
            if path.endswith("/225"):
                return dict(data=dict(version="0.6.1", main_file_version=None))
            return dict(data={})

        with self.assertRaisesRegex(ValueError, "does not point"):
            nexus.verify(dict(next_version="0.6.1"), "100", read)


    def test_rehearsal_and_new_build_checks(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            project, notes, manifest = root / "project", root / "notes", root / "release"
            project.write_text("<Project><PropertyGroup><Version>1.3.9</Version></PropertyGroup></Project>")
            notes.write_text("# Cargo Box Sell\n\n## Version 1.3.9\n")
            manifest.write_text('{"steamBuild": 100, "version": "1.3.9"}')
            candidate = root / "candidate"
            record = dict(version="1.3.10", steamBuild=100, gameVersion="1.2.3", sha256="fake")
            candidate.write_text(json.dumps(record))
            with patch.multiple(release, PROJECT=project, NOTES=notes, MANIFEST=manifest,
                                public_build=lambda: 100, checksum=lambda: "tested", verify=lambda: None):
                with self.assertRaisesRegex(ValueError, "already released"):
                    release.accept_candidate(candidate, 100, False)
                with self.assertRaisesRegex(ValueError, "no longer matches"):
                    release.accept_candidate(candidate, 101, True)
                with self.assertRaisesRegex(ValueError, "Unexpected release record"):
                    release.accept_candidate(candidate, 100, True)
                self.assertEqual(json.loads(manifest.read_text())["version"], "1.3.9")
                record["sha256"] = "tested"
                candidate.write_text(json.dumps(record))
                release.accept_candidate(candidate, 100, True)
                self.assertEqual(json.loads(manifest.read_text()), record)
                self.assertEqual(notes.read_text().count("## Version 1.3.10"), 1)
