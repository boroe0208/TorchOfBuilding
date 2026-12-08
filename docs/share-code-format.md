# Share code format (TOB1)

A share code is a whole build file packed into one line of text, like Path of Building's codes. The app makes
them with **Import / Share → Copy share code** and reads them with **Import share code** (`app/ShareCode.cpp`).

```
TOB1:AAAADHjaq1bKS8xNVbJSqlCqBQAZxQPU
```

That one is the tiny object `{"name":"x"}`; a real build makes a code of about 10,000 characters.

## Layout

A code is `TOB1:` followed by base64url text. Decoded, that text is:

| Bytes | What |
|---|---|
| 0-3 | Length of the build JSON in bytes, unsigned 32-bit, big-endian |
| 4- | That JSON, compressed as a zlib stream (RFC 1950: 2-byte header, deflate data, Adler-32), level 9 |

In detail:

- **Tag:** `TOB1:`. The `1` is the format version. A future change to the layout gets a new tag, and the app
  keeps reading `TOB1:`.
- **Base64:** the URL-safe alphabet (`-` and `_` in place of `+` and `/`), with no `=` padding. When reading,
  drop all whitespace first, because codes pasted from chat may be wrapped across lines.
- **Length prefix:** this is how Qt's `qCompress` stores data. An encoder must write it, and it must be the
  JSON's exact byte count.
- **Limits the app enforces:**
  - The declared length must be 1 to 16 MB.
  - The inflated JSON must be exactly that length.
  - The whole code must be at most 256K characters. Real builds make codes of about 10,000.

  Codes outside these limits are refused. A decoder of your own should check the declared length before
  inflating and stop once the output passes it, as the Python decoder below does. The browser one checks the
  length only after inflating, since `DecompressionStream` runs to the end.
- **JSON:** UTF-8 and always a JSON object. It is the build file the app saves (`data/builds/*.json`), plus
  `reported` in codes the app makes (below). The app refuses a code whose object has none of a build's top-level fields
  (`skills`, `items`, `inventory`, `equipped`, `traits`, `hero`, `talents`, `pactspirits`, `slates`,
  `hero_memories`, `config`, `character_level`, `follower`, `loadouts`); a new, empty build holds `skills`,
  `items` and `config`. So the `{"name":"x"}` example below tests the packing only: the app would not open it.

## The app's DPS and stats: `reported`

Codes the app makes (Copy share code, Share as link; 0.11.2 on) carry what the app showed for the build at that
moment, so a site can show a shared build's DPS without running the engine:

```json
"reported": {
  "app": "0.11.2-alpha",
  "active": 0,
  "loadouts": [
    {"name": "Default", "main_skill": "Spectral Slash", "dps": 37300.5, "main_skill_dps": 37300.5,
     "summary": {...}},
    {"name": "Loadout", "main_skill": "Frost Spike"}
  ]
}
```

- `loadouts`: one entry per loadout, in the build's order (`Default` alone for a build without loadouts);
  `active` is the index of the one open when the code was made, the build's top-level fields.
- `dps`: the app's headline number, Full DPS: the main skill plus the skills ticked "Full DPS" (equal to
  `main_skill_dps` when none are). `main_skill_dps`: the main skill alone. Both are damage a second on the
  build's Config (its enemy, buffs and conditions), as plain JSON numbers (`3.92e12` is 3.92T).
- A loadout with no main skill, or whose calculation failed, has no `dps`, `main_skill_dps` or `summary`.
- Numbers are rounded to 0.1, and to whole numbers from 1,000 up.

A walkthrough for other tools' developers, with a real example and reading code: [share-code-reported.md](share-code-reported.md).

### `summary`

A poe.ninja-style stat summary of the loadout, as the app works it out. Percentages are 0-100.

