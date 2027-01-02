// SPDX-License-Identifier: GPL-3.0-or-later
// The runner (adl/companion/runner.hpp) against the fake platform's scripted programs: the checks at a start, the
// answer of `--version`, the contract of a program's events, the reading of its output, the exit codes, Stop and
// the limits of docs/plan/companion-seam.md, sections 5.3 and 6. The fake runs on a fake clock, so a program that
// "waits for ever" costs no time. The real programs of the real host are runner_real_test.cpp.

#include "adl/companion/runner.hpp"
#include "adl/companion/summary.hpp"
#include "built_companion.hpp"
#include "fake_host.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace comp = adl::companion;
namespace lic = adl::licence;
namespace plat = adl::platform;
using namespace adl::fake;
using namespace std::chrono_literals;
using adl::test::BuiltCompanion;

namespace
{

constexpr std::string_view system_name = "linux-x64";
constexpr std::string_view folder = "/pro";

// One line of a program's standard output.
ChildAction line(std::string text)
{
    return ChildAction::write_out(std::move(text) + "\n");
}

std::string started_event(std::string_view program = "adl_records", int events = 1)
{
    return R"({"event":"started","t":"2026-12-17T10:00:00.000Z","program":")" + std::string(program) +
           R"(","version":"0.1.0","events":)" + std::to_string(events) + R"(,"future_key":{"x":[1]}})";
}

std::string finished_event(int exit_code, std::string_view extra = "")
{
    return R"({"event":"finished","t":"2026-12-17T10:00:09.000Z","result":"completed","reason":"completed",)"
           R"("detail":null,"exit_code":)" +
           std::to_string(exit_code) + std::string(extra) + "}";
}

// What a program does for the arguments it was started with.
using Behaviour = std::function<plat::Result<ChildScript>(const FakeStart&)>;

// A companion in the fake file system, with a scripted program for each of its tools.
struct Rig
{
    FakeSystem system;
    BuiltCompanion built;
    std::vector<std::string> started; // "<program>|<args joined by ' '>|<working directory>"
    std::map<std::string, Behaviour> behaviour;
    std::string version_text = "<name> 0.1.0 events 1";
    comp::Settings settings;

    Rig()
    {
        built = adl::test::build_companion(
            "adl-pro", system_name,
            {{"adl_records", "bin/adl_records", "pro.records", {"keep_record", "audit_record"}},
             {"adl_rig", "bin/adl_rig", "pro.automation", {"run_plan"}}},
            {{"bin/adl_records", "records program"}, {"bin/adl_rig", "rig program"}, {"README.txt", "text"}});
        adl::test::put(files(), built, folder);
        files().put("/work/.keep", "");
        settings.keys.assign(lic::test_keys::companion_trusted().begin(), lic::test_keys::companion_trusted().end());
        settings.system = std::string(system_name);
        settings.work_root = "/work";
        for (const char* tool : {"adl_records", "adl_rig"})
        {
            add_program(tool);
        }
    }

    MemoryFileSystem& files()
    {
        return system.host().fake_files();
    }

    void add_program(const std::string& tool)
    {
        system.host().fake_processes().add_program(
            std::string(folder) + "/bin/" + tool,
            [this, tool](const FakeStart& start) -> plat::Result<ChildScript>
            {
                std::string joined;
                for (const std::string& argument : start.arguments)
                {
                    joined += (joined.empty() ? "" : " ") + argument;
                }
                started.push_back(tool + "|" + joined + "|" + start.working_directory);
                if (!start.arguments.empty() && start.arguments[0] == "--version")
                {
                    std::string text = version_text;
                    if (const auto at = text.find("<name>"); at != std::string::npos)
                    {
                        text.replace(at, 6, tool);
                    }
                    ChildScript script;
                    script.actions = {line(text)};
                    return script;
                }
                const auto found = behaviour.find(tool);
                if (found == behaviour.end())
                {
                    return ChildScript{};
                }
                return found->second(start);
            });
    }

    [[nodiscard]] comp::Runner make_runner()
    {
        return comp::Runner(files(), system.host().processes(), system.host().clock(), settings);
    }

    [[nodiscard]] comp::Target target(std::string tool = "adl_records") const
    {
        return {std::string(folder), "adl-pro", "0.1.0", std::move(tool)};
    }

    [[nodiscard]] static comp::KeepRecord keep()
    {
        comp::KeepRecord keep;
        keep.records = {"/rec/one.json"};
        keep.archive = "/archive";
        return keep;
    }

    // How many starts there were of this tool whose arguments begin with these words.
    [[nodiscard]] std::size_t count(std::string_view tool, std::string_view arguments) const
    {
        std::size_t n = 0;
        for (const std::string& entry : started)
        {
            if (entry.starts_with(std::string(tool) + "|" + std::string(arguments)))
            {
                ++n;
            }
        }
        return n;
    }

