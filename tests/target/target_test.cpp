// SPDX-License-Identifier: GPL-3.0-or-later
// The target's engine against the data loader's own engine: every operation of section 5.4,
// the ways each can be refused or stopped, and a link that loses datagrams. Both ends are this
// project's reading of the standard, so these tests show that the target does what it says, not
// that the reading is right.

#include "target_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <chrono>
#include <string>
#include <vector>

using namespace adl::arinc615a;
using namespace adl::test;
using namespace std::chrono_literals;

namespace
{

// A link slow enough for something to happen in the middle of an operation.
void slow_down(TargetRig& rig)
{
    adl::fake::LinkProfile profile;
    profile.latency = 20ms;
    rig.network.set_profile(profile);
}

MediaFiles held_files()
{
    MediaFiles files;
    const auto add = [&files](const std::string& name, std::size_t size, std::uint64_t seed)
    {
        const Bytes bytes = pattern(size, seed);
        files.entries.push_back(MediaFiles::Entry{name, "", 1, bytes, crc16_value(bytes)});
    };
    add("FAULTS.LOG", 5000, 11);
    add("CONFIG.DAT", 100, 12);
    return files;
}

void check_stored(const TargetRig& rig, const SampleLoad& load)
{
    for (const auto& item : load.item.reads)
    {
        INFO(item.name);
        REQUIRE(rig.store.files.contains(item.name));
        CHECK(rig.store.files.at(item.name) == item.expected);
    }
}

} // namespace

TEST_CASE("a target answers FIND with who it is", "[target][ADL-TOR-112]")
{
    TargetRig rig;
    REQUIRE(rig.start_target());
    const std::array<Address, 1> destinations{Address{TargetRig::target_address.octets}};
    FindConfig config;
    config.destinations = destinations;
    std::array<FindTarget, 4> found{};

    const auto count = Runner{rig.loader_host}.find(config, found);

    REQUIRE(count.has_value());
    REQUIRE(*count == 1);
    CHECK(found[0].hardware_id.view() == "HNPFMS");
    CHECK(found[0].literal_name.view() == "FMS LEFT");
}

TEST_CASE("an Information operation reports what the target holds", "[target][ADL-TOR-112]")
{
    TargetRig rig;
    REQUIRE(rig.start_target());

    const auto outcome = rig.run(InformationOperation{});

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::completed);
    CHECK(rig.recorder.configuration_lists == 1);
    CHECK(rig.recorder.part_numbers == std::vector<std::string>{"ACM47-1234-5678", "ACM47-8765-4321"});
    REQUIRE_FALSE(rig.recorder.status_codes.empty());
    CHECK(rig.recorder.status_counters.front() == 0);
    CHECK(rig.recorder.status_codes.front() == StatusCode::accepted);
    CHECK(rig.recorder.status_codes.back() == StatusCode::completed);
    CHECK(outcome->statuses_lost == 0);
    CHECK(rig.equipment.ended == std::vector<StatusCode>{StatusCode::completed});
    CHECK_FALSE(rig.node.target().busy());
}

TEST_CASE("an upload leaves the load's files in the store and installs it", "[target][ADL-TOR-110]")
{
    const auto load = make_sample_load(200 * 1024);
    TargetRig rig;
    rig.source = std::make_unique<MediaSource>(load.files);
    REQUIRE(rig.start_target());
    std::vector<LoadReference> references;

    const auto outcome = rig.run(upload_of(load, references));

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::completed);
    CHECK(outcome->items_failed == 0);
    check_stored(rig, load);
    CHECK(rig.equipment.installed == std::vector<std::string>{load.item.load_part_number});
    CHECK(rig.equipment.abandoned.empty());
    CHECK(rig.store.open_files() == 0);
    CHECK(rig.source->open_files() == 0);
    // The target asks for each file by name, and by the CRC the header file records.
    REQUIRE(rig.source->requests.size() == load.item.reads.size());
    for (std::size_t i = 1; i < load.item.reads.size(); ++i)
    {
        CHECK(rig.source->requests[i].name == load.item.reads[i].name);
        CHECK(rig.source->requests[i].crc16 == load.item.reads[i].crc16);
    }
}

