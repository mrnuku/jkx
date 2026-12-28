# Copyright (C) 2026 JKX
"""Verify Academy NPC authority and animation clocks on two staged Vulkan clients."""

import argparse
from contextlib import ExitStack
from functools import cache
import math
from pathlib import Path
import re
import time

import jkx_mp_prediction as net


ARENA = "jk3/pit_mp_replication"
ACTORS = {"r5d2": 1100, "wampa": 128}
# Minimum server recovery before the next bite, from CreatureStrikeJK3MP.
# The two long attacks also add up to 200 ms, then wait for the next AI tick.
BITES = {
    "howler": {"BOTH_ATTACK1": 1700},
    "minemonster": {"BOTH_ATTACK1": 850, "BOTH_ATTACK2": 1250, "BOTH_ATTACK3": 850, "BOTH_ATTACK4": 1750},
}
# The east platform spans x=1008..1248 and y=-1184..-992. Leave separate
# sight lines to both existing deathmatch starts on the opposite platform.
SCENARIOS = {
    "reuse": {"r5d2": (1100, -1080)},
    "mission": {"r5d2": (1100, -1080)},
    "default": {kind: (x, -1080) for kind, x in ACTORS.items()},
    "droids": {
        "r2d2": (1056, -1144), "r2d2_imp": (1130, -1144), "gonk": (1204, -1144),
        "r5d2": (1056, -1080), "r5d2_imp": (1130, -1080),
        "protocol": (1056, -1016), "protocol_imp": (1130, -1016),
    },
    **{scenario: {"luke": (792, -1092), "alora_dual": (858, -1092)} for scenario in ("jedi", "jedi-lock")},
    "knockdown": {"wampa": (792, -1092), "stormtrooper": (866, -1092)},
    # Both starts look toward this midpoint. Whichever client gets the
    # north start, its opponent and the waiting soldier are in front.
    "grapple": {"stormtrooper": (312, -1080)},
    # Either player start is 48 units away. Slot zero is inside the
    # 256-unit patrol shortcut and the 54-unit horizontal bite threshold.
    **{kind: {kind: (312, -1080)} for kind in BITES},
    "infantry": {"stormtrooper": (1100, -1144), "stcommander": (1100, -1080), "stofficer": (1100, -1016)},
}
JEDI_LOCK = """
scriptEvent float jkxSetScriptField(string field, string value);
void beginDuel(entity luke) {
    entity alora;
    while (sys.getcvar("missionProbe") != "duel") { sys.waitFrame(); }
    alora = sys.getEntity("probe_alora_dual");
    sys.println("DUEL_LUKE " + luke.jkxSetScriptField("SET_BEHAVIOR_STATE", "bs_default"));
    sys.println("DUEL_ALORA " + alora.jkxSetScriptField("SET_BEHAVIOR_STATE", "bs_default"));
}
"""
KNOCKDOWN = """
scriptEvent float jkxSetScriptField(string field, string value);
void beginHunt(entity hunter) {
    entity victim;
    float trial;
    vector spot;
    while (!sys.getEntity("*1")) { sys.waitFrame(); }
    sys.wait(10);
    victim = sys.getEntity("probe_stormtrooper");
    sys.println("HUNT_STARTED " + hunter.jkxSetScriptField("SET_BEHAVIOR_STATE", "bs_default"));
    // A non-staggering backhand can leave the waiting victim beyond
    // melee range. Restage only after five stationary seconds apart.
    for (trial = 1; trial < 8; trial++) {
        sys.wait(8);
        spot = victim.getOrigin();
        sys.wait(5);
        if (hunter.distanceTo(victim) > 144 && victim.distanceToPoint(spot) < 1) {
            sys.println("HUNT_RESET");
            hunter.setOrigin('792 -1092 -31');
            victim.setOrigin('866 -1092 -31');
        }
    }
}
"""
REUSE = """
void delayedOrder(entity oldActor) {
    sys.println("REUSE_ORDER_STARTED");
    sys.wait(4);
    sys.println("REUSE_ORDER_STALE");
}

void recycleActor(entity controller) {
    entity oldActor;
    entity replacement;
    while (!sys.getEntity("*1")) { sys.waitFrame(); }
    // Let both clients' transient spawn entities retire before measuring
    // slot reuse. An earlier slot becoming free would invalidate the pair.
    sys.wait(10);
    sys.setSpawnArg("origin", "1180 -1080 220");
    sys.setSpawnArg("npc_map_health", "20000");
    sys.setSpawnArg("spawnscript", "delayedOrder");
    sys.setSpawnArg("name", "old_jedi");
    oldActor = sys.spawn("jk3_arena_npc_luke");
    sys.wait(3);
    oldActor.remove();
    sys.waitFrame();
    sys.setSpawnArg("origin", "1180 -1080 220");
    sys.setSpawnArg("name", "new_droid");
    replacement = sys.spawn("jk3_arena_npc_gonk");
    sys.wait(2);
    sys.println("REUSE_WINDOW_CLOSED");
}
"""
DESTINATION = "jk3/ffa2"
MISSION_ENTITIES = b"""
{
"classname" "script_runner"
"name" "mission_world"
"world_spawn" "1"
"function" "missionWorld"
}
{
"classname" "script_runner"
"name" "mission_notice"
"origin" "312 -1080 232"
"function" "missionNotice"
"count" "1"
"delay" "0.25"
}
{
"classname" "world_target"
"name" "mission_package"
"source_classname" "target_print"
"message" "@MP_SVGAME_PLCONNECT"
}
{
"classname" "world_target"
"name" "mission_exit"
"source_classname" "target_level_change"
"mapname" "ffa2"
"function" "missionExit"
}
"""
MISSION = """
scriptEvent float jkxFloatVar(string name, float operation, float value);
scriptEvent float jkxTextVar(string name, float operation, string value);
scriptEvent float jkxGetFloatVar(string name);
scriptEvent float jkxScriptSignal(string name, float publish);
scriptEvent void jkxArenaPrint(string text);
scriptEvent float jkxArenaSound(string shader, string channel);

void main() {
    sys.println("MISSION_CAMPAIGN_MAIN");
}

void missionNotice(entity owner) {
    sys.println("MISSION_NOTICE_USE");
    if (owner.jkxGetFloatVar("missionCount") != 3) { return; }
    if (!owner.jkxScriptSignal("missionSignal", 0)) { return; }
    if (owner.jkxScriptSignal("missionSignal", 0)) { return; }
    owner.jkxArenaSound("sound/jk3/deployables/attach", "CHAN_VOICE");
    owner.setOrigin('400 -1080 232');
    owner.jkxArenaPrint("@MP_SVGAME_PLCONNECT");
    owner.jkxArenaPrint("!Probe @@@PLCONNECT.");
    sys.trigger(sys.getEntity("mission_package"));
    owner.jkxArenaPrint("!MISSION_READY");
}

void missionExit(entity owner) {
    sys.println("MISSION_EXIT_USE");
}

void missionWorld(entity owner) {
    entity notice;
    while (sys.getcvar("missionProbe") != "ready") { sys.waitFrame(); }
    sys.println("MISSION_WORLD_RUN");
    if (!owner.jkxFloatVar("missionCount", 0, 0)) { return; }
    if (!owner.jkxFloatVar("missionCount", 1, 4)) { return; }
    if (!owner.jkxFloatVar("missionCount", 1, -3)) { return; }
    if (owner.jkxGetFloatVar("missionCount") != 1) { return; }
    if (!owner.jkxTextVar("missingRegister", 3, "ignored")) { return; }
    if (!owner.jkxTextVar("missionCount", 3, "+2")) { return; }
    if (!owner.jkxScriptSignal("missionSignal", 1)) { return; }
    notice = sys.getEntity("mission_notice");
    sys.trigger(notice);
    sys.trigger(notice);
    while (sys.getcvar("missionProbe") != "travel") { sys.waitFrame(); }
    sys.trigger(sys.getEntity("mission_exit"));
}
"""
WEAPONS = {"stormtrooper": "weapon_e11", "stcommander": "weapon_repeater", "stofficer": "weapon_flechette"}
POSE = re.compile(
    r"JKX_NPC_POSE role=(\w+) entity=(\d+) spawn=(-?\d+) name=(\S+) type=(\w+) model=(\S+) "
    r"time=(\d+) origin=([-\d.,]+) yaw=[-\d.]+ channel=(\d+) anim=(\S+) start=(-?\d+) frame=(\d+)"
)
CONTACT = re.compile(
    r"JKX_NPC_CONTACT role=(\w+) entity=(\d+) spawn=(-?\d+) time=(\d+) "
    r"anim=(BOTH_(?:RUN|WALK|CROUCH1WALK|STRAFE)\w*) start=(-?\d+) offset=(-?\d+) "
    r"rate=([\d.]+) phase=(-?\d+) side=([01]) ankle=[-\d.]+,[-\d.]+,([-\d.]+) support=1 floor=([-\d.]+)"
)


