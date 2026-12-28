# Copyright (C) 2026 JKX
"""Validate and stage native Academy HUD outputs without rewriting assets."""
from hashlib import sha256
import json
import re


def publish(base, run, profile, runtime, receipt, promote):
    outputs = ["def/jk3_classic.def", "sound/jk3_classic.sndshd"]
    outputs.extend(f"strings/{lang}_jk3_classic.lang" for lang in ("english", "french", "german", "spanish"))
    results = ["def/jk3_credits.def", "sound/jk3_credits.sndshd", "materials/jk3/items.mtr"]
    results.extend(f"strings/{lang}_jk3_results.lang" for lang in ("english", "french", "german", "spanish"))
    outputs.extend(results)
    border = "materials/jk3/view_border.mtr"
    outputs.append(border)
    hit = "materials/jk3/hit_feedback.mtr"
    body = "materials/jk3/body_effects.mtr"
    outputs.extend((hit, body))
    installed = runtime / "jkx"
    scratch = profile / "jkx"
    previous = json.loads(receipt.read_text()) if receipt.is_file() else {}
    samples = {
        "sound/jk3_classic.sndshd": {"sound/jk3/interface/sub_select.wav", "sound/jk3/weapons/change.wav",
                                     "sound/jk3/weapons/force/noforce.wav"},
        "sound/jk3_credits.sndshd": {"sound/jk3/music/endcredits.wav", "sound/jk3/music/vjun3/vjun3_explore.wav"},
    }
    material = "materials/jk3/classic.mtr"
    selector = [f"strings/{language}_jk3_selector.lang" for language in ("english", "french", "german", "spanish")]
    targeting = "materials/jk3/targeting.mtr"
    portraits = "materials/jk3/portraits.mtr"
    cues = "sound/jk3_targeting.sndshd"
    # Older stages recorded these native exports separately. Adopt only
    # declarations from this batch, retaining the current receipt on refresh.
    for stem, declarations in (("jk3-targeting", (targeting, cues)),
                               ("jk3-portraits", (portraits, "def/jk3mp_portraits.def")),
                               ("jk3-h18", results)):
        legacy = receipt.with_name(stem + ".json")
        if legacy.is_file():
            digests = json.loads(legacy.read_text(encoding="utf-8"))
            for key in declarations:
                if key in digests and (installed / key).exists():
                    previous.setdefault(key, digests[key])
    for suffix in ("hit-feedback", "body-effects"):
        feedback = receipt.with_name(f"jk3-{suffix}.json")
        if feedback.exists():
            previous.update(json.loads(feedback.read_text(encoding="utf-8")))
    for key in [material, targeting, portraits, "def/jk3mp_portraits.def", cues, *outputs, *selector]:
        path = installed / key
        if path.is_symlink() or (path.exists() and sha256(path.read_bytes()).hexdigest() != previous.get(key)):
            raise FileExistsError(path)
        if (scratch / key).exists():
            raise FileExistsError(scratch / key)
    log = run("academy-hud", ["+jkxQ3Convert", "--title", "jk3", "jk3-classic-hud", str(base), "+quit"])
    if "Academy Classic HUD exported" not in log:
        raise RuntimeError("Academy HUD extraction failed")
    paths = re.findall(r"^map (textures/[^\s]+)", (scratch / material).read_text(), re.M)
    media = re.findall(r"^jk3/classic/\w+", (scratch / material).read_text(), re.M)
    if len(media) != len(paths) or len(media) != len(set(media)):
        raise ValueError("Invalid Academy HUD material declarations")
    declaration = (scratch / outputs[0]).read_text(encoding="utf-8")
    if re.findall(r'^"mtr_hud\d+" "([^"]+)"', declaration, re.M) != media:
        raise ValueError("Academy HUD material bindings do not match the exported images")
    if len(paths) < 70:
        raise ValueError("Incomplete HUD dependency list")
    keys = [material, targeting, portraits, "def/jk3mp_portraits.def", cues, *outputs, *selector]
    for sheet in (targeting, portraits, border, hit, body):
        paths.extend(re.findall(r"^map (textures/\S+)", (scratch / sheet).read_text(), re.M))
    samples[cues] = {f"sound/jk3/{folder}/{cue}.wav"
                     for folder in ("weapons/rocket", "vehicles/weapons/common") for cue in ("tick", "lock")}
    paths.extend(re.findall(r"^map (textures/\S+)", (scratch / "materials/jk3/items.mtr").read_text(), re.M))
    for sheet, expected in samples.items():
        declared = re.findall(r"^sound/jk3/\S+\.wav$", (scratch / sheet).read_text(), re.M)
        if set(declared) != expected or len(declared) != len(expected):
            raise ValueError(f"Unexpected Academy audio bindings in {sheet}")
        paths.extend(declared)
    for key in set(paths):
        if (scratch / key).is_file() and not (installed / key).exists():
            if key.startswith(("textures/jk3/", "textures/jkx/", "sound/jk3/")):
                keys.append(key)
        elif not (installed / key).is_file():
            raise FileNotFoundError(key)
    promote(scratch, installed, keys, previous, receipt)
    print(f"Academy HUD with {len(paths)} images and localized labels")
