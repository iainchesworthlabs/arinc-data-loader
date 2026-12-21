// SPDX-License-Identifier: GPL-3.0-or-later
#include "detail/command_line.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace
{

using namespace adl::platform::detail;

// What has to hold whatever the input is: text that comes out of the conversions is UTF-8, so going to UTF-16
// and back leaves it as it is. A failure is a crash, which is how a harness reports.
void require_round_trip(const std::string& utf8)
{
    if (utf16_to_utf8(utf8_to_utf16(utf8)) != utf8)
    {
        std::abort();
    }
}

// What the command line made for a program must give back: the arguments that CreateProcess is handed are the ones
// the program's run-time splits out of them. The input is cut at its 0x1F bytes into arguments (the ones that are
// text, as the interface requires: UTF-8 without a NUL), each of which has to come back as it was.
void require_command_line_round_trip(const std::uint8_t* data, std::size_t size)
{
    std::vector<std::string> arguments;
    std::string current;
    const auto finish = [&]
    {
        if (is_valid_utf8(current) && current.find('\0') == std::string::npos)
        {
            arguments.push_back(current);
        }
        current.clear();
    };
    for (std::size_t i = 0; i < size; ++i)
    {
        if (data[i] == 0x1F)
        {
            finish();
        }
        else
        {
            current += static_cast<char>(data[i]);
        }
    }
    finish();

    const std::vector<std::string_view> views(arguments.begin(), arguments.end());
    std::u16string line;
    if (!emit_command_line("C:/a dir/tool.exe", views, [&line](char16_t unit) { line += unit; }))
    {
        std::abort();
    }
    std::vector<std::string> expected = {"C:\\a dir\\tool.exe"};
    expected.insert(expected.end(), arguments.begin(), arguments.end());
    if (arguments_from_command_line(line) != expected)
    {
        std::abort();
    }
}

} // namespace

// A command line, taken from the bytes as UTF-16 (two bytes a unit, low byte first, an odd last byte dropped),
// split and converted; the same bytes as UTF-8 text, converted to UTF-16 and back; and the same bytes as the
// arguments of a program, made into a command line and split again.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    std::u16string line;
    for (std::size_t i = 0; i + 1 < size; i += 2)
    {
        line += static_cast<char16_t>(data[i] | (data[i + 1] << 8));
    }
    for (const std::string& argument : arguments_from_command_line(line))
    {
        require_round_trip(argument);
    }

    const std::string text = size == 0 ? std::string{} : std::string{reinterpret_cast<const char*>(data), size};
    require_round_trip(utf16_to_utf8(utf8_to_utf16(text)));
    require_command_line_round_trip(data, size);
    return 0;
}
