# Copyright (C) 2026 JKX
"""Cold native interface export and loose/PK4 lookup, without a map or installer run."""

import argparse
from collections import Counter
import csv
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile

from jkx_ui_origins import CONNECT, STAGE, TRACE, WINDOWS_SERVER
from inventory_jkx_pk3 import CLIENT, SCRATCH, native_run, resolved_root
from convert_kejim_campaign import arena_text_outputs


def check_control_art(title, controls, hud):
    """Keep the original animated panels while retiring flat control images."""
    declarations = set(controls.splitlines())
    for leaf in ("slider", "sliderthumb", "menu_buttonback", "menu_blendbox"):
        if f"{title}/controls/{leaf}" in declarations:
            raise ValueError(f"{title} re-exported retired control {leaf}")
    for leaf in ("menu_buttonback", "menu_blendbox"):
        if f"{title}/controls/{leaf}2" not in declarations:
            raise ValueError(f"{title} dropped the distinct {leaf}2 control")
        name = f"{title}/hud/player/{leaf}"
        panel = hud.partition(name + "\n")[2].partition("\n}\n}")[0]
        if "blend add" not in panel or panel.count("scroll time") != 4:
            raise ValueError(f"Missing animated base or noise stages for {name}")


def outcast_loading(asset):
    """Keep opening text, completion stats and level art available before any BSP export."""
    controls = asset("materials/jk2/controls.mtr").read_text(encoding="utf-8")
    samples = []
    for key, image in (("levelshots/kejim_post", "levelshots/kejim_post"),
                       ("levelshots/pit", "levelshots/pit"), ("unknownmap", "menu/art/unknownmap")):
        path = f"textures/jk2/{image}.jpg"
        block = controls.partition(f"jk2/controls/{key}\n")[2].partition("\n}\n}")[0]
        if f"map {path}" not in block.splitlines():
            raise ValueError(f"Loading material {key} must reference {path}")
        samples.append(path)
    for path, ids in (("strings/english_jkx_objectives.lang", (90067055,)),
                      ("strings/english_jk2_results.lang", range(90067103, 90067126))):
        labels = set(re.findall(rb'"#str_(\d+)"\s+"[^"]+"', asset(path).read_bytes()))
        for key in ids:
            if str(key).encode() not in labels:
                raise ValueError(f"Missing #str_{key} in {path}")
        samples.append(path)
    return samples


