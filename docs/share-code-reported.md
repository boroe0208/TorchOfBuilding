# TOB1 share codes now carry the app's DPS, a stat summary, game ids and build notes

Three additions: the app's DPS and stats (`reported`, below), the game's ids of what each loadout holds
([`ids`](#game-ids-ids)) and the Notes tab's notes ([`notes`](#build-notes-notes)).

From **TorchOfBuilding 0.11.2-alpha** on, every share code the app makes (Copy share code, Share as link) carries
what the app showed for the build at that moment, in a new top-level field, `reported`. A site or tool can show a
shared build's DPS and a poe.ninja-style stat panel straight from the code, without running the engine.

Nothing else in the format changed: a code is still `TOB1:` + base64url( 4-byte big-endian JSON length + zlib(JSON) ).
Decoders that ignore unknown fields keep working as before. The full format is in
[share-code-format.md](share-code-format.md).

## At a glance

```json
{
  "skills": {...}, "items": [...], "talents": [...], ...,
  "reported": {
    "app": "0.12.0-alpha",
    "active": 0,
    "loadouts": [
      {
        "name": "Default",
        "main_skill": "Homing Frost Bolt",
        "dps": 6411028451664.0,
        "main_skill_dps": 6411028451664.0,
        "summary": {...}
      }
    ]
  }
}
```

| Field | Meaning |
|---|---|
| `app` | The app version that made the code. |
| `active` | Index in `loadouts` of the loadout that was open. Its build is the code's top-level fields. |
| `loadouts` | One entry per loadout, in the build's order. A build without loadouts has one, `"Default"`. |
| `loadouts[].name` | The loadout's name. |
| `loadouts[].main_skill` | The loadout's main skill. |
| `loadouts[].dps` | **The number to show.** The app's headline Full DPS: the main skill plus every skill ticked "Full DPS". It equals `main_skill_dps` when none are ticked. |
| `loadouts[].main_skill_dps` | The main skill alone. |
| `loadouts[].summary` | The stat summary (below). |

- DPS is damage a second against the build's own Config (its enemy, buffs and conditions), as a plain JSON
  number: `6411028451664` is 6.41T. Format it yourself (K, M, B, T).
- A loadout with no main skill, or whose calculation failed, has no `dps`, `main_skill_dps` or `summary`. Show
  it as blank, not 0.
- Numbers are rounded to 0.1 below 1,000 and to whole numbers from 1,000 up.

## `summary`

All percentages are 0-100.

| Field | Meaning |
|---|---|
| **`character`** | |
| `level` | Character level. |
| `strength`, `dexterity`, `intelligence` | Each attribute after its bonuses. |
| `movement_speed` | Movement Speed increase, %. |
| **`defence`** | |
| `life`, `mana`, `energy_shield` | Max Life, Max Mana and Max Energy Shield. |
| `unsealed_life`, `unsealed_mana` | What is left after seals. |
| `armor`, `armor_reduction` | Armor, and the share of a Physical hit it takes off (%). |
| `evasion`, `evade_chance` | Evasion, and the chance to evade an attack (%). |
| `avoid_chance` | Chance to Avoid Damage (%). |
| `attack_block`, `spell_block`, `block_ratio` | Block chances and Block Ratio (%). |
| `resistances.fire` / `.cold` / `.lightning` / `.erosion` | `{value, total, max}`: `value` is what applies (capped), `total` is the lines' sum (over-cap shows here), `max` is the cap. |
| `ehp_pool` | Damage it takes to empty Life, counting Energy Shield and Mana taken first. It is before mitigation. |
| `max_hit.physical` / `.fire` / `.cold` / `.lightning` / `.erosion` | The biggest single hit of that type the character survives. |
| **`recovery`** | |
| `life_regen` | Life Regeneration a second. |
| `life_regain`, `energy_shield_regain` | Regain on hit, % of missing. |
| **`offence`** | |
| `uses_per_second` | The main skill's casts or attacks a second. |
| `average_hit` | One hit of the main skill (one projectile), with every factor in. |
| `crit_chance`, `crit_damage` | The main skill's Critical Strike chance and damage (%). |
| **`skills`** | `[{name, dps, main}]`: the main skill (`main: true`) and each skill ticked "Full DPS", with its own DPS. Together they make up `dps`. |

### A real summary

This one comes from the app's own self-check (a Youga build, Homing Frost Bolt):

```json
"summary": {
  "character": {"level": 100, "strength": 0.0, "dexterity": 0.0, "intelligence": 539.2, "movement_speed": 84.0},
  "defence": {
    "life": 2179.0, "unsealed_life": 1210.0, "mana": 535.0, "unsealed_mana": 12.5, "energy_shield": 6275.0,
    "armor": 0.0, "armor_reduction": 0.0, "evasion": 2118.0, "evade_chance": 6.5, "avoid_chance": 3.0,
    "attack_block": 100.0, "spell_block": 100.0, "block_ratio": 30.0,
    "resistances": {
      "fire": {"value": 60.0, "total": 82.0, "max": 60.0},
      "cold": {"value": 60.0, "total": 64.0, "max": 60.0},
      "lightning": {"value": 60.0, "total": 76.0, "max": 60.0},
      "erosion": {"value": 60.0, "total": 61.0, "max": 60.0}
    },
    "ehp_pool": 7485.0,
    "max_hit": {"physical": 7797.0, "fire": 19493.0, "cold": 19493.0, "lightning": 19493.0, "erosion": 19493.0}
  },
  "recovery": {"life_regen": 0.0, "life_regain": 0.0, "energy_shield_regain": 0.0},
  "offence": {"uses_per_second": 4.8, "average_hit": 185894173397.0, "crit_chance": 100.0, "crit_damage": 682.0},
  "skills": [{"name": "Homing Frost Bolt", "dps": 6411028451664.0, "main": true}]
}
```

## Reading it

```js
import { decode } from "@gdefiled/tob1";   // 0.2.2 or later has the types

const result = decode(code);
const report = result.ok ? result.build.reported : undefined;
if (report?.loadouts?.length) {
  const shown = report.loadouts[report.active ?? 0];
  console.log(shown.main_skill, shown.dps);                // undefined dps: show blank
  console.log(shown.summary?.defence?.life);
}
```

```python
build = decode(code)                     # the short decoder in share-code-format.md
report = build.get("reported") or {}
loadouts = report.get("loadouts") or []
if loadouts:
    shown = loadouts[report.get("active", 0)]
    print(shown.get("main_skill"), shown.get("dps"))
```

The TypeScript types are `Reported`, `ReportedLoadout`, `ReportedSummary` and `ReportedIds` in
[`@gdefiled/tob1`](https://www.npmjs.com/package/@gdefiled/tob1) (0.2.2 on; `ReportedIds` from 0.2.4).

## Game ids: `ids`

From the release after **0.12.0-alpha**, each loadout's entry in `reported` also has `ids`: the game's ids of its hero,
hero traits, skills and supports, Pactspirits and Fates, talent boards and talents, slate talents, and worn items'
bases, legendaries, crafted affixes and legendary lines. Use them to link a shared build to your own data, or to find the ids your data still has from
older patches.

```json
"ids": {
  "hero": 18001,
  "traits": [1800001, 1800021],
  "skills": {"active": [{"id": 7054, "supports": [7614, null, null, null, null]}, null], "passive": [...]},
  "pactspirits": [{"id": 19230, "fates": {"2": 100350009}}, null, null],
  "talents": [{"board": 42, "core": [42001200], "nodes": [[6, 2, 42070300]]}, ...],
  "slates": [{"talents": [42070300, null]}, null],
  "items": [{"slot": "Amulet", "base": 4537, "legendary": 113287, "lines": [650005, 51528710, 51528741]},
            {"slot": "Main Hand", "base": 2019, "legendary": null, "prefixes": [140320602, 140320680], "suffixes": [...]}]
}
```

- **Only exact ids.** An id is filled in only when the name or text gives exactly one. Anything else is `null`,
  never a guess.
- **Gear:** a crafted affix's id is its family × 100 + its tier (T0+ is 80), exact. A legendary's lines get the id
  of the one line on its tlidb page they fit, rolls included. In the saved builds 1,825 of 1,976 such lines (92%)
  get an id; the rest are random lines tlidb gives no id for, lower tiers, or lines several ids fit.
- **Not yet:** Hero Memory affixes, Prism lines, and gear base affixes, corrosion, TOWER Sequence and Blending
  lines.
- **Where they come from:** tlidb (skills, traits, talents, slate talents, Fates, gear bases and legendaries) and
  a public id table (heroes, Pactspirits). They match what the game log writes.
- **Layout:** every field and the talent id rule are in [share-code-format.md](share-code-format.md#ids).

## Build notes: `notes`

From **0.12.0-alpha** on, the app has a Notes tab, and its notes travel in the code too. They are not part of
`reported`: they sit in the build's own top-level `notes` field, shared by all loadouts.

```json
"notes": {
  "skills": "<p>Main skill: <b>Homing Frost Bolt</b></p><ul><li>Swap to <span style=\"color:#d64541\">Blizzard</span> for bosses</li></ul>",
  "gear": "<p>Chase a <i>Lone Walker's Boots</i> with 3 Sealed Mana lines.</p>"
}
```

- **Keys:** one note per editing tab: `hero`, `talents`, `slates`, `pactspirits`, `follower`, `skills`, `gear`,
  `config`. A tab with no note is left out, and a build with no notes has no `notes` field.
- **Values:** a small HTML subset. The app writes only these:
  - `<p>` paragraphs, `<ul><li>` bullet lists, `<br>` line breaks;
  - `<b>`, `<i>`, `<u>`;
  - `<span style="color:#rrggbb">` in one of five colours: amber `#b87a00`, red `#d64541`, green `#2f9a55`, blue
    `#3a7bd5` and purple `#a05cc8`;
  - an empty paragraph as `<p style="-qt-paragraph-type:empty"></p>`. Show it as a blank line.
  Text inside is HTML-escaped, and spaces are kept as typed (render with `white-space: pre-wrap`).
- **Sanitise before you render.** The app writes only that subset and cleans every note when it opens a code,
  but a hand-made code can put any HTML there, scripts included. Never put a note into a page's HTML as it is.
  Run it through an allow-list sanitiser (for example DOMPurify with `ALLOWED_TAGS: ["p", "ul", "li", "b", "i",
  "u", "br", "span"]` and `ALLOWED_ATTR: ["style"]`, then keep only a `color:#rrggbb` style), or show it as
  plain text.
- **Colours** were picked to read on both the app's light and dark windows; keep them, or map them to your own
  palette.

The TypeScript type is `Notes` in `@gdefiled/tob1` **0.2.3**.

## Things to know

- **It is a snapshot.** The numbers are what the sharer's app showed when they made the code. A newer app
  version may give another number for the same build. Label it, e.g. "DPS (TorchOfBuilding 0.12.0)", using `app`.
- **Old codes have none.** Codes made before 0.11.2, or by other tools, have no `reported`. Handle a missing
  `reported`, `loadouts`, `dps` or `summary` everywhere.
- **The app drops it on import.** When TorchOfBuilding opens a code it removes `reported`, because the numbers
  would be stale once the build is edited. If your tool edits a build and re-encodes it, drop `reported` too,
  or the code will claim numbers the edited build no longer has.
- **Unknown fields.** Later versions may add fields to `reported` and `summary`. Ignore those you do not know.
- **Trust.** The field is written by whoever made the code; a hand-made code can put any number there. Treat it
  as the sharer's claim, not a verified result.