def overlay(cleanup, scenario="default"):
    relative = Path("jkx/maps") / (ARENA + ".map")
    # Packaged maps take precedence over a same-name profile map.
    source = net.RUNTIME / "jkx/maps/jk3/pit_mp_contact.map"
    data = source.read_bytes()
    scripted = scenario in ("reuse", "mission", "knockdown", "jedi-lock")
    if scripted:
        data = data.replace(b'"classname" "worldspawn"', b'"classname" "worldspawn"\n"arena_script" "1"', 1)
    if scenario == "mission":
        for suffix in (".map", ".proc"):
            if not (net.RUNTIME / "jkx/maps" / (DESTINATION + suffix)).is_file():
                raise RuntimeError(f"Missing staged mission destination {DESTINATION}{suffix}")
        data += MISSION_ENTITIES
    if scenario != "default":
        declarations = net.RUNTIME / "jkx/def/jk3_arena_npcs.def"
        if declarations.is_file():
            available = set(re.findall(r"(?m)^entityDef\s+jk3_arena_npc_(\w+)\s*\{",
                                       declarations.read_text(errors="replace")))
            missing = SCENARIOS[scenario].keys() - available
            if missing:
                raise RuntimeError(f"Staged arena-actors missing {sorted(missing)} in {declarations}")
    facing = '"angle" "180"\n' if scenario == "infantry" else ""
    for kind, (x, y) in SCENARIOS[scenario].items():
        actor_model(kind)
        z = 220
        if scripted:
            facing = '"spawnscript" "recycleActor"\n'
        if scenario in ("jedi", "jedi-lock"):
            z = -31
            # Keep both combatants alive for the late peer without changing
            # their targeting, rank, attack timing or motion.
            angle = 0 if kind == "luke" else 180
            facing = f'"angle" "{angle}"\n"npc_map_health" "20000"\n"trace_foot_contacts" "1"\n'
            if scenario == "jedi-lock":
                facing += '"behavior" "bs_wait"\n'
                if kind == "luke":
                    facing += '"spawnscript" "beginDuel"\n'
        if scenario == "knockdown":
            # The Wampa's normal acquisition sees the nearest humanoid on the
            # pit floor. A wait order gives the victim no directional get-up
            # input. Leave the attack choice, hit test and fall roll untouched.
            z = -31
            # A first strike can precede even the first client snapshot.
            # Release the hunter only once the late observer has joined.
            facing = ('"angle" "0"\n"behavior" "bs_wait"\n"spawnscript" "beginHunt"\n' if kind == "wampa" else
                      '"angle" "180"\n"behavior" "bs_wait"\n"npc_map_health" "20000"\n')
        if scenario == "grapple":
            facing = '"angle" "90"\n"behavior" "bs_wait"\n"npc_map_health" "200"\n'
        if scenario in BITES:
            facing = '"angle" "90"\n'
            if scenario == "howler":
                # The free-team Howler profile otherwise takes the default
                # branch. Exercise the enemy-only NPC_RunBehavior decision.
                facing += '"npc_team" "team_enemy"\n"npc_enemy_team" "team_player"\n'
        data += (f'\n{{\n"classname" "jk3_arena_npc_{kind}"\n"name" "probe_{kind}"\n'
                 f'"origin" "{x} {y} {z}"\n{facing}}}\n').encode()
    # Keep the staged geometry, collision and declarations identical on all peers.
    for role in ("server", "client1", "client2"):
        path = net.OUT / role / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        if scripted and role == "server":
            script = path.with_suffix(".script")
            with script.open("x", encoding="utf-8") as stream:
                cleanup.callback(script.unlink, missing_ok=True)
                if scenario == "mission":
                    stream.write(MISSION)
                stream.write({"knockdown": KNOCKDOWN, "jedi-lock": JEDI_LOCK}.get(scenario, REUSE))
        for suffix in (".cm", ".proc"):
            companion = path.with_suffix(suffix)
            with companion.open("xb") as stream:
                cleanup.callback(companion.unlink, missing_ok=True)
                stream.write(source.with_suffix(suffix).read_bytes())
        with path.open("xb") as stream:
            cleanup.callback(path.unlink, missing_ok=True)
            stream.write(data)


