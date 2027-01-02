// SPDX-License-Identifier: GPL-3.0-or-later
#include "companion_rig.hpp"

#include "adl/app/settings.hpp"
#include "adl/companion/folder.hpp"
#include "adl/licence/test_keys.hpp"
#include "built_companion.hpp"
#include "scratch_settings.hpp"

#include <QSettings>
#include <QTest>
#include <expected>

namespace adl::ui_test
{

namespace
{

adl::fake::ChildAction line(std::string text)
{
    return adl::fake::ChildAction::write_out(std::move(text) + "\n");
}

} // namespace

CompanionRig::CompanionRig(QObject* parent) : QObject(parent)
{
    environment_.host_factory = [this]() -> std::expected<adl::app::HostLease, QString>
    {
        adl::app::HostLease lease;
        lease.host = &system_.host();
        return lease;
    };
    environment_.program_folder = "/app";
    environment_.settings_directory = "/settings";
    environment_.user_data_directory = "/user";
    environment_.host_name = "linux";
    const auto keys = adl::licence::test_keys::companion_trusted();
    environment_.keys.assign(keys.begin(), keys.end());
    environment_.system = "linux-x64";
    environment_.loader_program = "/app/adl_load";
    environment_.work_parent = "/work";
    environment_.runs_folder = "/runs";
    system_.host().fake_files().put("/work/.keep", "");
    model_ = std::make_unique<adl::app::CompanionModel>(
        environment_, std::make_unique<adl::app::AppSettings>(std::make_unique<QSettings>(
                          adl::test::scratch_settings().file(QStringLiteral("pro.ini")), QSettings::IniFormat)));
    wait_for_the_search();
}

CompanionRig::~CompanionRig() = default;

QStringList CompanionRig::started() const
{
    const std::lock_guard lock(mutex_);
    QStringList list;
    for (const std::string& entry : started_)
    {
        list << QString::fromStdString(entry);
    }
    return list;
}

void CompanionRig::behave(const QString& command, const QString& how)
{
    behaviour_[command.toStdString()] = how.toStdString();
}

void CompanionRig::wait_for_the_search()
{
    static_cast<void>(QTest::qWaitFor([this] { return model_->searched() && !model_->searching(); }, 20000));
}

void CompanionRig::use(const QString& scenario)
{
    auto& files = system_.host().fake_files();
    adl::companion::remove_tree(files, "/settings/companions");
    adl::companion::remove_tree(files, "/runs");
    {
        const std::lock_guard lock(mutex_);
        started_.clear();
    }
    behaviour_.clear();
    model_->dismissResult();
    model_->setArchiveFolder(QString{});
    model_->setKeyFile(QString{});
    model_->setSignedBy(QString{});
    model_->setKeepAfterOperation(false);
    if (scenario != QLatin1String("none"))
    {
        std::vector<adl::test::ToolSpec> tools;
        if (scenario != QLatin1String("plan_only"))
        {
            tools.push_back({"adl_records", "bin/adl_records", "pro.records", {"keep_record", "audit_record"}});
        }
        tools.push_back({"adl_rig", "bin/adl_rig", "pro.automation", {"run_plan"}});
        std::vector<std::pair<std::string, std::string>> contents{{"README.txt", "text"}};
        for (const adl::test::ToolSpec& tool : tools)
        {
            contents.emplace_back(tool.file, "program " + tool.name);
        }
        const auto built = adl::test::build_companion("adl-pro", "linux-x64", tools, contents, "1.2.3");
        adl::test::put(files, built, "/settings/companions/pro");
        for (const adl::test::ToolSpec& tool : tools)
        {
            add_program(tool.name);
        }
        if (scenario == QLatin1String("changed"))
        {
            files.put("/settings/companions/pro/README.txt", "changed after it was signed");
        }
    }
    model_->rescan();
    wait_for_the_search();
}

void CompanionRig::add_program(const std::string& tool)
{
    using namespace adl::fake;
    system_.host().fake_processes().add_program(
        "/settings/companions/pro/bin/" + tool,
        [this, tool](const FakeStart& start) -> adl::platform::Result<ChildScript>
        {
            std::string joined;
            for (const std::string& argument : start.arguments)
            {
                joined += (joined.empty() ? "" : " ") + argument;
            }
            {
                const std::lock_guard lock(mutex_);
                started_.push_back(tool + "|" + joined);
            }
            ChildScript script;
            const std::string command = start.arguments.empty() ? "" : start.arguments.front();
            if (command == "--version")
            {
                script.actions = {line(tool + " 1.2.3 events 1")};
                return script;
            }
            std::string how = "ok";
            {
                const std::lock_guard lock(mutex_);
                if (const auto found = behaviour_.find(command); found != behaviour_.end())
                {
                    how = found->second;
                }
            }
            const std::string started =
                std::string(R"({"event":"started","program":")") + tool + R"(","version":"1.2.3","events":1})";
            if (how == "licence")
            {
                script.actions = {ChildAction::write_err("Your licence ended on 2026-11-01.\n"),
                                  ChildAction::exit_with(5)};
            }
            else if (how == "hang" || how == "stubborn")
            {
                script.actions = {line(started), ChildAction::pause_forever()};
                script.on_stop = how == "hang" ? StopBehaviour::handled : StopBehaviour::ignored;
                script.stop_output =
                    R"({"event":"finished","result":"interrupted","reason":"interrupted","detail":null,"exit_code":1})"
                    "\n";
                script.stop_code = 1;
            }
            else if (how == "not_valid")
            {
                script.actions = {line("rig.adlplan: line 4, column 9: unknown key"), ChildAction::exit_with(3)};
            }
            else if (how == "broken")
            {
                script.actions = {line(started), ChildAction::exit_with(0)};
            }
            else if (command == "keep")
            {
                script.actions = {line(started),
                                  line(R"({"event":"record_kept","file":"/x","path":"/archive/a.json",)"
                                       R"("relative":"a.json","already_kept":false,"signed":false})"),
                                  line(R"({"event":"finished","result":"completed","reason":"completed","detail":null,)"
                                       R"("exit_code":0,"kept":1,"already_kept":0,"not_records":null,)"
                                       R"("archive":"/archive"})"),
                                  ChildAction::exit_with(0)};
            }
            else if (command == "audit")
            {
                const bool findings = how == "findings";
                const std::string count = findings ? "2" : "0";
                script.actions = {line(started),
                                  line(std::string(R"({"event":"target_ended","target_id":"hnpfms-l","result":")") +
                                       (findings ? "findings" : "match") + R"(","findings":)" + count + "}"),
                                  line(std::string(R"({"event":"finished","result":")") +
                                       (findings ? "failed" : "completed") + R"(","reason":")" +
                                       (findings ? "findings" : "completed") + R"(","detail":null,"exit_code":)" +
                                       (findings ? "1" : "0") + R"(,"targets":1,"findings":)" + count +
                                       R"(,"run_folder":"/runs/site-1"})"),
                                  ChildAction::exit_with(findings ? 1 : 0)};
            }
            else if (command == "check")
            {
                script.actions = {line("valid"), ChildAction::exit_with(0)};
            }
            else
            {
                script.actions = {
                    line(started),
                    line(R"({"event":"step_ended","target_id":"t1","step":1,"try":1,"result":"completed"})"),
                    line(R"({"event":"finished","result":"completed","reason":"completed","detail":null,)"
                         R"("exit_code":0,"completed":1,"failed":0,"skipped":0,"not_done":0,)"
                         R"("run_folder":"/runs/rig-1"})"),
                    ChildAction::exit_with(0)};
            }
            return script;
        });
}

} // namespace adl::ui_test
