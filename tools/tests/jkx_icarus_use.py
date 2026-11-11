"""Execute a translated retail Kejim script against native SDK fixture entities."""

import argparse
import io
import re
import struct
import subprocess
import time
import wave
from pathlib import Path
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parents[2]
RUNTIME = ROOT / ".tmp/runtime/baseline"
PROFILE = ROOT / ".tmp/jkx/test-profiles/converter-export"
GAME = PROFILE / "jkx"
STEM = "q3_icarus_use_fixture"
SAVE_STEM = "q3_icarus_pending_fixture"


def run(q4_base: Path, label: str, commands: list[str], completion: tuple[str, ...] = (),
        *, quit_after_commands: bool = True) -> str:
    log = GAME / "logs" / f"{label}.log"
    launch = [
        str(RUNTIME / "openQ4-client_x64.exe"),
        "+set", "fs_basepath", str(q4_base.resolve()),
        "+set", "fs_game", "jkx",
        "+set", "fs_savepath", str(PROFILE),
        "+set", "fs_cachepath", str(ROOT / ".tmp/jkx/runtime-cache"),
        "+set", "si_gameType", "singleplayer",
        "+set", "r_hiddenWindow", "1",
        "+set", "win_viewlog", "0",
        "+set", "ui_autoJoin", "0",
        "+set", "logFile", "2",
        "+set", "logFileName", f"logs/{log.name}",
        "+exec", "q3_scene_test.cfg",
    ]
    log.unlink(missing_ok=True)
    with (ROOT / ".tmp/jkx-rebuild" / f"{label}-process.log").open("wb") as output:
        if quit_after_commands:
            commands = commands + ["+quit"]
        process = subprocess.Popen(
            launch + commands, cwd=RUNTIME, stdout=output, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        deadline = time.monotonic() + 60
        try:
            while completion and process.poll() is None and time.monotonic() < deadline:
                text = log.read_text(encoding="utf-8", errors="replace") if log.is_file() else ""
                if all(marker in text for marker in completion):
                    break
                time.sleep(0.1)
            timeout = 3 if completion else 60
            code = process.wait(timeout=timeout)
            if code:
                raise subprocess.CalledProcessError(code, launch)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
            text = log.read_text(encoding="utf-8", errors="replace") if log.is_file() else ""
            if not completion or not all(marker in text for marker in completion):
                raise
            print("Stopped the hidden fixture after its map and activation checks completed")
    return log.read_text(encoding="utf-8", errors="replace")


def verify_pending_save(q4_base: Path, maps: Path, world: str, source: str, wait_source: str) -> None:
    world = world.replace('"delay" "0.01"\n"count" "1"', '"delay" "2"\n"count" "1"', 1)
    world = world.replace('"jkx_source_target" "scenario2"', '"jkx_source_target" "saved_gate_target"', 1)
    for alias in ("poot1", "poot2", "mouse_door", "saved_gate_target"):
        world += (f'\n{{\n"classname" "target_setkeyval"\n"name" "receiver_{alias}"\n'
                  f'"target" "marker_{alias}"\n"jkx_source_targetname" "{alias}"\n'
                  f'"keyval" "jkx_checked;yes"\n}}\n'
                  f'{{\n"classname" "target_setkeyval"\n"name" "marker_{alias}"\n}}\n')
    (maps / f"{SAVE_STEM}.map").write_text(world, encoding="utf-8")
    (maps / f"{SAVE_STEM}.script").write_text(source + "\n" + wait_source + """
void fixture_scenario(entity owner) {
    sys.println("JKX_PENDING_CALLBACK_FIRED");
    jkx_icarus_q3_icarus_scenario2(owner);
}

void verify_saved_thread() {
    sys.wait(2.2);
    entity owner = sys.getEntity("worldMap");
    owner.jkxUse("scenario2", "fixture:spent_after_restore");
    sys.wait(0.1);
    entity a = sys.getEntity("marker_a");
    entity b = sys.getEntity("marker_b");
    entity c = sys.getEntity("marker_c");
    if (a.getKey("jkx_checked") == "yes" && b.getKey("jkx_checked") == "yes" && c.getKey("jkx_checked") == "yes") {
        sys.println("JKX_PENDING_STATE_VERIFIED");
    }
    entity early = sys.getEntity("marker_poot2");
    entity door = sys.getEntity("marker_mouse_door");
    entity late = sys.getEntity("marker_poot1");
    if (early.getKey("jkx_checked") == "yes" && door.getKey("jkx_checked") == "yes" &&
        late.getKey("jkx_checked") != "yes") {
        sys.println("JKX_RESTORED_WAIT_PENDING");
    }
    owner.jkxUse("scenario_entry", "fixture:inactive_after_restore");
    sys.wait(0.08);
    entity gateMarker = sys.getEntity("marker_saved_gate_target");
    if (gateMarker.getKey("jkx_checked") != "yes") {
        sys.println("JKX_RESTORED_GATE_INACTIVE");
    }
    owner.jkxUse("enable_entry", "fixture:enable_after_restore");
    owner.jkxUse("counter_entry", "fixture:counter_final_after_restore");
    sys.wait(0.08);
    if (gateMarker.getKey("jkx_checked") == "yes") {
        sys.println("JKX_RESTORED_GATE_ENABLED");
    }
    sys.wait(3.84);
    if (late.getKey("jkx_checked") == "yes") {
        sys.println("JKX_RESTORED_WAIT_VERIFIED");
    }
}

void run_translated_wait(entity owner) {
    sys.println("JKX_TRANSLATED_WAIT_STARTED");
    jkx_icarus_q3_icarus_mousie1(owner);
    sys.println("JKX_TRANSLATED_WAIT_FINISHED");
}

void main() {
    entity owner = sys.getEntity("worldMap");
    owner.jkxUse("scenario2", "fixture:arm_before_save");
    owner.jkxUse("disable_entry", "fixture:disable_before_save");
    sys.println("JKX_GATE_DISABLED_BEFORE_SAVE");
    owner.jkxUse("counter_entry", "fixture:counter_first_before_save");
    entity counter = sys.getEntity("scenario_counter");
    if (counter.getKey("jkx_counter_remaining") == "1") {
        sys.println("JKX_COUNTER_PARTIAL_BEFORE_SAVE");
    }
    sys.println("JKX_PENDING_CALLBACK_ARMED");
    thread run_translated_wait(owner);
    sys.waitFrame();
    thread verify_saved_thread();
}
""", encoding="utf-8")

    proc = RUNTIME / "jkx/maps/q3convert" / f"{SAVE_STEM}.proc"
    proc.unlink(missing_ok=True)
    compiler_log = run(q4_base, "q3-icarus-save-dmap", ["+dmap", "shadowOpt", "1", f"maps/q3convert/{SAVE_STEM}"])
    if "leaked" in compiler_log.lower() or not proc.is_file():
        raise AssertionError("Pending-event fixture failed structural compilation")

    slot = f"Autosave_q3convert_{SAVE_STEM}"
    payload = GAME / "savegames" / f"{slot}.save"
    if not payload.resolve().is_relative_to(GAME.resolve()):
        raise ValueError("Pending-event save must stay in the isolated fixture profile")
    payload.unlink(missing_ok=True)
    saved = f"Saved 'Autosave q3convert/{SAVE_STEM}'"
    save_log = run(q4_base, "q3-icarus-save", [
        "+set", "com_skipLoadingContinue", "1",
        "+map", f"q3convert/{SAVE_STEM}",
    ], (saved,))
    if (not payload.is_file() or saved not in save_log or "JKX_PENDING_CALLBACK_ARMED" not in save_log
            or "JKX_PENDING_CALLBACK_FIRED" in save_log.split(saved, 1)[0]):
        raise AssertionError("Save did not capture a still-pending native callback")

    before_save = save_log.split(saved, 1)[0]
    if ("JKX_TRANSLATED_WAIT_STARTED" not in before_save or "JKX_TRANSLATED_WAIT_FINISHED" in before_save
            or "JKX_GATE_DISABLED_BEFORE_SAVE" not in before_save
            or "JKX_COUNTER_PARTIAL_BEFORE_SAVE" not in before_save):
        raise AssertionError("Save did not capture the translated wait, disabled gate and partial counter")

    restored = ("JKX_PENDING_STATE_VERIFIED", "JKX_RESTORED_WAIT_PENDING",
                "JKX_RESTORED_GATE_INACTIVE", "JKX_RESTORED_GATE_ENABLED",
                "JKX_TRANSLATED_WAIT_FINISHED", "JKX_RESTORED_WAIT_VERIFIED")
    load_log = run(q4_base, "q3-icarus-load", [
        "+set", "com_skipLoadingContinue", "1", "+loadGame", slot,
    ], restored, quit_after_commands=False)
    lines = load_log.splitlines()
    if (any(lines.count(marker) != 1 for marker in restored)
            or [lines.index(marker) for marker in restored] != sorted(lines.index(marker) for marker in restored)
            or "JKX_PENDING_CALLBACK_ARMED" in load_log or "JKX_TRANSLATED_WAIT_STARTED" in load_log
            or "JKX_GATE_DISABLED_BEFORE_SAVE" in load_log
            or "JKX_COUNTER_PARTIAL_BEFORE_SAVE" in load_log
            or load_log.splitlines().count("JKX_PENDING_CALLBACK_FIRED") != 1
            or "baseline/jkx/game-sp_x64.dll" not in load_log.replace("\\", "/")):
        raise AssertionError("Native save did not resume the pending event and script thread exactly once")
    print("Restored the disabled relay and pending runner, and resumed the retail mousie1 wait exactly once")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jk2-base", required=True, type=Path)
    parser.add_argument("--q4-base", required=True, type=Path)
    parser.add_argument("--persistence", action="store_true", help="also round-trip a pending native runner")
    args = parser.parse_args()
    maps = GAME / "maps/q3convert"
    scripts = GAME / "script/q3convert"
    source_map = maps / "q3_bound_scene.map"
    if not source_map.is_file() or not (GAME / "q3_scene_test.cfg").is_file():
        parser.error("Run q3_scene_native.py first to prepare the isolated scene fixture")
    for path in (maps, scripts, GAME / "logs", RUNTIME):
        if not path.resolve().is_relative_to(ROOT / ".tmp"):
            parser.error("Fixture outputs and runtime must stay inside .tmp")

    commands = []
    for map_name in ("kejim_post", "kejim_base"):
        commands.extend([
            "+q3Convert", "icarus-map-info", str(args.jk2_base.resolve()), f"maps/{map_name}.bsp",
        ])
    translated_sound = GAME / "sound/q3convert/q3_icarus_code_sound_8.wav"
    if not translated_sound.resolve().is_relative_to(GAME.resolve()):
        parser.error("Translated sound must stay inside the isolated game profile")
    translated_sound.unlink(missing_ok=True)
    switch_sound = GAME / "sound/q3convert/q3_icarus_switch_sound_42.wav"
    if not switch_sound.resolve().is_relative_to(GAME.resolve()):
        parser.error("Translated switch sound must stay inside the isolated game profile")
    switch_sound.unlink(missing_ok=True)
    for name in ("scenario2", "mousie1", "crystals_down", "code_sound", "ww2_cleanup", "switch_sound"):
        (scripts / f"q3_icarus_{name}.script").unlink(missing_ok=True)
        map_name = "kejim_post" if name in ("code_sound", "ww2_cleanup", "switch_sound") else "kejim_base"
        commands.extend([
            "+q3Convert", "icarus-translate", str(args.jk2_base.resolve()),
            f"scripts/{map_name}/{name}.ibi", f"q3_icarus_{name}",
        ])
    voice_base = PROFILE / "voice-source"
    voice_base.mkdir(exist_ok=True)
    voice_pcm = io.BytesIO()
    with wave.open(voice_pcm, "wb") as sample:
        sample.setparams((1, 2, 44100, 0, "NONE", "not compressed"))
        sample.writeframes(struct.pack("<hh", 3000, -3000) * 4410)
    voice_instruction = struct.pack("<IIB", 20, 2, 0)
    for value in (b"CHAN_VOICE_ATTEN\0", b"sound/voice.wav\0"):
        voice_instruction += struct.pack("<II", 4, len(value)) + value
    value = b"cleanup_target\0"
    remove_instruction = struct.pack("<IIBII", 34, 1, 0, 4, len(value)) + value
    value = b"fixture_affect\0"
    affect_start = (struct.pack("<IIBII", 19, 2, 0, 4, len(value)) + value +
                    struct.pack("<IIf", 6, 4, 56))
    affect_end = struct.pack("<IIB", 25, 0, 0)
    stale = b"JKX_ICARUS_AFFECT_STALE\0"
    first_affect = (affect_start + struct.pack("<IIBIIf", 23, 1, 0, 6, 4, 120) +
                    struct.pack("<IIBII", 29, 1, 0, 4, len(stale)) + stale + affect_end)
    second_affect = (affect_start + struct.pack("<IIBII", 34, 1, 0, 4, 5) + b"self\0" + affect_end)
    with ZipFile(voice_base / "assets0.pk3", "w") as archive:
        archive.writestr("sound/voice.wav", voice_pcm.getvalue())
        archive.writestr("scripts/voice.ibi", b"IBI\0" + struct.pack("<f", 1.57) +
                         voice_instruction + remove_instruction + first_affect +
                         struct.pack("<IIBIIf", 23, 1, 0, 6, 4, 48) + second_affect)
    (scripts / "q3_icarus_voice.script").unlink(missing_ok=True)
    (GAME / "sound/q3convert/q3_icarus_voice_8.wav").unlink(missing_ok=True)
    voice_decl = GAME / "sound/q3convert_q3_icarus_voice_8.sndshd"
    voice_decl.unlink(missing_ok=True)
    commands.extend([
        "+q3Convert", "icarus-translate", str(voice_base), "scripts/voice.ibi", "q3_icarus_voice",
    ])
    translation_log = run(args.q4_base, "q3-icarus-translate", commands)
    if voice_decl.read_text(encoding="utf-8").split() != [
        "sound/q3convert/q3_icarus_voice_8", "{", "minDistance", "345.6",
        "maxDistance", "595.6", "sound/q3convert/q3_icarus_voice_8.wav", "}",
    ]:
        raise AssertionError("Attenuated voice shader lost its source cue or distance endpoints")
    for map_name, expected in (("kejim_post", 120), ("kejim_base", 79)):
        summary = re.search(
            rf"ICARUS map 'maps/{map_name}\.bsp': \d+ roots, (\d+) decoded scripts, \d+ blocks, "
            r"0 missing, 0 invalid, 0 unresolved RUN instructions, (\d+) translatable, (\d+) blocked",
            translation_log,
        )
        if summary is None:
            raise AssertionError(f"Missing or incomplete translation audit for {map_name}")
        decoded, translatable, blocked = map(int, summary.groups())
        if decoded != expected or translatable + blocked != decoded or translatable == 0:
            raise AssertionError(f"Incorrect translation accounting for {map_name}")
    if not re.search(r"ICARUS translation blocker 'scripts/kejim_base/crystals_down\.ibi' \(opcode 26 at byte \d+\)",
                     translation_log):
        raise AssertionError("Closure audit did not identify the crystals-down translation blocker")
    if ("ICARUS sound scripts/kejim_post/code_sound.ibi:8 -> sound/movers/switches/switch2.mp3"
            not in translation_log):
        raise AssertionError("Closure audit did not resolve the retail WAV reference to its MP3 sample")
    if ("ICARUS translatable 'scripts/kejim_post/code_sound.ibi' (1 sound assets)" not in translation_log
            or "ICARUS translation blocker 'scripts/kejim_post/code_sound.ibi'" in translation_log):
        raise AssertionError("Closure audit rejected a sound cue supported by scene export")
    if not re.search(r"ICARUS translation failed for 'scripts/kejim_base/crystals_down\.ibi' \(opcode 26 at byte \d+\)",
                     translation_log):
        raise AssertionError("Unsupported retail script lacked its expected diagnostic")
    if (scripts / "q3_icarus_crystals_down.script").exists():
        raise AssertionError("Unsupported retail script left output")

    sound = GAME / "sound/q3convert/icarus_switch_fixture.wav"
    if not sound.resolve().is_relative_to(GAME.resolve()):
        parser.error("Audio fixture must stay inside the isolated game profile")
    sound.unlink(missing_ok=True)
    sound_command = [
        "+q3Convert", "sound", str(args.jk2_base.resolve()),
        "sound/movers/switches/switch2.wav", "icarus_switch_fixture",
    ]
    sound_log = run(args.q4_base, "q3-icarus-sound", sound_command + sound_command)
    if ("exported sound 'sound/movers/switches/switch2.mp3'" not in sound_log
            or "sound output already exists:" not in sound_log
            or sound.with_suffix(".wav.pending").exists()):
        raise AssertionError("Retail MP3 export failed or left an incomplete output")
    with wave.open(str(sound), "rb") as decoded:
        if (decoded.getsampwidth() != 2 or decoded.getnchannels() not in (1, 2)
                or not 0 < decoded.getnframes() < 2 * decoded.getframerate()):
            raise AssertionError("Retail switch WAV has unexpected PCM properties")
        pcm = decoded.readframes(decoded.getnframes())
        if len(pcm) != decoded.getnframes() * decoded.getnchannels() * 2 or not any(pcm):
            raise AssertionError("Retail switch WAV has incomplete or silent PCM")
    wait_source = (scripts / "q3_icarus_mousie1.script").read_text(encoding="utf-8")
    if "sys.wait( 6.000000000 );" not in wait_source:
        raise AssertionError("Retail WAIT milliseconds were not converted to seconds")
    source = (scripts / "q3_icarus_scenario2.script").read_text(encoding="utf-8")
    sound_source = (scripts / "q3_icarus_code_sound.script").read_text(encoding="utf-8")
    voice_source = (scripts / "q3_icarus_voice.script").read_text(encoding="utf-8")
    cleanup_source = (scripts / "q3_icarus_ww2_cleanup.script").read_text(encoding="utf-8")
    switch_source = (scripts / "q3_icarus_switch_sound.script").read_text(encoding="utf-8")
    if (not switch_sound.is_file() or
            'owner.jkxAffect( "kyle", "jkx_icarus_q3_icarus_switch_sound_affect_8"' not in switch_source):
        raise AssertionError("Retail switch script lost its AFFECT receiver or nested sound")
    if 'owner.jkxRemove( "ww2_broken", "q3_icarus_ww2_cleanup:8" );' not in cleanup_source:
        raise AssertionError("Retail cleanup lost its REMOVE target or source offset")
    if not translated_sound.is_file():
        raise AssertionError("Standalone translation did not export its retail sample")
    if source.count("owner.jkxUse(") != 2:
        raise AssertionError("Retail scenario2 translation lost a USE instruction")

    world = source_map.read_text(encoding="utf-8").replace(
        '"classname" "worldspawn"', '"classname" "worldspawn"\n"name" "worldMap"\n"jkx_title" "jk2"', 1,
    )
    world += '''
{
"classname" "jkx_script_runner"
"name" "scenario_runner"
"jkx_source_targetname" "scenario2"
"jkx_function" "fixture_scenario"
"delay" "0.01"
"count" "1"
}
{
"classname" "jkx_relay"
"name" "scenario_relay"
"jkx_source_targetname" "scenario_entry"
"jkx_source_target" "scenario2"
"delay" "0.01"
}
{
"classname" "jkx_relay"
"name" "scenario_disable"
"jkx_source_targetname" "disable_entry"
"jkx_source_target" "scenario_entry"
"jkx_set_active" "0"
}
{
"classname" "jkx_relay"
"name" "scenario_enable"
"jkx_source_targetname" "enable_entry"
"jkx_source_target" "scenario_entry"
"jkx_set_active" "1"
}
{
"classname" "jkx_relay"
"name" "scenario_counter"
"jkx_source_targetname" "counter_entry"
"jkx_source_target" "scenario_entry"
"jkx_counter_target2" "counter_progress"
"jkx_counter_remaining" "2"
}
{
"classname" "target_setkeyval"
"name" "counter_progress_receiver"
"jkx_source_targetname" "counter_progress"
"target" "counter_progress_marker"
"keyval" "jkx_checked;yes"
}
{
"classname" "target_setkeyval"
"name" "counter_progress_marker"
}
'''
    for suffix, alias in (("a", "danger_turret_2"), ("b", "DANGER_TURRET_2"), ("c", "scenario2_door")):
        world += (f'\n{{\n"classname" "target_setkeyval"\n"name" "receiver_{suffix}"\n"target" "marker_{suffix}"\n'
                  f'"jkx_source_targetname" "{alias}"\n"keyval" "jkx_checked;yes"\n}}\n'
                  f'{{\n"classname" "target_setkeyval"\n"name" "marker_{suffix}"\n}}\n')
    play_world = world.replace('"jkx_counter_remaining" "2"',
                               '"jkx_counter_remaining" "2"\n"jkx_function" "fixture_counter_callback"', 1)
    # Both triggers cover the player start. Only the ungated one may fire from touch.
    for name, require_use in (("fixture_touch", 0), ("fixture_use_touch", 1)):
        play_world += (f'\n{{\n"classname" "trigger_multiple"\n"name" "{name}"\n"model" "{name}"\n'
                       f'"wait" "-1"\n"jkx_require_use" "{require_use}"\n"target" "{name}_setter"\n'
                       '{\nbrushDef3\n{\n')
        for plane in ("1 0 0 -48", "-1 0 0 -48", "0 1 0 -48", "0 -1 0 -48", "0 0 1 -112", "0 0 -1 24"):
            play_world += f'( {plane} ) ( ( 0.015625 0 0 ) ( 0 0.015625 0 ) ) "textures/common/trigmulti"\n'
        play_world += (f'}}\n}}\n}}\n{{\n"classname" "target_setkeyval"\n"name" "{name}_setter"\n'
                       f'"target" "{name}_marker"\n"keyval" "jkx_checked;yes"\n}}\n'
                       f'{{\n"classname" "target_setkeyval"\n"name" "{name}_marker"\n}}\n')
    (maps / f"{STEM}.map").write_text(play_world, encoding="utf-8")
    with (maps / f"{STEM}.map").open("a", encoding="utf-8") as output:
        for name, alias in (("cleanup_a", "cleanup_target"), ("cleanup_b", "CLEANUP_TARGET")):
            output.write(f'\n{{\n"classname" "target_setkeyval"\n"name" "{name}"\n'
                         f'"jkx_source_targetname" "{alias}"\n}}\n')
        output.write('\n{\n"classname" "target_setkeyval"\n"name" "affect_receiver"\n'
                     '"jkx_source_script_targetname" "fixture_affect"\n}\n')
    (maps / f"{STEM}.script").write_text("\n".join((source, sound_source, voice_source, switch_source)) + """
void fixture_counter_callback(entity owner) {
    if (owner.getName() == "scenario_counter") {
        sys.println("JKX_ICARUS_COUNTER_CALLBACK_FIRED");
    }
}

void fixture_scenario(entity owner) {
    sys.println("JKX_ICARUS_RUNNER_FIRED");
    jkx_icarus_q3_icarus_scenario2(owner);
}

void check_receivers() {
    sys.wait(0.04);
    entity owner = sys.getEntity("worldMap");
    owner.jkxUse("scenario2", "fixture:spent");
    sys.wait(0.04);
    entity a = sys.getEntity("marker_a");
    entity b = sys.getEntity("marker_b");
    entity c = sys.getEntity("marker_c");
    if (a.getKey("jkx_checked") == "yes" && b.getKey("jkx_checked") == "yes" && c.getKey("jkx_checked") == "yes") {
        sys.println("JKX_ICARUS_USE_VERIFIED");
    }
}

void main() {
    entity owner = sys.getEntity("worldMap");
    owner.jkxUse("disable_entry", "fixture:disable");
    owner.jkxUse("scenario_entry", "fixture:inactive");
    sys.wait(0.08);
    entity marker = sys.getEntity("marker_a");
    if (marker.getKey("jkx_checked") != "yes") {
        sys.println("JKX_ICARUS_INACTIVE_VERIFIED");
    }
    owner.jkxUse("enable_entry", "fixture:enable");
    owner.jkxUse("counter_entry", "fixture:first");
    sys.wait(0.08);
    entity progress = sys.getEntity("counter_progress_marker");
    if (progress.getKey("jkx_checked") == "yes" && marker.getKey("jkx_checked") != "yes") {
        sys.println("JKX_ICARUS_COUNTER_VERIFIED");
    }
    owner.jkxUse("counter_entry", "fixture:last");
    owner.jkxUse("counter_entry", "fixture:exhausted");
    thread check_receivers();
    sys.wait(1);
    entity touchMarker = sys.getEntity("fixture_touch_marker");
    entity useMarker = sys.getEntity("fixture_use_touch_marker");
    if (touchMarker.getKey("jkx_checked") == "yes" && useMarker.getKey("jkx_checked") != "yes") {
        sys.println("JKX_HELD_USE_TOUCH_BLOCKED");
    }
    entity useTrigger = sys.getEntity("fixture_use_touch");
    useTrigger.activate(owner);
    if (useMarker.getKey("jkx_checked") == "yes") {
        sys.println("JKX_HELD_USE_EXPLICIT_ACTIVATION");
    }
    jkx_icarus_q3_icarus_code_sound(owner);
    jkx_icarus_q3_icarus_switch_sound(owner);
    float started = sys.getTime();
    jkx_icarus_q3_icarus_voice(owner);
    if (sys.getTime() - started >= 0.18) {
        sys.println("JKX_ICARUS_VOICE_WAIT_VERIFIED");
    }
    if (sys.getEntity("cleanup_a") != $null_entity && sys.getEntity("cleanup_b") != $null_entity) {
        sys.wait(0.15);
        if (sys.getEntity("cleanup_a") == $null_entity && sys.getEntity("cleanup_b") == $null_entity) {
            sys.println("JKX_ICARUS_REMOVE_VERIFIED");
        }
        if (sys.getEntity("affect_receiver") == $null_entity) {
            sys.println("JKX_ICARUS_AFFECT_VERIFIED");
        }
    }
}
""", encoding="utf-8")

    proc = RUNTIME / "jkx/maps/q3convert" / f"{STEM}.proc"
    proc.unlink(missing_ok=True)
    compiler_log = run(args.q4_base, "q3-icarus-dmap", ["+dmap", "shadowOpt", "1", f"maps/q3convert/{STEM}"])
    if "leaked" in compiler_log.lower() or not proc.is_file():
        raise AssertionError("Native script fixture failed structural compilation")
    retail_playback = "Playing sound/q3convert/q3_icarus_code_sound_8 @"
    kyle_playback = "Playing sound/q3convert/q3_icarus_switch_sound_42 @"
    completion = ("JKX_ICARUS_INACTIVE_VERIFIED", "JKX_ICARUS_COUNTER_VERIFIED", "JKX_ICARUS_USE_VERIFIED",
                  "JKX_HELD_USE_TOUCH_BLOCKED", "JKX_HELD_USE_EXPLICIT_ACTIVATION",
                  "JKX_ICARUS_COUNTER_CALLBACK_FIRED",
                  "JKX_ICARUS_VOICE_WAIT_VERIFIED", "JKX_ICARUS_REMOVE_VERIFIED", "JKX_ICARUS_AFFECT_VERIFIED",
                  f"msec to load q3convert/{STEM}", retail_playback, kyle_playback)
    play_log = run(args.q4_base, "q3-icarus-play", [
        "+set", "com_skipLoadingContinue", "1", "+set", "s_showStartSound", "1", "+bind", "e", "_use",
        "+map", f"q3convert/{STEM}", "+setviewpos", "0", "0", "105", "0",
    ], completion, quit_after_commands=False)
    if (not all(marker in play_log for marker in completion) or
            play_log.splitlines().count("JKX_ICARUS_RUNNER_FIRED") != 1 or
            play_log.splitlines().count("JKX_ICARUS_COUNTER_CALLBACK_FIRED") != 1 or
            play_log.count(kyle_playback) != 1 or
            "JKX_ICARUS_AFFECT_STALE" in play_log or
            play_log.index("JKX_ICARUS_COUNTER_CALLBACK_FIRED") < play_log.index("JKX_ICARUS_COUNTER_VERIFIED") or
            "baseline/jkx/game-sp_x64.dll" not in play_log.replace("\\", "/")):
        raise AssertionError("Translated script did not activate all receivers in the JKX module")
    print("Translated retail script activated all three native receivers")
    if args.persistence:
        verify_pending_save(args.q4_base, maps, world, source, wait_source)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