@cache
def actor_model(kind):
    # ExportArenaNPC reuses media for identical model/skin/rig/scale/voice keys.
    # The class still owns a separate profile, weapon and attack clock.
    declarations = (net.RUNTIME / "jkx/def/jk3_arena_npcs.def").read_text(errors="replace")
    profile = re.findall(rf"(?m)^entityDef\s+jk3_arena_npc_{re.escape(kind)}\s*\{{([^}}]*)\}}", declarations)
    if len(profile) != 1 or f'"npc_type" "{kind}"' not in profile[0]:
        raise RuntimeError(f"Expected a unique arena NPC profile for {kind}")
    if kind == "minemonster":
        # This Academy profile explicitly uses the Outcast rig.
        if '"model" "minemonster_model"' not in profile[0]:
            raise RuntimeError("Missing Academy Mine Monster model binding")
        rig = (net.RUNTIME / "jkx/def/minemonster.def").read_text(errors="replace")
        if not re.search(r"(?m)^model\s+minemonster_model\s*\{", rig):
            raise RuntimeError("Missing staged jk2-mine-media model declaration")
        return "minemonster_model"
    model = re.findall(r'(?m)^"model"\s+"(jk3_arena_npc_\w+_model)"', profile[0])
    if len(model) != 1 or not re.search(rf"(?m)^model\s+{model[0]}\s*\{{", declarations):
        raise RuntimeError(f"Missing arena model declaration for {kind}")
    return model[0]


def samples(log, role, kind):
    expected_model = actor_model(kind)
    result = {}
    for side, entity, spawn, name, actor, model, tick, origin, channel, anim, start, frame in POSE.findall(log):
        if side != role or actor != kind:
            continue
        # Face.inl holds the first expression frame with SetFrame. GetFrameNumber
        # returns the zero-based frame for that blend and one-based playback otherwise.
        held_face = channel == "3" and start == "0" and anim.startswith("FACE_")
        held_lock = channel in ("1", "2") and start == "0" and anim.startswith("BOTH_LK_")
        if model != expected_model or (int(frame) < 1 and not (held_face or held_lock)):
            raise RuntimeError(f"{kind} invalid {role} model or frame: {model} {frame}")
        key = (entity, spawn, channel, anim, start)
        result.setdefault(key, []).append((int(tick), tuple(map(float, origin.split(","))), int(frame), name))
    return result


def verify_join(kind, identity, authority, peers):
    entity, spawn = identity
    if not re.search(rf"JKX_NPC_BEGIN entity={entity} type={kind} team=\d+ hp=[1-9]\d* ", authority):
        raise RuntimeError(f"No live server begin for {kind} entity={entity}")
    first_ticks = sorted({tick for key, group in samples(peers[0], "replica", kind).items()
                          if key[:2] == identity for tick, _, _, name in group if name == "probe_" + kind})
    snaps = [tick for key, group in samples(peers[1], "snap", kind).items()
             if key[:2] == identity for tick, _, _, name in group if name == "probe_" + kind]
    if len(first_ticks) < 2 or not snaps or min(snaps) <= first_ticks[1]:
        raise RuntimeError(f"Missing late snap for {kind} spawn={spawn}: first={first_ticks[:2]} snaps={snaps}")
    print(f"late join {kind} spawn={spawn} first={first_ticks[1]} snap={min(snaps)}")
    return min(snaps)


def verify_contacts(authority, peers, joined):
    """Compare supported leg playback after the late observer received both actors."""
    since = max(joined.values())

    def contacts(log, role):
        groups = {}
        for side, entity, spawn, tick, anim, start, offset, rate, phase, foot, ankle, floor in CONTACT.findall(log):
            if side != role or (entity, spawn) not in joined or int(tick) < since or float(rate) <= 0:
                continue
            key = entity, spawn, anim, start, offset, rate
            gaps = groups.setdefault(key, {}).setdefault((int(tick), int(phase)), {})
            gaps[foot] = round(float(ankle) - float(floor), 3)
        return groups

    server = contacts(authority, "server")
    for index, log in enumerate(peers, 1):
        replica = contacts(log, "replica")
        matches = []
        for key, samples in replica.items():
            for (tick, phase), gaps in samples.items():
                for (stamp, base), heights in server.get(key, {}).items():
                    if len(gaps) != 2 or len(heights) != 2 or abs(tick - stamp) > 160:
                        continue
                    # AnimTime truncates scaled milliseconds. Samples across a
                    # native cycle wrap cannot witness an unwrapped interval.
                    error = phase - base - (tick - stamp) * float(key[-1])
                    if abs(error) <= 1:
                        matches.append((abs(tick - stamp), key, stamp, tick, base, phase, heights, gaps))
        if not matches:
            raise RuntimeError(f"No supported Jedi gait with matching phase on client{index} after {since}: "
                               f"server={list(server)[-6:]} replica={list(replica)[-6:]}")
        _, key, stamp, tick, base, phase, heights, gaps = min(matches, key=lambda match: match[0])
        print(f"client{index} Jedi contacts {key} time={stamp}/{tick} phase={base}/{phase} "
              f"ankle above floor server={heights} replica={gaps}")


