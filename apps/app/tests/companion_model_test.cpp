// SPDX-License-Identifier: GPL-3.0-or-later
// The loader's Pro tools (adl/app/companion_model.hpp): the search, what the list says, the buttons that exist only
// for a role that a companion that was found and checked fills, and the three roles run against scripted programs on
// the fake platform. The library under it (adl::companion) has its own tests; these are about what the window is told.

#include "adl/app/companion_model.hpp"
#include "adl/app/settings.hpp"
#include "adl/companion/folder.hpp"
#include "adl/licence/companion_keys.hpp"
#include "adl/licence/test_keys.hpp"
#include "built_companion.hpp"
#include "built_key_list.hpp"
#include "fake_host.hpp"
#include "scratch_settings.hpp"
#include "test_classes.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QScopeGuard>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <chrono>
#include <expected>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <system_error>
#include <vector>

using namespace adl::app;
using namespace adl::fake;
using namespace std::chrono_literals;
namespace plat = adl::platform;

namespace
{

constexpr const char* system_name = "linux-x64";
constexpr const char* tools_folder = "/settings/companions/pro";

ChildAction line(std::string text)
{
    return ChildAction::write_out(std::move(text) + "\n");
}

const std::string started_line = R"({"event":"started","program":"adl_records","version":"0.1.0","events":1})";
const std::string keep_events_end =
    R"({"event":"finished","result":"completed","reason":"completed","detail":null,"exit_code":0,)"
    R"("kept":1,"already_kept":0,"not_records":null,"archive":"/archive"})";

using Behaviour = std::function<plat::Result<ChildScript>(const FakeStart&)>;

// A companion on the fake file system, with its programs scripted, and a model over it.
struct Rig
{
    FakeSystem system;
    std::mutex mutex;
    // What the programs were started with: "<tool>|<arguments joined by a space>".
    std::vector<std::string> started;
    // What the first record the program was given held when it was started.
    std::string record_seen;
    std::map<std::string, Behaviour> behaviour;
    CompanionEnvironment environment;

    explicit Rig(std::vector<adl::test::ToolSpec> tools = default_tools(), bool with_keys = true, bool present = true)
    {
        if (present)
        {
            std::vector<std::pair<std::string, std::string>> files{{"README.txt", "text"}};
            for (const adl::test::ToolSpec& tool : tools)
            {
                files.emplace_back(tool.file, "program " + tool.name);
            }
            const auto built = adl::test::build_companion("adl-pro", system_name, tools, files, "0.1.0");
            adl::test::put(system.host().fake_files(), built, tools_folder);
            for (const adl::test::ToolSpec& tool : tools)
            {
                add_program(tool.name);
            }
        }
        system.host().fake_files().put("/work/.keep", "");
        environment.host_factory = [this]() -> std::expected<HostLease, QString>
        {
            HostLease lease;
            lease.host = &system.host();
            return lease;
        };
        environment.program_folder = "/app";
        environment.settings_directory = "/settings";
        environment.user_data_directory = "/user";
        environment.host_name = "linux";
        if (with_keys)
        {
            const auto keys = adl::licence::test_keys::companion_trusted();
            environment.keys.assign(keys.begin(), keys.end());
        }
        environment.system = system_name;
        environment.loader_program = "/app/adl_load";
        environment.work_parent = "/work";
        environment.runs_folder = "/runs";
    }

    // The window has the test root key as its trust anchor and no signing key of its own: the keys come from lists.
    void use_root_key()
    {
        environment.keys.clear();
        const auto roots = adl::licence::test_keys::companion_root_trusted();
        environment.root_keys = std::vector<adl::licence::signed_file::TrustedKey>(roots.begin(), roots.end());
    }

    // A list in the user's folder (here the settings folder, which ADL_SETTINGS_DIR names).
    void put_list(std::int64_t serial, std::vector<adl::licence::companion_keys::ListedKey> keys, int days = 0)
    {
        adl::test::put(system.host().fake_files(), adl::test::build_key_list(serial, std::move(keys), days),
                       "/settings");
    }

    static std::vector<adl::test::ToolSpec> default_tools()
    {
        return {{"adl_records", "bin/adl_records", "pro.records", {"keep_record", "audit_record"}},
                {"adl_rig", "bin/adl_rig", "pro.automation", {"run_plan"}}};
    }

