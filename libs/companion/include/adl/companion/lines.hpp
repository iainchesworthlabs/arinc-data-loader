// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Cutting what a companion writes into lines (docs/plan/companion-seam.md, section 6, "Output"). A program's
// output arrives in pieces of any size, so a line is put together from them. A line ends at a line feed, and a
// carriage return before it is not part of the line (a Windows program writes both). A line is at most
// `max_line_length` bytes: a longer one is reported once, as `too_long`, with none of its text, and what is left of
// it is thrown away, so that a program that never writes a line feed cannot make the reader hold more than that.
//
// The reader holds no more than one line and the lines that are not yet taken. The caller takes them after each
// `feed`, so that it holds only the lines of one piece. Nothing here reads a file, a pipe or the clock.

#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <string_view>

namespace adl::companion
{

// The longest line of a companion's output, in bytes: 1 MiB.
inline constexpr std::size_t max_line_length = std::size_t{1} << 20;
// How many lines of events a report keeps (the last ones), and how many bytes of standard error (the first ones).
inline constexpr std::size_t max_kept_lines = 2000;
inline constexpr std::size_t max_kept_error_bytes = std::size_t{64} * 1024;

struct Line
{
    // The line without its line feed and without a carriage return before it. Empty when `too_long`.
    std::string text;
    // The line was longer than the limit. Its text was dropped.
    bool too_long = false;
};

class LineReader
{
public:
    explicit LineReader(std::size_t max_length = max_line_length) noexcept : max_length_(max_length) {}

    // Adds bytes. A line that they complete is held until `next` gives it.
    void feed(std::string_view bytes);

    // The stream has ended: a last line that has no line feed is a line, if it holds anything.
    void finish();

    // The oldest line that is complete and has not been taken.
    [[nodiscard]] std::optional<Line> next();

    [[nodiscard]] bool has_line() const noexcept
    {
        return !complete_.empty();
    }

private:
    void end_line();

    std::size_t max_length_;
    std::string pending_;
    bool overlong_ = false;
    std::deque<Line> complete_;
};

} // namespace adl::companion
