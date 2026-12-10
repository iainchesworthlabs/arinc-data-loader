// SPDX-License-Identifier: GPL-3.0-or-later
// adl_load against adl_target: both programs' run functions on the real host, over real UDP
// sockets on 127.0.0.1, each on a thread of its own. A media set written to a real disk is
// uploaded, the target is asked what it holds, and a file is downloaded back. The ports are high
// ones, as in the other tests here, so that an unprivileged account can run it. FIND is not here
// (see loopback_test.cpp); the engine tests cover it.

#include "adl/arinc665/load.hpp"
#include "adl/load/run.hpp"
#include "adl/media_tree/media_tree.hpp"
#include "adl/platform/host.hpp"
#include "adl/samples/scenarios.hpp"
#include "adl/target_cli/command.hpp"
#include "temp_dir.hpp"
#include "utf8_path.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace
{

constexpr std::string_view target_port = "30979";
constexpr std::string_view loader_port = "30903";

// adl_target on a thread, until it has served `operations` of them.
class TargetProgram
{
public:
    TargetProgram(const std::string& directory, const std::string& operations)
        : thread_(
              [this, directory, operations]
              {
                  const std::vector<std::string_view> arguments{"--directory",  directory,   "--bind",      "127.0.0.1",
                                                                "--port",       target_port, "--find-port", "0",
                                                                "--operations", operations,  "--seconds",   "120"};
                  exit_code_ = adl::target_cli::run_command(arguments, out_, err_);
              })
    {
    }
    TargetProgram(const TargetProgram&) = delete;
    TargetProgram& operator=(const TargetProgram&) = delete;
    ~TargetProgram()
    {
        if (thread_.joinable())
        {
            thread_.join();
        }
    }

    // Waits for the program to end by itself; its streams are safe to read afterwards.
    int wait()
    {
        thread_.join();
        return exit_code_;
    }
    [[nodiscard]] std::string output() const
    {
        return out_.str() + err_.str();
    }

private:
    std::ostringstream out_;
    std::ostringstream err_;
    int exit_code_ = -1;
    std::thread thread_;
};

[[nodiscard]] int load(std::vector<std::string_view> arguments, std::string& output)
{
    auto host = adl::platform::make_host();
    REQUIRE(host.has_value());
    for (const std::string_view common :
         {std::string_view{"--target"}, std::string_view{"127.0.0.1"}, std::string_view{"--position"},
          std::string_view{"HNPFMS_L"}, std::string_view{"--target-port"}, target_port,
          std::string_view{"--control-port"}, loader_port})
    {
        arguments.push_back(common);
    }
    std::ostringstream out;
    std::ostringstream err;
    const int exit_code = adl::load::run(**host, arguments, out, err);
    output = out.str() + err.str();
    return exit_code;
}

[[nodiscard]] std::string contents(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    REQUIRE(in.is_open());
    return {std::istreambuf_iterator<char>{in}, std::istreambuf_iterator<char>{}};
}

} // namespace

TEST_CASE("adl_load uploads to adl_target, reads it back and downloads from it", "[target][system]")
{
    const adl::test::TempDir directory;
    const std::filesystem::path set = directory.path() / "set";
    const auto spec = adl::samples::sample_media_set_spec();
    REQUIRE(spec.has_value());
    const auto members = adl::arinc665::build_media_set(*spec);
    REQUIRE(members.has_value());
    REQUIRE(adl::media_tree::write_media_set_tree(set, *members).has_value());
    const std::string set_text = adl::test::utf8(set);
    const std::string flash = adl::test::utf8(directory.path() / "flash");
    const std::string into = adl::test::utf8(directory.path() / "downloads");

    TargetProgram target(flash, "3");
    std::string output;

    const int uploaded = load({"upload", "--media-set", set_text, "--all-loads"}, output);
    INFO(output);
    REQUIRE(uploaded == 0);

    const int information = load({"information"}, output);
    INFO(output);
    REQUIRE(information == 0);
    CHECK(output.find(adl::samples::sample_load_part_number) != std::string::npos);

    const int downloaded = load({"download", "--into", into, "--pick-all"}, output);
    INFO(output);
    REQUIRE(downloaded == 0);

    CHECK(target.wait() == adl::target_cli::exit_stopped);
    INFO(target.output());
    const std::filesystem::path installed =
        directory.path() / "flash" / "installed" / std::string{adl::samples::sample_load_part_number};
    const adl::arinc665::Load& sample = spec->loads[0].load;
    CHECK(contents(installed / sample.header_file_name).size() == sample.header_bytes.size());
    for (const auto& file : sample.data_files)
    {
        INFO(file.name);
        const std::string stored = contents(installed / file.name);
        REQUIRE(stored.size() == file.bytes.size());
        CHECK(std::equal(file.bytes.begin(), file.bytes.end(), stored.begin(), [](std::byte a, char b)
                         { return std::to_integer<unsigned char>(a) == static_cast<unsigned char>(b); }));
    }
    CHECK(contents(directory.path() / "downloads" / "DNLD_DATA_HNPFMS_L_1" / "TARGET.LOG") ==
          contents(directory.path() / "flash" / "files" / "TARGET.LOG"));
}

// ARINC 665-3 Appendix F's ARINC 615 layout: two disks, each with a LOAD.BIN. The target has to
// keep both, and the loader has to give it the one it asks for by its CRC.
TEST_CASE("adl_target keeps both of a load's files that have one name", "[target][system]")
{
    const adl::test::TempDir directory;
    const std::filesystem::path set = directory.path() / "set";
    const auto spec = adl::samples::arinc615_media_set_spec();
    REQUIRE(spec.has_value());
    const auto members = adl::arinc665::build_media_set(*spec);
    REQUIRE(members.has_value());
    REQUIRE(adl::media_tree::write_media_set_tree(set, *members).has_value());
    const std::string set_text = adl::test::utf8(set);
    const std::string flash = adl::test::utf8(directory.path() / "flash");

    TargetProgram target(flash, "1");
    std::string output;

    const int uploaded = load({"upload", "--media-set", set_text, "--all-loads"}, output);

    INFO(output);
    REQUIRE(uploaded == 0);
    CHECK(target.wait() == adl::target_cli::exit_stopped);
    const adl::arinc665::Load& sample = spec->loads[0].load;
    const std::filesystem::path installed =
        directory.path() / "flash" / "installed" / std::string{sample.header.load_part_number.view()};
    REQUIRE(sample.data_files.size() == 2);
    REQUIRE(sample.data_files[0].name == sample.data_files[1].name);
    const std::string first = contents(installed / sample.data_files[0].name);
    const std::string second = contents(installed / (sample.data_files[1].name + ".2"));
    const auto same = [](const std::vector<std::byte>& bytes, const std::string& text)
    {
        return bytes.size() == text.size() &&
               std::equal(bytes.begin(), bytes.end(), text.begin(), [](std::byte a, char b)
                          { return std::to_integer<unsigned char>(a) == static_cast<unsigned char>(b); });
    };
    CHECK(same(sample.data_files[0].bytes, first));
    CHECK(same(sample.data_files[1].bytes, second));
}