    void add_program(const std::string& tool)
    {
        system.host().fake_processes().add_program(
            std::string(tools_folder) + "/bin/" + tool,
            [this, tool](const FakeStart& start) -> plat::Result<ChildScript>
            {
                std::string joined;
                for (const std::string& argument : start.arguments)
                {
                    joined += (joined.empty() ? "" : " ") + argument;
                }
                {
                    const std::lock_guard lock(mutex);
                    started.push_back(tool + "|" + joined);
                }
                ChildScript script;
                if (!start.arguments.empty() && start.arguments[0] == "--version")
                {
                    script.actions = {line(tool + " 0.1.0 events 1")};
                    return script;
                }
                if (start.arguments.size() > 1 && start.arguments[0] == "keep")
                {
                    const auto bytes = system.host().fake_files().get(start.arguments[1]);
                    const std::lock_guard lock(mutex);
                    if (bytes)
                    {
                        record_seen.assign(reinterpret_cast<const char*>(bytes->data()), bytes->size());
                    }
                }
                const auto found = behaviour.find(tool + "|" + start.arguments.front());
                if (found == behaviour.end())
                {
                    return script;
                }
                return found->second(start);
            });
    }

    static Behaviour events(std::vector<std::string> lines, int code, std::string error = "")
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

    [[nodiscard]] std::string started_text()
    {
        const std::lock_guard lock(mutex);
        std::string all;
        for (const std::string& entry : started)
        {
            all += entry + "\n";
        }
        return all;
    }

    [[nodiscard]] std::unique_ptr<AppSettings> settings()
    {
        return std::make_unique<AppSettings>(
            std::make_unique<QSettings>(adl::test::scratch_settings().file(), QSettings::IniFormat));
    }
};

void wait_for_the_search(CompanionModel& model)
{
    QTRY_VERIFY_WITH_TIMEOUT(model.searched() && !model.searching(), 20000);
}

void wait_for_the_call(CompanionModel& model)
{
    QTRY_VERIFY_WITH_TIMEOUT(!model.busy(), 20000);
}

const QString a_record = QStringLiteral(R"({"format": 1, "kind": "adl-operation-record", "operation": "information"})");

} // namespace

void CompanionModelTest::init()
{
    adl::test::scratch_settings().next();
}

// An installed Linux package starts the window through a link in /usr/bin, and its companions are beside the program.
void CompanionModelTest::a_window_started_through_a_link_looks_beside_its_own_file()
{
    const QFileInfo own(QCoreApplication::applicationFilePath());
    const QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const QString link = folder.filePath(own.fileName());
    std::error_code error;
    std::filesystem::create_symlink(own.canonicalFilePath().toStdU16String(), link.toStdU16String(), error);
    if (error)
    {
        QSKIP("This system makes no link here.");
    }
    // By its name alone, as a menu entry and a shell start it.
    const QByteArray path = qgetenv("PATH");
    const auto restore = qScopeGuard([&path] { qputenv("PATH", path); });
    qputenv("PATH", QFile::encodeName(folder.path()));
    QProcess program;
    program.start(own.fileName(), {QStringLiteral("--program-folder")});
    if (!program.waitForFinished() || program.exitStatus() != QProcess::NormalExit || program.exitCode() != 0)
    {
        QSKIP("This system does not start the program through a link.");
    }
    QCOMPARE(QString::fromUtf8(program.readAllStandardOutput()), own.canonicalPath());
}

void CompanionModelTest::a_companion_that_was_found_is_listed_with_its_tools_and_roles()
{
    Rig rig;
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QVERIFY(model.listVisible());
    QCOMPARE(model.roots(), QStringList{QDir::toNativeSeparators(QStringLiteral("/settings/companions"))});
    const QVariantList companies = model.companies();
    QCOMPARE(companies.size(), 1);
    const QVariantMap company = companies.front().toMap();
    QCOMPARE(company.value("status").toString(), QStringLiteral("ok"));
    QCOMPARE(company.value("version").toString(), QStringLiteral("0.1.0"));
    QVERIFY(company.value("signer").toString().contains(QStringLiteral("test-companion")));
    QVERIFY(company.value("sentence").toString().isEmpty());
    const QVariantList tools = company.value("tools").toList();
    QCOMPARE(tools.size(), 2);
    QCOMPARE(tools[0].toMap().value("name").toString(), QStringLiteral("adl_records"));
    QCOMPARE(tools[0].toMap().value("roles").toStringList().size(), 2);
    QCOMPARE(tools[1].toMap().value("roles").toStringList().size(), 1);
    QCOMPARE(model.toolCount(), 2);
    QVERIFY(model.canKeepRecord());
    QVERIFY(model.canAuditRecord());
    QVERIFY(model.canRunPlan());
}

