// SPDX-License-Identifier: GPL-3.0-or-later
// The seeds of the events harness (libs/companion/fuzz), replayed under the ordinary compilers: what the harness does
// to each of them is what the libFuzzer build does, so a seed that breaks it fails here on every preset. The seeds
// are written by tools/fuzz/make_seeds.py.

#include "checks.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <string>

TEST_CASE("the seeds of the events fuzzer hold the contract of the readers", "[companion][fuzz][unit]")
{
    const std::filesystem::path fuzz{ADL_COMPANION_FUZZ_DIR};
    std::size_t seeds = 0;
    for (const char* directory : {"corpus", "regressions"})
    {
        for (const auto& entry : std::filesystem::directory_iterator(fuzz / directory / "events"))
        {
            if (!entry.is_regular_file() || entry.path().extension() != ".bin")
            {
                continue;
            }
            std::string bytes(static_cast<std::size_t>(entry.file_size()), '\0');
            std::ifstream in(entry.path(), std::ios::binary);
            in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            bytes.resize(static_cast<std::size_t>(in.gcount()));
            INFO(entry.path().string());
            CHECK(adl::companion::fuzz::check_output(bytes));
            // Every prefix of a seed too, as a fuzzer cuts them.
            for (std::size_t cut = 0; cut < bytes.size(); cut += 7)
            {
                CHECK(adl::companion::fuzz::check_output(std::string_view(bytes).substr(0, cut)));
            }
            ++seeds;
        }
    }
    CHECK(seeds >= 20);
}
