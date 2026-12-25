"""Emit the native setup map catalog, with one digest per ordered recipe."""

import argparse
import hashlib
from pathlib import Path
import re
from typing import NamedTuple

import package_jkx_windows
from convert_kejim_campaign import STEMS, arena_text_outputs
from jkx_sources import retail_names

# Pit and both Yavin recipes now emit team, rank and ordered NPC equipment
# from the retail profiles even when their command lines are unchanged.
VERSION = 2
RETAIL = "@retail@"
BSP = "@bsp@"
HUMANOID = "models/players/_humanoid/_humanoid.gla"
MAP_LIST = Path(__file__).resolve().parents[2] / "src/tools/q3converter/Q3MapList.inc"
MAP_ROW = re.compile(
    r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*'
    r'"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*(true|false)\s*\},'
)


class MapRow(NamedTuple):
    name: str
    source: str
    modes: str
    profile: str
    lighting: str
    status: str
    derived: bool


def release_rows(text, *, include_standalone=False):
    """Read the repository's native whitelist, preserving its declared job order."""
    seen = set()
    standalone = set()
    jobs = []
    for number, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line or line.startswith("//"):
            continue
        match = MAP_ROW.fullmatch(line)
        if not match:
            raise ValueError(f"Invalid {MAP_LIST.name} row {number}")
        row = MapRow(*match.groups()[:-1], match[7] == "true")
        if row.name.casefold() in seen:
            raise ValueError(f"Duplicate map {row.name}")
        seen.add(row.name.casefold())
        if row.status in ("development", "experimental"):
            continue
        if row.status != "playable" or row.modes != "sp":
            raise ValueError(f"Unsupported release status or mode for {row.name}")

        # These are the capabilities of the existing recipe builders. A new
        # playable map needs a matching builder before it can enter a package.
        title, _, stem = row.name.partition("/")
        if row.profile == "standalone_pit2":
            if (row.name, row.source, row.lighting, row.derived) != ("jk2/pit2", "jk2/pit", "retail", True):
                raise ValueError(f"Unsupported derived map {row.name}")
        else:
            if row.derived or row.source != f"maps/{stem}.bsp":
                raise ValueError(f"Source mismatch for {row.name}")
            if row.profile == "standalone_post":
                supported = title == "jk2" and stem == STEMS["post"]
            elif row.profile == "pit":
                supported = title == "jk2" and stem == "pit"
            else:
                supported = title == "jk3" and stem == row.profile and stem in ("yavin1b", "yavin1")
            if not supported or row.lighting != ("retail" if row.profile == "pit" else "grouped"):
                raise ValueError(f"Unsupported release recipe for {row.name}")
        if title == "jk2":
            standalone.add(stem)
        if include_standalone or not row.profile.startswith("standalone_"):
            jobs.append(row)
    if standalone != set(package_jkx_windows.recipe()["maps"]):
        raise ValueError("Standalone map recipes differ from the native whitelist")
    return jobs


class Recipe:
    def __init__(self, name):
        self.name = name
        self.lines = []
        self.required = []

    def emit(self, directive, *args):
        if any(not arg or any(c in arg for c in '"\\\r\n') for arg in args):
            raise ValueError(args)
        self.lines.append(directive + "".join(f' "{arg}"' for arg in args))

    def command(self, *args):
        self.emit("command", *args)

    def convert(self, *args):
        self.command("jkxQ3Convert", *args)

    def academy(self, *args):
        self.convert("--title", "jk3", "--namespace", "jk3", *args)

    def campaign(self, *args):
        self.convert("--title", "jk3", "campaign-assets", RETAIL, *args)

    def require(self, *paths):
        self.required.extend(paths)

    def compile(self, *suffixes):
        self.emit("restart")
        path = f"maps/{self.name}"
        self.command(
            "dmap",
            "savePath",
            "shadowOpt",
            "1",
            path if self.name.startswith("jk2/") else self.name,
        )
        for suffix in ("map", "entities.json", "proc", "cm", "aas32", *suffixes):
            self.require(f"{path}.{suffix}")
        return self.record("map")

    def record(self, keyword):
        for output in self.required:
            self.emit("require", output)
        body = "".join(f"    {line}\n" for line in self.lines)
        # The same commands once consumed every PK3 in the input directory.
        sources = " ".join(retail_names(self.name.partition("/")[0]))
        digest = hashlib.sha256(
            f"{VERSION}\n{self.name}\n{sources}\n{body}".encode("ascii")
        ).hexdigest()
        return f'{keyword} "{self.name}" "{digest}" {{\n{body}}}\n'


