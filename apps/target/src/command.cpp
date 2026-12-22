// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/target_cli/command.hpp"

#include "adl/arinc615a/target.hpp"
#include "adl/arinc615a/target_runner.hpp"
#include "adl/platform/arguments.hpp"
#include "adl/platform/host.hpp"
#include "adl/platform/paths.hpp"
#include "adl/target_cli/version.hpp"
#include "adl/target_reference/reference_equipment.hpp"

#include <charconv>
#include <chrono>
#include <cstdint>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace adl::target_cli
{
namespace
{

constexpr std::string_view usage_text =
    "usage: adl_target --directory <folder> [options]\n"
    "\n"
    "An ARINC 615A target. It answers FIND and serves the Information, Upload and\n"
    "Download operations. A load that arrives whole and checks is kept in\n"
    "<folder>/installed/<part number>; what can be downloaded is in <folder>/files.\n"
    "\n"
    "  --directory <folder>    where the target keeps its files (its parent must exist)\n"
    "  --thw <id>              the THW_ID_POS it answers to (default HNPFMS_L)\n"
    "  --hardware-id <text>    FIND: target hardware identifier (default HNPFMS)\n"
    "  --type-name <text>      FIND: type name (default FMS)\n"
    "  --position <text>       FIND: position (default L)\n"
    "  --literal-name <text>   FIND and Information: literal name (default \"FMS LEFT\")\n"
    "  --manufacturer <code>   FIND: manufacturer code (default HNP)\n"
    "  --serial <text>         Information: serial number (default SN-0001)\n"
    "  --bind <address>        the address to listen on (default 0.0.0.0, every one)\n"
    "  --port <port>           the TFTP control port (default 59)\n"
    "  --find-port <port>      the FIND port (default 1001; 0: do not answer FIND)\n"
    "  --operations <n>        stop after n operations\n"
    "  --seconds <n>           stop after n seconds\n"
    "  --help, --version\n"
    "\n"
    "Ports below 1024 need a privilege on Linux and macOS.\n";

struct Options
{
    std::string directory;
    std::string thw = "HNPFMS_L";
    std::string hardware_id = "HNPFMS";
    std::string type_name = "FMS";
    std::string position = "L";
    std::string literal_name = "FMS LEFT";
    std::string manufacturer = "HNP";
    std::string serial = "SN-0001";
    adl::platform::Ipv4Address bind = adl::platform::Ipv4Address::any();
    std::uint32_t port = adl::arinc615a::tftp_control_port;
    std::uint32_t find_port = adl::arinc615a::find_port;
    std::uint32_t operations = 0; // 0: no limit
    std::uint32_t seconds = 0;    // 0: no limit
};

[[nodiscard]] std::optional<std::uint32_t> number(std::string_view text, std::uint32_t limit) noexcept
{
    std::uint32_t value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || text.empty() || value > limit)
    {
        return std::nullopt;
    }
    return value;
}

// What was wrong with the command line, or nothing.
[[nodiscard]] std::optional<std::string> parse(std::span<const std::string_view> arguments, Options& options)
{
    const struct
    {
        std::string_view name;
        std::string* value;
    } texts[] = {{"--directory", &options.directory},       {"--thw", &options.thw},
                 {"--hardware-id", &options.hardware_id},   {"--type-name", &options.type_name},
                 {"--position", &options.position},         {"--literal-name", &options.literal_name},
                 {"--manufacturer", &options.manufacturer}, {"--serial", &options.serial}};
    const struct
    {
        std::string_view name;
        std::uint32_t* value;
        std::uint32_t limit;
    } numbers[] = {{"--port", &options.port, 65535},
                   {"--find-port", &options.find_port, 65535},
                   {"--operations", &options.operations, 1'000'000},
                   {"--seconds", &options.seconds, 1'000'000}};

    for (std::size_t i = 0; i < arguments.size(); i += 2)
    {
        const std::string_view name = arguments[i];
        if (i + 1 >= arguments.size())
        {
            return "no value for " + std::string{name};
        }
        const std::string_view value = arguments[i + 1];
        bool known = false;
        for (const auto& text : texts)
        {
            if (name == text.name)
            {
                *text.value = value;
                known = true;
            }
        }
        for (const auto& entry : numbers)
        {
            if (name == entry.name)
            {
                const auto parsed = number(value, entry.limit);
                if (!parsed)
                {
                    return "not a number from 0 to " + std::to_string(entry.limit) + ": " + std::string{value};
                }
                *entry.value = *parsed;
                known = true;
            }
        }
        if (name == "--bind")
        {
            const auto address = adl::platform::Ipv4Address::parse(value);
            if (!address)
            {
                return "not an IPv4 address: " + std::string{value};
            }
            options.bind = *address;
            known = true;
        }
        if (!known)
        {
            return "unknown option " + std::string{name};
        }
    }
    if (options.directory.empty())
    {
        return std::string{"--directory is required"};
    }
    if (options.port == 0)
    {
        return std::string{"--port cannot be 0"};
    }
    return std::nullopt;
}

class StreamConsole final : public adl::target_reference::Console
{
public:
    explicit StreamConsole(std::ostream& out) : out_(out) {}
    void line(std::string_view text) noexcept override
    {
        out_ << text << '\n' << std::flush; // a script reading the lines must not wait for a buffer to fill
    }

private:
    std::ostream& out_;
};

class Limits final : public adl::arinc615a::TargetController
{
public:
    Limits(adl::platform::Clock& clock, const adl::target_reference::ReferenceEquipment& equipment,
           const Options& options) noexcept
        : clock_(clock), equipment_(equipment), operations_(options.operations)
    {
        if (options.seconds != 0)
        {
            deadline_ = clock_.now() + std::chrono::seconds(options.seconds);
        }
    }

    bool stop_requested() noexcept override
    {
        return (operations_ != 0 && equipment_.operations_ended() >= operations_) ||
               (deadline_ && clock_.now() >= *deadline_);
    }

private:
    adl::platform::Clock& clock_;
    const adl::target_reference::ReferenceEquipment& equipment_;
    std::uint32_t operations_;
    std::optional<adl::platform::Instant> deadline_;
};

} // namespace

