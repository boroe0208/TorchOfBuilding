"""Pictures tlidb lacks, from TLI Companion's data API (https://tlicompanion.com/data).

tlidb shows no picture for the core talents an Ethereal Prism puts in (Fiery Fantasy, Unmatched Valor, ...): their
pages carry only the prism's own. TLI Companion's search links one for each. Its values are CC0; its names and
icons are the game's art (© XD Inc.), so the pictures go to data/icons (gitignored) like tlidb's.

    python tlicompanion_icons.py

reads the replacement core talents from data/json/prisms.json, skips those images.json already has a picture for,
looks each one up in TLI Companion's search, saves its icon as data/icons/talents/<file>.png and lists them in
data/json/images_tlicompanion.json (same layout as images.json; the app reads both). Files already saved are
skipped. Rerun when tlidb adds prisms (TLI Companion's /api/data/v1/changes says when its tables move).
"""
import json
import time
from io import BytesIO
from pathlib import Path

import requests
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
JSON_DIR = ROOT / "data" / "json"
ICON_DIR = ROOT / "data" / "icons"
API = "https://tlicompanion.com/api/data/v1"
USER_AGENT = "TorchOfBuilding-scraper/0.1 (offline TLI build planner; polite, cached)"
DELAY = 1.0   # seconds between requests


def main() -> None:
    prisms = json.loads((JSON_DIR / "prisms.json").read_text(encoding="utf-8"))
    entries = prisms if isinstance(prisms, list) else [e for v in prisms.values() if isinstance(v, list) for e in v]
    wanted = list(dict.fromkeys(e["core"] for e in entries if isinstance(e, dict) and e.get("core")))
    have = {e["name"] for e in json.loads((JSON_DIR / "images.json").read_text(encoding="utf-8")).get("core_talents", [])}
    wanted = [name for name in wanted if name not in have]

    session = requests.Session()
    session.headers["User-Agent"] = USER_AGENT
    out, missing = [], []
    for name in wanted:
        time.sleep(DELAY)
        found = session.get(f"{API}/search", params={"q": name}, timeout=30).json()
        row = next((r for r in found.get("results", []) if r.get("table") == "talents" and r.get("name") == name), None)
        url = row.get("icon") if row else None
        if not url:
            missing.append(name)
            continue
        file = url.rsplit("/", 1)[-1].rsplit(".", 1)[0] + ".png"
        path = ICON_DIR / "talents" / file
        if not path.exists():
            time.sleep(DELAY)
            resp = session.get(url, timeout=30)
            resp.raise_for_status()
            path.parent.mkdir(parents=True, exist_ok=True)
            Image.open(BytesIO(resp.content)).convert("RGBA").save(path)
        out.append({"board": "Ethereal_Prism", "name": name, "image": f"talents/{file}"})
        print(f"{name} -> talents/{file}")

    index = {"source": "TLI Companion data API (" + API + "/search); icons (c) XD Inc., kept out of git",
             "core_talents": out}
    (JSON_DIR / "images_tlicompanion.json").write_text(json.dumps(index, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"{len(out)} pictures -> data/json/images_tlicompanion.json")
    if missing:
        print("No picture on TLI Companion for: " + ", ".join(missing))


if __name__ == "__main__":
    main()
