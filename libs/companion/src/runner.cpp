// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/companion/runner.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <span>
#include <string_view>
#include <utility>

namespace adl::companion
{

namespace
{

using namespace std::chrono_literals;

constexpr std::size_t read_buffer_size = std::size_t{16} * 1024;
// How long one read waits, and so how soon a press of Stop is acted on.
constexpr platform::Duration poll_interval = 100ms;
// The events a report keeps are at most this many bytes of lines in all, whatever their number.
constexpr std::size_t max_kept_event_bytes = std::size_t{8} * 1024 * 1024;
constexpr std::size_t max_kept_text_line = 4096;
constexpr std::size_t max_version_line = 200;

// The working folder of a call, which is gone when the call is.
struct WorkFolder
{
    platform::FileSystem& files;
    std::string path;

    WorkFolder(platform::FileSystem& files_, std::string path_) : files(files_), path(std::move(path_)) {}
    WorkFolder(const WorkFolder&) = delete;
    WorkFolder& operator=(const WorkFolder&) = delete;

    ~WorkFolder()
    {
        if (!path.empty())
        {
            remove_tree(files, path);
        }
    }
};

[[nodiscard]] std::string clipped(std::string_view text, std::size_t limit)
{
    if (text.size() <= limit)
    {
        return std::string(text);
    }
    return std::string(text.substr(0, limit)) + "...";
}

// What a program wrote, sorted out as it comes.
class Collector
{
public:
    // `events`: standard output is JSON lines. Otherwise it is text. `both_streams_as_text`: standard error lines
    // are kept as text too, in order (the check of a plan).
    Collector(bool events, bool both_streams_as_text, Observer* observer)
        : events_(events), both_streams_as_text_(both_streams_as_text), observer_(observer)
    {
    }

    void feed(platform::ProcessStream stream, std::string_view bytes)
    {
        LineReader& reader = stream == platform::ProcessStream::standard_output ? out_ : err_;
        reader.feed(bytes);
        drain(stream, reader);
    }

    void finish()
    {
        out_.finish();
        drain(platform::ProcessStream::standard_output, out_);
        err_.finish();
        drain(platform::ProcessStream::standard_error, err_);
    }

    void fill(Report& report)
    {
        report.started = std::move(started_);
        report.finished = std::move(finished_);
        report.events.reserve(events_kept_.size());
        for (auto& [event, size] : events_kept_)
        {
            report.events.push_back(std::move(event));
        }
        report.events_dropped = events_dropped_;
        report.text_lines.reserve(text_.size());
        for (const std::string& line : text_)
        {
            report.text_lines.push_back(line);
        }
        report.text_lines_dropped = text_dropped_;
        report.standard_error = std::move(error_text_);
        report.standard_error_cut = error_cut_;
        if (violation_ && report.detail.empty())
        {
            report.detail = *violation_;
        }
    }

    [[nodiscard]] const std::optional<std::string>& violation() const noexcept
    {
        return violation_;
    }
    [[nodiscard]] const ContractCheck& contract() const noexcept
    {
        return contract_;
    }
    [[nodiscard]] const std::deque<std::string>& text() const noexcept
    {
        return text_;
    }
    [[nodiscard]] std::optional<std::string> first_standard_output_line() const
    {
        return first_out_;
    }

private:
    void note(std::string sentence)
    {
        if (!violation_)
        {
            violation_ = std::move(sentence);
        }
    }

    void keep_text(std::string_view line)
    {
        text_.emplace_back(clipped(line, max_kept_text_line));
        if (text_.size() > max_kept_lines)
        {
            text_.pop_front();
            ++text_dropped_;
        }
    }

    void keep_event(Event event, std::size_t size)
    {
        events_kept_.emplace_back(std::move(event), size);
        events_bytes_ += size;
        while (events_kept_.size() > max_kept_lines ||
               (events_bytes_ > max_kept_event_bytes && events_kept_.size() > 1))
        {
            events_bytes_ -= events_kept_.front().second;
            events_kept_.pop_front();
            ++events_dropped_;
        }
    }

    void drain(platform::ProcessStream stream, LineReader& reader)
    {
        while (auto line = reader.next())
        {
            if (stream == platform::ProcessStream::standard_error)
            {
                error_line(*line);
            }
            else
            {
                output_line(*line);
            }
        }
    }

