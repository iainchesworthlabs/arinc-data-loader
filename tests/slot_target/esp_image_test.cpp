// SPDX-License-Identifier: GPL-3.0-or-later
// The start of an ESP-IDF image, and the reasons to refuse one.

#include "slot_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <string>

using namespace adl::slot_target;
using namespace adl::test;

namespace
{

constexpr EspImageRules rules{9, 1, "flight", 2};

} // namespace

TEST_CASE("the start of an ESP-IDF image says what it is for", "[slot_target]")
{
    const Bytes image = make_esp_image(1024);

    const auto start = read_esp_image_start(image);

    REQUIRE(start.has_value());
    CHECK(start->chip_id == 9);
    CHECK(start->min_chip_revision == 0);
    CHECK(start->max_chip_revision == 99);
    CHECK(start->secure_version == 3);
    CHECK(start->version == "1.2.3");
    CHECK(start->project_name == "flight");
    REQUIRE(start->custom.size() == 1024 - 288);
    CHECK(start->custom.front() == std::byte{'b'});
    CHECK_FALSE(refuse_esp_image(image, rules).has_value());
}

TEST_CASE("a text of an ESP-IDF image that fills its field has no end mark", "[slot_target]")
{
    const std::string name(32, 'n');
    const Bytes image = make_esp_image(1024, name);
    const auto start = read_esp_image_start(image);
    REQUIRE(start.has_value());
    CHECK(start->project_name == name);
}

TEST_CASE("the project's own description ends with the first segment", "[slot_target]")
{
    Bytes image = make_esp_image(1024);
    put(image, 28, 256 + 10, 4);
    const auto start = read_esp_image_start(image);
    REQUIRE(start.has_value());
    CHECK(start->custom.size() == 10);
}

TEST_CASE("what is not the start of an ESP-IDF image is not read", "[slot_target]")
{
    Bytes image = make_esp_image(1024);
    CHECK(read_esp_image_start({}).error() == EspImageError::too_short);
    CHECK(read_esp_image_start(std::span{image}.first(287)).error() == EspImageError::too_short);
    CHECK(read_esp_image_start(std::span{image}.first(288)).has_value());

    SECTION("another magic number")
    {
        put(image, 0, 0x7F, 1);
        CHECK(read_esp_image_start(image).error() == EspImageError::not_an_image);
    }
    SECTION("no description")
    {
        put(image, 32, 0, 4);
        CHECK(read_esp_image_start(image).error() == EspImageError::no_description);
    }
    SECTION("a first segment that is too small for a description")
    {
        put(image, 28, 255, 4);
        CHECK(read_esp_image_start(image).error() == EspImageError::no_description);
    }
    CHECK(refuse_esp_image(image, rules) == "the file is not an ESP-IDF application image");
}

TEST_CASE("an ESP-IDF image is refused for the first rule it breaks", "[slot_target]")
{
    const Bytes image = make_esp_image(1024);
    CHECK(refuse_esp_image(image, {18, 1, "flight", 2}) == "the image is for another chip");
    CHECK(refuse_esp_image(image, {9, 100, "flight", 2}) == "the image is for other revisions of this chip");
    CHECK(refuse_esp_image(image, {9, 1, "radio", 2}) == "the image is of another project");
    CHECK(refuse_esp_image(image, {9, 1, "flight", 4}) == "the image is older than this board accepts");
    CHECK_FALSE(refuse_esp_image(image, {9, 99, "", 3}).has_value());
}
