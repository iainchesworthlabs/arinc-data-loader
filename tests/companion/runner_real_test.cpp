// SPDX-License-Identifier: GPL-3.0-or-later
// The runner (adl/companion/runner.hpp) on this computer's own host: a signed companion folder on the disk, whose tools
// are copies of the test program `adl_fake_companion` (tests/companion/fake_companion), started as real programs.
// What the fake platform cannot show is shown here: that the paths arrive whole, with any character, that the
// program starts in a folder of its own with the caller's environment and with no input, that Stop reaches a
// program as the system's request to stop, and that a program that floods its output does not stop the window from
// reading it (docs/plan/companion-seam.md, section 6).

#include "adl/companion/runner.hpp"
#include "adl/companion/summary.hpp"
#include "adl/licence_platform/environment.hpp"
#include "adl/platform/arguments.hpp"
#include "adl/platform/host.hpp"
#include "adl/platform/paths.hpp"
#include "built_companion.hpp"
#include "temp_dir.hpp"

#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace comp = adl::companion;
namespace lic = adl::licence;
namespace plat = adl::platform;
using namespace std::chrono_literals;
using adl::test::BuiltCompanion;

namespace
{

constexpr std::string_view system_name = "linux-x64";

std::string read_all(const std::filesystem::path& path)
{
    std::string bytes(static_cast<std::size_t>(std::filesystem::file_size(path)), '\0');
    std::ifstream in(path, std::ios::binary);
    in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    bytes.resize(static_cast<std::size_t>(in.gcount()));
    return bytes;
}

// The text of the file `script.txt` for a section: each step is a line, its arguments after tabs.
std::string section(const std::string& name, const std::vector<std::string>& steps)
{
    std::string text = "[" + name + "]\n";
    for (const std::string& step : steps)
    {
        text += step + "\n";
    }
    return text;
}

const std::string version_ok = section("--version", {"out\tadl_records 0.1.0 events 1"});
const std::string started_line = R"(out	{"event":"started","events":1})";
const std::string on_stop_finished = "on-stop\t{\"event\":\"finished\",\"exit_code\":1}\t1";
const std::string finished_0 = R"(out	{"event":"finished","exit_code":0})";

// Ends a call that does not end: after `limit` it presses Stop twice, every second, until the call is over.
class Watchdog
{
public:
    Watchdog(comp::Runner& runner, std::chrono::seconds limit)
        : thread_(
              [this, &runner, limit]
              {
                  std::unique_lock lock(mutex_);
                  if (condition_.wait_for(lock, limit, [this] { return done_; }))
                  {
                      return;
                  }
                  fired_ = true;
                  while (!condition_.wait_for(lock, 1s, [this] { return done_; }))
                  {
                      runner.stop();
                      runner.stop();
                  }
              })
    {
    }
    Watchdog(const Watchdog&) = delete;
    Watchdog& operator=(const Watchdog&) = delete;
    ~Watchdog()
    {
        finish();
    }

    void finish()
    {
        {
            const std::lock_guard lock(mutex_);
            done_ = true;
        }
        condition_.notify_all();
        if (thread_.joinable())
        {
            thread_.join();
        }
    }

    [[nodiscard]] bool fired()
    {
        const std::lock_guard lock(mutex_);
        return fired_;
    }

private:
    std::mutex mutex_;
    std::condition_variable condition_;
    bool done_ = false;
    bool fired_ = false;
    std::thread thread_;
};

// A companion folder on the disk with the fake program as `adl_records` (and `adl_rig`), a script, and a window's
// runner for it. The folder's name holds characters outside any code page.
struct Disk
{
    adl::test::TempDir root;
    std::filesystem::path folder;
    std::filesystem::path work;
    std::string program_text;
    std::string extension;
    comp::Settings settings;
    comp::Target target_value;

    Disk() : program_text(read_all(ADL_FAKE_COMPANION_PROGRAM))
    {
        REQUIRE_FALSE(program_text.empty());
        extension = std::filesystem::path(ADL_FAKE_COMPANION_PROGRAM).extension().string();
        folder = root.path() / std::filesystem::path(u8"companions \u00e9\u65e5\u672c/pro tools");
        work = root.path() / "work";
        std::filesystem::create_directories(work);
        settings.keys.assign(lic::test_keys::companion_trusted().begin(), lic::test_keys::companion_trusted().end());
        settings.system = std::string(system_name);
        settings.work_root = plat::to_platform_path(work);
        settings.version_timeout = 20s;
        target_value = {plat::to_platform_path(folder), "adl-pro", "0.1.0", "adl_records"};
    }

