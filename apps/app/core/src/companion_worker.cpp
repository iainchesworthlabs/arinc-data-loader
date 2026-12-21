// SPDX-License-Identifier: GPL-3.0-or-later
#include "companion_worker.hpp"

#include "adl/app/text.hpp"
#include "adl/companion/folder.hpp"
#include "adl/licence_platform/locations.hpp"
#include "adl/platform/paths.hpp"

#include <QCoreApplication>
#include <QDir>
#include <algorithm>
#include <cstddef>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace adl::app
{

namespace
{

namespace comp = adl::companion;
namespace plat = adl::platform;

// How many records one start of `keep` is given (the library's limit is 256).
constexpr std::size_t keep_batch = 200;
// The most records of a run that one call keeps.
constexpr std::size_t max_run_records = 5000;

[[nodiscard]] QString native(const std::string& path)
{
    return QDir::toNativeSeparators(to_qstring(path));
}

[[nodiscard]] std::string platform_path(const QString& text)
{
    return plat::to_platform_path(std::filesystem::path{QDir::toNativeSeparators(text).toStdU16String()});
}

[[nodiscard]] QString basename_of(const std::string& path)
{
    const auto at = path.find_last_of('/');
    return to_qstring(at == std::string::npos ? path : path.substr(at + 1));
}

// Writes `text` to a new file `path` through the platform's file system.
[[nodiscard]] bool write_new_file(plat::FileSystem& files, const std::string& path, const QString& text)
{
    auto file = files.create(path, plat::CreateMode::exclusive);
    if (!file)
    {
        return false;
    }
    const QByteArray bytes = text.toUtf8();
    const auto written =
        (*file)->write(std::as_bytes(std::span{bytes.constData(), static_cast<std::size_t>(bytes.size())}));
    return written.has_value() && (*file)->close().has_value();
}

// What a tool's event says, in one line for the window's list of what the tool reports. The words are the tool's.
[[nodiscard]] QString event_line(const comp::Event& event)
{
    QString text = QString::fromStdString(event.name);
    for (const char* key :
         {"target_id", "step", "do", "try", "result", "reason", "file", "path", "findings", "kept", "already_kept"})
    {
        const licence::json::Value* value = event.find(key);
        if (value == nullptr)
        {
            continue;
        }
        QString shown;
        if (const std::string* string = value->as_string())
        {
            shown = to_qstring(*string);
        }
        else if (const std::int64_t* number = value->as_integer())
        {
            shown = QString::number(*number);
        }
        else if (const bool* flag = std::get_if<bool>(&value->data))
        {
            shown = *flag ? QStringLiteral("true") : QStringLiteral("false");
        }
        if (!shown.isEmpty())
        {
            text += QStringLiteral(" %1=%2").arg(QString::fromLatin1(key), shown);
        }
    }
    return text;
}

// What the window says of the list of signing keys that it used and of the ones it found and did not use.
void fill_key_list(CompanionKeyList& out, const comp::KeyListChoice& choice)
{
    out.looked = true;
    if (const comp::ListFound* used = choice.used())
    {
        out.used = true;
        out.serial = used->serial;
        out.path = to_qstring(used->path);
        if (used->verified)
        {
            out.signer = to_qstring(used->verified->root_key_id);
            out.key_count = static_cast<int>(used->verified->list.keys.size());
        }
    }
    for (const comp::ListFound& list : choice.found)
    {
        if (!list.used && list.failure)
        {
            out.ignored.append(CompanionListRow{to_qstring(list.path), static_cast<int>(list.failure->reason),
                                                to_qstring(list.failure->detail)});
        }
    }
}

// The same keys, in the same order and with the same dates.
[[nodiscard]] bool same_keys(const std::vector<licence::signed_file::TrustedKey>& a,
                             const std::vector<licence::signed_file::TrustedKey>& b)
{
    return std::ranges::equal(a, b,
                              [](const licence::signed_file::TrustedKey& x, const licence::signed_file::TrustedKey& y)
                              {
                                  return x.key_id == y.key_id && x.purpose == y.purpose && x.key == y.key &&
                                         x.not_before == y.not_before && x.not_after == y.not_after &&
                                         x.revoked_from == y.revoked_from;
                              });
}

class Watch final : public comp::Observer
{
public:
    explicit Watch(CompanionWorker& worker) : worker_(worker) {}

    void phase(comp::Phase phase) override
    {
        Q_EMIT worker_.phase(static_cast<int>(phase));
    }
    void event(const comp::Event& event) override
    {
        Q_EMIT worker_.line(event_line(event));
    }
    void text(plat::ProcessStream stream, std::string_view line) override
    {
        const QString shown = to_qstring(line);
        Q_EMIT worker_.line(stream == plat::ProcessStream::standard_error ? QStringLiteral("stderr: ") + shown : shown);
    }

private:
    CompanionWorker& worker_;
};

} // namespace

CompanionWorker::CompanionWorker(CompanionEnvironment environment, QObject* parent)
    : QObject(parent), environment_(std::move(environment))
{
}

CompanionWorker::~CompanionWorker()
{
    {
        const std::lock_guard lock(runner_mutex_);
        runner_.reset();
    }
    if (lease_.host != nullptr && !work_folder_.empty())
    {
        comp::remove_tree(lease_.host->files(), work_folder_);
    }
}

void CompanionWorker::stop() noexcept
{
    const std::lock_guard lock(runner_mutex_);
    if (runner_)
    {
        runner_->stop();
    }
}

bool CompanionWorker::ensure_host(QString& why)
{
    if (lease_.host != nullptr)
    {
        return true;
    }
    if (host_failed_)
    {
        why = host_problem_;
        return false;
    }
    if (!environment_.host_factory)
    {
        host_failed_ = true;
        host_problem_ = QStringLiteral("no host");
        why = host_problem_;
        return false;
    }
    auto made = environment_.host_factory();
    if (!made)
    {
        host_failed_ = true;
        host_problem_ = made.error();
        why = host_problem_;
        return false;
    }
    lease_ = std::move(*made);
    return true;
}

comp::Settings CompanionWorker::runner_settings(const std::vector<licence::signed_file::TrustedKey>& keys) const
{
    comp::Settings settings;
    settings.keys = keys;
    settings.system = environment_.system;
    settings.work_root = work_folder_;
    return settings;
}

CompanionWorker::KeysNow CompanionWorker::keys_now(plat::FileSystem& files) const
{
    KeysNow now;
    if (environment_.root_keys.empty())
    {
        now.keys = environment_.keys;
        return now;
    }
    licence_platform::Roots base;
    base.settings_directory = environment_.settings_directory;
    base.user_data_directory = environment_.user_data_directory;
    base.host_name = environment_.host_name;
    const comp::KeyListPlaces places = comp::key_list_places_for(base, environment_.program_folder);
    now.from_list = true;
    now.choice = comp::choose_key_list(files, places, environment_.root_keys);
    now.keys = now.choice.keys();
    // Only a window writes the highest serial seen. A file that cannot be written leaves the choice as it is.
    static_cast<void>(comp::remember_key_list(files, places, now.choice));
    return now;
}

void CompanionWorker::scan()
{
    CompanionScan result;
    QString why;
    if (!ensure_host(why))
    {
        Q_EMIT scanned(result);
        return;
    }
    licence_platform::Roots base;
    base.settings_directory = environment_.settings_directory;
    base.user_data_directory = environment_.user_data_directory;
    base.host_name = environment_.host_name;
    const std::vector<comp::Root> roots = comp::roots_for(base, environment_.program_folder);
    const KeysNow now = keys_now(lease_.host->files());
    const licence::companion::Expect expect{now.keys, environment_.system};
    // With a root key and no key from a valid list, nothing can be checked: each companion folder says so.
    const bool unchecked = now.from_list && !comp::has_companion_key(now.keys) && !now.choice.no_root_key;
    const comp::Search found = unchecked
                                   ? comp::search_without_keys(lease_.host->files(), roots,
                                                               "no list of signing keys was found, or none is valid")
                                   : comp::search(lease_.host->files(), roots, expect);
    result.no_key = found.no_key || now.choice.no_root_key;
    result.keys_unavailable = found.keys_unavailable;
    result.cut_short = found.cut_short || now.choice.cut_short;
    if (now.from_list && !now.choice.no_root_key)
    {
        fill_key_list(result.key_list, now.choice);
    }
    // With no key a window looks for nothing and says nothing: no folder is named either.
    for (const comp::Root& root : found.roots)
    {
        if (!result.no_key)
        {
            result.roots << native(root.path);
        }
    }
    for (const comp::Found& entry : found.found)
    {
        CompanionRow row;
        row.folder = native(entry.folder);
        row.shadowed = entry.shadowed;
        row.shadowed_by = native(entry.shadowed_by);
        row.usable = entry.usable();
        if (entry.verified)
        {
            const licence::companion::Manifest& manifest = entry.verified->manifest;
            row.id = to_qstring(manifest.id);
            row.name = to_qstring(manifest.name);
            row.version = to_qstring(manifest.version);
            row.signer = to_qstring(entry.verified->key_id);
            for (const licence::companion::Tool& tool : manifest.tools)
            {
                CompanionRow::Tool shown;
                shown.name = to_qstring(tool.name);
                shown.feature = to_qstring(tool.feature);
                for (const std::string& word : tool.roles)
                {
                    if (comp::role_from_name(word))
                    {
                        shown.roles << to_qstring(word);
                    }
                }
                row.tools.append(std::move(shown));
            }
        }
        else if (entry.failure)
        {
            row.name = basename_of(entry.folder);
            row.reason = static_cast<int>(entry.failure->reason);
            row.detail = to_qstring(entry.failure->detail);
        }
        result.rows.append(std::move(row));
    }
    for (const comp::Role role : comp::all_roles)
    {
        const auto index = static_cast<std::size_t>(role);
        if (const auto offer = comp::offer_for(found, role))
        {
            result.offers[index] = *offer;
            result.offered[index] = true;
        }
    }
    Q_EMIT scanned(result);
}

void CompanionWorker::run(CompanionRequest request)
{
    CompanionCall call;
    call.role = request.role;
    call.automatic = request.automatic;
    call.report.role = static_cast<comp::Role>(request.role);
    const auto end = [&](comp::CallResult outcome, const QString& problem)
    {
        call.report.outcome = outcome;
        call.problem = problem;
        Q_EMIT finished(call);
    };

    QString why;
    if (!ensure_host(why))
    {
        end(comp::CallResult::start_failed, why);
        return;
    }
    plat::FileSystem& files = lease_.host->files();
    // The folder for the files of the calls, made once.
    if (work_folder_.empty())
    {
        const std::string name = "adl-pro-" + std::to_string(QCoreApplication::applicationPid());
        const std::string path = comp::join(environment_.work_parent, name);
        const auto made = files.make_directory(path);
        if (!made && made.error().code != plat::ErrorCode::already_exists)
        {
            end(comp::CallResult::start_failed, QStringLiteral("the folder for the tool's files could not be made"));
            return;
        }
        work_folder_ = path;
    }
    // The keys are chosen again for each call, as every other check is: a list of signing keys that arrived, or that
    // withdrew a key, since the search is seen here.
    const KeysNow now = keys_now(files);
    if (now.from_list && !comp::has_companion_key(now.keys))
    {
        call.report.outcome = comp::CallResult::check_failed;
        call.report.failure =
            comp::Failure{comp::Reason::keys_unavailable, "no list of signing keys was found, or none is valid"};
        Q_EMIT finished(call);
        return;
    }
    {
        const std::lock_guard lock(runner_mutex_);
        if (!runner_ || !same_keys(runner_keys_, now.keys))
        {
            runner_ = std::make_unique<comp::Runner>(files, lease_.host->processes(), lease_.host->clock(),
                                                     runner_settings(now.keys));
            runner_keys_ = now.keys;
        }
    }
    // The runs go to a folder that is made if it is not there (its parent has to be).
    if (!environment_.runs_folder.empty() && !files.stat(environment_.runs_folder))
    {
        static_cast<void>(files.make_directory(environment_.runs_folder));
    }

    // The files that the call is given: the records that the window writes for it, in a folder of their own.
    std::vector<std::string> record_files;
    std::string records_folder;
    if (!request.record_texts.isEmpty())
    {
        records_folder = comp::join(work_folder_, "records-" + std::to_string(++sequence_));
        if (!files.make_directory(records_folder))
        {
            end(comp::CallResult::start_failed, QStringLiteral("the folder for the record could not be made"));
            return;
        }
        int number = 0;
        for (const QString& text : request.record_texts)
        {
            const std::string path = comp::join(records_folder, "record-" + std::to_string(++number) + ".json");
            if (!write_new_file(files, path, text))
            {
                comp::remove_tree(files, records_folder);
                end(comp::CallResult::start_failed, QStringLiteral("the record could not be written"));
                return;
            }
            record_files.push_back(path);
        }
    }
    const auto clean = [&]
    {
        if (!records_folder.empty())
        {
            comp::remove_tree(files, records_folder);
        }
    };

    Watch watch(*this);
    const comp::Role role = static_cast<comp::Role>(request.role);
    if (role == comp::Role::keep_record)
    {
        if (!request.run_records_folder.isEmpty())
        {
            const auto found =
                comp::find_files(files, platform_path(request.run_records_folder), ".json", max_run_records);
            record_files.insert(record_files.end(), found.paths.begin(), found.paths.end());
        }
        call.records_given = static_cast<int>(record_files.size());
        call.archive = request.archive;
        if (record_files.empty())
        {
            clean();
            end(comp::CallResult::refused, QStringLiteral("there is no record to keep"));
            return;
        }
        // In batches, so that no command line is longer than the system allows.
        for (std::size_t first = 0; first < record_files.size(); first += keep_batch)
        {
            comp::KeepRecord keep;
            const std::size_t last = std::min(record_files.size(), first + keep_batch);
            keep.records.reserve(last - first);
            for (std::size_t at = first; at < last; ++at)
            {
                keep.records.push_back(record_files[at]);
            }
            keep.archive = platform_path(request.archive);
            keep.key_file = request.key_file.isEmpty() ? std::string{} : platform_path(request.key_file);
            keep.signed_by = request.signed_by.toStdString();
            call.report = runner_->run(request.target, keep, &watch);
            call.report.role = role;
            if (call.report.outcome != comp::CallResult::ran || call.report.meaning != comp::ExitMeaning::good)
            {
                break;
            }
            const comp::KeepSummary summary = comp::summarize_keep(call.report);
            call.kept_total += static_cast<int>(summary.kept.value_or(0));
            call.already_kept_total += static_cast<int>(summary.already_kept.value_or(0));
            call.signed_copies = summary.signed_copies;
            for (const comp::KeptFile& file : summary.files)
            {
                call.kept_paths << native(file.path);
            }
        }
    }
    else if (role == comp::Role::audit_record)
    {
        comp::AuditRecord audit;
        audit.baseline = platform_path(request.baseline);
        audit.target_id = request.target_id.toStdString();
        audit.records_folder = records_folder;
        audit.out_folder = environment_.runs_folder;
        call.report = runner_->run(request.target, audit, &watch);
    }
    else
    {
        comp::RunPlan plan;
        plan.plan = platform_path(request.plan);
        plan.out_folder = environment_.runs_folder;
        plan.loader = environment_.loader_program;
        call.report = runner_->run(request.target, plan, &watch);
    }
    clean();
    Q_EMIT finished(call);
}

} // namespace adl::app
