# ZeroGM content files

Everything ZeroGM rolls on or picks from lives in JSON files in this folder, so
it can be edited without rebuilding the app.

Every file is a JSON object with a common header:

```json
{
  "id": "dungeon.themes",
  "type": "option_list",
  "version": 1
}
```

- `id`: unique, lower case words separated by dots. A file in your own content
  folder with the same `id` replaces the built-in one.
- `type`: decides which fields the rest of the file needs.
- `version`: schema version of the file, starting at 1.

Your own files go in `~/.local/share/zerogm/content/` (or
`$XDG_DATA_HOME/zerogm/content/`). Files with mistakes are skipped and the app
logs the file, the field and the problem, for example
`dungeon/themes.json: options[2].name is missing (must be a non-empty string)`.

## Types

### `option_list`

A list of choices for a setting such as a dungeon theme.

| Field | Required | Meaning |
| --- | --- | --- |
| `label` | yes | Name shown next to the picker. |
| `options` | yes | Non-empty list. Each entry is a string, or an object with `name` and an optional `description`. |

Generators (see `generator` below) read three more keys on an option object:

| Field | Meaning |
| --- | --- |
| `id` | Short id used in table ids, e.g. `dwarf`. Default: the name in lower case, spaces as `_`. |
| `weight` | How often "Any" picks it, default 1. |
| `sets` | Hints for other options left on "Any": `{"style": ["deep"]}` makes a dwarf get Deep names. A string or a list of choice ids. |

### `roll_table`

A table to roll on. Built-in tables live in `tables/`.

| Field | Required | Meaning |
| --- | --- | --- |
| `name` | yes | Name shown in the list and on the result. |
| `category` | no | Group on the tables screen, e.g. `Encounters`, `Events`, `Travel`, `Towns`, `Rumours`, `Loot`, or a new one of your own. Default `Other`. |
| `description` | no | One line under the name. |
| `dice` | no | Makes it a dice table, e.g. `d20`, `2d6`, `d100`. Plain dice and numbers only (keep / drop such as `4d6kh3` works too). |
| `hidden` | no | `true` keeps it out of the list; other tables can still roll on it. |
| `entries` | yes | Non-empty list of entries. |

Each entry is a string, or an object:

| Field | Meaning |
| --- | --- |
| `text` | The result. Required unless `roll_again` is set. |
| `weight` | Weighted tables only: how likely, default 1. Weight 3 comes up three times as often as weight 1. |
| `range` | Dice tables only, required there: `"4-6"`, `"7"`, `7` or `[4, 6]`. Together the ranges must cover every possible roll exactly once. |
| `roll_again` | Roll this many more times (1 to 5) on the same table and list each result. The `text`, if any, comes first. |

Inside `text`:

- `{1d6}`, `{2d6+1}`: rolls the dice and puts in the total.
- `{a lantern|a torch|a candle}`: picks one of the choices.
- `{@tables.helper.trade}`: rolls on the table with that id and puts in its result.
  Several results from a roll-again entry are joined with `;`. Nested rolls stop
  after 6 levels so a table that rolls on itself cannot hang.

Braces cannot be nested inside each other.

**Variables.** A table id in `{@...}` can hold `$name` parts that a generator fills
in with its picks: `{@npc.looks.people.$people}` rolls on `npc.looks.people.dwarf`
for a dwarf. When there is no table for the pick (or no generator, e.g. on the roll
tables screen), the variable becomes `any`: `npc.looks.people.any`. So every id with a
variable needs its `.any` table, and the app reports it when one is missing.

```json
{
  "id": "my.goblin_pockets",
  "type": "roll_table",
  "version": 1,
  "name": "Goblin pockets",
  "category": "Loot",
  "description": "What a goblin carries",
  "entries": [
    "{2d6} copper coins",
    { "text": "A {red|blue|green} glass bead", "weight": 2 },
    "Also carries: {@tables.loot.trinkets}",
    { "text": "Two things:", "roll_again": 2 }
  ]
}
```

A dice table:

```json
{
  "id": "my.night_watch",
  "type": "roll_table",
  "version": 1,
  "name": "Night watch",
  "dice": "d6",
  "entries": [
    { "range": "1", "text": "Wolves howl nearby." },
    { "range": "2-5", "text": "A quiet night." },
    { "range": "6", "text": "A shooting star." }
  ]
}
```

Hidden helper tables you can roll on from your own tables: `tables.helper.trade`,
`tables.helper.mood`, `tables.helper.animal`, `tables.helper.colour`,
`tables.helper.direction`, `tables.helper.place`, `tables.helper.valuable` and
`tables.helper.group`. The listed tables can be rolled on too, e.g.
`tables.loot.trinkets` or `tables.travel.weather`; their ids are in the files under
`tables/`.

### `generator`

A generator such as the NPC generator (`npc.generator`, in `npc/generator.json`).
It names options the user can set and fields it rolls.

| Field | Required | Meaning |
| --- | --- | --- |
| `name` | yes | Name of what it makes, e.g. `NPC`. |
| `options` | yes | List of options, in the order they are picked. |
| `fields` | yes | Non-empty list of fields, in the order they are shown. |

Each option:

| Field | Meaning |
| --- | --- |
| `key` | Required. Its variable name in table ids, e.g. `people` for `$people`. |
| `label` | Required. Shown name. |
| `list` | Required. Id of the `option_list` with its choices. |
| `any` | `false` when "Any" is not offered. Default `true`. |
| `default` | With `any: false`: the choice used until the user picks one. |
| `tag` | `true`: the pick becomes a tag when the result is saved to the campaign hub. |

Each field:

| Field | Meaning |
| --- | --- |
| `key`, `label` | Required. Id and shown name. |
| `table` | Table to roll on; may hold variables, e.g. `npc.role.$role`. |
| `option` | The option this field owns. Without a `table` the field shows the option's pick. Rerolling the field picks the option again (when it is on Any) and rerolls the fields that use it; locking the field keeps the pick. |
| `hub` | NPC field in the campaign hub that gets this value (`name` for the entry's name, or `role`, `attitude`, `looks`, `voice`, `wants`, `secret`). Fields without one go in the notes. |
| `when` | Only shown when options have certain picks, e.g. `{"detail": ["full"]}`. |

### NPC content

| Ids | What |
| --- | --- |
| `npc.options.*` | The option lists: people, gender, age, role, disposition, style, tone, detail. |
| `names.<style>` | A naming style, listed on the roll tables screen under Names. `names.<style>.given.<gender>` and `names.<style>.family` hold the parts. |
| `npc.role.<role>` | Occupations in a role group. |
| `npc.attitude.<disposition>` | How they treat the party. |
| `npc.looks`, `npc.looks.people.<people>`, `npc.looks.age.<age>` | Looks, with details by people and age. |
| `npc.trait`, `npc.voice` | Personality, voice and habits. |
| `npc.wants.<tone>`, `npc.secret.<tone>`, `npc.hook.<tone>` | Motives, secrets and hooks by tone. |
| `npc.carries.<role>`, `npc.tie` | What they carry, who they are tied to. |

To add a people, put a copy of `npc/options/people.json` in your content folder
(same id) with one more option, for example
`{"name": "Treefolk", "id": "treefolk", "sets": {"style": ["sylvan"]}}`, and,
if you like, a `npc.looks.people.treefolk` table. Without that table the generator
uses `npc.looks.people.any`. New naming styles work the same way: add an option to
`npc/options/style.json` and a `names.<id>` table (plus `names.<id>.given.any` if it
rolls on given names with `$gender`).

### Dungeon content

The dungeon generator (`dungeon.generator`, in `dungeon/generator.json`) uses the
`generator` format above for its options (theme, size, difficulty, layout) and the
overview fields (name, origin, fate, inhabitants, goal, hook, rumour). The rooms
come from the tables below. Its option lists carry extra numbers:

| List | Extra keys on each option |
| --- | --- |
| `dungeon.themes` | `shape`: `"round"` draws the rooms as caves. |
| `dungeon.options.size` | `rooms`: `[min, max]` rooms. `grid`: `[columns, rows]` of the map grid (one room per cell, so it needs at least `max` cells; wide grids fit the screen best). |
| `dungeon.difficulty` | `stock`: percent chance of each part in a room (`encounter`, `hazard`, `trap`, `treasure`, `clue`, `npc`). `threat`: weights for `trivial`, `easy`, `fair`, `tough`, `deadly`. `doors`: weights for `open`, `door`, `locked`, `secret`, `trapped`. |
| `dungeon.options.layout` | `grow`: `random` (branching), `newest` (one long path) or `hub` (wings off the second room). `loops`: percent chance that two neighbouring rooms get an extra connection. |

| Ids | What |
| --- | --- |
| `dungeon.room.theme.<theme>` | Room types, written `Name: what it looks like.` |
| `dungeon.feature.theme.<theme>` | One detail in every room. `dungeon.feature.common` is shared. |
| `dungeon.creature.theme.<theme>`, `dungeon.boss.theme.<theme>` | Who is in a room, and the goal room's guardian. `dungeon.activity` says what they are doing. |
| `dungeon.hazard.theme.<theme>`, `dungeon.trap.theme.<theme>` | Hazards and traps. `dungeon.trap.tell` gives the sign, `dungeon.harm.<difficulty>` the cost. |
| `dungeon.treasure.<difficulty>` | Treasure; the goal room rolls twice. |
| `dungeon.clue` | Clues. `#GOAL` becomes the goal room's number, `#ROOM` another room's. |
| `dungeon.npc.situation` | Why someone is in the room; the person comes from the NPC generator. |
| `dungeon.door.<kind>` | How a connection looks, for each door kind. |
| `dungeon.entrance.theme.<theme>` | The way in, in room 1. |
| `dungeon.name.theme.<theme>`, `dungeon.origin.theme.<theme>`, `dungeon.now.theme.<theme>`, `dungeon.goal.theme.<theme>`, `dungeon.fate`, `dungeon.hook`, `dungeon.rumour` | The overview. |
| `dungeon.wandering` | The d6 wandering table made for each dungeon. |

Every `.theme.<theme>` table has a `.theme.any` version that is used when a theme
has no table of its own. To add a theme, put a copy of `dungeon/themes.json` in your
content folder (same id) with one more option, such as
`{"name": "Frozen vault", "id": "frozen_vault"}`, and add whichever
`dungeon.<part>.theme.frozen_vault` tables you want; the rest fall back to `.any`.
The tables screen lists a few of these under **Dungeons** (rooms, names, inhabitants,
traps, hazards, treasure, wandering encounters and a quick room).
