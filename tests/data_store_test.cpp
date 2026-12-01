#include "data_store.h"
#include "temp_dir.h"

#include <doctest/doctest.h>

#include <cstdlib>
#include <fstream>

using services::DataStore;
using services::Json;

TEST_CASE("save then load round-trips JSON") {
    TempDir dir;
    DataStore store(dir.path());

    Json value = {{"name", "Greyhawk"}, {"sessions", 3}};
    REQUIRE(store.save("campaigns/greyhawk", value));
    CHECK(store.exists("campaigns/greyhawk"));
    CHECK(std::filesystem::exists(dir.path() / "campaigns" / "greyhawk.json"));

    std::string error;
    auto loaded = store.load("campaigns/greyhawk", &error);
    REQUIRE(loaded.has_value());
    CHECK(error.empty());
    CHECK(*loaded == value);

    // ".json" is optional in names.
    CHECK(store.load("campaigns/greyhawk.json").has_value());
}

TEST_CASE("missing files load as nullopt without an error") {
    TempDir dir;
    DataStore store(dir.path());
    std::string error = "unchanged";
    CHECK_FALSE(store.load("nothing", &error).has_value());
    CHECK(error.empty());
}

TEST_CASE("names that escape the root are rejected") {
    TempDir dir;
    DataStore store(dir.path());
    CHECK_FALSE(store.path_for("../outside").has_value());
    CHECK_FALSE(store.path_for("/etc/passwd").has_value());
    CHECK_FALSE(store.path_for("a/../../b").has_value());
    CHECK_FALSE(store.path_for("").has_value());
    CHECK_FALSE(store.save("../outside", Json::object()));
}

TEST_CASE("corrupt files are reported and backed up") {
    TempDir dir;
    DataStore store(dir.path());
    {
        std::ofstream out(dir.path() / "broken.json");
        out << "{ not json";
    }
    std::string error;
    CHECK_FALSE(store.load("broken", &error).has_value());
    CHECK(error.find("not valid JSON") != std::string::npos);
    CHECK(std::filesystem::exists(dir.path() / "broken.json.bak"));
}

TEST_CASE("save replaces the file and leaves no temp file") {
    TempDir dir;
    DataStore store(dir.path());
    REQUIRE(store.save("settings", Json{{"v", 1}}));
    REQUIRE(store.save("settings", Json{{"v", 2}}));
    CHECK(store.load("settings")->at("v") == 2);
    CHECK_FALSE(std::filesystem::exists(dir.path() / "settings.json.tmp"));
}

TEST_CASE("list and remove") {
    TempDir dir;
    DataStore store(dir.path());
    REQUIRE(store.save("campaigns/b", Json::object()));
    REQUIRE(store.save("campaigns/a", Json::object()));
    CHECK(store.list("campaigns") == std::vector<std::string>{"a", "b"});
    CHECK(store.list("missing").empty());
    REQUIRE(store.remove("campaigns/a"));
    CHECK(store.list("campaigns") == std::vector<std::string>{"b"});
}

TEST_CASE("default root follows ZEROGM_DATA_DIR then XDG_DATA_HOME") {
    ::setenv("ZEROGM_DATA_DIR", "/tmp/zerogm-custom", 1);
    CHECK(DataStore::default_root() == std::filesystem::path("/tmp/zerogm-custom"));
    ::unsetenv("ZEROGM_DATA_DIR");

    ::setenv("XDG_DATA_HOME", "/tmp/xdg-data", 1);
    CHECK(DataStore::default_root() == std::filesystem::path("/tmp/xdg-data/zerogm"));
    ::setenv("XDG_DATA_HOME", "relative/ignored", 1);
    ::setenv("HOME", "/home/gm", 1);
    CHECK(DataStore::default_root() == std::filesystem::path("/home/gm/.local/share/zerogm"));
    ::unsetenv("XDG_DATA_HOME");
}
