// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The lines that a companion writes with `--json`, and the contract that they keep (docs/plan/companion-seam.md,
// section 6, "How a companion's output is read"). With `--json`, standard output is JSON lines and nothing else,
// and `event` is the first key of each. The first event is `started` and carries `events`, the number of the event
// format the program speaks. The last is `finished`, whose `exit_code` is the program's own exit code. A key that
// the window does not know is ignored, so a Pro package may add keys without a new window.
//
// A line is bytes from outside. `parse_event` reads it with the licence library's strict JSON reader (no key
// twice, no comment, at most eight levels deep) and refuses what is not an event with a reason. It has a fuzz
// harness (libs/companion/fuzz).

#include "adl/licence/json.hpp"
#include "adl/platform/process.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

namespace adl::companion
{

// The number of the event format that this window knows (`events` in `started`, and in the line that `--version`
// writes). A program that says a number outside 1 to this is for a newer window.
inline constexpr std::int64_t known_events = 1;

struct Event
{
    // The value of `event`: lower-case letters, digits and '_', at most 40.
    std::string name;
    // Every member of the line, `event` first, in the order written.
    licence::json::Object members;

    // The member with this key, or null. A JSON null counts as absent for the three readers below.
    [[nodiscard]] const licence::json::Value* find(std::string_view key) const noexcept;
    [[nodiscard]] std::optional<std::string> text(std::string_view key) const;
    [[nodiscard]] std::optional<std::int64_t> integer(std::string_view key) const noexcept;
    [[nodiscard]] std::optional<bool> flag(std::string_view key) const noexcept;
};

enum class EventError
{
    not_json,      // the line is not JSON, or is JSON that the strict reader refuses
    not_an_object, // JSON, but not an object
    no_event,      // no `event` key, or `event` is not a word
    event_not_first,
};

[[nodiscard]] std::string_view to_string(EventError error) noexcept;

[[nodiscard]] std::expected<Event, EventError> parse_event(std::string_view line);

// The longest name of an event.
inline constexpr std::size_t max_event_name = 40;

// Whether the order of events is the one the contract gives, as they come. It judges nothing about what a
// program did: only that it spoke as its contract says.
class ContractCheck
{
public:
    // The sentence (English, for the details of a report) of what is wrong with this event in this place, or
    // nothing. A caller keeps the first sentence it gets.
    [[nodiscard]] std::optional<std::string> accept(const Event& event);

    // What is wrong with the whole output once the program has ended: no `started`, no `finished`, an
    // `exit_code` that is not the program's. `end` is how it ended. A program that was ended by the system has
    // no `finished` to expect and nothing is judged. A program that stopped before the run (exit 2 to 6)
    // writes one sentence to standard error and no event, so no event is no fault for those codes.
    [[nodiscard]] std::optional<std::string> conclude(const platform::ProcessExit& end) const;

    [[nodiscard]] bool started() const noexcept
    {
        return started_;
    }
    [[nodiscard]] bool finished() const noexcept
    {
        return finished_;
    }
    // The exit code that `finished` named, once it came.
    [[nodiscard]] std::optional<std::int64_t> finished_exit_code() const noexcept
    {
        return finished_exit_code_;
    }

private:
    bool started_ = false;
    bool finished_ = false;
    std::optional<std::int64_t> finished_exit_code_;
};

} // namespace adl::companion