    void error_line(const Line& line)
    {
        if (line.too_long)
        {
            note("a line of standard error is longer than 1 MiB");
            return;
        }
        if (!error_cut_)
        {
            if (error_text_.size() + line.text.size() + 1 > max_kept_error_bytes)
            {
                error_cut_ = true;
            }
            else
            {
                error_text_ += line.text;
                error_text_ += '\n';
            }
        }
        if (both_streams_as_text_)
        {
            keep_text(line.text);
        }
        if (observer_ != nullptr)
        {
            observer_->text(platform::ProcessStream::standard_error, line.text);
        }
    }

    void output_line(const Line& line)
    {
        if (line.too_long)
        {
            note("a line of standard output is longer than 1 MiB");
            return;
        }
        if (!first_out_)
        {
            first_out_ = clipped(line.text, max_version_line);
        }
        if (!events_)
        {
            keep_text(line.text);
            if (observer_ != nullptr)
            {
                observer_->text(platform::ProcessStream::standard_output, line.text);
            }
            return;
        }
        auto event = parse_event(line.text);
        if (!event)
        {
            note("a line of standard output is not an event: " + std::string(to_string(event.error())));
            if (observer_ != nullptr)
            {
                observer_->text(platform::ProcessStream::standard_output, line.text);
            }
            return;
        }
        if (auto sentence = contract_.accept(*event))
        {
            note(std::move(*sentence));
        }
        if (event->name == "started" && !started_)
        {
            started_ = *event;
        }
        else if (event->name == "finished" && !finished_)
        {
            finished_ = *event;
        }
        if (observer_ != nullptr)
        {
            observer_->event(*event);
        }
        keep_event(std::move(*event), line.text.size());
    }

    bool events_;
    bool both_streams_as_text_;
    Observer* observer_;
    LineReader out_;
    LineReader err_;
    ContractCheck contract_;
    std::optional<std::string> violation_;
    std::optional<Event> started_;
    std::optional<Event> finished_;
    std::deque<std::pair<Event, std::size_t>> events_kept_;
    std::size_t events_bytes_ = 0;
    std::size_t events_dropped_ = 0;
    std::deque<std::string> text_;
    std::size_t text_dropped_ = 0;
    std::string error_text_;
    bool error_cut_ = false;
    std::optional<std::string> first_out_;
};

struct Ended
{
    std::optional<platform::ProcessExit> exit;
    bool stop_requested = false;
    bool killed = false;
    bool timed_out = false;
};

} // namespace

std::string Report::first_error_line() const
{
    const std::size_t end = standard_error.find('\n');
    return standard_error.substr(0, end);
}

std::vector<std::string> Report::last_error_lines(std::size_t count) const
{
    std::vector<std::string> lines;
    std::size_t at = 0;
    while (at < standard_error.size())
    {
        std::size_t end = standard_error.find('\n', at);
        if (end == std::string::npos)
        {
            end = standard_error.size();
        }
        lines.emplace_back(standard_error, at, end - at);
        at = end + 1;
    }
    if (lines.size() > count)
    {
        lines.erase(lines.begin(), lines.end() - static_cast<std::ptrdiff_t>(count));
    }
    return lines;
}

namespace
{

// Reads the program until it has ended and everything it wrote has been read, acting on presses of Stop. A press
// asks the program to stop; a second ends it. `deadline`, when given, ends it when it passes.
Ended pump(platform::Process& process, Collector& collector, std::atomic<int>& presses, platform::Clock& clock,
           std::optional<platform::Instant> deadline, platform::Duration exit_timeout)
{
    Ended ended;
    std::array<std::byte, read_buffer_size> buffer{};
    int handled = 0;
    bool closed = false;
    platform::Instant closed_at{};

    const auto feed = [&](const platform::ProcessOutput& output)
    { collector.feed(output.stream, std::string_view(reinterpret_cast<const char*>(buffer.data()), output.size)); };
    const auto act_on_presses = [&]
    {
        const int wanted = presses.load();
        while (handled < wanted)
        {
            if (handled == 0)
            {
                (void)process.request_stop();
                ended.stop_requested = true;
            }
            else if (!ended.killed)
            {
                (void)process.kill();
                ended.killed = true;
            }
            ++handled;
        }
    };
    const auto drain_what_is_left = [&]
    {
        for (;;)
        {
            const auto got = process.read(buffer, platform::Duration::zero());
            if (!got)
            {
                return;
            }
            feed(*got);
        }
    };

    for (;;)
    {
        act_on_presses();
        if (deadline && !ended.killed && clock.now() >= *deadline)
        {
            (void)process.kill();
            ended.killed = true;
            ended.timed_out = true;
        }
        if (!closed)
        {
            const auto got = process.read(buffer, poll_interval);
            if (got)
            {
                feed(*got);
                continue;
            }
            if (got.error().code == platform::ErrorCode::timeout)
            {
                // A program that has ended may leave its output open in a program it started.
                if (const auto done = process.wait(platform::Duration::zero()); done)
                {
                    ended.exit = *done;
                    drain_what_is_left();
                    break;
                }
                continue;
            }
            closed = true;
            closed_at = clock.now();
        }
        const auto done = process.wait(poll_interval);
        if (done)
        {
            ended.exit = *done;
            break;
        }
        if (done.error().code != platform::ErrorCode::timeout)
        {
            break;
        }
        if (!ended.killed && clock.now() - closed_at > exit_timeout)
        {
            (void)process.kill();
            ended.killed = true;
            ended.timed_out = true;
        }
    }
    collector.finish();
    return ended;
}

[[nodiscard]] std::vector<std::string_view> views_of(const Arguments& arguments)
{
    return {arguments.begin(), arguments.end()};
}

[[nodiscard]] std::string program_path(const Target& target, const licence::companion::Tool& tool)
{
    return join(target.folder, tool.file);
}

[[nodiscard]] const licence::companion::FileEntry* entry_of(const licence::companion::Manifest& manifest,
                                                            std::string_view path) noexcept
{
    const auto found = std::ranges::find_if(manifest.files, [&](const licence::companion::FileEntry& entry)
                                            { return entry.path == path; });
    return found == manifest.files.end() ? nullptr : &*found;
}

[[nodiscard]] bool all_digits(std::string_view text) noexcept
{
    return !text.empty() && text.size() <= 9 && std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; });
}

