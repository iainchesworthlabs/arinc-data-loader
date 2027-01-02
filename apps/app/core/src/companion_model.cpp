// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/app/companion_model.hpp"

#include "adl/companion/system.hpp"
#include "adl/licence/companion_keys.hpp"
#include "adl/licence/signed_file.hpp"
#include "adl/licence_platform/environment.hpp"
#include "adl/platform/paths.hpp"
#include "companion_worker.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMetaType>
#include <QStandardPaths>
#include <algorithm>
#include <filesystem>
#include <utility>

namespace adl::app
{

namespace
{

namespace comp = adl::companion;

[[nodiscard]] QString text_of(const std::string& text)
{
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

[[nodiscard]] std::string platform_path_of(const QString& native)
{
    return adl::platform::to_platform_path(std::filesystem::path{QDir::toNativeSeparators(native).toStdU16String()});
}

// A path as the person's system writes it: a chooser hands over a file: address, a field a path.
[[nodiscard]] QString local_path(const QString& text)
{
    if (text.startsWith(QLatin1String("file:")))
    {
        return QDir::toNativeSeparators(QUrl(text).toLocalFile());
    }
    return QDir::toNativeSeparators(text);
}

// The window's own program file. A program that is found on the PATH as a link, as the commands in /usr/bin of an
// installed package are, gets the folder of the link from Qt. What was installed with it is beside the file.
[[nodiscard]] QFileInfo own_program()
{
    const std::filesystem::path file = adl::platform::executable_path();
    return QFileInfo(file.empty() ? QCoreApplication::applicationFilePath()
                                  : text_of(adl::platform::to_platform_path(file)));
}

[[nodiscard]] std::size_t index_of(comp::Role role) noexcept
{
    return static_cast<std::size_t>(role);
}

void register_types()
{
    static const bool once = []
    {
        qRegisterMetaType<CompanionScan>("adl::app::CompanionScan");
        qRegisterMetaType<CompanionCall>("adl::app::CompanionCall");
        qRegisterMetaType<CompanionRequest>("adl::app::CompanionRequest");
        return true;
    }();
    static_cast<void>(once);
}

} // namespace

CompanionEnvironment CompanionModel::system_environment()
{
    CompanionEnvironment env;
    env.host_factory = system_host_factory();
    const QFileInfo own = own_program();
    const QString program = own.absolutePath();
    env.program_folder = platform_path_of(program);
    if (const auto settings = adl::licence_platform::environment_variable("ADL_SETTINGS_DIR"))
    {
        env.settings_directory = *settings;
    }
    env.user_data_directory = adl::platform::to_platform_path(adl::platform::user_data_directory());
    if (auto host = adl::platform::make_host())
    {
        env.host_name = (*host)->info().name;
    }
    // A release holds the public keys of the purpose `companion-root` that the owner made, and none of a test. It holds
    // no key of the purpose `companion`: those are in the signed list that the window finds.
    env.root_keys = adl::licence::signed_file::product_root_keys();
    env.system = std::string(adl::companion::build_system);
    // `adl_load` in the window's own folder, when it is there.
    const QString suffix = own.suffix().isEmpty() ? QString{} : QStringLiteral(".") + own.suffix();
    const QString loader = QDir(program).filePath(QStringLiteral("adl_load") + suffix);
    if (QFileInfo::exists(loader))
    {
        env.loader_program = platform_path_of(loader);
    }
    const QString temporary = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    env.work_parent = platform_path_of(temporary);
    const QString documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    env.runs_folder = platform_path_of(
        (documents.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::HomeLocation) : documents) +
        QStringLiteral("/ArincProRuns"));
    return env;
}

CompanionModel::CompanionModel(CompanionEnvironment environment, std::unique_ptr<AppSettings> settings, QObject* parent)
    : QObject(parent), environment_(std::move(environment)),
      settings_(settings != nullptr ? std::move(settings) : std::make_unique<AppSettings>())
{
    register_types();
    worker_ = new CompanionWorker(environment_);
    worker_->moveToThread(&thread_);
    connect(&thread_, &QThread::finished, worker_, &QObject::deleteLater);
    connect(this, &CompanionModel::scanRequested, worker_, &CompanionWorker::scan, Qt::QueuedConnection);
    connect(this, &CompanionModel::callRequested, worker_, &CompanionWorker::run, Qt::QueuedConnection);
    connect(worker_, &CompanionWorker::scanned, this, &CompanionModel::on_scanned, Qt::QueuedConnection);
    connect(worker_, &CompanionWorker::phase, this, &CompanionModel::on_phase, Qt::QueuedConnection);
    connect(worker_, &CompanionWorker::line, this, &CompanionModel::on_line, Qt::QueuedConnection);
    connect(worker_, &CompanionWorker::finished, this, &CompanionModel::on_call_finished, Qt::QueuedConnection);
    thread_.setObjectName(QStringLiteral("companion"));
    thread_.start();
    // Once, when the window starts, and not before it shows. With no key of the purpose `companion` the search
    // looks at nothing and says nothing.
    QMetaObject::invokeMethod(this, &CompanionModel::rescan, Qt::QueuedConnection);
}

CompanionModel::~CompanionModel()
{
    // A tool that is still running is ended: nothing is left behind that nobody holds.
    if (call_running_)
    {
        worker_->stop();
        worker_->stop();
    }
    thread_.quit();
    thread_.wait();
}

// ---- searching -------------------------------------------------------------------------------------------------

void CompanionModel::rescan()
{
    if (searching_ || call_running_)
    {
        return;
    }
    searching_ = true;
    Q_EMIT scanChanged();
    Q_EMIT scanRequested();
}

void CompanionModel::on_scanned(CompanionScan scan)
{
    scan_ = std::move(scan);
    searching_ = false;
    searched_ = true;
    Q_EMIT scanChanged();
}

bool CompanionModel::listVisible() const
{
    if (scan_.no_key)
    {
        return false;
    }
    return !scan_.rows.isEmpty() || (licence_offers_pro_ && searched_);
}

void CompanionModel::setLicenceOffersPro(bool offers)
{
    if (offers == licence_offers_pro_)
    {
        return;
    }
    licence_offers_pro_ = offers;
    Q_EMIT scanChanged();
}

QStringList CompanionModel::roots() const
{
    return scan_.roots;
}

int CompanionModel::toolCount() const
{
    int count = 0;
    for (const CompanionRow& row : scan_.rows)
    {
        if (row.usable)
        {
            count += static_cast<int>(row.tools.size());
        }
    }
    return count;
}

bool CompanionModel::canKeepRecord() const
{
    return scan_.offered[index_of(comp::Role::keep_record)];
}

bool CompanionModel::canAuditRecord() const
{
    return scan_.offered[index_of(comp::Role::audit_record)];
}

bool CompanionModel::canRunPlan() const
{
    return scan_.offered[index_of(comp::Role::run_plan)];
}

QString CompanionModel::searchNote() const
{
    if (scan_.cut_short)
    {
        return tr("Only the first %n folder(s) were looked at.", "", static_cast<int>(comp::max_companion_folders));
    }
    return {};
}

bool CompanionModel::keyListVisible() const
{
    return scan_.key_list.looked && listVisible();
}

QString CompanionModel::keyListSummary() const
{
    const CompanionKeyList& list = scan_.key_list;
    if (!list.looked)
    {
        return {};
    }
    if (!list.used)
    {
        return tr("No list of signing keys was found, or none is valid.");
    }
    return tr("The keys that sign Pro tools are in list number %1, in %2.")
        .arg(list.serial)
        .arg(QDir::toNativeSeparators(list.path));
}

QStringList CompanionModel::ignoredKeyLists() const
{
    QStringList sentences;
    for (const CompanionListRow& row : scan_.key_list.ignored)
    {
        sentences
            << tr("%1 was not used. %2").arg(QDir::toNativeSeparators(row.path), key_list_reason_sentence(row.reason));
    }
    return sentences;
}

QString CompanionModel::key_list_reason_sentence(int reason) const
{
    namespace keys = adl::licence::companion_keys;
    switch (static_cast<keys::Reason>(reason))
    {
    case keys::Reason::signature_missing:
        return tr("The list has no signature.");
    case keys::Reason::needs_newer_window:
        return tr("It was made for a newer version of ARINC Data Loader, or signed with a key that this version does "
                  "not know.");
    case keys::Reason::signature_invalid:
        return tr("The signature does not match the list.");
    case keys::Reason::root_key_withdrawn:
        return tr("The key that signed the list was withdrawn.");
    case keys::Reason::list_invalid:
        return tr("The list cannot be read.");
    case keys::Reason::rolled_back:
        return tr("A newer list was seen before.");
    case keys::Reason::unreadable:
        return tr("A file of the list could not be read.");
    case keys::Reason::list_missing:
        break;
    }
    return tr("The list cannot be used.");
}

QString CompanionModel::reason_sentence(int reason, const QString& detail) const
{
    Q_UNUSED(detail)
    switch (static_cast<comp::Reason>(reason))
    {
    case comp::Reason::needs_newer_window:
        return tr("These Pro tools need a newer version of ARINC Data Loader. This is version %1.")
            .arg(QCoreApplication::applicationVersion());
    case comp::Reason::files_differ:
        return tr("A file of these Pro tools was changed after it was signed, or is not there. Copy the Pro package "
                  "again.");
    case comp::Reason::signature_invalid:
        return tr("The signature does not match their files.");
    case comp::Reason::signature_missing:
        return tr("These Pro tools have no signature.");
    case comp::Reason::key_withdrawn:
        return tr("The key that signed these tools was withdrawn.");
    case comp::Reason::wrong_system:
        return tr("These Pro tools are for another system than this computer's (%1).")
            .arg(text_of(environment_.system));
    case comp::Reason::manifest_invalid:
        return tr("The list of the files of these Pro tools cannot be read.");
    case comp::Reason::unreadable:
        return tr("A file or folder of these Pro tools could not be read.");
    case comp::Reason::keys_unavailable:
        return tr("No list of signing keys was found, or none is valid, so these Pro tools cannot be checked.");
    case comp::Reason::manifest_missing:
        break;
    }
    return tr("These Pro tools cannot be used.");
}

QVariantList CompanionModel::companies() const
{
    const auto role_sentence = [](const QString& word)
    {
        if (word == QLatin1String("keep_record"))
        {
            return tr("Keeps the record of an operation in the archive");
        }
        if (word == QLatin1String("audit_record"))
        {
            return tr("Compares the record of an operation with a baseline");
        }
        return tr("Runs a load plan");
    };
    QVariantList list;
    for (const CompanionRow& row : scan_.rows)
    {
        QVariantMap map;
        map.insert(QStringLiteral("name"), row.name);
        map.insert(QStringLiteral("version"), row.version);
        map.insert(QStringLiteral("folder"), row.folder);
        map.insert(QStringLiteral("detail"), row.detail);
        const QString status = row.shadowed ? QStringLiteral("shadowed")
                               : row.usable ? QStringLiteral("ok")
                                            : QStringLiteral("failed");
        map.insert(QStringLiteral("status"), status);
        map.insert(QStringLiteral("signer"),
                   row.signer.isEmpty() ? QString{} : tr("Signed with the key %1.").arg(row.signer));
        QString sentence;
        if (row.shadowed)
        {
            sentence = tr("Another copy of these tools, in %1, is used instead.").arg(row.shadowed_by);
        }
        else if (!row.usable)
        {
            sentence = reason_sentence(row.reason, row.detail);
        }
        map.insert(QStringLiteral("sentence"), sentence);
        QVariantList tools;
        for (const CompanionRow::Tool& tool : row.tools)
        {
            QVariantMap shown;
            shown.insert(QStringLiteral("name"), tool.name);
            shown.insert(QStringLiteral("feature"), tool.feature);
            QStringList roles;
            for (const QString& word : tool.roles)
            {
                roles << role_sentence(word);
            }
            shown.insert(QStringLiteral("roles"), roles);
            tools.append(shown);
        }
        map.insert(QStringLiteral("tools"), tools);
        list.append(map);
    }
    return list;
}

// ---- settings --------------------------------------------------------------------------------------------------

QString CompanionModel::archiveFolder() const
{
    return settings_->proArchiveFolder();
}

void CompanionModel::setArchiveFolder(const QString& folder)
{
    settings_->setProArchiveFolder(local_path(folder));
    Q_EMIT settingsChanged();
}

QString CompanionModel::keyFile() const
{
    return settings_->proKeyFile();
}

void CompanionModel::setKeyFile(const QString& file)
{
    settings_->setProKeyFile(local_path(file));
    Q_EMIT settingsChanged();
}

QString CompanionModel::signedBy() const
{
    return settings_->proSignedBy();
}

void CompanionModel::setSignedBy(const QString& text)
{
    settings_->setProSignedBy(text.left(static_cast<qsizetype>(comp::max_signed_by)).simplified());
    Q_EMIT settingsChanged();
}

bool CompanionModel::keepAfterOperation() const
{
    return settings_->proKeepAfterOperation();
}

void CompanionModel::setKeepAfterOperation(bool enabled)
{
    settings_->setProKeepAfterOperation(enabled);
    Q_EMIT settingsChanged();
}

QString CompanionModel::copiesNote() const
{
    return settings_->proKeyFile().isEmpty() ? tr("The copies in the archive are not signed.")
                                             : tr("The copies in the archive are signed with the key file.");
}

QString CompanionModel::runsFolder() const
{
    return QDir::toNativeSeparators(text_of(environment_.runs_folder));
}

// ---- calls -----------------------------------------------------------------------------------------------------

void CompanionModel::begin(const CompanionRequest& request)
{
    call_automatic_ = request.automatic;
    call_role_ = request.role;
    call_running_ = true;
    have_call_ = true;
    call_phase_ = -1;
    stop_presses_ = 0;
    call_lines_.clear();
    call_ = {};
    call_.role = request.role;
    call_.automatic = request.automatic;
    kept_run_folder_.clear();
    Q_EMIT callChanged();
    if (!request.automatic)
    {
        Q_EMIT callStarted();
    }
    Q_EMIT callRequested(request);
}

void CompanionModel::keepRecord(const QString& record)
{
    if (call_running_ || record.isEmpty() || !canKeepRecord() || archiveFolder().isEmpty())
    {
        return;
    }
    CompanionRequest request;
    request.role = static_cast<int>(comp::Role::keep_record);
    request.target = scan_.offers[index_of(comp::Role::keep_record)];
    request.record_texts << record;
    request.archive = archiveFolder();
    request.key_file = keyFile();
    request.signed_by = keyFile().isEmpty() ? QString{} : signedBy();
    begin(request);
}

void CompanionModel::keepRecordAfterOperation(const QString& record)
{
    // Only when the person turned it on, and then without asking anything: the way it went is a line of the log.
    if (!keepAfterOperation() || record.isEmpty() || !canKeepRecord())
    {
        return;
    }
    if (archiveFolder().isEmpty())
    {
        Q_EMIT logNote(tr("The record was not kept: no archive folder is set in the Pro tools."), 1);
        return;
    }
    if (call_running_)
    {
        Q_EMIT logNote(tr("The record was not kept: a Pro tool was already running."), 1);
        return;
    }
    CompanionRequest request;
    request.role = static_cast<int>(comp::Role::keep_record);
    request.automatic = true;
    request.target = scan_.offers[index_of(comp::Role::keep_record)];
    request.record_texts << record;
    request.archive = archiveFolder();
    request.key_file = keyFile();
    request.signed_by = keyFile().isEmpty() ? QString{} : signedBy();
    begin(request);
}

void CompanionModel::auditRecord(const QString& record, const QUrl& baseline, const QString& target_id)
{
    if (call_running_ || record.isEmpty() || !canAuditRecord() || !baseline.isLocalFile())
    {
        return;
    }
    CompanionRequest request;
    request.role = static_cast<int>(comp::Role::audit_record);
    request.target = scan_.offers[index_of(comp::Role::audit_record)];
    request.record_texts << record;
    request.baseline = QDir::toNativeSeparators(baseline.toLocalFile());
    request.target_id = target_id.trimmed();
    begin(request);
}

void CompanionModel::runPlan(const QUrl& plan)
{
    if (call_running_ || !canRunPlan() || !plan.isLocalFile())
    {
        return;
    }
    CompanionRequest request;
    request.role = static_cast<int>(comp::Role::run_plan);
    request.target = scan_.offers[index_of(comp::Role::run_plan)];
    request.plan = QDir::toNativeSeparators(plan.toLocalFile());
    begin(request);
}

void CompanionModel::keepRunRecords()
{
    if (call_running_ || !callCanKeepRecords() || !canKeepRecord() || archiveFolder().isEmpty())
    {
        return;
    }
    CompanionRequest request;
    request.role = static_cast<int>(comp::Role::keep_record);
    request.target = scan_.offers[index_of(comp::Role::keep_record)];
    request.run_records_folder = kept_run_folder_;
    request.archive = archiveFolder();
    request.key_file = keyFile();
    request.signed_by = keyFile().isEmpty() ? QString{} : signedBy();
    const QString run_folder = kept_run_folder_;
    begin(request);
    // The records of this run stay offered when the keep ends, for another try.
    kept_run_folder_ = run_folder;
}

void CompanionModel::stop()
{
    if (!call_running_ || stop_presses_ >= 2)
    {
        return;
    }
    ++stop_presses_;
    // A press before the tool's call has begun (its first phase has not come) is kept, and given when it does: the
    // runner has no call to stop until then.
    if (call_phase_ >= 0)
    {
        worker_->stop();
    }
    Q_EMIT callChanged();
}

void CompanionModel::dismissResult()
{
    if (call_running_ || !have_call_)
    {
        return;
    }
    have_call_ = false;
    call_ = {};
    call_lines_.clear();
    Q_EMIT callChanged();
}

QString CompanionModel::suggestTargetId(const QString& thw_id_pos) const
{
    QString id;
    for (const QChar c : thw_id_pos.toLower())
    {
        const bool plain =
            (c >= QLatin1Char('a') && c <= QLatin1Char('z')) || (c >= QLatin1Char('0') && c <= QLatin1Char('9'));
        id += plain ? c : QLatin1Char('-');
    }
    while (id.startsWith(QLatin1Char('-')))
    {
        id.remove(0, 1);
    }
    return id.left(63);
}

void CompanionModel::retranslate()
{
    Q_EMIT scanChanged();
    Q_EMIT settingsChanged();
    Q_EMIT callChanged();
}

void CompanionModel::on_phase(int phase)
{
    const bool first = call_phase_ < 0;
    call_phase_ = phase;
    if (first)
    {
        for (int press = 0; press < stop_presses_; ++press)
        {
            worker_->stop();
        }
    }
    Q_EMIT callChanged();
}

void CompanionModel::on_line(QString text)
{
    // What the tool reports is kept to a few hundred lines; the window shows the last ones.
    call_lines_ << text;
    if (call_lines_.size() > 300)
    {
        call_lines_.removeFirst();
    }
    Q_EMIT callChanged();
}

void CompanionModel::on_call_finished(CompanionCall call)
{
    call_ = std::move(call);
    call_running_ = false;
    kept_run_folder_.clear();
    if (call_.report.role == comp::Role::run_plan && call_.report.outcome == comp::CallResult::ran)
    {
        const comp::PlanSummary summary = comp::summarize_plan(call_.report);
        if (call_.report.phase == comp::Phase::running && !summary.records_folder.empty())
        {
            kept_run_folder_ = QDir::toNativeSeparators(text_of(summary.records_folder));
        }
    }
    say_end(call_);
    Q_EMIT callChanged();
}

void CompanionModel::say_end(const CompanionCall& call)
{
    // One line in the activity log for every call. The licence line of a tool is one of its lines of standard
    // error: it is not an error, and the window does not act on it.
    for (const std::string& line : call.report.last_error_lines(5))
    {
        if (call.report.outcome == comp::CallResult::ran &&
            (call.report.meaning == comp::ExitMeaning::good || call.report.meaning == comp::ExitMeaning::not_good) &&
            !line.empty())
        {
            Q_EMIT logNote(tr("Pro tool: %1").arg(text_of(line)), 0);
        }
    }
    const QString sentence = callSentence();
    if (!sentence.isEmpty())
    {
        Q_EMIT logNote(sentence, callTone() == QLatin1String("ok") ? 0 : callTone() == QLatin1String("fail") ? 3 : 1);
    }
}

QString CompanionModel::callRole() const
{
    return text_of(std::string(comp::role_name(static_cast<comp::Role>(call_role_))));
}

QString CompanionModel::callTitle() const
{
    if (!have_call_)
    {
        return {};
    }
    switch (static_cast<comp::Role>(call_role_))
    {
    case comp::Role::keep_record:
        return tr("Keep the record");
    case comp::Role::audit_record:
        return tr("Compare with a baseline");
    case comp::Role::run_plan:
        return tr("Run a plan");
    }
    return {};
}

QString CompanionModel::callPhase() const
{
    if (!call_running_)
    {
        return {};
    }
    switch (static_cast<comp::Phase>(call_phase_))
    {
    case comp::Phase::checking_files:
        return tr("Checking the files of the Pro tools...");
    case comp::Phase::asking_version:
        return tr("Asking the tool for its version...");
    case comp::Phase::checking_plan:
        return tr("Checking the plan...");
    case comp::Phase::running:
        return tr("Running...");
    }
    return tr("Starting...");
}

QString CompanionModel::callState() const
{
    return !have_call_ ? QStringLiteral("none") : call_running_ ? QStringLiteral("running") : QStringLiteral("done");
}

QString CompanionModel::callTone() const
{
    if (!have_call_ || call_running_)
    {
        return QStringLiteral("neutral");
    }
    const comp::Report& report = call_.report;
    switch (report.outcome)
    {
    case comp::CallResult::ran:
        if (report.meaning == comp::ExitMeaning::good)
        {
            return QStringLiteral("ok");
        }
        return report.meaning == comp::ExitMeaning::not_good ? QStringLiteral("warn") : QStringLiteral("fail");
    case comp::CallResult::stopped:
        return QStringLiteral("neutral");
    default:
        return QStringLiteral("fail");
    }
}

QString CompanionModel::callSentence() const
{
    if (!have_call_ || call_running_)
    {
        return {};
    }
    const comp::Report& report = call_.report;
    switch (report.outcome)
    {
    case comp::CallResult::busy:
        return tr("Another Pro tool is already running.");
    case comp::CallResult::refused:
        if (call_.records_given == 0 && report.role == comp::Role::keep_record)
        {
            return tr("There is no record to keep.");
        }
        return tr("This window could not make a command for the tool. This is a fault of the window.");
    case comp::CallResult::check_failed:
        return report.failure
                   ? reason_sentence(static_cast<int>(report.failure->reason), text_of(report.failure->detail))
                   : tr("These Pro tools cannot be used.");
    case comp::CallResult::start_failed:
        if (!call_.problem.isEmpty())
        {
            return tr("The Pro tool could not be started: %1.").arg(call_.problem);
        }
        return tr("The Pro tool could not be started (%1).")
            .arg(report.start_error ? QString::fromLatin1(adl::platform::to_string(report.start_error->code))
                                    : QStringLiteral("?"));
    case comp::CallResult::contract_broken:
        return tr("The Pro tool did not do what its contract says. It ended with exit code %1.")
            .arg(report.exit ? QString::number(report.exit->code) : QStringLiteral("?"));
    case comp::CallResult::stopped:
        return tr("Stopped.");
    case comp::CallResult::ran:
        break;
    }

    // The tool ran to its end. What it says depends on how it ended and on the role.
    switch (report.meaning)
    {
    case comp::ExitMeaning::good:
    case comp::ExitMeaning::not_good:
        break;
    case comp::ExitMeaning::options_not_taken:
        return tr("The tool did not take the options that this window gave it. This is a fault of the window or of the "
                  "tool. Copy the details and report it.");
    case comp::ExitMeaning::file_not_valid:
        return report.phase == comp::Phase::checking_plan ? tr("The plan is not valid.")
                                                          : tr("The tool read a file and found it not valid.");
    case comp::ExitMeaning::loader_unavailable:
        return tr("The tool could not find adl_load, or adl_load speaks an events number that the tool does not know.");
    case comp::ExitMeaning::not_licensed:
        return tr("The licence does not cover this tool.");
    case comp::ExitMeaning::file_not_usable:
        return tr("The tool could not read or make a file or folder.");
    case comp::ExitMeaning::other:
        return tr("The tool ended with exit code %1, which this window does not know.")
            .arg(report.exit ? QString::number(report.exit->code) : QStringLiteral("?"));
    case comp::ExitMeaning::ended_by_system:
        return tr("The tool was ended by the system.");
    }
    const bool good = report.meaning == comp::ExitMeaning::good;
    switch (report.role)
    {
    case comp::Role::keep_record:
    {
        const int total = call_.kept_total + call_.already_kept_total;
        QString text = tr("Kept %n record(s) in the archive.", "", total);
        if (call_.already_kept_total > 0)
        {
            text += QLatin1Char(' ') + tr("%n of them were already there.", "", call_.already_kept_total);
        }
        text +=
            QLatin1Char(' ') + (call_.signed_copies ? tr("The copies are signed.") : tr("The copies are not signed."));
        return text;
    }
    case comp::Role::audit_record:
    {
        const comp::AuditSummary summary = comp::summarize_audit(report);
        if (good)
        {
            return tr("The record matches the baseline.");
        }
        return tr("%n finding(s) against the baseline.", "", static_cast<int>(summary.findings.value_or(0)));
    }
    case comp::Role::run_plan:
    {
        const comp::PlanSummary summary = comp::summarize_plan(report);
        const QString counts = tr("%1 completed, %2 failed, %3 skipped, %4 not done.")
                                   .arg(summary.completed.value_or(0))
                                   .arg(summary.failed.value_or(0))
                                   .arg(summary.skipped.value_or(0))
                                   .arg(summary.not_done.value_or(0));
        return (good ? tr("The plan ran.") : tr("The plan ran, and not every step went well.")) + QLatin1Char(' ') +
               counts;
    }
    }
    return {};
}

QStringList CompanionModel::callToolLines() const
{
    QStringList lines;
    if (!have_call_ || call_running_)
    {
        return lines;
    }
    const comp::Report& report = call_.report;
    if (report.plan_check_exit && report.phase == comp::Phase::checking_plan)
    {
        for (const std::string& line : report.plan_check_lines)
        {
            lines << text_of(line);
        }
        return lines;
    }
    if (report.outcome == comp::CallResult::ran && report.meaning != comp::ExitMeaning::good &&
        report.meaning != comp::ExitMeaning::not_good)
    {
        const std::string first = report.first_error_line();
        if (!first.empty())
        {
            lines << text_of(first);
        }
    }
    else if (report.outcome == comp::CallResult::contract_broken)
    {
        for (const std::string& line : report.last_error_lines(5))
        {
            lines << text_of(line);
        }
    }
    else if (report.outcome == comp::CallResult::ran && report.meaning == comp::ExitMeaning::not_good)
    {
        const std::string detail = [&]() -> std::string
        {
            if (report.role == comp::Role::run_plan)
            {
                return comp::summarize_plan(report).detail;
            }
            return report.role == comp::Role::audit_record ? comp::summarize_audit(report).detail
                                                           : comp::summarize_keep(report).detail;
        }();
        if (!detail.empty())
        {
            lines << text_of(detail);
        }
    }
    return lines;
}

QString CompanionModel::callDetails() const
{
    if (!have_call_ || call_running_)
    {
        return {};
    }
    const comp::Report& report = call_.report;
    QStringList lines;
    lines << QStringLiteral("role: %1").arg(callRole());
    lines << QStringLiteral("outcome: %1").arg(static_cast<int>(report.outcome));
    if (report.exit)
    {
        lines << QStringLiteral("exit: %1 %2")
                     .arg(report.exit->signalled ? QStringLiteral("signal") : QStringLiteral("code"))
                     .arg(report.exit->code);
    }
    if (report.failure)
    {
        lines << QStringLiteral("check: %1: %2")
                     .arg(text_of(std::string(adl::licence::companion::reason_name(report.failure->reason))),
                          text_of(report.failure->detail));
    }
    if (!report.detail.empty())
    {
        lines << QStringLiteral("detail: %1").arg(text_of(report.detail));
    }
    if (!call_.problem.isEmpty())
    {
        lines << QStringLiteral("problem: %1").arg(call_.problem);
    }
    if (report.stop_requested)
    {
        lines << QStringLiteral("stop requested%1")
                     .arg(report.killed ? QStringLiteral(", and the program was ended") : QString{});
    }
    for (const std::string& line : report.last_error_lines(5))
    {
        lines << QStringLiteral("stderr: %1").arg(text_of(line));
    }
    return lines.join(QLatin1Char('\n'));
}

bool CompanionModel::callOffersLicence() const
{
    return have_call_ && !call_running_ && call_.report.outcome == comp::CallResult::ran &&
           call_.report.meaning == comp::ExitMeaning::not_licensed;
}

QString CompanionModel::callFolder() const
{
    if (!have_call_ || call_running_ || call_.report.outcome != comp::CallResult::ran)
    {
        return {};
    }
    switch (call_.report.role)
    {
    case comp::Role::keep_record:
        return call_.archive.isEmpty() ? QString{} : QDir::toNativeSeparators(call_.archive);
    case comp::Role::audit_record:
        return QDir::toNativeSeparators(text_of(comp::summarize_audit(call_.report).run_folder));
    case comp::Role::run_plan:
        return QDir::toNativeSeparators(text_of(comp::summarize_plan(call_.report).run_folder));
    }
    return {};
}

QString CompanionModel::callReportFile() const
{
    if (!have_call_ || call_running_ || call_.report.outcome != comp::CallResult::ran ||
        call_.report.role != comp::Role::audit_record)
    {
        return {};
    }
    return QDir::toNativeSeparators(text_of(comp::summarize_audit(call_.report).report_file));
}

bool CompanionModel::callCanKeepRecords() const
{
    return have_call_ && !call_running_ && !kept_run_folder_.isEmpty() && canKeepRecord() && !archiveFolder().isEmpty();
}

} // namespace adl::app