int run_command(std::span<const std::string_view> arguments, std::ostream& out, std::ostream& err)
{
    if (arguments.size() == 1 && arguments[0] == "--help")
    {
        out << usage_text;
        return exit_stopped;
    }
    if (arguments.size() == 1 && arguments[0] == "--version")
    {
        out << "adl_target " << version << '\n';
        return exit_stopped;
    }
    Options options;
    if (const auto wrong = parse(arguments, options))
    {
        err << "adl_target: " << *wrong << '\n' << usage_text;
        return exit_usage;
    }

    auto host = adl::platform::make_host();
    if (!host)
    {
        err << "adl_target: the platform could not be started\n";
        return exit_failed;
    }
    StreamConsole console(out);
    // The platform's paths are written with '/'; a path typed on Windows has the other one.
    const std::string directory = adl::platform::to_platform_path(adl::platform::path_from_utf8(options.directory));
    adl::target_reference::ReferenceEquipment equipment((*host)->files(), directory, options.literal_name,
                                                        options.serial, console);
    if (!equipment.prepare())
    {
        err << "adl_target: the directory cannot be used: " << options.directory << '\n';
        return exit_failed;
    }

    adl::arinc615a::TargetConfig config;
    config.thw_id_pos = options.thw;
    config.identity = adl::arinc615a::FindAnswer{options.hardware_id, options.type_name, options.position,
                                                 options.literal_name, options.manufacturer};
    config.control_port = static_cast<std::uint16_t>(options.port);
    std::vector<std::byte> workspace(adl::arinc615a::Target::workspace_bytes(config));
    adl::arinc615a::Target target(config, workspace, equipment.services());
    if (!target.start())
    {
        err << "adl_target: the THW_ID_POS or a FIND field is not valid (see --help)\n";
        return exit_usage;
    }

    Limits limits((*host)->clock(), equipment, options);
    adl::arinc615a::TargetRunOptions run;
    run.controller = &limits;
    run.local_address = options.bind;
    run.find_port = static_cast<std::uint16_t>(options.find_port);
    out << "serving " << options.thw << " on port " << options.port << '\n' << std::flush;
    if (const auto served = adl::arinc615a::serve(**host, target, run); !served)
    {
        const bool find = served.error().stage == adl::arinc615a::TargetRunError::Stage::find_socket;
        const bool control = served.error().stage == adl::arinc615a::TargetRunError::Stage::control_socket;
        if (find || control)
        {
            err << "adl_target: port " << (find ? options.find_port : options.port) << " cannot be opened\n";
        }
        else
        {
            err << "adl_target: waiting on the network failed\n";
        }
        return exit_failed;
    }
    out << "stopped" << '\n' << std::flush;
    return exit_stopped;
}

} // namespace adl::target_cli