    // A program that writes these lines, then these on standard error, and ends with `code`.
    static Behaviour script(std::vector<std::string> lines, int code, std::string error = "")
    {
        return [lines = std::move(lines), code, error = std::move(error)](const FakeStart&) -> plat::Result<ChildScript>
        {
            ChildScript script;
            for (const std::string& text : lines)
            {
                script.actions.push_back(line(text));
            }
            if (!error.empty())
            {
                script.actions.push_back(ChildAction::write_err(error + "\n"));
            }
            script.actions.push_back(ChildAction::exit_with(code));
            return script;
        };
    }
};

struct Watcher final : comp::Observer
{
    std::vector<comp::Phase> phases;
    std::vector<std::string> events;
    std::vector<std::string> texts;
    std::function<void(const comp::Event&)> on_event;
    std::function<void(comp::Phase)> on_phase;

    void phase(comp::Phase p) override
    {
        phases.push_back(p);
        if (on_phase)
        {
            on_phase(p);
        }
    }
    void event(const comp::Event& e) override
    {
        events.push_back(e.name);
        if (on_event)
        {
            on_event(e);
        }
    }
    void text(plat::ProcessStream stream, std::string_view line_text) override
    {
        texts.push_back((stream == plat::ProcessStream::standard_error ? "err:" : "out:") + std::string(line_text));
    }
};

const std::vector<std::string> keep_events{
    started_event(),
    R"({"event":"record_kept","file":"/rec/one.json","path":"/archive/a/one.json","relative":"a/one.json",)"
    R"("already_kept":false,"signed":false})",
    finished_event(0, R"(,"kept":1,"already_kept":0,"not_records":null,"archive":"/archive")")};

} // namespace

TEST_CASE("runner: a role runs a tool and reads its events", "[companion][runner][integration]")
{
    Rig rig;
    rig.behaviour["adl_records"] = Rig::script(keep_events, 0, "licence: ends in 12 days");
    comp::Runner runner = rig.make_runner();
    Watcher watcher;

    const comp::Report report = runner.run(rig.target(), Rig::keep(), &watcher);

    CHECK(report.outcome == comp::CallResult::ran);
    CHECK(report.role == comp::Role::keep_record);
    REQUIRE(report.exit);
    CHECK(*report.exit == plat::ProcessExit{false, 0});
    CHECK(report.meaning == comp::ExitMeaning::good);
    CHECK_FALSE(report.stop_requested);
    CHECK_FALSE(report.killed);
    CHECK(report.detail.empty());
    CHECK(report.events.size() == 3);
    CHECK(report.started->text("program") == "adl_records");
    CHECK(report.finished->integer("exit_code") == 0);
    // The licence line is one line of text for the log, and not an error.
    CHECK(report.standard_error == "licence: ends in 12 days\n");
    CHECK(report.first_error_line() == "licence: ends in 12 days");
    CHECK(watcher.events == std::vector<std::string>{"started", "record_kept", "finished"});
    CHECK(watcher.texts == std::vector<std::string>{"err:licence: ends in 12 days"});
    CHECK(watcher.phases ==
          std::vector<comp::Phase>{comp::Phase::checking_files, comp::Phase::asking_version, comp::Phase::running});

    const comp::KeepSummary summary = comp::summarize_keep(report);
    REQUIRE(summary.files.size() == 1);
    CHECK(summary.files[0].path == "/archive/a/one.json");
    CHECK(summary.files[0].relative == "a/one.json");
    CHECK_FALSE(summary.files[0].already_kept);
    CHECK(summary.kept == 1);
    CHECK(summary.already_kept == 0);
    CHECK(summary.archive == "/archive");
    CHECK(summary.result == "completed");
    CHECK(summary.reason == "completed");
    CHECK_FALSE(summary.signed_copies);
}

TEST_CASE("runner: the program is started by its path with a fixed list of arguments in a folder of its own",
          "[companion][runner][integration]")
{
    Rig rig;
    rig.behaviour["adl_records"] = Rig::script(keep_events, 0);
    comp::Runner runner = rig.make_runner();
    comp::KeepRecord keep = Rig::keep();
    keep.key_file = "/k/site.adlkey";
    keep.signed_by = "bench 4";
    const comp::Report report = runner.run(rig.target(), keep);
    REQUIRE(report.outcome == comp::CallResult::ran);

    REQUIRE(rig.started.size() == 2);
    // `--version` first, and then the role.
    CHECK(rig.started[0].starts_with("adl_records|--version|/work/call-"));
    const std::string& second = rig.started[1];
    CHECK(second.starts_with("adl_records|keep /rec/one.json --archive /archive --key /k/site.adlkey --signed-by "
                             "bench 4 --json|/work/call-"));
    // The working directory is made for the call, and is not the companion's folder.
    const std::string cwd = second.substr(second.rfind('|') + 1);
    CHECK(cwd.starts_with("/work/call-"));
    // It is gone when the call is over, and nothing else of the work folder was touched.
    CHECK_FALSE(rig.files().stat(cwd));
    CHECK(rig.files().stat("/work/.keep"));
    CHECK(rig.files().stat("/pro/bin/adl_records"));
}