| Field | What |
|---|---|
| `character.level` | character level |
| `character.strength`, `.dexterity`, `.intelligence` | each attribute after its bonuses |
| `character.movement_speed` | Movement Speed increase, % |
| `defence.life`, `.mana`, `.energy_shield` | Max Life, Max Mana, Max Energy Shield |
| `defence.unsealed_life`, `.unsealed_mana` | what is left after seals |
| `defence.armor`, `.armor_reduction` | Armor, and the share of a Physical hit it takes off (%) |
| `defence.evasion`, `.evade_chance` | Evasion, and the chance to evade an attack (%) |
| `defence.avoid_chance` | Chance to Avoid Damage (%) |
| `defence.attack_block`, `.spell_block`, `.block_ratio` | Block chances and Block Ratio (%) |
| `defence.resistances.<fire\|cold\|lightning\|erosion>` | `value` (what applies), `total` (the lines' sum), `max` |
| `defence.ehp_pool` | damage it takes to empty Life (Energy Shield and Mana taken first in), before mitigation |
| `defence.max_hit.<physical\|fire\|cold\|lightning\|erosion>` | the biggest single hit of that type survived |
| `recovery.life_regen` | Life Regeneration a second |
| `recovery.life_regain`, `.energy_shield_regain` | Regain on hit, % of missing |
| `offence.uses_per_second` | the main skill's casts or attacks a second |
| `offence.average_hit` | one hit of the main skill (one projectile), every factor in |
| `offence.crit_chance`, `.crit_damage` | the main skill's Critical Strike chance and damage (%) |
| `skills` | `[{name, dps, main}]`: the main skill and each skill ticked "Full DPS", with its share |

A reader should ignore fields it does not know: later versions may add some.
- The numbers are a snapshot: the app drops `reported` when it opens a code (it would go stale once edited),
  and a code made by another tool, or by an app before 0.11.2, has none. A newer app version may give another
  number for the same build.

### `ids`

From the release after 0.12.0-alpha, each loadout's entry also has `ids`: the game's ids of what the loadout holds,
so a site can link a shared build to its own game data. Only ids a name or text gives exactly are filled in; one with
no id, or with several to choose from, is `null` (never a guess). The ids are tlidb's (`data/json/item_ids.json`,
`skills.json`, `hero_traits.json`) and a public id table's (`hero_ids_owner.json`, `pactspirit_ids_owner.json`).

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

| Field | What |
|---|---|
| `hero` | The hero, from the trait tree (`traits.tree`). |
| `traits` | One id per entry of `traits.nodes`, in its order. |
| `skills.active`, `skills.passive` | One entry per slot, as the build has them (`null` for an empty slot): the skill's `id` and its `supports`' ids, slot by slot. |
| `pactspirits` | One entry per Pactspirit slot: its `id` and `fates`, each Fate's id by point. |
| `talents` | One entry per page (`null` for an empty page): the board's `id` (the game's career id: gods 1-6, professions god × 10 + 1-4), the chosen `core` talents' ids, and each allocated talent as `[column, row, id]`. The prism's and Inverse Image's own cells and the cells an Inverse Image mirrors are left out. With Prophecy of Revelation, the fourth page's Legendary Medium talents are their Prophecy versions, whose ids end `01`. |
| `slates` | One entry per slate, in the build's order: `talents`, the ids of a god slate's or Nether King's Divinity's `fixed` then `branded` talents, or of a legendary slate's `mods` then a Pedigree of Gods' `core_talents`. A Sparks slate copies its neighbours' and is `null`. |
| `items` | Each worn item: its `slot`, its `base` id and, for a legendary, its `legendary` id. A crafted or Vorax item also has `prefixes` and `suffixes`, one id per affix in the order of its `craft` block. A legendary also has `lines`, one id per line of the item's `lines`. From the release after 0.12.5, `sections` (below). |

**Where each item line comes from: `sections`.** One `{"section", "at"}` per line of the item's `lines`, in the same
order, so a reader can place every line without matching text:

| `section` | The line is | `at` |
|---|---|---|
| `base` | the base type's own line (`gear_types.json` bases' `lines`), e.g. a weapon's damage, Critical Strike Rating and Attack Speed | the base type's line |
| `base_affix` | a base affix | its place in `craft.base_affixes` |
| `prefix`, `suffix` | a crafted or Vorax affix | its place in `craft.prefixes` / `craft.suffixes` |
| `graft` | a Vorax limb's Organ Graft | its place in `craft.organ.lines` |
| `implicit` | a legendary's implicit (its base's line) | its place among them |
| `legendary` | a legendary's fixed line | its place in `craft.legendary.lines` |
| `choice` | a legendary's random line | its place in `craft.legendary.choices` |
| `mutation`, `aember` | a Mutation's or First Aember's Corrosion Base line | 0 / its place in `craft.legendary.aember` |
| `blending`, `tower` | the Blending or TOWER Sequence line | 0 |

An affix that makes several lines (`" \| "` in its text) gives each the same entry. `sections` is `null` for an item
the app cannot place: one with no `craft` block, or whose `lines` are not what the app's Crafter makes of its `craft`
block (edited by hand or by another tool).

A weapon's base lines stay out of `craft.base_affixes`, and `values` keeps one number per range of the affix's text:
both are what the app reads back when it opens the item (base affixes are the ones rolled on the item; a fixed-number
affix such as T8 "Adds 2 - 2 Cold Damage to the gear" has no range, so no values). `sections` places those lines.

