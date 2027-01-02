// SPDX-License-Identifier: GPL-3.0-or-later
// A data loader against a board with one flash slot, on the fake network: what reaches the slot, and
// what is refused before the slot is touched.

#include "slot_rig.hpp"
#include "target_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

using namespace adl::arinc615a;
using namespace adl::slot_target;
using namespace adl::test;

namespace
{

// A media set with one load whose only file is `image`.
[[nodiscard]] SampleLoad image_load(const Bytes& image, const std::vector<std::string>& hardware = {"ACME"},
                                    const std::vector<adl::arinc665::TargetHardware>& positions = {})
{
    auto spec = adl::samples::sample_load_spec();
    spec.target_hardware_ids = hardware;
    spec.target_hardware_ids_with_positions = positions;
    spec.data_files.resize(1);
    spec.data_files[0].content = image;
    spec.support_files.clear();
    SampleLoad result;
    result.load = adl::arinc665::build_load(spec).value();
    result.item.header_name = result.load.header_file_name;
    result.item.load_part_number = adl::samples::sample_load_part_number;
    const auto add = [&result](const std::string& name, const Bytes& bytes)
    { result.files.entries.push_back(MediaFiles::Entry{name, "", 1, bytes, crc16_value(bytes)}); };
    add(result.load.header_file_name, result.load.header_bytes);
    add(result.load.data_files[0].name, result.load.data_files[0].bytes);
    return result;
}

struct SlotRig : TargetRig
{
    MemoryBoard board;
    MemorySlot slot;
    SlotTargetConfig names = slot_config();
    SlotEquipment slot_equipment{board, slot, names};

    [[nodiscard]] Outcome upload(const SampleLoad& load)
    {
        source = std::make_unique<MediaSource>(load.files);
        target_config.thw_id_pos = "ACME_L";
        target_config.identity = FindAnswer{"ACME", "ACME", "L", "FLIGHT COMPUTER", "ACM"};
        loader_config.thw_id_pos = "ACME_L";
        REQUIRE(node.start(target_config, TargetServices{&slot_equipment, &slot_equipment, nullptr}));
        std::vector<LoadReference> references;
        const auto outcome = run(upload_of(load, references));
        REQUIRE(outcome.has_value());
        return *outcome;
    }

    void check_refused(const SampleLoad& load, std::string_view reason)
    {
        const Bytes before = slot.flash;
        CHECK(upload(load).code == OutcomeCode::aborted_by_target);
        CHECK(recorder.status_texts.back() == reason);
        CHECK(slot.calls.empty());
        CHECK(slot.flash == before);
        CHECK(slot.is_sound);
        CHECK(board.installed == "OLD-PART");
        CHECK_FALSE(slot_equipment.installed());
    }
};

} // namespace

TEST_CASE("an image goes into the slot and is selected", "[slot_target]")
{
    std::size_t size = 100'000;
    SECTION("of many blocks") {}
    SECTION("shorter than the start that the board is shown")
    {
        size = 700;
    }
    SECTION("as long as the start that the board is shown")
    {
        size = 1024;
    }
    const Bytes image = make_esp_image(size);
    SlotRig rig;

    CHECK(rig.upload(image_load(image)).code == OutcomeCode::completed);

    CHECK(rig.slot.flash == image);
    CHECK(rig.slot.calls == std::vector<std::string>{"begin", "finish", "select"});
    CHECK(rig.slot_equipment.installed());
    CHECK(rig.board.start_bytes_seen == std::min<std::size_t>(size, 1024));
    CHECK(rig.board.installed == adl::samples::sample_load_part_number);
}

TEST_CASE("a load is taken for this hardware and position only", "[slot_target]")
{
    const Bytes image = make_esp_image(2000);
    SlotRig rig;
    SECTION("other hardware")
    {
        rig.check_refused(image_load(image, {"OTHER"}), "the load is for other hardware");
    }
    SECTION("another position")
    {
        rig.check_refused(image_load(image, {"ACME"}, {{"ACME", {"R"}}}),
                          "the load is for another position of this hardware");
    }
    SECTION("this position")
    {
        CHECK(rig.upload(image_load(image, {"ACME"}, {{"ACME", {"R", "L"}}})).code == OutcomeCode::completed);
    }
    SECTION("positions of other hardware")
    {
        CHECK(rig.upload(image_load(image, {"ACME", "OTHER"}, {{"OTHER", {"R"}}})).code == OutcomeCode::completed);
    }
}

