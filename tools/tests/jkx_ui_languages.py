#!/usr/bin/env python3
"""Audit staged JKX retained menu/HUD keys, fallback faces and label advances.

Run after staging both titles. Widths are static risk indicators, before runtime
fitting, wrapping and state substitutions. Use the report to select live checks.
"""
from __future__ import annotations

import argparse
from collections import defaultdict
from contextlib import ExitStack
from functools import lru_cache
import json
from pathlib import Path
import re
import struct
import unicodedata
import zipfile

from ttf_font_integrity import Font

ROOT = Path(__file__).resolve().parents[2]
KEY = re.compile(r"#str_\d+")
ENTRY = re.compile(r'^\s*"(#str_\d+)"\s+"((?:[^"\\\r\n]|\\.)*)"', re.M)
BANK = re.compile(r"strings/([a-z]+)_(.+)\.lang$")
DOCS = ("guis/menu/", "guis/hud/", "guis/loading/")
ADVANCED = {"guis/menu/settings/game.rui", "guis/menu/touch/game.rui"}
ARENA = {f"guis/menu/{layout}{page}.rui" for layout in ("", "touch/")
         for page in ("createserver", "joingame", "multiplayer", "mp_welcome", "connect")}
# framework/jkx/Host.inl publishes these banks by row and selected title.
# None of the numeric fields, mastery ranks or advanced option pairs are
# guaranteed to appear as literal keys in the host documents.
HOST_BANKS = (
    (90000565, 90000569), (90000581, 90000588), (90069612, 90069617),
    (90070908, 90070957), (90071100, 90071110),
    (91205138, 91205142), (91205154, 91205161), (91209613, 91209618),
    (91210909, 91210912), (91210915, 91210965), (91211100, 91211112),
)


def mounted(stage, stack):
    files = {}
    for folder in ("baseoq4", "jkx"):
        root = stage / folder
        prefixes = ("fonts/", "strings/") + (DOCS if folder == "jkx" else ())
        for pack in sorted(root.glob("*.pk4")):
            archive = stack.enter_context(zipfile.ZipFile(pack))
            for name in archive.namelist():
                if name.startswith(prefixes) and name.endswith((".ttf", ".lang", ".rui")):
                    files[name] = zipfile.Path(archive, name)
        for prefix in prefixes:
            for path in (root / prefix).rglob("*"):
                if path.suffix in (".ttf", ".lang", ".rui"):
                    files[path.relative_to(root).as_posix()] = path
    return files


def dictionary(files):
    banks = defaultdict(dict)
    for name, path in sorted(files.items()):
        m = BANK.fullmatch(name)
        if not m or m[2].endswith("_captions"):
            continue
        data = path.read_bytes()
        try:
            text = data.decode("utf-8-sig")
        except UnicodeDecodeError:
            # Converted western Outcast string banks retain their legacy encoding.
            if m[1] not in ("french", "german", "spanish") or m[2].startswith("jk3") or m[2] == "jkx":
                raise
            text = data.decode("cp1252")
        for key, value in ENTRY.findall(text):
            banks[m[1]][key] = re.sub(r'\\([nrt"\\])', lambda s: json.loads('"' + s[0] + '"'), value)
    return banks