TEST_CASE("runner: `--version` is asked once for each tool", "[companion][runner][integration]")
{
    Rig rig;
    rig.behaviour["adl_records"] = Rig::script(keep_events, 0);
    comp::Runner runner = rig.make_runner();
    REQUIRE(runner.run(rig.target(), Rig::keep()).outcome == comp::CallResult::ran);
    REQUIRE(runner.run(rig.target(), Rig::keep()).outcome == comp::CallResult::ran);
    CHECK(rig.count("adl_records", "--version") == 1);
    CHECK(rig.count("adl_records", "keep") == 2);

    SECTION("a role of the same tool does not ask again")
    {
        comp::AuditRecord audit;
        audit.baseline = "/b/site.adlbase";
        audit.target_id = "unit-1";
        audit.records_folder = "/tmp/records";
        audit.out_folder = "/out";
        rig.behaviour["adl_records"] = Rig::script({started_event(), finished_event(0)}, 0);
        const auto report = runner.run(rig.target(), audit);
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.role == comp::Role::audit_record);
        CHECK(rig.count("adl_records", "--version") == 1);
        CHECK(rig.count("adl_records",
                        "audit /b/site.adlbase --target unit-1 --from-records /tmp/records --out /out --json") == 1);
    }
    SECTION("another runner asks again")
    {
        comp::Runner other = rig.make_runner();
        REQUIRE(other.run(rig.target(), Rig::keep()).outcome == comp::CallResult::ran);
        CHECK(rig.count("adl_records", "--version") == 2);
    }
}

TEST_CASE("runner: the check of the folder runs again at every start", "[companion][runner][integration]")
{
    Rig rig;
    rig.behaviour["adl_records"] = Rig::script(keep_events, 0);
    comp::Runner runner = rig.make_runner();
    REQUIRE(runner.run(rig.target(), Rig::keep()).outcome == comp::CallResult::ran);
    const std::size_t before = rig.started.size();

    const auto failure_of = [&](const comp::Target& target) -> std::optional<comp::Reason>
    {
        const auto report = runner.run(target, Rig::keep());
        if (report.outcome != comp::CallResult::check_failed)
        {
            return std::nullopt;
        }
        return report.failure->reason;
    };

    SECTION("a file that changed after the first start")
    {
        rig.files().put("/pro/README.txt", "changed");
        CHECK(failure_of(rig.target()) == comp::Reason::files_differ);
    }
    SECTION("a file that was added")
    {
        rig.files().put("/pro/extra.exe", "x");
        CHECK(failure_of(rig.target()) == comp::Reason::files_differ);
    }
    SECTION("the program itself that changed")
    {
        rig.files().put("/pro/bin/adl_records", "records program, changed");
        CHECK(failure_of(rig.target()) == comp::Reason::files_differ);
    }
    SECTION("a signature that was taken away")
    {
        REQUIRE(rig.files().remove("/pro/companion.sig"));
        CHECK(failure_of(rig.target()) == comp::Reason::signature_missing);
    }
    SECTION("a manifest that was replaced")
    {
        rig.files().put("/pro/companion.json", rig.built.manifest + " ");
        CHECK(failure_of(rig.target()) == comp::Reason::signature_invalid);
    }
    SECTION("a companion that is not there")
    {
        comp::Target gone = rig.target();
        gone.folder = "/elsewhere";
        CHECK(failure_of(gone) == comp::Reason::manifest_missing);
    }
    SECTION("another companion in the folder")
    {
        comp::Target other = rig.target();
        other.companion_id = "adl-pro-2";
        CHECK(failure_of(other) == comp::Reason::files_differ);
    }
    SECTION("a tool that is not in the manifest, or does not fill the role")
    {
        CHECK(failure_of(rig.target("adl_nothing")) == comp::Reason::files_differ);
        CHECK(failure_of(rig.target("adl_rig")) == comp::Reason::files_differ);
    }
    // Nothing was started by any of them.
    CHECK(rig.started.size() == before);
}

TEST_CASE("runner: a window that does not trust the key, or is for another system, starts nothing",
          "[companion][runner][integration]")
{
    Rig rig;
    SECTION("no key")
    {
        rig.settings.keys.clear();
        comp::Runner runner = rig.make_runner();
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::check_failed);
        CHECK(report.failure->reason == comp::Reason::needs_newer_window);
    }
    SECTION("another system")
    {
        rig.settings.system = "windows-x64";
        comp::Runner runner = rig.make_runner();
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::check_failed);
        CHECK(report.failure->reason == comp::Reason::wrong_system);
    }
    CHECK(rig.started.empty());
}

namespace
{

// A file system that changes a file just before it is opened for the n-th time.
class Swapping final : public plat::FileSystem
{
public:
    Swapping(MemoryFileSystem& inner, std::string path, int at) : inner_(inner), path_(std::move(path)), at_(at) {}