void CompanionModelTest::a_community_window_with_nothing_found_shows_and_points_to_nothing()
{
    Rig rig({}, true, false);
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QVERIFY(model.companies().isEmpty());
    // No Pro package and no paid licence: no entry, and no button for a role.
    QVERIFY(!model.listVisible());
    QVERIFY(!model.canKeepRecord());
    QVERIFY(!model.canAuditRecord());
    QVERIFY(!model.canRunPlan());
    // A licence that offers Pro with no Pro package: the list can be opened and says that none was found.
    model.setLicenceOffersPro(true);
    QVERIFY(model.listVisible());
    QVERIFY(model.companies().isEmpty());
    QVERIFY(!model.roots().isEmpty());
    model.setLicenceOffersPro(false);
    QVERIFY(!model.listVisible());
}

void CompanionModelTest::a_window_with_no_key_looks_for_nothing_and_says_nothing()
{
    Rig rig(Rig::default_tools(), false);
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    model.setLicenceOffersPro(true);
    QVERIFY(model.companies().isEmpty());
    QVERIFY(model.roots().isEmpty());
    QVERIFY(!model.listVisible());
    QVERIFY(!model.canKeepRecord());
    QVERIFY(!model.canRunPlan());
}

void CompanionModelTest::a_role_is_offered_only_when_a_tool_that_was_checked_fills_it()
{
    Rig rig({{"adl_rig", "bin/adl_rig", "pro.automation", {"run_plan"}}});
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QVERIFY(model.canRunPlan());
    QVERIFY(!model.canKeepRecord());
    QVERIFY(!model.canAuditRecord());
}

void CompanionModelTest::a_companion_that_fails_a_check_is_listed_with_its_reason_and_offers_nothing()
{
    Rig rig;
    rig.system.host().fake_files().put(std::string(tools_folder) + "/README.txt", "changed after it was signed");
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QVERIFY(model.listVisible());
    const QVariantMap company = model.companies().front().toMap();
    QCOMPARE(company.value("status").toString(), QStringLiteral("failed"));
    QVERIFY(company.value("sentence").toString().contains(QStringLiteral("was changed after it was signed")));
    QVERIFY(!company.value("detail").toString().isEmpty());
    QVERIFY(company.value("tools").toList().isEmpty());
    QVERIFY(!model.canKeepRecord());
    QVERIFY(!model.canAuditRecord());
    QVERIFY(!model.canRunPlan());
}

void CompanionModelTest::with_a_root_key_the_keys_of_a_companion_come_from_the_list_in_the_users_folder()
{
    Rig rig;
    rig.use_root_key();
    rig.put_list(3, {adl::test::listed_test_companion()});
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QVERIFY(model.listVisible());
    QCOMPARE(model.companies().size(), 1);
    QCOMPARE(model.companies().front().toMap().value("status").toString(), QStringLiteral("ok"));
    QVERIFY(model.canKeepRecord());
    QVERIFY(model.canRunPlan());
    QVERIFY(model.keyListVisible());
    QVERIFY2(model.keyListSummary().contains(QStringLiteral("list number 3")), qPrintable(model.keyListSummary()));
    QVERIFY(model.ignoredKeyLists().isEmpty());
    // The window remembered the serial, as it does the licence clock.
    const auto seen = rig.system.host().fake_files().get("/settings/companion-keys-seen.json");
    QVERIFY(seen.has_value());
    QCOMPARE(QString::fromLatin1(reinterpret_cast<const char*>(seen->data()), static_cast<qsizetype>(seen->size())),
             QStringLiteral("{\"format\": 1, \"highest_serial\": 3}\n"));
}

void CompanionModelTest::with_a_root_key_and_no_valid_list_the_companions_say_that_nothing_was_checked()
{
    Rig rig;
    rig.use_root_key();
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    // The companion that is there is listed, unchecked, with the one reason, and nothing is offered.
    QVERIFY(model.listVisible());
    QCOMPARE(model.companies().size(), 1);
    const QVariantMap company = model.companies().front().toMap();
    QCOMPARE(company.value("status").toString(), QStringLiteral("failed"));
    QVERIFY2(company.value("sentence")
                 .toString()
                 .contains(QStringLiteral("No list of signing keys was found, or none is valid")),
             qPrintable(company.value("sentence").toString()));
    QVERIFY(!model.canKeepRecord());
    QVERIFY(!model.canAuditRecord());
    QVERIFY(!model.canRunPlan());
    QVERIFY(model.keyListVisible());
    QVERIFY(model.keyListSummary().contains(QStringLiteral("No list of signing keys")));
    // Nothing was written: no list was used.
    QVERIFY(!rig.system.host().fake_files().get("/settings/companion-keys-seen.json").has_value());

    // With no Pro package at all, a community window shows nothing and points to nothing.
    Rig empty({}, true, false);
    empty.use_root_key();
    CompanionModel quiet(empty.environment, empty.settings());
    wait_for_the_search(quiet);
    QVERIFY(!quiet.listVisible());
    QVERIFY(!quiet.keyListVisible());
    // A licence that offers Pro: the list can be opened, and says that none was found and why nothing was checked.
    quiet.setLicenceOffersPro(true);
    QVERIFY(quiet.listVisible());
    QVERIFY(quiet.keyListVisible());
    QVERIFY(quiet.companies().isEmpty());
}