def labels(node, name, bound, face="marine", size=16, header_box=None):
    props = node.get("properties", {})
    face = props.get("font-family", {}).get("value", face)
    size = props.get("font-size", {}).get("value", size)
    value = props.get("text", {}).get("value")
    if isinstance(value, str) and KEY.fullmatch(value):
        width = props.get("width", {})
        height = props.get("height", {})
        dynamic = bound.get(node["id"], set())
        visible = props.get("display", {}).get("value") != "none" and "text" not in dynamic
        single = (props.get("white-space", {}).get("value") == "nowrap"
                  or (height.get("unit") == "dp" and height["value"] < 2 * size))
        fixed = single and width.get("unit") == "dp" and not dynamic.intersection(("width", "font-size"))
        budget = width.get("value") if fixed else None
        lines = 1
        if header_box and not fixed:
            budget, height_dp = header_box
            line = props.get("line-height", {})
            if not single and line.get("unit") == "dp" and line["value"] > 0:
                lines = max(1, int(height_dp / line["value"]))
        yield name, node["id"], face, value, size, budget, visible, lines
    # ValueControlView replaces the template value with a number or choice.
    # Keep the template key in the glyph audit but skip its width estimate.
    control = node.get("control", {})
    slot = control.get("parts", {}).get("value")
    if slot and control.get("role") in ("choice", "slider"):
        bound[slot].add("text")
    # Desktop Advanced captions fill the header column before responsive fitting.
    header = props.get("width", {})
    is_header = (name == "guis/menu/settings/game.rui" and node["id"].endswith("-head")
                 and header.get("unit") == "dp")
    for child in node.get("children", ()):
        column = None
        if is_header and child["id"].endswith("-label"):
            height = props.get("height", {})
            column = (header["value"], height["value"] if height.get("unit") == "dp" else 0)
        yield from labels(child, name, bound, face, size, column)


def indexed_labels(node):
    # Tooltips also contain semicolons. Only indexed choices use them as separators.
    for option in node.get("control", {}).get("options", ()):
        if "labelIndex" in option:
            yield option["label"]
    for child in node.get("children", ()):
        yield from indexed_labels(child)


def inventory(files):
    keys, boxes, choices = defaultdict(set), [], set()
    for name, path in sorted(files.items()):
        if not name.startswith(DOCS) or not name.endswith(".rui"):
            continue
        text = path.read_bytes().decode("utf-8-sig")
        # Also capture control options, tooltips, prompts and initial state.
        for key in KEY.findall(text):
            keys[key].add(name)
        doc = json.loads(text[text.index("{"):])
        choices.update(indexed_labels(doc["root"]))
        bound = defaultdict(set)
        for binding in doc.get("bindings", ()):
            bound[binding.get("node")].add(binding.get("property"))
        boxes.extend(labels(doc["root"], name, bound))
    if not all(any(box[0].startswith(prefix) for box in boxes) for prefix in DOCS):
        raise ValueError("Missing staged JKX menu, HUD or loading labels")
    # Common.cpp supplies the phase names after initialization.rui loads.
    # RetainedUI_DrawInitialization maps these six messages to steps 1–6.
    # KeysFromBindingForMenu supplies unbound rows outside the document.
    keys["#str_07133"].update(("guis/menu/settings/controls.rui", "guis/menu/touch/controls.rui"))
    for phase in range(104346, 104352):
        keys[f"#str_{phase}"].add("guis/loading/initialization.rui")
    # Session_PublishRetainedStorage supplies storage and VR profile modes.
    # Folder, cache and VR profile commands emit their own result messages.
    for key in (234207, 234208, 234209, 234224, 234225, 234226, 234245, 234246, 234248, 234249, 234250):
        keys[f"#str_{key}"].update(ADVANCED)
    # ArenaModeChoices serves both host and browser. ArenaBrowser, ArenaJoin,
    # CampaignPlay and Connection consume different banks for each title.
    modes = ((90069603, 90069607), (90069609, 90069610), (91209603, 91209603), (91209606, 91209610))
    for page, ranges in (
            ("createserver", HOST_BANKS + modes),
            ("joingame", modes + ((41502, 41502), (231299, 231299), (90070958, 90070981), (91210966, 91210989),
                                  (90071000, 90071037), (91211000, 91211037))),
            ("multiplayer", ((90071200, 90071223), (91211200, 91211223), (91211300, 91211311))),
            ("connect", ((90071500, 90071506), (91211500, 91211506)))):
        consumers = [name for name in ARENA if name.endswith(f"/{page}.rui") and name in files]
        if not consumers:
            raise ValueError(f"Missing staged arena page {page}")
        for first, last in ranges:
            for key in range(first, last + 1):
                keys[f"#str_{key}"].update(consumers)
    return keys, boxes, choices