    plat::Result<plat::Owned<plat::ReadFile>> open_read(std::string_view path) noexcept override
    {
        if (path == path_ && ++opened_ == at_)
        {
            inner_.put(path_, "swapped for another program");
        }
        return inner_.open_read(path);
    }
    plat::Result<plat::Owned<plat::WriteFile>> create(std::string_view p, plat::CreateMode m) noexcept override
    {
        return inner_.create(p, m);
    }
    plat::Result<plat::FileInfo> stat(std::string_view p) noexcept override
    {
        return inner_.stat(p);
    }
    plat::Result<void> make_directory(std::string_view p) noexcept override
    {
        return inner_.make_directory(p);
    }
    plat::Result<void> remove(std::string_view p) noexcept override
    {
        return inner_.remove(p);
    }
    plat::Result<void> rename(std::string_view a, std::string_view b) noexcept override
    {
        return inner_.rename(a, b);
    }
    plat::Result<void> list(std::string_view d, plat::DirectoryVisitor v, void* c) noexcept override
    {
        return inner_.list(d, v, c);
    }

private:
    MemoryFileSystem& inner_;
    std::string path_;
    int at_;
    int opened_ = 0;
};

} // namespace

TEST_CASE("runner: the program is hashed once more just before it is started", "[companion][runner][integration]")
{
    Rig rig;
    rig.behaviour["adl_records"] = Rig::script(keep_events, 0);
    // The opens of the program in one call: 1 is the check of the folder, 2 the hash before `--version`, 3 the hash
    // before the role. Each section swaps the file just before one of the last two, which only the hash just before
    // a start can see.
    SECTION("swapped after the check of the folder and before `--version`")
    {
        Swapping files(rig.files(), "/pro/bin/adl_records", 2);
        comp::Runner runner(files, rig.system.host().processes(), rig.system.host().clock(), rig.settings);
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::check_failed);
        CHECK(report.failure->reason == comp::Reason::files_differ);
        CHECK(rig.started.empty());
    }
    SECTION("swapped after `--version` and before the role")
    {
        Swapping files(rig.files(), "/pro/bin/adl_records", 3);
        comp::Runner runner(files, rig.system.host().processes(), rig.system.host().clock(), rig.settings);
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::check_failed);
        CHECK(report.failure->reason == comp::Reason::files_differ);
        // The program was started for `--version`, and never for the role.
        CHECK(rig.count("adl_records", "--version") == 1);
        CHECK(rig.count("adl_records", "keep") == 0);
    }
}

TEST_CASE("runner: a request that cannot be a command line is refused and nothing starts",
          "[companion][runner][integration]")
{
    Rig rig;
    comp::Runner runner = rig.make_runner();
    comp::KeepRecord keep = Rig::keep();
    keep.records = {"relative.json"};
    const auto report = runner.run(rig.target(), keep);
    CHECK(report.outcome == comp::CallResult::refused);
    CHECK_FALSE(report.detail.empty());
    CHECK(rig.started.empty());
    CHECK_FALSE(runner.busy());
}

TEST_CASE("runner: a program that cannot be started", "[companion][runner][integration]")
{
    Rig rig;
    SECTION("the system refuses it")
    {
        comp::Runner runner = rig.make_runner();
        rig.system.host().fake_processes().add_program("/pro/bin/adl_records",
                                                       [](const FakeStart&) -> plat::Result<ChildScript>
                                                       { return plat::fail(plat::ErrorCode::permission_denied); });
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::start_failed);
        REQUIRE(report.start_error);
        CHECK(report.start_error->code == plat::ErrorCode::permission_denied);
    }
    SECTION("the working folder cannot be made")
    {
        rig.settings.work_root = "/not/there";
        comp::Runner runner = rig.make_runner();
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::start_failed);
        REQUIRE(report.start_error);
        CHECK(report.start_error->code == plat::ErrorCode::not_found);
        CHECK(report.detail.find("working folder") != std::string::npos);
        CHECK(rig.started.empty());
    }
}

