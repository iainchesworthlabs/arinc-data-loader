// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The thread of the companion seam: the search and the calls run here, and what they find reaches the model as
// signals (queued, in order). Internal to adl_app_core; CompanionModel is what a window talks to.

#include "adl/app/companion_model.hpp"
#include "adl/companion/runner.hpp"
#include "adl/platform/host.hpp"

#include <QObject>
#include <QString>
#include <memory>
#include <mutex>
#include <optional>

namespace adl::app
{

class CompanionWorker : public QObject
{
    Q_OBJECT

public:
    explicit CompanionWorker(CompanionEnvironment environment, QObject* parent = nullptr);
    ~CompanionWorker() override;

    // Thread safe, from the window's thread: the first call during a run asks the tool to stop and the second ends
    // it (companion::Runner::stop).
    void stop() noexcept;

public Q_SLOTS:
    void scan();
    void run(adl::app::CompanionRequest request);

Q_SIGNALS:
    void scanned(adl::app::CompanionScan scan);
    // The phase of the call (adl::companion::Phase as a number) and one line of what the tool reports.
    void phase(int phase);
    void line(QString text);
    void finished(adl::app::CompanionCall call);

private:
    // The host, made on this thread when first needed. False when the system services could not be started: `why`
    // is then set.
    bool ensure_host(QString& why);
    [[nodiscard]] adl::companion::Settings runner_settings() const;

    CompanionEnvironment environment_;
    HostLease lease_;
    bool host_failed_ = false;
    QString host_problem_;
    std::mutex runner_mutex_;
    std::unique_ptr<adl::companion::Runner> runner_;
    // The model's own folder for the files of its calls (made when first needed, removed at the end).
    std::string work_folder_;
    unsigned sequence_ = 0;
};

} // namespace adl::app
