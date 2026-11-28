#!/usr/bin/env python3
"""Regression checks for the weapon wheel's transient slow-motion channel."""

from __future__ import annotations

import argparse
import os
import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
GAME_ROOT = Path(os.environ.get("OPENQ4_GAMELIBS_REPO", ROOT)).resolve()


def read(path: Path) -> str:
    data = path.read_bytes()
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        return data.decode("cp1252")


def require(source: str, token: str, context: str) -> None:
    if token not in source:
        raise AssertionError(f"Missing {token!r} in {context}")


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    if start == -1:
        raise AssertionError(f"Missing function signature {signature!r}")

    depth = 0
    for index in range(start, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start : index + 1]
    raise AssertionError(f"Could not find the end of {signature!r}")


def check_pit_reload(q4: Path) -> None:
    sys.path.insert(0, str(ROOT / "tools/build"))
    from convert_kejim_campaign import native_run

    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "pit-force-speed-wheel"
    cfg = profile / f"jkx/configs/{label}.cfg"
    log = profile / f"jkx/logs/{label}.log"
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    log.unlink(missing_ok=True)
    def probe(name):
        return [f"echo CLOCK_{name}", "testWeaponWheel probe", "testMission player1"]
    commands = ["devmap jk2/pit", "wait 80", "notarget", "remove tavion",
                "openq4_testInput 50 impulse 56", "wait 12", *probe("ACTIVE"),
                "saveGame saber_speed_fixture", "wait 800", *probe("EXPIRED"),
                "loadGame saber_speed_fixture", "wait 2", *probe("RESTORED"),
                "testWeaponWheel open", "wait 80", *probe("STACKED"),
                "echo CLOCK_CANCEL", "testWeaponWheel cancel", "wait 800", *probe("FINAL")]
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    native_run(runtime / "openQ4-client_x64.exe", runtime, q4.resolve(), profile,
               ROOT / ".tmp/jkx/runtime-cache", label,
               ["+set", "com_fixedTic", "1", "+set", "developer", "1",
                "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920",
                "+set", "r_windowHeight", "1080", "+set", "com_skipLoadingContinue", "1",
                "+exec", "configs/" + cfg.name], 120, visible=True)
    text = log.read_text(errors="replace")
    assert "Saved 'saber_speed_fixture'" in text and re.search(r"loading a v\d+ savegame", text)
    expected = {"ACTIVE": 0.5, "EXPIRED": 1, "RESTORED": 0.5, "STACKED": 0.09, "CANCEL": 0.5, "FINAL": 1}
    sections = re.split(r"^CLOCK_(\w+)\s*$", text, flags=re.M)
    times = {}
    for name, body in zip(sections[1::2], sections[2::2]):
        state = re.search(r"^WEAPON_WHEEL active=(\d).*?timescale=([.\d]+)", body, re.M)
        assert state and float(state[2]) == expected[name], (name, state and state[0])
        assert int(state[1]) == int(name == "STACKED"), name
        stamp = re.search(r"testMissionPlayer: .*?time=(\d+)", body)
        if stamp:
            times[name] = int(stamp[1])
        print(name, state[0])
    assert set(sections[1::2]) == set(expected)
    assert abs(times["RESTORED"] - times["ACTIVE"]) <= 64, times


def main() -> None:
    engine_header = read(ROOT / "src/framework/Common.h")
    game_header = read(GAME_ROOT / "src/framework/Common.h")
    if engine_header != game_header:
        raise AssertionError("Engine and GameLib Common.h copies must remain identical")

    require(engine_header, "SetGameTimeScale(float scale)", "idCommon transient time-scale API")
    require(engine_header, "GetGameTimeScale(void) const", "idCommon transient time-scale API")

    common = read(ROOT / "src/framework/Common.cpp")
    setter = function_body(common, "void idCommonLocal::SetGameTimeScale( float scale ) {")
    require(setter, "openQ4_gameTimeScale.store", "atomic transient time-scale publication")
    require(setter, "soundWorld->SetSlowmoSpeed( scale );", "transient audio slowdown")
    require(
        common,
        "com_timescale.GetFloat() * openQ4_gameTimeScale.load",
        "engine effective time-scale composition",
    )

    player = read(GAME_ROOT / "src/game/Player.cpp") + read(GAME_ROOT / "src/game/gamesys/WeaponWheel.inl")
    if re.search(r"SetCVar(?:Float|String|Integer)\s*\(\s*\"timescale\"", player):
        raise AssertionError("The weapon wheel must not write the public timescale CVar")
    if "weaponWheelBaseTimescale" in player or "weaponWheelBaseTimescale" in read(
        GAME_ROOT / "src/game/Player.h"
    ):
        raise AssertionError("The weapon wheel must not cache ownership of the public timescale CVar")

    effects = function_body(player, "void idPlayer::UpdateWeaponWheelEffects( void ) {")
    require(effects, "SetPlayerTimeScale( *this, blend )", "weapon-wheel transient time scale")
    combined = function_body(player, "static void SetPlayerTimeScale( const idPlayer &player, float wheelBlend ) {")
    require(combined, "common->SetGameTimeScale( scale )", "publish composed time scale")
    require(combined, "WeaponWheelLerp( 1.0f, WEAPON_WHEEL_TIMESCALE_SCALE, wheelBlend )", "wheel blend")
    reset = function_body(player, "void idPlayer::ResetWeaponWheel( bool instantRestore ) {")
    require(reset, "SetPlayerTimeScale( *this, 0.0f );", "weapon-wheel transient reset")
    handle_esc = function_body(player, "bool idPlayer::HandleESC( void ) {")
    require(handle_esc, "ResetWeaponWheel( true );", "Escape transient reset")

    adjust_speed = function_body(player, "void idPlayer::AdjustSpeed( void ) {")
    require(
        adjust_speed,
        "!physicsObj.OnLadder() && ( usercmd.buttons & BUTTON_RUN )",
        "single-player walk/run selection",
    )

    game_local = read(GAME_ROOT / "src/game/Game_local.cpp")
    run_frame = function_body(game_local, "gameReturn_t idGameLocal::RunFrame(")
    require(run_frame, "cvarSystem->GetCVarFloat( \"timescale\" ) * common->GetGameTimeScale()", "SP simulation scale")

    game_api = read(GAME_ROOT / "src/game/Game.h")
    api_version = re.search(r"const int GAME_API_VERSION\s*=\s*(\d+);", game_api)
    if api_version is None or int(api_version.group(1)) < 47:
        raise AssertionError("The transient time-scale API requires game ABI 47 or newer")

    print("single-player time-scale and walking CVar checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pit-reload", type=Path, metavar="Q4", help="test Force Speed and the wheel on the staged Pit map")
    args = parser.parse_args()
    main()
    if args.pit_reload:
        check_pit_reload(args.pit_reload)