def export(q4, base, title, profile):
    cache = profile / "cache"
    cache.mkdir(parents=True)
    commands = ["menu-audit", "arena-text"]
    if title == "jk2":
        commands.append("jk2-classic-datapad")
    commands.append(f"{title}-classic-hud")
    args = ["+set", "jkx_worker", "1", "+set", "s_noSound", "1"]
    for command in commands:
        args.extend(("+jkxQ3Convert", "--title", title, command, str(base)))
    if title == "jk2":
        args.extend(("+jkxQ3Convert", "--title", title, "jk2-objectives", str(base), "--batch"))
    output = native_run(CLIENT, STAGE, q4, profile, cache, title, args, 300, render_api="vulkan")
    for line in output.splitlines():
        if "jkxQ3Convert:" in line and ("WARNING" in line or "arena text" in line):
            print(line[:260], flush=True)
    if re.search(r"extra commands were ignored|(?:FATAL )?ERROR:", output, re.I):
        raise RuntimeError(output[-3000:])
    game = profile / "jkx"
    batch = game / "q3campaign"
    if (game / "maps").exists() or (batch / "maps").exists():
        raise ValueError(f"{title} UI export unexpectedly produced maps")
    report = game / f"q3convert/{title}-menu-dependencies.tsv"
    rows = list(csv.DictReader(report.read_text(encoding="utf-8").splitlines(), delimiter="\t", quoting=csv.QUOTE_NONE))
    menus = {row["consumer"] for row in rows}
    print(title, len(menus), "consumers", dict(Counter(row["status"] for row in rows)), flush=True)
    if any(not row["archive"] or not row["consumer"] or not row["status"] for row in rows):
        raise ValueError(f"Incomplete dependency trace in {report}")
    missing = {row["request"] for row in rows if row["status"] == "missing"}
    print(title, "unresolved", sorted(missing), flush=True)
    for row in rows:
        if row["status"] in {"missing", "ambiguous"} and row["consumer"].endswith("/main.menu"):
            raise ValueError(f"Unresolved home dependency {row}")
    mp = "jk2mp" if title == "jk2" else "jamp"
    for name in ("ui/main.menu", f"ui/{mp}/main.menu"):
        if name not in menus:
            raise ValueError(f"{name} missing from {report}")

    def asset(name):
        paths = [root / name for root in (batch, game) if (root / name).is_file()]
        if len(paths) != 1 or not paths[0].stat().st_size:
            raise ValueError(f"{name} must have one nonempty output, found {paths}")
        return paths[0]

    music = "mp/duel" if title == "jk2" else "t2_dpred/impbaseb_action"
    wave = f"sound/{title}/music/{music}.wav"
    shader = f"sound/{title}mp_menu_music.sndshd"
    if wave not in asset(shader).read_text(encoding="utf-8"):
        raise ValueError(f"{shader} missing {wave}")
    defs = f"def/{title}mp_hud_text.def"
    if title == "jk3" and "jk3/hud/aurabesh" not in asset(defs).read_text(encoding="utf-8"):
        raise ValueError(f"Missing Aurabesh font in {defs}")
    campaign, arena = ("kejim_post", "ffa_raven") if title == "jk2" else ("yavin1b", "mp/ffa2")
    files = [
        defs, shader, wave,
        f"textures/{title}/levelshots/{arena}.jpg", f"def/{title}/controls.def",
        f"materials/{title}/controls.mtr", f"strings/english_{title}_controls.lang",
        f"materials/{title}/hud_text.mtr", f"textures/{title}/fonts/ergoec.tga",
        f"sound/{title}/interface/button1.wav", f"def/{title}_credits.def",
        "def/classic_datapad_text.def" if title == "jk2" else "strings/english_jk3_classic.lang",
    ]
    if title == "jk3":
        files += ["textures/jk3/fonts/aurabesh.png", f"textures/{title}/levelshots/{campaign}.jpg"]
        refs = re.findall(rb'"siege_[A-Za-z0-9_]+"\s+"(#str_9115\d{4})"', asset(defs).read_bytes())
        if not refs or len(set(refs)) != len(refs):
            raise ValueError("Missing or repeated Academy Siege references")
        for language in ("english", "french", "german", "spanish"):
            path = f"strings/{language}_jk3mp_targets.lang"
            translated = re.findall(rb'"(#str_\d+)"\s+"[^"\r\n]+', asset(path).read_bytes())
            if Counter(refs) != Counter(translated):
                raise ValueError(f"Unresolved Siege locations or announcements in {path}")
            files.append(path)
    else:
        files += outcast_loading(asset)
        credit = "sound/jk2_credit_music.sndshd"
        track = "sound/jk2/music/cairn_bay/impbasee_action.wav"
        if track not in asset(credit).read_text(encoding="utf-8"):
            raise ValueError(f"{credit} missing {track}")
        files += [credit, track, "sound/jk2_menu_music.sndshd", "models/jk2/map_objects/bespin/jk2logo.lwo"]
    required = arena_text_outputs(title)
    absent = [key for key in required if not (batch / key).is_file() and not (game / key).is_file()]
    if absent:
        raise ValueError(f"Missing {len(absent)} catalog outputs for {title}: {absent[:10]}")
    controls = asset(f"materials/{title}/controls.mtr").read_text(encoding="utf-8")
    hud = asset(f"materials/{title}/hud_text.mtr").read_text(encoding="utf-8")
    check_control_art(title, controls, hud)
    if title == "jk2":
        for flare in ("menu2", "menu2b", "menu2r", "menu2br"):
            block = controls.split(f"jk2/controls/{flare}\n", 1)[1].split("\n}\n}", 1)[0]
            stages = block.split("blend add")[1:]
            if not stages or not all("clamp" in stage for stage in stages) or \
                    "centerScale -1, 1\nrotate time" not in stages[-1]:
                raise ValueError(f"{flare} must rotate about the mirrored flare centre")
    if f"{title}/controls/levelshots/{campaign}" not in controls:
        raise ValueError(f"Missing {campaign} in {title}/controls.mtr")
    if f"textures/{title}/fonts/ergoec.tga" not in hud:
        raise ValueError(f"Missing font atlas in {title}/hud_text.mtr")
    print(f"{title} checked {len(required)} catalog outputs and {len(files)} samples", flush=True)
    return {name: asset(name) for name in files}