    // Makes the companion with this script.
    void install(const std::string& script, bool both_tools = false)
    {
        std::vector<adl::test::ToolSpec> tools{
            {"adl_records", "bin/adl_records" + extension, "pro.records", {"keep_record", "audit_record"}}};
        std::vector<std::pair<std::string, std::string>> files{{"bin/adl_records" + extension, program_text},
                                                               {"bin/script.txt", script}};
        if (both_tools)
        {
            tools.push_back({"adl_rig", "bin/adl_rig" + extension, "pro.automation", {"run_plan"}});
            files.emplace_back("bin/adl_rig" + extension, program_text);
        }
        std::error_code ignored;
        std::filesystem::remove_all(folder, ignored);
        adl::test::write_to_disk(adl::test::build_companion("adl-pro", system_name, tools, std::move(files)), folder);
        // A file that is written is not one that can be run, on a system that has the right to: the tools are.
        for (const adl::test::ToolSpec& tool : tools)
        {
            std::filesystem::permissions(folder / std::filesystem::path(tool.file),
                                         std::filesystem::perms::owner_exec | std::filesystem::perms::group_exec |
                                             std::filesystem::perms::others_exec,
                                         std::filesystem::perm_options::add);
        }
    }

    // One call, with a watchdog: a program that does not end is asked to stop after 40 seconds and then ended, so
    // that a hang is a failed test with a message and never an hour of waiting.
    [[nodiscard]] comp::Report run(comp::Runner& runner, const comp::Target& target, const comp::Call& call,
                                   comp::Observer* observer = nullptr)
    {
        Watchdog dog(runner, 40s);
        comp::Report report = runner.run(target, call, observer);
        dog.finish();
        INFO("the call did not end in 40 seconds and was ended by the test");
        CHECK_FALSE(dog.fired());
        return report;
    }

    [[nodiscard]] comp::Target target(std::string tool = "adl_records") const
    {
        comp::Target made = target_value;
        made.tool = std::move(tool);
        return made;
    }

    [[nodiscard]] comp::Runner make_runner()
    {
        auto host = plat::make_host();
        REQUIRE(host);
        hosts.push_back(std::move(*host));
        plat::Host& h = *hosts.back();
        return comp::Runner(h.files(), h.processes(), h.clock(), settings);
    }

    [[nodiscard]] std::string path_of(std::string_view name) const
    {
        return plat::to_platform_path(root.path() / std::filesystem::path(std::u8string(name.begin(), name.end())));
    }

    [[nodiscard]] comp::KeepRecord keep() const
    {
        comp::KeepRecord keep;
        keep.records = {path_of("recs \xC3\xA9 '\xE6\x97\xA5\xE6\x9C\xAC'/r one.json")};
        keep.archive = path_of("archive \xE2\x82\xAC");
        return keep;
    }

    std::vector<std::unique_ptr<plat::Host>> hosts;
};

struct Watcher final : comp::Observer
{
    std::function<void(const comp::Event&)> on_event;
    void event(const comp::Event& e) override
    {
        if (on_event)
        {
            on_event(e);
        }
    }
};

} // namespace

TEST_CASE("real runner: a tool is started by its path with the arguments whole, in a folder of its own",
          "[companion][runner][real][integration]")
{
    Disk disk;
    disk.install(version_ok + section("keep", {started_line, "report", finished_0}));
    comp::Runner runner = disk.make_runner();
    const comp::KeepRecord keep = disk.keep();
    const comp::Report report = disk.run(runner, disk.target(), keep);

    REQUIRE(report.outcome == comp::CallResult::ran);
    CHECK(report.meaning == comp::ExitMeaning::good);
    REQUIRE(report.events.size() == 3);
    const comp::Event& seen = report.events[1];
    REQUIRE(seen.name == "report");

    // The arguments, whole and in order: with spaces, an apostrophe, and characters outside the code page.
    const auto* args = seen.find("args")->as_array();
    REQUIRE(args != nullptr);
    std::vector<std::string> given;
    for (const auto& value : *args)
    {
        given.push_back(*value.as_string());
    }
    CHECK(given == std::vector<std::string>{"keep", keep.records[0], "--archive", keep.archive, "--json"});

    // The program that ran is the one in the companion's folder, found by its path.
    const std::string self = *seen.text("self");
    CHECK(std::filesystem::equivalent(plat::path_from_utf8(self), disk.folder / ("bin/adl_records" + disk.extension)));

    // The working directory is a folder made for the call, in the work folder, and gone afterwards.
    const std::filesystem::path cwd = plat::path_from_utf8(*seen.text("cwd"));
    CHECK(std::filesystem::equivalent(cwd.parent_path(), disk.work));
    CHECK(cwd.filename() != disk.folder.filename());
    CHECK_FALSE(std::filesystem::exists(cwd));
    CHECK(std::filesystem::is_empty(disk.work));

    // The environment is the window's own, and nothing was added to it for the tool.
    CHECK(seen.text("settings_dir") ==
          adl::licence_platform::environment_variable("ADL_SETTINGS_DIR").value_or("<unset>"));
    // Standard input is closed.
    CHECK(seen.text("stdin") == "eof");
}

