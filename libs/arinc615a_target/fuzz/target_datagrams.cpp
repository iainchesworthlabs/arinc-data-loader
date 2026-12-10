// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/arinc615a/target.hpp"
#include "fuzz_decoder.hpp"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// What arrives at a target: any datagrams, in any order, on any of its sockets, with any time
// between them. The input is a list of records: one byte that says where the datagram arrives
// (and how much time passes first), two bytes of length, then the datagram.
namespace
{

using namespace adl::arinc615a;

class Equipment final : public TargetApplication
{
public:
    ConfigurationList configuration() noexcept override
    {
        return ConfigurationList{hardware_};
    }
    InstallResult install(const LoadReference&) noexcept override
    {
        return InstallResult::installed;
    }
    DownloadList downloadable_files() noexcept override
    {
        return DownloadList{listing_};
    }

private:
    std::array<HardwarePart, 1> parts_{{{"PN-1", "", "SOFTWARE"}}};
    std::array<HardwareItem, 1> hardware_{{{"UNIT", "SN-1", parts_}}};
    std::array<FileListing, 1> listing_{{{"A", ""}}};
};

class Store final : public FileSink
{
public:
    IoResult<SinkHandle> open(std::string_view, std::optional<std::uint64_t>) noexcept override
    {
        return SinkHandle{1};
    }
    IoResult<void> write(SinkHandle, std::span<const std::byte>) noexcept override
    {
        return {};
    }
    IoResult<void> finish(SinkHandle, const ReceivedFile&) noexcept override
    {
        return {};
    }
    void discard(SinkHandle) noexcept override {}
};

class Held final : public FileSource
{
public:
    IoResult<SourceFile> open(std::string_view name, const std::optional<ChecksumOption>&) noexcept override
    {
        if (name != "A")
        {
            return std::unexpected(IoFailure{IoError::not_found, 0});
        }
        return SourceFile{1, size};
    }
    IoResult<std::size_t> read(SourceHandle, std::uint64_t offset, std::span<std::byte> out) noexcept override
    {
        const std::size_t count =
            offset >= size ? 0 : std::min<std::size_t>(out.size(), size - static_cast<std::size_t>(offset));
        std::fill_n(out.begin(), count, std::byte{0x5A});
        return count;
    }
    void close(SourceHandle) noexcept override {}

private:
    static constexpr std::size_t size = 600;
};

// Reads every byte the target asks to send, so that a span left dangling is found.
void carry_out(Target& target, std::uint8_t& sink)
{
    for (const Command& command : target.take_commands())
    {
        for (const std::byte byte : command.bytes)
        {
            sink ^= std::to_integer<std::uint8_t>(byte);
        }
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    Equipment equipment;
    Store store;
    Held held;
    TargetConfig config;
    config.thw_id_pos = "T";
    config.identity = FindAnswer{"HW", "TYPE", "L", "NAME", "MFR"};
    config.max_block_size = 1024;
    config.preferred_block_size = 512;
    config.max_protocol_file_bytes = 1024;
    config.max_header_file_bytes = 1024;
    std::vector<std::byte> workspace(Target::workspace_bytes(config));
    Target target(config, workspace, TargetServices{&equipment, &store, &held});
    if (!target.start())
    {
        return 0;
    }

    std::uint8_t sink = 0;
    Instant now{};
    std::span<const std::byte> input = adl::test::fuzz_bytes(data, size);
    while (input.size() >= 3)
    {
        const auto where = std::to_integer<unsigned>(input[0]);
        const std::size_t wanted =
            (std::to_integer<std::size_t>(input[1]) << 8) | std::to_integer<std::size_t>(input[2]);
        input = input.subspan(3);
        const std::size_t length = std::min(wanted, input.size());
        const auto datagram = input.first(length);
        input = input.subspan(length);

        // The top four bits are time that passes first, in steps of 700 ms.
        now = now + std::chrono::milliseconds(700 * (where >> 4));
        const unsigned channel = where & 0x0FU;
        if (channel == 0)
        {
            target.on_control_datagram(now, Endpoint{Address{{10, 0, 0, 1}}, 59}, datagram);
        }
        else if (channel == 1)
        {
            for (const std::byte byte : target.answer_find(datagram))
            {
                sink ^= std::to_integer<std::uint8_t>(byte);
            }
        }
        else if (channel == 2)
        {
            target.on_timer(now);
        }
        else if (channel == 15)
        {
            target.abort(now, "fuzz");
        }
        else
        {
            const std::size_t slot = (channel - 3) % Target::slot_count;
            const auto port = static_cast<std::uint16_t>(40000 + slot);
            target.on_transfer_datagram(now, slot, Endpoint{Address{{10, 0, 0, 1}}, port}, datagram);
        }
        carry_out(target, sink);
        target.on_timer(now);
        carry_out(target, sink);
    }
    // The compiler must not drop the reads.
    const volatile std::uint8_t keep = sink;
    static_cast<void>(keep);
    return 0;
}
