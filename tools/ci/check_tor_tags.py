#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check that the Catch2 test cases carry the requirement tags that the requirements table gives them.

    python3 tools/ci/check_tor_tags.py [--root .] [--report]

docs/plan/assurance-drafts/03-requirements/tool-operational-requirements.md has a table for each group of requirements. Each row has an
identifier (ADL-TOR-nnn) and a "Checked by" cell that names tests: the name of a Catch2 test case is written in double quotes. A test case
that a row names carries the tag [ADL-TOR-nnn] in its TEST_CASE. This check holds the two to each other:

- every Catch2 test case that a row names has the tag of that row;
- every [ADL-TOR-nnn] tag in the tests is an identifier of the table, and the row of that identifier names the test case (so a test case that
  is renamed, or moved to another requirement, is found);
- a name in quotes that is not a test case (the title of a section of a page, for example) is ignored.

A test name that is in two files is told apart by the last test file that the cell names before it. QtTest functions and CTest tests have no
tag: a row that names only those has no Catch2 test, and --report lists those rows. tests/CMakeLists.txt runs the check as the test
docs.tor_tags.
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
REQUIREMENTS = "docs/plan/assurance-drafts/03-requirements/tool-operational-requirements.md"
SKIP = {".git", "out", "build", "deps", ".cache", ".vs", "vcpkg_installed"}
ROW = re.compile(r"^\|\s*(ADL-TOR-\d{3})\s*\|")
TAG = re.compile(r"\[(ADL-TOR-[^\]]*)\]")
QUOTED = re.compile(r'"([^"]+)"')
TEST_FILE = re.compile(r"(\w+_test)\.cpp")
MACRO = re.compile(r"\bTEST_CASE\s*\(")


@dataclass
class TestCase:
    path: Path
    line: int
    name: str
    tags: str
    tags_end: int  # the offset in the file where a tag can be appended: just after the last tag literal, or after the name
    has_tags: bool


def _skip_space(text: str, i: int) -> int:
    """Skip white space and comments."""
    while i < len(text):
        if text[i].isspace():
            i += 1
        elif text.startswith("//", i):
            end = text.find("\n", i)
            i = len(text) if end == -1 else end
        elif text.startswith("/*", i):
            end = text.find("*/", i)
            i = len(text) if end == -1 else end + 2
        else:
            break
    return i


def _literals(text: str, i: int) -> tuple[str, int, int]:
    """Read adjacent string literals from i. Returns (their value, the offset after the last one, how many)."""
    value: list[str] = []
    count = 0
    end = i
    while True:
        j = _skip_space(text, end)
        if j >= len(text) or text[j] != '"':
            return "".join(value), end, count
        k = j + 1
        while k < len(text) and text[k] != '"':
            k += 2 if text[k] == "\\" else 1
        value.append(re.sub(r"\\(.)", r"\1", text[j + 1 : k]))
        count += 1
        end = k + 1


def cases_in(path: Path, text: str) -> list[TestCase]:
    found = []
    for match in MACRO.finditer(text):
        name, after_name, count = _literals(text, match.end())
        if not count:
            continue
        j = _skip_space(text, after_name)
        tags, tags_end, has_tags = "", after_name, False
        if j < len(text) and text[j] == ",":
            tags, end, count = _literals(text, j + 1)
            if count:
                tags_end, has_tags = end, True
        found.append(TestCase(path, text.count("\n", 0, match.start()) + 1, name, tags, tags_end, has_tags))
    return found


def all_cases(root: Path) -> list[TestCase]:
    cases: list[TestCase] = []
    for path in sorted(root.rglob("*.cpp")):
        if SKIP.intersection(path.relative_to(root).parts):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        if "TEST_CASE" in text:
            cases += cases_in(path, text)
    return cases


def rows(root: Path, doc: str) -> list[tuple[str, str]]:
    """(identifier, the Checked by cell) of each row of the requirements table."""
    out = []
    for line in (root / doc).read_text(encoding="utf-8").splitlines():
        match = ROW.match(line)
        if match:
            out.append((match.group(1), line.strip().strip("|").split("|")[-1].strip()))
    return out


def named_by(cell: str, by_name: dict[str, list[TestCase]], where: str, problems: list[str]) -> list[TestCase]:
    """The Catch2 test cases that a Checked by cell names, in the order it names them."""
    named: list[TestCase] = []
    events = sorted(
        [(m.start(), "file", m.group(1)) for m in TEST_FILE.finditer(cell)]
        + [(m.start(), "name", m.group(1)) for m in QUOTED.finditer(cell)]
    )
    last_file = ""
    for _, kind, value in events:
        if kind == "file":
            last_file = value
            continue
        candidates = by_name.get(value, [])
        if len(candidates) > 1:
            candidates = [c for c in candidates if c.path.stem == last_file]
            if len(candidates) != 1:
                problems.append(f"{where}: the test case {value!r} is in more than one file and the cell does not say which: name the file first")
                continue
        named += candidates
    return named


def analyse(root: Path, doc: str = REQUIREMENTS) -> tuple[list[str], dict[str, int], list[str]]:
    """(problems, counts, the identifiers with no Catch2 test case)"""
    problems: list[str] = []
    cases = all_cases(root)
    by_name: dict[str, list[TestCase]] = {}
    for case in cases:
        by_name.setdefault(case.name, []).append(case)
    table = rows(root, doc)
    ids = [identifier for identifier, _ in table]
    for identifier in sorted({i for i in ids if ids.count(i) > 1}):
        problems.append(f"{doc}: {identifier} is the identifier of more than one row")
    named: dict[str, list[TestCase]] = {}
    no_catch2: list[str] = []
    for identifier, cell in table:
        named[identifier] = named_by(cell, by_name, f"{doc} {identifier}", problems)
        if not named[identifier]:
            no_catch2.append(identifier)
        for case in named[identifier]:
            if f"[{identifier}]" not in case.tags:
                problems.append(f"{case.path.relative_to(root).as_posix()}:{case.line}: the test case {case.name!r} is named by {identifier} and does not carry [{identifier}]")
    tagged = 0
    for case in cases:
        for tag in TAG.findall(case.tags):
            tagged += 1
            where = f"{case.path.relative_to(root).as_posix()}:{case.line}"
            if tag not in ids:
                problems.append(f"{where}: [{tag}] on {case.name!r} is not an identifier of {doc}")
            elif case not in named[tag]:
                problems.append(f"{where}: [{tag}] is on {case.name!r}, which the row of {tag} does not name")
    counts = {
        "requirements": len(table),
        "with a Catch2 test case": len(table) - len(no_catch2),
        "test cases named": len({id(c) for cs in named.values() for c in cs}),
        "tags": tagged,
    }
    return problems, counts, no_catch2


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--requirements", default=REQUIREMENTS, help="the requirements table, relative to the root")
    parser.add_argument("--report", action="store_true", help="list the requirements that no Catch2 test case checks")
    args = parser.parse_args(argv)
    try:
        problems, counts, no_catch2 = analyse(args.root, args.requirements)
    except (OSError, ValueError) as error:
        print(f"check_tor_tags: cannot check: {error}", file=sys.stderr)
        return 2
    for problem in problems:
        print(f"::error::{problem}")
    print(f"Requirement tags: {counts['requirements']} requirements, {counts['with a Catch2 test case']} with a Catch2 test case, "
          f"{counts['test cases named']} test cases named, {counts['tags']} tags in the tests; "
          f"{len(no_catch2)} requirements are checked only by QtTest, CTest or a page")
    if args.report:
        for identifier in no_catch2:
            print(f"  no Catch2 test case: {identifier}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