TEST_CASE("runner: what `--version` says is held to the manifest", "[companion][runner][integration]")
{
    Rig rig;
    rig.behaviour["adl_records"] = Rig::script(keep_events, 0);
    const auto report_for = [&](std::string text)
    {
        rig.version_text = std::move(text);
        comp::Runner fresh = rig.make_runner();
        return fresh.run(rig.target(), Rig::keep());
    };

    SECTION("an events number this window does not know is for a newer window")
    {
        const auto report = report_for("<name> 0.1.0 events 2");
        CHECK(report.outcome == comp::CallResult::check_failed);
        CHECK(report.failure->reason == comp::Reason::needs_newer_window);
        CHECK(rig.count("adl_records", "keep") == 0);
    }
    SECTION("another name, or no events number, or words that are not the contract's")
    {
        for (const char* text : {"adl_rig 0.1.0 events 1", "<name> 0.1.0", "<name> 0.1.0 events", "<name> events 1",
                                 "<name> 0.1.0 events one", "<name> 0.1.0 events 1 extra", "<name>  0.1.0 events 1",
                                 "<name> 0.1.0 events 0", "<name> 0.1.0 events -1", "", "Usage: adl_records"})
        {
            INFO(text);
            const auto report = report_for(text);
            CHECK(report.outcome == comp::CallResult::contract_broken);
            CHECK_FALSE(report.detail.empty());
            CHECK(rig.count("adl_records", "keep") == 0);
        }
    }
    SECTION("the version of the tool is not held to the manifest's")
    {
        CHECK(report_for("<name> 9.9.9 events 1").outcome == comp::CallResult::ran);
    }
    SECTION("an exit code that is not 0")
    {
        rig.system.host().fake_processes().add_program("/pro/bin/adl_records",
                                                       [](const FakeStart&) -> plat::Result<ChildScript>
                                                       {
                                                           ChildScript script;
                                                           script.actions = {line("adl_records 0.1.0 events 1"),
                                                                             ChildAction::exit_with(2)};
                                                           return script;
                                                       });
        comp::Runner runner = rig.make_runner();
        CHECK(runner.run(rig.target(), Rig::keep()).outcome == comp::CallResult::contract_broken);
    }
    SECTION("a program that does not answer")
    {
        rig.system.host().fake_processes().add_program("/pro/bin/adl_records",
                                                       [](const FakeStart&) -> plat::Result<ChildScript>
                                                       {
                                                           ChildScript script;
                                                           script.actions = {ChildAction::pause_forever()};
                                                           return script;
                                                       });
        comp::Runner runner = rig.make_runner();
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::contract_broken);
        CHECK(report.killed);
    }
    SECTION("a failed answer is not kept")
    {
        comp::Runner runner = rig.make_runner();
        rig.version_text = "<name> 0.1.0 events 2";
        CHECK(runner.run(rig.target(), Rig::keep()).outcome == comp::CallResult::check_failed);
        rig.version_text = "<name> 0.1.0 events 1";
        CHECK(runner.run(rig.target(), Rig::keep()).outcome == comp::CallResult::ran);
    }
}

TEST_CASE("runner: a program that does not keep the contract of its events", "[companion][runner][integration]")
{
    Rig rig;
    comp::Runner runner = rig.make_runner();
    const auto run_with = [&](std::vector<std::string> lines, int code, std::string error = "")
    {
        rig.behaviour["adl_records"] = Rig::script(std::move(lines), code, std::move(error));
        return runner.run(rig.target(), Rig::keep());
    };

    SECTION("exit code 0 or 1 and no events")
    {
        CHECK(run_with({}, 0).outcome == comp::CallResult::contract_broken);
        CHECK(run_with({}, 1).outcome == comp::CallResult::contract_broken);
    }
    SECTION("no finished")
    {
        const auto report = run_with({started_event()}, 0, "last words");
        CHECK(report.outcome == comp::CallResult::contract_broken);
        CHECK(report.detail.find("finished") != std::string::npos);
        // The exit code and the last lines of standard error are in the report for the window to show.
        CHECK(report.exit == plat::ProcessExit{false, 0});
        CHECK(report.last_error_lines(5) == std::vector<std::string>{"last words"});
    }
    SECTION("a finished that says another exit code")
    {
        const auto report = run_with({started_event(), finished_event(0)}, 1);
        CHECK(report.outcome == comp::CallResult::contract_broken);
        CHECK(report.exit == plat::ProcessExit{false, 1});
    }
    SECTION("an event that is not first started")
    {
        CHECK(run_with({R"({"event":"record_kept"})", started_event(), finished_event(0)}, 0).outcome ==
              comp::CallResult::contract_broken);
    }
    SECTION("an events number that the window does not know")
    {
        CHECK(run_with({started_event("adl_records", 2), finished_event(0)}, 0).outcome ==
              comp::CallResult::contract_broken);
    }
    SECTION("a line of standard output that is not an event")
    {
        Watcher watcher;
        rig.behaviour["adl_records"] = Rig::script({started_event(), "kept: /archive/a.json", finished_event(0)}, 0);
        const auto report = runner.run(rig.target(), Rig::keep(), &watcher);
        CHECK(report.outcome == comp::CallResult::contract_broken);
        CHECK(report.detail.find("not an event") != std::string::npos);
        // The reading goes on, and the line is given to the observer as text.
        CHECK(report.events.size() == 2);
        CHECK(watcher.texts == std::vector<std::string>{"out:kept: /archive/a.json"});
    }
    SECTION("an event after finished, and two starts")
    {
        CHECK(run_with({started_event(), finished_event(0), R"({"event":"record_kept"})"}, 0).outcome ==
              comp::CallResult::contract_broken);
        CHECK(run_with({started_event(), started_event(), finished_event(0)}, 0).outcome ==
              comp::CallResult::contract_broken);
    }
    SECTION("keys that are not known, events that are not known and a missing optional key are no fault")
    {
        const auto report = run_with({started_event(), R"({"event":"a_new_event","new":[1,2,{"a":null}]})",
                                      R"({"event":"record_kept"})", finished_event(0, R"(,"new_count":3)")},
                                     0);
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.detail.empty());
        const auto summary = comp::summarize_keep(report);
        CHECK(summary.files.size() == 1);
        CHECK(summary.files[0].path.empty());
        CHECK_FALSE(summary.kept);
    }
    SECTION("the first fault is the one that is kept")
    {
        const auto report = run_with({started_event(), "not json", finished_event(1)}, 0);
        CHECK(report.detail.find("not an event") != std::string::npos);
    }
}

