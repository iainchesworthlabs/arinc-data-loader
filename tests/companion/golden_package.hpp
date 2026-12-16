// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The two golden companions as folders: the files that tests/golden/make_golden_companion.py wrote (the manifest,
// the envelope and every file the manifest lists), ready to be put in a file system.

#include "golden_companion.hpp"
#include "support.hpp"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace adl::test
{

struct Package
{
    std::string system;
    std::string manifest;
    std::string signature;
    // path in the folder -> bytes, the files that the manifest lists.
    std::vector<std::pair<std::string, std::string>> files;
};

// The bytes of bin/adl_lab in the full package: the pattern that the writer lists the hash of.
[[nodiscard]] inline std::string golden_pattern(std::size_t size)
{
    std::string bytes(size, '\0');
    for (std::size_t i = 0; i < size; ++i)
    {
        bytes[i] = static_cast<char>((i * 7 + 3) % 251);
    }
    return bytes;
}

inline constexpr std::size_t golden_big_size = 600'000;

[[nodiscard]] inline Package minimal_package()
{
    return {"linux-x64",
            hex_text(golden::companion_minimal_manifest_hex),
            hex_text(golden::companion_minimal_signature_hex),
            {{"bin/adl_rig", hex_text(golden::companion_minimal_file_bin_adl_rig_hex)},
             {"README.txt", hex_text(golden::companion_minimal_file_readme_txt_hex)}}};
}

[[nodiscard]] inline Package full_package()
{
    return {"windows-x64",
            hex_text(golden::companion_full_manifest_hex),
            hex_text(golden::companion_full_signature_hex),
            {{"bin/adl_rig", hex_text(golden::companion_full_file_bin_adl_rig_hex)},
             {"bin/adl_records", hex_text(golden::companion_full_file_bin_adl_records_hex)},
             {"bin/adl_lab", golden_pattern(golden_big_size)},
             {"doc/guide.html", hex_text(golden::companion_full_file_doc_guide_html_hex)},
             {"doc/img/logo.txt", hex_text(golden::companion_full_file_doc_img_logo_txt_hex)},
             {"empty.txt", hex_text(golden::companion_full_file_empty_txt_hex)}}};
}

} // namespace adl::test