TEST_CASE("an upload of two loads installs both", "[target][ADL-TOR-110]")
{
    const auto first = make_sample_load(4 * 1024);
    adl::arinc665::LoadSpec spec = adl::samples::sample_load_spec();
    spec.header_file_name = "SECOND.LUH";
    spec.part_number = adl::arinc665::PartNumber{"ACM48-5555-6666"};
    spec.data_files = {
        {"SECOND.BIN", adl::arinc665::PartNumber{}, pattern(2000, 9), adl::arinc665::CheckValueType::none}};
    spec.support_files.clear();
    const adl::arinc665::Load second = std::move(*adl::arinc665::build_load(spec));
    MediaFiles files = first.files;
    const auto add = [&files](const std::string& name, const Bytes& bytes)
    { files.entries.push_back(MediaFiles::Entry{name, "", 1, bytes, crc16_value(bytes)}); };
    add(second.header_file_name, second.header_bytes);
    add("SECOND.BIN", second.data_files[0].bytes);
    TargetRig rig;
    rig.source = std::make_unique<MediaSource>(files);
    REQUIRE(rig.start_target());
    const std::array<LoadReference, 2> references{LoadReference{first.item.header_name, first.item.load_part_number},
                                                  LoadReference{second.header_file_name, "ACM48-5555-6666"}};

    const auto outcome = rig.run(UploadOperation{UploadRequest{references}});

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::completed);
    CHECK(rig.equipment.installed == std::vector<std::string>{first.item.load_part_number, "ACM48-5555-6666"});
    CHECK(rig.store.files.at("SECOND.BIN") == second.data_files[0].bytes);
}

TEST_CASE("a file that does not match the header file is not installed", "[target][ADL-TOR-110]")
{
    auto load = make_sample_load(8 * 1024);
    const std::string bad = load.item.reads.at(1).name;
    for (auto& entry : load.files.entries)
    {
        if (entry.name == bad)
        {
            entry.bytes[10] ^= std::byte{1};
        }
    }
    TargetRig rig;
    rig.source = std::make_unique<MediaSource>(load.files);
    REQUIRE(rig.start_target());
    std::vector<LoadReference> references;

    const auto outcome = rig.run(upload_of(load, references));

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::aborted_by_target);
    CHECK(outcome->items_failed == 1);
    CHECK(rig.equipment.installed.empty());
    CHECK(rig.equipment.abandoned == std::vector<std::string>{load.item.load_part_number});
    CHECK_FALSE(rig.store.files.contains(bad));
    CHECK(rig.store.open_files() == 0);
    CHECK_FALSE(rig.node.target().busy());
}

TEST_CASE("the equipment can refuse a load once it has seen the header file", "[target][ADL-TOR-111]")
{
    const auto load = make_sample_load();
    TargetRig rig;
    rig.source = std::make_unique<MediaSource>(load.files);
    rig.equipment.refuse_header = "not for this hardware";
    REQUIRE(rig.start_target());
    std::vector<LoadReference> references;

    const auto outcome = rig.run(upload_of(load, references));

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::aborted_by_target);
    CHECK(rig.source->requests.size() == 1); // the header file and nothing after it
    CHECK(rig.store.files.empty());
    CHECK(rig.recorder.status_texts.back() == "not for this hardware");
}

TEST_CASE("the operator is told why the equipment's store refused a file", "[target]")
{
    const auto load = make_sample_load();
    const std::string header = load.item.header_name;
    const std::string data = load.load.data_files.at(1).name;
    TargetRig rig;
    rig.source = std::make_unique<MediaSource>(load.files);
    std::string expected = "the image is for another chip";
    rig.store.reason = expected;

    SECTION("when it opens the header file")
    {
        rig.store.refuse_open = true;
        rig.store.only = header;
    }
    SECTION("when it opens a data file")
    {
        rig.store.refuse_open = true;
        rig.store.only = data;
    }
    SECTION("when it is given a data file's bytes")
    {
        rig.store.fail_write = true;
        rig.store.only = data;
    }
    SECTION("when a data file is complete")
    {
        rig.store.fail_finish = true;
        rig.store.only = data;
    }
    SECTION("and that a file could not be stored when it gives no reason")
    {
        rig.store.fail_write = true;
        rig.store.only = data;
        rig.store.reason = {};
        expected = "could not store a file of the load";
    }
    REQUIRE(rig.start_target());
    std::vector<LoadReference> references;

    const auto outcome = rig.run(upload_of(load, references));

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::aborted_by_target);
    CHECK(rig.recorder.status_texts.back() == expected);
    CHECK(rig.equipment.installed.empty());
    CHECK(rig.equipment.abandoned.size() == 1);
    CHECK(rig.store.open_files() == 0);
}