void CompanionModelTest::a_list_that_is_older_than_one_seen_before_is_ignored_and_the_window_says_why()
{
    Rig rig;
    rig.use_root_key();
    rig.put_list(3, {adl::test::listed_test_companion()});
    rig.system.host().fake_files().put("/settings/companion-keys-seen.json",
                                       "{\"format\": 1, \"highest_serial\": 9}\n");
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QVERIFY(!model.canKeepRecord());
    const QStringList ignored = model.ignoredKeyLists();
    QCOMPARE(ignored.size(), 1);
    QVERIFY2(ignored.front().contains(QStringLiteral("A newer list was seen before")), qPrintable(ignored.front()));
    QVERIFY(model.keyListSummary().contains(QStringLiteral("No list of signing keys")));
    QCOMPARE(model.companies().front().toMap().value("status").toString(), QStringLiteral("failed"));
}

void CompanionModelTest::
    a_newer_list_that_names_a_new_key_makes_a_companion_usable_and_one_that_withdraws_a_key_stops_it()
{
    namespace lic = adl::licence;
    // The package is signed with a key that the first list does not name.
    Rig rig({}, true, false);
    rig.use_root_key();
    const lic::signing::Seed second_seed = lic::test_keys::private_key();
    auto built =
        adl::test::build_companion("adl-pro", system_name, {{"adl_rig", "bin/adl_rig", "pro.automation", {"run_plan"}}},
                                   {{"README.txt", "text"}, {"bin/adl_rig", "program adl_rig"}});
    built.signature = adl::test::sign_with(*lic::companion::make_payload(built.manifest, adl::test::signing_time()),
                                           "companion-2027-a", second_seed, lic::companion::purpose);
    adl::test::put(rig.system.host().fake_files(), built, tools_folder);
    rig.add_program("adl_rig");
    rig.put_list(1, {adl::test::listed_test_companion()});
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QVERIFY(!model.canRunPlan());
    QVERIFY2(model.companies().front().toMap().value("sentence").toString().contains(QStringLiteral("newer version")),
             qPrintable(model.companies().front().toMap().value("sentence").toString()));

    // A newer list names the key: a rotation, and no new release of the window.
    auto second = adl::test::listed("companion-2027-a", lic::signing::public_key_of(second_seed));
    static_cast<void>(rig.system.host().fake_files().remove("/settings/companion-keys.json"));
    static_cast<void>(rig.system.host().fake_files().remove("/settings/companion-keys.sig"));
    rig.put_list(2, {adl::test::listed_test_companion(), second});
    model.rescan();
    wait_for_the_search(model);
    QVERIFY(model.canRunPlan());
    QCOMPARE(model.companies().front().toMap().value("status").toString(), QStringLiteral("ok"));
    QVERIFY(model.companies().front().toMap().value("signer").toString().contains(QStringLiteral("companion-2027-a")));

    // A newer list still withdraws it from the time the package was signed: the key is withdrawn.
    second.revoked_from = adl::test::signing_time();
    static_cast<void>(rig.system.host().fake_files().remove("/settings/companion-keys.json"));
    static_cast<void>(rig.system.host().fake_files().remove("/settings/companion-keys.sig"));
    rig.put_list(3, {adl::test::listed_test_companion(), second});
    model.rescan();
    wait_for_the_search(model);
    QVERIFY(!model.canRunPlan());
    QVERIFY2(model.companies().front().toMap().value("sentence").toString().contains(QStringLiteral("was withdrawn")),
             qPrintable(model.companies().front().toMap().value("sentence").toString()));
}

