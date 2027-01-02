// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/companion/commands.hpp"

#include "adl/licence/json.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace adl::companion
{

namespace
{

[[nodiscard]] bool has_bad_character(std::string_view text) noexcept
{
    return std::ranges::any_of(text,
                               [](char c)
                               {
                                   const auto byte = static_cast<unsigned char>(c);
                                   return byte < 0x20 || byte == 0x7f;
                               });
}

[[nodiscard]] std::unexpected<Refusal> refuse(std::string_view what)
{
    return std::unexpected(std::string(what));
}

[[nodiscard]] std::expected<void, Refusal> require_path(std::string_view name, std::string_view path)
{
    if (!is_full_path(path))
    {
        return std::unexpected(std::string(name) + " is not a full path");
    }
    return {};
}

} // namespace

bool is_full_path(std::string_view path) noexcept
{
    if (path.empty() || path.find('\\') != std::string_view::npos || has_bad_character(path))
    {
        return false;
    }
    if (path.front() == '/')
    {
        return path.size() > 1;
    }
    // "C:/name"
    const auto letter = static_cast<unsigned char>(path.front() | 0x20);
    return path.size() > 3 && letter >= 'a' && letter <= 'z' && path[1] == ':' && path[2] == '/';
}

std::expected<Arguments, Refusal> keep_arguments(const KeepRecord& request)
{
    if (request.records.empty() || request.records.size() > max_records)
    {
        return refuse("a keep needs from one to 256 records");
    }
    Arguments out{"keep"};
    for (const std::string& record : request.records)
    {
        if (auto ok = require_path("a record", record); !ok)
        {
            return std::unexpected(ok.error());
        }
        out.push_back(record);
    }
    if (auto ok = require_path("the archive", request.archive); !ok)
    {
        return std::unexpected(ok.error());
    }
    out.emplace_back("--archive");
    out.push_back(request.archive);
    if (!request.key_file.empty())
    {
        if (auto ok = require_path("the key file", request.key_file); !ok)
        {
            return std::unexpected(ok.error());
        }
        out.emplace_back("--key");
        out.push_back(request.key_file);
    }
    if (!request.signed_by.empty())
    {
        if (request.signed_by.size() > max_signed_by || has_bad_character(request.signed_by))
        {
            return refuse("the signed-by text is too long or has a control character");
        }
        out.emplace_back("--signed-by");
        out.push_back(request.signed_by);
    }
    out.emplace_back("--json");
    return out;
}

std::expected<Arguments, Refusal> audit_arguments(const AuditRecord& request)
{
    if (!licence::json::is_token(request.target_id, 63, "-") || request.target_id.front() == '-')
    {
        return refuse("the target id is not an id");
    }
    for (const auto& [name, path] : {std::pair<std::string_view, const std::string&>{"the baseline", request.baseline},
                                     {"the folder of records", request.records_folder},
                                     {"the out folder", request.out_folder}})
    {
        if (auto ok = require_path(name, path); !ok)
        {
            return std::unexpected(ok.error());
        }
    }
    return Arguments{"audit",           request.baseline,   "--target",
                     request.target_id, "--from-records",   request.records_folder,
                     "--out",           request.out_folder, "--json"};
}

std::expected<Arguments, Refusal> check_plan_arguments(const RunPlan& request)
{
    if (auto ok = require_path("the plan", request.plan); !ok)
    {
        return std::unexpected(ok.error());
    }
    return Arguments{"check", request.plan};
}

std::expected<Arguments, Refusal> run_plan_arguments(const RunPlan& request)
{
    for (const auto& [name, path] : {std::pair<std::string_view, const std::string&>{"the plan", request.plan},
                                     {"the out folder", request.out_folder}})
    {
        if (auto ok = require_path(name, path); !ok)
        {
            return std::unexpected(ok.error());
        }
    }
    Arguments out{"run", request.plan, "--out", request.out_folder, "--json"};
    if (!request.loader.empty())
    {
        if (auto ok = require_path("the loader", request.loader); !ok)
        {
            return std::unexpected(ok.error());
        }
        out.emplace_back("--loader");
        out.push_back(request.loader);
    }
    return out;
}

Arguments version_arguments()
{
    return Arguments{"--version"};
}

} // namespace adl::companion