TEST_CASE("an installation that takes a while is reported while it runs", "[target]")
{
    const auto load = make_sample_load();
    TargetRig rig;
    rig.source = std::make_unique<MediaSource>(load.files);
    rig.equipment.install_result = InstallResult::pending;
    REQUIRE(rig.start_target());
    // Longer than the data loader's time-out of 13 seconds: the status files have to go on.
    rig.world.schedule_after(
        40s, [&rig] { rig.node.drive([](Target& target, Instant now) { target.complete_install(now, true); }); });
    std::vector<LoadReference> references;

    const auto outcome = rig.run(upload_of(load, references));

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::completed);
    CHECK(outcome->statuses_received >= 10);
    CHECK(rig.equipment.ended == std::vector<StatusCode>{StatusCode::completed});
}

TEST_CASE("an installation that fails ends the operation with the reason", "[target][ADL-TOR-111]")
{
    const auto load = make_sample_load();
    TargetRig rig;
    rig.source = std::make_unique<MediaSource>(load.files);
    rig.equipment.install_result = InstallResult::pending;
    REQUIRE(rig.start_target());
    rig.world.schedule_after(10s,
                             [&rig]
                             {
                                 rig.node.drive([](Target& target, Instant now)
                                                { target.complete_install(now, false, "flash write failed"); });
                             });
    std::vector<LoadReference> references;

    const auto outcome = rig.run(upload_of(load, references));

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::aborted_by_target);
    CHECK(rig.recorder.status_texts.back() == "flash write failed");
    CHECK(rig.equipment.abandoned.size() == 1);
}

TEST_CASE("a media defined download gives the files asked for and says which it has not", "[target][ADL-TOR-112]")
{
    TargetRig rig;
    rig.held = std::make_unique<MediaSource>(held_files());
    REQUIRE(rig.start_target());
    const std::array<FileRequest, 3> wanted{FileRequest{"FAULTS.LOG"}, FileRequest{"MISSING.BIN"},
                                            FileRequest{"CONFIG.DAT"}};

    const auto outcome = rig.run(MediaDownloadOperation{DownloadRequest{wanted}});

    REQUIRE(outcome.has_value());
    CHECK(outcome->files_received == 2);
    CHECK(outcome->items_failed == 1);
    CHECK(outcome->checksum_mismatches == 0);
    CHECK(rig.sink.files.at("FAULTS.LOG") == pattern(5000, 11));
    CHECK(rig.sink.files.at("CONFIG.DAT") == pattern(100, 12));
    CHECK(rig.recorder.received_checksums ==
          std::vector<ChecksumVerdict>{ChecksumVerdict::matched, ChecksumVerdict::matched});
    CHECK(rig.held->open_files() == 0);
}

// Loses the first acknowledgement of a block 1 that the target sends: in an upload and in a
// download that is the one for the loader's list, the first file the target receives.
void lose_acknowledgement_of_list(TargetRig& rig, bool& lost)
{
    rig.network.set_filter(
        [&lost](const adl::fake::PacketInfo& packet)
        {
            const bool from_target = packet.from.address == TargetRig::target_address;
            const bool acknowledges_block_1 =
                packet.payload.size() == 4 && packet.payload[1] == std::byte{4} && packet.payload[3] == std::byte{1};
            if (!lost && from_target && acknowledges_block_1)
            {
                lost = true;
                return adl::fake::Verdict::drop;
            }
            return adl::fake::Verdict::deliver;
        });
}

