// SPDX-License-Identifier: GPL-3.0-or-later
// The target's slots, commands and requests. What the transfers are for is in
// target_operations.cpp.
#include "adl/arinc615a/target.hpp"

#include <algorithm>
#include <variant>

namespace adl::arinc615a
{
namespace
{

// An initialization file is its length, version, status and a text of at most 255 bytes.
constexpr std::size_t init_file_bytes = 300;
constexpr std::size_t min_protocol_file_bytes = 512;
constexpr std::size_t min_header_file_bytes = 512;

[[nodiscard]] std::size_t transfer_buffer_bytes(const TargetConfig& config) noexcept
{
    return std::max(max_packet_size(config.max_block_size), TftpTransfer::min_buffer_bytes);
}

[[nodiscard]] std::optional<OperationKind> operation_of(ProtocolFileKind kind) noexcept
{
    switch (kind)
    {
    case ProtocolFileKind::lci:
        return OperationKind::information;
    case ProtocolFileKind::lui:
        return OperationKind::upload;
    case ProtocolFileKind::lnd:
        return OperationKind::download_media;
    case ProtocolFileKind::lno:
        return OperationKind::download_operator;
    default:
        return std::nullopt;
    }
}

} // namespace

std::size_t Target::workspace_bytes(const TargetConfig& config) noexcept
{
    return slot_count * transfer_buffer_bytes(config) + 3 * config.max_protocol_file_bytes +
           config.max_header_file_bytes + init_file_bytes;
}

Target::Target(const TargetConfig& config, std::span<std::byte> workspace, const TargetServices& services) noexcept
    : config_(config), services_(services), workspace_(workspace)
{
}

Result<void> Target::start() noexcept
{
    if (services_.application == nullptr || !is_valid_thw_id_pos(config_.thw_id_pos) ||
        config_.max_block_size < tftp_default_block_size || config_.max_block_size > tftp_max_block_size ||
        config_.preferred_block_size > config_.max_block_size || config_.status_interval <= Duration::zero() ||
        config_.max_protocol_file_bytes < min_protocol_file_bytes ||
        config_.max_header_file_bytes < min_header_file_bytes)
    {
        return std::unexpected(Error::invalid_value);
    }
    if (workspace_.size() < workspace_bytes(config_))
    {
        return std::unexpected(Error::buffer_too_small);
    }
    const auto answer = encode_find_answer(config_.identity, find_answer_);
    if (!answer)
    {
        return std::unexpected(answer.error());
    }
    find_answer_length_ = *answer;

    std::size_t offset = 0;
    const auto take = [this, &offset](std::size_t bytes)
    {
        const auto taken = workspace_.subspan(offset, bytes);
        offset += bytes;
        return taken;
    };
    for (Slot& slot : slots_)
    {
        slot.transfer.set_buffer(take(transfer_buffer_bytes(config_)));
    }
    list_in_ = take(config_.max_protocol_file_bytes);
    list_out_ = take(config_.max_protocol_file_bytes);
    status_ = take(config_.max_protocol_file_bytes);
    header_ = take(config_.max_header_file_bytes);
    init_ = take(init_file_bytes);
    started_ = true;
    return {};
}

// ---- Driving ---------------------------------------------------------------------------------

void Target::on_control_datagram(Instant now, const Endpoint& from, std::span<const std::byte> bytes) noexcept
{
    command_count_ = 0;
    if (!started_)
    {
        return;
    }
    if (const auto packet = decode_packet(bytes))
    {
        // Anything but a request is not for the control port.
        if (const auto* request = std::get_if<TftpRequest>(&*packet))
        {
            handle_request(now, from, *request);
        }
    }
    settle(now);
}

void Target::on_transfer_datagram(Instant now, std::size_t index, const Endpoint& from,
                                  std::span<const std::byte> bytes) noexcept
{
    command_count_ = 0;
    if (!started_ || index >= slot_count || !slots_[index].used)
    {
        return;
    }
    slots_[index].transfer.on_datagram(now, from, bytes);
    pump(now, index);
    settle(now);
}

void Target::on_timer(Instant now) noexcept
{
    command_count_ = 0;
    if (!started_)
    {
        return;
    }
    for (std::size_t i = 0; i < slot_count; ++i)
    {
        Slot& slot = slots_[i];
        if (!slot.used)
        {
            continue;
        }
        if (slot.retry_pending)
        {
            if (now < slot.retry_at)
            {
                continue;
            }
            start_client(now, i);
        }
        else
        {
            slot.transfer.on_timer(now);
        }
        pump(now, i);
    }
    settle(now);
}

std::span<const std::byte> Target::answer_find(std::span<const std::byte> datagram) const noexcept
{
    const auto packet = decode_find(datagram);
    if (!started_ || !packet || !std::holds_alternative<FindRequest>(*packet))
    {
        return {};
    }
    return std::span<const std::byte>{find_answer_}.first(find_answer_length_);
}

void Target::complete_install(Instant now, bool installed, std::string_view reason) noexcept
{
    command_count_ = 0;
    if (phase_ != Phase::working || step_ != Step::installing)
    {
        return;
    }
    if (installed)
    {
        load_done(now);
    }
    else
    {
        load_failed(now, reason.empty() ? std::string_view{"installation failed"} : reason);
    }
    settle(now);
}

void Target::abort(Instant now, std::string_view reason) noexcept
{
    command_count_ = 0;
    if (phase_ != Phase::working)
    {
        return;
    }
    stop_data_transfers(true);
    end_operation(StatusCode::aborted_by_target, reason);
    settle(now);
}

Instant Target::next_wake() const noexcept
{
    Instant wake = never;
    for (const Slot& slot : slots_)
    {
        if (slot.used)
        {
            wake = earlier_of(wake, slot.retry_pending ? slot.retry_at : slot.transfer.next_wake());
        }
    }
    if (phase_ == Phase::working && find_slot(Purpose::status_file) == no_slot)
    {
        wake = earlier_of(wake, next_status_);
    }
    return wake;
}

// Sends the status file that is due, when there is none already on its way.
void Target::settle(Instant now) noexcept
{
    if (phase_ != Phase::working && phase_ != Phase::ending)
    {
        return;
    }
    if (find_slot(Purpose::status_file) != no_slot)
    {
        return;
    }
    if (status_due_ || (phase_ == Phase::working && now >= next_status_))
    {
        send_status(now);
    }
}

// ---- Commands and slots ------------------------------------------------------------------------

void Target::push(const Command& command) noexcept
{
    if (command_count_ < commands_.size())
    {
        commands_[command_count_++] = command;
    }
}

void Target::reply(const Endpoint& to, TftpErrorCode code, std::string_view message) noexcept
{
    if (const auto size = encode_error(TftpError{code, message}, reply_))
    {
        push(Command{Command::Kind::send_from_control, 0, to, std::span<const std::byte>{reply_}.first(*size)});
    }
}

void Target::reply_wait(const Endpoint& to, std::uint16_t seconds) noexcept
{
    if (const auto size = encode_wait(WaitMessage{seconds}, reply_))
    {
        push(Command{Command::Kind::send_from_control, 0, to, std::span<const std::byte>{reply_}.first(*size)});
    }
}

bool Target::has_datagram_waiting(std::size_t index) const noexcept
{
    const auto waiting = std::span<const Command>{commands_}.first(command_count_);
    return std::ranges::any_of(waiting, [index](const Command& command)
                               { return command.kind == Command::Kind::send_from_slot && command.slot == index; });
}

std::size_t Target::allocate_slot(Purpose purpose, std::string_view name) noexcept
{
    std::size_t index = no_slot;
    for (std::size_t i = 0; i < slot_count && index == no_slot; ++i)
    {
        if (!slots_[i].used && !has_datagram_waiting(i))
        {
            index = i;
        }
    }
    // Every slot is taken: one that is only lingering over a last block gives way.
    for (std::size_t i = 0; i < slot_count && index == no_slot; ++i)
    {
        if (slots_[i].used && slots_[i].handled && !slots_[i].retry_pending && !has_datagram_waiting(i))
        {
            release_slot(i);
            index = i;
        }
    }
    if (index == no_slot)
    {
        return no_slot;
    }
    Slot& slot = slots_[index];
    slot.transfer.reset();
    slot.io = SlotIo{};
    slot.purpose = purpose;
    slot.used = true;
    slot.handled = false;
    slot.retry_pending = false;
    slot.plain = false;
    slot.attempts = 0;
    slot.waits = 0;
    slot.retry_at = never;
    slot.name_length = std::min(name.size(), slot.name.size());
    std::copy_n(name.begin(), slot.name_length, slot.name.begin());
    return index;
}

void Target::release_slot(std::size_t index) noexcept
{
    Slot& slot = slots_[index];
    close_files(slot.io);
    slot.used = false;
    slot.retry_pending = false;
    slot.purpose = Purpose::none;
    slot.transfer.reset();
    slot.io = SlotIo{};
    push(Command{Command::Kind::release_slot, static_cast<std::uint8_t>(index), {}, {}});
}

std::size_t Target::find_slot(Purpose purpose) const noexcept
{
    for (std::size_t i = 0; i < slot_count; ++i)
    {
        const Slot& slot = slots_[i];
        if (slot.used && slot.purpose == purpose && (!slot.handled || slot.retry_pending))
        {
            return i;
        }
    }
    return no_slot;
}

// Collects what a slot's transfer has to send and deals with its ending.
void Target::pump(Instant now, std::size_t index) noexcept
{
    Slot& slot = slots_[index];
    if (!slot.used)
    {
        return;
    }
    if (const auto outgoing = slot.transfer.take_outgoing())
    {
        push(Command{Command::Kind::send_from_slot, static_cast<std::uint8_t>(index), outgoing->to, outgoing->bytes});
    }
    if (!slot.handled && slot.transfer.finished())
    {
        slot.handled = true;
        on_slot_finished(now, index);
    }
    if (slot.used && slot.handled && !slot.transfer.active() && !slot.retry_pending)
    {
        release_slot(index);
    }
}

TransferSettings Target::transfer_settings() const noexcept
{
    TransferSettings settings;
    settings.max_block_size = config_.max_block_size;
    settings.timeout = config_.tftp_timeout;
    settings.retries = config_.tftp_retries;
    settings.dally = config_.dally;
    return settings;
}

// ---- Requests --------------------------------------------------------------------------------

void Target::handle_request(Instant now, const Endpoint& from, const TftpRequest& request) noexcept
{
    const std::string_view name = request.file_name;
    const auto kind = kind_of_file_name(name);
    const bool ours = kind && name.size() == config_.thw_id_pos.size() + 4 &&
                      name.substr(0, config_.thw_id_pos.size()) == config_.thw_id_pos;
    if (ours && request.kind == TftpRequest::Kind::read)
    {
        if (const auto operation = operation_of(*kind))
        {
            handle_initialization(now, from, request, *operation);
            return;
        }
    }
    if (ours && request.kind == TftpRequest::Kind::write &&
        (*kind == ProtocolFileKind::lur || *kind == ProtocolFileKind::lnr || *kind == ProtocolFileKind::lna))
    {
        handle_list(now, from, request);
        return;
    }
    reply(from, TftpErrorCode::file_not_found, "no such file");
}

void Target::handle_initialization(Instant now, const Endpoint& from, const TftpRequest& request,
                                   OperationKind kind) noexcept
{
    if (phase_ != Phase::idle)
    {
        const std::size_t serving = find_slot(Purpose::init_file);
        if (serving != no_slot && from == requester_ && slots_[serving].name_view() == request.file_name)
        {
            slots_[serving].transfer.on_repeated_request(now);
            pump(now, serving);
            return;
        }
        reply_wait(from, config_.busy_wait_seconds); // one operation at a time
        return;
    }

    OperationAnswer answer = services_.application->on_operation_request(kind);
    const bool downloads = kind == OperationKind::download_media || kind == OperationKind::download_operator;
    if (answer.decision == OperationAnswer::Decision::accept &&
        ((kind == OperationKind::upload && services_.store == nullptr) || (downloads && services_.files == nullptr)))
    {
        answer = OperationAnswer{OperationAnswer::Decision::not_supported, {}, 0};
    }
    if (answer.decision == OperationAnswer::Decision::wait)
    {
        reply_wait(from, std::max<std::uint16_t>(answer.wait_seconds, 1));
        return;
    }

    set_text(answer.reason);
    InitializationFile file;
    file.status = answer.decision == OperationAnswer::Decision::accept ? StatusCode::accepted
                  : answer.decision == OperationAnswer::Decision::deny ? StatusCode::operation_denied
                                                                       : StatusCode::operation_not_supported;
    file.description = text();
    const auto size = encode_initialization_file(file, init_);
    const std::size_t index = size ? allocate_slot(Purpose::init_file, request.file_name) : no_slot;
    if (index == no_slot)
    {
        reply_wait(from, config_.busy_wait_seconds);
        return;
    }

    kind_ = kind;
    initialization_status_ = file.status;
    requester_ = from;
    // We write to the data loader's control port: the standard's, or the one its "port" option
    // names (5.3.2.3.8.6), which the OACK echoes.
    loader_ = Endpoint{from.address, config_.control_port};
    if (const auto options = read_transfer_options(request.options); options && options->port)
    {
        loader_.port = *options->port;
    }
    phase_ = Phase::initializing;

    Slot& slot = slots_[index];
    slot.io.mode = SlotIo::Mode::memory_source;
    slot.io.data = std::span<const std::byte>{init_}.first(*size);
    TransferSettings settings = transfer_settings();
    settings.acknowledge_port = true;
    slot.transfer.accept_read(now, from, request, slot.io, settings);
    pump(now, index);
}

void Target::handle_list(Instant now, const Endpoint& from, const TftpRequest& request) noexcept
{
    const auto kind = kind_of_file_name(request.file_name);
    const std::size_t receiving = find_slot(Purpose::list_in);
    if (receiving != no_slot && slots_[receiving].transfer.peer() == from)
    {
        slots_[receiving].transfer.on_repeated_request(now);
        pump(now, receiving);
        return;
    }
    const ProtocolFileKind wanted = kind_ == OperationKind::upload           ? ProtocolFileKind::lur
                                    : kind_ == OperationKind::download_media ? ProtocolFileKind::lnr
                                                                             : ProtocolFileKind::lna;
    // 6.2.7.3: the data loader writes its list after the status file that says "accepted". It may
    // do so before we have seen that status file acknowledged.
    const bool in_turn = step_ == Step::await_list || (step_ == Step::announcing && first_status_sent_) ||
                         (step_ == Step::send_list && kind_ == OperationKind::download_operator);
    if (phase_ != Phase::working || kind_ == OperationKind::information || kind != wanted || !in_turn ||
        from.address != loader_.address || receiving != no_slot)
    {
        reply(from, TftpErrorCode::illegal_operation, "not expected");
        return;
    }
    const std::size_t index = allocate_slot(Purpose::list_in, request.file_name);
    if (index == no_slot)
    {
        reply_wait(from, config_.busy_wait_seconds);
        return;
    }
    Slot& slot = slots_[index];
    slot.io.mode = SlotIo::Mode::memory_sink;
    slot.io.buffer = list_in_;
    // If our acknowledgement of the last block is lost, the data loader sends the block again
    // after its time-out. We stay long enough to answer that: the dally by itself ends just as
    // the block arrives.
    TransferSettings settings = transfer_settings();
    settings.dally = config_.dally + config_.tftp_timeout;
    slot.transfer.accept_write(now, from, request, slot.io, settings);
    pump(now, index);
}

void Target::event(TargetEvent what, std::string_view subject) noexcept
{
    services_.application->on_event(what, subject);
}

// ---- A slot's bytes ----------------------------------------------------------------------------

IoResult<void> Target::SlotIo::write(std::span<const std::byte> bytes) noexcept
{
    if (mode == Mode::memory_sink)
    {
        if (bytes.size() > buffer.size() - length)
        {
            return std::unexpected(IoFailure{IoError::no_space, 0});
        }
        std::ranges::copy(bytes, buffer.begin() + static_cast<std::ptrdiff_t>(length));
        length += bytes.size();
        return {};
    }
    if (mode == Mode::load_sink && sink != nullptr)
    {
        if (const auto written = sink->write(sink_handle, bytes); !written)
        {
            if (!written.error().reason.empty())
            {
                refusal = written.error().reason;
            }
            return written;
        }
        verifier->update(bytes);
        *received += bytes.size();
        return {};
    }
    return std::unexpected(IoFailure{IoError::io_error, 0});
}

std::uint64_t Target::SlotIo::size() const noexcept
{
    return mode == Mode::file_source ? source_size : data.size();
}

IoResult<std::size_t> Target::SlotIo::read(std::uint64_t offset, std::span<std::byte> out) noexcept
{
    if (mode == Mode::file_source && source != nullptr)
    {
        return source->read(source_handle, offset, out);
    }
    if (mode != Mode::memory_source)
    {
        return std::unexpected(IoFailure{IoError::io_error, 0});
    }
    if (offset >= data.size())
    {
        return std::size_t{0};
    }
    const auto rest = data.subspan(static_cast<std::size_t>(offset));
    const std::size_t count = std::min(out.size(), rest.size());
    std::ranges::copy(rest.first(count), out.begin());
    return count;
}

} // namespace adl::arinc615a
