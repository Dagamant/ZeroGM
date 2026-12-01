/*
 * SPDX-License-Identifier: MIT
 */

#include "placeholder_screen.h"

#include <string>

namespace screen {
namespace {

const char* planned_features(model::AppPage page) {
    switch (page) {
        case model::AppPage::Dice:
            return "- Any formula: 2d6+1d4+3, 4d6kh3, d6!, dF, d%\n"
                   "- Quick keys for d4 to d100\n"
                   "- Advantage and disadvantage\n"
                   "- Animated rolls with per-die breakdown\n"
                   "- Roll history and saved presets";
        case model::AppPage::Timers:
            return "- Several named timers and stopwatches\n"
                   "- Alerts with sound when time is up\n"
                   "- Counters for hit points, ammo, torches\n"
                   "- Round and initiative tracker";
        case model::AppPage::Tables:
            return "- Weighted and dice-range tables\n"
                   "- Encounters by location: city, road, wilderness...\n"
                   "- Strange events, camp events, weather, rumours\n"
                   "- Your own tables from JSON files";
        case model::AppPage::Campaign:
            return "- Characters, NPCs, locations, factions\n"
                   "- Dungeons and session logs\n"
                   "- Tags, links and search\n"
                   "- Export to Markdown and JSON";
        case model::AppPage::Npcs:
            return "- Name, look, voice, trait, motive, secret\n"
                   "- Pick people, role, disposition, age\n"
                   "- Lock fields and reroll the rest\n"
                   "- Save to the campaign hub";
        case model::AppPage::Dungeons:
            return "- Themes: crypt, cave, keep, sewer, tower...\n"
                   "- Size, difficulty, layout and seed\n"
                   "- Rooms with hazards, threats, treasure, clues\n"
                   "- Map and room-by-room views";
        default:
            return "";
    }
}

} // namespace

PlaceholderScreen::PlaceholderScreen(model::AppPage page,
                                     viewmodel::BaseViewModel& view_model,
                                     app::AssetManager& assets,
                                     services::Services& services)
    : BaseScreen(view_model, assets, services), page_(page) {
    init();
}

void PlaceholderScreen::build_content(lv_obj_t* content) {
    detail_ = std::make_unique<view::widgets::DetailView>(content, view_model(), assets());
    detail_->build();

    const auto* tool = model::find_tool(page_);
    if (!tool) {
        detail_->set_title("Not found");
        return;
    }
    detail_->set_title(std::string("Coming in ") + tool->milestone);
    detail_->set_body(planned_features(page_));
}

bool PlaceholderScreen::handle_key(uint32_t key, bool long_pressed) {
    return !long_pressed && detail_ && detail_->handle_key(key);
}

view::KeyHints PlaceholderScreen::hints() const {
    return {{"UP/DN", "Scroll"}, {"ESC", "Home"}};
}

} // namespace screen
