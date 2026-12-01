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

More types (roll tables, name lists) arrive with later milestones.
