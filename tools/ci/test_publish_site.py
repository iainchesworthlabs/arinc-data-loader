#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests of the wiring of the site publication: tools/docs/site_paths.json, publish-site.yml, docs.yml and release.yml.

    python -m unittest discover -s tools/ci -p "test_publish_site.py" -v

The work itself (plan, build, guard and the move of a release) is in icl-common-infra and tested there. What breaks here is
the glue: the `paths:` of the push trigger drifting from the list, the guard not being waited for, the release not moving
`site`, or the build of `site` running a check that reads files `site` keeps from the last release. The tests read the files
as text, so they need no YAML library, no git and no network.
"""

from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORKFLOWS = ROOT / ".github" / "workflows"
PATHS = json.loads((ROOT / "tools" / "docs" / "site_paths.json").read_text(encoding="utf-8"))["paths"]
SHARED = r"uses: iainchesworthlabs/icl-common-infra/\.github/workflows/{}\.yml@([0-9a-f]{{40}}) # v\d+\.\d+\.\d+$"


def matches(path: str, patterns: list[str]) -> bool:
    """The matching of the shared publish_site.py: `*` stays within one folder name and `**` crosses folders."""
    for pattern in patterns:
        parts = re.split(r"(\*\*/|\*\*|\*)", pattern)
        wildcards = {"**/": "(?:.*/)?", "**": ".*", "*": "[^/]*"}
        if re.fullmatch("".join(wildcards.get(part, re.escape(part)) for part in parts), path):
            return True
    return False


def read(name: str) -> str:
    return (WORKFLOWS / name).read_text(encoding="utf-8")


def job(text: str, name: str) -> str:
    """The text of the job `name`, up to the next job."""
    match = re.search(rf"(?ms)^  {re.escape(name)}:\n(.*?)(?=^  [A-Za-z0-9_-]+:\n|\Z)", text)
    if match is None:
        raise AssertionError(f"no job {name}")
    return match.group(1)


def push_paths(text: str) -> list[str]:
    """The items of the `paths:` list of the push trigger."""
    match = re.search(r"(?m)^  push:\n    branches: \[develop\]\n    paths:\n((?:      - .*\n)+)", text)
    if match is None:
        raise AssertionError("no push trigger with paths")
    return [line.strip()[2:].strip("\"'") for line in match.group(1).splitlines()]


class SitePaths(unittest.TestCase):
    def test_the_list_is_well_formed(self) -> None:
        self.assertTrue(PATHS)
        self.assertEqual(len(PATHS), len(set(PATHS)))
        for pattern in PATHS:
            self.assertFalse(pattern.startswith("/"), pattern)
            self.assertNotIn("\\", pattern)

    def test_the_push_trigger_of_publish_site_is_the_list(self) -> None:
        self.assertEqual(push_paths(read("publish-site.yml")), PATHS)

    def test_the_site_files_are_site_paths(self) -> None:
        for path in (
            "docs/index.md",
            "docs/assets/guide.css",
            "mkdocs.yml",
            ".github/requirements/docs.in",
            ".github/requirements/docs.txt",
            "tools/docs/site_paths.json",
            "tools/docs/claims_exceptions.json",
            "tools/docs/site-kit/v1/icl.css",
            ".github/actions/docs-site/action.yml",
            "tools/ci/site_tools.py",
            "tools/ci/site_address.py",
            "tools/ci/check_site_pages.py",
            "tools/ci/test_site_checks.py",
            "tools/ci/test_site_release.py",
            "tools/docs/release/release.json",
            "tools/ci/test_publish_site.py",
        ):
            with self.subTest(path=path):
                self.assertTrue(matches(path, PATHS))

    def test_the_application_and_its_build_are_not_site_paths(self) -> None:
        for path in (
            "CHANGELOG.md",
            "README.md",
            "CMakeLists.txt",
            "libs/arinc665/src/x.cpp",
            "apps/load/main.cpp",
            "packaging/linux/icons/adl_app.svg",
            ".github/workflows/docs.yml",
            ".github/workflows/publish-site.yml",
            ".github/requirements/lint.txt",
            "tools/ci/precheck.py",
            "tools/ci/perf_compare.py",
            "tools/ci/check_claims.py",
            "tools/ci/check_messages.py",
            "tools/ci/check_traceability.py",
            "tools/ci/check_tor_tags.py",
            "tools/ci/test_check_claims.py",
            "docs-site/x",
            "changelog.d/a.fixed.md",
        ):
            with self.subTest(path=path):
                self.assertFalse(matches(path, PATHS))

    def test_every_site_path_is_in_the_docs_class_of_the_plan(self) -> None:
        # A change to site files alone then plans no build (docs/ci.md, "The planner and documentation-only changes").
        plan = json.loads((ROOT / ".github" / "ci" / "plan.json").read_text(encoding="utf-8"))
        for pattern in PATHS:
            with self.subTest(pattern=pattern):
                self.assertIn(pattern, plan["docs"])

    def test_the_build_of_site_skips_the_checks_that_read_files_outside_the_site(self) -> None:
        action = (ROOT / ".github" / "actions" / "docs-site" / "action.yml").read_text(encoding="utf-8")
        start = action.index("name: Check the pages against the code and the tests")
        skipped = action[start:]
        self.assertIn("if: ${{ github.ref != 'refs/heads/site' }}", skipped.split("run:")[0])
        for script in ("check_messages.py", "check_claims.py", "check_traceability.py", "check_tor_tags.py"):
            with self.subTest(script=script):
                self.assertIn(script, skipped)
                self.assertNotIn(script, action[:start])
                self.assertFalse(matches(f"tools/ci/{script}", PATHS))

    def test_the_action_refreshes_the_release_data_for_a_push_to_site_only(self) -> None:
        # `site` runs the docs.yml of the last final release, so the step has to be in a site file.
        action = (ROOT / ".github" / "actions" / "docs-site" / "action.yml").read_text(encoding="utf-8")
        refresh = action.split("- name: Refresh the release data")[1].split("- name:")[0]
        self.assertIn("if: ${{ github.event_name == 'push' && github.ref == 'refs/heads/site' }}", refresh)
        self.assertIn("python3 tools/docs/refresh_release.py", refresh)
        self.assertLess(action.index("refresh_release.py"), action.index("mkdocs build --strict --site-dir"))
        self.assertNotIn("refresh_release.py", read("docs.yml"))

    def test_the_test_runs_in_ctest_and_in_the_docs_job(self) -> None:
        cmake = (ROOT / "tests" / "CMakeLists.txt").read_text(encoding="utf-8")
        self.assertIn("tools/ci/test_publish_site.py", cmake)
        self.assertIn("tools/ci/test_publish_site.py", read("ci.yml"))


class PublishSite(unittest.TestCase):
    def setUp(self) -> None:
        self.text = read("publish-site.yml")

    def test_it_runs_on_develop_and_by_hand_never_on_a_pull_request(self) -> None:
        self.assertRegex(self.text, r"(?m)^  push:\n    branches: \[develop\]\n")
        self.assertRegex(self.text, r"(?m)^  workflow_dispatch:")
        triggers = self.text.split("\njobs:")[0].split("\non:")[1]
        self.assertNotIn("pull_request", re.sub(r"(?m)^\s*#.*$", "", triggers))

    def test_publishes_go_one_at_a_time_and_a_waiting_one_is_kept(self) -> None:
        self.assertRegex(self.text, r"(?m)^concurrency:\n  group: publish-site\n  cancel-in-progress: false$")

    def test_it_calls_the_shared_workflow_and_passes_the_bot_secrets(self) -> None:
        body = job(self.text, "publish")
        self.assertRegex(body, "(?m)" + SHARED.format("publish-site"))
        self.assertIn("RELEASE_BOT_APP_ID: ${{ secrets.RELEASE_BOT_APP_ID }}", body)
        self.assertIn("RELEASE_BOT_PRIVATE_KEY: ${{ secrets.RELEASE_BOT_PRIVATE_KEY }}", body)
        self.assertRegex(self.text, r"(?m)^permissions: \{\}$")


class Guard(unittest.TestCase):
    def setUp(self) -> None:
        self.text = read("docs.yml")

    def test_the_guard_is_the_shared_one(self) -> None:
        self.assertRegex(job(self.text, "guard"), "(?m)" + SHARED.format("site-guard"))

    def test_the_deploy_waits_for_the_guard_and_runs_only_for_a_push_to_site(self) -> None:
        deploy = job(self.text, "deploy")
        self.assertIn("needs: [build, guard]", deploy)
        self.assertIn("needs.guard.result == 'success'", deploy)
        self.assertIn("needs.build.result == 'success'", deploy)
        self.assertIn("github.ref == 'refs/heads/site'", deploy)
        self.assertIn("production-ref: refs/heads/site", deploy)


class Release(unittest.TestCase):
    def test_a_final_release_and_no_pre_release_moves_the_site_branch(self) -> None:
        site = job(read("release.yml"), "site")
        self.assertIn("needs: [version, publish]", site)
        self.assertIn("needs.version.outputs.prerelease == 'false'", site)
        self.assertIn("needs.publish.result == 'success'", site)
        self.assertIn("github.ref_type == 'tag'", site)
        self.assertRegex(site, "(?m)" + SHARED.format("site-move"))
        self.assertRegex(site, r"(?m)^    permissions: \{\}$")
        self.assertIn("RELEASE_BOT_APP_ID: ${{ secrets.RELEASE_BOT_APP_ID }}", site)
        self.assertIn("RELEASE_BOT_PRIVATE_KEY: ${{ secrets.RELEASE_BOT_PRIVATE_KEY }}", site)


class OnePin(unittest.TestCase):
    def test_the_three_shared_workflows_are_pinned_to_the_same_commit(self) -> None:
        pins = set()
        for name, workflow in (("publish-site.yml", "publish-site"), ("docs.yml", "site-guard"), ("release.yml", "site-move")):
            match = re.search("(?m)" + SHARED.format(workflow), read(name))
            self.assertIsNotNone(match, name)
            pins.add(match.group(1))
        self.assertEqual(len(pins), 1, pins)


if __name__ == "__main__":
    unittest.main()