TEST_CASE("runner: the exit codes of a Pro tool", "[companion][runner][integration]")
{
    Rig rig;
    comp::Runner runner = rig.make_runner();
    const auto run_with = [&](std::vector<std::string> lines, int code, std::string error = "")
    {
        rig.behaviour["adl_records"] = Rig::script(std::move(lines), code, std::move(error));
        return runner.run(rig.target(), Rig::keep());
    };

    SECTION("0 and 1 with their events")
    {
        auto report = run_with({started_event(), finished_event(0)}, 0);
        CHECK(report.meaning == comp::ExitMeaning::good);
        report = run_with({started_event(), finished_event(1)}, 1);
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.meaning == comp::ExitMeaning::not_good);
    }
    SECTION("2 to 6 before the run: one sentence on standard error and no event")
    {
        const std::vector<std::pair<int, comp::ExitMeaning>> table{{2, comp::ExitMeaning::options_not_taken},
                                                                   {3, comp::ExitMeaning::file_not_valid},
                                                                   {4, comp::ExitMeaning::loader_unavailable},
                                                                   {5, comp::ExitMeaning::not_licensed},
                                                                   {6, comp::ExitMeaning::file_not_usable}};
        for (const auto& [code, meaning] : table)
        {
            INFO(code);
            const auto report = run_with({}, code, "the tool's own sentence");
            CHECK(report.outcome == comp::CallResult::ran);
            CHECK(report.meaning == meaning);
            CHECK(report.first_error_line() == "the tool's own sentence");
            CHECK(report.events.empty());
        }
    }
    SECTION("5 after a start is as good as before it")
    {
        const auto report = run_with({started_event(), finished_event(5)}, 5, "Licence has ended.");
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.meaning == comp::ExitMeaning::not_licensed);
    }
    SECTION("a code that is in no table")
    {
        const auto report = run_with({started_event(), finished_event(77)}, 77);
        CHECK(report.meaning == comp::ExitMeaning::other);
        CHECK(report.outcome == comp::CallResult::ran);
    }
}

TEST_CASE("runner: the limits of what is kept", "[companion][runner][integration]")
{
    Rig rig;
    comp::Runner runner = rig.make_runner();

    SECTION("the last 2000 events, and `started` apart")
    {
        std::vector<std::string> lines{started_event()};
        for (int i = 0; i < 2500; ++i)
        {
            lines.push_back(R"({"event":"step_ended","n":)" + std::to_string(i) + "}");
        }
        lines.push_back(finished_event(0));
        rig.behaviour["adl_records"] = Rig::script(lines, 0);
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.events.size() == comp::max_kept_lines);
        CHECK(report.events_dropped == 502);
        CHECK(report.events.back().name == "finished");
        CHECK(report.events[report.events.size() - 2].integer("n") == 2499);
        REQUIRE(report.started);
        CHECK(report.started->name == "started");
    }
    SECTION("the first 64 KiB of standard error")
    {
        rig.behaviour["adl_records"] = [](const FakeStart&) -> plat::Result<ChildScript>
        {
            ChildScript script;
            script.actions.push_back(line(started_event()));
            for (int i = 0; i < 2000; ++i)
            {
                script.actions.push_back(
                    ChildAction::write_err("line " + std::to_string(i) + " " + std::string(60, 'e') + "\n"));
            }
            script.actions.push_back(line(finished_event(0)));
            return script;
        };
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.standard_error_cut);
        CHECK(report.standard_error.size() <= comp::max_kept_error_bytes);
        CHECK(report.standard_error.size() > comp::max_kept_error_bytes - 100);
        CHECK(report.standard_error.starts_with("line 0 "));
    }
    SECTION("a line of 1 MiB and one byte more")
    {
        const std::string fits = R"({"event":"big","pad":")" + std::string(comp::max_line_length - 100, 'a') + "\"}";
        REQUIRE(fits.size() < comp::max_line_length);
        rig.behaviour["adl_records"] = Rig::script({started_event(), fits, finished_event(0)}, 0);
        auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.events.size() == 3);

        const std::string too_long = R"({"event":"big","pad":")" + std::string(comp::max_line_length, 'a') + "\"}";
        rig.behaviour["adl_records"] = Rig::script({started_event(), too_long, finished_event(0)}, 0);
        report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::contract_broken);
        CHECK(report.detail.find("1 MiB") != std::string::npos);
        // The line is dropped, and the lines after it are still read.
        CHECK(report.events.size() == 2);
    }
}