def wait_bites(jobs, logs, kind):
    """Match two consecutive authoritative strikes after the late viewer arrives."""
    deadline = time.monotonic() + 40
    expected = BITES[kind]
    while time.monotonic() < deadline:
        if any(job.poll() is not None for job in jobs):
            raise RuntimeError(f"A peer exited during {kind} combat")
        traces = [samples(path.read_text(errors="replace"), "replica" if i else "server", kind)
                  for i, path in enumerate(logs)]
        attacks = []
        for key in traces[0]:
            _, _, channel, clip, start = key
            if channel != "0" or not clip.startswith("BOTH_ATTACK"):
                continue
            if clip not in expected:
                raise RuntimeError(f"Unexpected {kind} attack: {clip}")
            attacks.append(key)
        attacks.sort(key=lambda key: int(key[4]))
        for first, second in zip(attacks, attacks[1:]):
            if first[:2] != second[:2]:
                raise RuntimeError(f"Unexpected {kind} replacement: {first} -> {second}")
            gap = int(second[4]) - int(first[4])
            if gap < expected[first[3]]:
                raise RuntimeError(f"{kind} restarted {first[3]} after only {gap} ms")
            if all(any(name == f"probe_{kind}" and tick >= int(key[4]) for tick, _, _, name in trace.get(key, ()))
                   for trace in traces for key in (first, second)):
                print(f"{kind} shared bites spawn={first[1]} attacks={first[3:]} -> {second[3:]} gap={gap} ms")
                return
        time.sleep(0.5)
    raise RuntimeError(f"No consecutive {kind} bites on both clients. Last server attacks={attacks[-4:]}")


def verify_fire(authority):
    for kind, weapon in WEAPONS.items():
        cue = f"WEAPON_CUE actor=probe_{kind} weapon={weapon} alt=0 "
        if cue not in authority:
            raise RuntimeError(f"No authoritative {weapon} fire by probe_{kind}")
        print(f"server {kind} {weapon} shots={authority.count(cue)}")
    # The shared bolt launcher logs actual post-launch velocity and damage.
    bolts = re.findall(r"E11_LAUNCH time=\d+ shooter=probe_stormtrooper speed=(\d+) damage=(\d+)", authority)
    if not bolts or any(damage != "10" or abs(int(speed) - 2300) > 2 for speed, damage in bolts):
        raise RuntimeError(f"Unexpected Academy NPC E-11 launches: {bolts[:8]}")


def verify_look(authority, peers):
    """Check that the server's target reaches both the original and the late observer."""
    gaze = re.compile(
        r"JKX_NPC_LOOK role=(\w+) entity=(\d+) time=\d+ target=(-?\d+) desired=[-\d.]+ "
        r"chest=([-\d.]+) neck=([-\d.]+) head=([-\d.]+) active=1"
    )

    def targets(log, role):
        pairs = set()
        for source, actor, target, chest, neck, head in gaze.findall(log):
            if source != role or int(target) < 0:
                continue
            # Sampling can differ by one command. Compare ownership and
            # local joint weights, never exact angles across peer clocks.
            x, y, z = map(float, (chest, neck, head))
            if abs(3 * x - y) > .025 or abs(2 * y - z) > .025 or not -33 <= z <= 30:
                raise RuntimeError(f"Bad {role} gaze split {actor=} {target=} {x=} {y=} {z=}")
            pairs.add((actor, target))
        return pairs

    sent = targets(authority, "server")
    for slot, log in enumerate(peers, 1):
        shared = sent & targets(log, "replica")
        expected = {key[0] for kind in WEAPONS for key in samples(authority, "server", kind)}
        if not expected or expected - {actor for actor, _ in shared}:
            raise RuntimeError(f"Missing infantry gaze on client{slot}, {expected=} {shared=}")
        print(f"client{slot} infantry look pairs {sorted(shared)}")


def knockdown_cycle(authority, peers):
    """Find a single complete hit, fall and ordinary recovery visible to both clients."""
    wampas = set(re.findall(r"JKX_NPC_BEGIN entity=(\d+) type=wampa ", authority))
    hits = {(victim, int(tick)) for attacker, victim, tick in re.findall(
        r"JKX_NPC_BEAST_HIT attacker=(\d+) victim=(\d+) time=(\d+) knock=1\b", authority) if attacker in wampas}
    falls = [(victim, int(tick), int(hold), int(until)) for victim, tick, hold, until in re.findall(
        r"JKX_NPC_KNOCKDOWN entity=(\d+) time=(\d+) hold=(\d+) until=(\d+)", authority)]
    recovered = [(victim, int(tick)) for victim, tick in re.findall(
        r"JKX_NPC_RECOVERED entity=(\d+) time=(\d+)", authority)]
    if not recovered:
        return None
    traces = [samples(authority, "server", "stormtrooper")]
    traces.extend(samples(data, "replica", "stormtrooper") for data in peers)
    common = set(traces[0]).intersection(*traces[1:])
    for victim, tick, hold, until in falls:
        if (victim, tick) not in hits:
            continue
        if until != tick + 1100 or hold not in (0, 130):
            raise RuntimeError(f"Incorrect Wampa fall time={tick} hold={hold} until={until}")
        # Another strike can knock down the same actor during either pose.
        # It starts a fresh deadline and cannot finish the earlier cycle.
        interrupted = min((t for actor, t, _, _ in falls if actor == victim and t > tick), default=math.inf)
        done = next((t for actor, t in recovered if actor == victim and tick < t < interrupted), None)
        if done is None:
            continue
        interval = authority.split(f"JKX_NPC_KNOCKDOWN entity={victim} time={tick} ", 1)[1]
        if "HUNT_RESET" in interval.split(f"JKX_NPC_RECOVERED entity={victim} time={done}", 1)[0]:
            continue
        for key in common:
            entity, spawn, channel, clip, start = key
            if (entity, channel, clip, int(start)) != (victim, "0", "BOTH_KNOCKDOWN1", tick):
                continue
            for rise in common:
                if rise[:4] != (entity, spawn, channel, "BOTH_GETUP1"):
                    continue
                up = int(rise[4])
                # With no move input WP_ForcePowersUpdate waits another four
                # seconds after the initial hold, then owns a one-second rise.
                if not until + 4000 < up < done or not up + 1000 < done:
                    continue
                if all(any(a <= t < b and name == "probe_stormtrooper" for t, _, _, name in trace[pose])
                       for trace in traces for pose, a, b in ((key, tick, up), (rise, up, done))):
                    return f"victim={victim} spawn={spawn} fall={tick} hold={hold} rise={up} recovered={done}"
    return None


def wait_knockdown(jobs, server_log, clients):
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        if any(job.poll() is not None for job in jobs):
            raise RuntimeError("A peer exited during the Wampa fight")
        authority = server_log.read_text(errors="replace")
        peers = [path.read_text(errors="replace") for path in clients]
        if knockdown_cycle(authority, peers):
            return
        time.sleep(0.5)
    raise RuntimeError("No complete Wampa knockdown on both clients. "
                       f"Server falls={authority.count('JKX_NPC_KNOCKDOWN ')} "
                       f"recoveries={authority.count('JKX_NPC_RECOVERED ')} in {server_log}")


