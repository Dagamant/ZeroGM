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

More types (name lists, generator options) arrive with later milestones.