TEST_CASE("an image that is not for the board leaves the old one in place", "[slot_target]")
{
    SlotRig rig;
    SECTION("another chip")
    {
        rig.check_refused(image_load(make_esp_image(60'000, "flight", 18)), "the image is for another chip");
    }
    SECTION("another project, in less than the start that the board is shown")
    {
        rig.check_refused(image_load(make_esp_image(600, "radio")), "the image is of another project");
    }
    SECTION("not an image")
    {
        rig.check_refused(image_load(pattern(5000, 9)), "the file is not an ESP-IDF application image");
    }
    SECTION("too large")
    {
        rig.slot.size = 50'000;
        rig.check_refused(image_load(make_esp_image(50'001)), "the image is larger than its place in flash");
    }
    SECTION("the board's own rule on the header file")
    {
        rig.board.refuse_loads = "the load is older than the installed one";
        rig.check_refused(image_load(make_esp_image(2000)), "the load is older than the installed one");
    }
    SECTION("a load of several files")
    {
        rig.check_refused(make_sample_load(), "a load for this board is one data file and no support file");
    }
}

TEST_CASE("a slot that fails gives its reason, and nothing is left that can start", "[slot_target]")
{
    SlotRig rig;
    std::string reason = "the image has no signature that this board trusts";
    SECTION("at the end")
    {
        rig.slot.fail_finish = reason;
    }
    SECTION("while it writes")
    {
        rig.slot.fail_write = reason;
    }
    SECTION("when it starts")
    {
        rig.slot.fail_begin = reason;
    }
    SECTION("when the image is to be selected")
    {
        rig.slot.fail_select = true;
        reason = "installation failed";
    }

    CHECK(rig.upload(image_load(make_esp_image(60'000))).code == OutcomeCode::aborted_by_target);

    CHECK(rig.recorder.status_texts.back() == reason);
    CHECK(rig.slot.calls.back() == "discard");
    CHECK_FALSE(rig.slot.is_sound);
    CHECK(rig.slot.selects_loader);
    CHECK(rig.board.installed.empty());
}

TEST_CASE("a board that is armed takes no load, and still says what it holds", "[slot_target]")
{
    SlotRig rig;
    rig.board.armed = [] { return true; };
    const auto load = image_load(make_esp_image(2000));
    CHECK(rig.upload(load).code != OutcomeCode::completed);
    CHECK(rig.slot.calls.empty());

    const auto outcome = rig.run(InformationOperation{});
    REQUIRE(outcome.has_value());
    CHECK(outcome->code == OutcomeCode::completed);
}

TEST_CASE("nothing is written once the board is armed", "[slot_target]")
{
    SlotRig rig;
    bool armed = false;
    rig.board.armed = [&armed] { return armed; };
    rig.slot.on_write = [&] { armed = rig.slot.flash.size() >= 50'000; };

    CHECK(rig.upload(image_load(make_esp_image(100'000))).code == OutcomeCode::aborted_by_target);

    CHECK(rig.recorder.status_texts.back() == "the board is armed");
    CHECK(rig.slot.flash.size() >= 50'000);
    CHECK(rig.slot.flash.size() < 52'000); // the write that was under way, and no other
    CHECK(rig.slot.calls == std::vector<std::string>{"begin", "discard"});
}

TEST_CASE("a load after one that was given up starts over", "[slot_target]")
{
    const Bytes image = make_esp_image(60'000);
    SlotRig rig;
    adl::fake::LinkProfile profile;
    profile.latency = std::chrono::milliseconds(5);
    rig.network.set_profile(profile);
    // The first load is given up half way.
    rig.world.schedule_after(
        std::chrono::milliseconds(400),
        [&rig] { rig.node.drive([](Target& target, Instant now) { target.abort(now, "the board is armed"); }); });
    CHECK(rig.upload(image_load(image)).code == OutcomeCode::aborted_by_target);
    REQUIRE(rig.slot.calls == std::vector<std::string>{"begin", "discard"});
    CHECK_FALSE(rig.slot.is_sound);

    CHECK(rig.upload(image_load(image)).code == OutcomeCode::completed);
    CHECK(rig.slot.flash == image);
    CHECK(rig.slot.is_sound);
}