void CompanionModelTest::a_call_chooses_the_list_again_and_a_withdrawn_key_stops_it()
{
    namespace lic = adl::licence;
    Rig rig;
    rig.use_root_key();
    rig.put_list(1, {adl::test::listed_test_companion()});
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QVERIFY(model.canKeepRecord());
    model.setArchiveFolder(QStringLiteral("/archive"));

    // The key is withdrawn by a list that arrives after the search, at the time the package was signed.
    auto withdrawn = adl::test::listed_test_companion();
    withdrawn.revoked_from = adl::test::signing_time();
    adl::test::put(rig.system.host().fake_files(), adl::test::build_key_list(2, {withdrawn}), "/settings");
    model.keepRecord(a_record);
    wait_for_the_call(model);
    QVERIFY2(model.callSentence().contains(QStringLiteral("was withdrawn")), qPrintable(model.callSentence()));
    QCOMPARE(model.callTone(), QStringLiteral("fail"));
    QVERIFY(rig.started_text().empty());

    // And with no valid list at all, the call says why too.
    static_cast<void>(rig.system.host().fake_files().remove("/settings/companion-keys.json"));
    static_cast<void>(rig.system.host().fake_files().remove("/settings/companion-keys.sig"));
    rig.system.host().fake_files().put("/settings/companion-keys-seen.json",
                                       "{\"format\": 1, \"highest_serial\": 5}\n");
    adl::test::put(rig.system.host().fake_files(), adl::test::build_key_list(4, {adl::test::listed_test_companion()}),
                   "/settings");
    model.dismissResult();
    model.keepRecord(a_record);
    wait_for_the_call(model);
    QVERIFY2(model.callSentence().contains(QStringLiteral("No list of signing keys")),
             qPrintable(model.callSentence()));
    QVERIFY(rig.started_text().empty());
}

void CompanionModelTest::keeping_a_record_needs_an_archive_and_then_runs_the_tool()
{
    Rig rig;
    rig.behaviour["adl_records|keep"] = Rig::events({started_line,
                                                     R"({"event":"record_kept","file":"/x","path":"/archive/a.json",)"
                                                     R"("relative":"a.json","already_kept":false,"signed":false})",
                                                     keep_events_end},
                                                    0, "licence: ends in 12 days");
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QSignalSpy started(&model, &CompanionModel::callStarted);
    QSignalSpy notes(&model, &CompanionModel::logNote);

    // No archive folder is set: nothing starts (the window asks for one first).
    QVERIFY(model.archiveFolder().isEmpty());
    model.keepRecord(a_record);
    QVERIFY(!model.busy());
    QCOMPARE(started.count(), 0);

    model.setArchiveFolder(QStringLiteral("/archive"));
    model.keepRecord(a_record);
    QVERIFY(model.busy());
    QCOMPARE(model.callState(), QStringLiteral("running"));
    QCOMPARE(started.count(), 1);
    // A second call is not started while one runs.
    model.keepRecord(a_record);
    wait_for_the_call(model);

    QCOMPARE(model.callState(), QStringLiteral("done"));
    QCOMPARE(model.callTone(), QStringLiteral("ok"));
    QVERIFY2(model.callSentence().contains(QStringLiteral("Kept 1 record")), qPrintable(model.callSentence()));
    QVERIFY(model.callSentence().contains(QStringLiteral("not signed")));
    QVERIFY(!model.callOffersLicence());
    QCOMPARE(model.callFolder(), QDir::toNativeSeparators(QStringLiteral("/archive")));
    QCOMPARE(started.count(), 1);

    // The tool was started once for `--version` and once for the record, with the arguments of the role.
    const std::string all = rig.started_text();
    QVERIFY2(all.find("adl_records|--version") != std::string::npos, all.c_str());
    QVERIFY2(all.find("adl_records|keep /work/adl-pro-") != std::string::npos, all.c_str());
    QVERIFY2(all.find("--archive /archive --json") != std::string::npos, all.c_str());
    // The record that the window wrote for it held the text it was given, and is gone afterwards.
    QCOMPARE(QString::fromStdString(rig.record_seen), a_record);
    QVERIFY(adl::companion::find_files(rig.system.host().fake_files(), "/work", ".json", 10).paths.empty());

    // The licence line of the tool is a line of the activity log, and not an error.
    bool saw_the_licence_line = false;
    for (const QList<QVariant>& arguments : notes)
    {
        if (arguments.at(0).toString().contains(QStringLiteral("licence: ends in 12 days")))
        {
            saw_the_licence_line = true;
            QCOMPARE(arguments.at(1).toInt(), 0);
        }
    }
    QVERIFY(saw_the_licence_line);

    model.dismissResult();
    QCOMPARE(model.callState(), QStringLiteral("none"));
}