LOCK = r"JKX_NPC_LOCK role={} entity=(\d+) clip=(\d+) from=(\d+) frame=(\d+) start=(\d+)"


def verify_lock(authority, peers, joined):
    """Prove the pressure reached both animators, beyond receiving the reliable event."""
    since = max(joined.values())
    actors = {entity for entity, _ in joined}
    common = set(re.findall(LOCK.format("server"), authority))
    for label, role, log in (("server", "server", authority), ("client1", "replica", peers[0]),
                             ("client2", "replica", peers[1])):
        events = re.findall(LOCK.format(role), log)
        if not events or min(int(row[4]) for row in events) <= since:
            raise RuntimeError(f"{label}: no fresh saber lock after both observers joined at {since}")
        common.intersection_update(events)
        frames = {(actor, channel): set() for actor in actors for channel in ("1", "2")}
        clips = set()
        released = set()
        for side, entity, spawn, _, _, _, tick, _, channel, anim, start, frame in POSE.findall(log):
            key = entity, channel
            if side != role or (entity, spawn) not in joined or key not in frames or int(tick) <= since:
                continue
            if start == "0" and re.fullmatch(r"BOTH_LK_\w+_L_[12]", anim):
                frames[key].add(frame)
                clips.add((entity, anim))
            elif frames[key] and int(start) > since:
                released.add(key)
        if any(len(values) < 2 for values in frames.values()) or released != frames.keys():
            raise RuntimeError(f"{label}: missing lock pressure or release: {frames}, released={released}")
        if role == "server":
            authoritative = clips
        elif not clips.issubset(authoritative):
            raise RuntimeError(f"{label}: unmatched lock animation {clips - authoritative}")
        print(label, "held lock clips", sorted(clips), "frames", frames)
    if {actor for actor, _, before, after, _ in common if before != after} != actors:
        raise RuntimeError("Missing shared authoritative pressure for both fighters")
    print("Both clients received", len(common), "shared post-join saber lock transitions")


def verify(server_log, clients, scenario="default"):
    authority = server_log.read_text(errors="replace")
    peers = [path.read_text(errors="replace") for path in clients]
    for path, data in zip(clients, peers):
        if re.search(r"JKX_NPC_(?:AI |BEGIN |POSE role=server |BEAST_HIT |KNOCKDOWN |RECOVERED )", data):
            raise RuntimeError(f"Replica executed authoritative NPC logic in {path}")
    if scenario == "knockdown":
        cycle = knockdown_cycle(authority, peers)
        if not cycle:
            raise RuntimeError("Missing server and two-client Wampa knockdown cycle")
        print("Wampa knockdown on both peers", cycle)
    if scenario == "grapple":
        poses = set(samples(authority, "server", "stormtrooper"))
        for data in peers:
            poses.intersection_update(samples(data, "replica", "stormtrooper"))
        grabs = [key for key in poses if key[2:4] == ("0", "BOTH_PLAYER_PA_1")]
        if len(grabs) != 1:
            raise RuntimeError(f"Expected one shared victim pose, got {grabs}")
        entity, spawn, _, _, start = grabs[0]
        fall = re.search(rf"JKX_NPC_KNOCKDOWN entity={entity} time=(\d+) hold=1300 until=(\d+)", authority)
        if not fall or int(fall[1]) <= int(start) or int(fall[2]) - int(fall[1]) != 1300:
            raise RuntimeError("Missing grab punch release with a 1300-ms knockdown")
        if (entity, spawn, "0", "BOTH_KNOCKDOWN1", fall[1]) not in poses:
            raise RuntimeError("Missing shared victim knockdown at the authoritative release time")
        print(f"Grab punch entity={entity} start={start} release={fall[1]} until={fall[2]}")
    if scenario in ("jedi", "jedi-lock"):
        poses = set(re.findall(LOCK.format("server"), authority))
        observed = set()
        for data in peers:
            held = re.findall(LOCK.format("replica"), data)
            if set(held) - poses or len(set(held)) != len(held):
                raise RuntimeError(f"Unmatched or repeated lock pressure {held}")
            latest = {}
            held_samples = 0
            for line in data.splitlines():
                event = re.match(LOCK.format("replica"), line)
                if event:
                    actor, _, before, after, start = map(int, event.groups())
                    latest[actor] = before, after, start
                sample = re.match(r"JKX_NPC_POSE role=replica entity=(\d+) .* time=(\d+) .* "
                                  r"anim=BOTH_LK_\w+ start=0 frame=(\d+)", line)
                if sample:
                    actor, tick, frame = map(int, sample.groups())
                    if actor in latest:
                        before, after, start = latest[actor]
                        expected = before if tick < start + 150 else after
                        if frame != expected:
                            raise RuntimeError(f"Replica {actor} at {tick} held {frame}, expected {expected}")
                        held_samples += 1
            print(f"Replica lock events {len(held)}, held channel samples {held_samples}")
            observed.update(held)
        print(f"Remote lock transitions {len(observed)} of {len(poses)} including pre-join pressure")
        sent = {}
        pairs = set()
        for actor, peer, tick, point in re.findall(
                r"JKX_NPC_CLASH_SENT entity=(\d+) peer=(\d+) contact=(\d+) point=([^\r\n]+)", authority):
            pair = (frozenset((actor, peer)), tick)
            if pair in pairs:
                raise RuntimeError(f"Duplicate authoritative clash {pair}")
            pairs.add(pair)
            sent[actor, tick] = point
        shared = set(sent)
        for data in peers:
            received = set()
            for actor, tick, point in re.findall(
                    r"JKX_NPC_CLASH entity=(\d+) contact=(\d+) point=(.+?) present=\d+", data):
                key = (actor, tick)
                if key in received or sent.get(key) != point:
                    raise RuntimeError(f"Duplicate or mismatched clash {key} {point}")
                received.add(key)
            shared.intersection_update(received)
        if not shared:
            raise RuntimeError("No matching live clash on both clients")
        print(f"Jedi clashes on both peers {len(shared)} of {len(sent)} including pre-join contacts")
    if scenario == "infantry":
        verify_fire(authority)
        verify_look(authority, peers)
    joined = {}
    for kind in SCENARIOS[scenario]:
        server = samples(authority, "server", kind)
        if kind == "wampa" and scenario == "default":
            # A short pursuit can finish between run samples. Measure travel
            # independently from the clip and clock comparison below.
            for side, poses in (("server", server), ("client1", samples(peers[0], "replica", kind))):
                xs = [pos[0] for group in poses.values() for _, pos, _, _ in group]
                if not xs or max(xs) - min(xs) < 48:
                    raise RuntimeError(f"No Wampa travel on {side}")
                print(f"{side} Wampa x travel {max(xs) - min(xs):.2f}")
        first = None
        for index, data in enumerate(peers, 1):
            replica = samples(data, "replica", kind)
            for key in sorted(server.keys() & replica.keys(), key=lambda k: (int(k[4]), k[2])):
                entity, spawn, channel, anim, start = key
                if scenario == "infantry" and (channel != "1" or anim != "BOTH_ATTACK3"):
                    continue
                if first and first != (entity, spawn):
                    continue
                if f"JKX_NPC_AI role=server entity={entity} " not in authority:
                    continue
                # The replica eases toward the latest snapshot. Match the same
                # animation start and channel, allowing one pose sample of motion.
                for tick, pos, frame, name in replica[key]:
                    # Droids and infantry stay on the platform. Wampa and Jedi
                    # may pursue a target onto the lower floor before late join.
                    if name != "probe_" + kind or ((scenario in ("infantry", "droids") or kind == "r5d2") and pos[2] < 192):
                        continue
                    if scenario == "default" and kind == "wampa" and pos[0] < 176:
                        continue
                    match = min((s for s in server[key] if s[3] == name and abs(s[0] - tick) <= 160 and
                                 math.dist(s[1], pos) <= 24), key=lambda s: abs(s[0] - tick), default=None)
                    if match:
                        first = (entity, spawn)
                        print(f"client{index} {kind} entity={entity} spawn={spawn} names={match[3]}/{name} "
                              f"channel={channel} anim={anim} start={start} frames={match[2]}/{frame} origin={pos}")
                        break
                else:
                    continue
                break
            else:
                raise RuntimeError(f"Missing matching {kind} authority/replica pose in {clients[index-1]}: "
                                   f"server={list(server)[-6:]} replica={list(replica)[-6:]}")
        if scenario != "default":
            joined[first] = verify_join(kind, first, authority, peers)
    if scenario == "jedi":
        verify_contacts(authority, peers, joined)
    if scenario == "jedi-lock":
        verify_lock(authority, peers, joined)