def glyph_measure(files):
    @lru_cache(None)
    def face(name):
        font = Font(files[name])
        count = struct.unpack_from(">H", font.data, font.tables[b"hhea"][0] + 34)[0]
        advances = [struct.unpack_from(">H", font.data, font.tables[b"hmtx"][0] + i*4)[0]
                    / font.units_per_em for i in range(count)]
        return font, advances

    @lru_cache(None)
    def measure(language, family, char):
        # RetainedUI::GetFontMetrics, FindFace and GetRetainedFontGlyph.
        primary = f"fonts/{language}/{family}.ttf"
        if primary not in files:
            primary = f"fonts/{family}.ttf"
        if primary not in files:
            raise ValueError(f"Missing primary face {primary}")
        candidates = [primary]
        if ord(char) >= 128:
            candidates.extend((f"fonts/{language}/lowpixel.ttf", "fonts/lowpixel.ttf",
                               "fonts/korean/lowpixel.ttf", "fonts/japanese/lowpixel.ttf",
                               "fonts/chinese/lowpixel.ttf"))
        for name in candidates:
            if name in files:
                font, advances = face(name)
                gid = font.cmap.get(ord(char))
                if gid:
                    box = font.glyph_box(gid)
                    if not char.isspace() and (not box or not box[0] or box[1] >= box[3] or box[2] >= box[4]):
                        return None, 0
                    return name, advances[min(gid, len(advances)-1)]
        return None, 0
    return measure


def lookup(table, key):
    # idLangDict::GetString retries legacy five-digit identifiers with a leading 1.
    if key not in table and len(key) == 10:
        key = "#str_1" + key[5:]
    return table.get(key, "").strip()