// A target that is quick sends its first file right behind its acknowledgement of the file
// list, and the loader can come to the file first: the two arrive on different sockets, and
// UDP promises no order. Here the acknowledgement is lost, which has the same effect.
TEST_CASE("a downloaded file that overtakes the acknowledgement of the list is accepted", "[target]")
{
    TargetRig rig;
    rig.held = std::make_unique<MediaSource>(held_files());
    REQUIRE(rig.start_target());
    bool dropped = false;
    lose_acknowledgement_of_list(rig, dropped);
    const std::array<FileRequest, 1> wanted{FileRequest{"CONFIG.DAT"}};

    const auto outcome = rig.run(MediaDownloadOperation{DownloadRequest{wanted}});

    REQUIRE(dropped);
    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::completed);
    CHECK(outcome->files_received == 1);
    CHECK(rig.recorder.count(Notice::request_refused) == 0);
    CHECK(rig.equipment.count(TargetEvent::transfer_failed) == 0);
}

TEST_CASE("an upload goes on when the acknowledgement of the load list is lost", "[target]")
{
    const auto load = make_sample_load(4 * 1024);
    TargetRig rig;
    rig.source = std::make_unique<MediaSource>(load.files);
    REQUIRE(rig.start_target());
    bool dropped = false;
    lose_acknowledgement_of_list(rig, dropped);
    std::vector<LoadReference> references;

    const auto outcome = rig.run(upload_of(load, references));

    REQUIRE(dropped);
    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::completed);
    CHECK(rig.recorder.count(Notice::transfer_failed) == 0);
    check_stored(rig, load);
}

TEST_CASE("an operator defined download offers the files and sends the ones chosen", "[target][ADL-TOR-112]")
{
    TargetRig rig;
    rig.held = std::make_unique<MediaSource>(held_files());
    rig.equipment.listing = {FileListing{"FAULTS.LOG", "fault log"}, FileListing{"CONFIG.DAT", ""}};
    rig.recorder.choose = {"CONFIG.DAT"};
    REQUIRE(rig.start_target());

    const auto outcome = rig.run(OperatorDownloadOperation{});

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::completed);
    CHECK(rig.recorder.listed_names == std::vector<std::string>{"FAULTS.LOG", "CONFIG.DAT"});
    REQUIRE(rig.sink.files.size() == 1);
    CHECK(rig.sink.files.at("CONFIG.DAT") == pattern(100, 12));
}

TEST_CASE("the equipment can deny an operation, or say it does not do it", "[target]")
{
    TargetRig rig;
    rig.equipment.answer = OperationAnswer{OperationAnswer::Decision::deny, "only on the ground", 0};
    REQUIRE(rig.start_target());

    const auto denied = rig.run(InformationOperation{});

    REQUIRE(denied.has_value());
    CHECK(denied->code == OutcomeCode::denied);
    CHECK(rig.recorder.initialization_text.back() == "only on the ground");
    CHECK_FALSE(rig.node.target().busy());

    rig.equipment.answer = OperationAnswer{OperationAnswer::Decision::not_supported, {}, 0};
    const auto unsupported = rig.run(InformationOperation{});
    REQUIRE(unsupported.has_value());
    CHECK(unsupported->code == OutcomeCode::not_supported);
}

TEST_CASE("a target with nowhere to put files does not support an upload or a download", "[target]")
{
    TargetRig rig;
    TargetServices services;
    services.application = &rig.equipment;
    REQUIRE(rig.node.start(rig.target_config, services));
    const auto load = make_sample_load();
    rig.source = std::make_unique<MediaSource>(load.files);
    std::vector<LoadReference> references;

    const auto upload = rig.run(upload_of(load, references));
    const auto download = rig.run(OperatorDownloadOperation{});

    REQUIRE(upload.has_value());
    CHECK(upload->code == OutcomeCode::not_supported);
    REQUIRE(download.has_value());
    CHECK(download->code == OutcomeCode::not_supported);
}

