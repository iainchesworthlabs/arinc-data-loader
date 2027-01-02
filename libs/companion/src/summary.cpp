// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/companion/summary.hpp"

namespace adl::companion
{

namespace
{

[[nodiscard]] std::string text_of(const std::optional<Event>& event, std::string_view key)
{
    return event ? event->text(key).value_or("") : std::string();
}

[[nodiscard]] std::optional<std::int64_t> number_of(const std::optional<Event>& event, std::string_view key)
{
    return event ? event->integer(key) : std::nullopt;
}

[[nodiscard]] std::string under(const std::string& folder, std::string_view name)
{
    if (folder.empty())
    {
        return {};
    }
    return join(folder, name);
}

} // namespace

KeepSummary summarize_keep(const Report& report)
{
    KeepSummary summary;
    for (const Event& event : report.events)
    {
        if (event.name == "record_kept")
        {
            KeptFile file;
            file.file = event.text("file").value_or("");
            file.path = event.text("path").value_or("");
            file.relative = event.text("relative").value_or("");
            file.already_kept = event.flag("already_kept").value_or(false);
            file.signed_copy = event.flag("signed").value_or(false);
            summary.files.push_back(std::move(file));
        }
    }
    summary.kept = number_of(report.finished, "kept");
    summary.already_kept = number_of(report.finished, "already_kept");
    summary.archive = text_of(report.finished, "archive");
    if (summary.archive.empty())
    {
        summary.archive = text_of(report.started, "archive");
    }
    summary.signed_copies = report.started && report.started->flag("signed").value_or(false);
    summary.result = text_of(report.finished, "result");
    summary.reason = text_of(report.finished, "reason");
    summary.detail = text_of(report.finished, "detail");
    return summary;
}

AuditSummary summarize_audit(const Report& report)
{
    AuditSummary summary;
    for (const Event& event : report.events)
    {
        if (event.name == "target_ended")
        {
            TargetResult target;
            target.target_id = event.text("target_id").value_or("");
            target.result = event.text("result").value_or("");
            target.findings = event.integer("findings");
            summary.targets.push_back(std::move(target));
        }
    }
    summary.findings = number_of(report.finished, "findings");
    summary.run_folder = text_of(report.finished, "run_folder");
    if (summary.run_folder.empty())
    {
        summary.run_folder = text_of(report.started, "run_folder");
    }
    summary.report_file = under(summary.run_folder, "audit.txt");
    summary.result = text_of(report.finished, "result");
    summary.reason = text_of(report.finished, "reason");
    summary.detail = text_of(report.finished, "detail");
    return summary;
}

PlanSummary summarize_plan(const Report& report)
{
    PlanSummary summary;
    for (const Event& event : report.events)
    {
        if (event.name == "step_ended")
        {
            ++summary.tries_ended;
        }
        else if (event.name == "target_ended")
        {
            TargetResult target;
            target.target_id = event.text("target_id").value_or("");
            target.result = event.text("result").value_or("");
            target.completed = event.integer("completed");
            target.failed = event.integer("failed");
            target.skipped = event.integer("skipped");
            target.not_done = event.integer("not_done");
            summary.targets.push_back(std::move(target));
        }
    }
    summary.completed = number_of(report.finished, "completed");
    summary.failed = number_of(report.finished, "failed");
    summary.skipped = number_of(report.finished, "skipped");
    summary.not_done = number_of(report.finished, "not_done");
    summary.run_folder = text_of(report.finished, "run_folder");
    if (summary.run_folder.empty())
    {
        summary.run_folder = text_of(report.started, "run_folder");
    }
    summary.records_folder = under(summary.run_folder, "records");
    summary.result = text_of(report.finished, "result");
    summary.reason = text_of(report.finished, "reason");
    summary.detail = text_of(report.finished, "detail");
    return summary;
}

} // namespace adl::companion
