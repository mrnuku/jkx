# Copyright (C) 2026 JKX
"""Capture actual Classic loading frames around blocking SP and MP map loads."""
import argparse
from contextlib import contextmanager, ExitStack
from pathlib import Path
import re
import time

from PIL import Image, ImageChops, ImageStat

from jkx_ui_home_cycle import PROFILE, preserve_profile, run
from jkx_ui_team import Station, launch_args, loopback

CASES = {
    "jk2sp": ("jk2/kejim_post", "outcast"),
    "pit": ("jk2/pit", "outcast"),
    "jk3sp": ("jk3/yavin1b", "academy"),
    "hoth": ("jk3/hoth2", "academy"),
    "jk2mp": ("jk2/ffa_raven", "arena"),
    "jk3mp": ("jk3/ffa2", "arena"),
    "siege": ("jk3/siege_korriban", "arena"),
}


@contextmanager
def captures(root, tag):
    folder = root / "screenshots"
    folder.mkdir(parents=True, exist_ok=True)
    originals = [folder / name for name in ("loading_start_1.tga", "loading_1.tga")]
    saved = [p.read_bytes() if p.exists() else None for p in originals]
    try:
        for path in originals:
            path.unlink(missing_ok=True)
        yield
        for path in originals:
            path.rename(folder / (tag + "-" + path.name))
    finally:
        for path, data in zip(originals, saved):
            if data is not None:
                path.write_bytes(data)


def verify(root, tag, case, log):
    arena, doc = CASES[case]
    if "Vulkan: created swapchain 1280x720" not in log:
        raise ValueError(f"{tag}: expected a 720p Vulkan session")
    offset = 0
    for token in (f"RETAINED_GUI_LOADED guis/menu/{doc}_loading.rui", "Wrote screenshots/loading_start_1.tga",
                  "msec to load " + arena, "Wrote screenshots/loading_1.tga"):
        offset = log.index(token, offset) + len(token)
    if doc != "arena":
        steps = re.findall(r"RETAINED_INITIALIZATION step=(\d+) message=.+", log)
        if steps[-3:] != ["4", "5", "6"] or not re.search(r"INITIALIZATION_PRESENTATION frames=[1-9]", log):
            raise ValueError(f"{tag}: missing startup phases {steps}")
        for step in steps[-3:]:
            phase = log.split(f"RETAINED_INITIALIZATION step={step} ", 1)[1].split("RETAINED_INITIALIZATION step=", 1)[0]
            if not re.search(r"RETAINED_INITIALIZATION_FRAME paths=\d+ vertices=[1-9]\d* draws=[1-9]", phase):
                raise ValueError(f"{tag}: no geometry submitted for step {step}")

    def frame(name):
        with Image.open(root / "screenshots" / f"{tag}-{name}_1.tga") as shot:
            if shot.size != (1280, 720):
                raise ValueError(f"{tag}: unexpected drawable {shot.size}")
            return shot.convert("RGB")

    start, end = frame("loading_start"), frame("loading")
    # Ignore counters at the top. Only the luminous progress strip should
    # advance between the first and last frame of an unchanged map card.
    card = (0, 32, 1280, 640)
    if ImageChops.difference(start.crop(card), end.crop(card)).getbbox():
        raise ValueError(f"{tag}: artwork or text changed during loading")
    if max(ImageStat.Stat(end.crop(card)).stddev) < (5 if case == "jk2sp" else 20):
        raise ValueError(f"{tag}: missing opening text or level artwork")
    if doc == "academy":
        # Hoth has a white mission briefing. Yavin1b has no authored entry.
        ink = sum(end.crop((620, 44, 1090, 280)).convert("L").histogram()[210:])
        if (case == "hoth" and ink < 500) or (case == "jk3sp" and ink):
            raise ValueError(f"{tag}: unexpected briefing area ({ink} bright pixels)")
    strip = (350, 650, 930, 700)
    gain = ImageChops.subtract(end.crop(strip), start.crop(strip)).getchannel("G")
    columns = sum(gain.point(lambda value: int(value > 60)).getprojection()[0])
    if columns < 350:
        raise ValueError(f"{tag}: progress brightened just {columns} columns")
    print(tag, "progress advanced across", columns, "columns", flush=True)


def check(q4, case):
    arena, doc = CASES[case]
    tag = f"ui7load-{case}-{time.time_ns()}"
    print(tag, flush=True)
    if doc != "arena":
        root = PROFILE / "jkx"
        commands = ["ui_retainedTrace 0", "disconnect", "waitMsec 1600", "com_skipLoadingContinue 1",
                    "com_loadingContinueAutoAdvance 1", "com_captureLoadingStart 1", "com_captureLoadingScreen 1",
                    "com_showFPS 1", "com_showLightCount 1", "devmap " + arena, "waitMsec 3500", "getviewpos"]
        with preserve_profile(), captures(root, tag):
            _, log = run(q4, 1280, "english", tag, commands, arena[:3] + "sp", False, trace_startup=True)
    else:
        root = loopback.OUT / "client1/jkx"
        with captures(root, tag), ExitStack() as stack:
            setup = root / (tag + ".cfg")
            setup.write_text("com_captureLoadingStart 1\ncom_captureLoadingScreen 1\n"
                             "com_showFPS 1\ncom_showLightCount 1\nsi_pure 0\nbot_minPlayers 0\n"
                             "si_warmup 0\ng_mapRotation 0\ng_mapQueue 0\ng_mapPick 0\n"
                             + ('si_gameType "Team DM"\n' if case == "siege" else 'si_gameType "DM"\n')
                             + f"spawnServer {arena}\n", encoding="ascii")
            stack.callback(setup.unlink, missing_ok=True)
            settings = dict(cg_hudStyle="classic", ui_jediHome="jk3mp" if case == "siege" else case,
                            ui_spectate="Play", sys_lang="english", net_port=28990, net_serverDedicated=0,
                            ui_autoJoin=1, d_predictionLog=0)
            client = Station(stack, launch_args(q4), tag, "client1", settings, ["+exec", setup.name])
            client.wait(f"msec to load {arena}", 180)
            client.send("waitMsec 1500", "getviewpos")
            log = client.log.read_text(errors="replace")
    verify(root, tag, case, log)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--case", choices=CASES, action="append")
    args = parser.parse_args()
    for case in args.case or CASES:
        check(args.q4.resolve(strict=True), case)
