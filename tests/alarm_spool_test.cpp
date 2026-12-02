#include "alarm_spool.h"
#include "temp_dir.h"

#include <doctest/doctest.h>

#include <fstream>
#include <iterator>
#include <string>

namespace fs = std::filesystem;
using namespace model::table;

namespace {
std::string read(const fs::path& file) {
    std::ifstream in(file);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
} // namespace

TEST_CASE("alarm spool stems are stable and differ per data folder") {
    CHECK(alarm_spool_stem("/home/a/.local/share/zerogm") == alarm_spool_stem("/home/a/.local/share/zerogm/"));
    CHECK(alarm_spool_stem("/home/a/.local/share/zerogm") != alarm_spool_stem("/home/b/.local/share/zerogm"));
    CHECK(alarm_spool_stem("/x").rfind('u', 0) == 0);
}

TEST_CASE("timers and pid are copied to the spool and removed again") {
    TempDir data;
    TempDir spool;
    const auto stem = alarm_spool_stem(data.path());
    const auto timers = data.path() / "timers.json";

    // No timers saved yet: nothing listed.
    CHECK(publish_timers(spool.path(), stem, timers));
    CHECK(spool_stems(spool.path()).empty());

    std::ofstream(timers) << R"({"timers":[]})";
    REQUIRE(publish_timers(spool.path(), stem, timers));
    CHECK(read(spool.path() / (stem + ".json")) == R"({"timers":[]})");
    REQUIRE(spool_stems(spool.path()).size() == 1);
    CHECK(spool_stems(spool.path()).front() == stem);

    REQUIRE(publish_pid(spool.path(), stem, 4242));
    CHECK(read(spool.path() / (stem + ".pid")) == "4242\n");
    withdraw_pid(spool.path(), stem);
    CHECK_FALSE(fs::exists(spool.path() / (stem + ".pid")));
    // Only .json files count as sources.
    CHECK(spool_stems(spool.path()).size() == 1);
}

TEST_CASE("a missing spool is reported, not created") {
    TempDir data;
    const auto missing = data.path() / "no-spool";
    CHECK_FALSE(publish_pid(missing, "s", 1));
    CHECK_FALSE(publish_timers(missing, "s", data.path() / "timers.json"));
    CHECK_FALSE(fs::exists(missing));
}