TEST_CASE("real runner: the exit code and the tool's own sentence", "[companion][runner][real][integration]")
{
    Disk disk;
    comp::Runner runner = disk.make_runner();

    SECTION("exit code 5 with one sentence on standard error and no event")
    {
        disk.install(version_ok + section("keep", {"err\tYour licence ended on 2026-11-01.", "exit\t5"}));
        const auto report = disk.run(runner, disk.target(), disk.keep());
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.meaning == comp::ExitMeaning::not_licensed);
        CHECK(report.first_error_line() == "Your licence ended on 2026-11-01.");
        CHECK(report.events.empty());
    }
    SECTION("exit code 1 with its events")
    {
        disk.install(version_ok +
                     section("keep", {started_line, R"(out	{"event":"finished","exit_code":1})", "exit\t1"}));
        const auto report = disk.run(runner, disk.target(), disk.keep());
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.meaning == comp::ExitMeaning::not_good);
    }
    SECTION("a finished that says another code than the program's")
    {
        disk.install(version_ok + section("keep", {started_line, finished_0, "exit\t1"}));
        const auto report = disk.run(runner, disk.target(), disk.keep());
        CHECK(report.outcome == comp::CallResult::contract_broken);
        CHECK(report.exit == plat::ProcessExit{false, 1});
    }
}

TEST_CASE("real runner: a program that is not a program, and one that does not answer `--version`",
          "[companion][runner][real][integration]")
{
    Disk disk;
    SECTION("a file that cannot be run")
    {
        std::error_code ignored;
        std::filesystem::remove_all(disk.folder, ignored);
        adl::test::write_to_disk(
            adl::test::build_companion("adl-pro", system_name,
                                       {{"adl_records", "bin/adl_records", "pro.records", {"keep_record"}}},
                                       {{"bin/adl_records", "this is a text file and not a program"}}),
            disk.folder);
        comp::Runner runner = disk.make_runner();
        const auto report = disk.run(runner, disk.target(), disk.keep());
        CHECK(report.outcome == comp::CallResult::start_failed);
        CHECK(report.start_error.has_value());
    }
    SECTION("a program that waits for ever is ended after the time it was given")
    {
        disk.install(section("--version", {"wait"}));
        disk.settings.version_timeout = 500ms;
        comp::Runner runner = disk.make_runner();
        const auto begun = std::chrono::steady_clock::now();
        const auto report = disk.run(runner, disk.target(), disk.keep());
        CHECK(report.outcome == comp::CallResult::contract_broken);
        CHECK(report.killed);
        CHECK(std::chrono::steady_clock::now() - begun < 15s);
    }
    SECTION("an events number that the window does not know")
    {
        disk.install(section("--version", {"out\tadl_records 3.0.0 events 7"}));
        comp::Runner runner = disk.make_runner();
        const auto report = disk.run(runner, disk.target(), disk.keep());
        CHECK(report.outcome == comp::CallResult::check_failed);
        CHECK(report.failure->reason == comp::Reason::needs_newer_window);
    }
}

