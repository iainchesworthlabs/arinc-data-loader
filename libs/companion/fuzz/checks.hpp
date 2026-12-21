// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What the fuzz harness `events` does with its input, as a function, so that a test under the ordinary compilers
// runs it on every seed too (tests/companion/fuzz_seeds_test.cpp). The input is what a companion writes: the bytes
// are cut into lines by the line reader, every line is read as an event, and the events are checked against the
// contract. The first byte of the input says how the bytes are given to the reader (in pieces of 1 to 17 bytes, or
// whole) and what the program's exit code is.

#include "adl/companion/events.hpp"
#include "adl/companion/lines.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace adl::companion::fuzz
{

// The longest line that the harness lets the reader keep: short, so that a seed reaches the limit.
inline constexpr std::size_t line_limit = 512;

[[nodiscard]] inline std::vector<Line> cut(std::string_view bytes, std::size_t piece)
{
    LineReader reader(line_limit);
    std::vector<Line> lines;
    const auto take = [&]
    {
        while (auto line = reader.next())
        {
            lines.push_back(std::move(*line));
        }
    };
    for (std::size_t at = 0; at < bytes.size(); at += piece)
    {
        reader.feed(bytes.substr(at, piece));
        take();
    }
    reader.finish();
    take();
    return lines;
}

// False when the code and the input disagree with what the library says it does.
[[nodiscard]] inline bool check_output(std::string_view input)
{
    if (input.empty())
    {
        return true;
    }
    const auto selector = static_cast<unsigned char>(input.front());
    const std::string_view bytes = input.substr(1);
    const std::size_t piece = 1 + selector % 17;

    // The lines do not depend on how the bytes arrive.
    const std::vector<Line> whole = cut(bytes, bytes.empty() ? 1 : bytes.size());
    const std::vector<Line> pieces = cut(bytes, piece);
    if (whole.size() != pieces.size())
    {
        return false;
    }
    for (std::size_t i = 0; i < whole.size(); ++i)
    {
        if (whole[i].text != pieces[i].text || whole[i].too_long != pieces[i].too_long)
        {
            return false;
        }
        if (whole[i].text.size() > line_limit || whole[i].text.find('\n') != std::string::npos ||
            (whole[i].too_long && !whole[i].text.empty()))
        {
            return false;
        }
    }

    ContractCheck contract;
    for (const Line& line : whole)
    {
        if (line.too_long)
        {
            continue;
        }
        const auto event = parse_event(line.text);
        if (!event)
        {
            continue;
        }
        if (event->name.empty() || event->name.size() > max_event_name || event->members.empty() ||
            event->members.front().key != "event" || event->find("event") == nullptr)
        {
            return false;
        }
        // The readers answer for any key without a fault.
        static_cast<void>(event->text("detail"));
        static_cast<void>(event->integer("exit_code"));
        static_cast<void>(event->flag("signed"));
        static_cast<void>(contract.accept(*event));
    }
    const platform::ProcessExit end{(selector & 0x80) != 0, selector % 9};
    const auto verdict = contract.conclude(end);
    // A program that was ended by the system is never judged.
    return !end.signalled || !verdict.has_value();
}

} // namespace adl::companion::fuzz
