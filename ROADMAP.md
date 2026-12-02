# ZeroGM Roadmap

ZeroGM is a system-agnostic game-master toolkit for the Cardputer Zero, built on the
[CardputerZero app template](https://github.com/CardputerZero/Template) (C++17, LVGL 9.5,
320x170 display, MVVM layering, SDL desktop simulator).

Each section below matches a GitHub milestone. Milestones are ordered so that shared
pieces land before the tools that need them: the roll-table engine comes before the
generators, and persistence comes before the campaign hub.

## Design constraints (apply to every milestone)

- **320x170 screen, keyboard first.** Every screen must be usable with the hardware
  keyboard alone. Keep text legible, avoid deep menus, and show key hints on each screen.
- **Follow the template layers.** State in `src/model`, actions and subjects in
  `src/viewmodel`, screens derived from `BaseScreen`, widgets derived from `BaseWidgets`,
  hardware access in `src/platform`.
- **Content is data, not code.** Tables, name lists, themes and generator options live in
  JSON files under `assets/data/` so they can be edited or extended without rebuilding.
- **System agnostic.** No rules from a specific game. Outputs use neutral language
  (e.g. "tough", "deadly") instead of system stats.
- **Offline and local.** All data is stored on the device under the XDG data directory.
  No network permission is needed.
- **Light and dark themes** both supported, using the template's theme roles.

---

## M0: Foundation and app shell

Turn the template into ZeroGM and build the shared pieces every tool uses.

- Rename the app identity: `template_app` / `template-app` to `zerogm`, update
  `app-builder.json`, config file names, desktop file and icon.
- Remove the demo screens (Apple/Butter) and add a home launcher listing the tools.
- Navigation model for moving between tools and back to home.
- Shared services:
  - Seedable random number service (one place for all randomness, testable).
  - Persistence service (JSON files in `$XDG_DATA_HOME/zerogm/`).
  - Content loader for `assets/data/*.json` with validation and clear error messages.
- Reusable widgets: scrollable list, detail view, option picker, single-line and
  multi-line text input.
- Unit test target for non-UI logic (model and services).
- CI workflow that builds the desktop preset.

## M1: Dice roller (done)

A full-featured, animated dice roller.

- Dice notation parser: `NdX`, modifiers, multiple groups (`2d6+1d4+3`), `d%`, `dF`
  (Fudge), keep/drop highest/lowest (`4d6kh3`), exploding dice (`d6!`), rerolls, success
  counting against a target.
- Quick-roll keys for d4, d6, d8, d10, d12, d20, d100, with a count multiplier.
- Advantage / disadvantage shortcut.
- Animated roll: tumbling dice faces with an ease-out settle, then the total; highlight
  max and min results.
- Per-die breakdown alongside the total.
- Roll history with scrollback.
- Saved roll presets (named formulas, e.g. "Fireball: 8d6").
- Click / roll sound using the template's audio asset.
- Stretch: shake-to-roll using the IMU (needs the `imu` permission).

## M2: Timers and counters (done)

Fast, small tools that are useful at the table right away.

- Multiple named countdown timers and stopwatches running at once.
- Alerts when a timer ends: on-screen toast and sound.
- Counters with step sizes, min/max and reset (hit points, ammo, torches, rations).
- Round / turn tracker with a simple initiative order list.
- State survives leaving the screen and restarting the app.

## M3: Roll tables (done)

A table engine plus a starter library of system-agnostic tables.

- Table engine: weighted entries, dice-range entries, nested rolls (an entry can roll on
  another table), inline dice (`{1d6} goblins`), roll-twice entries.
- Browse tables by category and roll with one key; reroll and roll again.
- Starter content:
  - Non-combat encounters by location: city, town, village, on the road, wilderness,
    forest, mountains, swamp, coast/sea, underground.
  - Strange events and omens.
  - Long rest / camp events.
  - Weather, tavern happenings, rumours, trinkets and minor loot.
- User-defined tables loaded from the data directory.
- Result history, with "save to campaign" once M4 exists.

## M4: Campaign hub (done)

Notes for running a campaign, organised by type.

- Entry types: characters, NPCs, locations, factions, dungeons, sessions.
- Multiple campaigns, with a selector.
- Create, edit and delete entries with the keyboard text editor.
- Fields per type (e.g. faction goals, NPC role, session date) plus free-form notes.
- Tags and links between entries (e.g. NPC belongs to faction, lives in location).
- Search across all entries.
- Session log with quick timestamped notes during play.
- Export and import a campaign as Markdown/JSON for backup and editing on a computer.

## M5: NPC generator (done)

System-agnostic NPC generation with selectable options.

- Options: ancestry/people (generic list, user-extensible), role or occupation,
  disposition, age band, culture/naming style, level of detail.
- Output: name, appearance, voice/mannerism, personality trait, motivation, secret,
  and an optional hook.
- Lock individual fields and reroll the rest.
- Name generator usable on its own.
- Save the result to the campaign hub as an NPC entry.
- All content driven by the M3 table engine and data files.

## M6: Dungeon generator (done)

System-agnostic dungeon generation with selectable options.

- Options: theme (crypt, cave, ruined keep, sewer, wizard tower, temple, mine, and so
  on), size, difficulty, layout style, and a seed for repeatable results.
- Generates a room graph with entrance, connections, and a goal room.
- Room contents from tables: features, hazards, traps, creatures (described by
  difficulty, not stat blocks), treasure, and clues.
- Scrollable, zoomable map view sized for 320x170, plus a room-by-room list view.
- Save to the campaign hub as a dungeon entry, including the seed.

## M7: Polish and 1.0 release (done)

- Help popup for every screen with its key bindings.
- Settings: theme, sound on/off, default dice, data reset.
- Performance and memory check on the device build, and startup time.
- Fill in `app-builder.json` store metadata, icon, and simulator screenshots.
- README rewrite for ZeroGM: features, build, install, adding custom tables.
- Package with `deploy.sh` and tag v1.0.0.