void CompanionModelTest::a_key_file_and_a_text_are_handed_to_the_tool_when_there_is_a_key()
{
    Rig rig;
    rig.behaviour["adl_records|keep"] = Rig::events({started_line, keep_events_end}, 0);
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    model.setArchiveFolder(QStringLiteral("/archive"));
    model.setSignedBy(QStringLiteral("  Bench   4 "));
    QCOMPARE(model.signedBy(), QStringLiteral("Bench 4"));
    // Without a key the text is not given.
    model.keepRecord(a_record);
    wait_for_the_call(model);
    QVERIFY2(rig.started_text().find("--signed-by") == std::string::npos, rig.started_text().c_str());
    QVERIFY(model.copiesNote().contains(QStringLiteral("not signed")));

    model.setKeyFile(QStringLiteral("file:///k/site.adlkey"));
    QCOMPARE(model.keyFile(), QDir::toNativeSeparators(QStringLiteral("/k/site.adlkey")));
    QVERIFY(!model.copiesNote().contains(QStringLiteral("not signed")));
    model.keepRecord(a_record);
    wait_for_the_call(model);
    QVERIFY2(rig.started_text().find("--key /k/site.adlkey --signed-by Bench 4 --json") != std::string::npos,
             rig.started_text().c_str());
}

void CompanionModelTest::a_tool_with_no_licence_says_so_and_the_window_offers_the_licence()
{
    Rig rig;
    rig.behaviour["adl_records|keep"] = Rig::events({}, 5, "Your licence ended on 2026-11-01.");
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    model.setArchiveFolder(QStringLiteral("/archive"));
    model.keepRecord(a_record);
    wait_for_the_call(model);
    QCOMPARE(model.callTone(), QStringLiteral("fail"));
    QCOMPARE(model.callSentence(), QStringLiteral("The licence does not cover this tool."));
    QVERIFY(model.callOffersLicence());
    // The tool's own sentence, unchanged, to be shown quoted.
    QCOMPARE(model.callToolLines(), QStringList{QStringLiteral("Your licence ended on 2026-11-01.")});
    QVERIFY(model.callDetails().contains(QStringLiteral("exit: code 5")));
}

void CompanionModelTest::a_comparison_with_a_baseline_says_matches_or_findings()
{
    Rig rig;
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    const QUrl baseline = QUrl::fromLocalFile(QStringLiteral("/b/site.adlbase"));

    rig.behaviour["adl_records|audit"] =
        Rig::events({started_line, R"({"event":"target_ended","target_id":"unit-1","result":"match","findings":0})",
                     R"({"event":"finished","result":"completed","reason":"completed","detail":null,"exit_code":0,)"
                     R"("targets":1,"findings":0,"run_folder":"/runs/site-1"})"},
                    0);
    model.auditRecord(a_record, baseline, QStringLiteral("unit-1"));
    wait_for_the_call(model);
    QCOMPARE(model.callSentence(), QStringLiteral("The record matches the baseline."));
    QCOMPARE(model.callTone(), QStringLiteral("ok"));
    QCOMPARE(model.callReportFile(), QDir::toNativeSeparators(QStringLiteral("/runs/site-1/audit.txt")));
    QVERIFY2(rig.started_text().find("audit /b/site.adlbase --target unit-1 --from-records /work/") !=
                 std::string::npos,
             rig.started_text().c_str());
    QVERIFY(rig.started_text().find("--out /runs --json") != std::string::npos);

    rig.behaviour["adl_records|audit"] =
        Rig::events({started_line, R"({"event":"target_ended","target_id":"unit-1","result":"findings","findings":2})",
                     R"({"event":"finished","result":"failed","reason":"findings","detail":null,"exit_code":1,)"
                     R"("targets":1,"findings":2,"run_folder":"/runs/site-2"})"},
                    1);
    model.auditRecord(a_record, baseline, QStringLiteral("unit-1"));
    wait_for_the_call(model);
    QVERIFY2(model.callSentence().contains(QStringLiteral("2 finding")), qPrintable(model.callSentence()));
    QCOMPARE(model.callTone(), QStringLiteral("warn"));

    // A baseline that is not a file of this computer is not started.
    model.auditRecord(a_record, QUrl(QStringLiteral("https://example.com/b.adlbase")), QStringLiteral("unit-1"));
    QVERIFY(!model.busy());
}