def verify_reuse(jobs, logs):
    net.wait(jobs[0], logs[0], "REUSE_WINDOW_CLOSED", timeout=40)
    server = logs[0].read_text(errors="replace")
    if server.count("REUSE_ORDER_STARTED") != 1 or "REUSE_ORDER_STALE" in server:
        raise AssertionError("The old NPC's delayed order must start once and be cancelled on removal")
    expected = None
    for i, (job, path) in enumerate(zip(jobs, logs, strict=True)):
        role = "replica" if i else "server"
        marker = rf"JKX_NPC_POSE role={role} [^\n]* type=gonk [^\n]* time=(\d+) "
        net.wait(job, path, re.compile(marker + ".*?" + marker.replace(r"(\d+)", r"(?!\1 )\d+"), re.S),
                 timeout=35, server=jobs[0])
        text = path.read_text(errors="replace")
        pair = []
        for kind in ("luke", "gonk"):
            identities = {key[:2] for key in samples(text, role, kind)}
            if len(identities) != 1:
                raise AssertionError((role, kind, identities))
            pair.append(identities.pop())
        if pair[0][0] != pair[1][0] or pair[0][1] == pair[1][1] or (expected and pair != expected):
            raise AssertionError(("slot generation mismatch", expected, pair))
        expected = pair
        if not i:
            for kind, health in (("luke", 20000), ("gonk", 100)):
                begin = rf"JKX_NPC_BEGIN entity={pair[0][0]} type={kind} team=\d+ hp={health} "
                if len(re.findall(begin, server)) != 1:
                    raise AssertionError(("unexpected initialization", kind, health))
        elif "Renderer API: vulkan" not in text or "Vulkan: created swapchain 1280x720" not in text:
            raise AssertionError(("unexpected renderer or window", path))
        rows = [row[4] for row in POSE.findall(text) if row[1] == pair[0][0]]
        if "luke" in rows[rows.index("gonk"):]:
            raise AssertionError(("stale actor after replacement", role))
        print(path, "slot reuse", pair)


def mission_config(cleanup, role):
    gate = net.OUT / role / "jkx/mission_probe.cfg"
    with gate.open("x", encoding="ascii") as stream:
        cleanup.callback(gate.unlink, missing_ok=True)
        if role != "server":
            # AutoExec runs only on first draw. Reassert play intent when
            # the command loop resumes after server-directed travel.
            stream.write("set ui_spectate Play\nopenq4_reportMPState\n")
        stream.write(f"waitMsec 500\nexec {gate.name}\n")
    return gate


def release_mission(gate, step):
    pending = gate.with_suffix(".tmp")
    with pending.open("x", encoding="ascii") as stream:
        stream.write(f"set missionProbe {step}\n")
        if step == "ready":
            stream.write(f"waitMsec 500\nexec {gate.name}\n")
    pending.replace(gate)