**Gear affix ids.** A crafted affix's id is its `family` × 100 + its tier, with T0+ as 80 (`140320602` is family
1403206 at T2); tlidb's ids follow this for 9,718 of its 9,731 gear affix rows, and the game log writes the same ids.
A legendary line's id is the one line on tlidb's page for that legendary whose text the line fits, with its rolls
inside the line's ranges; `null` when no line or several fit (a random line tlidb gives no id for, a lower tier).
Base affixes, corrosion, TOWER Sequence and Blending lines have no ids here yet.

Hero Memory affixes and Prism lines have no ids here yet: one text has several ids, so a text alone cannot pick one.

Talent ids: `<board><column+1, 2 digits><row+1, 2 digits>00` for a grid talent (`01` for a Prophecy version),
`<board>00<tier><option>00` for a core talent (tier by the points it needs, option in tlidb's order); tlidb's
board pages give the same ids.

The build JSON's fields, which ones the calculation reads, and what a writer must fill in are in
[build-format.md](build-format.md). Readers should ignore fields they do not know; a writer should keep any
fields it does not change.

## A ready-made library

For JavaScript and TypeScript, use [`@gdefiled/tob1`](https://www.npmjs.com/package/@gdefiled/tob1)
(`npm install @gdefiled/tob1`; source in [`tools/tob1-js`](../tools/tob1-js/)). It reads codes as strictly as the
app by default, and as 0.10.0 did with `{ compat: "0.10.0" }`. Its conformance set,
`tools/tob1-js/conformance/share-codes.json`, gives each test code with the result both versions of the app give.
`python tools/tob1-js/conformance/run.py mymodule:decode` checks any Python decoder against it.

The short decoders below show the format; use them where adding a package is not worth it.

## Python

```python
import base64, json, struct, zlib

TAG = "TOB1:"
MAX_JSON = 16 * 1024 * 1024  # refuse anything larger

def decode(code: str) -> dict:
    code = "".join(code.split())
    if not code.startswith(TAG):
        raise ValueError("not a TOB1 share code")
    body = code[len(TAG):]
    raw = base64.urlsafe_b64decode(body + "=" * (-len(body) % 4))
    (size,) = struct.unpack(">I", raw[:4])
    if size > MAX_JSON:
        raise ValueError("build too large")
    text = zlib.decompressobj().decompress(raw[4:], MAX_JSON)
    if len(text) != size:
        raise ValueError("length does not match")
    build = json.loads(text.decode("utf-8"))
    if not isinstance(build, dict):
        raise ValueError("not a build")
    return build

def encode(build: dict) -> str:
    text = json.dumps(build, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    raw = struct.pack(">I", len(text)) + zlib.compress(text, 9)
    return TAG + base64.urlsafe_b64encode(raw).decode("ascii").rstrip("=")
```

## JavaScript (browser)

```js
const TAG = "TOB1:";
const MAX_JSON = 16 * 1024 * 1024;

function fromB64Url(s) {
  s = s.replace(/-/g, "+").replace(/_/g, "/");
  s += "=".repeat((4 - (s.length % 4)) % 4);
  return Uint8Array.from(atob(s), (c) => c.charCodeAt(0));
}

function toB64Url(bytes) {
  let s = "";
  for (let i = 0; i < bytes.length; i += 0x8000) s += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
  return btoa(s).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
}

async function pipe(bytes, stream) {
  const out = new Response(new Blob([bytes]).stream().pipeThrough(stream));
  return new Uint8Array(await out.arrayBuffer());
}

export async function decodeBuild(code) {
  code = code.replace(/\s+/g, "");
  if (!code.startsWith(TAG)) throw new Error("not a TOB1 share code");
  const raw = fromB64Url(code.slice(TAG.length));
  const size = new DataView(raw.buffer).getUint32(0, false);
  if (size > MAX_JSON) throw new Error("build too large");
  const text = await pipe(raw.subarray(4), new DecompressionStream("deflate")); // "deflate" = zlib format
  if (text.length !== size) throw new Error("length does not match");
  const build = JSON.parse(new TextDecoder().decode(text));
  if (typeof build !== "object" || build === null || Array.isArray(build)) throw new Error("not a build");
  return build;
}

export async function encodeBuild(build) {
  const text = new TextEncoder().encode(JSON.stringify(build));
  const packed = await pipe(text, new CompressionStream("deflate"));
  const raw = new Uint8Array(4 + packed.length);
  new DataView(raw.buffer).setUint32(0, text.length, false);
  raw.set(packed, 4);
  return TAG + toB64Url(raw);
}
```

In Node, `zlib.inflateSync` / `zlib.deflateSync(text, { level: 9 })` and
`Buffer.from(s, "base64url")` / `buf.toString("base64url")` do the same work.