void CompanionModelTest::a_plan_is_checked_and_run_and_holds_the_loaders_port()
{
    Rig rig;
    rig.behaviour["adl_rig|check"] = Rig::events({"valid"}, 0);
    rig.behaviour["adl_rig|run"] =
        Rig::events({R"({"event":"started","program":"adl_rig","version":"0.1.0","events":1})",
                     R"({"event":"step_ended","target_id":"t1","step":1,"try":1,"result":"completed"})",
                     R"({"event":"finished","result":"completed","reason":"completed","detail":null,"exit_code":0,)"
                     R"("completed":1,"failed":0,"skipped":0,"not_done":0,"run_folder":"/runs/rig-1"})"},
                    0);
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QVERIFY(!model.holdsLoaderPort());
    model.runPlan(QUrl::fromLocalFile(QStringLiteral("/p/rig.adlplan")));
    // The port is held from the moment the plan starts, so that no operation of the window does.
    QVERIFY(model.busy());
    QVERIFY(model.holdsLoaderPort());
    wait_for_the_call(model);
    QVERIFY(!model.holdsLoaderPort());
    QVERIFY2(model.callSentence().contains(QStringLiteral("The plan ran.")), qPrintable(model.callSentence()));
    QVERIFY(model.callSentence().contains(QStringLiteral("1 completed, 0 failed")));
    QVERIFY2(rig.started_text().find("adl_rig|check /p/rig.adlplan") != std::string::npos, rig.started_text().c_str());
    QVERIFY2(rig.started_text().find("adl_rig|run /p/rig.adlplan --out /runs --json --loader /app/adl_load") !=
                 std::string::npos,
             rig.started_text().c_str());
    QCOMPARE(model.callFolder(), QDir::toNativeSeparators(QStringLiteral("/runs/rig-1")));
    // Keeping the records of the run is offered once an archive is set.
    QVERIFY(!model.callCanKeepRecords());
    model.setArchiveFolder(QStringLiteral("/archive"));
    QVERIFY(model.callCanKeepRecords());
}

void CompanionModelTest::a_plan_that_is_not_valid_is_not_run_and_the_tools_errors_are_shown()
{
    Rig rig;
    rig.behaviour["adl_rig|check"] = Rig::events({"rig.adlplan: line 4, column 9: unknown key"}, 3);
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    model.runPlan(QUrl::fromLocalFile(QStringLiteral("/p/rig.adlplan")));
    wait_for_the_call(model);
    QCOMPARE(model.callSentence(), QStringLiteral("The plan is not valid."));
    QCOMPARE(model.callToolLines(), QStringList{QStringLiteral("rig.adlplan: line 4, column 9: unknown key")});
    QVERIFY2(rig.started_text().find("adl_rig|run") == std::string::npos, rig.started_text().c_str());
    QVERIFY(!model.callOffersLicence());
}

void CompanionModelTest::stop_asks_the_tool_to_stop_and_a_second_press_ends_it()
{
    Rig rig;
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    model.setArchiveFolder(QStringLiteral("/archive"));
    rig.behaviour["adl_records|keep"] = [](const FakeStart&) -> plat::Result<ChildScript>
    {
        ChildScript script;
        script.actions = {line(started_line), ChildAction::pause_forever()};
        script.on_stop = StopBehaviour::ignored;
        return script;
    };
    model.keepRecord(a_record);
    QVERIFY(model.busy());
    QCOMPARE(model.callStopPresses(), 0);
    model.stop();
    QCOMPARE(model.callStopPresses(), 1);
    model.stop();
    QCOMPARE(model.callStopPresses(), 2);
    // More presses do no more.
    model.stop();
    QCOMPARE(model.callStopPresses(), 2);
    wait_for_the_call(model);
    QCOMPARE(model.callSentence(), QStringLiteral("Stopped."));
    QCOMPARE(model.callTone(), QStringLiteral("neutral"));
    // A press with nothing running does nothing.
    model.stop();
    QCOMPARE(model.callStopPresses(), 2);
}

void CompanionModelTest::a_tool_that_breaks_its_contract_is_said_to_have_done_so()
{
    Rig rig;
    rig.behaviour["adl_records|keep"] = Rig::events({started_line}, 0, "it ended without finishing");
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    model.setArchiveFolder(QStringLiteral("/archive"));
    model.keepRecord(a_record);
    wait_for_the_call(model);
    QVERIFY2(model.callSentence().startsWith(QStringLiteral("The Pro tool did not do what its contract says")),
             qPrintable(model.callSentence()));
    QCOMPARE(model.callToolLines(), QStringList{QStringLiteral("it ended without finishing")});
    QVERIFY(model.callDetails().contains(QStringLiteral("exit: code 0")));
}