def outcast_hud_outputs(recipe):
    recipe.require("materials/jk2/view_border.mtr", "def/jk2_credits.def", "materials/jk2/items.mtr",
                   "strings/english_jk2_results.lang", "def/jk2_hud_menu.def", "materials/jk2/portraits.mtr",
                   "def/jk2mp_portraits.def", "materials/jk2/targeting.mtr", "sound/jk2_targeting.sndshd")


def outcast_saber_sounds(recipe):
    for cue, ext in (("saberspin", "wav"), ("saberhit", "mp3")):
        recipe.convert("--namespace", "jk2", "sound", RETAIL, f"sound/weapons/saber/{cue}.{ext}", cue)
        recipe.require(f"sound/jk2/{cue}.wav")


def standalone_post():
    """Setup exports the standalone scene. Only the lazy worker runs dmap."""
    plan = package_jkx_windows.recipe()
    stem = STEMS["post"]
    recipe = Recipe("jk2/" + stem)
    for phase in plan["phases"]:
        for cmd in phase["commands"]:
            recipe.command(*cmd)
        recipe.require(*phase["outputs"])
    outcast_hud_outputs(recipe)
    outcast_saber_sounds(recipe)
    for cmd in plan["maps"][stem]["commands"]:
        recipe.command(*cmd)
    recipe.emit("restart")
    for suffix in ("map", "script", "entities.json", "sightgrid", "waypoints"):
        recipe.require(f"maps/{recipe.name}.{suffix}")
    recipe.required = list(dict.fromkeys(recipe.required))
    return recipe.record("setup")


def pit():
    plan = package_jkx_windows.recipe()
    recipe = Recipe("jk2/pit")
    # Keep the player, saber, HUD and Tavion phases in standalone setup order.
    phases = {
        "jk2-movement",
        "disintegration",
        "jk2-arena-text",
        "jk2-hud-holdables",
        "sound",
        "force-puff",
        "bryar",
        "arsenal",
        "score",
        "force-audio",
        "tavion",
        "duel-media",
    }
    shared = {
        "jk2-shuttle-guards",
        "jk2-base-security",
        "jk2-default-imperial",
        "jk2-e11-effects",
        "jk2-npc-voices",
        "jk2-npc-footsteps",
        "jk2-mp-splashes",
        "jk2-anim-sounds",
        "jk2-victory",
        "jk2-classic-datapad",
        "jk2-classic-hud",
        "jk2-light-amp-goggles",
        "jk2-bacta",
    }
    for phase in plan["phases"]:
        if phase["name"] in phases:
            for cmd in phase["commands"]:
                recipe.command(*cmd)
            recipe.require(*phase["outputs"])
        elif phase["name"] in {"foundation", "actors", "objects"}:
            for cmd, output in zip(phase["commands"], phase["outputs"], strict=False):
                if cmd[1] in shared:
                    recipe.command(*cmd)
                    recipe.require(output)
                    if cmd[1] == "jk2-classic-hud":
                        outcast_hud_outputs(recipe)
    outcast_saber_sounds(recipe)
    for cmd in plan["maps"]["pit"]["commands"]:
        recipe.command(*cmd)
    return recipe.compile("waypoints")


