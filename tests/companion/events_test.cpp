// SPDX-License-Identifier: GPL-3.0-or-later
// The lines that a companion writes with --json and the contract they keep (adl/companion/events.hpp,
// docs/plan/companion-seam.md, section 6): an event has `event` first and a word for a name, keys that are not
// known are ignored, the first event is `started` with a number of events this window knows, the last is `finished`,
// and its exit code is the program's.

#include "adl/companion/events.hpp"
#include "adl/companion/roles.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>

using namespace adl::companion;

namespace
{

Event event_of(std::string_view line)
{
    auto event = parse_event(line);
    REQUIRE(event);
    return *event;
}

std::optional<EventError> error_of(std::string_view line)
{
    const auto event = parse_event(line);
    return event ? std::nullopt : std::optional<EventError>(event.error());
}

constexpr std::string_view started = R"({"event":"started","events":1})";
constexpr std::string_view finished_0 = R"({"event":"finished","exit_code":0})";

} // namespace

TEST_CASE("event: a line is read with its keys of every type", "[companion][events][unit]")
{
    const Event event =
        event_of(R"({"event":"record_kept","t":"2026-12-17T10:00:00.100Z","file":"/r/é.json","already_kept":false,)"
                 R"("signed":true,"count":42,"detail":null,"list":[1,2],"deep":{"a":{"b":1}},"fraction":1.5})");
    CHECK(event.name == "record_kept");
    CHECK(event.text("file") == "/r/\xC3\xA9.json");
    CHECK(event.flag("already_kept") == false);
    CHECK(event.flag("signed") == true);
    CHECK(event.integer("count") == 42);
    // A null is absent, a key of another type is absent, and so is a number with a fraction.
    CHECK_FALSE(event.text("detail"));
    CHECK_FALSE(event.integer("file"));
    CHECK_FALSE(event.text("count"));
    CHECK_FALSE(event.flag("count"));
    CHECK_FALSE(event.integer("fraction"));
    CHECK_FALSE(event.text("absent"));
    CHECK(event.find("list") != nullptr);
    CHECK(event.find("detail") == nullptr);
}

TEST_CASE("event: what is not an event is refused with a reason", "[companion][events][unit]")
{
    CHECK(error_of("") == EventError::not_json);
    CHECK(error_of("kept: /a/b.json") == EventError::not_json);
    CHECK(error_of("{") == EventError::not_json);
    CHECK(error_of(R"({"event":"a","event":"b"})") == EventError::not_json);
    CHECK(error_of(R"({"event":"a"} // x)") == EventError::not_json);
    CHECK(error_of(R"({"event":"a"}{"event":"b"})") == EventError::not_json);
    CHECK(error_of("\xEF\xBB\xBF{\"event\":\"a\"}") == EventError::not_json);
    CHECK(error_of(R"({"event":"a","x":[[[[[[[[1]]]]]]]]})") == EventError::not_json);
    CHECK(error_of("[1]") == EventError::not_an_object);
    CHECK(error_of("42") == EventError::not_an_object);
    CHECK(error_of("null") == EventError::not_an_object);
    CHECK(error_of("{}") == EventError::no_event);
    CHECK(error_of(R"({"t":"x"})") == EventError::no_event);
    CHECK(error_of(R"({"event":1})") == EventError::no_event);
    CHECK(error_of(R"({"event":null})") == EventError::no_event);
    CHECK(error_of(R"({"event":""})") == EventError::no_event);
    CHECK(error_of(R"({"event":"Started"})") == EventError::no_event);
    CHECK(error_of(R"({"event":"two words"})") == EventError::no_event);
    CHECK(error_of(R"({"event":"a-b"})") == EventError::no_event);
    CHECK(error_of(R"({"event":")" + std::string(41, 'a') + R"("})") == EventError::no_event);
    CHECK_FALSE(error_of(R"({"event":")" + std::string(40, 'a') + R"("})"));
    CHECK(error_of(R"({"t":"x","event":"a"})") == EventError::event_not_first);
    for (const EventError error :
         {EventError::not_json, EventError::not_an_object, EventError::no_event, EventError::event_not_first})
    {
        CHECK_FALSE(to_string(error).empty());
    }
}

TEST_CASE("event: keys that this window does not know are ignored", "[companion][events][unit]")
{
    ContractCheck check;
    CHECK_FALSE(check.accept(event_of(R"({"event":"started","events":1,"future_key":{"a":[1,2,3]}})")));
    CHECK_FALSE(check.accept(event_of(R"({"event":"some_new_event","anything":true})")));
    CHECK_FALSE(check.accept(event_of(R"({"event":"finished","exit_code":0,"future":"x"})")));
    CHECK_FALSE(check.conclude({false, 0}));
}

TEST_CASE("contract: the first event is started with an events number this window knows", "[companion][events][unit]")
{
    CHECK(known_events == 1);
    SECTION("a good start")
    {
        ContractCheck check;
        CHECK_FALSE(check.accept(event_of(started)));
        CHECK(check.started());
        CHECK_FALSE(check.finished());
    }
    SECTION("another event first")
    {
        ContractCheck check;
        CHECK(check.accept(event_of(R"({"event":"step_began"})")));
        CHECK_FALSE(check.started());
    }
    SECTION("no events number")
    {
        ContractCheck check;
        CHECK(check.accept(event_of(R"({"event":"started"})")));
        CHECK(check.accept(event_of(R"({"event":"started","events":"1"})")));
    }
    SECTION("an events number the window does not know")
    {
        ContractCheck check;
        const auto sentence = check.accept(event_of(R"({"event":"started","events":2})"));
        REQUIRE(sentence);
        CHECK(sentence->find("events 2") != std::string::npos);
        CHECK(check.accept(event_of(R"({"event":"started","events":0})")));
        CHECK(check.accept(event_of(R"({"event":"started","events":-1})")));
    }
}