void CompanionModelTest::a_changed_file_stops_a_call_with_the_reason_of_the_check()
{
    Rig rig;
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    model.setArchiveFolder(QStringLiteral("/archive"));
    // The file changes after the window has looked: the check runs again at the start.
    rig.system.host().fake_files().put(std::string(tools_folder) + "/bin/adl_records", "program, changed");
    model.keepRecord(a_record);
    wait_for_the_call(model);
    QVERIFY2(model.callSentence().contains(QStringLiteral("was changed after it was signed")),
             qPrintable(model.callSentence()));
    QCOMPARE(model.callTone(), QStringLiteral("fail"));
    QVERIFY(rig.started_text().empty());
}

void CompanionModelTest::the_record_of_every_operation_is_kept_only_when_that_is_turned_on()
{
    Rig rig;
    rig.behaviour["adl_records|keep"] = Rig::events({started_line, keep_events_end}, 0);
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QSignalSpy started(&model, &CompanionModel::callStarted);
    QSignalSpy notes(&model, &CompanionModel::logNote);

    // Off, which is how it is: nothing is started and nothing is said.
    QVERIFY(!model.keepAfterOperation());
    model.setArchiveFolder(QStringLiteral("/archive"));
    model.keepRecordAfterOperation(a_record);
    QVERIFY(!model.busy());
    QCOMPARE(notes.count(), 0);

    // On, with no archive: one line that says why, and nothing starts.
    model.setKeepAfterOperation(true);
    model.setArchiveFolder(QString{});
    model.keepRecordAfterOperation(a_record);
    QVERIFY(!model.busy());
    QCOMPARE(notes.count(), 1);
    QVERIFY(notes.takeFirst().at(0).toString().contains(QStringLiteral("no archive folder")));

    // On, with an archive: the tool runs, the window asks nothing (no dialog), and the way it went is a log line.
    model.setArchiveFolder(QStringLiteral("/archive"));
    model.keepRecordAfterOperation(a_record);
    QVERIFY(model.busy());
    QVERIFY(model.callAutomatic());
    wait_for_the_call(model);
    QCOMPARE(started.count(), 0);
    QVERIFY(notes.count() >= 1);
    QVERIFY(notes.last().at(0).toString().contains(QStringLiteral("Kept 1 record")));

    // The setting is kept between runs, and the archive and the key with it.
    CompanionModel again(rig.environment, rig.settings());
    QVERIFY(again.keepAfterOperation());
    QCOMPARE(again.archiveFolder(), QDir::toNativeSeparators(QStringLiteral("/archive")));
}

void CompanionModelTest::the_id_of_a_target_is_suggested_from_its_name()
{
    Rig rig({}, true, false);
    CompanionModel model(rig.environment, rig.settings());
    QCOMPARE(model.suggestTargetId(QStringLiteral("HNPFMS_L")), QStringLiteral("hnpfms-l"));
    QCOMPARE(model.suggestTargetId(QStringLiteral("_A.B")), QStringLiteral("a-b"));
    QCOMPARE(model.suggestTargetId(QStringLiteral("")), QString{});
    QCOMPARE(model.suggestTargetId(QString(100, QLatin1Char('a'))).size(), 63);
}

void CompanionModelTest::a_model_that_is_destroyed_while_a_tool_runs_ends_it()
{
    Rig rig;
    rig.behaviour["adl_records|keep"] = [](const FakeStart&) -> plat::Result<ChildScript>
    {
        ChildScript script;
        script.actions = {line(started_line), ChildAction::pause_forever()};
        script.on_stop = StopBehaviour::ignored;
        return script;
    };
    {
        CompanionModel model(rig.environment, rig.settings());
        wait_for_the_search(model);
        model.setArchiveFolder(QStringLiteral("/archive"));
        model.keepRecord(a_record);
        QVERIFY(model.busy());
        QTRY_VERIFY_WITH_TIMEOUT(rig.started_text().find("adl_records|keep") != std::string::npos, 20000);
    }
    // The model went away without hanging, and no program is left.
    QCOMPARE(rig.system.host().fake_processes().alive(), std::size_t{0});
}

void CompanionModelTest::the_words_follow_a_change_of_language()
{
    Rig rig;
    CompanionModel model(rig.environment, rig.settings());
    wait_for_the_search(model);
    QSignalSpy changed(&model, &CompanionModel::scanChanged);
    QSignalSpy call_changed(&model, &CompanionModel::callChanged);
    model.retranslate();
    QCOMPARE(changed.count(), 1);
    QCOMPARE(call_changed.count(), 1);
}