TEST_CASE("a target that is not ready asks the data loader to wait", "[target]")
{
    TargetRig rig;
    rig.equipment.wait_requests = 2;
    REQUIRE(rig.start_target());

    const auto outcome = rig.run(InformationOperation{});

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::completed);
    CHECK(rig.equipment.requested.size() == 3);
}

TEST_CASE("an operator's abort stops an upload and the target confirms it", "[target][ADL-TOR-113]")
{
    const auto load = make_sample_load(512 * 1024);
    TargetRig rig;
    slow_down(rig);
    rig.source = std::make_unique<MediaSource>(load.files);
    REQUIRE(rig.start_target());

    class AbortAfterHeader final : public RunController
    {
    public:
        explicit AbortAfterHeader(const Recorder& recorder) : recorder_(recorder) {}
        void on_poll(DataLoader& loader, Instant now) noexcept override
        {
            if (!done_ && !recorder_.sent_names.empty())
            {
                done_ = true;
                loader.abort(now, StatusCode::aborted_by_operator);
            }
        }

    private:
        const Recorder& recorder_;
        bool done_ = false;
    } controller{rig.recorder};
    RunOptions options;
    options.controller = &controller;
    std::vector<LoadReference> references;

    const auto outcome = rig.run(upload_of(load, references), options);

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::aborted_by_operator);
    CHECK(outcome->abort_confirmed);
    CHECK(rig.equipment.ended == std::vector<StatusCode>{StatusCode::aborted_by_operator});
    CHECK(rig.equipment.installed.empty());
    CHECK(rig.equipment.abandoned.size() == 1);
    CHECK(rig.store.open_files() == 0);
    CHECK_FALSE(rig.node.target().busy());
}

TEST_CASE("the equipment can give up an operation under way", "[target][ADL-TOR-113]")
{
    const auto load = make_sample_load(512 * 1024);
    TargetRig rig;
    slow_down(rig);
    rig.source = std::make_unique<MediaSource>(load.files);
    REQUIRE(rig.start_target());
    rig.world.schedule_after(
        2s, [&rig]
        { rig.node.drive([](Target& target, Instant now) { target.abort(now, "power is about to be removed"); }); });
    std::vector<LoadReference> references;

    const auto outcome = rig.run(upload_of(load, references));

    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::aborted_by_target);
    CHECK(rig.recorder.status_texts.back() == "power is about to be removed");
    CHECK(rig.store.open_files() == 0);
    CHECK_FALSE(rig.node.target().busy());
}

TEST_CASE("one target serves one operation after another", "[target]")
{
    const auto load = make_sample_load(4 * 1024);
    TargetRig rig;
    rig.source = std::make_unique<MediaSource>(load.files);
    rig.held = std::make_unique<MediaSource>(held_files());
    rig.equipment.listing = {FileListing{"CONFIG.DAT", ""}};
    REQUIRE(rig.start_target());
    std::vector<LoadReference> references;

    const auto first = rig.run(InformationOperation{});
    const auto second = rig.run(upload_of(load, references));
    const auto third = rig.run(OperatorDownloadOperation{});

    REQUIRE((first && second && third));
    CHECK(first->code == OutcomeCode::completed);
    CHECK(second->code == OutcomeCode::completed);
    CHECK(third->code == OutcomeCode::completed);
}

TEST_CASE("an upload gets through a link that loses, repeats and reorders datagrams", "[target][ADL-TOR-114]")
{
    const auto load = make_sample_load(64 * 1024);
    for (std::uint64_t seed = 1; seed <= 5; ++seed)
    {
        INFO("seed " << seed);
        TargetRig rig(seed);
        adl::fake::LinkProfile profile;
        profile.loss_per_million = 10'000;
        profile.duplicate_per_million = 10'000;
        profile.jitter = 2ms;
        rig.network.set_profile(profile);
        rig.source = std::make_unique<MediaSource>(load.files);
        REQUIRE(rig.start_target());
        std::vector<LoadReference> references;

        const auto outcome = rig.run(upload_of(load, references));

        REQUIRE(outcome.has_value());
        CHECK(outcome->code == OutcomeCode::completed);
        check_stored(rig, load);
    }
}
