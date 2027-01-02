// SPDX-License-Identifier: GPL-3.0-or-later
// What the loader program does with no data loader there: every start-up case, on a clock that only
// moves when it is waited on. tests/loopback/slot_loader_test.cpp has the ones with a data loader.

#include "fake_host.hpp"
#include "slot_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <vector>

using namespace adl::slot_target;
using namespace adl::test;
using namespace std::chrono_literals;

namespace
{

struct ProgramRig
{
    adl::fake::FakeWorld world{1};
    adl::fake::FakeNetwork network{world};
    adl::fake::FakeHost host{world, network, adl::platform::Ipv4Address{{10, 0, 0, 2}}};
    MemoryBoard board;
    MemorySlot slot;
    LoaderProgramConfig config;

    ProgramRig()
    {
        config.loader.target = slot_config();
        config.loader.idle_limit = 10min;
    }

    // How long it took until the board was to restart.
    [[nodiscard]] adl::platform::Duration run()
    {
        const auto start = world.now();
        run_loader_program(host, board, slot, config);
        CHECK(board.networks_on == 0);
        CHECK(slot.is_sound);
        CHECK_FALSE(slot.selects_loader);
        CHECK(board.states.back() == LoaderState::restarting);
        return world.now() - start;
    }

    // `change` happens after this long.
    template <typename Change>
    void after(adl::platform::Duration delay, Change change)
    {
        world.schedule(world.now() + delay, change);
    }
};

} // namespace

TEST_CASE("an armed board with a sound image restarts with no network", "[slot_target]")
{
    ProgramRig rig;
    rig.board.armed = [] { return true; };
    SECTION("the restart was told to start the loader") {}
    SECTION("the restart was not")
    {
        rig.slot.selects_loader = false;
    }
    CHECK(rig.run() < 1s);
    CHECK(rig.board.network_starts == 0);
}

TEST_CASE("an armed board with no sound image keeps the network off and looks again", "[slot_target]")
{
    ProgramRig rig;
    rig.board.armed = [] { return true; };
    rig.slot.is_sound = false;
    rig.after(5500ms, [&rig] { rig.slot.is_sound = true; }); // it was one bad read of the flash

    const auto took = rig.run();

    CHECK(took >= 5500ms);
    CHECK(took < 7s);
    CHECK(rig.board.network_starts == 0);
    CHECK(rig.board.states.front() == LoaderState::fault);
}

TEST_CASE("a board that is told to load waits its time and goes back to a sound image", "[slot_target]")
{
    ProgramRig rig;
    const auto took = rig.run();
    CHECK(took >= 10min);
    CHECK(took < 10min + 5s);
    CHECK(rig.board.network_starts == 1);
    CHECK(rig.board.states == std::vector{LoaderState::serving, LoaderState::checking, LoaderState::restarting});
}

TEST_CASE("a board that is told to load and has no sound image goes on waiting", "[slot_target]")
{
    ProgramRig rig;
    rig.slot.is_sound = false;
    rig.after(3h,
              [&rig]
              {
                  rig.slot.is_sound = true;
                  rig.board.armed = [] { return true; };
              });
    CHECK(rig.run() >= 3h);
    CHECK(rig.board.network_starts == 1);
}

TEST_CASE("a loader that nobody selected restarts into a sound image", "[slot_target]")
{
    ProgramRig rig;
    rig.slot.selects_loader = false;
    CHECK(rig.run() <= 2s);
    CHECK(rig.board.network_starts == 0);
}

TEST_CASE("arming the board while it waits stops the network", "[slot_target]")
{
    ProgramRig rig;
    bool armed = false;
    rig.board.armed = [&armed] { return armed; };
    rig.after(30s, [&armed] { armed = true; });
    const auto took = rig.run();
    CHECK(took >= 30s);
    CHECK(took < 30s + 50ms); // refusal_linger is for a load that runs
}

TEST_CASE("a switch that bounces is on until it has been off for a second", "[slot_target]")
{
    ProgramRig rig;
    rig.slot.is_sound = false;
    int looks = 0;
    rig.board.armed = [&looks] { return ++looks % 50 == 0; }; // on once in each half second
    rig.after(20s, [&rig] { rig.slot.is_sound = true; });
    CHECK(rig.run() >= 20s);
    CHECK(rig.board.network_starts == 0);
}

TEST_CASE("a network that does not start is tried again, within the same time limit", "[slot_target]")
{
    ProgramRig rig;
    rig.config.loader.idle_limit = 1min;
    rig.board.network_works = false;
    SECTION("and never does")
    {
        const auto took = rig.run();
        CHECK(took >= 1min);
        CHECK(took < 1min + 5s);
        CHECK(rig.board.network_starts > 10);
    }
    SECTION("and then does")
    {
        rig.after(10s, [&rig] { rig.board.network_works = true; });
        CHECK(rig.run() < 1min + 5s);
        CHECK(rig.board.states == std::vector{LoaderState::no_network, LoaderState::serving, LoaderState::checking,
                                              LoaderState::restarting});
    }
}

TEST_CASE("a target that the protocol does not allow is refused", "[slot_target]")
{
    ProgramRig rig;
    const auto error = [&rig] { return run_slot_loader(rig.host, rig.board, rig.slot, rig.config.loader).error(); };
    SECTION("no serial number")
    {
        rig.config.loader.target.serial_number = {};
        CHECK(error() == SlotLoaderError::configuration);
    }
    SECTION("a hardware ID that is too long")
    {
        rig.config.loader.target.hardware_id = "A-NAME-OF-A-BOARD-THAT-IS-TOO-LONG";
        CHECK(error() == SlotLoaderError::configuration);
    }
    SECTION("a block size of zero")
    {
        rig.config.loader.block_size = 0;
        CHECK(error() == SlotLoaderError::configuration);
    }
}
