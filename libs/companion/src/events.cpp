// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/companion/events.hpp"

#include <string>
#include <utility>
#include <variant>

namespace adl::companion
{

namespace json = licence::json;

const json::Value* Event::find(std::string_view key) const noexcept
{
    const json::Value* value = json::find(members, key);
    return value == nullptr || value->is_null() ? nullptr : value;
}

std::optional<std::string> Event::text(std::string_view key) const
{
    const json::Value* value = find(key);
    if (value == nullptr || value->as_string() == nullptr)
    {
        return std::nullopt;
    }
    return *value->as_string();
}

std::optional<std::int64_t> Event::integer(std::string_view key) const noexcept
{
    const json::Value* value = find(key);
    if (value == nullptr || value->as_integer() == nullptr)
    {
        return std::nullopt;
    }
    return *value->as_integer();
}

std::optional<bool> Event::flag(std::string_view key) const noexcept
{
    const json::Value* value = find(key);
    if (value == nullptr)
    {
        return std::nullopt;
    }
    if (const bool* flag = std::get_if<bool>(&value->data))
    {
        return *flag;
    }
    return std::nullopt;
}

std::string_view to_string(EventError error) noexcept
{
    switch (error)
    {
    case EventError::not_json:
        return "the line is not JSON";
    case EventError::not_an_object:
        return "the line is not a JSON object";
    case EventError::no_event:
        return "the line has no event name";
    case EventError::event_not_first:
        return "the first key of the line is not event";
    }
    return "unknown";
}

std::expected<Event, EventError> parse_event(std::string_view line)
{
    auto document = json::parse_strict(line);
    if (!document)
    {
        return std::unexpected(EventError::not_json);
    }
    const json::Object* object = document->as_object();
    if (object == nullptr)
    {
        return std::unexpected(EventError::not_an_object);
    }
    const json::Value* name = json::find(*object, "event");
    if (name == nullptr || name->as_string() == nullptr || !json::is_token(*name->as_string(), max_event_name, "_"))
    {
        return std::unexpected(EventError::no_event);
    }
    if (object->front().key != "event")
    {
        return std::unexpected(EventError::event_not_first);
    }
    Event event;
    event.name = *name->as_string();
    event.members = *object;
    return event;
}

std::optional<std::string> ContractCheck::accept(const Event& event)
{
    if (finished_)
    {
        return "the program wrote an event (" + event.name + ") after finished";
    }
    if (!started_)
    {
        if (event.name != "started")
        {
            return "the first event is " + event.name + ", not started";
        }
        const auto events = event.integer("events");
        if (!events)
        {
            return "started has no events number";
        }
        if (*events < 1 || *events > known_events)
        {
            return "started says events " + std::to_string(*events) + ", which this window does not know";
        }
        started_ = true;
        return std::nullopt;
    }
    if (event.name == "started")
    {
        return "the program wrote started twice";
    }
    if (event.name == "finished")
    {
        finished_ = true;
        finished_exit_code_ = event.integer("exit_code");
        if (!finished_exit_code_)
        {
            return "finished has no exit_code";
        }
    }
    return std::nullopt;
}

std::optional<std::string> ContractCheck::conclude(const platform::ProcessExit& end) const
{
    if (end.signalled)
    {
        return std::nullopt;
    }
    if (!started_)
    {
        const bool stopped_before_the_run = end.code >= 2 && end.code <= 6;
        if (stopped_before_the_run)
        {
            return std::nullopt;
        }
        return "the program ended with exit code " + std::to_string(end.code) + " and wrote no started event";
    }
    if (!finished_)
    {
        return "the program ended with exit code " + std::to_string(end.code) + " and wrote no finished event";
    }
    if (finished_exit_code_ && *finished_exit_code_ != end.code)
    {
        return "finished says exit code " + std::to_string(*finished_exit_code_) + ", and the program ended with " +
               std::to_string(end.code);
    }
    return std::nullopt;
}

} // namespace adl::companion
