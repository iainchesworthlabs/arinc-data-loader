// SPDX-License-Identifier: GPL-3.0-or-later
// Media sets that another implementation of ARINC 665 wrote (see PROVENANCE.txt beside them):
// data that none of this project's code made, so a misreading of the standard shows here even
// when this project's writer and reader share it.

#include "adl/arinc665/media_set.hpp"
#include "adl/media_tree/media_tree.hpp"
#include "adl/samples/scenarios.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <string_view>

namespace
{

[[nodiscard]] adl::arinc665::Result<adl::arinc665::MediaSet> read_theirs(std::string_view name)
{
    const std::filesystem::path sets{ADL_OTHER_TOOL_SETS};
    const auto members = adl::media_tree::read_media_set_tree(sets / name);
    REQUIRE(members.has_value());
    return adl::arinc665::read_media_set(*members);
}

[[nodiscard]] bool has_finding(const adl::arinc665::MediaSet& set, std::string_view clause)
{
    return std::ranges::any_of(set.findings, [clause](const auto& finding) { return finding.clause == clause; });
}

} // namespace

TEST_CASE("a media set another tool made is read and verifies", "[interop]")
{
    const auto set = read_theirs("vogt-minimal");

    REQUIRE(set.has_value());
    CHECK(set->loads.size() == 1);
    CHECK(set->findings.empty());
}

TEST_CASE("another tool's set of two loads and a batch, with check values, verifies", "[interop]")
{
    const auto set = read_theirs("vogt-full");

    REQUIRE(set.has_value());
    CHECK(set->loads.size() == 2);
    CHECK(set->batches.size() == 1);
    CHECK_FALSE(has_finding(*set, "3.2.3.2"));
}

// Their FILES.LUM on each member lists only that member's own LOADS.LUM. Section 3.2.3.2 has
// them list every member's, so it is read with a finding.
TEST_CASE("another tool's two-member set is read, with a finding about its file lists", "[interop]")
{
    const auto set = read_theirs("vogt-two-member");

    REQUIRE(set.has_value());
    CHECK(set->loads.size() == 1);
    CHECK(has_finding(*set, "3.2.3.2"));
    CHECK_FALSE(has_finding(*set, "3.2.1")); // each member's own list files count as listed
}

// Another tool's reader refuses a batch that names a load the set does not have.
TEST_CASE("the batches of every sample set name only loads that are on it", "[interop]")
{
    for (const adl::samples::Scenario& scenario : adl::samples::scenarios())
    {
        INFO(scenario.name);
        const auto spec = scenario.make();
        REQUIRE(spec.has_value());
        for (const auto& batch : spec->batches)
        {
            for (const auto& target : batch.batch.targets)
            {
                for (const auto& named : target.loads)
                {
                    CHECK(std::ranges::any_of(spec->loads, [&named](const auto& placed)
                                              { return placed.load.header_file_name == named.header_file_name; }));
                }
            }
        }
    }
}