struct BusyGuard
{
    std::atomic<bool>& flag;
    ~BusyGuard()
    {
        flag.store(false);
    }
};

} // namespace

Runner::Runner(platform::FileSystem& files, platform::Processes& processes, platform::Clock& clock, Settings settings)
    : files_(files), processes_(processes), clock_(clock), settings_(std::move(settings))
{
}

void Runner::stop() noexcept
{
    if (busy_.load() && stop_presses_.load() < 2)
    {
        stop_presses_.fetch_add(1);
    }
}

Report Runner::run(const Target& target, const Call& call, Observer* observer)
{
    bool expected = false;
    if (!busy_.compare_exchange_strong(expected, true))
    {
        Report busy;
        busy.role = role_of(call);
        busy.outcome = CallResult::busy;
        busy.detail = "a companion is already running";
        return busy;
    }
    const BusyGuard guard{busy_};
    stop_presses_.store(0);
    return run_checked(target, call, observer);
}

bool Runner::ask_version(const Target& target, const licence::companion::Tool& tool,
                         const licence::companion::FileEntry& file, const std::string& work_folder, Report& report,
                         Observer* observer)
{
    const std::string key = target.folder + '\n' + tool.name + '\n' + file.sha512;
    {
        const std::lock_guard lock(versions_mutex_);
        if (versions_.contains(key))
        {
            return true;
        }
    }
    report.phase = Phase::asking_version;
    if (observer != nullptr)
    {
        observer->phase(Phase::asking_version);
    }
    if (auto hashed = check_file(files_, target.folder, file); !hashed)
    {
        report.outcome = CallResult::check_failed;
        report.failure = std::move(hashed.error());
        return false;
    }
    const Arguments arguments = version_arguments();
    const std::vector<std::string_view> views = views_of(arguments);
    const std::string program = program_path(target, tool);
    platform::ProcessSpec spec;
    spec.program = program;
    spec.arguments = views;
    spec.working_directory = work_folder;
    auto process = processes_.start(spec);
    if (!process)
    {
        report.outcome = CallResult::start_failed;
        report.start_error = process.error();
        report.detail = "the program could not be started for --version";
        return false;
    }
    Collector collector(false, false, nullptr);
    const Ended ended = pump(**process, collector, stop_presses_, clock_, clock_.now() + settings_.version_timeout,
                             settings_.exit_timeout);
    report.exit = ended.exit;
    report.stop_requested = ended.stop_requested;
    report.killed = ended.killed;
    collector.fill(report);
    const auto broken = [&](std::string sentence)
    {
        report.outcome = CallResult::contract_broken;
        report.detail = std::move(sentence);
        return false;
    };
    if (ended.timed_out && !ended.stop_requested)
    {
        return broken(tool.name + " --version did not end in time");
    }
    if (!ended.exit || ended.exit->signalled || ended.exit->code != 0)
    {
        if (ended.stop_requested)
        {
            report.outcome = CallResult::stopped;
            return false;
        }
        return broken(tool.name + " --version did not end with exit code 0");
    }
    const std::string line = collector.first_standard_output_line().value_or("");
    // "<name> <version> events <n>"
    std::vector<std::string_view> words;
    for (std::size_t at = 0; at <= line.size();)
    {
        const std::size_t end = std::min(line.find(' ', at), line.size());
        words.emplace_back(std::string_view(line).substr(at, end - at));
        at = end + 1;
    }
    if (words.size() != 4 || words[2] != "events" || !all_digits(words[3]) || words[0].empty() || words[1].empty())
    {
        return broken(tool.name + " --version wrote \"" + line + "\", not \"<name> <version> events <n>\"");
    }
    if (words[0] != tool.name)
    {
        return broken(tool.name + " --version says the program is " + std::string(words[0]));
    }
    const std::int64_t events = std::stoll(std::string(words[3]));
    if (events > known_events)
    {
        report.outcome = CallResult::check_failed;
        report.failure =
            Failure{Reason::needs_newer_window, tool.name + " speaks events " + std::to_string(events) +
                                                    ", and this window knows events " + std::to_string(known_events)};
        return false;
    }
    if (events < 1)
    {
        return broken(tool.name + " --version says events 0");
    }
    const std::lock_guard lock(versions_mutex_);
    versions_[key] = true;
    return true;
}