def audit(language, banks, keys, boxes, choices, measure):
    english, local = banks["english"], banks[language]
    missing, fallback, malformed, advanced_fallback = [], [], [], []
    arena_fallback = []
    absent, used = defaultdict(set), defaultdict(set)
    widths, risky = [], []
    values = {}
    for key in sorted(keys):
        text = lookup(local, key)
        if not text:
            text = lookup(english, key)
            (fallback if text else missing).append(key)
            if text and ADVANCED.intersection(keys[key]):
                advanced_fallback.append(key)
            if text and ARENA.intersection(keys[key]):
                arena_fallback.append(key)
        if "\ufffd" in text or KEY.search(text):
            malformed.append(key)
        else:
            # One missing separator silently changes every subsequent
            # choice index. Result notices also carry printf arguments.
            base = lookup(english, key)
            invalid_list = key in choices and (
                base.count(";") != text.count(";") or not all(part.strip() for part in text.split(";"))
            )
            # ArenaJoin also accepts Outcast Spanish's explicit plural ending.
            pattern = text.replace("%es", "%s", 1) if key == "#str_90070981" and language == "spanish" else text
            if invalid_list or re.findall(r"%[sid]", base) != re.findall(r"%[sid]", pattern):
                malformed.append(key)
        values[key] = text

    @lru_cache(None)
    def advance(key, family):
        widest = 0
        for line in values[key].splitlines():
            width = 0
            for char in line:
                if unicodedata.category(char) in ("Cc", "Cf"):
                    continue
                name, amount = measure(language, family, char)
                if name is None:
                    absent[f"U+{ord(char):04X}"].add(key)
                else:
                    used[name].add(char)
                width += amount
            widest = max(widest, width)
        return widest

    def fits_two_lines(label, family, size, width):
        # Only count an explicit space as a safe wrapping opportunity.
        # Leave unbreakable terms and uncertain fits for live inspection.
        if len(label.splitlines()) != 1:
            return False
        lengths = [measure(language, family, char)[1] * size for char in label]
        left, right = 0, sum(lengths)
        for char, length in zip(label, lengths):
            right -= length
            if char == " " and max(left, right) <= width:
                return True
            left += length
        return False

    wrapped = []
    for doc, node, family, key, size, width, visible, lines in boxes:
        pixels = advance(key, family) * size
        if not visible:
            continue
        item = dict(key=key, document=doc, node=node, face=family, label=values[key],
                    advance=round(pixels, 1), width=width)
        widths.append(item)
        if width and pixels > width:
            if lines >= 2 and fits_two_lines(values[key], family, size, width):
                wrapped.append(item)
            else:
                risky.append(item)
    # State-bound labels, options and accessibility metadata have no static box.
    # Probe the default face, including its non-ASCII fallback chain.
    for key in sorted(keys.keys() - {box[3] for box in boxes}):
        advance(key, "marine")
    # Native state also supplies localized strings by index. Probe the actual
    # local JKX banks without asserting every retail ID is used by a document.
    dynamic = 0
    for key, text in sorted(local.items()):
        if key.startswith("#str_9") and key not in values:
            values[key] = text
            advance(key, "marine")
            dynamic += 1
    return dict(unresolved=missing, english_fallback=fallback, advanced_fallback=advanced_fallback,
                arena_fallback=arena_fallback, malformed=malformed,
                additional_bank_entries=dynamic,
                missing_glyphs={k: sorted(v) for k, v in sorted(absent.items())},
                unique_glyphs={k: len(v) for k, v in sorted(used.items())},
                longest={area: sorted((x for x in widths if x["document"].startswith(area)),
                                      key=lambda x: -x["advance"])[:10] for area in DOCS},
                two_line_fits=wrapped,
                width_risks=sorted(risky, key=lambda x: x["advance"]-x["width"], reverse=True))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", type=Path, default=ROOT / ".install")
    parser.add_argument("--report", type=Path, default=ROOT / ".tmp/jkx/ui-languages.json")
    parser.add_argument("--strict", action=argparse.BooleanOptionalAction, default=True,
                        help="fail English fallback across all documents (default)")
    args = parser.parse_args()
    languages = sorted(p.name.removesuffix("_jkx.lang") for p in (ROOT / "content/jkx/strings").glob("*_jkx.lang"))
    failed = False
    with ExitStack() as stack:
        files = mounted(args.stage, stack)
        banks = dictionary(files)
        keys, boxes, choices = inventory(files)
        measure = glyph_measure(files)
        report = dict(keys={key: sorted(keys[key]) for key in sorted(keys)}, boxes=len(boxes), languages={})
        print(f"{len(keys)} keys, {len(boxes)} label references, {len(languages)} languages")
        print("Language    Missing English Malformed Glyphs WidthRisks TwoLine Widest(dp)")
        for lang in languages:
            if not banks.get(lang) or f"strings/{lang}_jkx.lang" not in files:
                raise ValueError(f"Missing staged {lang} JKX language bank")
            row = audit(lang, banks, keys, boxes, choices, measure)
            report["languages"][lang] = row
            counts = [len(row[k]) for k in ("unresolved", "english_fallback", "malformed", "missing_glyphs", "width_risks")]
            widest = max(item["advance"] for group in row["longest"].values() for item in group)
            print(f"{lang:11} " + " ".join(f"{n:7}" for n in counts) + f" {len(row['two_line_fits']):7} {widest:10.1f}")
            if row["advanced_fallback"]:
                print(f"{lang} Advanced Options missing local entries: {row['advanced_fallback'][:10]}")
                failed = True
            if row["arena_fallback"]:
                print(f"{lang} MP menus missing local entries: {row['arena_fallback'][:10]}")
                failed = True
            failed |= bool(counts[0]) or any(counts[2:4]) or (args.strict and bool(counts[1]))
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(args.report)
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
