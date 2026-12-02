#include "campaign.h"
#include "data_store.h"
#include "dice.h"
#include "random.h"
#include "settings.h"
#include "temp_dir.h"

#include <doctest/doctest.h>

#include <filesystem>

using services::DataStore;
using services::Json;
namespace settings = model::settings;

TEST_CASE("settings default and round-trip") {
    TempDir dir;
    DataStore store(dir.path());

    auto loaded = settings::load(store);
    CHECK(loaded.roll_sound);
    CHECK(loaded.start_formula.empty());

    loaded.roll_sound = false;
    loaded.start_formula = "2d6";
    REQUIRE(settings::save(store, loaded));
    const auto again = settings::load(store);
    CHECK_FALSE(again.roll_sound);
    CHECK(again.start_formula == "2d6");

    // Bad fields fall back to the defaults.
    const auto bad = settings::Settings::from_json(Json{{"roll_sound", "loud"}, {"start_formula", 3}});
    CHECK(bad.roll_sound);
    CHECK(bad.start_formula.empty());
    CHECK(settings::Settings::from_json(Json::array()).roll_sound);
}

TEST_CASE("settings carry over the old per-tool mute") {
    TempDir dir;
    DataStore store(dir.path());
    REQUIRE(store.save("roll_history", Json{{"muted", true}, {"results", Json::array()}}));
    CHECK_FALSE(settings::load(store).roll_sound);

    // Once settings.json exists it wins.
    REQUIRE(settings::save(store, settings::Settings{}));
    CHECK(settings::load(store).roll_sound);
}

TEST_CASE("start formulas all parse, first is last-used") {
    const auto& formulas = settings::start_formulas();
    REQUIRE(formulas.size() > 2);
    CHECK(formulas.front().empty());
    for (std::size_t i = 1; i < formulas.size(); ++i) {
        CHECK_MESSAGE(model::dice::parse(formulas[i]).ok(), formulas[i]);
    }
}

TEST_CASE("reset removes only the chosen data") {
    TempDir dir;
    DataStore store(dir.path());
    for (const char* name : {"dice", "roll_history", "timers", "npc_generator", "dungeon_generator", "settings"}) {
        REQUIRE(store.save(name, Json::object()));
    }
    REQUIRE(store.save("content/my_tables", Json::object()));

    CHECK(settings::reset(store, settings::ResetTarget::Dice) == 1);
    CHECK_FALSE(store.exists("dice"));
    CHECK(store.exists("roll_history"));

    CHECK(settings::reset(store, settings::ResetTarget::Generators) == 2);
    CHECK_FALSE(store.exists("npc_generator"));
    CHECK_FALSE(store.exists("dungeon_generator"));
    CHECK(store.exists("timers"));

    // Nothing left to remove: no error, nothing counted.
    std::string error;
    CHECK(settings::reset(store, settings::ResetTarget::Dice, &error) == 0);
    CHECK(error.empty());

    CHECK(settings::reset(store, settings::ResetTarget::Everything) == 3);
    CHECK_FALSE(store.exists("roll_history"));
    CHECK_FALSE(store.exists("timers"));
    CHECK_FALSE(store.exists("settings"));
    // Your own tables are kept.
    CHECK(store.exists("content/my_tables"));
}

TEST_CASE("reset moves campaigns to deleted") {
    TempDir dir;
    DataStore store(dir.path());
    services::Random random(7);
    const model::campaign::CampaignStore campaigns(store);
    campaigns.create("Greyhawk", 1000, random);
    campaigns.create("Barovia", 2000, random);
    REQUIRE(campaigns.list().size() == 2);

    CHECK(settings::reset(store, settings::ResetTarget::Campaigns) == 2);
    CHECK(campaigns.list().empty());
    CHECK(std::filesystem::is_directory(dir.path() / "campaigns" / "deleted"));
    std::size_t kept = 0;
    for (const auto& item : std::filesystem::directory_iterator(dir.path() / "campaigns" / "deleted")) {
        kept += item.path().extension() == ".json" ? 1 : 0;
    }
    CHECK(kept == 2);
}

TEST_CASE("every reset target is listed once") {
    const auto& targets = settings::reset_targets();
    CHECK(targets.size() == 6);
    CHECK(targets.back().target == settings::ResetTarget::Everything);
}