Report Runner::run_checked(const Target& target, const Call& call, Observer* observer)
{
    Report report;
    report.role = role_of(call);
    if (observer != nullptr)
    {
        observer->phase(Phase::checking_files);
    }

    // Steps 1 to 6, again.
    const licence::companion::Expect expect{settings_.keys, settings_.system};
    auto verified = check_folder(files_, target.folder, expect);
    if (!verified)
    {
        report.outcome = CallResult::check_failed;
        report.failure = std::move(verified.error());
        return report;
    }
    const licence::companion::Manifest& manifest = verified->manifest;
    const licence::companion::Tool* tool = tool_of(manifest, target.tool);
    const bool fills = tool != nullptr && std::ranges::any_of(tool->roles, [&](const std::string& word)
                                                              { return role_from_name(word) == report.role; });
    if (manifest.id != target.companion_id || !fills)
    {
        report.outcome = CallResult::check_failed;
        report.failure = Failure{Reason::files_differ, "the companion in " + target.folder +
                                                           " is not the one that was found: it has another id, or " +
                                                           "the tool no longer fills the role"};
        return report;
    }
    const licence::companion::FileEntry* file = entry_of(manifest, tool->file);
    if (file == nullptr)
    {
        report.outcome = CallResult::check_failed;
        report.failure = Failure{Reason::files_differ, "the program " + tool->file + " is not in the list of files"};
        return report;
    }

    // The command lines, so that a request that is wrong is refused before anything starts.
    std::expected<Arguments, Refusal> check_arguments = Arguments{};
    std::expected<Arguments, Refusal> run_arguments = Arguments{};
    if (const auto* keep = std::get_if<KeepRecord>(&call))
    {
        run_arguments = keep_arguments(*keep);
    }
    else if (const auto* audit = std::get_if<AuditRecord>(&call))
    {
        run_arguments = audit_arguments(*audit);
    }
    else
    {
        const RunPlan& plan = std::get<RunPlan>(call);
        check_arguments = check_plan_arguments(plan);
        run_arguments = run_plan_arguments(plan);
    }
    if (!check_arguments || !run_arguments)
    {
        report.outcome = CallResult::refused;
        report.detail = !check_arguments ? check_arguments.error() : run_arguments.error();
        return report;
    }

    // A working folder of its own for the call.
    std::string folder;
    platform::Error make_error{platform::ErrorCode::other, 0};
    for (int attempt = 0; attempt < 50 && folder.empty(); ++attempt)
    {
        const auto seconds = clock_.wall_time_seconds();
        const std::string name =
            "call-" + std::to_string(seconds ? *seconds : 0) + "-" + std::to_string(sequence_.fetch_add(1));
        const std::string candidate = join(settings_.work_root, name);
        const auto made = files_.make_directory(candidate);
        if (made)
        {
            folder = candidate;
        }
        else
        {
            make_error = made.error();
            if (made.error().code != platform::ErrorCode::already_exists)
            {
                break;
            }
        }
    }
    if (folder.empty())
    {
        report.outcome = CallResult::start_failed;
        report.start_error = make_error;
        report.detail = "the working folder of the call could not be made in " + settings_.work_root;
        return report;
    }
    const WorkFolder work(files_, folder);

    if (!ask_version(target, *tool, *file, folder, report, observer))
    {
        return report;
    }
    if (stop_presses_.load() > 0)
    {
        report.outcome = CallResult::stopped;
        return report;
    }

    const std::string program = program_path(target, *tool);
    // Starts the program for one phase and reads it to its end.
    const auto start = [&](Phase phase, const Arguments& arguments, Collector& collector) -> std::optional<Ended>
    {
        report.phase = phase;
        if (observer != nullptr)
        {
            observer->phase(phase);
        }
        if (auto hashed = check_file(files_, target.folder, *file); !hashed)
        {
            report.outcome = CallResult::check_failed;
            report.failure = std::move(hashed.error());
            return std::nullopt;
        }
        const std::vector<std::string_view> views = views_of(arguments);
        platform::ProcessSpec spec;
        spec.program = program;
        spec.arguments = views;
        spec.working_directory = folder;
        auto process = processes_.start(spec);
        if (!process)
        {
            report.outcome = CallResult::start_failed;
            report.start_error = process.error();
            report.detail = "the program could not be started";
            return std::nullopt;
        }
        return pump(**process, collector, stop_presses_, clock_, std::nullopt, settings_.exit_timeout);
    };

    if (report.role == Role::run_plan)
    {
        Collector checking(false, true, observer);
        const auto ended = start(Phase::checking_plan, *check_arguments, checking);
        if (!ended)
        {
            return report;
        }
        report.stop_requested = ended->stop_requested;
        report.killed = ended->killed;
        report.plan_check_exit = ended->exit;
        report.plan_check_lines.reserve(checking.text().size());
        for (const std::string& line : checking.text())
        {
            report.plan_check_lines.push_back(line);
        }
        report.exit = ended->exit;
        checking.fill(report);
        report.text_lines.clear();
        report.meaning = ended->exit ? exit_meaning(*ended->exit) : ExitMeaning::other;
        const bool valid = ended->exit && !ended->exit->signalled && ended->exit->code == 0;
        if (!valid)
        {
            report.outcome = ended->stop_requested ? CallResult::stopped : CallResult::ran;
            if (!ended->exit && !ended->stop_requested)
            {
                report.outcome = CallResult::contract_broken;
                report.detail = "it could not be learned how adl_rig check ended";
            }
            return report;
        }
        if (stop_presses_.load() > 0)
        {
            report.outcome = CallResult::stopped;
            return report;
        }
        report.standard_error.clear();
        report.standard_error_cut = false;
        report.detail.clear();
    }

    Collector running(true, false, observer);
    const auto ended = start(Phase::running, *run_arguments, running);
    if (!ended)
    {
        return report;
    }
    report.stop_requested = report.stop_requested || ended->stop_requested;
    report.killed = report.killed || ended->killed;
    report.exit = ended->exit;
    running.fill(report);
    if (!ended->exit)
    {
        report.outcome = report.stop_requested ? CallResult::stopped : CallResult::contract_broken;
        if (report.detail.empty())
        {
            report.detail = "it could not be learned how the program ended";
        }
        return report;
    }
    report.meaning = exit_meaning(*ended->exit);
    std::optional<std::string> broken = running.violation();
    if (!broken)
    {
        broken = running.contract().conclude(*ended->exit);
    }
    if (broken && report.detail.empty())
    {
        report.detail = *broken;
    }
    if (report.stop_requested && (broken || ended->exit->signalled))
    {
        report.outcome = CallResult::stopped;
    }
    else if (broken)
    {
        report.outcome = CallResult::contract_broken;
    }
    else
    {
        report.outcome = CallResult::ran;
    }
    return report;
}

} // namespace adl::companion