def verify_mission(jobs, authority, peers, gate):
    server = jobs[0]
    clients = list(zip(jobs[1:], peers, strict=True))
    for slot, (job, path) in enumerate(clients):
        active = rf"^MP_LOCAL client={slot} entity={slot} [^\n]*spectating=0 "
        net.wait(job, path, re.compile(active, re.M), server=server)
    release_mission(gate, "ready")
    for slot, (job, path) in enumerate(clients):
        notice = rf"JKX_CENTER_PRINT slot={slot} [^\n]*notice=MISSION_READY\b"
        net.wait(job, path, re.compile(notice), server=server)
    release_mission(gate, "travel")
    net.wait(server, authority, "MISSION_EXIT_USE")
    for slot, (job, path) in enumerate(clients):
        active = (rf"^Map: {re.escape(DESTINATION)}\s.*?^MP_LOCAL client={slot} entity={slot} "
                  rf"[^\n]*spectating=0 ")
        net.wait(job, path, re.compile(active, re.M | re.S), timeout=420, server=server)
    expected = ["WORLD_RUN", "NOTICE_USE", "EXIT_USE"]
    if "JKX_ICARUS_VAR_UNDECLARED 'missingRegister'" not in authority.read_text(errors="replace"):
        raise AssertionError("Undeclared SET did not diagnose the missing register")
    for index, path in enumerate([authority, *peers]):
        data = path.read_text(errors="replace")
        maps = re.findall(r"^Map: (\S+)", data, re.M)
        if maps != [ARENA, DESTINATION]:
            raise AssertionError((path, "unexpected travel", maps))
        before, after = data.split(f"Map: {DESTINATION}\n")
        markers = re.findall(r"MISSION_(WORLD_RUN|NOTICE_USE|EXIT_USE|CAMPAIGN_MAIN)", data)
        if markers != ([] if index else expected) or "MISSION_EXIT_USE" in after or "REUSE_ORDER_STALE" in data:
            raise AssertionError((path, "script execution", markers))
        if index:
            notices = re.findall(r"JKX_CENTER_PRINT slot=(\d+) [^\n]*notice=MISSION_READY\b", before)
            if notices != [str(index - 1)] or "notice=MISSION_READY" in after:
                raise AssertionError((path, "mission notice delivery", notices))
            # ICARUS cp preserves single prefixes. Only target_print uses cps.
            lines = re.findall(rf"JKX_CENTER_PRINT slot={index - 1} [^\n]*notice=([^\r\n]*)", before)
            end = lines.index("MISSION_READY")
            if lines[max(0, end - 3):end] != ["@MP_SVGAME_PLCONNECT", "Probe connected.", "connected"]:
                raise AssertionError((path, "script and target localization", lines))
            samples = re.findall(r"JKX_SCRIPT_SOUND cue=1 shader=sound/jk3/deployables/attach at=([^\r\n]+)", before)
            if samples != ["312 -1080 232"]:
                raise AssertionError((path, "positional voice before receiver moves", samples))
        print(path, "mission", maps, markers)


def check_sight(job, path, server, rank):
    gate = path.parent.parent / "npc_sight.cfg"
    gate.with_suffix(".tmp").write_text(
        "waitMsec 9000\nset ui_spectate Play\nwaitMsec 2500\nopenq4_reportMPState\n"
        "set cg_auraShell 1\nforce_seeing\nwaitMsec 2500\nset cg_auraShell 0\n"
        "waitMsec 250\necho SHELL_OFF\nwaitMsec 1500\necho SHELL_RESUME\n"
        "set cg_auraShell 1\nwaitMsec 2000\necho SHELL_DONE\n")
    gate.with_suffix(".tmp").replace(gate)
    net.wait(job, path, "SHELL_DONE", timeout=40, server=server)
    text = path.read_text(errors="replace")
    before, remainder = text.split("SHELL_OFF", 1)
    off, after = remainder.split("SHELL_RESUME", 1)
    if "JKX_SIGHT_NPC" in off:
        raise AssertionError("NPC shell submitted while disabled")
    actors = {next(iter(samples(text, "replica", kind)))[0] for kind in SCENARIOS["default"]}
    for window in (before, after):
        hits = re.findall(r"JKX_SIGHT_NPC slot=(\d+) model=\S+ through=(\d) yellow=(\d)", window)
        if set(hits) != {(slot, str(int(rank >= 2)), "1") for slot in actors}:
            raise AssertionError((rank, actors, hits[:6]))
    print("Sight rank", rank, "yellow NPCs", sorted(actors), "disable and resume passed")