TEST_CASE("real runner: Stop reaches a program as the system's request to stop",
          "[companion][runner][real][integration]")
{
    Disk disk;
    comp::Runner runner = disk.make_runner();
    Watcher watcher;

    SECTION("a program that handles it ends with its own answer")
    {
        disk.install(version_ok + section("keep", {on_stop_finished, started_line, "wait"}));
        watcher.on_event = [&](const comp::Event& event)
        {
            if (event.name == "started")
            {
                runner.stop();
            }
        };
        const auto report = disk.run(runner, disk.target(), disk.keep(), &watcher);
        CHECK(report.stop_requested);
        CHECK_FALSE(report.killed);
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.exit == plat::ProcessExit{false, 1});
        REQUIRE(report.finished);
        CHECK(report.finished->integer("exit_code") == 1);
    }
    SECTION("a program that ignores it is ended by the second press, from another thread")
    {
        disk.install(version_ok + section("keep", {"ignore-stop", started_line, "wait"}));
        std::mutex mutex;
        std::condition_variable started;
        bool has_started = false;
        bool run_ended = false;
        watcher.on_event = [&](const comp::Event& event)
        {
            if (event.name == "started")
            {
                const std::lock_guard lock(mutex);
                has_started = true;
                started.notify_all();
            }
        };
        std::thread presser(
            [&]
            {
                std::unique_lock lock(mutex);
                // Not for ever: a call that ends without the program having started it is a failed test.
                started.wait_for(lock, 30s, [&] { return has_started || run_ended; });
                const bool go = has_started;
                lock.unlock();
                if (!go)
                {
                    return;
                }
                // Give the program time to install its handler, then press twice, apart.
                std::this_thread::sleep_for(500ms);
                runner.stop();
                std::this_thread::sleep_for(500ms);
                runner.stop();
            });
        const auto report = disk.run(runner, disk.target(), disk.keep(), &watcher);
        {
            const std::lock_guard lock(mutex);
            run_ended = true;
        }
        started.notify_all();
        presser.join();
        REQUIRE(has_started);
        CHECK(report.stop_requested);
        CHECK(report.killed);
        CHECK(report.outcome == comp::CallResult::stopped);
        REQUIRE(report.exit);
        CHECK(report.exit->signalled);
        CHECK_FALSE(runner.busy());
    }
}

TEST_CASE("real runner: a program that floods standard error does not stop the reading",
          "[companion][runner][real][integration]")
{
    Disk disk;
    disk.install(version_ok + section("keep", {started_line, "flood\terr\t3000000", finished_0}));
    comp::Runner runner = disk.make_runner();
    const auto report = disk.run(runner, disk.target(), disk.keep());
    CHECK(report.outcome == comp::CallResult::ran);
    CHECK(report.standard_error_cut);
    CHECK(report.standard_error.size() <= comp::max_kept_error_bytes);
    CHECK(report.standard_error.size() > comp::max_kept_error_bytes - 200);
}

TEST_CASE("real runner: a plan is checked and then run", "[companion][runner][real][integration]")
{
    Disk disk;
    comp::RunPlan plan;
    plan.plan = disk.path_of("plans/rig plan.adlplan");
    plan.out_folder = disk.path_of("out");
    const std::string rig_version = section("--version", {"out\tadl_rig 0.1.0 events 1"});
    const std::string run_events = section(
        "run",
        {R"(out	{"event":"started","events":1})",
         R"(out	{"event":"finished","exit_code":0,"completed":2,"failed":0,"skipped":0,"not_done":0,"run_folder":"/x/run"})"});

    SECTION("a plan that is not valid is not run")
    {
        disk.install(rig_version + section("check", {"out\tplan.adlplan: line 2, column 5: not a step", "exit\t3"}) +
                         run_events,
                     true);
        comp::Runner runner = disk.make_runner();
        const auto report = disk.run(runner, disk.target("adl_rig"), plan);
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.phase == comp::Phase::checking_plan);
        CHECK(report.meaning == comp::ExitMeaning::file_not_valid);
        CHECK(report.plan_check_lines == std::vector<std::string>{"plan.adlplan: line 2, column 5: not a step"});
        CHECK(report.events.empty());
    }
    SECTION("a plan that is valid is run")
    {
        disk.install(rig_version + section("check", {"out\tvalid"}) + run_events, true);
        comp::Runner runner = disk.make_runner();
        const auto report = disk.run(runner, disk.target("adl_rig"), plan);
        CHECK(report.outcome == comp::CallResult::ran);
        CHECK(report.phase == comp::Phase::running);
        CHECK(report.plan_check_lines == std::vector<std::string>{"valid"});
        const comp::PlanSummary summary = comp::summarize_plan(report);
        CHECK(summary.completed == 2);
        CHECK(summary.run_folder == "/x/run");
    }
}
