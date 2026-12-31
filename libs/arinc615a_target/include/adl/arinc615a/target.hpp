// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The target's side of ARINC 615A: the equipment that is loaded. It answers FIND (Attachment 3),
// serves the initialization file a data loader asks for, and carries out the Information (5.4.2),
// Upload (5.4.3) and Download (5.4.4, media and operator defined) operations, one at a time, for
// as long as it runs.
//
// It is a state machine in the same sense as DataLoader: it is given the time and the datagrams
// that arrive, it hands back the datagrams to send and the time it next wants to be called, and it
// holds no socket, thread, clock or file system. target_runner.hpp (adl::arinc615a_runner) drives
// it over adl::platform.
//
// What the equipment is and does is the TargetApplication's: what it holds, whether it takes an
// operation, where a load's bytes go and how a load is installed. The engine fetches the load's
// header file, then every file the header lists, checks each against the header and the whole
// against the Load CRC (adl::arinc665::StreamingLoadVerifier) as the bytes arrive, and only then
// asks the application to install it.
//
// Its memory is a workspace the caller gives it. The one allocation is reading a load's header
// file (the ARINC 665 model of it); nothing else allocates, nothing throws and nothing needs RTTI.

#include "adl/arinc615a/command.hpp"
#include "adl/arinc615a/data_loader.hpp"
#include "adl/arinc615a/endpoint.hpp"
#include "adl/arinc615a/error.hpp"
#include "adl/arinc615a/file_io.hpp"
#include "adl/arinc615a/find.hpp"
#include "adl/arinc615a/limits.hpp"
#include "adl/arinc615a/protocol_files.hpp"
#include "adl/arinc615a/status_code.hpp"
#include "adl/arinc615a/tftp_transfer.hpp"
#include "adl/arinc615a/time.hpp"
#include "adl/arinc665/load.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace adl::arinc615a
{

// ---- What the equipment decides ------------------------------------------------------------------

// The answer to a data loader that asks for an operation.
struct OperationAnswer
{
    enum class Decision : std::uint8_t
    {
        accept,
        deny,          // 0x1000; `reason` says why
        not_supported, // 0x1002
        wait,          // ask again in `wait_seconds` (a WAIT message)
    };
    Decision decision = Decision::accept;
    std::string_view reason{};      // 254 characters at most; used only during the call
    std::uint16_t wait_seconds = 0; // at least 1 with `wait`
};

// What became of a load the application was asked to install.
enum class InstallResult : std::uint8_t
{
    installed,
    failed,
    pending, // not done yet: the application calls Target::complete_install() when it is
};

// Things worth writing down that happen at a target. Each carries a name (a file, a load or an
// operation, or empty).
enum class TargetEvent : std::uint8_t
{
    operation_started, // subject: the operation
    operation_refused, // subject: the reason given
    operation_completed,
    operation_failed,  // subject: why
    aborted_by_loader, // subject: the operation
    loader_silent,     // the data loader stopped answering
    file_received,     // subject: the file
    file_sent,         // subject: the file
    file_unavailable,  // subject: a file a download asked for that could not be opened
    transfer_failed,   // subject: the file; it is tried again if it has tries left
    load_installed,    // subject: the load's part number
    load_failed,       // subject: why
};

[[nodiscard]] constexpr const char* to_string(TargetEvent event) noexcept
{
    switch (event)
    {
    case TargetEvent::operation_started:
        return "operation started";
    case TargetEvent::operation_refused:
        return "operation refused";
    case TargetEvent::operation_completed:
        return "operation completed";
    case TargetEvent::operation_failed:
        return "operation failed";
    case TargetEvent::aborted_by_loader:
        return "aborted by the data loader";
    case TargetEvent::loader_silent:
        return "the data loader stopped answering";
    case TargetEvent::file_received:
        return "file received";
    case TargetEvent::file_sent:
        return "file sent";
    case TargetEvent::file_unavailable:
        return "file not available";
    case TargetEvent::transfer_failed:
        return "transfer failed";
    case TargetEvent::load_installed:
        return "load installed";
    case TargetEvent::load_failed:
        return "load failed";
    }
    return "unknown";
}

[[nodiscard]] constexpr const char* to_string(OperationKind kind) noexcept
{
    switch (kind)
    {
    case OperationKind::information:
        return "Information";
    case OperationKind::upload:
        return "Upload";
    case OperationKind::download_media:
        return "Download (media defined)";
    case OperationKind::download_operator:
        return "Download (operator defined)";
    }
    return "unknown";
}

// The equipment. Every call is made on the engine's thread and is expected to be quick; a long
// installation returns InstallResult::pending so that the engine can keep the data loader
// informed while it runs. Views passed in are valid only during the call unless said otherwise.
class TargetApplication
{
public:
    virtual ~TargetApplication() = default;

    // A data loader asks for an operation. By default every operation is taken.
    [[nodiscard]] virtual OperationAnswer on_operation_request(OperationKind /*kind*/) noexcept
    {
        return {};
    }

    // Information: the hardware and the parts it holds. What the list views must stay valid until
    // the operation ends.
    [[nodiscard]] virtual ConfigurationList configuration() noexcept = 0;

    // Upload: the loads the data loader means to send. A returned reason refuses them all.
    [[nodiscard]] virtual std::optional<std::string_view> on_upload_request(const UploadRequest& /*request*/) noexcept
    {
        return std::nullopt;
    }

    // A load's header file has arrived and is sound. A returned reason refuses the load: it is for
    // other hardware, or older than what is installed. Nothing of it but the header has been
    // fetched yet.
    [[nodiscard]] virtual std::optional<std::string_view>
    on_load_header(const LoadReference& /*load*/, const adl::arinc665::HeaderFile& /*header*/) noexcept
    {
        return std::nullopt;
    }

    // Every file of the load is in the store, matches the header, and the Load CRC is right.
    [[nodiscard]] virtual InstallResult install(const LoadReference& load) noexcept = 0;

    // The load did not reach install(), or install failed: discard what was stored for it.
    virtual void abandon(const LoadReference& /*load*/) noexcept {}

    // Operator defined download: the files the equipment can give. What the list views must stay
    // valid until the operation ends.
    [[nodiscard]] virtual DownloadList downloadable_files() noexcept
    {
        return {};
    }

    // The operation that was under way has ended, with the status of its last status file.
    virtual void on_operation_end(OperationKind /*kind*/, StatusCode /*status*/) noexcept {}

    virtual void on_event(TargetEvent /*event*/, std::string_view /*subject*/) noexcept {}
};

// What the engine calls out to. The application is required. With no store an upload is refused,
// and with no files a download is.
//
// A load can hold two files of one name (ARINC 665-3 Appendix F has two LOAD.BIN, from
// different disks). The store is opened once for each, in the order the header file lists
// them, so a store that keeps files by name must not let the second take the first's place.
struct TargetServices
{
    TargetApplication* application = nullptr;
    FileSink* store = nullptr;   // where an upload's files go, the header file included
    FileSource* files = nullptr; // where a download's files come from
};

// ---- Set-up ----------------------------------------------------------------------------------

struct TargetConfig
{
    // The <THW_ID_POS> this equipment answers to (is_valid_thw_id_pos). The view must outlive the
    // Target.
    std::string_view thw_id_pos;
    // What FIND is answered with. The views must outlive the Target.
    FindAnswer identity;
    // The port requests arrive on: 59 by the standard. It is also taken to be the data loader's
    // port when a request has no "port" option.
    std::uint16_t control_port = tftp_control_port;

    // The block size our own requests ask for, and the most we agree to.
    std::size_t preferred_block_size = 1024;
    std::size_t max_block_size = 4096;

    // Attachment 4. The defaults are the standard's.
    Duration tftp_timeout = adl::arinc615a::tftp_timeout;
    unsigned tftp_retries = adl::arinc615a::tftp_retries;
    unsigned dlp_retries = adl::arinc615a::dlp_retries;
    Duration dally = tftp_dally;

    // How often a status file goes to the data loader while an operation runs. It has to be well
    // inside the data loader's time-out of 13 seconds.
    Duration status_interval = whole_seconds(3);

    // How many times the data loader may answer one of our requests with WAIT.
    unsigned max_waits = 10;
    // What a second data loader is told to wait while an operation is under way.
    std::uint16_t busy_wait_seconds = 5;

    // The largest protocol file received or sent: a load list, a configuration list, a status file.
    std::size_t max_protocol_file_bytes = std::size_t{8} * 1024;
    // The largest header file of a load.
    std::size_t max_header_file_bytes = std::size_t{32} * 1024;
};

// ---- The engine ----------------------------------------------------------------------------------

// A target. Construct it with its workspace, call start(), then give it the datagrams that arrive
// and the time, running take_commands() after each call.
class Target
{
public:
    static constexpr std::size_t slot_count = 6;
    static constexpr std::size_t max_commands = 32;
    static constexpr std::size_t max_loads = 16;
    static constexpr std::size_t max_download_files = 64;

    // The bytes of workspace a configuration needs.
    [[nodiscard]] static std::size_t workspace_bytes(const TargetConfig& config) noexcept;

    // `workspace` is used until the Target is destroyed. It is checked in start().
    Target(const TargetConfig& config, std::span<std::byte> workspace, const TargetServices& services) noexcept;
    Target(const Target&) = delete;
    Target& operator=(const Target&) = delete;

    // Readies the target. Error::buffer_too_small if the workspace is smaller than
    // workspace_bytes(), Error::invalid_value for a bad <THW_ID_POS>, block size or no
    // application, and the errors of encode_find_answer() for an identity that does not fit.
    [[nodiscard]] Result<void> start() noexcept;

    // ---- driving; after each call, run take_commands() -------------------------------------------

    // A datagram arrived on the control socket (port 59): a request from a data loader.
    void on_control_datagram(Instant now, const Endpoint& from, std::span<const std::byte> bytes) noexcept;
    // A datagram arrived on the socket of `slot`.
    void on_transfer_datagram(Instant now, std::size_t slot, const Endpoint& from,
                              std::span<const std::byte> bytes) noexcept;
    // Time passed. Call it at next_wake() (or any time: it does only what is due).
    void on_timer(Instant now) noexcept;

    // A datagram arrived on the FIND port (1001). The answer to send back to where it came from,
    // or nothing if it was not a FIND request. The bytes stay valid as long as the Target.
    [[nodiscard]] std::span<const std::byte> answer_find(std::span<const std::byte> datagram) const noexcept;

    // The installation that install() left pending has ended. `reason` goes to the data loader
    // when it failed.
    void complete_install(Instant now, bool installed, std::string_view reason = {}) noexcept;

    // The equipment gives up the operation under way (status 0x1003), with a reason for the
    // operator. Nothing happens if there is none.
    void abort(Instant now, std::string_view reason) noexcept;

    // ---- what to do ----------------------------------------------------------------------------

    // The datagrams to send and sockets to close that the last call asked for, handed over
    // once. The span and what it views are valid until the next call that drives the target.
    [[nodiscard]] std::span<const Command> take_commands() noexcept
    {
        const auto taken = std::span<const Command>{commands_}.first(command_count_);
        command_count_ = 0;
        return taken;
    }

    // When on_timer() should next be called, or `never`.
    [[nodiscard]] Instant next_wake() const noexcept;

    // An operation is under way.
    [[nodiscard]] bool busy() const noexcept
    {
        return phase_ != Phase::idle;
    }
    [[nodiscard]] std::uint16_t control_port() const noexcept
    {
        return config_.control_port;
    }
    // The size of buffer a datagram for the target must fit.
    [[nodiscard]] std::size_t datagram_buffer_bytes() const noexcept
    {
        return config_.max_block_size + 4 > 2048 ? config_.max_block_size + 4 : 2048;
    }

private:
    enum class Phase : std::uint8_t
    {
        idle,
        initializing, // the initialization file is on its way to the data loader
        working,      // the operation is under way
        ending,       // the last status file is on its way
    };

    // Where a working operation has got to.
    enum class Step : std::uint8_t
    {
        announcing, // the first status file has not been taken yet
        await_list, // waiting for .LUR, .LNR or .LNA
        send_list,  // .LCL or .LNL is on its way
        read_header,
        read_file,
        installing, // install() said pending
        write_file,
    };

    enum class Purpose : std::uint8_t
    {
        none,
        init_file,   // the data loader reads <THW_ID_POS>.LCI, .LUI, .LND or .LNO
        status_file, // we write .LCS, .LUS or .LNS
        list_out,    // we write .LCL or .LNL
        list_in,     // the data loader writes .LUR, .LNR or .LNA
        header_in,   // we read a load's header file
        data_in,     // we read a file of a load
        data_out,    // we write a file of a download
    };

    static constexpr std::string_view cannot_store = "could not store a file of the load";

    // The BlockSink and BlockSource of one slot.
    class SlotIo final : public BlockSink, public BlockSource
    {
    public:
        enum class Mode : std::uint8_t
        {
            none,
            memory_sink,
            memory_source,
            load_sink,   // a file of a load: into the store and through the checks
            file_source, // a file of a download
        };

        IoResult<void> write(std::span<const std::byte> bytes) noexcept override;
        std::uint64_t size() const noexcept override;
        IoResult<std::size_t> read(std::uint64_t offset, std::span<std::byte> out) noexcept override;

        Mode mode = Mode::none;
        std::span<std::byte> buffer;     // memory_sink: where it is collected
        std::size_t length = 0;          // memory_sink: bytes so far
        std::span<const std::byte> data; // memory_source
        FileSink* sink = nullptr;
        SinkHandle sink_handle = 0;
        adl::arinc665::StreamingLoadVerifier* verifier = nullptr;
        std::uint64_t* received = nullptr;       // load_sink: the load's byte count, for the ratio
        std::string_view refusal = cannot_store; // load_sink: why a write failed
        FileSource* source = nullptr;
        SourceHandle source_handle = 0;
        std::uint64_t source_size = 0;
    };

    struct Slot
    {
        TftpTransfer transfer;
        SlotIo io;
        Purpose purpose = Purpose::none;
        bool used = false;
        bool handled = false;       // the end of the transfer has been dealt with
        bool retry_pending = false; // a client transfer to start again at retry_at
        bool plain = false;         // ask again without options
        unsigned attempts = 0;      // DLP retries used
        unsigned waits = 0;
        Instant retry_at = never;
        std::array<char, 256> name{};
        std::size_t name_length = 0;

        [[nodiscard]] std::string_view name_view() const noexcept
        {
            return {name.data(), name_length};
        }
    };

    struct LoadState
    {
        LoadReference reference; // views the load list
        StatusCode status = StatusCode::accepted;
        std::uint8_t ratio = 0;
    };

    struct DownloadState
    {
        std::string_view name; // views the download list or answer
        StatusCode status = StatusCode::accepted;
    };

    static constexpr std::size_t no_slot = static_cast<std::size_t>(-1);

    // target.cpp: slots, commands and requests.
    void push(const Command& command) noexcept;
    void reply(const Endpoint& to, TftpErrorCode code, std::string_view text) noexcept;
    void reply_wait(const Endpoint& to, std::uint16_t seconds) noexcept;
    [[nodiscard]] std::size_t allocate_slot(Purpose purpose, std::string_view name) noexcept;
    void release_slot(std::size_t index) noexcept;
    // A datagram of this slot is among the commands, so its buffer cannot be written yet.
    [[nodiscard]] bool has_datagram_waiting(std::size_t index) const noexcept;
    // The slot of a transfer for `purpose` that is still running or is to be tried again.
    [[nodiscard]] std::size_t find_slot(Purpose purpose) const noexcept;
    void pump(Instant now, std::size_t index) noexcept;
    void settle(Instant now) noexcept;
    [[nodiscard]] TransferSettings transfer_settings() const noexcept;
    void handle_request(Instant now, const Endpoint& from, const TftpRequest& request) noexcept;
    void handle_initialization(Instant now, const Endpoint& from, const TftpRequest& request,
                               OperationKind kind) noexcept;
    void handle_list(Instant now, const Endpoint& from, const TftpRequest& request) noexcept;
    void event(TargetEvent what, std::string_view subject) noexcept;

    // target_operations.cpp: what the transfers are for.
    void on_slot_finished(Instant now, std::size_t index) noexcept;
    void on_transfer_failed(Instant now, std::size_t index) noexcept;
    void start_client(Instant now, std::size_t index) noexcept;
    void begin_operation(Instant now) noexcept;
    void send_status(Instant now) noexcept;
    [[nodiscard]] std::size_t encode_status() noexcept;
    void on_status_sent(Instant now) noexcept;
    void send_list(Instant now, std::size_t length, ProtocolFileKind kind) noexcept;
    void on_list_sent(Instant now) noexcept;
    void on_list_received(Instant now, std::size_t length) noexcept;
    void start_load(Instant now) noexcept;
    void on_header_received(Instant now, std::size_t length) noexcept;
    void read_next_file(Instant now) noexcept;
    void on_file_received(Instant now, std::size_t index) noexcept;
    void install_load(Instant now) noexcept;
    void load_done(Instant now) noexcept;
    void load_failed(Instant now, std::string_view reason) noexcept;
    void write_next_file(Instant now) noexcept;
    void on_file_sent(Instant now, std::size_t index) noexcept;
    void file_not_sent(Instant now) noexcept;
    void on_loader_abort(Instant now, StatusCode status) noexcept;
    void end_operation(StatusCode status, std::string_view text) noexcept;
    void finish_operation() noexcept;
    void stop_data_transfers(bool tell_the_loader) noexcept;
    void abandon_load() noexcept;
    void close_files(SlotIo& io) noexcept;
    void set_text(std::string_view text) noexcept;
    [[nodiscard]] std::string_view text() const noexcept
    {
        return {text_.data(), text_length_};
    }
    [[nodiscard]] std::string_view protocol_name(ProtocolFileKind kind) noexcept;
    [[nodiscard]] IoResult<void> store_header(std::string_view name, std::span<const std::byte> bytes) noexcept;
    [[nodiscard]] std::uint8_t load_ratio() const noexcept;
    [[nodiscard]] std::uint8_t overall_ratio() const noexcept;

    TargetConfig config_;
    TargetServices services_;
    std::span<std::byte> workspace_;
    bool started_ = false;

    std::array<Slot, slot_count> slots_;
    std::span<std::byte> list_in_;  // the load list, download list or answer from the loader
    std::span<std::byte> list_out_; // our .LCL or .LNL
    std::span<std::byte> status_;   // the status file under way
    std::span<std::byte> header_;   // the header file of the load under way
    std::span<std::byte> init_;     // the initialization file
    std::size_t status_length_ = 0;
    std::size_t list_out_length_ = 0;

    std::array<Command, max_commands> commands_{};
    std::size_t command_count_ = 0;
    bool commands_taken_ = false;
    std::array<std::byte, 128> reply_{}; // control socket replies
    std::array<std::byte, find_max_answer_size> find_answer_{};
    std::size_t find_answer_length_ = 0;
    std::array<char, 260> protocol_name_{};

    // The operation.
    Phase phase_ = Phase::idle;
    Step step_ = Step::announcing;
    OperationKind kind_ = OperationKind::information;
    StatusCode initialization_status_ = StatusCode::accepted;
    Endpoint requester_; // who asked for the initialization file
    Endpoint loader_;    // where we write: their address and their control port
    StatusCode final_status_ = StatusCode::completed;
    std::array<char, max_text_chars> text_{};
    std::size_t text_length_ = 0;

    // Status files.
    std::uint16_t counter_ = 0;
    bool status_due_ = false;
    bool first_status_sent_ = false;
    bool final_status_sent_ = false; // the status file now under way is the last
    Instant next_status_ = never;

    // Upload.
    std::array<LoadState, max_loads> loads_;
    std::size_t load_count_ = 0;
    std::size_t load_index_ = 0;
    bool load_open_ = false;             // a load is being received: abandon() is owed if it stops
    std::uint64_t load_received_ = 0;    // bytes of the load's files so far
    std::uint64_t load_before_file_ = 0; // load_received_ at the start of the file under way
    std::optional<adl::arinc665::StreamingLoadVerifier> verifier_;

    // Download.
    std::array<DownloadState, max_download_files> files_;
    std::size_t file_count_ = 0;
    std::size_t file_index_ = 0;
    std::uint16_t file_crc_ = 0; // of the file being sent
};

} // namespace adl::arinc615a
