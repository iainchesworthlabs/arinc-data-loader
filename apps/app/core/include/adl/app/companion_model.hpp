// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The loader's side of the companion seam (docs/plan/companion-seam.md, sections 6 to 9): the Pro tools that are
// installed on this computer, the three things the window can ask of them, and what it says of each.
//
// A Pro tool is a separate program. The library `adl::companion` finds it, checks it and starts it, and this model
// puts that on a worker thread of its own and into properties a window can bind to. The window never waits for a
// tool: a search and a call run on the worker, and their lines and their end arrive as signals.
//
// The three roles are `keep_record` (put the record of the operation that just ended in the archive),
// `audit_record` (compare that record with a baseline) and `run_plan` (check a load plan, then run it). A button
// for a role is offered where a companion that fills it was found and checked, and nowhere else. Nothing here reads
// a licence: a tool with no licence stops with its own sentence, and the model shows that sentence and a way to the
// Licence window. The model never downloads, never connects, and never counts.
//
// Everything a person reads is made here, translated when it is read, so a language switch (`retranslate()`) changes
// the words the window holds. A sentence of a tool is English, shown quoted and marked as the tool's.

#include "adl/app/host_access.hpp"
#include "adl/app/settings.hpp"
#include "adl/companion/runner.hpp"
#include "adl/companion/search.hpp"
#include "adl/companion/summary.hpp"
#include "adl/licence/signed_file.hpp"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QThread>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <array>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace adl::app
{

// What the model needs of the computer, so that a test can give it any files, any programs and any key.
struct CompanionEnvironment
{
    // Called once, on the worker's thread. The real one is `system_host_factory()`.
    HostFactory host_factory;
    // Where to look (companion::roots_for): the folder of the window's program, the value of ADL_SETTINGS_DIR (empty
    // for none), the user's data folder and the host's name, all as platform paths (UTF-8, '/').
    std::string program_folder;
    std::string settings_directory;
    std::string user_data_directory;
    std::string host_name;
    // The trust anchor: the public keys of the purpose `companion-root` that a release holds
    // (`signed_file::product_root_keys()`; none until the owner adds them). With one, the keys that a companion is
    // checked against come from the signed list of signing keys that the window finds (companion::choose_key_list),
    // and `keys` is not used. With none, `keys` is used as it is, and a release has none of the purpose `companion`,
    // so no window looks for a companion.
    std::vector<adl::licence::signed_file::TrustedKey> root_keys;
    // The keys a companion is checked against when there is no root key: only a test gives any.
    std::vector<adl::licence::signed_file::TrustedKey> keys;
    // `windows-x64`, `linux-x64` or `macos-arm64` (adl/companion/system.hpp).
    std::string system;
    // `adl_load` in the window's own folder, or empty when there is none: it is given to `adl_rig` as `--loader`.
    std::string loader_program;
    // A folder that exists, in which the model makes a folder of its own for the files of its calls, and removes it
    // again. The runs of the tools go to `runs_folder` (made if it is not there, and the parent has to be).
    std::string work_parent;
    std::string runs_folder;
};

// What a search found, as plain data (a signal carries it from the worker).
struct CompanionRow
{
    QString folder;
    QString id;
    QString name;
    QString version;
    QString signer;
    bool usable = false;
    bool shadowed = false;
    QString shadowed_by;
    // The reason a check failed (an adl::companion::Reason), or -1 when none did.
    int reason = -1;
    QString detail;
    // The tools: name, feature and the roles it fills (their words).
    struct Tool
    {
        QString name;
        QString feature;
        QStringList roles;
    };
    QList<Tool> tools;
};

// A list of signing keys that a search found and did not use, and why.
struct CompanionListRow
{
    QString path;
    // An adl::licence::companion_keys::Reason.
    int reason = 0;
    QString detail;
};

// The list of signing keys that the window used, when it has a root key.
struct CompanionKeyList
{
    // The window has a root key, so the keys of a companion come from a list.
    bool looked = false;
    // A list is in use: its serial, its file and the root key that signed it.
    bool used = false;
    long long serial = 0;
    QString path;
    QString signer;
    int key_count = 0;
    // The lists that were found and not used.
    QList<CompanionListRow> ignored;
};

struct CompanionScan
{
    QStringList roots;
    QList<CompanionRow> rows;
    bool no_key = false;
    // The window has a root key, and no list of signing keys is valid: the companions found were not checked.
    bool keys_unavailable = false;
    CompanionKeyList key_list;
    bool cut_short = false;
    // For each role (adl::companion::Role as an index): the tool that fills it, or an empty folder.
    std::array<adl::companion::Target, 3> offers;
    std::array<bool, 3> offered{};
};

// What the worker is asked to do for a role.
struct CompanionRequest
{
    int role = 0;
    bool automatic = false;
    adl::companion::Target target;
    // keep_record and audit_record: the text of records to write for the call (the tool is given the files).
    QStringList record_texts;
    // keep_record: the folder of a run whose records are kept (every `.json` below it that is a record).
    QString run_records_folder;
    QString archive;
    QString key_file;
    QString signed_by;
    // audit_record.
    QString baseline;
    QString target_id;
    // run_plan.
    QString plan;
};

// What the worker sends at the end of a call.
struct CompanionCall
{
    adl::companion::Report report;
    // The role asked, and whether the window did it without being asked each time (the setting).
    int role = 0;
    bool automatic = false;
    // keep_record may run in more than one batch of records; these are the sums of them all. `batch_report` is the
    // report of the last batch run, as `report` is for every other role.
    int kept_total = 0;
    int already_kept_total = 0;
    QStringList kept_paths;
    bool signed_copies = false;
    QString archive;
    int records_given = 0;
    // What the window could not do before it started anything: a record that could not be written.
    QString problem;
};

class CompanionWorker;

class CompanionModel : public QObject
{
    Q_OBJECT

    // ---- what was found ----
    Q_PROPERTY(bool searching READ searching NOTIFY scanChanged)
    Q_PROPERTY(bool searched READ searched NOTIFY scanChanged)
    // The list of Pro tools is reached from the Licence window when something was found (a companion, or one that
    // failed a check, which the list says why), or when the licence in force offers Pro and the list says that none
    // was found. A Community window with no Pro tools shows nothing and points to nothing.
    Q_PROPERTY(bool listVisible READ listVisible NOTIFY scanChanged)
    Q_PROPERTY(bool licenceOffersPro READ licenceOffersPro WRITE setLicenceOffersPro NOTIFY scanChanged)
    Q_PROPERTY(QStringList roots READ roots NOTIFY scanChanged)
    Q_PROPERTY(QVariantList companies READ companies NOTIFY scanChanged)
    Q_PROPERTY(int toolCount READ toolCount NOTIFY scanChanged)
    Q_PROPERTY(QString searchNote READ searchNote NOTIFY scanChanged)
    // The list of the keys that sign Pro tools: shown with the list of Pro tools when the window has a root key. The
    // summary says which list is in use or that none is valid, and `ignoredKeyLists` says, for each list that was
    // found and not used, why.
    Q_PROPERTY(bool keyListVisible READ keyListVisible NOTIFY scanChanged)
    Q_PROPERTY(QString keyListSummary READ keyListSummary NOTIFY scanChanged)
    Q_PROPERTY(QStringList ignoredKeyLists READ ignoredKeyLists NOTIFY scanChanged)
    // A button is offered only for a role that a companion that was found and checked fills.
    Q_PROPERTY(bool canKeepRecord READ canKeepRecord NOTIFY scanChanged)
    Q_PROPERTY(bool canAuditRecord READ canAuditRecord NOTIFY scanChanged)
    Q_PROPERTY(bool canRunPlan READ canRunPlan NOTIFY scanChanged)

    // ---- the settings of keep_record ----
    Q_PROPERTY(QString archiveFolder READ archiveFolder WRITE setArchiveFolder NOTIFY settingsChanged)
    Q_PROPERTY(QString keyFile READ keyFile WRITE setKeyFile NOTIFY settingsChanged)
    Q_PROPERTY(QString signedBy READ signedBy WRITE setSignedBy NOTIFY settingsChanged)
    Q_PROPERTY(bool keepAfterOperation READ keepAfterOperation WRITE setKeepAfterOperation NOTIFY settingsChanged)
    Q_PROPERTY(QString copiesNote READ copiesNote NOTIFY settingsChanged)
    Q_PROPERTY(QString runsFolder READ runsFolder CONSTANT)

    // ---- a call ----
    // A call is running. The window is not left alone with it: closing asks, and Stop is there.
    Q_PROPERTY(bool busy READ busy NOTIFY callChanged)
    // The loader's port is in use by a plan that runs, so the window starts no operation of its own.
    Q_PROPERTY(bool holdsLoaderPort READ holdsLoaderPort NOTIFY callChanged)
    Q_PROPERTY(QString callRole READ callRole NOTIFY callChanged)
    Q_PROPERTY(QString callTitle READ callTitle NOTIFY callChanged)
    Q_PROPERTY(QString callPhase READ callPhase NOTIFY callChanged)
    Q_PROPERTY(QStringList callLines READ callLines NOTIFY callChanged)
    // A result is on show: "none", "running" or "done".
    Q_PROPERTY(QString callState READ callState NOTIFY callChanged)
    Q_PROPERTY(QString callTone READ callTone NOTIFY callChanged)
    Q_PROPERTY(QString callSentence READ callSentence NOTIFY callChanged)
    // What a tool said, as the tool wrote it, to show quoted and as the tool's.
    Q_PROPERTY(QStringList callToolLines READ callToolLines NOTIFY callChanged)
    // The facts of the call that a person who looks into it is asked for: the exit code, what was compared.
    Q_PROPERTY(QString callDetails READ callDetails NOTIFY callChanged)
    Q_PROPERTY(bool callOffersLicence READ callOffersLicence NOTIFY callChanged)
    // A folder the call made that the window offers to open, and a file in it.
    Q_PROPERTY(QString callFolder READ callFolder NOTIFY callChanged)
    Q_PROPERTY(QString callReportFile READ callReportFile NOTIFY callChanged)
    Q_PROPERTY(bool callCanKeepRecords READ callCanKeepRecords NOTIFY callChanged)
    // How many times Stop was pressed during the call: the first asks, the second ends the program.
    Q_PROPERTY(int callStopPresses READ callStopPresses NOTIFY callChanged)
    Q_PROPERTY(bool callAutomatic READ callAutomatic NOTIFY callChanged)

public:
    explicit CompanionModel(CompanionEnvironment environment, std::unique_ptr<AppSettings> settings = {},
                            QObject* parent = nullptr);
    ~CompanionModel() override;

    // The environment of this computer: the loader's folder, ADL_SETTINGS_DIR, the user's folder, the release's
    // keys (none of the purpose `companion` yet), the system of this build, `adl_load` beside the window if it is
    // there, and the folders for the work and the runs.
    [[nodiscard]] static CompanionEnvironment system_environment();

    [[nodiscard]] bool searching() const noexcept
    {
        return searching_;
    }
    [[nodiscard]] bool searched() const noexcept
    {
        return searched_;
    }
    [[nodiscard]] bool listVisible() const;
    [[nodiscard]] bool licenceOffersPro() const noexcept
    {
        return licence_offers_pro_;
    }
    void setLicenceOffersPro(bool offers);
    [[nodiscard]] QStringList roots() const;
    [[nodiscard]] QVariantList companies() const;
    [[nodiscard]] int toolCount() const;
    [[nodiscard]] QString searchNote() const;
    [[nodiscard]] bool keyListVisible() const;
    [[nodiscard]] QString keyListSummary() const;
    [[nodiscard]] QStringList ignoredKeyLists() const;
    [[nodiscard]] bool canKeepRecord() const;
    [[nodiscard]] bool canAuditRecord() const;
    [[nodiscard]] bool canRunPlan() const;

    [[nodiscard]] QString archiveFolder() const;
    void setArchiveFolder(const QString& folder);
    [[nodiscard]] QString keyFile() const;
    void setKeyFile(const QString& file);
    [[nodiscard]] QString signedBy() const;
    void setSignedBy(const QString& text);
    [[nodiscard]] bool keepAfterOperation() const;
    void setKeepAfterOperation(bool enabled);
    [[nodiscard]] QString copiesNote() const;
    [[nodiscard]] QString runsFolder() const;

    [[nodiscard]] bool busy() const noexcept
    {
        return call_running_;
    }
    [[nodiscard]] bool holdsLoaderPort() const noexcept
    {
        return call_running_ && call_role_ == static_cast<int>(adl::companion::Role::run_plan);
    }
    [[nodiscard]] QString callRole() const;
    [[nodiscard]] QString callTitle() const;
    [[nodiscard]] QString callPhase() const;
    [[nodiscard]] QStringList callLines() const
    {
        return call_lines_;
    }
    [[nodiscard]] QString callState() const;
    [[nodiscard]] QString callTone() const;
    [[nodiscard]] QString callSentence() const;
    [[nodiscard]] QStringList callToolLines() const;
    [[nodiscard]] QString callDetails() const;
    [[nodiscard]] bool callOffersLicence() const;
    [[nodiscard]] QString callFolder() const;
    [[nodiscard]] QString callReportFile() const;
    [[nodiscard]] bool callCanKeepRecords() const;
    [[nodiscard]] int callStopPresses() const noexcept
    {
        return stop_presses_;
    }
    [[nodiscard]] bool callAutomatic() const noexcept
    {
        return call_automatic_;
    }

    // Searches again (the window does it once when it starts, and when the person asks).
    Q_INVOKABLE void rescan();

    // Keeps the record of the operation that just ended: `record` is its text (LoaderModel::recordText). Nothing
    // happens without a record, a companion that fills the role, or an archive folder (the window asks for one first).
    Q_INVOKABLE void keepRecord(const QString& record);
    // The record of an operation that has just ended, when the person turned on keeping every one: kept without a
    // question, and what happened is a line of the activity log. Does nothing when the setting is off.
    Q_INVOKABLE void keepRecordAfterOperation(const QString& record);
    // Compares that record with the baseline in `baseline`, for the target of the baseline called `target_id`.
    Q_INVOKABLE void auditRecord(const QString& record, const QUrl& baseline, const QString& target_id);
    // Checks the load plan in `plan` and runs it.
    Q_INVOKABLE void runPlan(const QUrl& plan);
    // Keeps the records that the run on show made (keep_record over them).
    Q_INVOKABLE void keepRunRecords();
    // The first press asks the tool to stop, the second ends it.
    Q_INVOKABLE void stop();
    // Puts the result away.
    Q_INVOKABLE void dismissResult();
    // The id of a target of a baseline that a THW_ID_POS may be: lower case, and '-' for what an id has no place for.
    Q_INVOKABLE QString suggestTargetId(const QString& thw_id_pos) const;
    // The words changed language.
    Q_INVOKABLE void retranslate();
    // Puts a note in the activity log: the licence line of a tool, and how an automatic keep went.
    // (A signal, so that the loader's log is the window's one place for lines.)

Q_SIGNALS:
    void scanChanged();
    void settingsChanged();
    void callChanged();
    // A call that the person asked for has begun: the window shows it. An automatic call does not ask for this.
    void callStarted();
    // The person asked to see the licence (the tool said exit code 5).
    void licenceRequested();
    // A line for the activity log. `severity` is 0 info, 1 note, 2 warning, 3 error.
    void logNote(QString text, int severity);

    // Internal: to the worker.
    void scanRequested();
    void callRequested(adl::app::CompanionRequest request);
    // Internal: to the worker, from any thread.

private Q_SLOTS:
    void on_scanned(adl::app::CompanionScan scan);
    void on_phase(int phase);
    void on_line(QString text);
    void on_call_finished(adl::app::CompanionCall call);

private:
    friend class CompanionWorker;

    void begin(const CompanionRequest& request);
    void say_end(const CompanionCall& call);
    [[nodiscard]] adl::companion::Role role() const
    {
        return static_cast<adl::companion::Role>(call_role_);
    }
    [[nodiscard]] QString reason_sentence(int reason, const QString& detail) const;
    [[nodiscard]] QString key_list_reason_sentence(int reason) const;

    CompanionEnvironment environment_;
    std::unique_ptr<AppSettings> settings_;
    QThread thread_;
    CompanionWorker* worker_ = nullptr;

    bool searching_ = false;
    bool searched_ = false;
    bool licence_offers_pro_ = false;
    CompanionScan scan_;

    bool call_running_ = false;
    bool call_automatic_ = false;
    int call_role_ = 0;
    int call_phase_ = -1;
    int stop_presses_ = 0;
    bool have_call_ = false;
    QStringList call_lines_;
    CompanionCall call_;
    // The run on show (the folder the tool made) after a plan, kept for "Keep the records".
    QString kept_run_folder_;
};

} // namespace adl::app