def probe(server, q4, profile, files, packed):
    # Keep the active JKX module and isolate probes from any preexisting loose
    # installation. Check the original title paths within the sample subtree.
    mod = profile / "jkx"
    mod.mkdir(parents=True)
    files = {"ru2/" + name: source for name, source in files.items()}
    expected = {}
    if packed:
        path = mod / "ui_sample.pk4"
        with ZipFile(path, "x", ZIP_DEFLATED) as sample:
            for name, source in files.items():
                sample.write(source, name)
        expected.update({name: path for name in files})
    else:
        for name, source in files.items():
            path = mod / name
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, path)
            expected[name] = path
    expected[CONNECT] = STAGE / "jkx/jkx.pk4"
    options = dict(fs_basepath=q4, fs_savepath=profile, fs_homepath=profile, fs_devpath=profile,
                   fs_cachepath=profile / "cache", fs_game="jkx", logFile=2,
                   logFileName="logs/ui.log", net_ip="127.0.0.1", net_port=29289, net_LANServer=1,
                   win_allowMultipleInstances=1, s_noSound=1, si_pure=0, jkx_configured=1)
    args = [str(server)]
    for key, value in options.items():
        args.extend(("+set", key, str(value)))
    args.extend(("+fs_debug", "2"))
    for name in expected:
        args.extend(("+touchFile", name))
    args.extend(("+fs_debug", "0", "+quit"))
    subprocess.run(args, cwd=STAGE, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), timeout=120, check=True)
    log = (mod / "logs/ui.log").read_text(encoding="utf-8", errors="replace")
    matches = TRACE.findall(log)
    if len(matches) != len(expected):
        raise ValueError(f"Found {len(matches)}/{len(expected)} VFS probes\n{log[-3000:]}")
    for (name, path), (source, size, stamp, probe_size, probe_stamp) in zip(expected.items(), matches, strict=True):
        if path.suffix == ".pk4":
            with ZipFile(path) as archive:
                member = archive.getinfo(name)
            length = member.file_size
            identity = -2 - (((length << 32) | member.CRC) & 0x3fffffffffffffff)
            path = path / name
        else:
            length, identity = path.stat().st_size, int(path.stat().st_mtime)
        if (size, stamp) != (probe_size, probe_stamp) or (Path(source), int(size), int(stamp)) != (path, length, identity):
            raise ValueError(f"{name} expected {path} {length} {identity}, got {source} {size} {stamp} {probe_size} {probe_stamp}")
    print(f"{profile.name} matched {len(expected)} VFS origins and cache identities", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True, help="Quake 4 installation")
    parser.add_argument("--outcast", type=Path, required=True, help="JK2 GameData/base")
    parser.add_argument("--academy", type=Path, required=True, help="JK3 GameData/base")
    parser.add_argument("--server", type=Path, default=STAGE / WINDOWS_SERVER if sys.platform == "win32" else None)
    args = parser.parse_args()
    q4 = args.q4.resolve(strict=True)
    if not (q4 / "q4base/pak001.pk4").is_file() or not args.server or args.server.resolve().parent != STAGE.resolve():
        parser.error("Select retail Quake 4 and the dedicated server staged under .install")
    server = args.server.resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix="ru2-", dir=resolved_root(SCRATCH)) as tmp:
        root = Path(tmp)
        files = export(q4, args.outcast.resolve(strict=True), "jk2", root / "outcast")
        files.update(export(q4, args.academy.resolve(strict=True), "jk3", root / "academy"))
        probe(server, q4, root / "loose", files, False)
        probe(server, q4, root / "packed", files, True)


if __name__ == "__main__":
    main()