TEST_CASE("contract: started once, finished last, and its exit code is the program's", "[companion][events][unit]")
{
    SECTION("a whole run")
    {
        ContractCheck check;
        CHECK_FALSE(check.accept(event_of(started)));
        CHECK_FALSE(check.accept(event_of(R"({"event":"record_kept"})")));
        CHECK_FALSE(check.accept(event_of(finished_0)));
        CHECK(check.finished());
        CHECK(check.finished_exit_code() == 0);
        CHECK_FALSE(check.conclude({false, 0}));
        // The exit code of the program is not the one that finished says.
        CHECK(check.conclude({false, 1}));
    }
    SECTION("started twice")
    {
        ContractCheck check;
        CHECK_FALSE(check.accept(event_of(started)));
        CHECK(check.accept(event_of(started)));
    }
    SECTION("an event after finished")
    {
        ContractCheck check;
        CHECK_FALSE(check.accept(event_of(started)));
        CHECK_FALSE(check.accept(event_of(finished_0)));
        CHECK(check.accept(event_of(R"({"event":"record_kept"})")));
        CHECK(check.accept(event_of(finished_0)));
    }
    SECTION("finished without an exit code")
    {
        ContractCheck check;
        CHECK_FALSE(check.accept(event_of(started)));
        CHECK(check.accept(event_of(R"({"event":"finished"})")));
        CHECK(check.finished());
        CHECK_FALSE(check.finished_exit_code());
    }
    SECTION("no finished")
    {
        ContractCheck check;
        CHECK_FALSE(check.accept(event_of(started)));
        CHECK(check.conclude({false, 0}));
        CHECK(check.conclude({false, 1}));
        CHECK(check.conclude({false, 5}));
    }
    SECTION("finished says another code")
    {
        ContractCheck check;
        CHECK_FALSE(check.accept(event_of(started)));
        CHECK_FALSE(check.accept(event_of(R"({"event":"finished","exit_code":1})")));
        const auto sentence = check.conclude({false, 0});
        REQUIRE(sentence);
        CHECK(sentence->find('1') != std::string::npos);
        CHECK_FALSE(check.conclude({false, 1}));
    }
}

TEST_CASE("contract: no event is no fault for a program that stopped before the run", "[companion][events][unit]")
{
    const ContractCheck check;
    // Exit codes 2 to 6 write one sentence to standard error and no event.
    for (int code = 2; code <= 6; ++code)
    {
        CHECK_FALSE(check.conclude({false, code}));
    }
    // Anything else, with no events, is not what the contract says.
    CHECK(check.conclude({false, 0}));
    CHECK(check.conclude({false, 1}));
    CHECK(check.conclude({false, 7}));
    CHECK(check.conclude({false, 255}));
    CHECK(check.conclude({false, -1}));
    // A program that the system ended is not judged, with or without events.
    CHECK_FALSE(check.conclude({true, 9}));
    CHECK_FALSE(check.conclude({true, 15}));
    ContractCheck started_only;
    CHECK_FALSE(started_only.accept(event_of(started)));
    CHECK_FALSE(started_only.conclude({true, 9}));
}

TEST_CASE("exit codes mean what the plan's table says", "[companion][roles][unit]")
{
    CHECK(exit_meaning({false, 0}) == ExitMeaning::good);
    CHECK(exit_meaning({false, 1}) == ExitMeaning::not_good);
    CHECK(exit_meaning({false, 2}) == ExitMeaning::options_not_taken);
    CHECK(exit_meaning({false, 3}) == ExitMeaning::file_not_valid);
    CHECK(exit_meaning({false, 4}) == ExitMeaning::loader_unavailable);
    CHECK(exit_meaning({false, 5}) == ExitMeaning::not_licensed);
    CHECK(exit_meaning({false, 6}) == ExitMeaning::file_not_usable);
    CHECK(exit_meaning({false, 7}) == ExitMeaning::other);
    CHECK(exit_meaning({false, -1}) == ExitMeaning::other);
    CHECK(exit_meaning({true, 0}) == ExitMeaning::ended_by_system);
    CHECK(exit_meaning({true, 9}) == ExitMeaning::ended_by_system);
}

TEST_CASE("the roles and the reasons have the words the manifest and the tools use", "[companion][roles][unit]")
{
    CHECK(role_from_name("keep_record") == Role::keep_record);
    CHECK(role_from_name("audit_record") == Role::audit_record);
    CHECK(role_from_name("run_plan") == Role::run_plan);
    CHECK_FALSE(role_from_name("run_rack"));
    CHECK_FALSE(role_from_name(""));
    CHECK_FALSE(role_from_name("Keep_record"));
    for (const Role role : all_roles)
    {
        CHECK(role_from_name(role_name(role)) == role);
    }
    CHECK(role_program(Role::keep_record) == "adl_records");
    CHECK(role_program(Role::audit_record) == "adl_records");
    CHECK(role_program(Role::run_plan) == "adl_rig");

    for (const char* word : {"completed", "step_failed", "findings", "not_read", "interrupted", "local_error",
                             "command_unavailable", "not_kept", "timeout", "no_finished"})
    {
        CHECK(known_reason(word));
    }
    CHECK_FALSE(known_reason("a_new_reason"));
    CHECK_FALSE(known_reason(""));
    CHECK_FALSE(known_reason("Completed"));
}