def academy_cast(recipe, stem):
    for model, actor in (
        ("jedi_hm", "jaden"),
        ("reborn", "academy_reborn"),
        ("rosh_penin", "rosh_penin"),
    ):
        base = f"models/players/{model}"
        recipe.academy(
            "skeletal-skin",
            RETAIL,
            base + "/model.glm",
            HUMANOID,
            base + "/model_default.skin",
            actor,
            "actor-fill",
        )
        recipe.require(f"models/jk3/{actor}.md5mesh", f"def/jk3_{actor}.def")
    recipe.academy(
        "skeletal-skin",
        RETAIL,
        "models/weapons2/blaster_pistol/blaster_pistol_w.glm",
        "*default",
        "-",
        "academy_pistol",
    )
    for rig, name, pose, speed in (
        (
            "models/players/_humanoid_yavin1b/_humanoid_yavin1b.gla",
            "yavin1b_cin_46",
            "BOTH_CIN_46",
            "0",
        ),
        (HUMANOID, "rosh_penin_walk", "BOTH_WALK1", "90"),
        (HUMANOID, "rosh_penin_run", "BOTH_RUN1", "300"),
        (HUMANOID, "rosh_penin_pull", "BOTH_FORCEPULL", "0"),
    ):
        recipe.academy(
            "skeletal-clip",
            RETAIL,
            "models/players/rosh_penin/model.glm",
            rig,
            name,
            pose,
            speed,
            "anatomical",
        )
    # Character() binds the opening cinematic aliases even for followup actors.
    recipe.campaign("cast-plan")
    recipe.emit("jobs", "jobs/cast.txt")
    for family in ("jedi_tf", "jedi_hm", "jedi_hf", "jedi_kdm", "jedi_rm", "jedi_zf"):
        recipe.academy(
            "skeletal-skin",
            RETAIL,
            f"models/players/{family}/model.glm",
            HUMANOID,
            "playerchoice",
            family,
            "actor-fill",
        )
        recipe.campaign("character", family)
        recipe.require(f"def/jk3_character_{family}.def")
    recipe.campaign("jaden")
    recipe.campaign("rosh_penin")
    # Duelist gait jobs supply aliases used by the base Reborn declaration.
    recipe.campaign("duelists-plan")
    recipe.emit("jobs", "jobs/duelists.txt")
    recipe.campaign("duelists")
    recipe.campaign("academy_reborn")
    recipe.campaign("cast")
    recipe.campaign("students-plan")
    recipe.emit("jobs", "jobs/cast.txt")
    recipe.campaign("students")
    recipe.require(
        "def/jk3_duelists.def",
        "def/jk3_intro.def",
        "def/jk3_students.def",
    )
    if stem == "yavin1b":
        recipe.campaign("followup-plan")
        recipe.emit("jobs", "jobs/yavin1b.txt")
        recipe.campaign("followup")
        recipe.require(
            "def/jk3_yavin1b_cast.def",
            "def/jk3_cultist1_voice.def",
            "sound/jk3_cultist1.sndshd",
            "af/jk3_humanoid.af",
            "sound/jk3_howler.sndshd",
        )


def academy_interface(recipe):
    """Run after the saber and footstep jobs that supply the preview library."""
    recipe.campaign("moves")
    recipe.require("def/jk3_moves.def", "materials/jk3/moves.mtr", "textures/jk3/classic/datapad2.jpg",
                   "sound/jk3_moves.sndshd",
                   "sound/jk3/moves_button.wav", "sound/jk3/moves_esc.wav")
    for cue in ("player_roll1", "weapons_force_jump", *(f"weapons_saber_saberhup{i}" for i in range(1, 7))):
        recipe.require(f"sound/jk3/anim_{cue}.wav")
    recipe.campaign("saber-menu")
    recipe.require("materials/jk3/saber_menu.mtr", "sound/jk3_saber_menu.sndshd")
    recipe.campaign("vehicle-hud")
    recipe.require("materials/jk3/vehicle_hud.mtr")
    # Mission briefings animate four dedicated models, independently of scoreboard portraits.
    recipe.campaign("portraits-plan")
    recipe.emit("jobs", "jobs/portraits.txt")
    recipe.campaign("portraits")
    recipe.require("def/jk3_portraits.def")
    for actor in ("kyle", "luke", "protocol", "wedge"):
        recipe.require(f"models/jk3/portrait_{actor}.md5mesh")
    recipe.campaign("selection")
    recipe.require("def/jk3_selection.def", "materials/jk3/selection.mtr")
    for language in ("english", "french", "german", "spanish"):
        for table in ("moves", "saber_menu", "selection", "selector", "objectives"):
            recipe.require(f"strings/{language}_jk3_{table}.lang")