TEST_CASE("runner: the check of a plan comes first", "[companion][runner][integration]")
{
    Rig rig;
    comp::Runner runner = rig.make_runner();
    comp::RunPlan plan;
    plan.plan = "/p/rig.adlplan";
    plan.out_folder = "/out";

    SECTION("a plan that is not valid ends the call, with the tool's own errors")
    {
        rig.behaviour["adl_rig"] = [](const FakeStart&) -> plat::Result<ChildScript>
        {
            ChildScript script;
            script.actions = {line("rig.adlplan: line 4, column 9: unknown key"), ChildAction::write_err("1 error\n"),
                              ChildAction::exit_with(3)};
            return script;
        };
        const auto report = runner.run(rig.target("adl_rig"), plan);
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.phase == comp::Phase::checking_plan);
        CHECK(report.meaning == comp::ExitMeaning::file_not_valid);
        CHECK(report.plan_check_exit == plat::ProcessExit{false, 3});
        CHECK(report.plan_check_lines ==
              std::vector<std::string>{"rig.adlplan: line 4, column 9: unknown key", "1 error"});
        CHECK(rig.count("adl_rig", "run") == 0);
        CHECK(rig.count("adl_rig", "check /p/rig.adlplan") == 1);
    }
    SECTION("a plan that is valid is run")
    {
        rig.behaviour["adl_rig"] = [](const FakeStart& start) -> plat::Result<ChildScript>
        {
            ChildScript script;
            if (start.arguments[0] == "check")
            {
                script.actions = {line("valid"), ChildAction::exit_with(0)};
            }
            else
            {
                script.actions = {
                    line(started_event("adl_rig")),
                    line(R"({"event":"step_began","target_id":"t1","step":1,"do":"upload","try":1})"),
                    line(R"({"event":"step_ended","target_id":"t1","step":1,"try":1,"result":"completed"})"),
                    line(R"({"event":"target_ended","target_id":"t1","result":"completed","completed":1,"failed":0,)"
                         R"("skipped":0,"not_done":0})"),
                    line(finished_event(0, R"(,"completed":1,"failed":0,"skipped":0,"not_done":0,)"
                                           R"("run_folder":"/out/rig-20261217T100000Z")")),
                    ChildAction::exit_with(0)};
            }
            return script;
        };
        plan.loader = "/win/adl_load";
        Watcher watcher;
        const auto report = runner.run(rig.target("adl_rig"), plan, &watcher);
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.phase == comp::Phase::running);
        CHECK(report.plan_check_exit == plat::ProcessExit{false, 0});
        CHECK(report.plan_check_lines == std::vector<std::string>{"valid"});
        CHECK(watcher.phases == std::vector<comp::Phase>{comp::Phase::checking_files, comp::Phase::asking_version,
                                                         comp::Phase::checking_plan, comp::Phase::running});
        CHECK(rig.count("adl_rig", "run /p/rig.adlplan --out /out --json --loader /win/adl_load") == 1);
        // The check's text is not in the run's.
        CHECK(report.text_lines.empty());
        CHECK(report.standard_error.empty());

        const comp::PlanSummary summary = comp::summarize_plan(report);
        CHECK(summary.tries_ended == 1);
        CHECK(summary.completed == 1);
        CHECK(summary.failed == 0);
        REQUIRE(summary.targets.size() == 1);
        CHECK(summary.targets[0].target_id == "t1");
        CHECK(summary.targets[0].result == "completed");
        CHECK(summary.run_folder == "/out/rig-20261217T100000Z");
        CHECK(summary.records_folder == "/out/rig-20261217T100000Z/records");
        CHECK(summary.result == "completed");
    }
    SECTION("Stop during the check ends it, and the plan is not run")
    {
        rig.behaviour["adl_rig"] = [](const FakeStart&) -> plat::Result<ChildScript>
        {
            ChildScript script;
            script.actions = {ChildAction::pause_forever()};
            return script;
        };
        Watcher watcher;
        watcher.on_phase = [&](comp::Phase phase)
        {
            if (phase == comp::Phase::checking_plan)
            {
                runner.stop();
                runner.stop();
            }
        };
        const auto report = runner.run(rig.target("adl_rig"), plan, &watcher);
        CHECK(report.outcome == comp::CallResult::stopped);
        CHECK(report.killed);
        CHECK(rig.count("adl_rig", "run") == 0);
    }
}

