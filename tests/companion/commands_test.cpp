// SPDX-License-Identifier: GPL-3.0-or-later
// The command lines of the three roles (adl/companion/commands.hpp, docs/plan/companion-seam.md, section 6): fixed
// lists of arguments built from full paths and one id, and refused when the caller gives anything else.

#include "adl/companion/commands.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

using namespace adl::companion;
using Args = std::vector<std::string>;

TEST_CASE("command: what a full path is", "[companion][commands][unit]")
{
    CHECK(is_full_path("/home/user/a.json"));
    CHECK(is_full_path("/a"));
    CHECK(is_full_path("C:/Users/a b/\xC3\xA9.json"));
    CHECK(is_full_path("z:/x"));
    CHECK(is_full_path("//server/share/x"));
    CHECK_FALSE(is_full_path(""));
    CHECK_FALSE(is_full_path("/"));
    CHECK_FALSE(is_full_path("a.json"));
    CHECK_FALSE(is_full_path("./a.json"));
    CHECK_FALSE(is_full_path("-rf"));
    CHECK_FALSE(is_full_path("--out"));
    CHECK_FALSE(is_full_path("C:"));
    CHECK_FALSE(is_full_path("C:/"));
    CHECK_FALSE(is_full_path("C:a"));
    CHECK_FALSE(is_full_path("C:\\a"));
    CHECK_FALSE(is_full_path("/a\\b"));
    CHECK_FALSE(is_full_path("/a\nb"));
    CHECK_FALSE(is_full_path(std::string("/a\0b", 4)));
}

TEST_CASE("command: keep_record", "[companion][commands][unit]")
{
    KeepRecord keep;
    keep.records = {"/t/r1.json"};
    keep.archive = "/archive";
    SECTION("the least")
    {
        CHECK(keep_arguments(keep) == Args{"keep", "/t/r1.json", "--archive", "/archive", "--json"});
    }
    SECTION("several records, a key and a text")
    {
        keep.records = {"/t/r1.json", "C:/t/r 2.json"};
        keep.key_file = "/k/site.adlkey";
        keep.signed_by = "Test bench 4 \xE2\x80\x93 -x";
        CHECK(keep_arguments(keep) == Args{"keep", "/t/r1.json", "C:/t/r 2.json", "--archive", "/archive", "--key",
                                           "/k/site.adlkey", "--signed-by", "Test bench 4 \xE2\x80\x93 -x", "--json"});
    }
    SECTION("what is refused")
    {
        KeepRecord bad = keep;
        bad.records.clear();
        CHECK_FALSE(keep_arguments(bad));
        bad = keep;
        bad.records.assign(max_records + 1, "/t/r.json");
        CHECK_FALSE(keep_arguments(bad));
        bad.records.assign(max_records, "/t/r.json");
        CHECK(keep_arguments(bad));
        bad = keep;
        bad.records = {"r1.json"};
        CHECK_FALSE(keep_arguments(bad));
        bad = keep;
        bad.records = {"--archive"};
        CHECK_FALSE(keep_arguments(bad));
        bad = keep;
        bad.archive = "archive";
        CHECK_FALSE(keep_arguments(bad));
        bad = keep;
        bad.key_file = "site.adlkey";
        CHECK_FALSE(keep_arguments(bad));
        bad = keep;
        bad.signed_by = std::string(max_signed_by + 1, 'a');
        CHECK_FALSE(keep_arguments(bad));
        bad.signed_by = std::string(max_signed_by, 'a');
        CHECK(keep_arguments(bad));
        bad.signed_by = "two\nlines";
        CHECK_FALSE(keep_arguments(bad));
    }
}

TEST_CASE("command: audit_record", "[companion][commands][unit]")
{
    AuditRecord audit;
    audit.baseline = "/b/site.adlbase";
    audit.target_id = "unit-1";
    audit.records_folder = "/tmp/records";
    audit.out_folder = "/out";
    CHECK(audit_arguments(audit) == Args{"audit", "/b/site.adlbase", "--target", "unit-1", "--from-records",
                                         "/tmp/records", "--out", "/out", "--json"});
    for (const char* id : {"", "Unit", "unit_1", "-x", "a b", "unit.1", "\xC3\xA9"})
    {
        AuditRecord bad = audit;
        bad.target_id = id;
        INFO(id);
        CHECK_FALSE(audit_arguments(bad));
    }
    AuditRecord bad = audit;
    bad.target_id = std::string(64, 'a');
    CHECK_FALSE(audit_arguments(bad));
    bad.target_id = std::string(63, 'a');
    CHECK(audit_arguments(bad));
    for (std::string AuditRecord::* field :
         {&AuditRecord::baseline, &AuditRecord::records_folder, &AuditRecord::out_folder})
    {
        bad = audit;
        bad.*field = "relative";
        CHECK_FALSE(audit_arguments(bad));
        bad.*field = "";
        CHECK_FALSE(audit_arguments(bad));
    }
}

TEST_CASE("command: run_plan", "[companion][commands][unit]")
{
    RunPlan plan;
    plan.plan = "/p/rig.adlplan";
    plan.out_folder = "/out";
    CHECK(check_plan_arguments(plan) == Args{"check", "/p/rig.adlplan"});
    CHECK(run_plan_arguments(plan) == Args{"run", "/p/rig.adlplan", "--out", "/out", "--json"});
    plan.loader = "C:/Program Files/ADL/adl_load.exe";
    CHECK(run_plan_arguments(plan) ==
          Args{"run", "/p/rig.adlplan", "--out", "/out", "--json", "--loader", "C:/Program Files/ADL/adl_load.exe"});
    RunPlan bad = plan;
    bad.plan = "rig.adlplan";
    CHECK_FALSE(check_plan_arguments(bad));
    CHECK_FALSE(run_plan_arguments(bad));
    bad = plan;
    bad.out_folder = "";
    CHECK_FALSE(run_plan_arguments(bad));
    CHECK(check_plan_arguments(bad));
    bad = plan;
    bad.loader = "adl_load";
    CHECK_FALSE(run_plan_arguments(bad));
}

TEST_CASE("command: --version", "[companion][commands][unit]")
{
    CHECK(version_arguments() == Args{"--version"});
}
