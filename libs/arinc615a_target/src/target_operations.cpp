// SPDX-License-Identifier: GPL-3.0-or-later
// What the target's transfers are for: the status files and the three operations of section 5.4.
#include "adl/arinc615a/target.hpp"

#include <algorithm>

namespace adl::arinc615a
{
namespace
{

[[nodiscard]] ChecksumOption crc16_option(std::uint16_t crc) noexcept
{
    ChecksumOption option;
    option.type = adl::arinc665::CheckValueType::crc16;
    option.length = 2;
    option.value[0] = static_cast<std::byte>(crc >> 8);
    option.value[1] = static_cast<std::byte>(crc & 0xFF);
    return option;
}

constexpr std::string_view cannot_store = "could not store a file of the load";

// What the operator is told when the equipment's store refused: its own words if it gave any.
[[nodiscard]] std::string_view reason_or(std::string_view reason, std::string_view otherwise) noexcept
{
    return reason.empty() ? otherwise : reason;
}

[[nodiscard]] std::uint8_t percent(std::uint64_t done, std::uint64_t total) noexcept
{
    if (total == 0)
    {
        return 0;
    }
    return static_cast<std::uint8_t>(std::min<std::uint64_t>(done, total) * 100 / total);
}

[[nodiscard]] bool is_abort(StatusCode status) noexcept
{
    return status == StatusCode::aborted_by_target || status == StatusCode::aborted_by_data_loader ||
           status == StatusCode::aborted_by_operator;
}

} // namespace

// ---- When a transfer ends ----------------------------------------------------------------------

void Target::on_slot_finished(Instant now, std::size_t index) noexcept
{
    Slot& slot = slots_[index];
    const TransferOutcome outcome = slot.transfer.result().outcome;
    const StatusCode abort_status = slot.transfer.result().abort_status;
    const bool ok = outcome == TransferOutcome::succeeded;
    const Purpose purpose = slot.purpose;

    if (purpose == Purpose::init_file)
    {
        if (phase_ != Phase::initializing)
        {
            return;
        }
        if (ok && initialization_status_ == StatusCode::accepted)
        {
            begin_operation(now);
            return;
        }
        phase_ = Phase::idle;
        if (ok)
        {
            event(TargetEvent::operation_refused, text());
        }
        return;
    }
    if (outcome == TransferOutcome::peer_abort)
    {
        close_files(slot.io);
        on_loader_abort(now, abort_status);
        return;
    }
    if (purpose == Purpose::list_in)
    {
        // A list that did not arrive is written again by the data loader, or it gives up.
        if (ok && phase_ == Phase::working)
        {
            on_list_received(now, slot.io.length);
        }
        return;
    }
    if (!ok)
    {
        on_transfer_failed(now, index);
        return;
    }
    switch (purpose)
    {
    case Purpose::status_file:
        on_status_sent(now);
        return;
    case Purpose::list_out:
        on_list_sent(now);
        return;
    case Purpose::header_in:
        on_header_received(now, slot.io.length);
        return;
    case Purpose::data_in:
        on_file_received(now, index);
        return;
    case Purpose::data_out:
        on_file_sent(now, index);
        return;
    case Purpose::none:
    case Purpose::init_file:
    case Purpose::list_in:
        return;
    }
}

void Target::on_transfer_failed(Instant now, std::size_t index) noexcept
{
    Slot& slot = slots_[index];
    const TransferOutcome outcome = slot.transfer.result().outcome;
    const std::uint16_t wait = slot.transfer.result().wait_seconds;

    // What was received of a file is forgotten: it is asked for again from the start.
    if (slot.purpose == Purpose::data_in && verifier_)
    {
        verifier_->restart_file();
        load_received_ = load_before_file_;
    }
    close_files(slot.io);

    const auto again = [&slot](Instant at)
    {
        slot.retry_pending = true;
        slot.retry_at = at;
    };
    if (outcome == TransferOutcome::wait_requested && slot.waits < config_.max_waits)
    {
        ++slot.waits;
        again(now + whole_seconds(std::max<std::uint16_t>(wait, 1)));
        return;
    }
    if (outcome == TransferOutcome::option_refused && !slot.plain)
    {
        slot.plain = true;
        again(now);
        return;
    }
    event(TargetEvent::transfer_failed, slot.name_view());
    if (outcome != TransferOutcome::local_error && slot.attempts < config_.dlp_retries)
    {
        ++slot.attempts;
        again(now);
        return;
    }

    switch (slot.purpose)
    {
    case Purpose::status_file:
        if (phase_ != Phase::ending)
        {
            // Nobody is listening: the operation is over, with no one to tell.
            event(TargetEvent::loader_silent, to_string(kind_));
            final_status_ = StatusCode::aborted_by_target;
            set_text("the data loader stopped answering");
        }
        finish_operation();
        return;
    case Purpose::list_out:
        end_operation(StatusCode::aborted_by_target, "could not send the list");
        return;
    case Purpose::header_in:
        load_failed(now, "could not read the header file");
        return;
    case Purpose::data_in:
        // Two calls and not one with a conditional argument: in a Release build, MSVC 14.52 gave that
        // argument the length of the reason and the address of slot.name.
        if (outcome == TransferOutcome::local_error)
        {
            load_failed(now, reason_or(slot.io.refusal, cannot_store));
            return;
        }
        load_failed(now, "could not read a file of the load");
        return;
    case Purpose::data_out:
        file_not_sent(now);
        return;
    case Purpose::none:
    case Purpose::init_file:
    case Purpose::list_in:
        return;
    }
}

// Starts (or starts again) the transfer one of our own requests is for.
void Target::start_client(Instant now, std::size_t index) noexcept
{
    Slot& slot = slots_[index];
    slot.retry_pending = false;
    slot.retry_at = never;
    slot.handled = false;
    slot.io = SlotIo{};
    ClientOptions options;
    if (!slot.plain)
    {
        options.block_size = config_.preferred_block_size;
    }
    Result<void> started = std::unexpected(Error::invalid_value);
    switch (slot.purpose)
    {
    case Purpose::status_file:
        slot.io.mode = SlotIo::Mode::memory_source;
        slot.io.data = std::span<const std::byte>{status_}.first(status_length_);
        started = slot.transfer.start_write(now, loader_, slot.name_view(), options, slot.io, transfer_settings());
        break;
    case Purpose::list_out:
        slot.io.mode = SlotIo::Mode::memory_source;
        slot.io.data = std::span<const std::byte>{list_out_}.first(list_out_length_);
        if (!slot.plain)
        {
            options.checksum = crc16_option(adl::arinc665::crc_of<adl::arinc665::Crc16>(slot.io.data));
        }
        started = slot.transfer.start_write(now, loader_, slot.name_view(), options, slot.io, transfer_settings());
        break;
    case Purpose::header_in:
        slot.io.mode = SlotIo::Mode::memory_sink;
        slot.io.buffer = header_;
        if (!slot.plain)
        {
            options.transfer_size = 0;
        }
        started = slot.transfer.start_read(now, loader_, slot.name_view(), options, slot.io, transfer_settings());
        break;
    case Purpose::data_in:
    {
        if (!verifier_)
        {
            release_slot(index);
            load_failed(now, "could not read a file of the load");
            return;
        }
        adl::arinc665::StreamingLoadVerifier& verifier = *verifier_;
        const adl::arinc665::UserSuppliedFile& file = verifier.file(verifier.current_file());
        const auto opened = services_.store->open(slot.name_view(), file.length);
        if (!opened)
        {
            release_slot(index);
            load_failed(now, reason_or(opened.error().reason, cannot_store));
            return;
        }
        slot.io.mode = SlotIo::Mode::load_sink;
        slot.io.sink = services_.store;
        slot.io.sink_handle = *opened;
        slot.io.verifier = &verifier;
        slot.io.received = &load_received_;
        load_before_file_ = load_received_;
        if (!slot.plain)
        {
            // The 16-bit CRC of the header's entry tells two files of one name apart.
            options.checksum = crc16_option(file.crc);
            options.transfer_size = 0;
        }
        started = slot.transfer.start_read(now, loader_, slot.name_view(), options, slot.io, transfer_settings());
        break;
    }
    case Purpose::data_out:
    {
        const auto opened = services_.files->open(slot.name_view(), std::nullopt);
        if (!opened)
        {
            event(TargetEvent::file_unavailable, slot.name_view());
            release_slot(index);
            file_not_sent(now);
            return;
        }
        slot.io.mode = SlotIo::Mode::file_source;
        slot.io.source = services_.files;
        slot.io.source_handle = opened->handle;
        slot.io.source_size = opened->size;
        // The file is read once for its CRC, which goes with the request, and again to send it.
        // No header file is in the buffer during a download.
        adl::arinc665::Crc16 crc;
        for (std::uint64_t offset = 0; offset < opened->size;)
        {
            const auto read = slot.io.read(offset, header_);
            if (!read || *read == 0)
            {
                release_slot(index);
                file_not_sent(now);
                return;
            }
            crc.update(std::span<const std::byte>{header_}.first(*read));
            offset += *read;
        }
        file_crc_ = crc.value();
        if (!slot.plain)
        {
            options.checksum = crc16_option(file_crc_);
        }
        started = slot.transfer.start_write(now, loader_, slot.name_view(), options, slot.io, transfer_settings());
        break;
    }
    case Purpose::none:
    case Purpose::init_file:
    case Purpose::list_in:
        break;
    }
    if (!started)
    {
        // A request that does not fit the buffer: a name or a configuration that cannot work.
        release_slot(index);
        final_status_ = StatusCode::aborted_by_target;
        set_text("a request could not be made");
        finish_operation();
    }
}

// ---- Status files ------------------------------------------------------------------------------

void Target::begin_operation(Instant now) noexcept
{
    phase_ = Phase::working;
    step_ = Step::announcing;
    counter_ = 0;
    first_status_sent_ = false;
    final_status_sent_ = false;
    final_status_ = StatusCode::completed;
    status_due_ = true;
    next_status_ = now;
    text_length_ = 0;
    load_count_ = 0;
    load_index_ = 0;
    load_open_ = false;
    verifier_.reset();
    file_count_ = 0;
    file_index_ = 0;
    event(TargetEvent::operation_started, to_string(kind_));
}

void Target::send_status(Instant now) noexcept
{
    const ProtocolFileKind kind = kind_ == OperationKind::information ? ProtocolFileKind::lcs
                                  : kind_ == OperationKind::upload    ? ProtocolFileKind::lus
                                                                      : ProtocolFileKind::lns;
    next_status_ = now + config_.status_interval;
    const std::size_t index = allocate_slot(Purpose::status_file, protocol_name(kind));
    if (index == no_slot)
    {
        return; // still due: the next call tries again
    }
    status_length_ = encode_status();
    if (status_length_ == 0)
    {
        release_slot(index);
        final_status_ = StatusCode::aborted_by_target;
        set_text("a status file does not fit");
        finish_operation();
        return;
    }
    status_due_ = false;
    first_status_sent_ = true;
    final_status_sent_ = phase_ == Phase::ending;
    ++counter_;
    start_client(now, index);
    pump(now, index);
}

std::uint8_t Target::load_ratio() const noexcept
{
    return verifier_ ? percent(load_received_, verifier_->total_file_bytes()) : std::uint8_t{0};
}

std::uint8_t Target::overall_ratio() const noexcept
{
    if (kind_ == OperationKind::upload)
    {
        const std::uint64_t part = load_index_ < load_count_ ? load_ratio() : 0U;
        return percent(load_index_ * 100U + part, load_count_ * 100U);
    }
    return percent(file_index_, file_count_);
}

std::size_t Target::encode_status() noexcept
{
    const bool last = phase_ == Phase::ending;
    const StatusCode status = last ? final_status_ : counter_ == 0 ? StatusCode::accepted : StatusCode::in_progress;
    const bool progressing = status == StatusCode::in_progress;
    const std::uint16_t estimated = progressing ? estimated_time_unknown : std::uint16_t{0};
    const std::string_view description = last ? text() : std::string_view{};

    Result<std::size_t> size = std::unexpected(Error::invalid_value);
    if (kind_ == OperationKind::information)
    {
        size = encode_configuration_status(ConfigurationStatus{counter_, status, 0, estimated, description}, status_);
    }
    else if (kind_ == OperationKind::upload)
    {
        std::array<LoadProgress, max_loads> progress;
        for (std::size_t i = 0; i < load_count_; ++i)
        {
            const LoadState& load = loads_[i];
            StatusCode item = load.status;
            // A load the operation stopped short of ends as the operation did.
            if (last && is_abort(status) && item != StatusCode::completed && item != StatusCode::item_failed)
            {
                item = status;
            }
            const std::uint8_t ratio = item == StatusCode::completed ? std::uint8_t{100}
                                       : i == load_index_            ? load_ratio()
                                                                     : std::uint8_t{0};
            progress[i] = LoadProgress{load.reference.header_file_name, load.reference.load_part_number_name, ratio,
                                       item, item == StatusCode::item_failed ? text() : std::string_view{}};
        }
        const std::uint8_t ratio = status == StatusCode::completed ? std::uint8_t{100} : overall_ratio();
        size = encode_upload_status(UploadStatus{status, description, counter_, 0, estimated, ratio,
                                                 std::span<const LoadProgress>{progress.data(), load_count_}},
                                    status_);
    }
    else
    {
        std::array<FileProgress, max_download_files> progress;
        for (std::size_t i = 0; i < file_count_; ++i)
        {
            StatusCode item = files_[i].status;
            if (last && is_abort(status) && item != StatusCode::completed && item != StatusCode::item_failed)
            {
                item = status;
            }
            progress[i] = FileProgress{files_[i].name, item, {}};
        }
        const std::uint8_t ratio = status == StatusCode::completed ? std::uint8_t{100} : overall_ratio();
        size = encode_download_status(DownloadStatus{status, description, counter_, 0, estimated, ratio,
                                                     std::span<const FileProgress>{progress.data(), file_count_}},
                                      status_);
    }
    return size.value_or(0);
}

void Target::on_status_sent(Instant now) noexcept
{
    if (final_status_sent_)
    {
        finish_operation();
        return;
    }
    if (phase_ != Phase::working || step_ != Step::announcing)
    {
        return;
    }
    // The data loader has the status file that says "accepted": the operation can go on.
    if (kind_ == OperationKind::upload || kind_ == OperationKind::download_media)
    {
        step_ = Step::await_list;
        return;
    }
    const bool information = kind_ == OperationKind::information;
    const auto size = information ? encode_configuration_list(services_.application->configuration(), list_out_)
                                  : encode_download_list(services_.application->downloadable_files(), list_out_);
    if (!size)
    {
        end_operation(StatusCode::aborted_by_target,
                      information ? "the configuration list cannot be written" : "the file list cannot be written");
        return;
    }
    send_list(now, *size, information ? ProtocolFileKind::lcl : ProtocolFileKind::lnl);
}

// ---- Lists -------------------------------------------------------------------------------------

void Target::send_list(Instant now, std::size_t length, ProtocolFileKind kind) noexcept
{
    step_ = Step::send_list;
    list_out_length_ = length;
    const std::size_t index = allocate_slot(Purpose::list_out, protocol_name(kind));
    if (index == no_slot)
    {
        end_operation(StatusCode::aborted_by_target, "could not send the list");
        return;
    }
    start_client(now, index);
    pump(now, index);
}

void Target::on_list_sent(Instant /*now*/) noexcept
{
    if (phase_ != Phase::working)
    {
        return;
    }
    if (kind_ == OperationKind::information)
    {
        end_operation(StatusCode::completed, {});
    }
    else if (step_ == Step::send_list)
    {
        step_ = Step::await_list; // the operator's choice
    }
}

void Target::on_list_received(Instant now, std::size_t length) noexcept
{
    const auto bytes = std::span<const std::byte>{list_in_}.first(length);
    if (kind_ == OperationKind::upload)
    {
        const auto request = decode_upload_request(bytes);
        if (!request)
        {
            end_operation(StatusCode::aborted_by_target, "the load list is not valid");
            return;
        }
        if (request->loads.size() > max_loads)
        {
            end_operation(StatusCode::aborted_by_target, "too many loads");
            return;
        }
        load_count_ = 0;
        for (const LoadReference load : request->loads)
        {
            loads_[load_count_++] = LoadState{load, StatusCode::accepted, 0};
        }
        load_index_ = 0;
        if (const auto refused = services_.application->on_upload_request(*request))
        {
            end_operation(StatusCode::aborted_by_target, *refused);
            return;
        }
        start_load(now);
        return;
    }

    file_count_ = 0;
    const auto add = [this](std::string_view name)
    {
        if (file_count_ < max_download_files)
        {
            files_[file_count_] = DownloadState{name, StatusCode::accepted};
        }
        ++file_count_;
    };
    bool valid = false;
    if (kind_ == OperationKind::download_media)
    {
        if (const auto request = decode_download_request(bytes))
        {
            valid = true;
            for (const FileRequest file : request->files)
            {
                add(file.file_name);
            }
        }
    }
    else if (const auto answer = decode_download_answer(bytes))
    {
        valid = true;
        for (const std::string_view name : answer->file_names)
        {
            add(name);
        }
    }
    if (!valid || file_count_ > max_download_files)
    {
        file_count_ = 0;
        end_operation(StatusCode::aborted_by_target, valid ? "too many files" : "the file list is not valid");
        return;
    }
    file_index_ = 0;
    write_next_file(now);
}

// ---- Upload ------------------------------------------------------------------------------------

void Target::start_load(Instant now) noexcept
{
    verifier_.reset();
    load_received_ = 0;
    if (load_index_ >= load_count_)
    {
        end_operation(StatusCode::completed, {});
        return;
    }
    LoadState& load = loads_[load_index_];
    load.status = StatusCode::in_progress;
    load_open_ = true;
    step_ = Step::read_header;
    status_due_ = true;
    const std::size_t index = allocate_slot(Purpose::header_in, load.reference.header_file_name);
    if (index == no_slot)
    {
        load_failed(now, "could not read the header file");
        return;
    }
    start_client(now, index);
    pump(now, index);
}

IoResult<void> Target::store_header(std::string_view name, std::span<const std::byte> bytes) noexcept
{
    const auto opened = services_.store->open(name, bytes.size());
    if (!opened)
    {
        return std::unexpected(opened.error());
    }
    if (const auto written = services_.store->write(*opened, bytes); !written)
    {
        services_.store->discard(*opened);
        return written;
    }
    return services_.store->finish(*opened, ReceivedFile{bytes.size(), ChecksumVerdict::not_given});
}

void Target::on_header_received(Instant now, std::size_t length) noexcept
{
    if (phase_ != Phase::working)
    {
        return;
    }
    const auto bytes = std::span<const std::byte>{header_}.first(length);
    auto verifier = adl::arinc665::StreamingLoadVerifier::make(bytes);
    if (!verifier)
    {
        load_failed(now, "the header file is not valid");
        return;
    }
    const adl::arinc665::StreamingLoadVerifier& accepted = verifier_.emplace(std::move(*verifier));
    const LoadReference& load = loads_[load_index_].reference;
    event(TargetEvent::file_received, load.header_file_name);
    if (const auto refused = services_.application->on_load_header(load, accepted.header()))
    {
        load_failed(now, *refused);
        return;
    }
    if (const auto stored = store_header(load.header_file_name, bytes); !stored)
    {
        load_failed(now, reason_or(stored.error().reason, "could not store the header file"));
        return;
    }
    read_next_file(now);
}

void Target::read_next_file(Instant now) noexcept
{
    if (!verifier_)
    {
        return;
    }
    const adl::arinc665::StreamingLoadVerifier& verifier = *verifier_;
    if (verifier.current_file() >= verifier.file_count())
    {
        if (!verifier.finish_load())
        {
            load_failed(now, "the Load CRC or Load Check Value does not match");
            return;
        }
        install_load(now);
        return;
    }
    step_ = Step::read_file;
    const std::size_t index = allocate_slot(Purpose::data_in, verifier.file(verifier.current_file()).file_name);
    if (index == no_slot)
    {
        load_failed(now, "could not read a file of the load");
        return;
    }
    start_client(now, index);
    pump(now, index);
}

void Target::on_file_received(Instant now, std::size_t index) noexcept
{
    if (phase_ != Phase::working || !verifier_)
    {
        return;
    }
    Slot& slot = slots_[index];
    const std::uint64_t bytes = slot.transfer.result().bytes;
    if (!verifier_->finish_file())
    {
        close_files(slot.io);
        load_failed(now, "a file does not match the header file");
        return;
    }
    const auto stored = slot.io.sink->finish(slot.io.sink_handle, ReceivedFile{bytes, ChecksumVerdict::matched});
    slot.io.sink = nullptr;
    if (!stored)
    {
        load_failed(now, reason_or(stored.error().reason, cannot_store));
        return;
    }
    event(TargetEvent::file_received, slot.name_view());
    status_due_ = true;
    read_next_file(now);
}

void Target::install_load(Instant now) noexcept
{
    step_ = Step::installing;
    status_due_ = true;
    switch (services_.application->install(loads_[load_index_].reference))
    {
    case InstallResult::installed:
        load_done(now);
        return;
    case InstallResult::failed:
        load_failed(now, "installation failed");
        return;
    case InstallResult::pending:
        return; // complete_install() carries on; the status files go on meanwhile
    }
}

void Target::load_done(Instant now) noexcept
{
    loads_[load_index_].status = StatusCode::completed;
    load_open_ = false;
    event(TargetEvent::load_installed, loads_[load_index_].reference.load_part_number_name);
    ++load_index_;
    status_due_ = true;
    start_load(now);
}

void Target::load_failed(Instant /*now*/, std::string_view reason) noexcept
{
    if (phase_ != Phase::working)
    {
        return;
    }
    if (load_index_ < load_count_)
    {
        loads_[load_index_].status = StatusCode::item_failed;
    }
    event(TargetEvent::load_failed, reason);
    end_operation(StatusCode::aborted_by_target, reason);
}

void Target::abandon_load() noexcept
{
    if (load_open_ && load_index_ < load_count_)
    {
        load_open_ = false;
        services_.application->abandon(loads_[load_index_].reference);
    }
    load_open_ = false;
}

// ---- Download ----------------------------------------------------------------------------------

void Target::write_next_file(Instant now) noexcept
{
    if (phase_ != Phase::working)
    {
        return;
    }
    if (file_index_ >= file_count_)
    {
        end_operation(StatusCode::completed, {});
        return;
    }
    files_[file_index_].status = StatusCode::in_progress;
    step_ = Step::write_file;
    status_due_ = true;
    const std::size_t index = allocate_slot(Purpose::data_out, files_[file_index_].name);
    if (index == no_slot)
    {
        end_operation(StatusCode::aborted_by_target, "could not send a file");
        return;
    }
    start_client(now, index);
    pump(now, index);
}

void Target::on_file_sent(Instant now, std::size_t index) noexcept
{
    if (phase_ != Phase::working)
    {
        return;
    }
    close_files(slots_[index].io);
    files_[file_index_].status = StatusCode::completed;
    event(TargetEvent::file_sent, slots_[index].name_view());
    ++file_index_;
    write_next_file(now);
}

// A file that cannot be given is reported as failed and the rest go on.
void Target::file_not_sent(Instant now) noexcept
{
    if (phase_ != Phase::working || file_index_ >= file_count_)
    {
        return;
    }
    files_[file_index_].status = StatusCode::item_failed;
    ++file_index_;
    write_next_file(now);
}

// ---- Ending ------------------------------------------------------------------------------------

// The data loader's ABORT. 5.4.5: the target answers with a status file that carries the code.
void Target::on_loader_abort(Instant /*now*/, StatusCode status) noexcept
{
    event(TargetEvent::aborted_by_loader, to_string(kind_));
    if (phase_ == Phase::ending)
    {
        finish_operation(); // the last status file was itself refused: there is nothing more to say
        return;
    }
    if (phase_ != Phase::working)
    {
        return;
    }
    stop_data_transfers(false);
    end_operation(is_abort(status) ? status : StatusCode::aborted_by_data_loader, "aborted");
}

// Stops the work and leaves the last status file to be sent.
void Target::end_operation(StatusCode status, std::string_view reason) noexcept
{
    if (phase_ != Phase::working)
    {
        return;
    }
    phase_ = Phase::ending;
    final_status_ = status;
    set_text(reason);
    abandon_load();
    status_due_ = true;
}

void Target::finish_operation() noexcept
{
    if (phase_ == Phase::idle)
    {
        return;
    }
    stop_data_transfers(false);
    abandon_load();
    verifier_.reset();
    phase_ = Phase::idle;
    status_due_ = false;
    next_status_ = never;
    if (final_status_ == StatusCode::completed)
    {
        event(TargetEvent::operation_completed, to_string(kind_));
    }
    else
    {
        event(TargetEvent::operation_failed, text());
    }
    services_.application->on_operation_end(kind_, final_status_);
}

void Target::stop_data_transfers(bool tell_the_loader) noexcept
{
    for (std::size_t i = 0; i < slot_count; ++i)
    {
        Slot& slot = slots_[i];
        if (!slot.used || slot.purpose == Purpose::status_file || slot.purpose == Purpose::init_file ||
            (slot.handled && !slot.retry_pending))
        {
            continue;
        }
        if (tell_the_loader && !slot.retry_pending && slot.transfer.abort(StatusCode::aborted_by_target))
        {
            if (const auto outgoing = slot.transfer.take_outgoing())
            {
                push(Command{Command::Kind::send_from_slot, static_cast<std::uint8_t>(i), outgoing->to,
                             outgoing->bytes});
            }
        }
        release_slot(i);
    }
}

void Target::close_files(SlotIo& io) noexcept
{
    if (io.mode == SlotIo::Mode::load_sink && io.sink != nullptr)
    {
        io.sink->discard(io.sink_handle);
        io.sink = nullptr;
    }
    if (io.mode == SlotIo::Mode::file_source && io.source != nullptr)
    {
        io.source->close(io.source_handle);
        io.source = nullptr;
    }
}

// A text of a protocol file holds no control characters and at most 254 bytes.
void Target::set_text(std::string_view value) noexcept
{
    text_length_ = std::min(value.size(), text_.size());
    for (std::size_t i = 0; i < text_length_; ++i)
    {
        const auto byte = static_cast<unsigned char>(value[i]);
        text_[i] = byte < 0x20 || byte == 0x7F ? '?' : value[i];
    }
}

std::string_view Target::protocol_name(ProtocolFileKind kind) noexcept
{
    const std::string_view id = config_.thw_id_pos;
    const std::string_view suffix = extension(kind);
    std::ranges::copy(id, protocol_name_.begin());
    std::ranges::copy(suffix, protocol_name_.begin() + static_cast<std::ptrdiff_t>(id.size()));
    return {protocol_name_.data(), id.size() + suffix.size()};
}

} // namespace adl::arinc615a
