#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Self-test of tools/ci/check_tor_tags.py (CTest: ci.check_tor_tags)."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import check_tor_tags  # noqa: E402

DOC = """# Requirements

| ID | Requirement | Checked by |
| --- | --- | --- |
{rows}

## Open points
"""

TEST_CPP = """TEST_CASE("the first case", "[x][ADL-TOR-001]") {}
TEST_CASE("the second case", "[x]") {}
TEST_CASE("a case with no tags") {}
TEST_CASE("a name that is "
          "in two pieces",
          "[x]"
          "[ADL-TOR-002]")
{
}
"""

OTHER_CPP = """TEST_CASE("the second case", "[y][ADL-TOR-003]") {}
"""


class TorTags(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "tests").mkdir()
        (self.root / "tests" / "first_test.cpp").write_text(TEST_CPP, encoding="utf-8")
        (self.root / "tests" / "other_test.cpp").write_text(OTHER_CPP, encoding="utf-8")
        (self.root / "requirements.md").write_text(DOC.format(rows=self.good_rows()), encoding="utf-8")

    def tearDown(self) -> None:
        self.tmp.cleanup()

    @staticmethod
    def good_rows() -> str:
        return (
            '| ADL-TOR-001 | a | `first_test.cpp`: "the first case" |\n'
            '| ADL-TOR-002 | b | `first_test.cpp`: "a name that is in two pieces". See "Some section title" of a page |\n'
            '| ADL-TOR-003 | c | `other_test.cpp`: "the second case" |\n'
            "| ADL-TOR-004 | d | QtTest `Class::function` |"
        )

    def rows(self, text: str) -> None:
        (self.root / "requirements.md").write_text(DOC.format(rows=text), encoding="utf-8")

    def run_check(self):  # noqa: ANN202
        return check_tor_tags.analyse(self.root, "requirements.md")

    def test_a_table_that_matches_the_tests_passes(self) -> None:
        problems, counts, no_catch2 = self.run_check()
        self.assertEqual(problems, [])
        self.assertEqual(counts["requirements"], 4)
        self.assertEqual(counts["with a Catch2 test case"], 3)
        self.assertEqual(counts["test cases named"], 3)
        self.assertEqual(counts["tags"], 3)
        self.assertEqual(no_catch2, ["ADL-TOR-004"])

    def test_a_name_in_two_pieces_and_a_tag_after_it_are_read(self) -> None:
        cases = {c.name: c for c in check_tor_tags.all_cases(self.root) if c.path.name == "first_test.cpp"}
        self.assertIn("a name that is in two pieces", cases)
        self.assertEqual(cases["a name that is in two pieces"].tags, "[x][ADL-TOR-002]")
        self.assertFalse(cases["a case with no tags"].has_tags)

    def test_a_test_case_that_lacks_the_tag_is_found(self) -> None:
        self.rows(self.good_rows() + '\n| ADL-TOR-005 | e | `first_test.cpp`: "the second case" |')
        problems = "\n".join(self.run_check()[0])
        self.assertIn("is named by ADL-TOR-005 and does not carry [ADL-TOR-005]", problems)

    def test_a_test_case_with_no_tags_at_all_is_found(self) -> None:
        self.rows(self.good_rows() + '\n| ADL-TOR-005 | e | `first_test.cpp`: "a case with no tags" |')
        self.assertIn("does not carry [ADL-TOR-005]", "\n".join(self.run_check()[0]))

    def test_a_tag_that_is_not_in_the_table_is_found(self) -> None:
        self.rows(self.good_rows().replace("| ADL-TOR-004 | d | QtTest `Class::function` |", ""))
        (self.root / "tests" / "first_test.cpp").write_text(
            TEST_CPP.replace('"[x]")', '"[x][ADL-TOR-009]")', 1), encoding="utf-8"
        )
        self.assertIn("[ADL-TOR-009] on 'the second case' is not an identifier", "\n".join(self.run_check()[0]))

    def test_a_tag_on_a_test_case_that_the_row_does_not_name_is_found(self) -> None:
        # The case was renamed: the row names the old name, the tag is on the new one.
        (self.root / "tests" / "first_test.cpp").write_text(TEST_CPP.replace("the first case", "a new name"), encoding="utf-8")
        problems = "\n".join(self.run_check()[0])
        self.assertIn("[ADL-TOR-001] is on 'a new name', which the row of ADL-TOR-001 does not name", problems)

    def test_a_name_in_two_files_needs_the_file_before_it(self) -> None:
        self.rows('| ADL-TOR-001 | a | "the second case" |')
        self.assertIn("is in more than one file", "\n".join(self.run_check()[0]))
        self.rows('| ADL-TOR-003 | a | `first_test.cpp` and `other_test.cpp`: "the second case" |')
        problems, _, _ = self.run_check()
        self.assertNotIn("more than one file", "\n".join(problems))

    def test_an_identifier_used_twice_is_found(self) -> None:
        self.rows(self.good_rows() + "\n| ADL-TOR-004 | again | none |")
        self.assertIn("ADL-TOR-004 is the identifier of more than one row", "\n".join(self.run_check()[0]))

    def test_the_repository_passes(self) -> None:
        problems, counts, _ = check_tor_tags.analyse(check_tor_tags.ROOT)
        self.assertEqual(problems, [])
        self.assertGreater(counts["requirements"], 80)


if __name__ == "__main__":
    unittest.main()
