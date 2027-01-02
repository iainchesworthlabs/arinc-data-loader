// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A CompanionModel over a companion that is held in memory, with Pro tools that are scripted programs on the fake
// platform, which a QML test puts into any situation with one call. It is the `companions` of the Qt Quick Test
// suite's window, and `companionRig` is how a test file changes it: the test key `test-companion` is the only key it
// trusts, and no real Pro tool is ever started.

#include "adl/app/companion_model.hpp"
#include "fake_host.hpp"

#include <QObject>
#include <QString>
#include <QStringList>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace adl::ui_test
{

class CompanionRig : public QObject
{
    Q_OBJECT

public:
    explicit CompanionRig(QObject* parent = nullptr);
    ~CompanionRig() override;

    [[nodiscard]] adl::app::CompanionModel& model() noexcept
    {
        return *model_;
    }

    // Puts the computer into one of: none (no Pro package), found (a companion with the three roles), changed (its
    // files differ from what was signed), plan_only (a companion that fills only run_plan). The window looks again.
    Q_INVOKABLE void use(const QString& scenario);

    // What a tool does: for `keep`, `audit`, `check` or `run`, one of ok, licence (exit code 5 with a sentence),
    // findings, hang (waits for a request to stop and writes its end), stubborn (waits and ignores the request),
    // not_valid (the check says the plan is not valid) or broken (ends with exit code 0 and no `finished`).
    Q_INVOKABLE void behave(const QString& command, const QString& how);

    // What the tools were started with, one entry for each start.
    [[nodiscard]] Q_INVOKABLE QStringList started() const;

private:
    void wait_for_the_search();
    void add_program(const std::string& tool);

    adl::fake::FakeSystem system_;
    adl::app::CompanionEnvironment environment_;
    std::unique_ptr<adl::app::CompanionModel> model_;
    mutable std::mutex mutex_;
    std::vector<std::string> started_;
    std::map<std::string, std::string> behaviour_;
};

} // namespace adl::ui_test