def academy(stem):
    recipe = Recipe("jk3/" + stem)
    recipe.convert("--title", "jk3", "movement-media", RETAIL)
    recipe.require("materials/jk3_movement.mtr", "sound/jk3_movement.sndshd",
                   "textures/jk3/movement/shadow.tga", "textures/jk3/movement/splash.jpg")
    recipe.convert("--title", "jk3", "arena-text", RETAIL)
    recipe.require(*arena_text_outputs("jk3"))
    recipe.convert("--title", "jk3", "jk3-classic-hud", RETAIL)
    recipe.require("def/jk3_credits.def", "sound/jk3_credits.sndshd", "materials/jk3/items.mtr",
                   "strings/english_jk3_results.lang", "sound/jk3/credits_light.wav", "sound/jk3/credits_dark.wav")
    recipe.require("materials/jk3/portraits.mtr", "def/jk3mp_portraits.def", "materials/jk3/targeting.mtr", "sound/jk3_targeting.sndshd")
    recipe.require("materials/jk3/view_border.mtr")
    recipe.require("def/jk3_classic.def", "sound/jk3_classic.sndshd", "materials/jk3/classic.mtr",
                   "strings/english_jk3_classic.lang")
    for cue, source in (("hud_select", "sound/interface/sub_select.mp3"),
                        ("hud_change", "sound/weapons/change.wav"),
                        ("noforce", "sound/weapons/force/noforce.mp3")):
        recipe.convert("--title", "jk3", "sound", RETAIL, source, cue)
        recipe.require(f"sound/jk3/{cue}.wav")
    for task in (
        "environment",
        "presentation",
        "disintegration",
        "concussion-beam",
        "hud-holdables",
        "arsenal",
    ):
        recipe.campaign(task)
    recipe.require(
        "materials/jk3/env.mtr",
        "def/jk3_presentation.def",
        "materials/jk2/disintegration.mtr",
        "effects/jk2/disruptor_death_smoke.fx",
        "materials/jk3/concussion_beam.mtr",
        "effects/jk3/concussion_beam.fx",
        "effects/jk3/concussion_ring.fx",
        "def/jk3_holdables.def",
        "def/jk3_arsenal_data.def",
        "models/vegetation.wind",
    )
    recipe.convert("--title", "jk3", "jk3-score", RETAIL)
    recipe.require("def/yavin_score.def", "sound/yavin_score.sndshd")
    recipe.campaign("sabers")
    recipe.emit("jobs", "jobs/sabers.txt")
    recipe.require("def/jk3_sabers.def", "sound/jk3_sabers.sndshd", "textures/jk3/swordtrail.jpg",
                   "textures/jk3/saberburnmark2.tga", "textures/jk3/saberglowmark.jpg")
    recipe.convert("--title", "jk3", "saber-bounce", RETAIL)
    recipe.convert("--title", "jk3", "jk3-punch", RETAIL)
    recipe.require("textures/jk3/melee/steam.jpg", "effects/jk3/melee.fx", "sound/jk3_melee.sndshd",
                   "materials/jk3/melee.mtr", *(f"sound/jk3/melee/punch{i}.wav" for i in range(1, 5)))
    recipe.campaign("footsteps")
    recipe.emit("jobs", "jobs/voice.txt")
    academy_interface(recipe)
    for speaker in ("rosh", "jaden_male"):
        recipe.campaign("voice", speaker)
        recipe.emit("jobs", "jobs/voice.txt")
    academy_cast(recipe, stem)
    movies = ("jk0101_sw", "ja01", "ja02")
    if stem == "yavin1b":
        movies += ("ja03",)
    for movie in movies:
        recipe.academy("roq", RETAIL, f"video/{movie}.roq", movie)
        recipe.require(f"video/jk3/{movie}.roq")
    recipe.campaign("movies", stem)
    recipe.require(
        "def/jk3_opening_movies.def",
        "materials/jk3/opening.mtr",
        "sound/jk3_opening.sndshd",
    )
    if stem == "yavin1b":
        recipe.academy("sight-grid", BSP, stem)
        recipe.require(f"maps/jk3/{stem}.sightgrid")
    recipe.academy(
        "scene",
        BSP,
        "0",
        stem,
        RETAIL,
        "trim-lights",
        "8",
        "64",
        "surface-lights",
        "group-points",
        "brush-world",
    )
    if stem == "yavin1":
        # Nine student spawnscript bindings share four retail programs.
        callbacks = []
        for pose in ("leaning", "sitting1", "sitting2", "standing"):
            script = f"jedi_stud_{pose}"
            callback = f"{stem}_{script}"
            recipe.academy(
                "icarus-translate",
                RETAIL,
                f"scripts/{stem}/{script}.ibi",
                callback,
                "actor-spawn",
            )
            callbacks.append(callback)
        recipe.campaign("link-scene", stem, *callbacks)
    else:
        recipe.campaign("captions", stem)
    recipe.require(f"lipsync/jk3_{stem}_captions.lipsync")
    # Dialogue cue numbers and foliage model names are assigned by scene export.
    recipe.campaign("voice", "jaden_fmle", stem)
    recipe.emit("jobs", "jobs/voice.txt")
    recipe.require(
        "def/jk3_jaden_fmle_voice.def",
        "sound/jk3_jaden_fmle.sndshd",
        "lipsync/jk3_jaden_fmle.lipsync",
    )
    recipe.campaign("vegetation", stem)
    return recipe.compile("script", "foliage")


def lighting_maps():
    # Derived and standalone maps have independent bakes even when they
    # share an export recipe or don't appear in the interactive menu.
    return [row.name for row in release_rows(MAP_LIST.read_text(encoding="ascii"), include_standalone=True)]


def recipes():
    return {row.name: pit() if row.profile == "pit" else academy(row.profile)
            for row in release_rows(MAP_LIST.read_text(encoding="ascii"))}


def catalog():
    return "".join(recipes().values()) + standalone_post()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path)
    output = parser.parse_args().output
    output.parent.mkdir(exist_ok=True, parents=True)
    output.write_text(catalog(), encoding="ascii", newline="\n")