def run(args):
    settings = dict(r_renderApi="vulkan", developer=1, d_icarus=2, d_weapon=2, com_showFPS=1, com_showLightCount=1,
                    net_clientServerTimeout=240, net_serverClientTimeout=240)
    with ExitStack() as cleanup:
        overlay(cleanup, args.scenario)
        if args.scenario == "mission":
            settings.update(sys_lang="english")
        if args.scenario in ("jedi", "jedi-lock"):
            settings.update(d_saberBattleLog=1, g_spawnInvulnerability=60000, g_saberLocking=1, g_saberLockFactor=21)
        if args.scenario == "infantry":
            # Keep both targets alive during the late join. This is a firing
            # and replication check, not an assertion about player damage.
            settings.update(g_spawnInvulnerability=60000, g_debugWeapon=1)
        if args.scenario in BITES:
            # Keep the original target alive through a cold second join.
            # This tests attack admission and clocks, not damage.
            settings.update(g_spawnInvulnerability=60000)
        if args.scenario == "grapple":
            settings.update(g_debugMelee=1, forcepowers="7-1-010000000000000000", win_noActivate=1)
        jobs = []
        logs = []
        try:
            commands = ["+spawnServer", ARENA]
            if args.scenario in ("mission", "jedi-lock"):
                gate = mission_config(cleanup, "server")
                commands[:0] = ["+set", "missionProbe", "waiting"]
                commands += ["+exec", gate.name]
            server, log = net.launch(args, "server", dict(settings, net_port=28990, net_serverDedicated=1,
                                     si_pure=0, si_maxPlayers=4, si_warmup=0, si_timeLimit=0, bot_minPlayers=0,
                                     g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=ARENA),
                                     commands)
            jobs.append(server)
            net.position_server_console(server, args.x)
            net.wait(server, log, "Server spawned on port 28990", timeout=420)
            for slot in (0, 1):
                role = f"client{slot+1}"
                if args.scenario == "grapple" and slot == 1:
                    # Fire only once the late peer has entered the arena. Use
                    # normal player input, including a real hand contact trace.
                    grab = net.OUT / role / "jkx/npc_grab.cfg"
                    with grab.open("x", encoding="ascii") as stream:
                        cleanup.callback(grab.unlink, missing_ok=True)
                        stream.write("_impulse12\nwaitMsec 1600\nset in_movementProbe _forward\n"
                                     "waitMsec 300\nset in_presentationViewProbeAttack 1\n"
                                     "set in_presentationViewProbeZoom 1\nwaitMsec 140\n"
                                     "set in_presentationViewProbeAttack 0\nset in_presentationViewProbeZoom 0\n"
                                     'waitMsec 1600\nset in_movementProbe ""\n')
                    settings.update(g_autoExecAfterMapLoad=grab.name, g_autoExecAfterMapLoadDelayMs=3000)
                if args.scenario == "mission":
                    report = mission_config(cleanup, role)
                    # Respect the eight-second ui_spectate throttle on both maps.
                    enter = report.with_name("mission_enter.cfg")
                    with enter.open("x", encoding="ascii") as stream:
                        cleanup.callback(enter.unlink, missing_ok=True)
                        stream.write("set ui_spectate Spectate\nwaitMsec 9500\nset ui_spectate Play\n"
                                     f"waitMsec 1500\nexec {report.name}\n")
                    settings.update(g_autoExecAfterMapLoad=enter.name, g_autoExecAfterMapLoadDelayMs=1000)
                if args.sight:
                    gate = net.OUT / role / "jkx/npc_sight.cfg"
                    gate.write_text("waitMsec 250\nexec npc_sight.cfg\n")
                    cleanup.callback(gate.unlink, missing_ok=True)
                    settings.update(forcepowers=f"7-1-01000000000000{slot+1}111", net_forceLatency=100,
                                    g_autoExecAfterMapLoad=gate.name, g_autoExecAfterMapLoadDelayMs=500)
                client, path = net.launch(args, role, dict(settings, net_port=28991+slot, ui_name=role,
                                          ui_spectate="Play"), ["+connect", "127.0.0.1:28990"])
                jobs.append(client)
                logs.append(path)
                net.wait(client, path, f"JKX_STYLE_SPAWN slot={slot} ", timeout=420, server=server)
                # Only launch the late joiner after both actors are already
                # animating on the first client, beyond the initial snap.
                for kind in SCENARIOS[args.scenario]:
                    row = rf"JKX_NPC_POSE role=replica [^\n]* type={kind} model=\S+ time="
                    net.wait(client, path, re.compile(row + r"(\d+) .*?" + row + r"(?!\1 )\d+ ", re.S),
                             timeout=60, server=server)
                    if args.scenario == "infantry":
                        attack = row + r"\d+ [^\n]* channel=1 anim=BOTH_ATTACK3 "
                        net.wait(client, path, re.compile(attack), timeout=30, server=server)
                if args.scenario == "jedi" and slot == 1:
                    net.wait(client, path, re.compile(
                        r"JKX_NPC_POSE role=replica [^\n]* type=(?:luke|alora_dual) [^\n]* anim=BOTH_A[1-7]_"),
                        timeout=45, server=server)
                    net.wait(client, path, "JKX_NPC_CLASH entity=", timeout=45, server=server)
                    net.wait(client, path, re.compile(
                        r"JKX_NPC_POSE role=replica [^\n]* type=(?:luke|alora_dual) [^\n]* anim=BOTH_R[1-7]_"),
                        timeout=30, server=server)
                if args.sight:
                    net.wait(server, log, f"client {slot} ({role}^0) has identity", timeout=90, server=client)
                    check_sight(client, path, server, slot+1)
            if args.scenario == "infantry":
                authority = log.read_text(errors="replace")
                for kind in WEAPONS:
                    entity = next(iter(samples(authority, "server", kind)))[0]
                    target = re.compile(rf"JKX_NPC_LOOK role=replica entity={entity} time=\d+ target=\d+ .*?active=1")
                    for client, path in zip(jobs[1:], logs, strict=True):
                        net.wait(client, path, target, timeout=20, server=server)
            if args.scenario == "knockdown":
                net.wait(server, log, "HUNT_STARTED 1", timeout=30)
                wait_knockdown(jobs, log, logs)
            if args.scenario in BITES:
                wait_bites(jobs, [log, *logs], args.scenario)
            if args.scenario == "grapple":
                net.wait(server, log, re.compile(r"JKX_NPC_KNOCKDOWN entity=\d+ time=\d+ hold=1300 "), timeout=25)
                for client, path in zip(jobs[1:], logs, strict=True):
                    net.wait(client, path, re.compile(r"JKX_NPC_POSE role=replica [^\n]* anim=BOTH_KNOCKDOWN1 "),
                             timeout=10, server=server)
            if args.scenario == "jedi-lock":
                # Both clients have submitted both waiting fighters. Release
                # them together and let ordinary saber contacts decide the lock.
                release_mission(gate, "duel")
                for marker in ("DUEL_LUKE 1", "DUEL_ALORA 1", "JKX_NPC_LOCK role=server"):
                    net.wait(server, log, marker, timeout=60)
                for job, path in zip(jobs[1:], logs, strict=True):
                    net.wait(job, path, "JKX_NPC_LOCK role=replica", timeout=15, server=server)
                    for kind in SCENARIOS["jedi-lock"]:
                        actor = rf"JKX_NPC_POSE role=replica [^\n]* type={kind} [^\n]* channel=2 anim="
                        end = actor + r"BOTH_LK_\w+_L_[12] start=0 .*?" + actor + r"\S+ start=[1-9]"
                        net.wait(job, path, re.compile(end, re.S), timeout=30, server=server)
            if args.scenario == "jedi":
                # The first shared clash can precede the observer's first stride.
                net.wait(jobs[2], logs[1], CONTACT, timeout=30, server=server)
                # The earlier peer must consume the same authoritative event.
                last = re.findall(r"JKX_NPC_CLASH entity=(\d+) contact=(\d+)", logs[1].read_text(errors="replace"))[-1]
                net.wait(jobs[1], logs[0], f"JKX_NPC_CLASH entity={last[0]} contact={last[1]} ", timeout=8, server=server)
            if any(job.poll() is not None for job in jobs):
                raise RuntimeError("A peer exited before late-join verification")
            if args.scenario in ("reuse", "mission"):
                verify_reuse(jobs, [log, *logs])
                if args.scenario == "mission":
                    verify_mission(jobs, log, logs, gate)
            else:
                verify(log, logs, args.scenario)
        finally:
            for proc in reversed(jobs):
                if proc.poll() is None:
                    proc.kill()
                proc.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, default=3840)
    parser.add_argument("--sight", action="store_true", help="Check first and late viewers at ranks one and two")
    parser.add_argument("--scenario", choices=SCENARIOS, default="default",
                        help="NPC replication presets, slot reuse, or mission callbacks and two-client arena travel")
    parser.set_defaults(lock=None, hud=None, hud_arena=False, trick=None, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    options = parser.parse_args()
    if options.sight and options.scenario != "default":
        parser.error("--sight requires the default R5/Wampa fixture")
    options.q4 = options.q4.resolve()
    run(options)
