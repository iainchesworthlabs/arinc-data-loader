#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Self-test of the release data of the documentation site (CTest: ci.site_release).

Covers tools/docs/site_release_hook.py (the Downloads page's list of files and its markers) and tools/docs/refresh_release.py (the
conversion of GitHub's answer to release.json), and holds the committed release data and rules to what the hook accepts. It needs
neither MkDocs nor the network: the refresh is given its answer.
"""

import json
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(REPO / "tools" / "docs"))

import refresh_release  # noqa: E402
import site_release_hook as hook  # noqa: E402

REPO_URL = "https://github.com/iainchesworthlabs/arinc-data-loader"
BASE = REPO_URL + "/releases/download/v1.2.3-rc.4/"


def asset(name: str, size: int = 1234) -> dict[str, object]:
    return {"name": name, "size": size, "url": BASE + name}


def release_file(root: Path, assets: list[dict[str, object]], tag: str = "v1.2.3-rc.4", prerelease: bool = True) -> Path:
    folder = root / hook.RELEASE_DIR
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / hook.RELEASE_NAME
    path.write_text(
        json.dumps(
            {
                "tag": tag,
                "prerelease": prerelease,
                "published_at": "2026-12-09T20:32:30Z",
                "html_url": f"{REPO_URL}/releases/tag/{tag}",
                "assets": assets,
            }
        ),
        encoding="utf-8",
    )
    return path


def rules_of(*rules: dict[str, object]) -> tuple[hook.Rule, ...]:
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / hook.RULES_NAME
        path.write_text(json.dumps({"rules": list(rules)}), encoding="utf-8")
        return hook.load_rules(path)


def load(assets: list[dict[str, object]], **kwargs: object) -> hook.Release:
    with tempfile.TemporaryDirectory() as temp:
        return hook.load_release(release_file(Path(temp), assets, **kwargs))  # type: ignore[arg-type]


class Formatting(unittest.TestCase):
    def test_sizes(self) -> None:
        self.assertEqual(hook.format_size(66_536_856), "66.5 MB")
        self.assertEqual(hook.format_size(1_000_000), "1.0 MB")
        self.assertEqual(hook.format_size(558_422), "558 kB")
        self.assertEqual(hook.format_size(228), "1 kB")
        self.assertEqual(hook.format_size(0), "0 kB")

    def test_dates(self) -> None:
        self.assertEqual(hook.format_date("2026-12-09T20:32:30Z"), "9 December 2026")
        with self.assertRaises(hook.ReleaseDataError):
            hook.format_date("09/12/2026")
        with self.assertRaises(hook.ReleaseDataError):
            hook.format_date("2026-13-01T00:00:00Z")

    def test_kinds(self) -> None:
        self.assertEqual(hook.kind_of(load([], tag="v1.0.0", prerelease=False)), "final release")
        self.assertEqual(hook.kind_of(load([], tag="v1.0.0-rc.2")), "release candidate")
        self.assertEqual(hook.kind_of(load([], tag="v1.0.0-alpha.1")), "pre-release")


class Downloads(unittest.TestCase):
    RULES = (
        {"match": r"\.zip$", "platform": "Windows", "label": "Zip archive"},
        {"match": r"\.tar\.gz$", "platform": "Linux", "label": "Archive"},
        {"match": r"^qt-.*\.json$", "skip": True},
    )

    def render(self, assets: list[dict[str, object]]) -> str:
        return hook.render_downloads(load(assets), rules_of(*self.RULES))

    def test_a_file_is_a_row_with_its_size_and_signature(self) -> None:
        page = self.render([asset("a.zip", 2_500_000), asset("a.zip.asc", 228)])
        self.assertIn('<h3 id="dl-windows">Windows</h3>', page)
        self.assertIn(f'<a href="{BASE}a.zip">Zip archive</a>', page)
        self.assertIn("2.5 MB", page)
        self.assertIn(f'<a href="{BASE}a.zip.asc" aria-label="Signature for a.zip">.asc</a>', page)
        self.assertNotIn(">a.zip.asc</span>", page, "a signature is a link and not a row")

    def test_a_file_without_a_signature_says_none(self) -> None:
        self.assertIn("<td>None</td>", self.render([asset("a.zip")]))

    def test_the_groups_follow_the_order_of_the_rules_and_empty_ones_are_left_out(self) -> None:
        page = self.render([asset("b.tar.gz"), asset("a.zip")])
        self.assertLess(page.index("dl-windows"), page.index("dl-linux"))
        self.assertEqual(self.render([asset("a.zip")]).count("<section"), 1)

    def test_a_file_no_rule_fits_is_in_other_files(self) -> None:
        page = self.render([asset("README.txt")])
        self.assertIn('<h3 id="dl-other-files">Other files</h3>', page)
        self.assertIn(">README.txt</a>", page)

    def test_a_skipped_file_is_not_on_the_page_and_its_signature_goes_with_it(self) -> None:
        page = self.render([asset("qt-base.json"), asset("qt-base.json.asc"), asset("a.zip")])
        self.assertNotIn("qt-base", page)
        self.assertNotIn("Other files", page)

    def test_names_are_escaped(self) -> None:
        release = hook.Release("v1", True, "2026-12-09", REPO_URL + "/releases/tag/v1", (hook.Asset("<b>&.zip", 1, BASE + "x.zip"),))
        self.assertIn("&lt;b&gt;&amp;.zip", hook.render_downloads(release, rules_of(*self.RULES)))


class Markers(unittest.TestCase):
    def setUp(self) -> None:
        self.release = hook.describe(load([asset("a.zip")]), rules_of({"match": r"\.zip$", "platform": "Windows", "label": "Zip"}))

    def test_every_marker_is_filled(self) -> None:
        text = hook.fill("<!-- releases:version --> <!-- releases:tag --> <!-- releases:date --> <!-- releases:kind --> <!-- releases:url -->", self.release)
        self.assertEqual(text, f"1.2.3-rc.4 v1.2.3-rc.4 9 December 2026 release candidate {REPO_URL}/releases/tag/v1.2.3-rc.4")

    def test_the_downloads_marker_is_the_table(self) -> None:
        self.assertIn("<table", hook.fill("<!-- releases:downloads -->", self.release))

    def test_an_unknown_marker_stops_the_build(self) -> None:
        with self.assertRaises(hook.ReleaseDataError):
            hook.fill("<!-- releases:versoin -->", self.release)

    def test_a_page_without_markers_is_left_alone(self) -> None:
        self.assertEqual(hook.fill("text <!-- a comment -->", self.release), "text <!-- a comment -->")


class Reading(unittest.TestCase):
    def test_an_address_that_is_not_github_is_refused(self) -> None:
        bad = [{"name": "a.zip", "size": 1, "url": "https://example.com/a.zip"}]
        with self.assertRaises(hook.ReleaseDataError):
            load(bad)

    def test_an_address_of_another_repository_is_refused(self) -> None:
        release = load([{"name": "a.zip", "size": 1, "url": "https://github.com/someone/else/releases/download/v1/a.zip"}])
        with self.assertRaisesRegex(hook.ReleaseDataError, "does not start with"):
            hook.check_addresses(release, REPO_URL)
        hook.check_addresses(load([asset("a.zip")]), REPO_URL)

    def test_a_bad_size_or_a_repeated_name_is_refused(self) -> None:
        for assets in ([{"name": "a", "size": -1, "url": BASE + "a"}], [asset("a"), asset("a")]):
            with self.assertRaises(hook.ReleaseDataError):
                load(assets)

    def test_a_bad_rule_is_refused(self) -> None:
        with self.assertRaises(hook.ReleaseDataError):
            rules_of({"match": "(", "platform": "x", "label": "y"})
        with self.assertRaises(hook.ReleaseDataError):
            rules_of({"match": "a", "platform": "x"})


class Refresh(unittest.TestCase):
    def answer(self) -> list[dict[str, object]]:
        return [
            {
                "tag_name": "v1.2.3-rc.4",
                "prerelease": True,
                "draft": False,
                "published_at": "2026-12-09T20:32:30Z",
                "html_url": f"{REPO_URL}/releases/tag/v1.2.3-rc.4",
                "assets": [
                    {"name": "b.zip", "size": 2, "browser_download_url": BASE + "b.zip"},
                    {"name": "a.zip", "size": 1, "browser_download_url": BASE + "a.zip"},
                ],
            }
        ]

    def test_the_newest_published_release_is_written_with_its_files_sorted(self) -> None:
        draft = dict(self.answer()[0], tag_name="v9.9.9", draft=True)
        with tempfile.TemporaryDirectory() as temp:
            path = refresh_release.refresh(Path(temp), "iainchesworthlabs/arinc-data-loader", lambda repo: [draft] + self.answer())
            written = json.loads(path.read_text(encoding="utf-8"))
            self.assertEqual(written["tag"], "v1.2.3-rc.4")
            self.assertEqual([a["name"] for a in written["assets"]], ["a.zip", "b.zip"])
            hook.load_release(path)

    def test_an_address_of_another_repository_changes_nothing(self) -> None:
        answer = self.answer()
        answer[0]["assets"][0]["browser_download_url"] = "https://github.com/someone/else/releases/download/v1/b.zip"  # type: ignore[index]
        with tempfile.TemporaryDirectory() as temp:
            with self.assertRaises(refresh_release.RefreshError):
                refresh_release.refresh(Path(temp), "iainchesworthlabs/arinc-data-loader", lambda repo: answer)
            self.assertFalse((Path(temp) / hook.RELEASE_DIR / hook.RELEASE_NAME).exists())

    def test_no_release_and_a_failed_request_are_errors(self) -> None:
        def fail(repo: str) -> object:
            raise OSError("no network")

        with tempfile.TemporaryDirectory() as temp:
            with self.assertRaises(refresh_release.RefreshError):
                refresh_release.refresh(Path(temp), "iainchesworthlabs/arinc-data-loader", lambda repo: [])
            with self.assertRaisesRegex(refresh_release.RefreshError, "no network"):
                refresh_release.refresh(Path(temp), "iainchesworthlabs/arinc-data-loader", fail)

    def test_redirects_stay_on_github(self) -> None:
        self.assertTrue(refresh_release.host_allowed("https://objects.githubusercontent.com/x"))
        self.assertTrue(refresh_release.host_allowed("https://api.github.com/repos/a/b/releases"))
        self.assertFalse(refresh_release.host_allowed("https://example.com/x"))
        self.assertFalse(refresh_release.host_allowed("http://github.com/x"))

    def test_the_repository_comes_from_mkdocs_yml(self) -> None:
        self.assertEqual(refresh_release.repo_of(REPO), "iainchesworthlabs/arinc-data-loader")


class Committed(unittest.TestCase):
    """The data and the rules in the repository, and the page that uses them."""

    def test_the_committed_release_data_is_accepted_and_is_this_repositorys(self) -> None:
        folder = REPO / hook.RELEASE_DIR
        release = hook.load_release(folder / hook.RELEASE_NAME)
        hook.check_addresses(release, REPO_URL)
        rules = hook.load_rules(folder / hook.RULES_NAME)
        self.assertTrue(hook.render_downloads(release, rules))

    def test_the_rules_sort_the_files_of_a_release_that_has_all_of_them(self) -> None:
        names = (
            "arinc-data-loader-1.0.0-windows-x86_64-setup-testsigned.exe",
            "arinc-data-loader-1.0.0-windows-x86_64-testsigned.zip",
            "arinc-data-loader_1.0.0-1_amd64.deb",
            "arinc-data-loader-1.0.0-1.x86_64.rpm",
            "arinc-data-loader-1.0.0-macos-arm64.dmg",
            "arinc-data-loader-1.0.0-linux-x86_64.tar.gz",
            "arinc-data-loader-dev-1.0.0-windows-x86_64.zip",
            "arinc-data-loader-dev-1.0.0-macos-arm64.tar.gz",
            "arinc-data-loader-dev-1.0.0-linux-x86_64.tar.gz",
            "SHA512SUMS",
            "arinc-data-loader-release-key.pgp",
            "arinc-data-loader-1.0.0.spdx.json",
            "arinc-data-loader-1.0.0.cdx.json",
        )
        skipped = ("arinc-data-loader-1.0.0-linux-qtbase-6.12.0.spdx.json",
                   "arinc-data-loader-1.0.0-windows-qtsvg-6.12.0.cdx.json",
                   "windows-qtbase-6.12.0.cdx.json")  # the name up to 1.0.0-rc.4
        assets = [asset(name) for name in names + skipped]
        assets += [asset(name + ".asc") for name in names + skipped]
        page = hook.render_downloads(load(assets), hook.load_rules(REPO / hook.RELEASE_DIR / hook.RULES_NAME))
        self.assertNotIn("Other files", page, "a file of the release fits no rule")
        for name in names:
            with self.subTest(name=name):
                self.assertIn(f">{name}</span>", page)
        for name in skipped:
            with self.subTest(name=name):
                self.assertNotIn(name, page)
        self.assertEqual(page.count(">.asc</a>"), len(names))

    def test_the_downloads_page_uses_the_markers(self) -> None:
        text = (REPO / "docs" / "downloads.md").read_text(encoding="utf-8")
        for marker in ("downloads", "version", "date", "kind", "url", "tag"):
            with self.subTest(marker=marker):
                self.assertIn(f"<!-- releases:{marker} -->", text)
        self.assertEqual(set(hook.MARKER_RE.findall(text)) - hook.MARKERS, set())

    def test_the_hook_is_in_mkdocs_yml(self) -> None:
        self.assertIn("tools/docs/site_release_hook.py", (REPO / "mkdocs.yml").read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
