// SPDX-License-Identifier: GPL-3.0-or-later
// The loader program of a board with one flash slot against adl_load, over real UDP sockets on
// 127.0.0.1, each on a thread of its own. The flash is in memory.

#include "../slot_target/slot_rig.hpp"
#include "adl/load/run.hpp"
#include "adl/media_tree/media_tree.hpp"
#include "adl/platform/host.hpp"
#include "temp_dir.hpp"
#include "utf8_path.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <atomic>
#include <chrono>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace adl::slot_target;
using namespace adl::test;
using namespace std::chrono_literals;

namespace
{

[[nodiscard]] std::string write_set(const TempDir& directory, const std::string& name, const Bytes& image)
{
    auto load = adl::samples::sample_load_spec();
    load.target_hardware_ids_with_positions.clear();
    load.data_files.resize(1);
    load.data_files[0].content = image;
    load.support_files.clear();
    adl::arinc665::PlacedLoad placed;
    auto spec = adl::samples::sample_media_set_spec().value();
    spec.batches.clear();
    spec.number_of_members = 1;
    spec.other_files.clear();
    spec.loads.resize(1);
    placed.load = adl::arinc665::build_load(load).value();
    placed.data_placements.resize(1);
    spec.loads[0] = placed;
    const auto members = adl::arinc665::build_media_set(spec);
    REQUIRE(members.has_value());
    const auto path = directory.path() / name;
    REQUIRE(adl::media_tree::write_media_set_tree(path, *members).has_value());
    return utf8(path);
}

[[nodiscard]] int upload(const std::string& set, std::string& output)
{
    auto host = adl::platform::make_host();
    REQUIRE(host.has_value());
    const std::vector<std::string_view> arguments{
        "upload", "--media-set",   set,     "--all-loads",    "--target", "127.0.0.1", "--position",
        "ACME_L", "--target-port", "30989", "--control-port", "30913"};
    std::ostringstream out;
    std::ostringstream err;
    const int code = adl::load::run(**host, arguments, out, err);
    output = out.str() + err.str();
    return code;
}

} // namespace

TEST_CASE("a board's loader refuses a wrong image, keeps the old one, and then takes the right one",
          "[slot_target][system]")
{
    const TempDir directory;
    const Bytes image = make_esp_image(150'000);
    const std::string wrong = write_set(directory, "wrong", make_esp_image(150'000, "radio"));
    const std::string right = write_set(directory, "right", image);

    MemoryBoard board;
    std::atomic<bool> armed = false;
    board.armed = [&armed] { return armed.load(); };
    MemorySlot slot;
    const Bytes old = slot.flash;
    LoaderProgramConfig config;
    config.loader.target = slot_config();
    config.loader.idle_limit = 60s;
    config.loader.linger = 500ms;
    config.loader.local_address = adl::platform::Ipv4Address::loopback();
    config.loader.control_port = 30989;
    config.loader.find_port = 0;
    config.refusal_clear_time = 20ms;
    auto host = adl::platform::make_host();
    REQUIRE(host.has_value());
    std::thread program([&] { run_loader_program(**host, board, slot, config); });
    std::this_thread::sleep_for(300ms);

    std::string output;
    const int refused = upload(wrong, output);
    CHECK(refused != 0);
    CHECK(output.find("the image is of another project") != std::string::npos);
    const int loaded = upload(right, output);
    program.join();

    INFO(output);
    CHECK(loaded == 0);
    CHECK(slot.calls == std::vector<std::string>{"begin", "finish", "select"});
    CHECK(slot.replaced == old); // the wrong image did not touch it
    CHECK(slot.flash == image);
    CHECK_FALSE(slot.selects_loader);
    CHECK(board.installed == adl::samples::sample_load_part_number);
    CHECK(board.networks_on == 0);
}

TEST_CASE("arming the board in a load stops the load, and then the network", "[slot_target][system]")
{
    using Clock = std::chrono::steady_clock;
    const TempDir directory;
    const std::string set = write_set(directory, "set", make_esp_image(150'000));

    MemoryBoard board;
    std::atomic<bool> armed = false;
    board.armed = [&armed] { return armed.load(); };
    MemorySlot slot;
    std::size_t written = 0;
    Clock::time_point armed_at;
    Clock::time_point off_at;
    slot.on_write = [&]
    {
        if (slot.flash.size() >= 50'000 && !armed)
        {
            written = slot.flash.size();
            armed_at = Clock::now();
            armed = true;
        }
    };
    board.on_network_off = [&]
    {
        off_at = Clock::now();
        slot.is_sound = true; // ends the program, which would show a fault from here on
    };
    LoaderProgramConfig config;
    config.loader.target = slot_config();
    config.loader.local_address = adl::platform::Ipv4Address::loopback();
    config.loader.control_port = 30989;
    config.loader.find_port = 0;
    config.refusal_clear_time = 20ms;
    // Zero is for a radio: the data loader is then left with no answer.
    const bool tell = GENERATE(true, false);
    config.loader.refusal_linger = tell ? 10s : 0s;
    auto host = adl::platform::make_host();
    REQUIRE(host.has_value());
    std::thread program([&] { run_loader_program(**host, board, slot, config); });
    std::this_thread::sleep_for(300ms);

    std::string output;
    const int code = upload(set, output);
    program.join();

    INFO(output);
    CHECK(code != 0);
    CHECK((output.find("the board is armed") != std::string::npos) == tell);
    CHECK(written >= 50'000);
    CHECK(slot.flash.size() == written);
    // With an answer from the data loader the time is not used up.
    CHECK(off_at - armed_at < (tell ? 10s : 1s));
}