TEST_CASE("runner: Stop asks the program to stop, and a second press ends it", "[companion][runner][integration]")
{
    Rig rig;
    comp::Runner runner = rig.make_runner();
    Watcher watcher;
    const auto waits = [&](StopBehaviour how, std::string on_stop_text)
    {
        rig.behaviour["adl_records"] = [how, on_stop_text](const FakeStart&) -> plat::Result<ChildScript>
        {
            ChildScript script;
            script.actions = {line(started_event()), ChildAction::pause_for(2s), line(R"({"event":"record_kept"})"),
                              ChildAction::pause_forever()};
            script.on_stop = how;
            script.stop_output = on_stop_text;
            script.stop_code = 1;
            return script;
        };
    };

    SECTION("a program that handles it writes its end and finishes")
    {
        waits(StopBehaviour::handled, finished_event(1) + "\n");
        watcher.on_event = [&](const comp::Event& event)
        {
            if (event.name == "started")
            {
                runner.stop();
            }
        };
        const auto report = runner.run(rig.target(), Rig::keep(), &watcher);
        CHECK(report.stop_requested);
        CHECK_FALSE(report.killed);
        // It ended with the answer its contract gives, so this is a run that was stopped and not a fault.
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.exit == plat::ProcessExit{false, 1});
        CHECK(report.meaning == comp::ExitMeaning::not_good);
        CHECK(report.finished->integer("exit_code") == 1);
    }
    SECTION("a program that does not handle it is ended by the system")
    {
        waits(StopBehaviour::default_signal, "");
        watcher.on_event = [&](const comp::Event&) { runner.stop(); };
        const auto report = runner.run(rig.target(), Rig::keep(), &watcher);
        CHECK(report.stop_requested);
        CHECK(report.outcome == comp::CallResult::stopped);
        REQUIRE(report.exit);
        CHECK(report.exit->signalled);
        CHECK(report.meaning == comp::ExitMeaning::ended_by_system);
    }
    SECTION("a program that ignores it is ended by the second press")
    {
        waits(StopBehaviour::ignored, "");
        int presses = 0;
        watcher.on_event = [&](const comp::Event&)
        {
            ++presses;
            runner.stop();
        };
        const auto report = runner.run(rig.target(), Rig::keep(), &watcher);
        CHECK(presses == 2);
        CHECK(report.stop_requested);
        CHECK(report.killed);
        CHECK(report.outcome == comp::CallResult::stopped);
        CHECK(report.exit == plat::ProcessExit{true, plat::process_kill_signal});
    }
    SECTION("more than two presses do no more")
    {
        waits(StopBehaviour::ignored, "");
        watcher.on_event = [&](const comp::Event&)
        {
            for (int i = 0; i < 4; ++i)
            {
                runner.stop();
            }
        };
        const auto report = runner.run(rig.target(), Rig::keep(), &watcher);
        CHECK(report.killed);
        CHECK(report.outcome == comp::CallResult::stopped);
    }
    SECTION("a press when nothing runs does nothing, and the next call is not stopped")
    {
        rig.behaviour["adl_records"] = Rig::script(keep_events, 0);
        runner.stop();
        runner.stop();
        const auto report = runner.run(rig.target(), Rig::keep());
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK_FALSE(report.stop_requested);
    }
}

TEST_CASE("runner: one call at a time", "[companion][runner][integration]")
{
    Rig rig;
    rig.behaviour["adl_records"] = Rig::script(keep_events, 0);
    comp::Runner runner = rig.make_runner();
    Watcher watcher;
    std::optional<comp::Report> inner;
    watcher.on_event = [&](const comp::Event& event)
    {
        if (event.name == "started")
        {
            CHECK(runner.busy());
            inner = runner.run(rig.target(), Rig::keep());
        }
    };
    const auto report = runner.run(rig.target(), Rig::keep(), &watcher);
    CHECK(report.outcome == comp::CallResult::ran);
    REQUIRE(inner);
    CHECK(inner->outcome == comp::CallResult::busy);
    CHECK_FALSE(runner.busy());
    // The next call is not refused, and the refused call started nothing.
    CHECK(runner.run(rig.target(), Rig::keep()).outcome == comp::CallResult::ran);
    CHECK(rig.count("adl_records", "keep") == 2);
}

TEST_CASE("runner: an audit is read from its events", "[companion][runner][integration]")
{
    Rig rig;
    rig.behaviour["adl_records"] = Rig::script(
        {started_event(),
         R"({"event":"target_ended","target_id":"unit-1","result":"findings","findings":2,"reason":null,"record":null})",
         R"({"event":"finished","result":"failed","reason":"findings","detail":null,"exit_code":1,"targets":1,)"
         R"("findings":2,"run_folder":"/out/site-20261217T100000Z"})"},
        1);
    comp::Runner runner = rig.make_runner();
    comp::AuditRecord audit;
    audit.baseline = "/b/site.adlbase";
    audit.target_id = "unit-1";
    audit.records_folder = "/tmp/records";
    audit.out_folder = "/out";
    const auto report = runner.run(rig.target(), audit);
    CHECK(report.outcome == comp::CallResult::ran);
    CHECK(report.meaning == comp::ExitMeaning::not_good);
    const comp::AuditSummary summary = comp::summarize_audit(report);
    REQUIRE(summary.targets.size() == 1);
    CHECK(summary.targets[0].target_id == "unit-1");
    CHECK(summary.targets[0].result == "findings");
    CHECK(summary.targets[0].findings == 2);
    CHECK(summary.findings == 2);
    CHECK(summary.run_folder == "/out/site-20261217T100000Z");
    CHECK(summary.report_file == "/out/site-20261217T100000Z/audit.txt");
    CHECK(summary.reason == "findings");
    CHECK(comp::known_reason(summary.reason) == comp::KnownReason::findings);
}
