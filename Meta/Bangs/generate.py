#!/usr/bin/env python3
"""Generate BangCatalog.inc from the MIT-licensed Kagi data/bangs.json.

Clone https://github.com/kagisearch/bangs and pass its data/bangs.json.
Only ordinary fixed-host HTTP(S) templates are supported. Regex and format
flags need additional semantics and are deliberately not silently approximated.
"""
import json
import sys
from pathlib import Path
from urllib.parse import urlsplit

def literal(value):
    return json.dumps(value, ensure_ascii=False) + "sv"

def main():
    rows = {}
    dataset = json.loads(Path(sys.argv[1]).read_text())
    for entry in dataset:
        if entry.get("x") or entry.get("fmt"):
            continue
        template = entry.get("u", "").replace("{{{s}}}", "%s")
        try:
            parsed = urlsplit(template)
            if parsed.scheme not in ("https", "http") or not parsed.hostname or parsed.username or parsed.password or "%s" in parsed.netloc:
                continue
        except ValueError:
            continue
        home = f"{parsed.scheme}://{parsed.netloc}/"
        for trigger in [entry["t"], *entry.get("ts", [])]:
            keyword = "!" + trigger.lower()
            if not trigger or any(ch.isspace() or ord(ch) < 32 for ch in keyword):
                continue
            rows.setdefault(keyword, (template, home))
    # Popular shortcuts from Helium's vocabulary not present in the general Kagi catalog.
    rows.setdefault("!cgpt", ("https://chatgpt.com/?q=%s", "https://chatgpt.com/"))
    rows.setdefault("!chatgpt", rows["!cgpt"])
    rows.setdefault("!w", ("https://en.wikipedia.org/w/index.php?search=%s", "https://en.wikipedia.org/"))
    rows.setdefault("!r", ("https://www.reddit.com/search/?q=%s", "https://www.reddit.com/"))
    out = Path(__file__).resolve().parents[2] / "Libraries/LibWebView/BangCatalog.inc"
    with out.open("w") as file:
        file.write("// Generated from Kagi Bangs (MIT); see Meta/Bangs/LICENSE and README.md.\n")
        for key, (template, home) in sorted(rows.items(), key=lambda item: item[0].encode()):
            file.write("    { " + ", ".join(map(literal, (key, template, home))) + " },\n")
    print(f"{len(rows)} bang triggers")

if __name__ == "__main__":
    main()
