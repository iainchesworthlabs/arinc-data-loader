// SPDX-License-Identifier: GPL-3.0-or-later
// The rules that every platform applies to a program before it starts it (libs/platform/detail/process_rules.hpp).
// They read no system state, so every case runs on every host; tests/conformance/process_test.cpp shows that each
// host holds to them.
#include "detail/process_rules.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace
{

using adl::platform::ErrorCode;
using adl::platform::ProcessSpec;
namespace detail = adl::platform::detail;

[[nodiscard]] bool accepted(std::string_view program, std::vector<std::string_view> arguments = {},
                            std::string_view directory = {})
{
    ProcessSpec spec;
    spec.program = program;
    spec.arguments = arguments;
    spec.working_directory = directory;
    return detail::check_process_spec(spec).has_value();
}

} // namespace

TEST_CASE("a path is absolute where the system says so", "[platform][process]")
{
    CHECK(detail::is_absolute_posix_path("/usr/bin/tool"));
    CHECK(detail::is_absolute_posix_path("/"));
    CHECK_FALSE(detail::is_absolute_posix_path(""));
    CHECK_FALSE(detail::is_absolute_posix_path("tool"));
    CHECK_FALSE(detail::is_absolute_posix_path("./tool"));
    CHECK_FALSE(detail::is_absolute_posix_path("C:/tool.exe"));

    CHECK(detail::is_absolute_windows_path("C:/tool.exe"));
    CHECK(detail::is_absolute_windows_path("z:/dir/tool.exe"));
    CHECK(detail::is_absolute_windows_path("//server/share/tool.exe"));
    CHECK_FALSE(detail::is_absolute_windows_path(""));
    CHECK_FALSE(detail::is_absolute_windows_path("C:tool.exe")); // relative to the drive's own directory
    CHECK_FALSE(detail::is_absolute_windows_path("C:"));
    CHECK_FALSE(detail::is_absolute_windows_path("/tool.exe")); // relative to the current drive
    CHECK_FALSE(detail::is_absolute_windows_path("tool.exe"));
    CHECK_FALSE(detail::is_absolute_windows_path("1:/tool.exe"));
}

TEST_CASE("a program, its arguments and its directory are held to the rules of the interface", "[platform][process]")
{
    CHECK(accepted("/bin/tool"));
    CHECK(accepted("/bin/tool", {"", "a b", "\xC3\xA9"}, "/work/dir"));
    CHECK(accepted("/bin/tool", {"\xEF\xBF\xBD"}));

    SECTION("the program")
    {
        CHECK_FALSE(accepted(""));
        CHECK_FALSE(accepted("C:\\tool.exe"));
        CHECK_FALSE(accepted(std::string_view("/to\0ol", 6)));
        CHECK_FALSE(accepted("/to\xFFol"));
    }
    SECTION("an argument")
    {
        CHECK_FALSE(accepted("/bin/tool", {std::string_view("a\0b", 3)}));
        CHECK_FALSE(accepted("/bin/tool", {"fine", "\xC0\xAF"}));
        CHECK_FALSE(accepted("/bin/tool", {"\xE6\x97"}));
    }
    SECTION("the working directory")
    {
        CHECK_FALSE(accepted("/bin/tool", {}, "a\\b"));
        CHECK_FALSE(accepted("/bin/tool", {}, std::string_view("a\0b", 3)));
        CHECK_FALSE(accepted("/bin/tool", {}, "/bad\xFF"));
    }

    SECTION("a four-byte start that is cut after three bytes is not U+FFFD, which also takes three")
    {
        // Found by the fuzz harness of the command line: the text "caf\xC3\xA9 <Japanese>", a 0x1F, and the start of an
        // emoji (F0 9F 98) followed by a backquote instead of the last byte. Read as U+FFFD, it was passed on as text.
        const std::string cut = "\xF0\x9F\x98`";
        CHECK_FALSE(detail::is_valid_utf8(cut));
        CHECK_FALSE(accepted("/bin/tool", {cut}));
        CHECK_FALSE(accepted("/bin/tool", {"caf\xC3\xA9 \xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E", cut}));
        CHECK(accepted("/bin/tool", {"caf\xC3\xA9 \xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E", "\xF0\x9F\x98\x80"}));
        CHECK(detail::is_valid_utf8("\xEF\xBF\xBD"));
        CHECK_FALSE(detail::is_valid_utf8("\xF0\x9F\x98"));
        CHECK_FALSE(detail::is_valid_utf8("\xF0\x9F\x98\x41"));
        CHECK_FALSE(detail::is_valid_utf8("\xF4\x8F\xBF\x41"));
    }

    ProcessSpec spec;
    spec.program = "";
    const auto refused = detail::check_process_spec(spec);
    REQUIRE_FALSE(refused.has_value());
    CHECK(refused.error().code == ErrorCode::invalid_argument);
}
