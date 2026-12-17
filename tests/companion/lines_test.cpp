// SPDX-License-Identifier: GPL-3.0-or-later
// The line reader of a companion's output (adl/companion/lines.hpp): lines put together from pieces of any size, the
// limit of a line, and what is left when the stream ends (docs/plan/companion-seam.md, section 6, "Output").

#include "adl/companion/lines.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

using adl::companion::Line;
using adl::companion::LineReader;

namespace
{

std::vector<Line> all(LineReader& reader)
{
    std::vector<Line> lines;
    while (auto line = reader.next())
    {
        lines.push_back(*line);
    }
    return lines;
}

std::vector<std::string> texts(const std::vector<Line>& lines)
{
    std::vector<std::string> out;
    for (const Line& line : lines)
    {
        out.push_back(line.too_long ? "<too long>" : line.text);
    }
    return out;
}

} // namespace

TEST_CASE("lines: a line ends at a line feed, and a carriage return before it is not part of it",
          "[companion][lines][unit]")
{
    LineReader reader;
    reader.feed("one\ntwo\r\nthree\r\r\n\n\r\n");
    CHECK(texts(all(reader)) == std::vector<std::string>{"one", "two", "three\r", "", ""});
    CHECK_FALSE(reader.has_line());
}

TEST_CASE("lines: a line is put together from pieces", "[companion][lines][unit]")
{
    LineReader reader;
    reader.feed("al");
    CHECK_FALSE(reader.has_line());
    reader.feed("pha\r");
    CHECK_FALSE(reader.has_line());
    reader.feed("\nbeta");
    CHECK(texts(all(reader)) == std::vector<std::string>{"alpha"});
    reader.feed("\ngamma\n");
    CHECK(texts(all(reader)) == std::vector<std::string>{"beta", "gamma"});
}

TEST_CASE("lines: a last line with no line feed is a line when the stream ends", "[companion][lines][unit]")
{
    LineReader reader;
    reader.feed("one\nlast");
    CHECK(texts(all(reader)) == std::vector<std::string>{"one"});
    reader.finish();
    CHECK(texts(all(reader)) == std::vector<std::string>{"last"});
    // Nothing more is left, and finishing again adds nothing.
    reader.finish();
    CHECK_FALSE(reader.has_line());

    LineReader empty;
    empty.finish();
    CHECK_FALSE(empty.has_line());

    LineReader only_return;
    only_return.feed("x\r");
    only_return.finish();
    CHECK(texts(all(only_return)) == std::vector<std::string>{"x"});
}

TEST_CASE("lines: a line may hold any byte but the line feed", "[companion][lines][unit]")
{
    LineReader reader;
    const std::string with_nul("a\0b\xff\xc3\xa9", 6);
    reader.feed(with_nul + "\n");
    const auto lines = all(reader);
    REQUIRE(lines.size() == 1);
    CHECK(lines[0].text == with_nul);
}

TEST_CASE("lines: a line over the limit is reported once, with none of its text", "[companion][lines][unit]")
{
    LineReader reader(8);
    // Exactly the limit is a line, with or without the carriage return; one more is not.
    reader.feed("12345678\n12345678\r\n123456789\n1234567890123456789012345678901234567890\nok\n");
    CHECK(texts(all(reader)) == std::vector<std::string>{"12345678", "12345678", "<too long>", "<too long>", "ok"});

    // A long line that arrives in pieces is dropped as it comes: the reader holds no more than the limit.
    LineReader pieces(8);
    for (int i = 0; i < 1000; ++i)
    {
        pieces.feed("abcdefghij");
        CHECK_FALSE(pieces.has_line());
    }
    pieces.feed("\nnext\n");
    CHECK(texts(all(pieces)) == std::vector<std::string>{"<too long>", "next"});

    // The carriage return that ends a line at the limit may arrive alone.
    LineReader split(4);
    split.feed("abcd");
    split.feed("\r");
    split.feed("\nx\n");
    CHECK(texts(all(split)) == std::vector<std::string>{"abcd", "x"});
    // But not when more follows it.
    LineReader more(4);
    more.feed("abcd\r");
    more.feed("e\n");
    CHECK(texts(all(more)) == std::vector<std::string>{"<too long>"});
}

TEST_CASE("lines: a last line over the limit with no line feed is reported when the stream ends",
          "[companion][lines][unit]")
{
    LineReader reader(4);
    reader.feed("abcdefgh");
    CHECK_FALSE(reader.has_line());
    reader.finish();
    CHECK(texts(all(reader)) == std::vector<std::string>{"<too long>"});
}

TEST_CASE("lines: the limit of a companion's line is 1 MiB", "[companion][lines][unit]")
{
    CHECK(adl::companion::max_line_length == 1024 * 1024);
    LineReader reader;
    reader.feed(std::string(adl::companion::max_line_length, 'a') + "\n");
    reader.feed(std::string(adl::companion::max_line_length + 1, 'a') + "\n");
    const auto lines = all(reader);
    REQUIRE(lines.size() == 2);
    CHECK_FALSE(lines[0].too_long);
    CHECK(lines[0].text.size() == adl::companion::max_line_length);
    CHECK(lines[1].too_long);
}
