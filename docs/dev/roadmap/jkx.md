# JKX-R05 gameplay parity and Academy integration

[DB10 qualification](../jkx-sourcemap-qualification.md#schema-6-qualification)
matched the schema 5 dashboard and ownership outputs. JKX now pins
schema 6 and edits through the warm resolverator workspace.

This is the acceptance detail for [JKX-R05](../roadmap.md#jkx-rebuild-from-the-upstream-baseline). The 60% milestone is a decision point for the remaining port. It makes no release or campaign completion claim.

## ICARUS binding campaign

**IB0–IB11 complete under JKX-R05 for JK2SP and JK3SP.** See
[final results and limits](#ib11-final-results). A retail-compatible
map using supported classes and operations should need no new map names,
entity numbers, actor aliases or task sequences in C++. Keep the existing
[ICARUS library](#icarus-campaign) and [map exports](#retail-map-export-campaign).
Discover reusable scripts and assets from the winning PK3 entries. Bind
authored entities, callbacks and relationships during native BSP conversion.
Preserve editable maps, lighting enhancements and intentional Pit2 changes.
Multiplayer implementation is outside this campaign.

### Starting evidence

The read-only survey of the two installed map banks found 61 map scripts.
The runner column counts source `target_scriptrunner` entities with an
identifiable exported function. The NPC columns count source entities
with a populated behavior slot, including built-in behavior names.

| Variant | Scripted maps | Linked runners / source | Scripted NPCs | No matching exported source ID | Of those, at least one program in the bank |
|---|---:|---:|---:|---:|---:|
| JK2SP | 25 | 1,005 / 1,011 | 1,377 | 706 | 706 |
| JK3SP | 36 | 646 / 650 | 968 | 157 | 153 |

These are investigation counts. Alternate representations, skill filters
and entities consumed during retail loading can explain missing IDs.
Of the unmatched records, 135 Outcast and 54 Academy NPCs have a literal
`AFFECT` reference without a corresponding exported target or actor alias.
Trace those first. The IB0 native pass reproduced these counts.
Commit `3c00198878` corrected automatic NPC registration before opening
triggers. Retain the Yavin1b Rosh and Kejim Post Jan checks as regressions.

### Dependency order

| Stage | Depends on | Work and acceptance |
|---|---|---|
| IB0 | Existing exports | Complete. Native logical validation established the two-title baseline and grouped findings by map, field, class and status. |
| IB1 | IB0 | Complete. Route eligible exits and Academy mission confirmation through first-use preparation. Remove the Kejim Base milestone stop and fixed exit IDs. Verify cold and cached travel from Post to Base to Artus Mine and Yavin1 to Yavin1b to Academy1. Preserve destination policy, spawn targets, inventory and real failure handling. |
| IB2 | IB0 | Complete for scripted profiles. Resolve NPC classes, variants and equipment from retail spawn rules and profiles. Account for missing Rodians, Weequay, prisoners, Tusken, mercenaries, Noghri and ordinary Rosh. Start with NS Starpad, Bespin Streets, T1 Surprise and T2 Rancor. Report unsupported definitions explicitly. |
| IB3 | IB2 | Complete. Preserve spawner identity separately from the actor's `NPC_targetname`. Cover direct, automatic, triggered, repeated, blocked and delayed spawns. Verify registration before opening callbacks, duplicate aliases, removal and replacement without retargeting a captured command. |
| IB4 | IB3 | Complete. Carry all 15 behavior slots and sparse `parm1`–`parm16` through direct and spawned actors. Verify actor ownership, built-in behaviors, late reassignment, clearing, interruption and restoration. Distinguish missing retail programs from conversion losses. |
| IB5 | IB4 | Complete. Derive cinematic cast, props, skins, attachments and clip requirements from authored roles and script dependencies. Replace cockpit, walkway and ceremony recognition by name or field count. Verify player substitution and separate cinematic and gameplay actors in both campaigns. |
| IB6 | IB3, IB4 | Complete. Apply skill exclusions independently of trigger flags. Preserve player, NPC, use-button, facing, inactive and one-shot conditions, delays and target fan-out. Recheck NS Starpad's hangar switch and Cairn Assembly's Kyle conversation. |
| IB7 | IB4, IB6 | Complete. Bind surviving non-NPC spawn and use callbacks, parameters and target chains on movers, doors, breakables, props and machinery. Preserve temporary navigation entity removal. Recheck conditional receivers at IB10–IB11. |
| IB8 | IB5, IB7 | Complete. Resolve ROFF paths and receivers from scripts and map data. Preserve multiple tracks, ordering, waits and independent playback. Compare Kejim hall movers, crystal and flight sequences with existing output and exercise Academy motion. |
| IB9 | IB1–IB8 | Complete. Remove superseded Kejim and Yavin adapters after comparing the generic paths. Audit numeric Jan and crystal use setters, actor-name tests, camera indices, brush counts and motion tables. Preserve explicit clearing and proven title-specific behavior. |
| IB10 | IB9 | Complete. Re-export affected content for both titles, validate the full catalog and compare loose and packed results against IB0. Explain each remaining finding by source, owner and reproducible check. Fail on new unexplained losses. |
| IB11 | IB10 | Complete. Load every scripted map in isolated Vulkan sessions. Exercise representative trigger chains, companion movement, cinematics, combat callbacks, interruption, save/load and cold campaign travel in both games. Record structural, compilation and live evidence separately. |

### Logical entity validation in mapvalidator

IB0 evidence on the pre-IB1 installed banks: all 46 JK2 and 57 JK3
catalog entries read successfully. The 25 and 36 linked scripts respectively
reproduced the table above. Six Outcast runners lack a verified function.
Four Academy runners lack an exported identity (T1 Sour and T2 Rogue).
The largest missing scripted actor groups are NS Starpad (111), Bespin
Streets (99), T2 Rancor (39) and T1 Surprise (33). Start IB2 there.
Review the 251 Academy spawn profile lookups absent from the supplied
declarations during IB2 and IB5. Loose Kejim Post and Yavin1b field/status
counts matched the packed reports. Five synthetic cases covered actor
ordering, missing callbacks, built-in behavior, skill flags, lost parameters,
brush skipping and target chains. See [commands and report semantics](../jkx-mapvalidator.md#logical-entities-and-icarus).

IB1 implementation and checks. Outcast imports authored level changes by
relationship, including the Kejim Base exit to Artus Mine. Retain the loose
Post export check for a verified Base. Managed exits and Academy mission
confirmation accept a verified SP catalog entry backed by a mounted map
member before its first compile. Loose destinations still need both source
and PROC. The IB1 managed export retained
all 25 Outcast level changes. The Release RBSP fixture accepted renumbered
entities and rejected a broken trigger relationship. A hidden Vulkan run
on loose Kejim Post skipped the opening once, restored both objectives and
player movement, retained live Jan and entered Base through its trigger.

`tools/tests/jkx_packed_travel.py --q4 <retail-root> --profile <isolated-profile> --title jk2`
and its `jk3` run passed both routes on the IB1 banks. Start with neither
destination cached, or use `--cached` to recheck reuse. Both runs exercised
the original opening skip, then activated the second exit directly.
Cold destinations prepared on demand. Repeating each route preserved the
PROC, CM, AAS32, manifest and receipt hashes and modification times. Kyle
retained armor 50 and weapons 4097. Jaden retained armor 100 and saber bit
4 through Yavin1b. Academy1 start 75 cleared weapons as authored by flag
64 (`NOWEAPON`, Academy `g_client.cpp`). The loose Vulkan selection fixture
rejected missing exits and missions and restored the confirmed loadout
(weapons 8718, Heal 1, power cells 300). These checks qualify the handoff,
not full mission traversal. Reuse the IB0 baseline until IB10.

IB2 first profile pass. The IB0 rows include 155 unmatched scripted Outcast
stormtroopers. Triggered squads rejected officer and weapon flags before
profile selection. They now follow the same retail priority as ordinary
troopers. The importer adds 13 profiles across Rodian, Weequay, prisoner,
Gran and Trandoshan families. Numbered variants retain the spawner's choice
and title. Outcast actors resolve their weapon attachment at spawn.

Academy now recognizes Tusken, Noghri, mercenary, alien infantry, elder,
civilian and named roles including ordinary Rosh. Keep SP-only recognition
separate from arena selection. Release builds and native RBSP and Raven
text fixtures passed profile overrides, weapon priorities, randomized group
selection and generic Rancor recognition. These checks cover import decisions.
The version 30 managed Outcast export contained all 13 new profiles and
12 referenced meshes. Its 393 new placements reduced unresolved scripted
NPCs on NS Starpad from 111 to 3 (Lando twice and Reelo) and Bespin Streets
from 99 to 19 (13 cops, five Reborn and one Imperial). The second pass
adds workers, allies, pilots, Ugnaughts and Imperial ranks. The five Reborn
used ordinary acrobat and fencer flags. Setup requested only four of 13
supported duelist profiles. The catalog fixture now checks all 13 before
scene import. Verify the second pass at the next managed refresh. Keep
named doubles, Ragnos, scripted rocks and walkers distinct during IB5 and
IB10. Do not assign an unrelated profile to make an entity count match.

The managed Academy export produced 154 declarations in jk3_duelists.def,
including ordinary Rosh, Tusken rifle and sniper, Noghri and the key-carrying
mercenary. The version 30 scripted NPC comparison on T1 Surprise went
from 33 unresolved to zero. T2 Rancor went from 39 to one NPC_Player
(cinematic substitution, IB5). The IB3 validator flagged four invented
aliases for anonymous Yavin1b cultists 165 through 168. Recheck all four
after the version 31 export at IB10. These are structural checks only.

IB3 implementation. Campaign version 31 preserves count and health on
ordinary spawners and leaves anonymous Academy children unnamed. The
activation name belongs to the gate. Only NPC_targetname supplies the
child's target and script names. A new activation replaces a pending spawn
delay. Once accepted, each child owns its retry, chosen profile, alias and
remaining-use snapshot. Both games consume the use before checking for an
occupied hull. The last use fires the gate target once and assigns the last
child its closetarget. An exhausted gate relinquishes its names while it
waits for blocked siblings. Keep checking captured AFFECT receivers against
the original spawn ID after removal or replacement.

The native logical pass now checks each spawner independently of helpers
with the same BSP entity number. Run `tools/tests/jkx_map_logic.py` with
the built validator for both titles. Both sets of 12 cases passed. The
Release game module matched the staged DLL (SHA-256
`80C1440819ED26541D13E1B18D6C23AFA7997E572EB755D834D5B87C77A416A7`).
`tools/tests/jkx_spawner_lifecycle.py` passed twice on Pit in hidden Vulkan
sessions with explicit JK2SP and JK3SP actors. Two negative-wait failures
fired target3 twice and the final target once. Two retrying siblings survived
save/load and received distinct regular and final death targets with the
same authored alias. The exhausted gate disappeared after both admissions.
Reactivating after 600 ms replaced the first deadline. The observed delay
after the second use was 1.008 s for Outcast (integer seconds) and 1.504 s
for Academy (fractional seconds). Both ignored the captured AFFECT after
removal and delivered a fresh AFFECT to the replacement with the same alias.
The automatic Jan and Rosh opening checks remain the IB1 evidence.

IB4 behavior slots. Preserve all 15 direct and spawned bindings, including
built-in behaviors and gaps in `parm1` through `parm16`. Keep the script
identity available for GET and reassignment. The behavior owner decides
whether to clear a slot. Sharing a callback between use and pain does
not consume both. The native BSP, Raven text and logical fixtures passed.
On Pit, the hidden Vulkan fixture for each SP title preserved a pending
sibling across save/load with its cinematic behavior and parameters 1, 8
and 16. Both runs copied use to pain, interrupted and returned from use,
then cleared use while pain remained armed.

The seven-map logical sample used version 30 packs. It found 4,833 matches,
162 built-ins, 1,233 unresolved and six external references. Recheck the
four missing Yavin1b aliases (165 through 168) after IB2 regeneration.
Of the two unsupported bindings, Kejim Post speaker 1742 belongs to IB7.
Kejim Base Imperial 192 lost its `common/dead9` callback when conversion
replaced the actor with a pickup. Version 32 routes the officer through
ordinary spawning, script execution and key drops. A fresh loose Base
export under the isolated stem `ib4_keys` preserved officers 229, 216,
208 and 192 with keys 1 through 4. The last retained `explosion_victims`
and its generated spawn function kills self and requests `BOTH_DEAD9`.
Verify the regenerated officer clip in IB10 and the actual scripted death
and key recovery in IB11.

IB5 cast binding. Campaign version 33 selects Outcast doubles from the
NPC role, spawn conditions, receiver animation requests and hand prop
callbacks. The loose Kejim Post export retained seated Jan and Kyle
(1407 and 1409) and the separate walkway Kyle (1832). Base kept the
comlink Kyle (1283) separate from the crystal cast (1472, 1473 and 1702).
These IDs identify test observations only. Check the regenerated Outcast
actor declarations and prop playback at IB10 and IB11 respectively.

Academy discovers scene libraries from the effective PK3 inventory and
resolves roles, appearance groups and hand attachments from authored
data. All 30 additional scene banks produced loose
cast declarations in the isolated profile using converted models from the
managed packs and native clip and skin jobs. The two Yavin opening banks
retain their own export paths. The sound bank exported with a warning for
T2 Rancor and T3 Stamp. Both reference `sound/chars_new/kyle/kyle_okaykid.wav`
on `BOTH_CIN_2`. Neither WAV nor MP3 was present in the installed archives.
Leave this cue absent unless a source pack supplies it. Recheck the packed
cast job sequence and unresolved script references such as `falcon_obj`
under IB10. Declaration export alone does not verify scene playback.

Keep the player model separate from the cinematic behavior flag. In
particular, T1 Fatal 869 and T2 Rancor 501 use unflagged player doubles.
The native logical fixtures check wrong owners, aliases and profiles.
The Release build, RBSP and Raven text fixtures passed. In hidden Vulkan
on Pit, `tools/tests/jkx_spawner_lifecycle.py --cast` kept playable Kyle
separate from his cinematic double. Both Academy doubles used the selected
female human appearance with distinct Academy1 and Hoth 2 animation banks.
Only the flagged double started with `bs_cinematic`. The staged DLL matched
the linked module at SHA-256
`CBB64858486602593AAA236BEBA48C2838F6DE1284EB81DC431EEC6C69B45713`.

IB6 brush triggers. The retail SP inventory contains 2,137 Outcast and
1,926 Academy once or multiple volumes. Both games filter difficulty before
spawning. Map bank version 4 keeps that filter separate from touch flags,
uses the volume as the script owner, retains sparse parameters and reads
delay as integer seconds. Use, facing and fire can be required independently
of player-only filtering. NPC approach checks and Academy hints share the
touch actor filter. Scripted activation bypasses touch-only conditions.

The focused loose exports restored the NS Starpad hangar switch (357,
Use without PLAYERONLY, `ns_starpad/switch`, nine `hangardoors` receivers)
and Cairn Assembly's easy-only volume (22, flags 1537,
`cairn_assembly/kyle_conv2` affecting Kyle). Compared with the older loose
maps, the same native validator reduced once/multiple review rows from 52
to 2 and from 18 to 3 respectively. Starpad's `vbin` and `guns` lack a
matching authored targetname. Check dynamic aliases at IB10. Cairn's
`squad18`, `squad25` and `t914` need the six missing Reborn placements
(30, 48, 65, 1588, 1647, 1648) from the IB2 duelist inventory refresh.
Check the actual door and conversation sequences at IB11.

Hoth 2 exported with its registered grouped lighting settings. Trigger
292 (flags 257) excludes Easy and fires once at three `t21347` receivers.
Its two findings cleared (7 to 5 trigger review rows). Trace remaining
targets `AT_ST_IONEntrance`, `t109`, `t158`, `t181` and `t182` at IB7 and
recheck at IB10. Loose SP debris now shares the scene shader index and
all 32 chunk meshes exported. The non-catalogue Hoth 2 run without light
trimming still exhausted the geometry work budget during map writing.
Keep that converter limit separate from receiver resolution.

The Release RBSP, Raven text and logical fixtures passed. In hidden Vulkan
on Pit and Yavin1b, `tools/tests/jkx_trigger_rearm.py` recorded the same
score sequence on both maps (`0 0 1 11 11 11 22 322 322 342`). Delayed
entry and exit survived save/load. A swept crossing activated two receivers,
retired the brush without firing its exit target and rejected inactive,
named, NPC-only, Use and fire gates. Crossing again while holding Use
activated only that gate. The staged and linked game DLLs matched during
the run (SHA-256 `EF0D32339C42BD539075B5D251EE12DF79AEA37BB6B8A92CFE089248E084E6C3`).
No retail once/multiple trigger requested fire. Verify sustained NPC fire
separately if content uses it. The current NPC check uses the last attack
timestamp.

IB7 scene owners. In both retail SP trees, surviving non-NPC entities run
their spawn behavior after script association. Worldspawn runs separately
and temporary navigation goals are freed. Generated non-NPC loops follow
owner lifetime, including objects with zero health. Keep Vjun2 runner
1306's `BS_WANDER` unresolved at IB10 unless a script is found. Retail
only interprets that behavior name on NPCs.

Focused loose exports compared with the prior stage using `mapvalidator
--logic` reduced review rows from 36 to 6 on the selected entities.

| Scene and source entities | Before → after | Evidence and follow-up |
|---|---:|---|
| Bespin Undercity 135, 173, 175, 290, 221, 724 | 18 → 0 | Four static spawn scripts and fourteen parameter bindings resolved. |
| Artus Topside 168, 537 | 2 → 0 | Each ion cannon owns its spawn script. |
| Kejim Post 1742, 1743 | 2 → 1 | Speaker 1742 owns its callback. Check dynamic activation of `cin1_sound2` at IB11. |
| NS Hideout 67, 69 | 6 → 4 | Both cart use scripts link. The four open and close targets differ from the suffixed BSP receiver names. Retain the authored mismatch and check cart travel independently at IB11. |
| Hoth 2 277, 525, 436, 292 | 8 → 1 | Hall prop retains three parameters. Trigger 312 reaches walker spawner 436. E-Web 525's AFFECT depends on the spawned actor. Check activation order at IB11. |

Hoth 2 targets `t109`, `t158`, `t181` and `t182` have no receiver in the
surveyed BSP or scripts. Keep them visible at IB10. Walker combat point
preference and firing distance still need AI consumer verification.

Release RBSP, Raven text, logical fixtures and the include audit passed.
In hidden Vulkan on Pit and Yavin1b, `tools/tests/jkx_scene_owners.py`
observed one spawn and one use callback, a 90-unit door move to the
`parm16` tag and release of script control. A triggered AT-ST ran its
guard script, reached 2,000 health and accepted a cinematic order through
its alias in both titles. The staged and linked game DLLs matched
(SHA-256 `DDC0FC0CABFF576242CDC0076E9DD057A0F92A6134D02DBDE1E5902A81C23BC0`).
These fixtures qualify shared execution. Retail sequence checks remain at IB11.

IB8 receiver-local ROFF playback. The native compiler records PLAY paths
and the enclosing AFFECT or callback owner. Map linking attaches each
distinct path once per receiver and preserves aliases, intervals, samples
and notes. The former hall brush indices, crystal clip lengths and flight
slot tables no longer select motions. Flybys own their source IDs directly.
Eleven moving ships previously had a second breakable receiver across Artus
Topside, Yavin Canyon, T3 Byss and Vjun 1. The escort remains a passive mover.

Focused loose comparison against the prior stage used the authored source
entity and path, resolving the old numeric slots before comparing calls.
All 133 PLAY calls retained their order across those four maps, Kejim Post,
Kejim Base and T2 Wedge. All 59 tracks on 43 receivers matched the prior
8,908 frames, including intervals, positions, angles and notes. Kejim Post
retained 22 hall tracks, including the joined breakable. Kejim Base retained
both crystal paths. T2 Wedge retained the two 440-frame introductions and
six routes each on the bomber and effect. A subsequent writer correction
removed a duplicate origin key on the moving breakable. The native RBSP
fixture checks that final output. Refresh maps and scripts together at IB10.
Keep unrelated missing callback and asset diagnostics in the catalog review.

Release RBSP, Raven text, logical fixtures, fresh clangd diagnostics and
the include audit passed. In hidden Vulkan on Pit and Yavin1b,
`tools/tests/jkx_roff_tracks.py` verified replacement of a running track,
independent playback across a script flush, completion waits on a mover
and a prop, and replay. Both runs ended at relative offsets (32, 24, 0)
and (0, 0, 18). At test time the staged and linked DLLs matched (SHA-256
`90BF09F44EB9D54FB49DEB04DCB576CC407E9427A4B75085FD9F2779A7D97610`).
The final Release restage after the pivot fix also matched the linked DLL
(SHA-256 `38B46F66E6CCD2C7EC999C1A3DE16CBB31E2A88B05E6AE7DE8831B9DCD0708F4`).
These live checks used controlled receivers. Recheck authored sequences
and persistence at IB11.

IB9 adapter review. Campaign version 35, map bank 7 and ICARUS handler 7
use named behavior slots for both titles, including explicit clears and
replacement after a delay. A reserved save word preserves the prior layout.
Old loose exports still need the crystal event and camera marker keys.
The runtime accepts those inputs until the IB10 refresh. Fresh output uses
ordinary scale, visibility, named path corners and gaze markers. The
camera inventory found 322 named Outcast and 112 named Academy SP corners.

Outcast now binds the danger room, crate parts, switches, scripted
crusher damage, door teams and key cues through ordinary brush and
callback readers. Invisible shot, navigation and aim receivers use
the authored fields and collision masks. Keep geometry constraints where
a rectangular shot volume or a single aim volume is required. The examiner
still selects its model-specific collision representation. Keep the
display overlays and hologram materials. Separate guard and ambush
spawns still carry direct actor names and initial crouch timing. The
Base miners need `BOTH_FORCEGRIP1` for `place_mines`. Check their clip
banks and spawn timing before changing those profiles.

The four loose Vulkan exports retained every previously represented source
ID. Against IB8, Post retained 1,837 IDs and Base went from 1,744 to
1,745. Base runner 1605 now resolves `gshelf2` on 1608. The former
Post crate index test had dropped it. All 90 danger movers kept identical
callback bodies, origins, aliases and three parameters. Post retained
both crusher cues and damage, 22 hall tracks and all four supply doors.
Base retained both crystal paths. The early deferred-brush diagnostic for
Base 252 is followed by a campaign brush with health 1 and material 12.

Against the existing loose install, Yavin1 retained 337 IDs and Yavin1b
622. The four false spawned aliases on 165–168 disappeared. Five
troopers now use the cinematic spawner per flag 32. The older declaration
set leaves six additional profile lookups unresolved on 109–111, 170,
200 and 201. Recheck `cin_yavin1b_stofficer`, `cin_yavin1b_vkothos`
and `cin_yavin1b_storm_pair` against the refreshed banks at IB10.

Release RBSP, Raven text, combat policy, logical validation fixtures,
the include audit and focused clangd diagnostics passed. The staged
and linked game DLLs matched (SHA-256
`323DE69A41E687F52F8E74DE640A78ADB7FC5A367D0FEFEB65F4223F78908918`).
These are conversion and structural checks. Authored playback, camera
travel and restored callbacks belong to IB11.

### IB10 catalog comparison

Use the [pre-pack capture and comparison](../jkx-mapvalidator.md) against
the original IB0 reports. The first paired run matched all 3,208 captured
files byte for byte. It still exposed 14 missing scripted actors and 137
unresolved creature declarations in both outputs. A loose development
installation already contained the missing Academy beast bank.

The comparison traced 56 apparent lost calls per export to 17 renumbered
groups on ten maps. Require unique group identity and check the individual
results after matching. Keep the [reviewed input gaps](../../../tools/jkx/ib10_reviews.json)
separate from successes. Five Outcast and four Academy use programs are
absent from the retail inventory. Hoth3 267 and Vjun2 1306 retain
`BS_WANDER` in non-NPC slots. Both games consult the behavior table only
on NPCs. NS Hideout 256 has no authored use program. Recheck the live
Yavin Canyon flyover, T1 Sour trigger and T2 Rogue field counters at IB11.

Outcast now resolves Lando, Reelo and the bartender from their SP profiles,
including Reelo's distinct footstep bank. Artus Detention sentries accept
the shared spawn flags and optional yaw. Doom Detention's named squad
spawns on its trigger. Doom Shields retains the six sentries' spawner
aliases without assigning them to unnamed children. Verify firing order
and AI after activation in IB11. Both titles retain vehicle callback names
for GET. Check the AT-ST spawn on Artus Topside against the mount's actual
function key.

Campaign version 37. The two isolated native exports covered 46 Outcast
and 57 Academy maps. The Outcast installer ran its Kejim Post fixture
refresh. No lighting bake or playable map replacement was requested.
All 3,218 captured files matched their packed members byte for byte
(103 maps, 61 linked scripts, 2,367 reusable programs and 687 declarations).
The final comparison against IB0 matched 21 renumbered groups per export,
including the overlapping Korriban 2 skip numbers. Zero loose/packed
disagreements, lost proofs or unexplained new failures remained.

| Title | Scripted NPC IDs represented | All NPC IDs represented | Linked use runners |
|---|---:|---:|---:|
| JK2SP | 1,377 / 1,377 | 2,057 / 2,061 | 1,005 / 1,011 |
| JK3SP | 968 / 968 | 2,007 / 2,008 | 646 / 650 |

The 863 IB0 scripted ID gaps and all 189 original unmapped literal AFFECT
aliases cleared. Confirmed Yavin1b's three cast definitions and four
anonymous children. Both Korriban 2 actors 317 and 327 use the Ragnos rig
(8/8 local clips), with 317 linked to `kor2/cin_spawn`. The Academy
creature bank resolved all 137 profile lookups on Hoth2, Hoth3, T1 Danger,
T2 Rancor and T3 Stamp.

Keep the per-source owner and check in `.tmp/ib37-final/findings.tsv`
(regenerate with the documented comparison). Per export, 4,665 review
rows remain, including 1,692 without a static entry path and 1,636
requiring trigger order. There are also 46 external fields, four
exclusions and one unsupported MP slot (Siege Hoth 300, outside SP).
These are overlapping observations, not completed gameplay tests.

- NPC conversion owns the five remaining IDs without authored script slots.
  Check Galak's mech flag on Doom Shields 75 and 1697, Morgan's cinematic
  profile on Valley 124, the prisoner trooper on Yavin Final 1125 and the
  scripted rocks on Korriban 2 222 against retail spawn behavior before
  supplying any missing actor or prop.
- IB11 world and script checks include Cairn Reactor worldspawn parm1,
  Vjun2 triggers 234, 1355 and 1357, Vjun3 trigger 254 and ambiguous
  crane and ore receivers on T3 Stamp 571 and Taspir2 318. Trace actual
  activations, selected owners and restored state with `d_icarus 2`.

Release build, RBSP, Raven text, combat policy, logical validator,
eight comparison tests, include audit and focused clangd checks passed.
Linked and staged game DLL SHA-256
`782BF3AB99D13EC932C458B433E94FC73986605F905E3B2E4E54814DE9DA1A8C`.

### IB11 live qualification

First pass on the version 37 exports. Use the existing isolated profile
with its own `setup/content/jkx` and compiled cache. The IB10 packs were
hardlinked there unchanged. Native setup verified all 14 hashes on first
use and reused all 14 on the next launch. Run from `.install` with hidden,
muted 720p Vulkan and input capture disabled.

- `jkx_packed_travel.py` passed both cold and cached routes. The Post
  exit reached Base, then Artus Mine. All three kept armor 50, weapon 0
  and ownership mask 4097. Yavin1's intro skip reached Yavin1b, then
  Academy1. Both Yavin maps kept armor 100 and weapon 2, mask 4.
  Academy1 honored NOWEAPON with weapon -1 and mask 0. Both repeats
  preserved destination cache identities.
- `jkx_kejim_callbacks.py --installed` passed Jan's door, hold, crouch,
  rescue and combat orders, the radar camera interruption and Base's
  coolant activation and shutdown. The probes confirmed the script bank.
- `jkx_yavin_companion.py --installed-profile <profile> --trees saber`
  passed the help scene and both saber cuts. Rosh reached X 1303.28 on
  the crossing. Movers 327 and 115 kept their exact sampled poses across
  reload. The separate `--howlers` check observed autonomous attack,
  both death handoffs and gate counts 3, 2, 1, 0 with activation at zero.
- Run `python -B tools/tests/jkx_script_load.py --installed --profile <profile> --q4 <root> --resume`
  with the same profile. The six travel maps passed the independent
  compiler, load, post-load marker and PK4 origin checks. Finish the
  remaining catalog in `jkx/logs/script-load-installed.json`. Count
  25 Outcast and 34 Academy SP maps separately from the two Academy
  Siege scripts. A successful load only verifies entry.

#### Installed map entry failures and rechecks

The first wider run confirmed seven Outcast and three Academy entries
and exposed two navigation failures. A failed preparation can return to the menu without ever
producing a map marker. The sweep now records the failure immediately.
Keep the version 37 report separate from the version 38 run.

| Evidence | Correction | Live recheck |
|---|---|---|
| Bespin Undercity, world patch 3905 imploded during AAS expansion. A near-coincident edge reversed one triangle. | Merge only agreeing triangle normals. Require three surviving edge planes in addition to the opposing faces. | Finish navigation and enter the installed map. |
| Cairn Assembly, Mark I hull height 120 exceeded the aas96 ceiling. Five flying profiles also extended below their assigned hull. | Register aas_mark1 at the authored dimensions and use aas_probe for the affected airborne droids. | Verify map entry and the two voice waits on trigger 22. |
| Artus Topside, AT-ST 190 returned before posting its spawn callback. Both installed titles lacked vehicle assets. | Export the Outcast walker and Academy vehicle jobs from the selected retail inventory. | Check both movement tasks on the live walker and Hoth2's E-Web order. |
| Droids provided numeric speed defaults in script callback keys. | Keep defaults in the profile. Read SET_WALKSPEED and SET_RUNSPEED overrides after spawn, including zero. | Check spawn logs and subsequent speed changes. |

Version 38 matched 3,239 captured files byte for byte against both
installed banks (1,668 Outcast, 1,571 Academy). The 103-map comparison
found zero packed/loose differences and zero unexplained regressions.
All 14 pack hashes passed first-use verification. Neither title emitted
speed overrides in generated definitions. The linked and staged game
DLLs matched SHA-256
`44C7438E46E2EBBF87907E9665F1E58EFA1824DA310E02C7896AEBE82D84715F`.

Artus Topside and Cairn Assembly reached the live entry markers without
the walker or speed callback warnings. Run `jkx_ib_callbacks.py` with
`--q4 <root> --profile <profile> --maps artus_topside cairn_assembly`.
The installed Artus AT-ST had 2,000 health, heavy weapon protection,
`artus_topside/atst_start` and both go1/go2 tasks. Cairn compiled and
loaded aas_mark1. Trigger 22 retired and the two voice tasks at offsets
42 and 147 advanced from token 1 to 2 in order.

After patch expansion succeeded, Bespin Undercity still leaked in aas32
from spawner 101. The pointfile crossed solid brush 2068 near X 3634,
Z 13591. Two traces found the solid after chopping but lost it during
BSP distribution. A roughly 0.08-unit crossing fell within the 0.1
classification tolerance. A second long, thin cap had only two long
edges. Distribution now uses the 0.01 plane tolerance and checks cap
area. The standalone aas32 build found 26,205 reachable areas. Managed
Vulkan entry then passed in 107.48 seconds without changing the map.

#### Installed callback checks

On the version 38 exports, nine of eleven initial callback cases passed
after the corpse channel and probe fixes. In addition to Artus and Cairn:

| Map | Observed in the installed game |
|---|---|
| Kejim Base | Trigger 152 killed officer 192 with full-body `BOTH_DEAD9`. The player received key4 and panel 193 changed from 0 to 1. Separately, `jkx_kejim_callbacks.py --installed --case base --restore` restored one runner 1563 midway through its second wait. The coolant use at script offset 118 preceded the 2.2-second marker and offset 50 followed it. |
| Kejim Post | Speaker activation and intro skip completed. |
| Doom Detention | Trigger 147 dispatched the six guards through their task aliases. |
| NS Starpad | Hangar travel reached −15.98 and the use gate cleared. |
| Hoth2 | The pending walker spawned with 2,000 health and chase disabled, then accepted the E-Web cinematic order. |
| T1 Sour | Trigger 24 consumed runner 23 once. The missing retail `falcon_obj` program prevents checking playback. |
| T2 Rogue | Counters 112, 117 and 125 advanced their respective runners. Field states changed from 1/1/0 to 0/0/1. |

NS Hideout and Yavin Canyon stopped in startup runners 1008 and 146
before initializing the cart and flight variables. The objective bank
contained only eight Kejim entries. Earlier mission references also
failed on Artus Topside despite its walker passing the targeted check.

Outcast version 39 reads all 62 objective IDs from `strip/objectives.sp`.
The installed declaration now resolves 57/57 literal objective references
in linked map scripts, up from 8/57. Academy stayed at version 38 with
87/87. Run `check_campaign_objectives` in `jkx_retail_pack.py` against
both titles. The repeated IB10 comparison matched all 3,239 files with
zero unexplained changes or loose/packed differences across 103 maps.
Linked and staged game DLL SHA-256
`7ADE6C7A4825C991C79E960CE82C8436FA535C912C50015C6EDB13D36ED54F00`.

The two failed cases passed on the refreshed install. Both Hideout carts
reached their open and closed tags with state 1 then 0. The Canyon probe
explicitly selected branch 4 on runner 305. Receiver 377 recorded a
sender and retained an empty function for the missing `fly_overs4.ibi`.
This confirms dispatch only. The eleven passes span the two export runs.

#### Cross-map receiver checks

The Outcast 39 / Academy 38 sweep reached all six additional entry
markers. Five of the six initial receiver probes passed. Reproduce with
`jkx_ib_callbacks.py --q4 <root> --profile <profile> --maps cairn_reactor doom_shields t3_stamp taspir2 vjun2 vjun3`.

- Cairn Reactor omitted worldspawn parm1 while sniper 147 retained 5.
  The Vjun2 and Vjun3 probes confirmed four inert trigger exclusions,
  both pairs of ambient changes and five t544 spawns on trigger 1356.
- On T3 Stamp the last registered crane receivers were 574, 266, 265
  and 264. Taspir2 selected ore mover 322 over 317. The probes observed
  task ownership and advancing Y on the path from cp1 to cp2.
- Doom Shields retired both sentry triggers. All six drones targeted
  the same player, but only the second group fired. The first test put
  Kyle's feet at −75.8 below the floor at −64. Repeat above the floor.

Run `jkx_ib_log.py --profile <profile>` alongside the installed load
report. It groups script warnings by map before each active marker
and ignores the engine's repeated warning summary. Only the load
harness verifies signatures against the current build. A successful
entry can still contain rejected script operations.

#### Refreshed SP receivers and pending live verification

The entry logs exposed six rejected emitter moves on Cairn Reactor and
a seventh on Artus Detention. Both retail SP games promote nonclient
props to movers at MOVE time. JKX now gives a breakable model native
parametric physics on its first accepted motion, preserving its own use
and damage handling. Verify all six positions and facing directions
against the authored tags. Check Doom Shields generator 45 for script
frame state on a single-sample model and Vjun3 door 797 for a late
frame range on a brush without a spawn-time range.

Check Artus Detention's global reference tags 1992 and 1993 before
named entity fallback. Its start script also requests upper_booth1 and
upper_booth2, which the retail BSP lacks. Taspir2's skip removes
npc_introPlayer2, but the original map supplies only npc_introPlayer1.
Keep those source mismatches visible.

The five IB10 IDs lacking their own behavior slots still receive orders
from other scripts. Recheck Doom Shields 75 and 1697 (armored Galak),
Valley 124 (Morgan), Yavin Final 1125 (prisoner trooper) and Korriban 2
222 (animated rocks) on the new exports. Verify their spawner aliases,
actor declarations and requested poses separately from map entry.
Campaign versions 40 (Outcast) and 39 (Academy) also need the
Artus Topside cinematic crouch, Bespin Streets R5-D2 `BOTH_RUN1STOP`
and hold, and complete root coverage on the Academy cinematic rigs.
The installed Outcast 40 and Academy 39 packs resolved all 57 and
87 literal objective references respectively. Further script changes
below supersede these packs for the live run.

Repeat T3 Stamp with the save between crane activations and run
`jkx_ib_roff.py --q4 <root> --profile <profile> --restore` for the
Kejim Base hand attachment, crystal rotation and subsequent lowering.

#### Plain camera tags and rejected animation orders

Both SP versions of `g_ref.cpp` register tags even without explicit
angles. The earlier Doom Comm load rejected `cinematic27_start_cam`.
Use the temporary SP view at the marker's pose for a cut or opening.
Keep the marker stationary for later lookups. The installed probes also
cover NS Streets, Valley and Korriban 2. Yavin1b's unaddressed runner
446 references two Yavin1-only tags. Leave missing destinations visible.

Both versions of `Q3_Set` complete rejected animation requests immediately.
Outcast's humanoid library lacks `BOTH_SCARED1` and `BOTH_DEADFORWARD1`.
The bartender also requests the literal clip `-1`. Emit independent SET
and HOLD commands and wait only on accepted task requests. Retain the
missing clip diagnostic. Check that Bespin Undercity callback 72 clears
and restores the Ugnaught's Mind Trick response around the console use.

Outcast 41 and Academy 40 passed the IB0 comparison across 103 maps
with zero unexplained regressions and zero loose/packed differences.
All 3,243 files matched (103 maps, 61 linked scripts, 2,367 reusable
programs and 712 declarations). Both objective counts held. The five
spawners above now have the expected actor declarations and aliases.
These checks do not prove playback. Fresh focused clangd diagnostics,
native BSP, Raven text and combat fixtures, logical validation, eight
comparison tests and the include audit passed. The linked and staged
Release game DLL matched SHA-256
`C1B6BA8D5CB6609C76F2B7B3D28B91DCB1A0DF7304C602A9C22F7D45CC53F0FC`.

#### Installed 41/40 follow-up

The first eleven priority entries passed. On that same build, the
separate Doom Comm, NS Streets and Valley probes confirmed all three
Outcast marker poses. Valley's opening hid and revealed Morgan on cue.
All six Cairn Reactor emitters reached their assigned positions and
directions. Vjun3's ambient switch passed and its door frame warning
cleared. Artus Detention kept the missing retail booth warning but
accepted both Kyle tags. The wider entry sweep is still in progress.

The Bespin Undercity, Doom Shields, Yavin Final and Korriban 2 **probe**
scripts failed to compile on entity conjunctions. Repeat with the
separate entity guards. T3 Stamp restored the first crane and all four
advanced, but the fourth was already moving at save time. Repeat the
earlier save to prove that a pending order survives.

The following changes linked separately during that sweep. Fresh
focused diagnostics and native BSP tests passed. Stage the new DLL
and converter, refresh Outcast 43 and repeat the installed checks.

- Doom Comm lost Kyle's walk to `cinematic27_kyle_stop` on a full-body
  hold. Check that the independent channel timers preserve navigation.
- NS Streets rejected four motion events on usable brushes. Preserve
  native mover ownership with secondary models or use scripts. Check
  the seven affected pivots across NS Streets, NS Hideout and Cairn Bay.
- Kejim Base restored the save but never attached or lowered the crystal.
  LOOK_TARGET failed before the hand and voice orders. Both retail SP
  spawners give NPCs both names. The converter had suppressed the regular
  name on Kyle, Jan and Mon Mothma. Repeat the crystal probe after
  conversion. The BSP separately lacks `between_kyle_jan_focus`.

#### Installed 43/40 cinematic and receiver checks

The 103-map comparison matched all 3,243 files between loose and
packed exports (1,671 JK2 and 1,572 JK3). The 42 renumbered callback
groups left no unexplained changes. Linked and staged Release game DLL
SHA-256 `5B4ACF3DEB746F1ED8846425F1BF8D0F0E1B5C6275963B87E37FB5405FB99A34`.
All 14 priority maps reached their installed script entry markers.

- Kejim Base `jkx_ib_roff.py --restore` passed. The two actor names
  restored the LOOK_TARGET path. Both camera update loops now advance
  active ROFF movers owned by the current cinematic. Kyle kept the
  crystal on `rhang_tag_bone`. The desk track advanced from frame 17
  to 31, resumed at 22 after reload, reached 32 and lowered 15.76 units
  to its authored endpoint. The missing focus target remains visible.
- Both Hideout carts, the falling crate and Cairn Bay container passed.
  Bespin Undercity's Ugnaught cleared and rearmed. Both Doom Shields
  groups fired seven shots per sentry and both Galak checks passed.
  The six Reactor beam paths, Morgan's reveal, Korriban 2 rocks and
  Vjun3 ambient changes passed. Valley separately logged cinematic
  Desann (spawner 62) outside world bounds. Morgan's check covers only
  his own scene.
- Yavin Canyon runner 146 addresses four future AT-STs before their
  squad triggers. Outcast `NPC_spawn.cpp` assigns the live names on
  spawn and `Sequencer.cpp` discards unresolved AFFECTs. Keep these
  diagnostics. Trooper 148 from squad one starts inside trigger 188.
  Check all dormant aliases before activating any squad.
- Repeat Doom Comm's arrival and Yavin Final's held crouch with timed
  dialogue. Sample the five Streets movers independently. T3 Stamp's
  9.5-second wall-clock delay sampled game time 34.416 with all four
  cranes active. Check pending orders with skip disabled.

#### IB11 final results

The final Outcast 43 and Academy 40 exports supersede the intermediate
counts and recheck instructions above. Native mapvalidator matched all
4,069 NPC source IDs, including 1,377 Outcast and 968 Academy scripted
NPCs. Of 1,661 runner records, 1,651 linked. NS Hideout 256 has no
authored use script. Nine references name seven unavailable retail
programs, including three calls to `t3_rogue/field_off`. Keep these
external dependencies with the source inventory owner. Recheck against
the winning PK3 program list if the source set changes.

The structural comparison in `.tmp/ib43-compare/findings.tsv` groups
4,685 occurrences per export into 4,034 findings. These comprise 3,987
unresolved static checks, 46 external fields and Siege Hoth 300's
unsupported multiplayer spawn slot. Each row gives its owner and check.
Trigger order and dynamically assigned targets still need individual
gameplay evidence. The two Siege entries test loading only.

**Final Release gate.** Both linked and installed game DLLs hashed to
`C9B59DF206DB9914ADC5630FE4EAE8ADD7C99A3B96504C61EE8A61F28AAB4033`.
Focused clangd diagnostics, AAS contract, RBSP, Raven text, combat
policy, logical validator, eight comparison tests and include audit
passed. Run `jkx_script_load.py --installed --profile <profile> --q4 <root> --resume --timeout 3600 --batch 4`
from the test tools. The final installed report passed 25/25 JK2SP,
34/34 JK3SP and 2/2 JK3MP entries. Each required Vulkan, the expected
script bank, successful compiler file list and an active map marker.
For Siege, verify the mounted script before the server locks
`fs_debug`. These checks do not certify full campaign playthroughs.

- T1 Danger start 209 lies inside monster-only brush 4379. None of the
  131 sand creature spawners requests AAS32. Converted maps with only
  such clipped player seeds use the native unused-hull output. Actual
  actor seeds and failed floods retain their normal checks.
- `jkx_ib_callbacks.py` confirmed T2 Trip's intro and triggered ending
  swoops held `BOTH_CIN_1` and `BOTH_CIN_8` on their own rigs. Triggering
  the ending directly skips the rider encounter, so this does not prove
  rider cleanup. With timed dialogue, Doom Comm's Kyle reached his stop
  and Yavin Final's prisoner held `BOTH_CROUCH3` on both channels.
- All seven Outcast pivots passed. Observe the full 36-second second
  pod loop on NS Streets. All four Yavin Canyon aliases resolved to live
  walkers after squad activation. T3 Stamp's cinematic autosave sampled
  the first crane moving and the fourth still pending at 9.280 seconds.
  Reload restored that state at 9.408 and all four advanced afterward.
- `jkx_ib_log.py` retained seven startup diagnostics. Artus Detention
  lacks `upper_booth1`. T2 Rancor 501 names `script_camTarget1` in
  `fakeplayerspawn` without a matching BSP receiver. Check both against
  retail entity data before changing conversion. The four Canyon orders
  precede spawning. Yavin Courtyard 1235 tries to kill `dead_rebel1`
  before trigger 43 spawns squad member 1332 with its own kill script.
  Outcast `Q3_Kill` warns and returns for an absent target.
- The Valley bounds warning remains a separate NPC placement check.
  Inspect Desann 62 with spawn flags 224 through the cockpit scene,
  including floor contact and the nonsolid collision mask. The binding
  campaign did not change his authored position.

### Logical validation contract

Extend the [existing native validator](../jkx-mapvalidator.md) with an
independent logical pass. Read the source BSP entity data, exported map,
linked map script, reusable script inventory and relevant declarations.
Support loose and packed input without requiring a compiled `.proc`, AAS
or lighting bake. Keep geometry validation available independently.
Use Python for orchestration and reporting only.

- Match source IDs to emitted entities and identify substitutions, merged
  outputs and runtime-created actors. Check behavior fields against executable
  callbacks, including direct `script_init`, built-in states and late bindings.
  A stored script name alone does not establish execution.
- Trace activation chains from world and player startup, touch, use, death,
  timers and scripts. Keep ordinary targets, script aliases, spawners and
  spawned receivers distinct. Detect orphan triggers, missing receivers,
  lost parameters, invalid callbacks and unreachable chains. Check required
  activation order where it is provable. Flag dynamic or conditional routes
  for review instead of assuming they are unreachable.
- Report title, map, source ID and class, skill or spawn condition, field,
  expected target or program, observed owner and binding, reason and severity.
  Separate confirmed losses, missing retail inputs, intentional exclusions,
  unsupported owners and unresolved runtime paths. Preserve stable finding
  identities for before/after comparison and per-map drill-down.
- Test valid and broken chains, a triggered spawn, a late or replaced receiver,
  a skill exclusion and a built-in behavior. Use the existing script binding
  and map-load fixtures alongside this pass. A clean static report cannot
  certify mission completion.

Compare both retail SP implementations before sharing decisions. Use bounded
changes and batched qualification. Compile affected targets during a batch,
run focused checks at its end and reserve the full survey for IB0 and IB10.
Recompile changed maps only where live checks require it. Keep remaining
dependencies explicit and follow the manual sourcemap policy during playtesting.

## Classic UI rework campaign

**UI0–UI7 complete under JKX-R05.** See
[UI7 evidence and limits](#ui7-evidence-and-limits) for unverified routes.
Bring Outcast up to the widescreen
and interaction standard of the Academy front end. Keep each game's
retail composition, colors, typography, sounds and motion. Start with
UI0–UI2 so both titles can use the same settings and controls before
reworking individual screens.

Build on [UI separation](#ui-separation-campaign) and the
[retained interface](#retained-jedi-interface-campaign). The starting
inventory has 72 JKX RmlUi documents, including nine touch variants.
One document can serve multiple screens and modes. Track each reachable
screen by variant, entry point and state. A document link establishes
ownership only. Retain the [prior qualification limits](#ru11-integrated-qualification)
and record fresh visual and interaction evidence separately.

### Coverage by variant

| Variant | Front end and campaign or match flow | In-game checks |
|---|---|---|
| JK2SP | Blue Outcast home and animated emblem, New Game, difficulty, campaign modifiers, save/load and credits | Pause, loading, failure, objectives, datapad, weapons, Force and walker HUD |
| JK2MP | Outcast arena home, player and Force setup, server browser, host, bots, demos and connection | Team selection, voting, scoreboard, chat, spectator and match status |
| JK3SP | Preserve the Academy projector and creation flow, check difficulty, modifiers, save/load and credits | Pause, loading, failure, datapad, Moves, mission selection, Force allocation, weapons and vehicle HUD |
| JK3MP | Preserve Academy arena navigation, character and saber editors, check Force setup, browser, host, bots, demos and connection | Team and role selection, voting, Duel and Power Duel, Siege classes, objectives, briefing and results |

All four variants cover settings, controls, confirmation and error dialogs,
loading feedback and HUD scaling. Keep title and SP/MP switches on the
disconnected home only. Pause returns to the current session. Disconnect
returns to the selected home and respects installed title availability.

### Milestones and acceptance

| ID | Depends on | Work and exit check |
|---|---|---|
| UI0 | Existing RU11 baseline | Capture representative states and trace screen owners. Extract shared safe frames, vector primitives, focus, dropdowns and transition timing from the Academy implementation. Verify unchanged Academy layout and actions, aligned hit regions, reduced motion and focus recovery after interrupted transitions. |
| UI1 | UI0 | Rework both Outcast homes, emblem, side panels, highlights, title and mode switches, quit and return transitions. Preserve the Academy projector and movie. Check all four routes, single-title installs, back navigation and disconnect. |
| UI2 | UI0–UI1 | Share the OpenQ4 settings backend across both titles and modes. Cover graphics, advanced options, audio devices, gameplay, bindings, mods and driver information. Offer Low, Medium, High, Ultra and freely editable Custom. Verify shadow, PBR and antialiasing choices against renderer capabilities. Preserve launcher overrides. Test apply, cancel, restart confirmation and rollback from home and pause. |
| UI3 | UI2 | Rework both campaign flows from difficulty through loading, pause, save/load, failure, retry and credits. Preserve campaign modifiers and Academy character and saber creation. Verify preview changes, save selection, overwrite confirmation, cancellation and gameplay return. |
| UI4 | UI2 | Rework both MP hubs, player profiles, server filters, hosting, bot slots, demos, loading, connection, welcome, retry and error dialogs. Use dropdowns for long lists. Verify selection survives refresh, host and join work, and cancel, failure and disconnect restore focus. |
| UI5 | UI3–UI4 | Finish the in-game datapads, objectives and Academy mission → Force → weapons flow. Cover MP loadouts, teams, voting, Power Duel roles and Siege class, briefing and result pages where supported. Verify Back, confirmation, server rejection and pending respawn changes against actual gameplay state. |
| UI6 | UI5 | Refine meters, selectors, optics, targeting, mission notices, subtitles, vehicle panels, scores, chat, team and spectator overlays. Check followed-player ownership, overlap, expiry, death, respawn, intermission and Classic/Stock switching. Preserve existing rendering enhancements. |
| UI7 | UI0–UI6 | Close the screen inventory across all four variants. Audit every supported language, long labels, accents, CJK glyphs and missing strings. Verify desktop and touch layouts, keyboard, mouse, controller and reduced motion. Publish per-screen results and identify any unsupported route with its owner and reproduction check. |

### Implementation and qualification

- Keep shared interaction behavior in JKX owners. Parameterize artwork
  and layout by title and dispatch mode-specific actions at runtime.
  Keep the upstream RmlUi documents, generators and Stock defaults intact.
- Generate JKX documents from `tools/jkx/ui/`. Use native `jkxQ3Convert`
  for retail assets. Replace simple bitmap geometry with editable vectors
  and baked labels with localized text. Retain complex illustrations,
  portraits, textured artwork, levelshots, movies and live model previews.
- Fit controls safely at 4:3, 16:9 and ultrawide. Extend backgrounds
  independently of the control canvas. Check 720p and 4K for clipping,
  distortion, popup placement, cursor alignment and text readability.
  Dropdowns must support direct selection, scrolling, keyboard and
  controller navigation, cancellation and return to the invoking control.
- Localize each changed screen as it lands. Use the original language
  sources where available. UI7 verifies completeness across the full set.
- Follow [batched qualification](../jkx-sourcemap-qualification.md).
  Check generator reproducibility, loose and packaged precedence, paired
  retail and JKX views, transitions and actual actions in the staged
  Vulkan runtime. Record fixture, live and physical-device evidence
  separately. Keep unavailable hardware and service checks explicit.

### UI0 baseline and shared components

The hidden Vulkan home cycle exercised JK2SP → JK3SP → JK3MP → JK2MP
→ JK2SP with pointer and focus input. All three runs reached the expected
home and initial focus. SDL resized the requested 960, 1280 and 1680 by
720 windows on the secondary display. The Hungarian, German and French
captures measured 970×752, 1290×752 and 1690×752 respectively.
`tools/tests/jkx_ui_home_cycle.py` checks the requested initial swapchain
and each capture against its latest drawable. Exact aspect ratios still
need separate qualification. The German Outcast home shows black side
bands beside the original centered artwork.

`tools/jkx/ui/classic_menu.py` owns the centered canvas, independent
background and entrance layers, vector focus strip, control feedback
and dropdowns. The Academy sky and projector stay with Academy.
`python tools/jkx/ui/generate.py --check` matched all 72 documents
before and after extraction. This preserves existing actions and geometry,
including the browser activation issue tracked separately below.

The [screen inventory](../jkx-classic-screens.md) links Classic routes to
native owners and document state across all four variants. Seven documents
still lack independent route evidence. Revisit them with their screen
families before UI7. Check the inventory with
`python tools/tests/jkx_classic_screens.py`.

The browser had replaced the last activation command, which became the
entrance timeline when Academy gained motion. Create Server also requested
focus twice. Both now replace the inherited focus operation by control ID
and animate only the visible panel. Five checks in
`tools/tests/jkx_classic_interaction.py` cover the generated bindings,
motion, dropdowns and modal focus. The staged Vulkan package passed
`jkx_ui_home_cycle.py --arena` in JK3MP with motion and JK2MP with
reduced motion. Back restored Join focus and Create opened on Mode.
At 325 ms Academy was still leaving Play. At 615 ms the browser owned
focus and accepted Back during its entrance. These probes used retained
commands. Physical controller and touch checks remain open for UI7.

### UI1 Outcast homes and navigation

The Outcast nebula fills the viewport behind centered retail controls,
vector saber beams, additive flares and the original 3D emblem. Both
Outcast `Item_Model_Paint` implementations use zero initial yaw and
20 ms per degree. The MP pair also uses the one-unit viewport inset.
Reduced motion stops the models and skips the panel entrance. Switching
titles or modes and returning from credits now replay the active entrance.
Academy's projector and movie remain in the title-specific layout.

The LLVM 23.1.7 Release `jkx-stage` build passed seven interaction checks,
640 native availability cases and package verification. Hidden Vulkan
runs of `jkx_ui_home_cycle.py` visited all four homes in each UI0 language
and window size. Back interrupted Quit at 120 ms and restored initial
focus on all twelve visits. The 1690×752 French SP and 1290×752 German
MP captures show the Outcast backdrop reaching both edges. The Hungarian
Academy SP capture retains the framed movie. The `--disconnect` run
started in Academy SP, loaded Outcast Pit and returned to New Game on
the Outcast home. `jkx_ui_single_title.py` passed SP → MP → SP for each
isolated title with the other switch hidden and all bank hashes restored.
These runs used engine input commands. Physical devices, exact display
ratios and match disconnects remain part of integrated qualification.

### UI2 shared settings

Both titles and modes use the same Classic graphics draft, capability
checks and display confirmation. The native session owns Setup from
pause and returns input to the game pause menu before the next queued
command. The retained UI gate passed 2,750 session checks including
launcher overrides, renderer restrictions and the four setup routes.

The staged Vulkan run of `tools/tests/jkx_ui_settings_cycle.py` opened
graphics, advanced, driver, audio, gameplay and mods from all four homes.
It cancelled a choice, rejected Apply, discarded the draft and then
confirmed a fresh edit. The `--source pause` runs on Pit and Yavin1b
also verified pause input ownership after both exits. Outcast SP
`--source display` and `--source pause-display` exercised the native
confirmation and rollback with window widths 1280 → 1024 → 1280.
UI7 repeated this from all four homes and Academy's Yavin1b pause
menu. Hidden SDL windows validate size, display and mode without
requiring a desktop position. Requiring coordinates had rejected a
valid resize, then a gameplay draw during renderer shutdown crashed
in `R_FrameAlloc`. Screen updates now wait for a running renderer.
Visible windows retain placement checks. The old hidden test's failed
recovery record was archived alongside its dump.
Live MP pause, physical device changes and controller input remain
integrated checks for UI7.

### UI3 campaign screens

Outcast uses one animated emblem and full-width starfield across
difficulty and quit. Both titles frame their load browser, pause controls,
pointer, text and credit roll around the original 640×480 layout.
Loading backgrounds cover the viewport independently of the progress bar.
New Save keeps Raven's free-slot behavior. A separate overwrite action
requires a selected manual slot, defaults to No and rechecks file identity
after pending writes. Outcast Fire now requests the session checkpoint
instead of opening the Q4 restart screen. Academy's visible failure rows
and pointer input share the same bounds.

The staged LLVM 23.1.7 Release build passed the native combat policy and
retained UI gates, document regeneration, pack checks, interaction, band
and loading tick fixtures. The isolated 720p Vulkan runs of
`tools/tests/jkx_ui_campaign_cycle.py` covered both SP titles.

| Source | Observed result |
|---|---|
| `home` | Selected Jedi Master, cancelled the modifier dropdown and returned home. Academy rendered two distinct head choices, the purple blade and Back through character creation. |
| `pause` | Pit and Yavin1b opened save and load, cancelled Classic and session overwrite prompts, resumed, disconnected, selected the saved thumbnail and restored gameplay from the home browser. |
| `retry` | Fatal damage displayed both failure pages. Fire on Pit and keyboard checkpoint selection on Yavin1b each reloaded the current development map exactly once. |

UI7 should check physical pointer alignment, a full campaign credits roll,
and transitions at higher resolutions. Academy logged two Vulkan vertex
ring overflow warnings during menu entry, also present in UI2. Captured
previews were intact. Inspect the skipped draws during transition checks.
The retry runs exercised fresh level restarts under devmap. They do not
qualify restoring a mid-level checkpoint or confirming a destructive save.

### UI4 multiplayer hubs

Both Classic MP homes use widescreen backgrounds and centered controls.
Outcast Setup keeps the profile above its frame. Academy offers direct
team color and move stance selection. The browser and host pages use
dropdowns for modes and filters. Host and Quick Bots share a roster
picker, with separate modal focus. Extended rosters above 64 keep cycling.
Coming from a campaign, Advanced uses the displayed multiplayer mode
without changing the live single-player setting. Welcome keeps the native
join actions and substitutes Classic panels. Loading and connection art
cover the viewport. Back and Cancel use the existing session abort path.

Release qualification in the staged Vulkan runtime at 1280×720 used
isolated profiles and English menus.

- `tools/tests/jkx_ui_arena_cycle.py` captured eight Outcast and nine
  Academy states. Both passed browser refresh, favorites, lookup, Host,
  mode cancellation, Advanced, extended view, demo list and profile focus.
  Academy also opened Solo and changed a custom character part.
- `tools/tests/jkx_ui_arena_match.py` hosted Imperial Labs and Korriban
  Tombs on a local dedicated server. Both clients selected Join Game,
  loaded the title HUD, disconnected and cancelled an unanswered
  connection. Both returns focused Play. No stock menu fallback occurred.
- The retained gate passed 2,752 checks, including selection across
  server reorder and the SP to MP host draft. Popup placement passed
  29,324 checks, model scenes 51. Raven text, both Classic asset checks
  and package checks (73 JKX and 161 upstream members) passed.
- UI7 should exercise a live listen server started from Begin, password
  rejection and retry, transfer interruption, team Welcome and touch
  picker selection. The dedicated tests launched the server directly.

### UI5 in-game menus

- Both SP datapads use a centered 4:3 canvas. Pointer movement, scroll
  indicators and the Moves preview follow the same frame. The staged
  Vulkan Pit and Yavin1b run produced 33 captures at 1280×720.
- Refreshed the staged Academy selection declaration. The briefing check
  covered 21 briefings in 15 languages. The live selection fixture checked
  the authored T1 Sour destination, rejected a deliberately missing
  destination and confirmed travel to Yavin1b after Back and reselection.
  Weapon, Force and ammo restoration preceded the authored level changes.
  The tier check stopped at alignment before onward travel.
- On both FFA Raven and FFA2, run `jkx_ui_arena_match.py --panels`
  with the retail Q4 path. Join and vote panels opened. Cancelling a
  Force preset preserved the request. Confirmation changed the request
  immediately and the server acknowledged the new levels after respawn.
  Accepted team and Power Duel role indicators read local match state
  independently of hover and the followed player.
- On Siege Korriban two Vulkan clients joined opposite teams. With
  `siegeclass invalid_ui5` the server assigned side 1 class 1, index 33
  to slot 1 on life 3. The local cvar retained the invalid request.
  Class, objective and briefing captures showed the selected team and
  Escape released each panel. Spectators could inspect objectives but
  could not open a team briefing.
- UI6 should check status meters visible beside the Outcast datapad,
  the Academy Moves saber at the preview edge and HUD overlap behind
  Siege panels. UI7 still needs live Power Duel role changes, vote
  resolution and a Siege round result. The panel tests cover menu
  state and respawn, not full match progression.

### UI6 gameplay overlays

- Outcast datapad instruments now sit inside their frame. Academy Moves
  fits the model and saber below the title. Both campaigns suppress
  competing optics and messages on open datapads and failure screens.
  The Classic caption panel reserves space above Outcast updates and
  enlarged status dials. Turret sights retain the true projection center.
- Match panels use the local client's scoreboard lifetime. The viewed
  player supplies live meters. Death, free camera and follow have distinct
  presentation. Keep Academy radar alarms running behind scores and keep
  chat clear of enlarged dials. Close expired vote rows at their deadline.
- Staged Vulkan checks used isolated profiles and hidden windows requested
  at 1280×720. SDL changed some drawable sizes to 1290×752. The SP pixel
  checks use the measured 720-high canvas. Kejim Post passed objective
  and subtitle separation and expiry. Pit and Yavin1b produced 15 scale,
  inventory and Classic/Stock captures and 33 datapad and HUD captures.
  A further 26 Yavin1b captures verified the adjusted Moves viewport.
- Two clients per arena ran `jkx_mp_prediction.py --hud ffa --hud-only`
  with `--clients 2` and `--hud-arena` set to `jk2/ffa_raven` or
  `jk3/ffa2`. Health and Force matched local simulation on 65 Outcast
  samples and 67 Academy samples in the final Academy run. Both showed
  two score rows, scaled HUDs and Classic recovery after Stock. These
  checks do not qualify packed lighting. Academy's `--foundations jk3/ffa2`
  also verified HUD ownership through follow, restart, free camera and
  reconnect. The local slot stayed 1 and the viewed slot changed 0 → 1.
- The Release combat policy and vehicle fixtures passed. Native coverage
  includes expiry, death, respawn, intermission and style reset. All 23
  retained layout checks passed, including 4:3, 16:9 and ultrawide
  instrument transforms. Staged Classic assets passed 789 required keys
  in each of 15 languages after correcting the check for Outcast map
  caption encoding and CRLF in packaged strings.
- Carry live mounted optics, Siege results, multiplayer intermission and
  Outcast spectator changes into UI7. The checks above do not establish
  physical input support or complete retail visual equivalence.

### UI7 evidence and limits

The [screen inventory](../jkx-classic-screens.md) covers 94 routes or
states across 72 documents, including nine touch variants. The inventory
counts live observations, isolated fixtures and pending checks from the
individual rows. The Strogg wristcomm is the only separate host without
a confirmed Classic entry. Each row links to the responsible code.
Run `python tools/tests/jkx_classic_screens.py` to check the register.

Run `tools/tests/jkx_ui_advanced.py --q4 <retail-root>` for Settings →
Advanced. The native Game Options page opens on Auto Reload on desktop
and General on the touch layout. On all four homes Back now restores
Advanced, then the invoking Settings control. Previously the first Back
focused the adjacent Classic Game Options tab, which has a different action.

Repeat with `--languages` for JK2MP desktop and JK3SP touch at 720p
Vulkan. Advanced originally used the engine's twelve-language list.
JKX now uses the same fifteen choices as the four Classic setup panels.
The widget and `sys_lang` agreed on Chinese (14), cancellation (14),
Japanese (13) and Korean (12). Both reloads restored language focus.
The touch run opens General first. `jkx_ui_access.py` compares the
order, values and label keys across both layouts and all four variants.

Run the same fixture with `--sections chinese`, `--sections japanese`
and `--sections korean`. The 720p Vulkan matrix covers JK3MP desktop and
JK2SP touch layout. Check focus and captures for General, HUD, View
Weapon, Accessibility and VR. Enable Show Gun Model before focusing
weapon FOV. The Japanese captures exposed clipped captions for opaque
background and headset audio. Both fit after shortening. These checks
exercise the menus only. Headset and physical touch input remain separate.

UI7 checked all 155 remaining Advanced caption warnings. The language
audit uses each header's actual height, line height, whitespace mode
and font advances. It records 152 potential two-line fits separately
in `two_line_fits`. Desktop German Accessibility showed both lines of
the cinematic camera label. Japanese Files & Storage cut both screenshot
captions at the value column. Shorter destination and path labels now
fit. The Japanese `--sections` run verified modal focus and return on
desktop and touch layouts. The VR setup dialog was disabled with VR off.
Its vignette caption was shortened and measured only. Recheck with a
headset through Advanced → VR → Setup. No single-line width warnings
remain in the static audit. Dynamic labels and physical device input
still require their own checks.

Run `tools/tests/jkx_ui_loading.py --q4 <retail-root>` for the seven
720p Vulkan loading pairs. The four SP processes presented 59–61 startup
frames each. Retained traces showed geometry and draw calls for steps
4–6 (interface, game and menus). This covers startup with both title banks
installed. Repeat with neither bank available during installer qualification.

The engine captured each map at first presentation and full progress.
Between 480 and 543 columns brightened along the bar while the artwork
and text above it remained pixel-identical. Kejim Post showed its blue
opening line and Pit showed the arena. Hoth 2 displayed the full five-line
English briefing. Yavin1b has no entry in `jk3_presentation` and left the
briefing blank. Listen hosts showed Raven Software and Korriban FFA with
their rules, and Korriban Siege without the FFA rules. These captures
cover map loads. Remote download interruption is a separate check.

- The Windows Release stage passed the UI pack check for 73 JKX and 161
  upstream members. The retained gate passed 2,752 core checks plus
  loading, server card and prompt tests. The native retained fixture
  exercised input, motion, clipping and binding behavior.
  `jkx_ui_access.py` checked directional reachability and pointer targets
  on four homes, nine touch variants and 39 dropdown instances.
- Run `tools/tests/jkx_ui_home_cycle.py --q4 <retail-root> --matrix`
  with Python, then repeat with `--touch`. Both staged Vulkan cycles
  passed at 960×720 in Hungarian, 1280×720 in Japanese, 1680×720 in
  Korean and 3840×2160 in Chinese. Each cycle used pointer, focus and
  accept/back actions through JK2SP → JK3SP → JK3MP → JK2MP → JK2SP.
  The fixture checks focus recovery after interrupting Quit, active
  layout, actual swapchain and PNG dimensions. Previously the hidden
  4K surface shrank to 1904×1001 because SDL restored visible window
  placement. Hidden captures now retain their requested size. The
  Chinese 4K desktop captures showed all four homes with readable text.
- `jkx_ui_pad.py --q4 <retail-root>` passed on all four French homes at
  960×720 Vulkan with reduced motion. An SDL virtual controller opened
  and dismissed Quit, entered Settings, navigated the Quality popup,
  cancelled it and returned from Game Options to the invoking button.
  The hidden window ignored Back before and after the explicit test
  opt-in. Repeat on a physical pad with a focused window.
- `jkx_ui_languages.py` audited 2,283 keys and 18,761 label
  references in 15 languages. All IDs resolved locally, with no
  malformed entries or missing glyphs. Outcast gained 290 control
  strings per supplemental language, 248 from matching Academy English
  prompts and 42 separately translated. The Classic asset fixture
  checked 789 required keys per language without fallback.
  The audit now includes loading documents and six native startup phases.
  Chinese, Japanese and Korean each gained the final 448 local
  entries. Rebuild the three font subsets with `build_classic_fonts.py`.
  English fallback now fails the default audit. Choice separators and
  format argument order are checked across all audited documents.
  Include the engine's unbound-key label in the local language banks.
  The static report includes inactive routes and omits dynamic placeholder
  widths. The subsequent layout pass reduced the 392 single-line
  warnings to 155 in Advanced before reviewing line breaks. Keep
  movement bindings wide enough for the four-key Crouch sample. Use
  a separate column for combined weapon names. Check the Outcast
  Display and Advanced hit boxes with `jkx_ui_bands.py`.
- At 720p Vulkan, `jkx_ui_campaign_cycle.py --source browser` checked
  German Outcast and Ukrainian Academy (`--touch`) from Load Game
  through Back. The Italian Academy home run exercised character
  changes and the saber screen. These checks cover localized layouts,
  independently of the save/load tests. The settings cycle captured
  More Video, driver details and audio before the five Display tabs
  on Brazilian Portuguese Outcast MP and Italian Academy SP touch.
  The controls fixture exercised Polish and Spanish Outcast SP,
  Brazilian Portuguese Outcast MP and Spanish Academy MP touch.
- At 720p Vulkan, `jkx_ui_bindings.py --language japanese` exercised
  Outcast SP desktop and touch and Academy MP touch. The Outcast weapon
  group now fits both the baton/saber and bowcaster captions and displays
  the localized unbound label. `jkx_ui_settings_cycle.py --language`
  opened Graphics, Screen, Image, Effects and Experimental on Chinese
  Outcast MP desktop and Korean Academy SP touch. These runs verified
  focus and capture on each tab without applying device changes.
  At 720p Vulkan, Chinese JK2MP Setup showed the translated saber color,
  team default and Advanced button. The Advanced language check above
  covers the corrected selector. Width estimates precede fitting and wrapping. See the
  Spanish controls check below. French 4:3 captures now show the full
  Outcast saber color caption and Academy download caption. The selected
  footstep value still uses an ellipsis in its closed dropdown.
  The module package check also caught a loose-only cinematic dissolve
  material. Verify its inclusion with `python tools/tests/mod_module.py`.
- The FFA Raven two-client foundations run added Outcast follow, restart,
  free camera and reconnect evidence to Academy's FFA2 checks.

Run `tools/tests/jkx_ui_review.py --q4 <retail-root>` for dedicated match results.
Use `--mode ffa` or `--mode team` for one-minute intermissions on Imperial Labs and FFA2. Both players
joined from Welcome. The second player used `kill` to break the tie.
All four dedicated matches reached review with scores 0 and −1.
Both 720p Vulkan clients showed the results automatically without a
scoreboard request. The eight captures passed checks for the title,
two player rows and local highlight against the archived server results.
This covers an unequal score at time limit. Sudden death and rotation
need separate evidence.

- `--mode ctf` used CTF Bespin and CTF1. The developer server moved
  the runner to each flag. Native touches changed the enemy flag to
  carried, awarded the 1–0 capture and opened review on both clients.
- `--mode duel` used Duel Pit and Duel8. Both seated players had zero
  frags when Player1 conceded. Both clients showed Player0 as winner
  and retained the tied frag highlight. Check the narrow W/L column
  independently of player names. Academy reported 1/0 and 0/1.
  Outcast reported 1/- and 0/- because the score feed lacked losses.
  Recheck `row.losses` in the MP scoreboard owner if that feed changes.
  Outcast used warmup to seat both players. With warmup disabled on
  a cold server, both waited as spectators until review. Reproduce
  with `si_warmup 0` and inspect `FillLiveDuelMP` before changing the
  Outcast empty-arena decision. Academy admitted both during live play.

Run `python tools/tests/jkx_ui_arena_cycle.py --q4 <retail-root> --localized japanese`
and repeat for Chinese and Korean. Both the Classic and extended browser
and host lists opened and returned to their invoking controls on JK2MP
desktop and JK3MP touch layout at 720p Vulkan with reduced motion. The
Academy route also opens Quick Bots. Host slots 10–16 previously showed
the same truncated number. Both rosters now reserve space for two digits
and the period. Quick Bots allows three lines for help.

The arena audit requires 853 keys locally in all 15 languages, including
the native host, mode, browser, Play and connection banks. The document
keys alone missed English labels in the Chinese Outcast host. The
retained session fixture checks player-search plural endings, including
Outcast Spanish's explicit suffix and a literal percent in the query.
This does not cover every server-supplied string or map name.

Run `python tools/tests/jkx_ui_password.py --q4 <retail-root>` for
the two distinct password panels. On staged 720p Vulkan, JK2MP and
JK3MP opened Play → Join → Favorites, selected the loopback server and
submitted an incorrect password through the browser editor. The server
rejected it even with a valid default configured. The blocking dialog
focused `jk2-retry-field` or `jk3-retry-field`. Committing the correction
through the retained editor admitted the client and loaded FFA Raven or
FFA2 respectively. The fixture restores the isolated favorites file.
With `--cancel` both titles rejected the password, admitted no client
and returned focus to Play. Reopening Join succeeded in each title.
Physical typing and interrupted transfers remain open.

Run `python tools/tests/jkx_ui_demos.py --q4 <retail-root>` for Play →
Demos. Both clients recorded eight seconds, disconnected, selected
their own recording in the list and started playback through Play.
The fixture then paused, resumed and stopped playback by command.
The clock advanced from 1,386 to 2,119 ms on FFA Raven and from
1,384 to 2,117 ms on FFA2. Both restored gravity 790 and knockback
875 set after joining. In an earlier run the recording itself contained
gravity 800 when the host set 790 before joining. Check the initial
sync in `AsyncClient.cpp` separately from playback.

The disconnected browser previously rejected both map-scoped cvars.
Demo preflight recognizes their declarations. Playback and keyframe
restore require actual network authority after worldspawn before
applying the deferred values. `tools/tests/multiview_demo.py` checks
both paths structurally. Only POV playback was exercised live.

Run `python tools/tests/jkx_ui_equipment.py --q4 <retail-root>` for
in-match edits. On staged 720p Vulkan, Pause → Player selected the second
visible portrait on FFA Raven and FFA2. Kyle changed to Imperial Worker
and Alora 2 respectively. Client and server agreed on each body. After
Apply, death and respawn the model setting persisted and neither side
reverted the binding. Portrait clicks publish immediately.

On FFA2 the saber editor used Tab between controls and Down within each
hilt list. Cancel retained `single_5`. The client previewed and applied
`single_2` with `single_3`, then `dual_2`. The server applied green/red
then orange/red color preferences while retaining the original hilt.
Both sides bound the staff with blade masks 3/0 on the next spawn.
The dual pair was superseded before respawn. This check covers editor
commands and simulated pointer input, leaving physical devices open.

Run `python tools/tests/jkx_ui_status.py --q4 <retail-root>` for timed
icons and connection recovery. On FFA Raven and FFA2 the staged 720p
Vulkan clients showed Seeing at the title-specific position. Server and
client each recorded one ten-second activation costing 20 Force points.
The HUD mask changed from zero to bit 14 and back to zero. Captures
confirmed that the icon appeared and cleared.

The same clients dropped 136 of 136 and 150 of 150 incoming loopback
packets respectively during a 3.65-second interruption. Both showed
the warning, cleared it after delivery resumed and remained in play.
Loss history fell from 41 and 40 red columns to zero on the two graphs.
At unit HUD scale the Academy graph sits 25 virtual units higher to
clear the dial. The checks use the steady warning and graph because
the plug icon blinks. They do not measure its blink period.

Run `python tools/tests/jkx_ui_notices.py --q4 <retail-root>` for two
hidden 720p Vulkan clients on each arena. The listen host required both
players to ready up. On FFA Raven and FFA2 the remote tally moved from
0/2 to 1/2 and back on withdrawal. After both players readied up, the
remote client showed the mode and countdown. The notice cleared in
play. The host then triggered two public `target_print` entities within
one three-second display interval. The remote log recorded both in
order. The shorter line replaced the first without leftover characters,
then the center band returned to its pre-message appearance.

With 100 ms latency, 20 ms jitter and 5% configured loss, the remote
graphs showed 44 and 42 latency columns and 3 and 5 loss columns
respectively. Both loss histories cleared after delivery returned to
normal. These observations cover unit HUD scale and English labels.

Run `tools/tests/jkx_ui_listen.py` with `--q4 <retail-root>` and
`--home jk2mp`, then with `--home jk3mp --touch`. Both staged 720p
Vulkan clients hosted local DM through Play → Create → Begin on
loopback with the development loose assets and pure checks off.
The map was preselected. Outcast picked Desann on FFA Raven. Academy
selected Alora on FFA2 and changed that slot to Cultist in the nested
Quick Bots picker. Both restored picker focus, reported the local
player and selected bot playing with navigation ready and returned
to the right Play button on disconnect. Quick Bots is Academy-only.
These checks do not qualify public hosting or a physical touch device.

Run `tools/tests/jkx_ui_credits.py` with `--q4 <retail-root>` and again
with `--reduced`. Both 720p runs opened the credits by pointer on
the two Outcast emblems and the Academy MP projector. Back, click and
Accept dismissed them and restored initial focus. The Academy SP
projector did not open a dialog.

`tools/tests/jkx_campaign_credits.py` with the same retail root and
`--title jk2` or `--title jk3` triggered the closing credits on Pit
and Yavin1b through the campaign cvar. Both captures showed the
title-specific Project Leads card. The runs accelerated the game clock
after the first card. Outcast finished the 5.7-second closing movie
once before map shutdown. Academy returned directly. Each title
restored New Game focus on its own home. This checks the closing
sequence independently of the final mission scripts.

Run `tools/tests/jkx_ui_team.py --q4 <retail-root>` for Team DM on
FFA Raven and FFA2. Two 720p Vulkan clients in each title joined
opposite teams through Welcome. With debug counters hidden, the red
and blue rows showed the correct local names. The clients took turns
calling a warmup vote through pause. Both saw the rejection and then
the approval. The server reported `g_doWarmup` at 0, 0 and 1. Back from
Video restored pause input, then play, with both teams unchanged.
This leaves mid-match team changes and player-targeted ballots open.

Run `tools/tests/jkx_ui_power_duel.py --q4 <retail-root>` on Academy
Duel8. The waiting client opened Join with Double marked, selected
Single and reopened Join after the cooldown. The marker moved to
Single. The server accepted both the switch and the return to Double.
Three 720p Vulkan clients agreed on slot 1 against slots 0 and 2.
Their health meters matched the reported 150 against 100 each.
Power Duel suppresses the ordinary Duel opponent panel, so this run
does not qualify that panel or spectator portraits.

Run `tools/tests/jkx_ui_campaign_hud.py --q4 <retail-root>` for Pit and
Yavin1b. Both 720p Vulkan captures showed the binocular mask during
forward movement and a change from 40° to 20°. The goggles replaced
the mask and both devices drew their charge bars as the battery drained.
A battery pickup restored 1,000 units. A target grant supplied 50 power
cells. The charge bolt and disruptor icon cleared, and refilling an
empty disruptor removed the warning. These checks cover SP on foot.

On Yavin1b, rank-three Sight tracked the Reborn as the fixture moved
it and placed a solid rock in front of it. The trace fraction fell from
1 to 0.266. The projected health bar moved and remained visible until
release with debug bars disabled. First-person Rage reddened the view
and faded on expiry with the recovery deadline still active. The fixture
uses transient entities and leaves the staged map unchanged.

Run `tools/tests/jkx_ui_bindings.py --q4 <retail-root>` and repeat with
`--touch`. All four 720p Vulkan homes opened their retail initial group,
visited the native device panel and returned to the Devices control.
The reduced-motion runs loaded the touch override. Native
`testControlsKey` events for Escape and JOY7 canceled capture and
preserved F10 on Backpedal. As in Raven's `Item_Bind_HandleKey`,
submitting an occupied key reassigns it immediately. F10 moved to
Forward, survived reopening Controls and cleared with Delete. The
combined keyboard and pad lists now show JOY19 and JOY20 in full
on the Jump and Crouch rows. Longer lists use an ellipsis.

Repeat with `--spanish` to capture every binding group at 960×720.
The Outcast campaign wraps the Force and Quick Keys headings within
their original rows. Academy uses the left margin to keep the heading
and the multiplayer Force page number together. The check covers
navigation and the key sequence automatically. Inspect the group
captures for localization, including ellipses on long binding lists.

Run `tools/tests/jkx_ui_rewards.py --q4 <retail-root>` for the Academy
style reward. A temporary Yavin1b exit opened the mandatory choice.
At 1280×720 Vulkan, Current Style and New Style fit the panel after
measuring the retained typeface on its fitted canvas. Changing Fast to
Strong and confirming added only the Strong bit (132 to 140 in this
profile). The active style and hilt stayed unchanged. The reward closed
and Mission Complete opened. This checks the exit handoff independently
of reaching it through campaign progression.

Run `tools/tests/jkx_ui_walkers.py --q4 <retail-root>` for both SP titles.
Pit showed the Outcast walker meter and Yavin1b showed the Academy
walker panel. Each 720p Vulkan run recorded vehicle states 0 → 1 → 0
with mounted aim between boarding and voluntary release. The captures
showed the normal dials restored and the exit prompt gone after 3.2 s.
Both walkers were temporary spawns on unchanged maps.

Run `tools/tests/jkx_ui_popups.py --q4 <retail-root>` for 720p Vulkan
Team DM listen hosts on FFA Raven and FFA2. Both advanced the roster,
moved the simulated cursor from Name to Team, clicked Red to Blue and
canceled. Only the original red host remained. Academy opened Voice
Chat, entered Attack and released input on Escape. Outcast ignored the
Academy shortcut. The waiting line cleared the picker and returned on
cancel. The image check rejected both earlier captures. A countdown
starting while the picker remains open still needs a second player.

At 125% HUD scale, six local team messages left lines 2–5 in Outcast
with four rows configured and 1–5 in Academy. Both stacks cleared
after the 4.5 second lifetime. The test checks the colored body rows
against the play and expired frames. It does not check remote chat
delivery or physical pointer input.

Run `tools/tests/jkx_ui_siege_match.py --q4 <retail-root>` for three
720p Vulkan clients on Siege Korriban. The red attack timer advanced
from 0:15 to 0:20 alongside the match clock. Defense showed 0:21 in
green. The third player ran from the starting area and the teammate
arrow on the defender's radar moved 21 pixels vertically. The fixture
selects the observer from the actual team assignment.

The host spawned a temporary 5.5 second use trigger on the unchanged
map. The yellow bar narrowed from 68 to 27 pixels, then disappeared
with its icon on release. This covers contact, use and interruption.
Korriban does not have an authored timed console.

Two server activations revealed and completed the hidden final objective
directly. The objective mask was 32 and the first team won 1–0. The Jedi
read that they had stopped the resurrection and the Dark Jedi saw their
failure to defend the sarcophagus. Escape returned both to the same
three-player Match results table with 40 points for the activator.
This tests the result handoff. The preceding objectives, timed rematch,
reinforcement clock and fighter brackets remain outside this run.

Run `tools/tests/jkx_ui_impacts.py --q4 <retail-root>` for both campaigns.
The 720p Vulkan reticle turned green on temporary allies Jan on Pit and
Rosh on Yavin1b, then white after looking away. A lightning hit with
10 armor reduced health from 100 to 94. Below the reticle, the mean
positive red minus green channel difference rose from 3.35 to 39.78 on
Pit and 41.74 on Yavin1b. It fell to 6.46 and 5.20 within the half-second
fade and returned to 3.34 and 3.32 after clearing. MP name labels still
need a separate observation.

Run `tools/tests/jkx_mp_prediction.py --guard flash --x 0 --q4 <retail-root>`
on Pit MP. Two idle saber contacts 16 ms apart reached both Vulkan
clients. The clients requested block sounds at both points and submitted
seven and nine retained redraws respectively. Both showed decreasing
size at the latest contact within the 100 ms lifetime. This verifies
redraw submission without sampling the final pixels. The separate
`--guard mutual` run missed the damaging strike required for interception.
Keep that combat check open and repeat with synchronized attacks.

The following checks cover the remaining three HUD documents at 1280×720
on Vulkan. All 92 Classic routes now have at least one live observation.
That count does not cover every state within a document.

- `tools/tests/jkx_ui_ranks.py --q4 <retail-root>` held Scores on two
  FFA Raven clients and two FFA2 clients. At 0–0 both local rows were
  blue. After player two died and respawned at −1, first remained blue
  and second turned red. Both highlights cleared on release. The graph
  remained below the rows and moved back above Academy's taller dial.
- `tools/tests/jkx_ui_rocket.py --q4 <retail-root>` followed temporary
  actors on Pit and Yavin1b. Three wedges grew to eight and stayed at
  eight during a 17-unit rise. Each guided shot reported a 1,200 ms lock.
  The red sector cleared in both captures even though the last wedge
  count remained in player state.
- `tools/tests/jkx_fighter_mp.py --q4 <retail-root> --panel --loss-ms 0 --latency 0 --x 0`
  mounted an X-wing in the isolated contact fixture. Its pilot panel
  appeared after boarding, remained after landing and cleared on exit.
  Hull health replicated from 1,498 to 1,496. This impact did not visibly
  change a component. For the other states in `jk3mp/hud/DamageHud.inl`,
  target a second fighter, break aim for three seconds and check the fade.
  Damage individual hull regions and compare icon colors to the damage bits.

Run `tools/tests/jkx_ui_chairs.py --q4 <retail-root>` for stationary guns.
Both campaigns mounted their own converted turret chair by activation.
At 720p Vulkan, damage from 100 to 30 health reduced the sampled red
area from 2,688 to 798 pixels on Pit and 1,110 to 308 on Yavin1b.
Both returned to their on-foot readings after exit. Outcast 85f5846
accepts Backward or Use in `RunEmplacedWeapon` even though the original
prompt says Jump. OpenJK's Outcast import and Academy d71d53e also
accept Jump. The localized Outcast chair prompt now names backward
movement. The test follows that prompt and Academy's Jump prompt.

The earlier UI0–UI6 follow-ups remain limited to the evidence above and
in the inventory. Physical keyboard, pointer, gamepad and touchscreen
delivery still need device checks. Repeat the home and settings routes
with real devices, including a reduced-motion return from a popup.
The staged build disables HTTP downloads (`ID_ENABLE_CURL` in
`framework/BuildDefines.h`). The filesystem worker fails immediately,
so there is no active live transfer to interrupt. The retained UI gate
verified `CampaignTransfers.inl` stops only the active transfer, clears
the progress stage, ignores duplicate cancellation and keeps connection
abort separate. For both MP titles, repeat with an HTTP-enabled client,
a pure loopback server and a referenced test pack served slowly over
localhost. Press Escape during progress. Check for one cancellation,
no late progress redraw and a working reconnect.
Repeating `jkx_ui_campaign_cycle.py --home jk3sp --source home`
with the retail root in English and Italian showed both Vulkan vertex
rings growing to 32 MiB without the earlier UI3 skipped-draw warnings.
This audit does not certify
every screen in every language or establish complete retail equivalence.

## Enhanced Encounters campaign

**E0–E8 complete under JKX-R05.** Offer optional reinforcements on every JK2SP
and JK3SP map with eligible enemies. Keep the original campaign as the default.
Treat this as a replayability feature outside retail parity scoring. Leave
JK2MP and JK3MP exports, spawning, settings and network traffic unchanged.

Keep density independent of the four difficulty selections and their existing
campaign skill mapping. For an eligible four-person squad, Original, 2×, 3×
and 4× request totals of 4, 8, 12 and 16. Leave unsafe slots empty. Apply
variety and equipment changes only to reinforcements. Never replace, move
or upgrade an authored actor.

| Stage | Acceptance for both single-player titles |
|---|---|
| E0 | Inventory direct NPCs and triggered spawners across the staged maps. Classify eligible hostile roles from converted definitions. Exclude bosses, subbosses, story characters including Jan and Rosh even during hostility, allies, neutrals, cinematic actors, key holders, vehicles and riders. Reject ambiguous identities and progression-sensitive roles in both source and replacement pools. Report exclusions by reason. |
| E1 | In native `jkxQ3Convert`, identify the supporting BSP brush and face using actor collision properties. Check the full standing hull, foot support, slope, headroom and ledges. Reject hazards, moving floors, door sweeps and obstructed passages. Test thin floors and overlapping levels. |
| E2 | Group allies within an enemy wave by activation, proximity, floor and facing. Split distant groups sharing a trigger. Prefer staggered ranks, flanks or wedges on the same brush. Consider adjacent floors only with continuous walkable support. Reserve space across formations and tiers, preserving original positions, patrol routes and exits. Leave leadership and recruitment to existing squad AI. |
| E3 | Export editable indexed candidate positions and minimum density tags 2, 3 and 4 on the original actor or spawner. Keep retail skill exclusions intact. Reuse lower tiers at higher settings. Verify deterministic loose and packed exports, unchanged flood seeds and one map usable at every density without recompiling or rebaking between settings. |
| E4 | Activate slots only after a successful original spawn, including delayed waves and direct actors. Recheck hostility, skill, visibility restrictions, occupancy, reachability and entity headroom. Reserve capacity for authored waves and combat. Prevent recursive spawning and repeated awards on retries. Exclude unbounded sources. Never duplicate ICARUS identities, callbacks, counters, keys or objective targets. Verify encounter cleanup and progression. |
| E5 | Build weighted reinforcement pools from the effective PK3 roster by title, faction, environment, role, equipment and hull compatibility. Select at runtime with separate draws for type, weapon and armor. Bound specialist counts and explosive use. Apply capped `npc_shield` bonuses through existing damage handling. Verify actual armor depletion, legal attacks and drops. |
| E6 | Persist campaign settings, seed, activation identity, selected variants and consumed slots across saves, restarts and map transitions. Derive stable draws from the seed, map, source entity, wave and slot without consuming scripted randomness. Verify no rerolls or duplicate reinforcements after reload, reproducible explicit seeds and independent new campaigns. |
| E7 | Add localized Campaign modifiers to both JKX RmlUi new-game flows. Offer density Original/2×/3×/4×, enemy variety Original/Moderate/High, equipment Off/Moderate/Heavy and automatic or explicit seed. Default to Original, Original, Off and automatic. Explain that only extras vary and space limits actual numbers. Preserve ordinary difficulty selection. |
| E8 | Audit every SP map for eligible sources, requested, accepted and rejected slots by tier and reason. Qualify representative encounters, original-mode regressions, save/load, performance and MP isolation. Publish measured limits and unresolved cases separately from conversion coverage. |

### E0 source inventory

The read-only survey of 110 loose map files found the following combat
spawners. Each exclusion column counts the first applicable reason visible
in the staged output. These are candidate sources before floor checks.

| Title | Maps with combat spawners | Total | Cinematic or special collision flags | Key | Protected or unreviewed role | Objective | Script or alias | Candidates |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 25 | 1,067 | 36 | 32 | 297 | 61 | 446 | 195 |
| JK3SP | 30 | 1,322 | 96 | 6 | 760 | 8 | 252 | 200 |

Separate cinematic spawners numbered 54 and 249 respectively. The direct
actor path included five Outcast stormtroopers, three security officers
and four companion or cinematic actors. Academy used spawners. Keep incoming
wave names eligible. Preserve the identity of direct named actors.

The initial approved profiles cover ordinary stormtroopers, swamp and snow
troopers and Academy saboteurs. Keep other families protected pending role,
equipment and hull review in E5. Native export reports include raw BSP and
runner checks that older maps cannot express. Compare those counts at E3.
The Release RBSP fixture passed both titles' source, skill-independent
trigger, protected identity, callback, key, repeat and MP exclusion checks.
No reinforcement gameplay or live qualification yet.

### E1 placement queries

The shared native converter now has bounded BSP queries for support brush,
face, standing hull and swept clearance. They use Raven actor collision
contents independently of light occlusion. The caller supplies the actor
dimensions and source origin 24 units above the feet. A rejected site has
no brush. Invalid geometry or exhausted work fails the query.

Release client, dedicated server and native RBSP builds passed. Synthetic
fixtures covered a non-opaque floor, 0.125-unit floor, sloped footprint,
monster clip, low ceiling, water, translated hurt trigger, door and lift
travel, ledge, intervening gap and budget exhaustion. E2 must pass the
source entities for mover checks and prefer a shared face. E4 must still check live occupancy,
moving obstacles and navigation. No map exports or lighting changed.

### E2 formation planning

The native planner groups approved enemy infantry by activation, distance
from the first member (256 units), height, heading (45 degrees) and swept
clearance. Its reference member defines formation direction only. Existing AI
retains squad command. Try staggered ranks, flanks and wedges on the same
face before checking adjacent support. Continuous corner checks replaced the
sampled seam test and reject even a quarter-unit gap.

Reserve authored actors, starts, direct exit volumes, teleport destinations,
explicit navigation goals and linked patrol segments before the first tier.
Reserve each accepted position across all subsequent waves and tiers.
The Release RBSP fixture passed both SP profiles, mixed waves, separation,
authored reservations, density order, seam and MP reset checks. E3 connects
the planner to the map writer. E4 retains responsibility for live actors
and paths that only become known when scripts execute.

### E3 editable encounter slots

The native writer stores `reinforcement_count` and one-based
`reinforcement_N_origin` (feet) and `reinforcement_N_density` (minimum tier)
on the original actor or spawner. All tiers coexist in one export. The planner
also reserves the footprints of walkers, large creatures and mounts. E4 will
consume these positions after the authored spawn succeeds.

| SP map | Eligible sources | Rejected floors | Extra positions at 2× | At 3× | At 4× | Export check |
|---|---:|---:|---:|---:|---:|---|
| Kejim Post | 46 | 8 | 34 | 66 | 93 | Loose and packed map bytes identical |
| Yavin1b | 0 | 0 | 0 | 0 | 0 | Both outputs identical, 31 cinematic and five protected sources |
| Hoth 2 | 29 | 11 | 17 | 31 | 43 | Experimental loose export |

Release client, dedicated server and native RBSP fixtures passed. Repeated
fixture exports preserved original skill masks and origins. Compared with
the staged maps, the only additional record in the class, origin, skill and
flood comparison on Kejim Post and Yavin1b was a static at zero with
`noFlood 1`. Hoth 2 matched throughout. Clean Kejim packaging also verified
the fix for unquoted shader paths in the Heavy Repeater effect. These are
candidate counts before live checks. No playable maps or bakes were replaced.

### E4 live admission

On maps exported with E3, `jkx_enemyDensity` selects 1 through 4 and defaults
to 1. Direct actors check slots after native post-spawn initialization. One-shot
combat spawners check them after the successful original spawn, including
delayed attempts. The source consumes its slots before nested spawning.
Reinforcements receive the resolved hostile definition, title, placement and
group restriction. They receive no source identity, callbacks, keys or targets.

Each optional site needs a standing hull, live floor, safe approach and a
navigation route to the original. Apply SHY and SAFE restrictions per site.
Leave capacity for authored spawners and 128 transient entities. Use
`d_ai 2` for rejection reasons and wave counts.

The Release RBSP fixtures and `tools/tests/jkx_reinforcements.py` passed.
On Vulkan Pit, the 1× original remained alone. At 2× a direct Outcast
stormtrooper and a triggered Academy snowtrooper each gained one extra.
A second activation awarded none. The player blocked one position and a
ledge failed support. These were controlled placements in a mixed-title
scene. E8 records campaign waves, cleanup, progression, capacity exhaustion
and higher densities. E6 owns reload checks.

### E5 reinforcement variety and equipment

The runtime builds each pool from the title's available converted NPC
declarations. Require a compatible role, faction, collision envelope and
weapon. Preserve cold-weather models and keep swamp and saboteur variants
within their families. Only ordinary infantry can draw an officer or
commander. Existing squad AI retains its rank and leadership decisions.

Both modifiers default to zero. Initial tuning for playtesting follows.

| Setting | 1 | 2 |
|---|---|---|
| `jkx_enemyVariety` | Weight 16 for the original profile | Weight 4 for the original profile |
| `jkx_enemyEquipment` | 8% per rifle, 35% chance of 15 armor | 20% per rifle, 30% chance of 50 armor and 45% chance of 25 |

Each available peer has weight 4 and each specialist weight 1. Within
256 units of a living generated specialist, skip further promotions and
rifle upgrades. Added rifles use primary repeater or flechette fire.
No rocket launchers or explosives enter the upgrade pool. Shield grants
stop at 50 and never reduce existing armor. Type, weapon and armor rolls
use independent channels.

Release combat policy fixtures passed. In `tools/tests/jkx_encounter_gear.py`
on Vulkan Pit, both the Outcast stormtrooper and Academy snowtrooper lost
10 of 50 shield points to an E-11 hit. Each fired its assigned primary
attack and dropped the corresponding repeater or flechette pickup. The
3× Outcast wave produced one officer and one ordinary trooper in addition
to its original. E8 records observed equipment frequencies for one seed.

### E6 campaign persistence

Capture density, variety, equipment and the resolved seed once per new SP
campaign. Keep initial settings in the session for restarts before a save.
The world saves the active settings and passes them through persistent
player data for same-title travel. Console edits apply to the next start.
Automatic seeds use the system clock without drawing from gameplay RNG.
The map, source entity, slot and draw channel distinguish rolls. Eligible
sources activate once, so the source identifies the wave. Saved spawners
and actors retain consumption and resolved equipment in existing state.

Release Vulkan checks in Pit passed. `jkx_reinforcements.py` retained the
1× automatic seed on restart and picked a new one on a fresh 2× start.
`jkx_encounter_restore.py` saved between Outcast and Academy waves. The
E-11 trooper retained 25 shield points without duplication. The pending
snowtrooper received a repeater and 50 shield points on both branches.
After restoring and exiting to Pit2, the new world retained 2×, original
variety, heavy equipment and seed 10 despite changed defaults. The E5
gear check also passed with campaign settings fixed before launch.
E8 covers authored encounters in both campaigns.

### E7 campaign modifiers

Both Classic SP difficulty pages open the same JKX RmlUi panel. Three
dropdowns select density, variety and equipment. A whole-number field
accepts seeds from 0 (automatic) to 2147483647. Back saves the defaults
and returns focus to Campaign modifiers, preserving the selected rank.
E6 captures the defaults when a new game actually starts. All 15 JKX
language tables include the labels, limits and space advisory.

`tools/tests/jkx_encounter_menu.py` opened both Hungarian new-game flows
in the staged Vulkan client. Retained input selected Master, 2× density,
Moderate variety, Heavy equipment and seed 42. The fixture checked all
three popups, the four archived values, focus on return, skill 3 and
handicap 50. It captured the rank page, dropdown, edited panel and return
page at the final Vulkan drawable size. E8 owns in-map qualification.

### E8 encounter qualification

The [per-map export survey](../jkx-encounter-survey.md) covers all 60
retail SP maps and checks derived Pit2 separately. Run
`tools/tests/jkx_encounter_survey.py` with both retail base paths,
`--q4` and a fresh `--output` under `.tmp`. The native converter writes
isolated loose exports. The survey compares their actor identities,
origins, difficulty masks and flood fields with the staged baseline.
Only non-solid, non-flooding compiled-face models varied in this comparison.
No reinforcement fields appeared on 48 staged MP maps or in fresh
FFA Raven and FFA3 exports.

| Campaign | Maps with sites | Eligible sources | Rejected floor | Extra sites 2× / 3× / 4× |
|---|---:|---:|---:|---:|
| JK2SP | 13/26 | 195 | 39 | 137 / 260 / 362 |
| JK3SP | 11/34 | 200 | 41 | 152 / 290 / 408 |

Each eligible source requests one additional site per tier. Across
both titles, 315 sources passed floor checks. At successive tiers
26, 54 and 95 of those lacked space for that tier's new site.
The 770 cumulative sites at 4× are an upper bound across all maps.
Skill, activation, clearance and capacity further limit live counts.

Artus Detention exhausted the converter's remaining 6,464,455 reference
checks during compiled-face selection. Grouping brush sides by shader and
exact BSP plane lets a failed plane test skip all coplanar candidates.
Keep the original work limit, hull tests and tolerances. The Release
export now preserves all 2,321 entity records on the compared fields
and emits 16/32/45 cumulative sites. Re-exporting Kejim Post and Yavin1b
produced byte-identical maps, compiled-face models and scripts across
this optimization.

The Release Vulkan admission check in `tools/tests/jkx_reinforcements.py`
reserved the available entity budget with a pending finite wave. The
original Academy snowtrooper still spawned, the extra was rejected for
capacity and the same location accepted an extra after the reservation
was released. The 1× restart, occupancy, ledge and direct Outcast checks
also passed.

Use `d_encounterStats 1` during bounded SP samples to report live entities,
free and reserved slots, living NPCs and extras, occupied squad counts,
largest squad, current block flags and actors in movement recovery.
`npc_ms` sums timed NPC Think calls. Pair with `g_frametime 1` for the
instrumented game frame. A recovery sample alone cannot prove a lasting
navigation stall. The counters are off by default.

#### Authored wave samples

`tools/tests/jkx_encounter_campaign.py` used Release Vulkan at 1280×720,
medium skill, seed 42891, high variety and heavy equipment. At each
density the fixture activated up to eight existing combat spawners by
name and counted automatic waves too. Each column lists 1×/2×/3×/4×
in order unless marked otherwise. The game and NPC medians measure
instrumented simulation work in milliseconds over 144–145 frames per run.
They exclude rendering and loading. Background conversion overlapped
some samples, so use these numbers for sizing only.

| Scene | Living originals | Extras | Peak entities at 4× | Median game ms | Median NPC ms |
|---|---:|---|---:|---|---|
| Kejim Post | 14 | 0/7/14/22 | 2947 | 1.0/0.8/0.9/0.9 | 0.66/0.59/0.72/0.71 |
| Artus Detention | 14 | 0/8/16/23 | 2449 | 0.6/0.6/0.8/0.6 | 0.37/0.39/0.46/0.37 |
| Hoth 2 | 11 | 0/8/15/22 | 1516 | 0.7/1.0/1.0/1.5 | 0.29/0.54/0.60/0.91 |
| Yavin1b | 6 | 0/0/0/0 | 736 | 0.7/0.7/0.7/0.6 | 0.27/0.26/0.27/0.24 |
| Taspir1 | 11 | 0/10/20/30 | 1577 | 0.6/0.8/1.3/1.4 | 0.30/0.54/0.95/1.13 |

Original wave identity, order and living totals held at all four settings.
Jan and Rosh stayed unique. Both opening objectives remained active on
Post and Hoth's first objective succeeded. Two Post positions were
occupied at 4×. The 97 extras at 4× carried 78 E-11s, 12 repeaters and
7 flechettes. Armor counts were 23 unarmored, 41 with 25 and 33 with 50.
All 22 Hoth extras retained snowtrooper profiles. Pit retained one Tavion
at 4× and both titles' medium-excluded test spawners disappeared before
activation. E6 covers saving between waves.

The initial Post survey had an exit trigger without a destination. Its
pre-campaign baseline also lacked that link. With a verified Base export
installed, the native Outcast survey accepts `jk2-runners brush-world
jk2-next-base kejim_base`. The linked export added only the exit entity
and retained all 93 sites. Repeating 1× and 4× with `--travel` reproduced
the same living totals, with one more entity. The authored trigger loaded
Base, returned control to Kyle and retired all eight sampled Post actors
and their 22 extras. Base retained 4×, high variety, heavy equipment
and seed 42891 after the fixture reset the menu defaults.

The live sample used matching infantry navigation. Older auxiliary
navigation files on Post and Hoth 2 were stale. No large-hull or vehicle
navigation claims follow from these infantry checks. Existing loose maps
need a new native export to gain formation fields. Only Post, Artus
Detention, Hoth 2 and Taspir1 were refreshed for the live wave checks.

No sample recorded blocked or recovering actors. Artus showed one squad
of up to four at 2× and 3×. Other scenes reported no active squads in
the sample window. These short probes establish admission and resource
use. Full mission playthroughs, sustained pursuit, squad tactics and
balance across seeds remain playtesting work. Keep coordinates in fixtures.

## ICARUS campaign

| Stage | Acceptance |
|---|---|
| I0 | Baseline recorded. Audit all winning PK3 programs separately from the map survey. |
| I1 | Implement missing operands and runtime actions. Recheck all 84 first failures on 16 Academy maps and follow newly exposed failures. |
| I2 | Build reusable programs from the title's effective PK3 inventory. Bind only scene-dependent references, actor roles and resources during BSP export. Check loose and packed consumers. |
| I3 | Discover callbacks for both titles. Account for 25 missing script references and nine missing audio samples against the actual retail paths and playback rules. Keep genuine absences visible. |
| I4 | Load every scripted retail map in the staged runtime. Record script compilation, entry into gameplay and observed behavior separately. |
| I5 | Reconcile the affected sourcemap decisions, report retained dependencies and publish qualification evidence. |

The initial archive audit read 1,356 Outcast programs (33,776 instructions)
and 1,011 Academy programs (25,987 instructions) without malformed inputs.
Standalone translation succeeded for 1,215 and 954 respectively. These counts
include programs outside the surveyed scenes. The original 102-map export
produced only two Outcast and 36 Academy script sidecars, including two Siege
maps. Derive the load list again after callback discovery.

The expanded load set covers 61 retail BSPs. Outcast contributes 25 SP
maps with script roots, excluding Pit. Academy contributes all 34 SP maps
plus Siege Desert and Siege Hoth. Siege Korriban has no script root.
Use `tools/tests/jkx_script_bindings.py` with the original export logs,
fresh compile logs and staged sidecars to trace each failed entity back
to its emitted entry. The entry establishes linkage only. Use
`tools/tests/jkx_script_load.py --resume` to check active map entry and
record later mission behavior separately.

The native converter compiles the winning title inventory once per
requested entry contract. Each scene links the appropriate role, named
receivers, motion, audio and cinematic skips into its own map script.
Late behavior assignments can name scripts that no BSP references.
`jkxQ3Convert --title jk2 icarus-library "<retail base directory>"`
or its `jk3` equivalent emits Q4 source under
`scripts/<title>/` and generated sound declarations under `sound/`. Run loose export in a clean
writable profile. Installer exports use the title asset bank.

I1–I3 reached the [linked export review](../jkx-mission-source-inventory.md#pk3-campaign-and-scene-linkage).
All 61 scripted BSPs sealed in the `ilink` survey without lighting bakes.
The I5 focused source review validated 14,007 targets in 3,346 mappings
at revision 820. Keep the I4 load results separate from mission completion.

I4 and I5 qualification through `d85f095fa4` used the loose development
install and an isolated profile. All 61 maps entered play on Windows
Vulkan (25 JK2SP, 34 JK3SP, two JK3MP). The initial pass reached 58.
The linked script globals exceeded the previous 589,824-byte pool in
Cairn Bay (605,368 bytes) and T2 Wedge (597,948 bytes). Yavin Trial
required a valid empty conditional branch. With the 786,432-byte pool
and corrected parser, those three passed first and the other 58 passed
on the same build. The staged and linked JKX modules matched SHA-256
`2C4FFFC615A7C0815E6E6D79C85DDCEAFF125FEC5CBD5087939C1F3D77A41EA6`.
Native material, BSP and Raven text fixtures and 15 archive checks passed.
This covers script compilation and post-load execution. No new lighting
bakes or navigation builds were part of the survey.

Map scripts and late assignments both execute through Q4's idProgram.
The [native program library](../jkx-mission-source-inventory.md#pk3-native-program-library)
covers all 2,367 winning ICARUS sources. The converter links related
tasks into the owning program and puts scene bindings in one map script.
Late assignments load Q4 source directly. Rebuild the title asset bank
when upgrading from raw IBI exports. Keep the executable and game module
together. The [scripted brush check](../jkx-mission-source-inventory.md#scripted-breakable-movers)
verified all 14 Yavin Final callbacks, three linked static movers,
the ending iris and Academy mid-move restore. Keep retail input and
objective diagnostics separate from this controlled replay.

## Retail map export campaign

E0–E5 completed on Windows with the [integrated export results](../jkx-map-survey.md#integrated-loose-export).
All 102 retail BSPs exported and sealed with fresh input receipts. Keep the
98 experimental maps gated. Script execution, missing retail dependencies,
lighting, navigation and gameplay still require independent qualification.

Use the [survey and comparison procedure](../jkx-map-survey.md#compare-an-installed-retail-export)
for all 45 Outcast and 57 Academy retail BSPs. Keep the historical seal survey
separate from the current exporter qualification. The first refresh reproduced
99 strict exports. Keep the last known good copy of each failure.

| Stage | Owner and acceptance |
|---|---|
| E0 | Survey tooling. Preserve the installed baseline, isolate concurrent output, and require a new source, flood, proc and collision result for each passing map. |
| E1 | Native score and ICARUS import. Resolve Bespin Streets, T1 Fatal and T3 Hevil without suppressing callbacks, skipping failures or compiling a stale source. |
| E2 | dmap. Compare Yavin1b shield space and terrain, both titles' Yavin maps, T1 Danger, T1 Surprise and T2 Rogue. Regression check Kejim Base, T2 Dpred, CTF2 and T1 Sour. |
| E3 | Asset ownership. Compare ordinary material inputs to the winning title or shared PK3 paths. Keep generated derivatives local. Check loose against setup behavior, including Pit and both Academy Yavin maps. |
| E4 | Dependency review. Classify source omissions, unresolved references, duplicate declarations and unsupported script bindings from successful runs. Fix confirmed converter defects in related groups. |
| E5 | Integrated survey. Require 102 fresh, sealed native exports, review changes against the old and refreshed baselines, and stage validated loose outputs with recoverable backups. Report outstanding runtime, lighting and navigation work separately. |

Use separate investigation agents for compiler geometry, Outcast and Academy
conversion. One coordinator builds, stages and collects the receipts. Test
affected maps during iteration and run the entire catalog at the final gate.
Keep unrelated editor changes, saves, bakes and navigation intact. Do not
judge improvement from area counts alone. Compare surface coverage, portal
connectivity and occupied positions where both trees exist.

## Upstream integration — 2026-12-26

Merged the exact openQ4 `v0.16.0` tag (`a7de59782`) into JKX from `07aa077c8`.
Kept JKX archive change tracking, arena vote translation and light sweep
diagnostics alongside upstream server overrides, map validation and submitted
view tracking. The native animation fixture now samples the JKX library path
and checks that an authored one-shot holds its last frame.

Windows LLVM 23.1.7 Release and native test targets built. Animation, adaptive
shadows, Vulkan shadow compatibility, input lifecycle, map database, MP userinfo
mirror, dedicated idle and RCON checks passed. SHA-256 matched the staged
client, dedicated server, both renderers, JKX game DLL and six packages to the
build. The isolated muted 720p Vulkan Kejim Post run (`merge016-1798284989`)
reached (1692, -1692, -3.8) with shadow maps enabled and 40 view lights,
then shut down cleanly. Live multiplayer was outside this smoke check.

## Upstream integration — 2026-12-16

Advanced `upstream/openq4` from `9453fe45b` to `846507f84` and merged into JKX from `0fc0987e4`. The combined renderer API is 43 and game API is 69. Keep the staged modules together. The Windows clang-cl Release build, BSP and archive material fixtures, desktop and Android console input fixtures and module contract checks passed. The staged client, dedicated server, OpenGL renderer, JKX game DLL and package matched the build by SHA-256.

The isolated Kejim Post smoke reached gameplay at (1692, -1692, -3.8) with 49 view lights and shut down cleanly. The optional `jkxStatus` command was unavailable. Shadow mapping remained off, so this run leaves the Yavin shadow crash unqualified.

Prioritize the [converter and PK4 campaign](#converter-and-pk4-campaign) for release preparation. Retain the [common-first campaigns](#common-first-campaigns) for gameplay. The initial coverage work and original Academy sequence preserve earlier checkpoints and evidence.

## Phase 1 — Establish coverage

The initial coverage pass began with JK2MP bots on FFA Raven. Trace spawn, waypoint selection, navigation, pickups, opponent selection, combat and respawn through a live match. Record which decisions come from bot AI and which run through the same command path as human players. Continue with match rules, team objectives and multiplayer loadouts. Carry gaps into the inventory even when they require Academy content to exercise.

The [Imperial Labs qualification](../jkx-mp-sourcemap.md#imperial-labs-ffa-trials-2026-12-13) records six FFA runs. Outstanding work includes recovery after repeated item goals, sustained equipment use, reaction and aim differences, and remote presentation.

In parallel with this sequence, establish the dashboard baseline. Use the [four-reference inventory](../jkx-sourcemap.md#subsystems), its fourteen subsystem crosswalks, the [JK2MP semantic review](../../../tools/jkx/jk2mp_crosswalk.txt) and the [SP](../jkx-sp-sourcemap.md) and [MP](../jkx-mp-sourcemap.md) evidence. Include vehicles, customization and loadouts explicitly even where no dedicated report exists. Give each responsibility one primary owner and link secondary consumers.

## Dashboard implementation plan

The [generated dashboard](../jkx-sourcemap.md) now covers the fourteen source areas. The first [register](../../../tools/jkx/sourcemap-db/) pass spans all fourteen, including Academy objectives, dials and datapad pages. The audit preserves numbered Outcast SP row IDs and MP semantic links separately from scored outcomes. Review adjacent or partial mappings before assigning credit. Registration of the remaining responsibilities and approval of the four denominators are still open.

Run the [reproduction commands](../jkx-sourcemap.md#reproduction) after updating a crosswalk. Run `python tools/tests/jkx_sourcemap_dashboard.py` for the scoring checks. The local `--audit` export lists assignments, including unmapped functions. Treat file-level subsystem labels as review suggestions. A Force decision in a saber file can have a different primary owner.

The second register pass covers 81 responsibilities, including MP holdables, saber specials, infantry and Jedi decisions, cinematic scheduling and the Yavin tree sequence. Use `outcomeEvidence` to link a later result to just the affected outcome. For example, the later Speed test establishes walking speed after natural expiry while the earlier test still supplies activation and cancellation evidence. Neither establishes sustained running acceleration.

The third pass brings the register to 210 responsibilities. It expands squad and droid behavior, mission tasks, movement, saber contact and flight, and distinguishes the [ordinary leap](../../../tools/jkx/sourcemap-db/) from Academy's hilt and style choices. The MP detpack entry now includes the later zero-ammo selection test. Historical runs remain dated evidence. Review the unresolved Academy candidates and remaining unassigned definitions before approving scope.

The fourth pass reaches 330 responsibilities. The [Outcast crosswalk coverage table](../jkx-sourcemap.md#outcast-crosswalk-coverage) tracks assignments for each numbered SP report and the MP semantic crosswalk. All 497 distinct paired SP definitions and 175 mapped MP definitions have assignments. The network, match rules and bot reports also supply unnumbered findings on replay, respawn, scoring and route choices. Use the audit export to review unassigned definitions outside the structured pairings. Keep Academy name matches unresolved until their callers and decisions have been compared.

### Responsibility discovery

The first four-variant discovery pass expands 420 entries to 426. Starting shields, Howler pursuit, Howler leaps, blast exposure and falloff, jump pads and teleporters add previously unscored decisions. The new denominator reflects scope discovery. No gameplay changed during this pass.

Refresh the [source index and discovery queue](../jkx-sourcemap.md#reproduction). Start with `.tmp/sourcemap/native.md`. The JSON queue ranks Q4 definition leads first, then mixed definitions, Q4 callers and mixed callers, with proposals and multi-variant groups first inside each rank. Check each `nativeLeads` source and basis against the inherited SDK and the active JKX consumer. A parent can own several outcomes with different owners. The queue never transfers ownership from a peer, caller or Academy forecast.

Look up each member in `definitions` in `.tmp/sourcemap/discovery.json` for its source file, line, variant, subsystem, existing assignments, crosswalk pairings and candidate callers. Grouping by file stem and name can miss renamed or split counterparts. Lexical callers omit ambiguous names and indirect dispatch. Continue through the full queue for native replacements without indexed leads.

For each new entry, give the parent a stable ID and every variant the same outcome keys. Record retail definitions as `relative/path:symbol` and the implementation as `src/path:Class::Method`. Append a one-based overload ordinal such as `@2` for ambiguous definitions. List explicitly reviewed symbols in `reviewed`. A candidate link alone earns no review credit. Use `recorded` for historical gameplay, `passed` for a verified baseline, and `failed` or `stale` when evidence no longer holds.

Each active definition has one discovery disposition. A reviewed assignment is mapped even when its gameplay is missing. Import reviewed JK2MP native replacements from the crosswalk when no assignment exists. Other functions default to unresolved. For an unassigned definition use `discovery[variant]["relative/path:symbol"]` in the register. Each rule requires `disposition`, a nonempty `reason` and a report `evidence` link with a heading.

| Disposition | Additional field | Review action |
|---|---|---|
| supporting | `parent` | Identify the applicable responsibility that consumes this helper. |
| native | `owner` | Resolve a concrete Q4 symbol and document why the engine owns this decision. |
| excluded | None | Explain why this definition lies outside the variant's intended scope. |
| new | `proposal` | Suggest a subsystem-qualified ID. Replace the rule with a scored assignment after review. |

Use `unresolved` with a reason and evidence link when inspection finds a concrete remaining dependency. Keep the entry pending even if later caller reviews remove its original lead. Discovery credit accounts for definitions only. A helper, exclusion or native disposition adds no outcome weight. Keep independently observable native decisions in the responsibility register. An unreviewed assignment or new proposal blocks scope approval. Historical evidence and forecasts cannot establish current verification.

Use `retailDiscovery` for definitions sharing one source finding. Each group uses the fields above and an explicit `definitions` list of `variant/relative/path:symbol` anchors. Include overload suffixes where needed. A definition can appear in only one discovery rule across both formats. For an assigned but unreviewed source, use `mapped` with its existing `parent` to confirm only its source role, or `unresolved` for a pending dependency. Split out a definition before changing its disposition or promoting it to a reviewed mapping. Inspect the lexical caller leads and Git history alongside the source and verify JKX consumers with clangd. Keep ABI-only wrappers separate from the gameplay callers and keep deferred gameplay in scope.

The native-first review starting at `098d4eeac` covered 611 groups and 1,236 definitions. It found 152 standalone native replacements, 588 supporting definitions, 79 exclusions and 10 previously assigned definitions with review evidence. Another 368 definitions pointed to 142 proposals, including the two previously flagged campaign score definitions. The remaining 39 required specific follow-up. The [dashboard](../jkx-sourcemap.md#pending-source-review) reports the current queue across all discovery passes. A fresh lead can appear when a new owner or caller is indexed.

### Proposal consolidation

The retail-first pass starting at `4a1d6df42` reviewed 750 IDs and 6,498 original definitions. It retained 737 independent decisions and joined 13 to other responsibilities. The register grew from 646 to 1,383. The [dashboard totals](../jkx-sourcemap.md#consolidated-proposals) also include the earlier 142 native-first proposals.

Of the original anchors, 6,496 remain in the consolidation index. Thirteen changed groups after caller review. These cover the [E-Web callbacks](../jkx-world-source-inventory.md#retail-assignment-corrections), [server browser timestamp](../jkx-systems-source-inventory.md#retail-assignment-corrections), [arena tier labels](../jkx-systems-source-inventory.md#menu-compilation-and-tier-scope) and [Wampa behavior](../jkx-npc-source-inventory.md#server-wampa-and-walker-scope). Two definitions remain in discovery as exclusions. The Academy UI thumbnail requires JK2_MODE and the server walker effect is disabled. Secondary source links, including [scripted occupancy](../jkx-world-source-inventory.md#scope-world-script-occupancy), can identify additional consumers without duplicating an original anchor.

Across the 737 independent decisions, 1,685 variant assignments have source anchors, 718 have reasoned exclusions and 545 still need a source or a justified exclusion. These counts describe the scope review at consolidation. An active caller, implementation match and runtime result each need their own evidence. The earlier 646 records retain their verification and reconciliation state.

#### Retail-first implementation review, 2026-12-18

The following source findings cover the 737 additions at `3f31f11e2` only. The [live dashboard](../jkx-sourcemap.md#implementation-of-consolidated-proposals) also includes the earlier native-first proposals. Each sourced outcome has a finding in its subsystem inventory. No runtime results were added.

| Variant | Sourced | Implemented | Partial | Missing | Blocked | Open |
|---|---:|---:|---:|---:|---:|---:|
| JK2SP | 371 | 13 | 209 | 117 | 22 | 10 |
| JK2MP | 237 | 4 | 111 | 61 | 61 | 0 |
| JK3SP | 540 | 13 | 265 | 196 | 56 | 10 |
| JK3MP | 537 | 6 | 150 | 221 | 149 | 11 |
| Total | 1,685 | 36 | 735 | 595 | 288 | 31 |

Of the 771 implemented or partial outcomes, JKX owns 436 decisions, Q4 owns 274 and both contribute to 61. The review traced actual consumers, including the [navigation marker hull checks](../jkx-world-source-inventory.md#implementation-world-nav-markers) and [Kejim music targets](../jkx-world-source-inventory.md#implementation-world-target-music). An available SDK callback cannot complete a path if the map converter never creates its receiver.

The pass added 466 block mappings covering 296 distinct target symbols. Behavior reviews record 714 partial matches and 595 gaps. Another 21 partial outcomes retain pending behavior reviews because clangd returned no block for 12 inline owners or timed out on `PrepareCampaignRunners`. The 36 implementation findings also await independent behavior review. Existing block evidence was reused for unchanged sources. New targets used LLVM 23.1.7 resolverator descriptors. Structure, call tree and gameplay verification remain independent.

The 31 open outcomes concern NPC source scope. For example, [ally defense](../jkx-npc-source-inventory.md#implementation-npc-defend-ally) groups a disabled greeting with a live self-defense decision. Resolve the caller or split the scope before counting these as gameplay omissions. Blocked findings include unavailable server NPC dispatch, unported vehicle dependencies and inactive retail paths.

#### Retail-first variant scope review, 2026-12-18

The [dashboard](../jkx-sourcemap.md#responsibility-discovery) now accounts for all 2,948 variant assignments in the 737 retail-first responsibilities. Compared with `bee732eac`, 176 pending assignments gained source anchors and 369 gained exclusion reasons. Each subsystem inventory records the decision under the corresponding scope heading.

| Variant | Pending at baseline | Newly sourced | Newly excluded | Total sourced | Total excluded |
|---|---:|---:|---:|---:|---:|
| JK2SP | 164 | 69 | 95 | 440 | 297 |
| JK2MP | 178 | 38 | 140 | 275 | 462 |
| JK3SP | 86 | 33 | 53 | 573 | 164 |
| JK3MP | 117 | 36 | 81 | 573 | 164 |
| Total | 545 | 176 | 369 | 1,861 | 1,087 |

Of the 69 new JK2SP assignments, 29 trace into OpenJK's shared `code/ui` build. The index admits explicitly traced functions under the Outcast build configuration. This preserves the physical Academy-tree path without assuming that every Academy UI decision exists in Outcast.

The 176 newly sourced outcomes remain open for implementation comparison. Structure, call tree and behavior retain their independent review states. No gameplay verification was added. The earlier 646 responsibilities are unchanged and still contain 34 pending scope assignments.

#### Remaining scope and implementation review, 2026-12-18

Against `2909bd671`, the last 34 pending variant assignments yielded 12 source matches and 22 exclusions. The [dashboard](../jkx-sourcemap.md#consolidated-proposals) has no outstanding scope assignments. The new 12 remain open for implementation comparison. They include [static fighter bounds](../jkx-vehicle-source-inventory.md#scope-vehicle-oriented-hull) and [shared campaign score transitions](../jkx-mission-source-inventory.md#reverse-mission-score-exit). The discovery index records explicit source roles for 67 UI definitions in the Outcast build and three music decisions in each SP title. These are source links only.

The separate 176-outcome batch from the preceding review now has the following source findings.

| Variant | Outcomes | Implemented | Partial | Missing | Blocked |
|---|---:|---:|---:|---:|---:|
| JK2SP | 69 | 5 | 27 | 8 | 29 |
| JK2MP | 38 | 3 | 19 | 6 | 10 |
| JK3SP | 33 | 2 | 16 | 9 | 6 |
| JK3MP | 36 | 0 | 10 | 7 | 19 |
| Total | 176 | 10 | 72 | 30 | 64 |

JKX owns 57 of the implemented or partial decisions, native Q4 owns 23 and two are mixed. Examples include [upper diagonal parry counters](../jkx-saber-source-inventory.md#implementation-saber-parry-counter), [wall kick contact](../jkx-saber-source-inventory.md#implementation-saber-kick-contact) and [lightning pose selection](../jkx-force-source-inventory.md#implementation-force-lightning-pose). The 64 blockers include engine menu controls outside the game index, unconfirmed MP effect bindings and unavailable server NPC dispatch. A blocked outcome does not establish a missing feature.

The pass added 60 mappings. LLVM 23.1.7 resolverator traced the [walker attack call](../jkx-npc-source-inventory.md#implementation-npc-walker-pursuit) to `Walker.inl` but returned no block for `ATSTAttack`. Both walker behavior reviews therefore remain pending alongside 10 implementation findings and 64 dependencies. The other 100 behavior reviews record 70 partial matches and 30 omissions. Structure, call tree and runtime evidence remain independent. No gameplay or runtime verification changed.

#### Final twelve source assignments, 2026-12-18

The implementation review against `bfbc90e79` covers the 12 source matches from the last 34 scope assignments. The earlier 176 outcomes remain unchanged. The [dashboard](../jkx-sourcemap.md#registered-progress-by-subsystem) records nine partial decisions and three blocked by dependencies. None earned implementation or runtime verification credit.

| Variant | Partial | Blocked |
|---|---|---|
| JK2SP | [Route reopening](../jkx-npc-source-inventory.md#scope-npc-route-clearance), [missile reflection](../jkx-saber-source-inventory.md#scope-saber-missile-deflection), [cue timing](../jkx-mission-source-inventory.md#reverse-mission-score-exit), [crossfade](../jkx-mission-source-inventory.md#reverse-mission-score-crossfade) | None |
| JK2MP | [Humanoid rig selection](../jkx-player-source-inventory.md#scope-player-humanoid-binding) | None |
| JK3SP | Missile reflection, cue timing and crossfade | [Fighter landing hull](../jkx-vehicle-source-inventory.md#scope-vehicle-oriented-hull) needs fighter conversion |
| JK3MP | Humanoid rig selection | No traced [NPC route producer](../jkx-npc-source-inventory.md#scope-npc-route-clearance) or active [jetpack movement state](../jkx-player-source-inventory.md#scope-player-jetpack-pose) |

Q4 owns Outcast route reopening. JKX owns the eight remaining partial decisions. Seven new mappings cover shared and variant-specific code. Eight assignments have structure, call tree and behavior evidence. For Academy MP, clangd resolves the model setup call to `Character.inl` but does not expose the validation body as a trackable block. The mapping covers dispatch only. The three axes remain pending for this outcome and the three blocked assignments.

#### Open outcome review, 2026-12-18

The [register](../jkx-sourcemap.md#registered-outcome-weight) at `d4b7b7584` had 606 open outcomes across 263 responsibilities in 15 subsystems. Each outcome now has a source finding. The table counts only this cohort, with one vote per variant and outcome. It excludes previous classifications and has no milestone weighting.

| Variant | Reviewed | Implemented | Partial | Missing | Blocked |
|---|---:|---:|---:|---:|---:|
| JK2SP | 144 | 13 | 78 | 31 | 22 |
| JK2MP | 95 | 3 | 54 | 22 | 16 |
| JK3SP | 190 | 13 | 100 | 43 | 34 |
| JK3MP | 177 | 2 | 60 | 50 | 65 |
| Total | 606 | 31 | 292 | 146 | 137 |

The source comparison used the variant references, JKX history and active callers. For example, [turret destruction](../jkx-world-source-inventory.md#review-world-turret-splash) excludes the attacker on Kejim and the device for the Outcast MP portable sentry. The [weapon toss](../jkx-world-source-inventory.md#review-world-weapon-toss) shares code but Academy lacks the slot declarations needed to create the pickup. Blockers include missing imported entities, unavailable modes and retail paths whose applicability still needs proof.

The [block inventory](../jkx-sourcemap.md#semantic-blocks) adds 175 explicit mappings. Prior descriptors were reused with an unchanged source tree. Fresh clangd queries did not yield trackable bodies for 15 inline owners across 17 variant entries, including five implementation matches. The inline review below resolves these bindings. The [behavior review](../jkx-sourcemap.md#source-reconciliation) adds 25 matched, 248 partial and 138 missing findings. The Academy signal latch already had a behavior review. Structure, call tree, multi-outcome dependencies and runtime evidence retain their independent review requirements.

Across the register, 839 outcomes are implemented, 1,593 partial, 1,068 missing and 494 blocked. All 3,388 previously classified outcomes retain their status. No gameplay or runtime evidence changed. Scope approval and the 60% gates remain pending.

#### Inline owner reconciliation, 2026-12-18

Resolverator `18dd5cc` resolved all 15 formerly unavailable definitions from the 606-outcome review. The [dashboard](../jkx-sourcemap.md#semantic-blocks) adds 17 mappings with 34 target references across 27 distinct functions, including supporting callers and split implementations. The [workflow](../clangd-workflow.md#implementation-fragments) explains how to reproduce the check.

| Variant | Matched | Partial | Missing | Blocked | Excluded | Newly bound |
|---|---:|---:|---:|---:|---:|---:|
| JK2SP | 0 | 1 | 0 | 0 | 16 | 0 |
| JK2MP | 0 | 0 | 1 | 0 | 16 | 0 |
| JK3SP | 5 | 11 | 0 | 0 | 1 | 16 |
| JK3MP | 0 | 1 | 1 | 8 | 7 | 1 |

Each row covers the same 17 responsibilities. The new reviews close structure, call tree and behavior for the 17 Academy bindings. Prior outcomes and runtime evidence stay unchanged. Outcast retains its mouse motor loop and missing forced-model callback. Academy MP model refresh reaches its own player definition. Its bot commands do not enter SP trooper flight or Jedi special phases. Compare [model refresh](../jkx-presentation-source-inventory.md#review-presentation-cvar-reactions), [flight](../jkx-npc-source-inventory.md#review-npc-jet-cycle), [ram selection](../jkx-vehicle-source-inventory.md#review-vehicle-strafe-ram), [attack motion](../jkx-saber-source-inventory.md#review-saber-attack-motion) and [special phases](../jkx-jedi-source-inventory.md#review-jedi-special-phase).

#### Remaining owner candidates, 2026-12-18

Starting at JKX `443bf610b`, 23 variant assignments across 21 responsibilities had an indexed owner without a reviewed target block. Two walker decisions apply to both SP titles. The 21 mappings bind 61 target references across 43 distinct JKX functions. Eight branches of [PrepareCampaignRunners](../../../src/tools/q3converter/Q3Convert.cpp "PrepareCampaignRunners") isolate four Outcast import decisions. The other 19 assignments have owners in implementation fragments.

| Variant | Partial | Missing | Blocked | Excluded | Newly bound |
|---|---:|---:|---:|---:|---:|
| JK2SP | 8 | 0 | 0 | 13 | 6 |
| JK2MP | 1 | 1 | 0 | 19 | 0 |
| JK3SP | 19 | 1 | 0 | 1 | 16 |
| JK3MP | 1 | 4 | 4 | 12 | 1 |

All 23 newly reviewed outcomes remain partial. Structure is direct in two, split in seven, merged in one and mixed in thirteen. Fourteen call trees adapt the retail path and nine differ. The existing JK2MP model reset and missing origin marker retain their prior assessments. No owner candidates remain. Unmapped outcomes and runtime evidence are unchanged.

- [Origin markers](../jkx-world-source-inventory.md#implementation-world-origin-marker) can become effect directions during import. [Droid conversion](../jkx-npc-source-inventory.md#implementation-npc-droid-profile) handles four of eleven registered spawners in the reviewed branches.
- [Walker pursuit](../jkx-npc-source-inventory.md#implementation-npc-walker-pursuit) enforces an advance flag ignored by both retail SP implementations. [Vehicle transfer](../jkx-vehicle-source-inventory.md#implementation-vehicle-transfer) lacks the safe-side grace period.
- [Troop targeting](../jkx-npc-source-inventory.md#implementation-npc-troop-target), [scepter attacks](../jkx-jedi-source-inventory.md#implementation-jedi-scepter-slam) and [MP model reset](../jkx-presentation-source-inventory.md#implementation-presentation-network-model-reset) document where JKX diverges in selection, execution or lifecycle.

#### Unmapped source review, 2026-12-18

The [dashboard](../jkx-sourcemap.md#unmapped-review) now separates a reviewed absence from an outstanding comparison. At `5cd67c8a1`, 844 responsibilities had 1,448 applicable variant assignments without a target. Of those, 210 already had all three reviews. The other 1,238 required 2,947 individual axis decisions. All prior completed assignments and unrelated variant records were checked against that revision.

| Variant | Starting assignments | Newly mapped partial | Reviewed missing | Reviewed blocked | Still pending in this set |
|---|---:|---:|---:|---:|---:|
| JK2SP | 236 | 17 | 166 | 53 | 0 |
| JK2MP | 196 | 18 | 113 | 65 | 0 |
| JK3SP | 376 | 12 | 282 | 82 | 0 |
| JK3MP | 640 | 20 | 408 | 212 | 0 |
| Total | 1,448 | 67 | 969 | 412 | 0 |

Counts use one assignment per responsibility and variant. A blocked outcome places the assignment in the blocked column even if another outcome is missing. The 1,381 assignments without targets stay visible. A new implementation or newly available dependency requires revisiting these negative findings. With no executable target they have no target fingerprint to invalidate automatically.

- The 38 new mappings contain 82 target references to 57 distinct functions. Clangd 23.1.7 resolved all new references. The dashboard check reused previous results for unchanged sources. The register keeps a separate retail scope and indexes native files referenced by reviewed blocks, including inherited SDK, UI and BSE code.
- Four prior missing assessments and 63 prior blockers have partial execution. Both multiplayer titles receive [pickup timing](../jkx-presentation-source-inventory.md#implementation-presentation-pickup-notice) and [score popups](../jkx-presentation-source-inventory.md#implementation-presentation-score-plum). The retained [quick chat wheel](../jkx-presentation-source-inventory.md#implementation-presentation-quick-chat) provides message selection without the Academy category menus.
- Two [MP explosion feedback](../jkx-presentation-source-inventory.md#implementation-presentation-explosion-view) blockers became confirmed gaps. Thermal effects request attenuated shake, but the view callback only enables screen shake in SP. The MP controller pulse has a different result.
- Other dependency examples include unsupported fighter profiles and absent server NPC activation. The review grants no full implementation or live qualification. Earlier runtime records retain their original scope.

##### Follow-up on the 412 blocked comparisons

At `48f4d53fa`, the blocked column above covered 277 distinct responsibilities. Each assignment had one blocked outcome. This table counts the disposition of that outcome alone.

| Variant | Reviewed | Partial execution | Missing | Inactive retail path | Still blocked |
|---|---:|---:|---:|---:|---:|
| JK2SP | 53 | 14 | 25 | 14 | 0 |
| JK2MP | 65 | 8 | 49 | 8 | 0 |
| JK3SP | 82 | 10 | 58 | 14 | 0 |
| JK3MP | 212 | 9 | 184 | 19 | 0 |
| Total | 412 | 41 | 316 | 55 | 0 |

- The [unmapped review](../jkx-sourcemap.md#unmapped-review) counts whole assignments. Both MP player roll rows still have a missing outcome alongside the inactive opponent exception. This leaves 1,287 reviewed missing and 53 wholly inactive assignments without targets. The 17 blocked outcomes in already mapped rows remain outside this review.
- Callers and state producers distinguish inactive code from missing features. For example, Outcast MP routes zoom through binoculars and never invokes the old zoom handlers. Academy MP does allocate NPC clients, while the JKX campaign spawner rejects MP. The latter is a dependency for multiple missing decisions.
- Partial mappings cover native world reset, Academy hilt restoration and presentation. The review added 25 mappings with 48 references to 28 distinct functions. Clangd 23.1.7 resolved all new references. Unchanged targets reused prior checks. All pre-existing mappings, source lists, references and unrelated variant records were compared with the starting revision. No implementation or gameplay verification credit changed.

##### Review of the 17 mapped blockers

The follow-up to `cd2587acc` resolved the remaining source comparisons without changing gameplay. Counts below are individual outcomes. No runtime qualification changed.

| Variant | Implemented | Partial | Missing | Inactive retail path | Blocked |
|---|---:|---:|---:|---:|---:|
| JK2SP | 0 | 3 | 1 | 0 | 0 |
| JK2MP | 1 | 3 | 0 | 1 | 0 |
| JK3SP | 0 | 2 | 1 | 1 | 0 |
| JK3MP | 0 | 3 | 0 | 1 | 0 |

- Outcast MP excludes [optical zoom during saber use](../jkx-saber-source-inventory.md#review-saber-throw) through weapon eligibility and scope cancellation. The [Moves page](../jkx-presentation-source-inventory.md#deferred-academy-moves-page) and [full Galak encounter](../jkx-npc-source-inventory.md#npc-galak) remain absent.
- Three [stride comparisons](../jkx-player-source-inventory.md#review-player-stride) establish audible clip events without matching cadence in every movement state. Neither retail MP title has the registered terrain IK release rule. Academy SP uses a slow-fall flag rather than MP's 500 ms gravity cutoff.
- The [flip](../jkx-saber-source-inventory.md#review-saber-flip) and [strong leap](../jkx-saber-source-inventory.md#review-saber-strong-leap) have damage paths in four variants. First contact against a crossing target remains unverified. Academy MP tracks the player dispatch and both damage helpers in jk3mp/SaberContact.h. Resolverator 02d4a85 follows their quoted include chain through Player.h. Both aerial attack reviews now invalidate automatically on damage formula edits.

For JKX-first proposals retain the complete original `reverseDiscovery` evidence. Record the original ID in `reverseConsolidation` with its sorted decision definitions, four-variant crosswalk reference and canonical responsibility. Use `extension` only for additions with no retail decision to score. Link narrower adaptations to the existing decision they implement. Recheck the target when the definition set changes. A consolidated proposal retains its original name for traceability. The dashboard resolves it before counting pending proposals and registered decisions.

Compare the observable decision with existing outcomes before adding weight. Preserve each original proposal in the register's `consolidation` index with its final target, crosswalk heading and original source definitions. A supporting definition may join an existing decision without changing that decision's reviewed blocks. Every original definition must remain connected to its target. Preserve variant differences and source evidence in the owning crosswalk.

An independent decision starts with one provisional weight unit and open outcomes. Reviewing its scope establishes which definitions belong together. Structure, call tree, behavior, JKX implementation and runtime evidence still need independent review. If the variant could apply but no source has been established, record `scopePending: true`, an empty source list, unresolved classification, pending axes and a linked investigation note. This keeps the outcome open and prevents scope approval. Replace this state with a verified source or reasoned exclusion once resolved.

After reviewing every assignment and exclusion, copy the variant's audit scope hash into `approvedScope`. For the next comparison retain the old hash and exact implemented weight in `previous` under that variant as `scope` and `implemented`. A changed denominator requires a fresh review. The dashboard suppresses the delta across different scopes.

1. **Define the input.** Maintain a versioned responsibility register under `tools/jkx/` keyed by stable behavior ID and variant. Record subsystem, parent weight, applicability and reason, retail revision and pairing references, JKX owner, ownership classification, required outcomes, implementation status, remaining branches, fixture and gameplay evidence with revision. Preserve historical IDs across file moves.
2. **Pilot the mapping.** Start with bot navigation, Force jump and saber contact. Include a shared decision, a title override and a native Q4 service. Map many functions to one outcome or one function to multiple outcomes as appropriate. Reconcile overlapping scopes in the JK2MP report. Its 141 counterparts among 360 selected definitions measure source relationships only.
3. **Establish scope.** Associate every indexed retail gameplay definition with a responsibility or a reviewed disposition. Track inactive code, duplicate definitions and unknown ownership separately. Review all four variants before freezing weights and scope. Publish counts and provisional registered rates while a baseline is incomplete. Withhold milestone percentages for incomplete variants.
4. **Generate the view.** Render `docs/dev/jkx-sourcemap.md` from the register in a maintained Python command with write and check modes. Show JK2SP, JK2MP, JK3SP and JK3MP side by side for each subsystem. Include denominators, open weight, blocked items, evidence links, baseline revision and change since the previous baseline. Link the generated view from the gameplay inventory once available.
5. **Validate.** Check duplicate credit, invalid statuses, unassigned definitions, broken references, unsupported exclusions, missing evidence, stale output and weight drift. Test split and merged responsibilities, a native implementation, a partial port, an unresolved branch, a zero denominator and a regression. Regeneration from identical inputs must produce identical output.

### Scoring rules

Use the same responsibility boundaries across applicable variants. Assign each parent a reviewed complexity weight of 1 for a bounded decision, 2 for a stateful sequence or 3 for a coordinated interaction across systems. Divide that budget among independently testable outcomes before scoring. Splitting a function or adding tests cannot increase the budget. Document scope changes and show their effect separately from implementation gains.

| Measure | Numerator | Denominator |
|---|---|---|
| Source review | Definitions with reviewed semantics and disposition | Unique indexed retail definitions in scope |
| Implementation | Weight of outcomes present in JKX with a reviewed code path | All applicable outcome weight |
| Gameplay verification | Implemented weight with current passing gameplay evidence | Implemented weight |

Show fixture results separately. Also show verified weight over total applicable weight so a small implementation cannot look complete. Sum weights before division. Display N/A for a zero denominator. Exclude a variant only with evidence that the responsibility does not apply there. Unknown, blocked and missing outcomes stay in the denominator. Credit partial work only through completed child outcomes. A failing gameplay check reopens verification and, where it disproves the implementation, the affected outcome. Recheck evidence when its behavior changes.

For example, if four equal outcomes are applicable, two are implemented and one has passed gameplay, implementation is 50%, gameplay verification is 50% of implemented work and verified coverage is 25% of total scope.

## Phase 2 — Implementation across all four variants

### Converter and PK4 campaign

The Q0–Q9 campaign prepares independent Outcast, Academy and combined installations using
one native `jkxQ3Convert` pipeline. Preserve the existing engine prerequisite,
one runtime and editable developer output. Keep L and X work paused during
release preparation. Q0 through Q5 cover inventory, planning, conversion
compatibility and the native package writer. Q6 setup and its [asset ownership audit](#q6-asset-ownership) passed
for the five playable SP maps. Q7 passed offline preparation and lighting refresh.
Q8 passed managed startup verification and selective repair. Q9 passed the Windows Vulkan gate for the five supported SP maps.

| Stage | Deliverable | Acceptance check |
|---|---|---|
| Q0 ✓ | Inventory effective PK3 members and establish BSP export baselines. | [Native reports](#pk3-inventory-baseline) reconcile both titles. [Scene benchmarks](#bsp-conversion-benchmark) cover Kejim Post and both Yavin maps. |
| Q1 ✓ | Reduce the console entry point to validation and dispatch. Extract format owners with a per-run conversion context. | [Extraction evidence](#q1-extraction-evidence) covers the command split, namespace restoration and loose export comparisons. |
| Q2 ✓ | Drive asset discovery from one ordered PK3 index per selected title. | [Archive validation](#q2-archive-validation) covers patch precedence, unreferenced assets, collisions, unsafe paths, duplicates and explicit mod selection. Inventory excludes binaries from conversion. |
| Q3 ✓ | Plan typed jobs in three tiers and validate the playable map whitelist. | [Planner evidence](#q3-map-selection-and-planning) covers source and handler tracing, reuse across maps, dependencies, cycles, payload checks and release eligibility. |
| Q4 ✓ | Cache converted dependencies by owner and version each converter independently. | [Conversion compatibility](#q4-conversion-compatibility) covers effective bytes, dependencies, manifest, settings, selective handler upgrades and source-free replay. Recheck gameplay-only upgrades against real generated packs in Q9. |
| Q5 ✓ | Stream directly into native PK4s or write loose developer files from the same plan. | [Writer and publication fixtures](#direct-pk4-writing) cover member limits, readback, duplicate paths, compression, CRCs, repeatability and interrupted publication. |
| Q6 ✓ | Generate base packs and export all playable maps for installed titles at setup. | [Combined worker](#q6-retail-setup) passed both orders and removals. [Splash integration](#q6-setup-parent) passed both titles, combined recovery, installed scene comparisons, offline restarts and SDL progress checks. [Asset ownership](#q6-asset-ownership) and combined offline reuse passed. |
| Q7 ✓ | Resolve uncached dependencies and compile maps on demand. | [Packed and loose compilation](#q7-packed-and-loose-compilation), [dependency checks](#q7-gameplay-dependencies) and [offline lighting refresh](#q7-lighting-and-map-reuse) passed. |
| Q8 ✓ | Verify installer checksums automatically at startup and reopen setup for repair or updates. Integrate the hidden worker, console precomputation and optional PBR cache. | [Startup checks](#q8-verification-and-selective-repair) passed cache, forced and deep verification, rejection, selective repair, SDL cancellation, restart and optional model fallback. |
| Q9 ✓ | Qualify clean installation, upgrades and release packaging. | [Release qualification](#q9-release-qualification) covers both installation orders, interruption recovery, offline saves, loose editor checks, checksums, packed gameplay and ZIP exclusions alongside [startup repair](#automatic-installer-verification). |

#### Q1 extraction evidence

The first structural pass moved 18 groups from `Q3Convert.cpp` into direct
includes in the same translation unit, covering sources, materials, map and
lighting export, model and skeletal output, media and ICARUS. Expanding those
includes restored the original source exactly before formatting. The Windows
Release client compiled. Keep reviewed gameplay decision bodies at their
existing source-map owners.

The [command entry](../../../src/tools/q3converter/Q3Convert.cpp) creates
one [context](../../../src/tools/q3converter/Q3Context.inl) per invocation.
Title and namespace options share that context across eight command groups.
The [source reader](../../../src/tools/q3converter/Q3Sources.inl) reuses the
validated index for a root during one command. Existing callbacks bind output state synchronously on the main
thread. Keep these calls serialized. A nested scope restores the preceding
binding. The split preserves operation-specific limits, cancellation checks
and progress reporting. Those branches were reviewed structurally.

The staged Windows Release client (`78251030d693` SHA-256 prefix) matched
the linked executable. One isolated Vulkan comparison per Q0 scene and mode
matched all six brush counts, checked file hashes and warning lists. Both
retail inventory TSV hashes matched Q0. These single samples establish
output consistency only. The native archive and material fixtures passed,
as did nine benchmark tests and five inventory validator tests.

Run `python tools/tests/jkx_converter_context.py --q4 "<Quake 4>"` with
other workers stopped. The same-process fixture verified two synthetic
source roots, Academy and shared output namespaces, a failed lookup and
subsequent default Outcast output. A concurrent launch failed filesystem
root verification. The isolated run passed.

#### Q2 archive validation

The archive reader counts exact repeats and spelling collisions separately
within one PK3. Low-level inspection retains last-entry lookup. Fourteen
native archive fixtures cover case and slash aliases, repeated identical
members, malformed directory paths, resource limits and cancellation.
Across different archives, retain ordered replacements including spelling
changes. The installed patches contain nine such paths in Outcast and seven
in Academy.

The [native index](../../../src/tools/q3converter/Q3SourceIndex.inl) selects
assets0, assets1 and assets2 followed by assets5 for JK2 or assets3 for JK3.
Setup requires the full set. Developer commands can use a nonempty subset.
Map extraction and asset lookup use the same last-wins rule. The converter
rejects ambiguous filenames and duplicate members within a selected layer.
Only developer commands can append named layers in increasing priority, e.g.
`jkxQ3Convert --title jk3 --mod extra.pk3 --mod patch.pk3 inventory "<base>"`.
Each must be a distinct PK3 basename in that directory.

The staged Release client passed [same-process selection and failure recovery](../../../tools/tests/jkx_converter_context.py).
Both inventory summaries matched Q1, including 107 overridden entries in
Outcast and 28 in Academy. Academy CTF1, CTF2, CTF4 and CTF5 all resolve
to assets3. This verifies source selection only. Playable map gates follow in Q3.

Developer [archive selection](../../../tools/build/jkx_sources.py) mirrors
the native layer order for unchanged input extraction. Setup recipes include
the title's archive order in their digest. Both Academy score jobs select JK3
explicitly. Three developer selection fixtures and ten release map checks
passed. The legacy Windows Outcast installer passed a synthetic mixed-case
patch and mod precedence check. Interactive installation remains untested.

#### Q3 map selection and planning

The [whitelist](../../../src/tools/q3converter/Q3MapList.inc) records five
playable maps across existing packages. On-demand setup accepts Pit and both
Yavin maps. Standalone Outcast accepts Kejim Post, Pit and Pit2. The catalog
builder checks recipe support and standalone membership. The native worker
checks the map ID and SP eligibility and reads the declared BSP. The
[Outcast and Academy survey](../jkx-map-survey.md) classifies sealed
diagnostic maps as experimental and leaking maps as development. Both
categories stay outside release builds.
Five catalog fixtures and ten release map checks passed.

The [native graph](../../../src/tools/q3converter/Q3JobGraph.h) resolves
producers before consumers within setup, loading and optional enhancement.
The staged `jkxQ3Convert "test-plan"` fixture checked the whitelist, duplicate
ownership, missing dependencies, invalid tier edges and cycles, including
a 50,000-job chain without recursive traversal.

Run `jkxQ3Convert --title jk3 plan "<base>"` in a fresh writable profile.
Append `assets` to write `reports/<title>_asset_plan.tsv` without
selecting any BSP. Compare the output, tier, handler, winning member,
archive, ordinal and dependency list for each reusable job against
the full plan. Only map, binding and compile jobs may be added.
Append `jk3/yavin1b sp` for one scene or `jk3/ffa2 ffa developer` to
request a development entry. The latter opts into selection only. Individual
maps must still pass dependency checks. The converter refuses to overwrite
`reports/<title>_plan.tsv`. Each row has a tier, logical output, handler,
source, archive, ordinal and zero or more dependency columns. A derived
recipe names its parent instead of a retail member. Physical files produced
by an individual handler will be recorded at the output boundary in Q5.

The [staged planner check](../../../tools/tests/jkx_conversion_plan.py)
compares every eligible inventory winner against its producer, then checks
dependency order, map selection, Pit2 inheritance and cross-title identity.
The first Vulkan run to pass both titles used client SHA-256 prefix
`2897411bf246`. Both plans referenced the same 1,453 verified shared images.
The Yavin scenes reused 53 image jobs. Rendered surfaces use the exporter’s
eligibility and vertex-color checks. Collision-only brush sides require no
image. Geometry-dependent bindings stay local to the scene.

| Title | Setup jobs | Load jobs | Optional jobs | Edges |
|---|---:|---:|---:|---:|
| JK2 | 13,635 | 548 | 1,596 | 2,127 |
| JK3 | 21,374 | 1,235 | 2,310 | 2,682 |

These are planned jobs before cross-title deduplication. No PK4s or compiled
maps are generated by this check.

The final staged Release worker (`e676b76aa7e7`, matching the linked client)
read all 36,592 copy and transform candidates through the archive CRC check.
It decoded the candidate images and inspected RoQ chunks before admitting
direct copies. Synthetic malformed TGA and RoQ inputs prevented publication.
Both retail plan hashes matched the earlier run. Transform jobs still require
their format-specific checks when executed. The planner currently traces
scene materials, derived maps, compilation and enhancement dependencies.
Record additional inputs consumed inside individual exporters when connecting
them to the cache and output writer. The plans alone cannot establish
complete runtime asset closure.

Run `python tools/tests/jkx_conversion_plan.py --q4 "<Q4>" --outcast "<JK2 base>" --academy "<JK3 base>"`
with other workers stopped. Before the final payload checks, one Vulkan
sample per mode and map matched Q0 for all six raw and campaign scene
exports, including brush counts, output hashes, module and warning lists.
This compares the shared scene filter and image lookup against the earlier
exporter. The retail plans contained no `.jpeg` aliases.

#### Q4 conversion compatibility

[The registry](../../../src/tools/q3converter/Q3Handler.inl) assigns a
version and package family to each of 51 handlers. Increment the affected
handler when its output semantics change. Keep gameplay builds independent
of these versions. [Job keys](../../../src/tools/q3converter/Q3JobFingerprint.inl)
cover the winning source bytes, logical output, handler, version, settings,
owner, tier, relevant shared asset rule and ordered producer identities.
Include only the manifest row for this source so an unrelated addition
does not make the entire installation stale. Derived scenes reference their
parent job. Scene shader decisions include BSP and shader inputs.

[Owner keys](../../../src/tools/q3converter/Q3OwnerCache.inl) group the
sorted products of each package. A matching key still requires a verified
file digest. The staged native `jkxQ3Convert "test-cache"` fixture checked
a fixed digest, traversal order, handler upgrades and changes to source,
settings, ownership and shared rules. Changing the JPEG handler invalidated
the image and its consuming material while preserving the other input.
An in-memory ZIP fixture checked compatible reuse, an incorrect package
identity and same-size file damage. Physical publication follows in Q5.

Use `jkxQ3Convert --title jk2 cache "<base>"` in a fresh writable profile
to write `reports/jk2_cache.cfg` and `reports/jk2_keys.tsv`. Substitute
`jk3` for Academy. The [native reader](../../../src/tools/q3converter/Q3Cache.inl)
opens that profile's exact record for `jkxQ3Convert --title jk2 reuse`.
It verifies the complete body and reconstructs the dependency order with
`idLexer` before recomputing keys against the current handler registry,
map profiles and sharing rules. The resulting `reports/jk2_reuse.tsv`
describes compatibility. It cannot certify that an output exists or mount
a pack. Keep these developer audit files separate from installer records.

Run `python tools/tests/jkx_conversion_cache.py --q4 "<Q4>" --outcast "<JK2 base>" --academy "<JK3 base>"`.
The staged Windows Release client (`b5223bf4f8b4`, matching the linked
binary) passed three isolated Vulkan worker runs. The second worker received
only the two cache records, with no JK retail paths. It reproduced every
job fingerprint, including 1,453 shared image jobs and 438 shared optional
derivatives. The third worker rejected truncated copies of both records.

| Title | Planned jobs | Compatible offline | Package and cache owners |
|---|---:|---:|---:|
| JK2 | 15,779 | 15,779 | 13 |
| JK3 | 24,919 | 24,919 | 11 |

These runs used one game module. The build identifier is deliberately
absent from conversion keys. Repeat with a changed gameplay binary and
populated packages during the Q9 upgrade check.

#### PK3 inventory and playable map whitelist

Enumerate the winning member at each normalized path across the selected
retail archives. Give reusable assets canonical paths independent of which
map requests them first. Plan each distinct conversion once, including assets
outside the current map selection. A BSP supplies geometry, placements and
dependency references. Let the registry own conversion, sharing and scheduling.
Keep genuinely map-specific derivatives scoped to their map.

Maintain a version-controlled whitelist with a title-qualified map ID,
source BSP or derived-map recipe, supported modes, conversion options,
lighting profile and release status. For example, Pit2 derives from Pit
and needs its authored overrides instead of a separate retail BSP.
Only qualified `playable` entries for installed titles participate in release
setup, menus, rotation and campaign progression. Check direct map requests
against the same list. Explain unavailable transitions without silently
substituting another map. Keep `experimental` and `development` entries
behind explicit developer selection. Benchmark fixtures confer no release
status. Adding a map must leave unrelated asset identities unchanged.

#### Conversion tiers

Use the same native registry for all entry points. Choose the tier per job
from dependency requirements and measured cost. Include decoding, output
bytes and total pack write time when evaluating seemingly cheap operations.

1. **Setup splash.** Validate selected retail roots and index their archives.
   Export every whitelisted playable BSP and derived map, including the
   metadata needed to reproduce the full scene. Resolve geometry-affecting
   shader and model decisions here. Validate against the campaign exporter
   before adopting the split. The bare benchmark alone cannot prove equivalence.
   Prepare inexpensive reusable assets such as compatible images and audio,
   localization, HUD art, bot profiles, NPC, saber and vehicle definitions,
   material declarations and supported script, ROFF and effect translations.
   Measure total SSD setup time across the playable list against a provisional
   two-minute target before promoting MD3s or common humanoid clips.
2. **Map loading.** Reuse the exported map. Resolve remaining required
   models, animations, derived materials and map-specific script dependencies.
   Compile through a hidden instance of the same executable when needed. Use
   matching shipped lighting or offer local baking or unbaked play. Reuse
   validated results across maps. Keep bulk precomputation console-only.
3. **Background enhancement.** Keep optional upscaling and PBR derivatives in
   a writable cache. Apply cache hits at load, prioritize nearby materials,
   crossfade new results and defer new transitions under pressure. Retain
   automatic hardware selection, three GPU presets and console-only CPU jobs.
   Missing enhancements must leave the base presentation usable.

#### Package ownership

Resolve overrides before conversion. Replace the setup worker's fixed
`assets5` to `assets0` lookup and the developer converter's unrestricted
directory scan with the same validated title inventory. Classify members
as converted, copied, shared, excluded, unsupported or failed. Unknown
members require diagnostics. Keep QVMs, native binaries, demos and unapproved
configs out of generated packs. Interpret required settings through typed handlers.

| Proposed output under `jkx/` | Ownership |
|---|---|
| `jkx.pk4` | Repository-authored runtime content |
| `assets_jkx0.pk4` | Shared outputs with verified source and conversion dependency identity |
| `assets_jk20.pk4` … `assets_jk23.pk4`, `assets_jk30.pk4` … `assets_jk33.pk4` | Per-title families for materials and textures, models and animations, audio, and gameplay and scripts. Reserve additional volumes if size requires them. |
| `maps_jk2.pk4`, `maps_jk3.pk4` | One installed map pack per selected title with all playable map sources, map-specific metadata and generated scene assets. Track first-load compiled outputs separately so compilation leaves verified setup packs intact. |
| `jkx_grids.pk4`, `jkx_upscale.pk4` | Separate lighting and optional inference inputs, subject to packaging approval. Keep generated PBR cache independent. |

Generate retail-derived packs on the player's machine. Never mirror the PK3
boundaries blindly. Keep title-specific shaders independent of shared image
data. Record member provenance and consuming titles, prevent duplicate
declarations and test actual Q4 search order across loose and packed inputs.
Extend the loose-only map manifest to validate owned pack paths and member
lists before mounting and registering declarations. Retain rejection of
arbitrary archives. Publish validated generations atomically and protect
manual edits. Keep retail-derived content out of the public installer.

#### Direct PK4 writing

The Q5 publication layer uses the [engine's durable file operations](../../../src/framework/DurableFile.h)
through exact-path adapters. Probing distinguishes absent paths from errors
and nonregular files. The staged Release build and the native checkpoint
fixture passed after adding these adapters.

The staged `jkxQ3Convert test-pack` fixtures passed for the native
[ZIP writer](../../../src/tools/q3converter/Q3PackWriter.inl) and
[publication journal](../../../src/tools/q3converter/Q3Publish.inl).
They exercised stored and deflated member readback before finalization,
corrupt and truncated input, repeat output, lease contention, rejected
digests and repeated recovery after each publication boundary. The writer
limits one member to 512 MiB and one ZIP32 archive to 2,147,483,647 bytes
and 65,534 members. These checks cover the writer and journal independently
of the media exporter.

The [media exporter](../../../src/tools/q3converter/Q3Products.inl) exercises
both sinks with `jkxQ3Convert --title <jk2|jk3> <pack|loose> <retail-base>`.
Use an isolated writable profile. These development commands select images,
RoQs and audio from the effective source index. They write to
`jkx/products/` under the profile. A seekable buffer holds one converted
member at a time, including WAV header rewrites. The exporter sorts references
because moving records containing inline strings with a byte sort caused a
heap failure on the first run. It reads back the first member during output
and verifies every finalized member against its planned name, compression,
length, CRC and payload hash before committing.

Run `python tools/tests/jkx_converter_pack.py --q4 <retail-q4-root>` after
staging. All ten isolated Vulkan worker runs passed on client `e552702f3839`
after the sort correction. The synthetic PK3 contained three TGA images
and an 8-bit PCM sample. Loose and packed payloads matched the expected
images and 16-bit WAV. Both installation orders produced the same four
PK4s and two records byte for byte. Repeat export kept package timestamps,
one image edit replaced only its pack, and same-length damage in either
title prevented publication. The BSP-only comparison against Q0 passed
for Kejim Post and both Yavin maps. Local evidence lives in
`.tmp/jkx/converter-pack/20261225T155935.201990Z/` and
`.tmp/jkx/bsp-benchmark/20261225T160017.935096Z/`.

The fixture's media index is scoped to the product directory. Q6 must
qualify real retail handlers, shared ownership and title removal alongside
the playable scenes. Keep the installation-wide records and startup checks
below separate from this development fixture.

Give native exporters a common output interface for loose files and archive
members. Stream converted bytes into one `.pk4.pending` per destination with
bounded buffers. Avoid an intermediate extracted asset tree. Support consumers
that read earlier results through an index of finished members. Handle seeks
and header backpatches in bounded per-member storage before compression.
Fail explicitly when a job exceeds its budget or archive format limits.

Use normalized names, stable ordering, fixed timestamps and reproducible
compression settings. Finalize the directory, reopen the archive, check names
and sizes against the plan, and decompress members to verify CRC32. Hash the
finished archive. Publish packs and installation records as one recoverable
generation. Keep pending files out of the mount list and restore the last
valid generation after interruption. Replace affected packs as units. Avoid
incremental patch chains and preserve unaffected packs.

#### Q6 retail setup

The first retail exports rejected oversized decoded audio packs in both
games. The planner now scans MP3 frame lengths without synthesizing PCM,
reserves space for WAV expansion and ZIP headers and starts numbered audio
volumes before reaching the signed file limit. Per-volume fingerprints
cover the actual sorted jobs. Progress reports count completed items,
payload bytes written and elapsed milliseconds. The local media index
tracks both consumers of the shared pack. `jkxQ3Convert --title jk2 remove`
or its `jk3` equivalent retires that title's owned media under the same
publication lease and journal, without requiring the source archives.

Run `python tools/tests/jkx_retail_pack.py --q4 <root> --outcast <base> --academy <base>`.
The isolated Vulkan workers on client `c5f3ab69d3fb` produced identical
checksums for both installation orders. Each removal restored the surviving
standalone file set and preserved the unrelated test file. See
`.tmp/jkx/retail-pack/20261225T160733.314050Z/summary.json`.

| Media step | Outcast first | Academy first |
|---|---:|---:|
| First title | 47.797 s | 73.640 s |
| Add other title | 72.078 s | 47.328 s |
| Remove first title | 13.407 s | 16.359 s |

Combined output contained 29,288 members in seven PK4s totaling
7,276,648,726 bytes. Each title used one image and two audio/video packs,
plus 1,453 shared images in a single 73,723,291-byte pack. Media alone
uses approximately the provisional two-minute setup budget. Measure
decoding, compression, verification and map costs before moving more
expensive jobs into setup. These timings exclude the installer UI,
scene packs and remaining gameplay assets.

[Native map rules](../jkx-map-rules.md) now cover Pit, Pit2, Kejim Post and
Base, Yavin1, Yavin1b and Academy1. The targeted survey retained the five
sealed results and Kejim Base's existing leak. The Pit2 derivation matched
the staged 120,766-byte map exactly. Installer replay and campaign gameplay
remain separate qualification checks.

The [Pit2 rules](../../../content/jkx/maprules/jk2/pit2.rules) derive the
arena from the converted Pit. The standalone build helper calls the native
`jkxQ3Convert derive-scene jk2/pit2 <converted-pit.map>` command in an
isolated profile and verifies its receipt before publication. A normal bake
keeps an existing map. Explicit regeneration preserves edited or unverified
maps and writes a separate review copy.
`jkxQ3Convert test-pit-variant <converted-pit.map>` derives the map in
memory and reports its size and SHA-256 without replacing an editor file.
Before the rule migration the native and standalone recipes matched the
existing Pit2 map (115,001 bytes, SHA-256
`5f4bfbd2aa9028456356caf404b94dbc952d33e3c525e147477c895100b6b260`).
The expanded 15-worker package fixture also passed removal of either
title, removal of the last title, damaged sibling rejection and retention
of an unrelated PK4 and text file. The journal fixture exercised rollback
of interrupted removals. See `.tmp/jkx/converter-pack/20261225T161404.392105Z/`.

The setup worker now passes `@jk2/pit` and equivalent catalog IDs to
scene, waypoint and Sight grid export. Native commands use the winning
PK3 member and check the title, release status, stem and source kind.
The existing loose BSP input remains available for development.

On client `6ca8895b481d`, `tools/build/benchmark_jkx_bsp.py --from-pk3`
with both retail roots and the Q0 campaign references matched the source
BSP hashes, brush counts, maps, entity reports and scripts. Single full
exports took 74.021 s for Kejim Post, 44.358 s for Yavin1 and 43.807 s
for Yavin1b. They still include the existing scene-dependent asset work.
See `.tmp/jkx/bsp-benchmark/20261225T161510.983095Z/results.json`.

`tools/tests/jkx_setup_scenes.py` compared Pit with a fresh loose export
from the retail Outcast `assets0.pk3`. Both paths produced identical
Pit and derived Pit2 maps. Both include waypoint marker entities missing
from the older staged maps. Neither staged map was updated. The Pit
waypoint graph and Yavin1b Sight grid matched staged bytes. Direct BSP
requests for a derived map, an experimental map and a mismatched title
were rejected. See `.tmp/jkx/setup-scenes/20261225T161856.968447Z/`.

The framework now supports a synchronous, thread-local file override for
scene generation. Relative reads, length probes, writes, promotions and
removals can share one view inside a scope. Explicit OS paths and ordinary
unhandled requests keep the native filesystem path. No filesystem SDK
interface changed. Release client and dedicated builds passed, along with
`tools/tests/filesystem_length_probe_contract.py` for scoped overrides,
PK4 length probes and directory caching.

In an isolated worker, `jkxQ3Convert --title jk2 pack-scene jk2/pit <base>`
now publishes Pit and its derived Pit2 together under `products/`. The
same command accepts the playable source IDs for Kejim Post and both
Yavin maps with their respective titles. A single append-only scratch
file backs seekable scene intermediates and is removed on normal scope
exit. No loose asset tree is required for output. Bounds are 512 MiB per
member, 768 MiB of concurrent writer payload and a signed 32-bit spool
offset. Publication verifies members before replacing the product index
and checksums. Replacing media retains scene packs. Removing a title
also retires that title's scene packs.

The staged Release fixture compared all 32 Pit members and the Pit2 map
against fresh loose exports, then rejected a missing source directory
without changing the installed generation. Both package digests repeated
across builds. See `.tmp/jkx/setup-scenes/20261225T162658.210662Z/`.
The native scene store and media transaction fixtures passed in
`.tmp/jkx/converter-pack/20261225T162801.006101Z/`.

`tools/build/benchmark_jkx_bsp.py --packed` checks the source receipt,
archive CRCs, duplicate paths, unexpected loose outputs and repeated pack
hashes. The following two-run medians include native package verification.
The comparison uses the Q0 loose benchmark and excludes engine startup,
installer orchestration, dmap and baking. Kejim still uses the staged
`KEJIM_INPUTS` fixture. Each scene used a separate empty product directory.

| Scene | Q0 loose | Packed | Members | Converter warnings |
|---|---:|---:|---:|---:|
| Kejim Post | 73.582 s | 6.519 s | 1,443 | 34 |
| Yavin1 | 44.307 s | 6.166 s | 841 | 0 |
| Yavin1b | 43.093 s | 6.438 s | 812 | 1 |

Map, script and entity hashes and brush counts matched Q0. Complete
archive hashes also matched the independent first run. See
`.tmp/jkx/bsp-benchmark/20261225T162854.616696Z/results.json` and
`.tmp/jkx/bsp-benchmark/20261225T162723.093254Z/results.json`.

Generated-file readers can now consult the active output scope before
opening an explicit scratch file. The filesystem probe fixture checks
thread isolation, nested scope restoration and handled missing files.
The Release client and dedicated builds passed.

The full Pit recipe initially stopped at the swamptrooper's hand-loss
sound. The Outcast stormpilot, stormtrooper and swamptrooper all name
`sound/chars/stormtrooper/bodyfall%d.wav` (1–2) for
`BOTH_RIGHTHANDCHOPPEDOFF`. Neither extension resolves. The converter
now applies the existing missing-sample rule by bank and range. The
separate `bodyfall_trooper` impact bank stays intact. The clean-profile
repeat exported the guard and dependent weapons without converter
warnings. Compare `.tmp/jkx/setup-recipes/20261225T163453.814147Z/pit.log`
and `.tmp/jkx/setup-recipes/20261225T163925.258301Z/pit.log`.

The worker's `pack-recipe` command runs the distribution catalog up to
its restart boundary. It uses the setup command executor, including
nested voice jobs and promotion of campaign outputs. Subcommands with
the same title and root borrow the ordered index and retain separate
output settings. The worker checks precompile requirements inside the
store before publishing. Compilation and light baking remain separate.

`tools/tests/jkx_setup_recipes.py` measures each recipe in an independent
empty profile, checks the published checksum and hashes every member.
It stages the generated release catalog only while needed and refuses to
overwrite a different existing catalog. Evidence under
`.tmp/jkx/setup-recipes/20261225T163925.258301Z/` includes the following
Vulkan worker times with startup, conversion and native verification.

| Recipe | Members | PK4 bytes | Worker time |
|---|---:|---:|---:|
| Pit | 5,142 | 350,391,361 | 30.073 s |
| Yavin1 | 9,706 | 767,287,393 | 72.850 s |
| Yavin1b | 9,848 | 796,660,848 | 79.111 s |

Both Academy pack hashes repeated after index reuse against
`.tmp/jkx/setup-recipes/20261225T163528.240118Z/`. The opening script
includes all four student callbacks. Yavin1b's map, entity report and
script match Q0. Both Academy scripts and all three maps differ from
the staged development versions. The entity reports, foliage, Pit
waypoints and Sight grid match staged files. No development map was replaced.

The member comparison found 127 identical paths between Pit and each
Yavin recipe with no conflicts. Yavin1 and Yavin1b share 9,061 identical
members and eight differing paths. Produce a single movie set including
ja03 and generate Jaden's female voice, captions and vegetation for both
scenes together before publishing. See `overlap.json` in the fixture log.

The scene store now isolates sibling exports while retaining visibility
of title prerequisites. Rejoining the views compares normalized paths,
original spelling, length and bytes. Identical members acquire one title
owner. Different payloads at the same path fail the generation before
publication. The native `test-pack` fixture includes both outcomes and
checks that map-local outputs remain independently selectable.

The isolated worker now accepts `jkxQ3Convert --title jk3 pack-campaign "<base>"`.
It runs the Yavin1b prerequisite list once, including all four movies.
It then exports each scene independently, links the student callbacks,
and consumes both scripts and maps for one female voice bank, caption set,
sprite material library and wind table. A missing or unrecognized playable
Academy recipe stops generation. One publication transaction covers all
three archives and the two installation records.

| Combined Academy recipe output | Members | PK4 bytes |
|---|---:|---:|
| `assets_jk33.pk4` | 9,342 | 739,247,443 |
| `maps_jk3_yavin1.pk4` | 588 | 52,437,866 |
| `maps_jk3_yavin1b.pk4` | 555 | 57,972,747 |

`tools/tests/jkx_setup_recipes.py --combined --q4 <root> --academy <base>`
generates the independent references first. To reuse recorded member
hashes, supply `--references .tmp/jkx/setup-recipes/20261225T163925.258301Z`.
The combined run took 87.931 s including Vulkan worker startup. Its
849,658,056 bytes save 714,290,185 bytes (45.7%) over two independent
recipes. The test verified all 10,485 paths against the reference union,
including the followup movie hashes and both maps' dialogue, localized
caption IDs and vegetation bindings. A synthetic media refresh retained
the three archive hashes and removing Academy retired all products.
The unavailable Yavin1b trigger sound `sound/world/electro` remains.
See `.tmp/jkx/setup-recipes/20261225T164652.931728Z/campaign.json` and
`.tmp/jkx/converter-pack/20261225T164841.353591Z/first.log` for the
native duplicate rejection, writer and recovery fixtures.

The distribution catalog now carries a separate `setup "jk2/kejim_post"`
record. Its 159 prerequisite commands cover all 93 Pit prerequisites.
Three more commands export standalone Post, its Sight grid and waypoint
graph. The installer record has 234 requirements and cannot be selected
by the on-demand map lookup. It contains neither dmap nor a transition
to Kejim Base. The three existing lazy recipes stayed byte-identical.
The map list and packaging suites passed 6 and 20 checks respectively.

Outcast `pack-campaign` exported 7,775 unique members in 50.272 seconds
across `assets_jk23.pk4` and separate Post, Pit and Pit2 archives. All
237 export requirements passed. Pit2 contains only its derived map.
The first run lost 11 explosion receivers because setup generated their
effects after the declaration scan. Registering missing declarations on
lookup restored the first walkway. All three Post benchmark products
now match the independent export byte for byte. Of 5,142 independent
Pit members, only the Tavion and default Imperial definitions changed.
Both use Post's five anatomical speech and death clips. Check those
bindings explicitly. The existing developer tree differed on 24 of
104 sampled files and was left untouched. See
`.tmp/jkx/setup-recipes/20261225T170210.980063Z/outcast.json`.

The shared executor regression retained all 10,485 Academy members
and passed media refresh and removal. See
`.tmp/jkx/setup-recipes/20261225T165450.450075Z/campaign.json`.
The Outcast campaign and independent Yavin exports overlap on 162
paths, all byte-identical. Give those files one owner during integration.
Verify final Post light fitting in Q7 once the compiled portal geometry
exists. The setup comparison covers the precompile map.

Use `jkxQ3Convert --title jk2 pack-install <base>` or its `jk3`
equivalent in the isolated catalog worker. The worker stages media,
campaign and map volumes under one publication lease for the requested
title. It commits both records only after all packs verify. The separate
`pack-campaign` and `pack-recipe` diagnostics remain standalone exports.
Do not mount those diagnostic archives alongside installed products.

The worker compares each overlap against the media writer's verified
SHA-256 or reads the member from the previously verified installed pack.
It omits 339 Outcast and 311 Academy copies, including seven decoded
WAVs across the two titles. Of the 162 common campaign paths, 151
images already belong to `assets_jkx0.pk4`. The eleven remaining
disintegration, music and saber dependencies share `assets_jkx3.pk4`.
Adding the second title checks all eleven files against the existing
pack before acquiring ownership. Removing the last consumer retires it.

Run `python tools/tests/jkx_retail_pack.py --install --q4 <root> --outcast <base> --academy <base>`.
The isolated Vulkan workers using client `39c11e7f47b9` recorded the
following results in `.tmp/jkx/retail-pack/20261225T170812.060193Z/summary.json`.
Times include worker startup and archive verification. For combined
installs the table sums both workers.

| Installation order | Seconds | PK4s | Unique members | Package bytes |
|---|---:|---:|---:|---:|
| Outcast alone | 90.687 | 9 | 19,084 | 3,358,721,710 |
| Academy alone | 153.047 | 8 | 29,267 | 5,255,542,203 |
| Outcast then Academy | 251.500 | 15 | 46,887 | 8,526,085,150 |
| Academy then Outcast | 242.063 | 15 | 46,887 | 8,526,085,150 |

Both orders produced identical SHA-256 values for every archive and
both records. Either removal restored the surviving standalone set.
Removing the final title preserved the unrelated file and retired all
managed products. The test checked member uniqueness and required map
outputs for all five scenes. Interactive setup, loading and gameplay
were outside this worker test.

#### Q6 setup parent

The managed splash starts a hidden instance of the same executable for
each selected title before filesystem startup. It reads the retail path
as data from the private installer directory. The worker publishes directly
to `content/jkx` and keeps logs and the scratch spool under `installer`.
The parent requires a fresh completion receipt and a successful child exit.
It installs selected titles before retiring deselected ones and saves
interactive choices only after success. Publication is atomic per title.
Each phase reports its own item count, elapsed time and current job.
Media and archive phases include bytes written. Failures point to
`installer/jkx/logs/prepare.log`.

Run `python tools/tests/jkx_retail_pack.py --parent --q4 <root> --outcast <base>`.
The isolated hidden Vulkan parent on Release client `a445b994ed43`
replaced a stale receipt, recovered a simulated interrupted spool and
mounted nine Outcast PK4s in 91.875 seconds. The packages and records
matched the standalone worker hashes. A configured restart with an
unavailable source mounted the same packs in 2.406 seconds with all
product and receipt timestamps unchanged. See
`.tmp/jkx/retail-pack/20261225T172558.804578Z/summary.json`.
This exercised the parent and child without the visible SDL picker,
cancel button, map compilation or gameplay. Q8 owns automatic integrity
checks and repair of existing installations.

The same parent fixture with `--academy <base>` alone took 166.406 s
to install and mount eight Academy packs and 2.610 s to restart offline.
`--baseline <direct-install-summary.json>` matched every package and
record against the independent worker. See
`.tmp/jkx/retail-pack/20261225T172854.570613Z/summary.json`.
The Windows native test `openq4-jkx-setup-progress` exercises both
titles through the production SDL renderer and event filter. It checks
the request for a visible window, forces it hidden for the test, reads
the half-filled bar and button pixels, and checks outside and Cancel
clicks, cancellation persistence and window teardown. This does not
test a real worker kill or a human interaction with the folder picker.

The parent now holds a setup lease across the selection and checks for
an interrupted publication under the writer lease before mounting packs.
It retains `installer/selection.pending` until the title transactions
and interactive settings save succeed. A retry runs the worker's existing
journal recovery and checks actual installed campaign packs when retiring
a deselected title. This covers a title committed before a failed save.

On Release client `36603e915a37`, a combined parent launch with an
unfinished Outcast volume, matching writing journal, stale receipt,
scratch file and pending selection resumed without forcing setup.
Installation took 247.031 s. All 15 packs and both records matched the
direct install. Both retail paths were then made unavailable to the test
profile. The restart mounted the same packs in 2.563 s with unchanged
hashes and timestamps. See `.tmp/jkx/retail-pack/20261225T173348.652048Z/`
for `summary.json` and the separate installed-member audit
`comparison.json`.

Reproduce with `tools/tests/jkx_retail_pack.py --parent --interrupted`,
both retail bases and the Quake 4 root. Pass the direct install's
`summary.json` to `--baseline`, the combined Outcast recipe's
`outcast-members.json` to `--outcast-reference` and the independent
Yavin export directory to `--academy-reference`. The comparison
matched 18,093 members byte for byte, including five map files with
their placements, seven scripts and 2,031 LWO or MD5 mesh files.
The five merged voice, caption and vegetation files passed the
two-scene binding checks. These are export comparisons. Q7 still
needs to prove engine resolution, compilation and lighting at first use.

#### Q6 asset ownership

**Closeout for the current whitelist.** Native plan comparison
`20261226T034905.446962Z` matched all 15,667 Outcast and 24,831 Academy
non-scene jobs before and after selecting the maps. This checks planning
independence. Setup still cooks the campaign actors needed for offline use.
Reconcile those prerequisites with remaining load-tier jobs in Q7.

The final isolated Vulkan setup `20261226T035008.587480Z` took 342.704 s
and reopened without retail sources in 3.625 s. The staged Release client
`83bd006e6d94` and game module `162f73e0cd70` matched the linked files.
Fourteen PK4s contain 45,066 unique paths. Outcast's map pack has 2,215
members and Academy's has 713. The only removals since the first grouped
build were [eleven unused effect files](../jkx-world-source-inventory.md#q6-scripted-effect-ownership).
All retained member paths, sizes and ZIP CRCs matched. The new installer
has no migration path for earlier development layouts. Earlier order and
removal evidence below predates grouping. Repeat that matrix in Q9.

The planner keeps 24 unsupported scenery variants explicit. No playable
map requires those title-specific bindings. The installed check covered
five maps, four source entity files and 300 generated definitions. All
13 Yavin1 glow lights use the supported Academy model. Revisit the
deferred shaders before admitting scenes that use them. This is setup
coverage only. Q7 owns first entry and Q9 owns live qualification.

Setup combines Kejim Post, Pit and Pit2 in `maps_jk2.pk4` and both Yavin
maps in `maps_jk3.pk4`. Track producers through scene isolation and rejoin.
Identical scene-only outputs stay in the map pack once, including sky faces
and scaled scenery. The final vegetation pass consumes both Academy maps
and publishes its generated meshes, materials and wind profiles with them.
Reusable PK3 media, cast and equipment retain independent asset owners.

Keep standalone developer scene exports and installer products in
separate destinations. Reject conflicting files without removing them.
Compile cache keys still include
the individual map and recipe alongside the title pack digest. Earlier
per-scene counts below describe the preceding layout.

Combined setup took 305.687 seconds. Offline reuse passed. The 14 generated PK4s replace 17 with all 45,077 member paths,
sizes and ZIP CRCs unchanged and no case-insensitive duplicates. Outcast
has 2,226 map members. Academy has 713, including 167 previously in the
campaign bank. Native publication, BSP, material and archive fixtures
passed. Offline cache replay reused 15,779 Outcast and 24,919 Academy jobs.
First-load gameplay checks remain pending in Q7.

`BuildMedia` selects copies, PCM and decoded MP3s from winning archive
members independently of the map list. During installation,
`PublishCampaign` stages media first. It still runs scene exports to
build declarations and checks overlapping outputs against the media.
Removing identical bytes at publication does not prove independent
discovery. Trace remaining reusable material, model, sound and effect
outputs to the PK3 job that owns them. Compare title inventories with
and without scene selection. Keep geometry, placement and genuinely
map-dependent derivatives with the scene.

Fix incorrect references at the native consumer. Preserve the retail
relative path under the title namespace and change only the extension
required by the decoder. Never add a catalog command to manufacture
an alias. Keep actual shader, animation and effect policy in native code.
Combine related path fixes in one converter batch. Collect affected
blocks from the complete diff, review the consumers together and save
the sourcemap once after the batch. Keep the data commit ahead of the
matching JKX commit. Standalone qualification evidence can follow
without another register rewrite when mapped decisions are unchanged.
Check the intended owner, source and resolved consumer for path-only
changes. Compare affected bytes when consolidating outputs or changing
conversion behavior. Reserve whole-install comparisons for qualification
and changes to publication or ownership across packs.

The Outcast disintegration importer now selects Outcast archive precedence
even though both titles use the same effect parser.

The next combined setup run (`.tmp/jkx/retail-pack/20261225T184846.314054Z/`)
compared the two score banks, Academy credits, HUD, Moves, clash, animation
and step banks with the prior combined install. The eight banks point
to retail-relative samples in the title media packs. All changed PCM
references matched the prior samples by SHA-256. The Outcast campaign
pack lost 17 redundant WAVs and the Academy pack lost 125. Their combined
size decreased by 269,254,372 bytes. The native exporter preserves
shader names, loop flags and transition times. The independent loose
`convert_yavin.py footsteps` run matched 67 renamed animation cues and
44 step samples. Preserve earlier developer outputs with existing receipts.
See [saber playback ownership](../jkx-saber-source-inventory.md#q6-retail-saber-samples).

The follow-up combined installation in
`.tmp/jkx/retail-pack/20261225T192225.484516Z/` passed offline reuse.
The only member changes against the prior 15 packages were removal of
the five flat Outcast saber samples (243,056 bytes before compression).
The title-qualified replacements in both games matched each removed
sample byte for byte. The native Outcast sound export checks existing
members before resuming. Loose Academy conversion also requests the
third spin sample, which has no animation cue. See the [direct playback
review](../jkx-saber-source-inventory.md#q6-direct-flight-and-impact-playback).
This comparison covers package contents, not gameplay feedback.

Setup stages the PK3 media plan before campaign jobs. Nested commands
inherit the installer’s volume paths and resolve MP3 and PCM8 work by
source digest and decoder. They read the verified pending or installed
volume, respect the caller's size budget and retain the final byte check
before dropping an overlapping campaign output. A failed read of a
matched member stops publication. Standalone loose and campaign-only
exports still decode directly.

The initial test exposed a nested command looking for the transaction
in its private output directory. Resolving the volumes in the parent
fixed this. The combined run in
`.tmp/jkx/retail-pack/20261225T193156.827042Z/` reused 992 Outcast
and 1,876 Academy decoded samples with zero independent decode requests.
All 15 archives and installation records retained their previous SHA-256
identities. Offline restart preserved the timestamps. Setup took 305.1 s
versus 328.0 s in the preceding run. These are individual observations.
The installed-volume repeat in
`.tmp/jkx/retail-pack/reuse-1798227723130355400/` ran each title's
`pack-install` against a copy of that combined generation. The same
992 and 1,876 requests read existing volumes. Both exports preserved
all SHA-256 identities. The direct-worker order fixture now exercises
repeat installation separately from offline startup.

The Windows `jkx-stage` target formerly published a new converter
without relinking changed gameplay consumers. It now depends on the
game DLL, mod manifest and JKX pack as well as the engine dependencies.
After staging, the installed module and linked `jkx-game_x64.dll`
matched at `1b2ab439e799`. The two obsolete direct Outcast strings
were absent. The manifest, JKX pack and all nine loose saber samples
matched their respective build or archive outputs. The three Windows
staging checks, 22 packaging checks and six catalog checks passed.
Live flight, impact and save restoration remain in the gameplay batch.

The PK3 plan now selects ordinary `models/items/*.md3` winners before
campaign export. The combined setup run under
`.tmp/jkx/retail-pack/20261225T195434.525103Z/` bound 16 Outcast
and 17 Academy meshes before either title's scene jobs. The DEMP2 sphere
retains its dedicated shell binding. Each title's volume 1 owns the
identity-pose models and their native surface declarations. Racks,
standalone inventory, player equipment and scene admission now use
`models/<title>/items/<retail stem>.lwo` directly. Preserve the existing
gameplay entity names. Keep specialized poses and animations separate.
Require volume 1 for installed scene compilation and retain it during
media-only updates. Check all item TAGS against the owning materials.

The first fixture misread the even-byte padding between datapad surface
tags. Rechecking the same combined products with the corrected reader
verified 17 archives, including 56 Outcast and 65 Academy item members.
The consumer check covers 11 Outcast definition paths plus three item
paths each in Kejim Post and Yavin1b. Setup retains frame-zero extents
with the current title's bound members. Independent exports, modified
source sets, custom materials, nonidentity transforms and active scene
remaps still require their own checks.

The repeat workers in `.tmp/jkx/retail-pack/reuse-1798228882687647400/`
reused 15 Outcast and three Academy item bindings. All 17 PK4s and the
installation records matched the first generation by SHA-256 after each
title. The staged and linked game DLLs matched at `e26bf3a7c877`.
This verifies export and reuse. Live pickup rendering remains pending.

The [gameplay sound review](../jkx-presentation-source-inventory.md#q6-gameplay-sound-bindings)
retired the Python `JEDI_SOUND_CUES` alias table and separate baton,
shock and sentry renames. Native loose jobs resolve retail paths.
During installation the same commands bind existing PK3 media, including
the five player saber shader inputs and the five spin and hit samples.
Check the consumer paths alongside package membership.

The combined setup (`.tmp/jkx/retail-pack/20261225T201325.006096Z/`)
and Outcast-only setup (`.tmp/jkx/retail-pack/20261225T202347.656493Z/`)
completed in 318.3 s and 131.3 s. All ten Outcast-only archives matched
their combined copies by SHA-256. Offline restarts retained package
timestamps and checksums. The standalone gameplay and spin jobs emitted
45 WAVs, then left them untouched on repeat. The staged Release game
module matched the linked DLL at `dbb07986f77c`. Gameplay playback checks
remain in the grouped live batch.

The Q6 combined archive comparison removed exactly 45 Outcast sample
aliases (3,348,838 bytes uncompressed). The only other changed member
was `sound/player_saber.sndshd`. The parent fixture now writes
`sample-copies.json` alongside its local summary. It uses size and CRC
to shortlist candidates, then compares the actual bytes within the
title or across titles for a shared consumer. Never use a matching
digest to choose an authored reference.

After this change 2,868 of 2,874 WAVs outside the media volumes have
byte-identical candidates (400,055,478 bytes before compression).
369 have multiple matches. These counts describe the combined retail
setup, not guaranteed savings. The other six are the two titles'
`beam_spark1` through `beam_spark3`. The beam importer copies 8-bit
samples directly from `sound/ambience/`. Both titles' 44.1 kHz PCM16
media samples match the original amplitudes after unsigned-to-signed
expansion. Recheck the beam shader and loose export before retiring them.

Q6 voice and scene binding now uses the winning retail member for
Outcast NPC voices, Academy voice banks and numbered deflections, both
Jaden dialogue profiles, scene cues, speakers, ambient sets and target
music. Keep generated shader identifiers where they carry script,
caption or playback semantics. The native producer binds the physical
sample. Do not repair paths in the installer catalog or staging scripts.
The Academy taunt consumer now selects numbered retail basenames after
profile selection. Campaign and affected scene handler revisions change
independently of media and compiled-map versions.

The two-title parent fixture took 363.688 seconds to publish 17 packs.
Outcast bound 701 samples directly and Academy bound 1,529. Another
328 and 333 requests respectively reused decoded samples with zero
independent conversions. The prior 17 packs occupied 8,274,643,959 bytes
and the new set occupied 7,993,708,264. All 2,117 removed WAVs matched
the referenced samples byte for byte (280,675,524 bytes). Apart from
those removals only sound declarations changed, with 122 added and 165
updated. The final handler revision build reopened those packs offline
in 3.328 seconds. Standalone Pit and Yavin1b produced 5,142 and 9,864
members with 127 identical shared paths and no conflicts. Both Jaden
dialogue and subtitle bindings passed the installed ownership check.
This checks packaging, not audible playback.

The residual scan found 751 byte-identical candidates in 757 remaining
non-media WAVs (119,379,954 duplicate bytes, 81 ambiguous candidates).

Q6 movement and scene effects now bind the authored members directly.
This includes both movement banks, Outcast footsteps, splashes,
animation and victory cues, rig events, glass, trigger and runner
sounds, chunk banks and mounted weapons. Retain the individual
declarations for distances, looping and randomized selection.
Campaign outputs use the ordinary native promotion boundary.

The combined run `20261225T205743.233562Z` built 17 packs in 311.39
seconds and reopened them offline in 3.437 seconds. Outcast bound 803
samples directly and Academy bound 1,624. Neither independently decoded
a sample during the dependent exports. All five map packs are WAV-free.
The before/after comparison removed 257 WAVs (20,302,846 bytes) and
changed 16 sound declaration files. Each replacement matched the
recording byte for byte and preserved its declaration settings. No
other members changed. Of 500 remaining non-media WAVs, 494 match
retail media (99,077,108 bytes, 62 ambiguous matches).

Standalone Pit exposed a second writer for `saberhup1.wav`. The
player saber now verifies and reuses the animation bank's sample
through the same native binder, without changing either cue.
The staged Release rerun `20261225T210715.139101Z` exported Pit
(5,110 members) and Yavin1b (9,856) independently. All 127 common paths
matched. These checks cover sample identity and packaging only.
Audible playback remains a gameplay qualification check.

Q6 Academy mission selection, Howlers, duelists and droids now bind
retail audio directly. Direct scepter consumers use the weapon path.
Native campaign commands publish the dependencies of their own
declarations. No secondary sound jobs are needed for these banks.
The original cue ordering, shader names and loop decisions remain.

The combined run `20261225T211254.443228Z` built 17 packs in 293.156
seconds and reopened them offline in 3 seconds. Academy bound 1,788
retail samples directly and reused 91 decoded waves with zero independent
conversions. All 171 removed WAVs matched their replacements byte for
byte (52,623,246 bytes). Only the selection definition and three sound
declarations changed inside the packs. Standalone Pit and Yavin1b
(`20261225T211801.702695Z`) exported 5,110 and 9,848 members with 127
identical shared paths and zero conflicts. The loose publication fixture
rejects edited and unmanaged recordings. Audible playback is unverified.

The residual scan found 323 exact matches in 329 remaining non-media
WAVs (46,453,862 bytes, 52 ambiguous candidates). Use authored references
to distinguish identical recordings.

Q6 Outcast arsenal, mechanical actors and pickup sounds now use
the original sample path at each consumer. Both titles bind the
Mark ammunition cue and their own bacta voice sets. The Academy
equipment command owns the sex-specific sample selection previously
listed in Python. Physical ownership is independent of shader names,
scene selection and inventory behavior.

Combined installation produced 17 packs (7,907,149,600 bytes in
291.188 seconds) and reused all of them offline in 3.281 seconds.
Comparing against the preceding actor pass verified 151 removed WAV
copies against their replacement bytes, saving 13,550,426 bytes of
sample data. The scan still finds 172 exact matches among 178 non-media
WAVs (32,903,436 bytes, 39 ambiguous). Pit and Yavin1b exported
independently with 127 identical overlapping files and no conflicts.
See local retail-pack/20261225T213138.605977Z and
setup-recipes/20261225T213644.487383Z under .tmp/jkx. These checks
cover file resolution. Gameplay playback remains a qualification gate.

Q6 [retail sound banks](../jkx-presentation-source-inventory.md#q6-retail-sound-banks)
move the remaining interface, Force, hilt, creature, turret, targeting
and effect bindings into the native exporters. Campaign revision 8
and the affected scene revisions invalidate earlier path layouts.
Keep explicit networked shader names separate from their physical
sample dependencies.

Combined setup and offline reuse passed (17 packs, 7,889,390,015 bytes,
276.563 and 2.906 seconds respectively). Comparing against the preceding
equipment pass accounted for all 91 Outcast and 76 Academy WAV removals.
161 were byte-identical and six beam sparks preserved every PCM sample
through unsigned 8-bit to signed 16-bit expansion. Eleven duplicate
candidates remain (15,250,660 bytes). Pit and Yavin1b exported independently
in 32.021 and 78.199 seconds with 127 identical shared paths, zero conflicts.
Local evidence under `.tmp/jkx` is in `retail-pack/20261225T214559.703094Z`
and `setup-recipes/20261225T215054.603715Z`. In-game playback remains open.

Q6 [contact and crawl audio](../jkx-presentation-source-inventory.md#q6-contact-and-crawl-audio)
uses title media for both crawl recordings, the Force crystal and all
saber impacts. Campaign revision 9 owns each grouped bounce shader.
The shared campaign pack contains only the six disintegration assets.
During a two-title upgrade retain the previous shared audio while
the other campaign still lacks its title-local bank.

The combined installation passed with 17 packs (7,874,138,203 bytes,
348.282 seconds to install and 3.235 seconds for offline reuse).
All 11 retired samples matched their replacements byte for byte,
including both titles' copies of the shared recordings. All 8,435
Outcast and 13,204 Academy WAVs live in the four retail media volumes.
No other pack contains a WAV. Standalone Pit and Yavin1b passed
with 123 identical overlaps and zero conflicts. The loose crystal and
both contact banks were staged using the native converter. See local
`.tmp/jkx/retail-pack/20261225T215828.628089Z` and
`.tmp/jkx/setup-recipes/20261225T220019.622464Z`. The two-title
upgrade, reverse installation order, removal and live contact playback
remain release checks.

Q6 [rigid weapon pickups](../jkx-world-source-inventory.md#q6-rigid-weapon-pickups)
selects all three rack weapon GLMs from each title's winning PK3
members before scene export. The E-11 pickup and rack share the
retail-relative LWO. Keep the equipped animated meshes independent.

The combined parent fixture bound 19 Outcast and 20 Academy items.
Installation took 339.641 seconds and offline reuse 3.484 seconds
with 17 packs totaling 7,874,741,139 bytes. The six old pickup files
disappeared. Of the retained paths only the two E-11 declarations
changed CRC or size. See local
`.tmp/jkx/retail-pack/20261225T221224.437755Z`.

The standalone Outcast check initially lost the hall explosion bank.
The 26,041-byte rocket hit MP3 decodes to 285,740 bytes, which
exceeds the 256 KiB source cap. Compare decoded data within the
existing file's length while retaining the input cap and exact byte
check. Independent Pit passed in 33.054 seconds and the four-pack
Outcast campaign in 80.738 seconds. The E-11 mesh, both declarations,
rocket WAV and both sound banks match the installed hashes. Against
the separate interactive loose files, 67 paths matched and 34 differed.
Do not overwrite those files. See local
`.tmp/jkx/setup-recipes/20261225T222018.624969Z`.

The material pass exposed a deployable name lifetime bug. The
temporary formatting ring wrapped during surface export and changed
`detpack_ammo_md3_6` to `_md3_6_md3_6`. Hold the world, deployed and
pickup stems for the duration of their exports. The retail pack test
checks all five material tags emitted by the two pickup meshes and
their corresponding declarations. The first Q6 image build at
`.tmp/jkx/retail-pack/20261225T222655.478988Z` fails that regression.

Q6 [material stages](../jkx-mission-source-inventory.md#q6-material-stage-bindings)
resolve the actual winning PK3 image in the native exporter. Use its
verified title or shared media path directly. Keep path decisions out
of setup recipes. Generated tint, glow and reflection inputs retain
independent ownership. Campaign revision 11 invalidates old layouts.

Compared with the rack build, 982 declarations changed only their
image paths. All 2,083 changed references retained identical bytes.
Removing 1,206 numbered duplicates saved 186,210,394 bytes net across
17 packs (7,688,530,745 bytes). The first parent run published the
packs but lacked a verified startup log. An isolated offline restart
passed in 4.125 seconds. See local retail-pack runs
`20261225T223450.878372Z` and `20261225T224245.250967Z`.

Independent Outcast and Yavin reference exports covered five maps,
seven scripts and 2,027 models. The installed comparison counted
17,898 identical members, five merged declarations, 1,193 relocated
images and 976 checked binding changes. The independent scenes cover
fewer assets than the full installation. See local setup-recipes runs
`20261225T223749.415881Z` and `20261225T224308.320514Z`. Run these
separately from parent setup while they share the staged catalog.

Q6 [interface image ownership](../jkx-presentation-source-inventory.md#q6-interface-image-ownership)
binds selection screens, saber menus, Moves, portraits, campaign
previews, arena fonts, Classic stages and movement effects in native
code. The first run failed on a stale Outcast shadow requirement.
Catalog checks now require the consumer declaration and retain
direct levelshots. The loose checks still cover all 86 Outcast and
80 Academy arena outputs. Campaign revision 12 owns the new layout.

Combined setup took 310.0 seconds and offline reuse 2.938 seconds.
The 17 packs total 7,641,420,119 bytes, down 47,110,626 bytes from
revision 11. All 1,241 changed slots in 20 material files matched
their previous bytes and retained stage syntax. This removed 166
Outcast and 996 Academy textures, including all 512 selection copies.
No other member content changed. See local retail-pack run
`20261225T225627.388438Z`.

The independent five-map comparison accounted for 16,716 identical
members, five merged banks, 2,355 relocated images and 996 checked
bindings. Both Yavin archive hashes and all 9,793 Outcast member
hashes matched the previous standalone runs. The separate interactive
tree still has 34 differences and the independent Pit reference
still differs on two actor definitions. Neither was overwritten.
See setup-recipes runs `20261225T230158.615114Z` and
`20261225T230337.019324Z`.

Arena preview lookup and native export now use the retail levelshot
directories directly. Combined install and offline restart passed in
`.tmp/jkx/retail-pack/20261225T231133.506903Z`. The 17 packs total
7,639,222,930 bytes, down 2,197,189 bytes. All 19 Outcast and 23
Academy previews match the prior images byte for byte. No unrelated
member CRC changed.

The loose refresh verified existing HUD sounds against the native media
packs in an isolated profile. All 42 staged previews matched the packed
images. Both receipts verified (135 and 249 files), with no retired
preview entries. The closure fixture checks that a modified preview
stops publication before the original is removed.

Outcast Classic now binds 51 fixed stages directly and resolves the
16 shared candidates in native code. Run `20261225T232531.996419Z`
passed combined install and offline restart. The 17 packs total
7,638,752,011 bytes. Against the preview pass, 67 copies left and
one material file entered. All 64 Classic declarations kept their
stage settings and identical source images. Other member CRCs match.

The loose icon refresh now invokes the native HUD exporter. It staged
52 files, reused 16 installed images and published zero HUD changes on
repeat. All 67 loose images, both targeting declarations and their six
samples match the packs. Retain unowned legacy files in developer
installs. Classic checks passed for both layouts, 769 localized keys
in 15 languages and 88 Academy rectangles including the AT-ST.

The [Outcast datapad](../jkx-presentation-source-inventory.md#q6-outcast-datapad-art)
uses direct retail paths, existing inventory materials and three
native selection strips. Combined installation and offline reuse passed
in `20261225T233951.165891Z`. The 17 packs total 7,637,180,863 bytes.
All 32 former copies match their new image sources. Only the generated
strip material was added. Other member CRCs and strip stage settings
match the Classic HUD pass. The 8 MiB datapad bound admits the original
4,194,348-byte frame without increasing the other HUD read limits.
The isolated loose refresh staged 21 new files and zero on repeat.
Both retained layouts, seven item bindings, eleven Force images and
the selection strip settings passed the Classic and retained UI checks.

[Scene effects and interface images](../jkx-presentation-source-inventory.md#q6-scene-effect-images)
now consume installed media directly. Campaign revision 16 removed
102 Outcast and 93 Academy copies. Run `20261225T235054.540541Z`
built 17 packs totaling 7,633,891,870 bytes and reused them offline.

[Campaign effect bundles](../jkx-presentation-source-inventory.md#q6-campaign-effect-bundles)
now consume 21 media images in 34 stage slots. Campaign revision 17
removed 33 copies. The shared campaign bank now contains two declarations.
Combined run `20261226T000550.807823Z` installed 17 packs totaling
7,633,741,397 bytes and reused them offline. The five map source hashes
matched the previous pass. The Kejim core beam checks its material input
and no longer requires a separate texture in the installation recipe.
Six effect mappings passed fresh review. The [runner bindings](../jkx-world-source-inventory.md#q6-fixed-beam-input)
still need narrower resolution for five legacy whole-function targets.

The pack harness now records `image-copies.json` beside the sample
audit. It compared 426 generated image members and found 102 exact
matches (99 Outcast, three Academy) totaling 7,119,568 uncompressed
bytes. Verify the source path and conversion semantics before sharing.
Forty are used by tracked probe, turret, medium explosion and goggles
materials. Another 54 have generated material or definition consumers.
Check `blaster.def` with the generated Bryar icon consumer. Check
the three Classic weapon icons, Force puff and crystal, and the
three Academy saber materials against their tracked callers. Change
the native consumers to use the winning retail path. Do not add path
aliases to recipes.

Q6 [tracked materials](../jkx-presentation-source-inventory.md#q6-tracked-materials)
now resolve the 40 explosion, turret, probe and optics image copies
through the native converter. The loose comparison passed all 59
bindings. Combined install and offline restart passed in
`20261226T004849.645125Z`. The 17 packs shrank by 1,584,236 bytes.
The new audit found 62 exact copies among 386 generated images
(1,228,727 uncompressed bytes). Continue with the generated declaration
consumers and the tracked weapon, Force and saber stages listed above.
Keep the Academy-only mask gap separate from available retail inputs.
Keep genuine derivatives, custom namespaces and standalone
exports. Repeated generated reflection faces and Kejim light ramps
require separate ownership checks. Mounted rendering remains part
of Q9.

Q6 [weapon image bindings](../jkx-presentation-source-inventory.md#q6-weapon-image-bindings)
move the remaining arsenal, Force, icon and saber inputs to their retail
paths. Standalone recipes request native products and check outputs.
The combined install removed all 62 copies with byte-identical replacements.
The direct image audit now finds zero matches among 324 generated images.
Pit and Yavin1b passed standalone conversion. Continue Q6 with independent
model and material dependency ownership and the derivative checks above.

Q6 debris models now come from the winning `models/chunks/*.md3` tree
before campaign export. The native model writer keeps the full relative
path under the title. Scene definitions select the original metal, crate
and rock slots. Scaled, rotated, animated or remapped requests still need
their own binding checks. Verify all model tags and the Kejim and Yavin
bank consumers in the combined pack fixture.

The first debris run bound all 53 Outcast models and reused all 32
Kejim bank slots. Academy stopped while indexing the same shader files
again at `rock1_2.md3`. The [batch shader index](../jkx-world-source-inventory.md#q6-debris-model-ownership)
keeps the existing work and memory limits. The setup worker and planner
now use one model selector. The native graph fixture in
`.tmp/jkx/plans/20261226T011945.436376Z` verified 53 Outcast and 56
Academy setup models, the remaining model and animation load jobs,
53 common Yavin images and 1,453 shared image jobs across titles.

Combined run `.tmp/jkx/retail-pack/20261226T011908.796687Z` installed
43,225 members in 17 packs (7,631,617,907 bytes) in 485.109 seconds
and reopened offline in 2.906 seconds. The worker reused 32 Outcast and
64 Academy chunk bindings. All 64 existing meshes and their materials
matched the earlier packs byte for byte. Six additional meshes plus
their materials and image receipts came from the archives without a
scene request. Only the Kejim bank and four grate effects changed
existing contents, all by title qualification of the model path.
Keep map-object source eligibility, scene material sharing and generated
derivatives open. Check packed rendering in Q9.

Q6 [scenery model ownership](../jkx-world-source-inventory.md#q6-scenery-model-ownership)
now follows winning PK3 members. Verify the setup model graph and packed
animation frames for both titles. Keep unsupported shader combinations
with the native material planner, and check scene-specific derivatives
and mounted rendering separately.

Q6 scenery evidence under `.tmp/jkx/`:

- Combined export `q6-objects2` installed 45,673 members in 17 PK4s
  (7,640,221,900 bytes). All 43,225 prior member paths and CRCs survived.
  All 155 members transferred to model packs matched byte for byte.
  Kejim reused one scenery binding and the Yavin pair reused 45.
- The initial fixture missed ten Academy props using shaders outside
  the model directory. The corrected archive check verified 142 static
  and two animated Outcast models, 386 static and 15 animated Academy
  models, same-pack material tags and unchanged animation data. Five
  Outcast and 30 Academy props remain blocked by unsupported shader
  combinations. The known set lives only in the verification fixture.
- Final planner run `plans/20261226T014857.487156Z` verified MD3 image
  dependencies, GLM separation, 54 common Yavin images and 1,453 shared
  jobs. Release client and dedicated builds, native material fixtures
  and 14 archive tests passed. After the planner corrections the staged
  client reopened the existing packs offline in 3.015 seconds
  (`retail-pack/20261226T014840.998503Z`). No exact retail copies
  among 432 generated images. Repeat fresh installation and gameplay
  in Q9.

Q6 [reflection and highlight planning](../jkx-world-source-inventory.md#q6-scenery-reflections-and-highlights)
moved eleven Academy models into setup. The staged graph run in
`.tmp/jkx/plans/20261226T015537.604099Z` verified 21,842 Academy
setup jobs and 767 load jobs. Outcast retained 13,832 setup jobs
and 351 load jobs. The material handler revision changes the model
pack key. Check installed declarations and offline reuse separately.

Academy-only parent run `.tmp/jkx/retail-pack/20261226T015610.093961Z`
installed nine packs in 147.891 seconds and reopened offline in 2.797
seconds. The fixture verified 397 static and 15 animated scenery models,
the turret specular input and both additive cube declarations. All
2,081 previous Academy model pack members matched byte for byte. The
97 new members include eleven meshes and 42 cube faces. The five
Outcast and 19 Academy exceptions remain in the fixture pending native
support for the corresponding alpha, lighting and depth operations.
Check mounted rendering in Q9.

The same packs expose twelve Yavin effect pairs whose text matches
after replacing the scene stem. Check `ExportChunkBank` and its ten
`ExportRotorEffects` graphs through `def_chunks`, keeping arena particle
choices separate. Check `ExportBreath` and the two weather keys through
the Academy SP breath consumer. Preserve water eligibility at the scene.
Resolve names at native declaration and entity writers and compare the
generated tables, images and sound dependencies before sharing.

Q6 [title effect banks](../jkx-world-source-inventory.md#q6-title-effect-banks)
now bind the retail debris and Academy breath inputs before SP scene
selection. Native declaration writers and entity consumers agree on
the title paths. Loose editor and arena exports remain self-contained.
Rechecked eight mappings and 70 sharing endpoints, including the runner
frame flag and MP cue selection. Next check the Kejim emplacement model,
clips and effects through `Q3Emplaced` and `Q3EmplacedMap`. Keep actual
compiled surface geometry and placement-dependent data with their BSPs.

Combined run `20261226T020314.488526Z` produced 17 packs with 45,754
members in 304.422 seconds and reopened offline in 3.078 seconds.
The image audit found no exact retail copies among 474 generated images.
Independent exports `20261226T020859.314682Z` and
`20261226T021101.240076Z` passed the five-map comparison, including
2,027 models. The fixture normalizes effect identifiers in memory only.
All 45 former scene members matched the 29 title members, saving 38,080
uncompressed bytes. All five map texts matched after reversing those
references. The 14 archive cases and native material fixtures passed.
Mounted playback remains a Q9 check.

The common Outcast HUD requirements now include the goggles mask on
both Post and Pit. Academy gets its two interface button samples from
the arena text requirements once per recipe. Six catalog checks passed.

Q6 [mounted guns](../jkx-world-source-inventory.md#q6-mounted-gun-assets)
now export both SP chairs and the Academy E-Web from retail sources
before scene selection. The first combined run rejected Academy's PNG
because the mounted glow writer required a TGA header. The
[panel alpha check](../jkx-world-source-inventory.md#q6-mounted-panel-alpha)
now accepts the authored channel from either encoding. The default
Outcast chair job reuses the installed mesh and firing clip. The
standalone native job supplies all three default model files.

Combined install `20261226T023140.042744Z` produced 17 packs with
45,779 members. The initial check counted the damaged E-Web's idle
against the intact model. After separating the checks, retained run
`20261226T023646.996248Z` passed the five-map comparison and reopened
offline in 3.579 seconds. All 16 chair emission frames matched byte
for byte across titles. Outcast lost 20 redundant members and
33,659,189 uncompressed bytes. Including the two Academy guns, the
combined packs grew by 36,965 bytes on disk. Only Post's map text
changed among retained members, as expected for the new gun keys.
The 9,747-member standalone Outcast manifest from
`20261226T023716.511907Z` matched the pre-change export exactly.
Native BSP and material fixtures, 14 archive cases and six catalog
checks passed. Eleven mappings and fourteen sharing endpoints were
reviewed. Check mounted gameplay in Q9.

Q6 [ceiling turrets and static placements](../jkx-world-source-inventory.md#q6-ceiling-turrets-and-static-placements)
now bind both campaign turret families before BSP selection. Kejim
Post uses eleven existing retail models across 24 placements, including
three breakable gas tanks. Yavin1b entity 562 uses the title-owned
`models/jk3/map_objects/desert/rock.lwo` and retains its single frame.
Scaled derivatives remain separate. The native converter writes the
consumers directly. Do not use setup recipes to rename or copy assets
for obsolete paths.

Combined install `20261226T024813.217262Z` produced 45,726 members in
17 packs, down 53 entries and 92,553 bytes on disk. The first comparison
identified the default Outcast wreck's different normals. The installed
wreck matches the playable Post mesh exactly after reversing its two
material tags. The standalone wreck retains its own checked digest.
Both native fixtures and 14 archive cases passed. The staged client
`bcfec46b590a` and game module `27a9c20bd2e8` matched the linked build.
Retained run `20261226T025404.339349Z` passed the five-map comparison
with 56 relocated scenery members and reopened offline in 3.437 seconds.
Four mappings and six sharing reviews were refreshed. Q9 still needs
live turret and breakable checks.

Q6 [objective and monitor media](../jkx-mission-source-inventory.md#q6-objective-and-monitor-media)
bind the three security-code JPEGs and three Mon Mothma RoQs in the
native material writers. The media-copy audit now includes GUI images
and video stages. On the preceding Outcast packs it found 10,538 bytes
of images and 1,305,078 bytes of videos. The new Outcast packs remove
all six copies and change only four material declarations. No recipe
creates replacement paths. The net saving is 1,316,597 bytes on disk.

Combined parent run `20261226T025836.285723Z` installed 45,720 members
in 17 packs (7,639,892,119 bytes). The comparison covered five maps,
seven scripts, 2,027 models and the six relocated media. Offline startup
took 3.625 seconds. The expanded audit found zero duplicate retail
images, samples or videos in the campaign or map outputs. The client
`6c279e4b4073` and game module `6fc9665e1d6b` matched their linked builds.
Native BSP and material fixtures, 14 archive cases and the duplicate
audit fixture passed. The converter verified native cinematic decoding.
Standalone run `20261226T030438.800047Z` matched all 9,747 Outcast
member digests from `20261226T023716.511907Z`. The two known standalone
Pit versus campaign definition differences remain.
Check the monitor loops and objective images during Q9 gameplay.

Q6 [generated stages](../jkx-mission-source-inventory.md#q6-generated-stage-ownership)
share the sixteen installed chair phases in `assets_jkx3.pk4`. The two
1024 × 512 skin inputs use different encodings but decode to the same
RGBA pixels (`661b9588584f`). Each game retains its own diffuse binding.
When the other title is installed, check the existing shared stages
before publication. Older title-local phases remain until their own
title is refreshed. The shared pack moves to revision 5, campaign packs
to 25. Check upgrade, reverse order and removal in Q9.

The [projector fit](../jkx-world-source-inventory.md#q6-generated-projector-masks)
keeps 988 surface and 20 fixture declarations on Post. They use 497
and 16 XY masks respectively. The 1,008 independent Z ramps remain.
Installed reflection names include the retail image and projection
settings. Keep generated images separate when sampling differs.

Before grouping map packs, combined setup `20261226T031330.891154Z`
passed all five independent map comparisons and offline reopening.
Reflection cubes fell from 39 to 18. The Yavin pair shared one sky
and both campaigns shared one chair sequence. The 17 packs contained
45,077 members, down 643 entries and 22,083,509 bytes on disk.
The Release client `0e57d2891dee` and game module `83b184c1aaaa`
matched the staged files. Native material, BSP and archive cases passed.

#### Q7 mounted map compilation

The first offline Pit compile leaked from entity 1. Its PK4 held
`materials/jk2/pit.mtr`, but recursive declaration scans missed the
folder because the ZIP contained only file entries. The native filesystem
now lists immediate child folders from member paths, retaining the current
search and pure-pack filters. Repeating the compile with the same archives
sealed Pit and Pit2 without geometry changes or exceptions to leak checks.

The configured SP worker now reads the mounted map and dependencies,
including Pit's parent assets for Pit2. The compile key covers the mounted
map bytes, catalog recipe, scene packs and applicable title and shared
volume records. Setup remains the sole BSP export step. The worker checks
the recipe again before dmap and the parent validates the receipt and
distinct hashed PROC, CM and AAS32 entries before mounting the result.
Q8 owns startup verification of the full asset volumes.

With both source paths unavailable, first preparation and reuse took
7.375 / 2.984 seconds for Pit and 6.750 / 2.922 seconds for Pit2, including
Vulkan startup. Both PROC files and Pit2 CM matched the development
files byte for byte. All six compiled headers agreed on geometry CRC
`2185889249`. The older loose Pit CM and both AAS32 files differed in
bytes. Compare against freshly compiled equivalent inputs before claiming
collision or route equivalence.

Release grid packaging follows the full playable whitelist independently
of the three catalog recipes. The two-bounce fixture includes Post and
Pit2 and excludes experimental Base. The mounted map must still match
the packaged map digest. None of the five older development maps match
the current installer bytes. Pit and Pit2 add waypoint markers, Yavin1
has a different geometry CRC, and this comparison predates the Post fit.
Keep existing development bakes intact and qualify matching release grids
against the final export.

Run `tools/tests/jkx_retail_pack.py --parent --q4 <root> --profile <scratch>
--prepare jk2/pit jk2/pit2 jk3/yavin1 jk3/yavin1b` with a retained combined
test installation under the converter scratch root. To seed an empty
directory, supply both retail roots with `--outcast` and `--academy`.
The fixture points setup at absent sources, checks package timestamps,
compares worker receipts, manifests and output hashes and timestamps on
restart, and rejects a loose map copy, a leak file or mismatched geometry
headers. The staged Release client matched the link output (SHA-256
`d815e2f21acae086cab305d208df6ff575c291107dac4c21b8ea2948f319e0ed`).

| Offline Vulkan preparation | First process (s) | Repeat (s) | Reachable AAS32 areas |
|---|---:|---:|---:|
| Pit | 7.375 | 2.984 | 473 |
| Pit2 | 6.750 | 2.922 | 473 |
| Yavin1 | 126.234 | 3.015 | 16,469 |
| Yavin1b | 275.578 | 3.156 | 54,069 |

Both Yavin geometry CRCs differ from the historical loose files. These
measurements cover preparation and reuse, without entering gameplay.
#### Q7 Kejim Post lighting fit

The second version of the standalone Post converter runs two temporary
portal builds inside the scene overlay during setup. It registers the
generated materials, fits the surface lights against the first PROC and
uses the second PROC for fixture projections after the exit ramp changes.
Each pass checks the geometry CRC and preserves the script and entity
metadata byte for byte. Neither PROC enters the package.

An Outcast-only Vulkan setup took 133.187 seconds. The converter trimmed
192 volumes and refreshed 988 surface lights, including two on the mover.
Twelve source lights produced 20 fixture projectors. The package check
verified all 1,008 projected materials and 2,016 matching ramp images,
the standalone exit, dialogue, sight grid and waypoints. Offline preparation
took 34.328 seconds for the first compile with 7,471 reachable AAS32 areas
and 2.750 seconds for cache reuse. This fit generates the light sources.
Matching two-bounce release grids still require separate qualification.

The configured map picker now includes Post for Outcast installations.
The same build rejected the older unfitted combined installation before
dmap and reused the fitted Outcast-only scene twice (2.687 / 2.718 s).
The SP preflight checks the fixture report and both material files in
addition to the catalog outputs. Q8 handles automatic repair.

#### Q7 damaged inputs

Use the retained Outcast-only profile with `--prepare jk2/pit --negative`.
The Vulkan parent rejected a changed scene digest before compilation.
Replacing the PROC hash forced a fresh compile (6.094 s), as did replacing
the CM row with a second valid PROC row while preserving the record count
(6.219 s). Each repair produced a new receipt and one valid hash per
required file. The fixture restored its original checksum list and cache
generation and confirmed unchanged hashes and timestamps. It never writes
the PK4s. Q9 separately checks payload corruption with an unchanged ZIP
directory.

#### Q7 gameplay dependencies

The first installed gameplay pass reached Pit, Pit2 and both Yavin maps
with player and AAS probes. Kejim Post exposed stale Gonk shader names and
the generator pipe lost its ICARUS frame capability after conversion to a
world usable. Export the sounds under the names requested by the actor
definition and carry the frame flag alongside the end frame. The native
usable still initializes its shader parameters. The Outcast campaign
volume and Post scene change independently of the Academy packs.
The Release build and native RBSP fixtures passed. Recheck the regenerated
packs in gameplay before closing the finding.

The initial recipe fix for four missing punch sounds exposed duplicate
samples. Jaden, the animation bank and the impact shader now reference
the same `sound/jk3/weapons/melee/punchN.wav` media members. Native
conversion owns the impact effect and its bindings. The retail pack test
checks all three consumers and rejects the two obsolete sample paths.
Verify sound resolution again with the regenerated Academy volume.

The combined setup run under `.tmp/jkx/retail-pack/20261225T183202.460366Z/`
used staged client `9b70bc03cdc0` matching the Release build. Each of the
four samples occurred once in `assets_jk32_01.pk4`. All three declarations
referenced all four, and neither old sample layout remained. The Post
package check passed, including the generator frame flag. The exported
Gonk shader declares both `gonk_charge` and `gonk_death`.

Run `tools/tests/jkx_installed_gameplay.py --q4 <root> --profile <retained>
--maps jk2/pit jk2/pit2 jk2/kejim_post jk3/yavin1 jk3/yavin1b` after
offline preparation. The fixture checks actual filesystem reads for each
scene, script and compiler product. It probes the live player, navigation,
Tavion, Jan, Kejim objectives and Rosh and preserves per-map logs under
`.tmp/jkx/installed-gameplay/`. Package inspection alone does not qualify
these gameplay checks.

The combined offline run in `.tmp/jkx/installed-gameplay/20261225T190512.255510Z/`
passed all five maps with Vulkan client `4e93f7cb311a` and game module
`a93af8791ade`. The latter matched the linked JKX DLL. The filesystem
resolved the MAP and applicable scripts in the intended map PK4 and
the compiled outputs in the matching generation. All five maps had
nonempty AAS32 graphs and zero bad feature spans. The two Pits found
Tavion, Kejim handed the intro to Jan with both opening objectives active,
and Yavin1b found Rosh. No missing sound or invalid brush frame diagnostic
occurred. These probes establish entry and initial script state only.
Yavin1b's first prepare took 284.110 seconds and the offline repeat took
3.468 seconds including client startup.

#### Q7 packed and loose compilation

Run `tools/tests/jkx_scene_compile.py --q4 <root> --profile <retained>`
after preparing the selected maps. The fixture checks the installation
and compiled receipts, extracts unchanged members to disposable compiler
inputs, and invokes the staged Vulkan client with a separate write root.
It requires equal geometry CRCs and exact PROC, CM and AAS32 hashes.
Retain divergent PROC files and per-section diagnostics under
`.tmp/jkx/scene-compile/`.

The initial comparison agreed on all five collision files, all five
navigation files and both Pit PROCs. Kejim and both Yavin PROCs differed.
On Yavin1 the portal, node and shadow sections matched. The first
divergent patch had 650 versus 638 unique vertices across 1,830 indexes.
The same position on a colored patch carried different RGBA bytes.
Patch subdivision supplies only position, UV and normal. Copy those
fields into cleared triangles and use the native uncolored PROC alpha
before vertex sharing. Leave brush blend planes and inlined vertex
colors alone. The dmap handler and compiled cache are now version 2.
The rebuilt client `4e93f7cb311a` repeated the comparison in
`.tmp/jkx/scene-compile/20261225T190610.085427Z/summary.json`.
Pit, Pit2, Kejim Post, Yavin1 and Yavin1b matched on geometry CRC
and all 15 PROC, CM and AAS32 file hashes between loose and packed inputs.
#### Q7 lighting and map reuse

Before compilation, check the winning mounted files against the indexed
title and shared packages. Require the scene pack for map sources and
scene materials, including Pit's materials for Pit2. Check cast meshes,
clips and voice dependencies before invoking the worker. Validate the
geometry CRC across PROC, CM and AAS32 in the worker and check the
completion receipt in the parent after worker exit.

At first mount, validate the optional release index, map digest and grid
payload separately from the geometry key. A grid change reuses the
verified PROC, CM and navigation outputs in a pending generation.
Publish only after validation. A valid local bake wins over release
lighting. Use `jkxPrepareMap <name> bake` in a fresh process for a
two-bounce local bake without the interactive prompt. Package the prepared setup root using
[`--baked-maps`](../jkx-on-demand.md#building-and-staging).

Release client `e9509f8930a5` and game DLL `ace96b16eb69` matched the linked
outputs. The Vulkan batch in `.tmp/jkx/retail-pack/20261226T040434.448452Z`
used the Q6 combined setup with both Jedi sources unavailable. All 14
installed packs remained unchanged. Times include process startup.

| Map | First compile (s) | Reuse (s) |
|---|---:|---:|
| Pit | 8.094 | 3.703 |
| Pit2 | 8.343 | 3.562 |
| Kejim Post | 49.641 | 3.610 |
| Yavin1 | 128.719 | 3.610 |
| Yavin1b | 285.281 | 3.547 |

Run `tools/tests/jkx_retail_pack.py --parent --q4 <root> --profile <retained> --prepare jk2/pit --lighting`
to check release grid selection. Pit's two-bounce bake took 1,161.547 s.
The fixture packaged the verified local grid `9dc4416a89e7`, installed it
on cached geometry, reused it unchanged, rejected a different map digest,
reinstalled the matching grid and removed it when the archive disappeared.
The five cache cases took 3.48 to 3.85 s each with unchanged PROC, CM and
AAS32 hashes and no dmap rerun. The fixture restored the local bake.
This qualifies the grid selection path on Pit. Q9 still needs actual
release media checks for the other four maps.

#### Automatic installer verification

Maintain two small local records outside the generated archives.

- `jkx/installation.cfg` records the format version, installed titles,
  whitelist revision, converter versions and package ownership. Compare
  these with the running build's requirements to decide compatibility.
- `jkx/installation.sha256` records every installed converter-owned PK4 in
  standard `sha256sum` text format, one lowercase 64-digit hexadecimal digest,
  two spaces and a relative PK4 filename per line. Verify independently with
  `sha256sum -c installation.sha256` from the package directory.

Read both on every interactive launch before mounting converted content.
Use `idLexer` without includes or expansion. Preserve each digest as text,
including leading zeroes and digit-only hashes. Validate complete lines,
safe canonical names, case-insensitive uniqueness and exact membership
against the expected installed set. Exclude optional unbuilt jobs, writable
PBR caches and user files. Keep upstream engine verification independent.
Local checksums detect accidental changes and cannot authenticate a release.

Reuse the file identity checks in [FileSystem.cpp](../../../src/framework/FileSystem.cpp)
with a separate JKX cache sized for the installed list. The engine's verified
pack record currently holds 16 entries. Require the same expected digest,
path, size, timestamps, file identity, directory CRC digest and entry count
for a cache hit. Hash the entire PK4 on any uncertainty or forced verification.
Refresh the cache on a successful match. Stored ZIP CRCs alone cannot detect
damaged payloads. Deep verification should read each member to locate damage.

Continue silently when valid. On missing, corrupt or incompatible content,
automatically reopen the installer splash with the affected packages and
reason. Rebuild only failed or outdated packages and their affected dependents,
then verify again before resuming startup. Request original directories only
when reconstruction needs them. Never bless unknown files by regenerating
checksums from an unverified installation. Keep saves, settings, shared
assets and manual edits intact. Dedicated and hidden workers must report
failures without recursively launching setup.

#### Q8 verification and selective repair

Managed startup checks the two canonical records before mounting the
installed packs. The `compat` row for each title fingerprints conversion
handlers, bank formats and the playable whitelist. It excludes PBR and
dmap, which have separate caches. The normal client and map command-line
options use the same gate. Explicit developer filesystem roots remain
independent. Hidden configured runs record failures in
`installer/verification.log` and exit before mounting suspect packages.

Run `tools/tests/jkx_retail_pack.py --parent --profile <retained> --q4 <root> --verify-startup`.
Add `--repair-startup --outcast <base>` to repair a damaged map bank
with Academy offline. On a fresh empty fixture also pass `--academy <base>`.
The native worker re-evaluates the affected title's dependencies, skips
unchanged bank compression and retains modified originals by digest.
A full repair still incurs the cost of regenerating the title's scene
inputs. The published file count and work performed are different metrics.

The combined Vulkan batch in
`.tmp/jkx/retail-pack/20261226T044104.615040Z/summary.json` used Release
client `f037552d380c` and game DLL `adf745a55f61`. Setup took 317.375 s.
The offline restart took 3.547 s, warm verification 3.421 s and forced
rehashing 10.032 s including startup. All 14 packages hit the warm cache.
A changed shared payload with unchanged ZIP directory, size and mtime,
a missing shared bank, malformed sums, converter drift and both older and
newer record formats stopped before mounting. Restoring the inputs allowed
startup. Outcast map repair took 101.5 s, retained the modified original
`9097d1879352`, reproduced the original hash and preserved all 13 other
package identities and timestamps. The next restart took 3.563 s.

The final Release client `4a6cf4dc5937` and game DLL `312ea2083c03`
matched their linked artifacts. The retained profile in
`.tmp/jkx/retail-pack/20261226T045032.796334Z/` repeated verification
(3.562 s cached, 10.157 s forced), rejected an unlisted volume and
restored a missing checksum record without running the converter.
The deep check read all 14 archives. The B580 recommended SPAN at
66 ms per tile. An initial synthetic model in the save profile lost
precedence to the staged package. Repeating the optional probe with an
exclusive higher-priority test PK4 rejected the bad model and selected
original textures. This exercises failed inference setup on available
hardware. It does not measure a second GPU or a CPU-only machine.

The rebuilt `openq4-jkx-setup-progress-test` exercised SDL cancellation
and teardown for both games. Q9 owns interrupted publication and restart.
See [map preparation](#q7-lighting-and-map-reuse) for console and hidden
worker checks and [enhancement controls](../jkx-on-demand.md#enhancement-controls)
for the optional texture cache.

#### Q9 release qualification

The Windows packager now follows the engine's mandatory pack list, including
`pak3.pk4` and `zpak_english_awakening.pk4`. JKX omits the bulk Quake 4
loading screens and grids. See [release checks](../jkx-on-demand.md#building-and-staging)
for the ZIP audit and runtime prerequisites. In the retained two-title
installation, `sha256sum -c installation.sha256` accepted all 14 PK4s.
The four loose NetRadiant preview/profile checks passed. The staged editor
importer read four meshes each for the ceiling turret and chair, with
836 and 758 triangles respectively.

On 2026-12-26 the staged client `4a6cf4dc5937` and module `312ea2083c03`
matched the linked Release files. The ten `jkx_retail_pack.py --install`
steps in `20261226T045725.982132Z` passed both title orders, single-title
repeat installs, first removal and last removal. The two combined results
had identical checksums. Unchanged banks kept their timestamps. Each title
alone used eight PK4s including both shared banks and one map bank.

`--parent --upgrade-from` in `20261226T045735.945214Z` copied only the
current installation products to an isolated profile. A stale Academy
compatibility record and sealed interrupted publication triggered rollback
and regeneration of all 713 members of `maps_jk3.pk4`. The other 13 banks
kept their timestamps. All product hashes matched both clean installations.
The subsequent offline start took 8.359 seconds without rewriting the
products or installer receipt. Seeded checkpoint files and settings survived.
This tests recovery using the current format. It adds no legacy migration.

Packed gameplay exposed a nonrecursive engine sound scan. The module now
registers both [title sound folders](../jkx-systems-source-inventory.md#q9-title-sound-declarations)
without scanning the retail audio trees. Runs `20261226T055420.354296Z`
and `20261226T055510.887972Z` reproduced the missing debris shaders.
Run `20261226T055824.502547Z` passed on all five maps using the same banks.

Run `tools/tests/jkx_release_grids.py` against a retained isolated setup
profile. Wait for packaging to finish before `jkx_installed_gameplay.py
--capture --save-load --grids <grids.pk4>` temporarily replaces the
local lighting on disposable copies of each generation. The original
geometry, navigation and local bakes are restored after each map.

Grid batch `20261226T045329.513190Z` reused all five compiled scenes and
the verified Pit bake. The other four maps received two-bounce bakes.
The final staged Release client `cdf3d7649fae` and DLL `7b7499f30cdb`
matched the linked binaries. The offline 1280×720 Vulkan run checked file
origins, parsed materials, scene captures and navigation. All 69 lighting
chunks loaded, with all five grid hashes matching the release ZIP.

| Scene | Chunks | Live evidence |
|---|---:|---|
| Pit | 3 | Saved at Z 192.25, moved to 371.58 and restored 192.25 with Tavion present |
| Pit2 | 3 | Tavion and inherited Pit surface |
| Kejim Post | 42 | Opening skip, Jan and both initial objectives |
| Yavin1 | 12 | Script, player, tree and surface binding |
| Yavin1b | 9 | Rosh, grass model and ground material |

`jkx_kejim_packed.py` run `20261226T055944.126230Z` checked turret
health 100 → 95 → 0, broken glass losing collision, all three security
images and three looping monitor bindings. Each RoQ decoded a 256×512
frame. This does not verify a full loop on screen. Avoid live console
script injection in the save fixture. It registers a transient compilation
unit named `console` that cannot be reopened on restore.

The final 121,928,711-byte ZIP had 36 files, including 3 mandatory engine
packs and a project pack with 180 verified members. SHA-256
`01dc678e267f4a0c9f19f46785278887753b3cbbe36e5230e770023c63b879e2`.
The archive audit compared staged binaries and content in place. Live
checks used the single development runtime with isolated managed paths,
without extracting a second playable tree. No retail PK4s, local AI models
or player files were packaged. The 25 packaging and six map-list checks
passed. MP, other platforms and a clean-machine distribution test remain
outside this five-map gate.

#### PK3 inventory baseline

The native `jkxQ3Convert --title jk2 inventory "<retail base>"` command
also accepts `jk3`. It writes `reports/<title>_inventory.tsv` in the
writable game directory and refuses to replace an existing report. Each row
records the source archive, central directory ordinal, normalized path,
uncompressed bytes, type, planned disposition, reason and winning archive
and ordinal. The report follows [the selected archive order](#q2-archive-validation)
and ignores unrequested mods.

| Title | Retail archive numbers | File entries | Unique paths | Superseded entries |
|---|---|---:|---:|---:|
| Outcast | 0, 1, 2, 5 | 14,378 | 14,271 | 107 |
| Academy | 0, 1, 2, 3 | 22,789 | 22,761 | 28 |

The native counts match the earlier independent Steam archive spot check.
Academy's `assets3.pk3` replaces the CTF1, CTF2, CTF4 and CTF5 BSPs.
The Q2 index selected the same patched entries for asset and BSP lookup.

| Effective paths | Convert | Copy candidate | BSP awaiting whitelist | Excluded | Unsupported |
|---|---:|---:|---:|---:|---:|
| Outcast | 10,858 | 3,213 | 45 | 35 | 120 |
| Academy | 16,632 | 5,889 | 57 | 41 | 142 |

These are provisional plans from normalized names. The Q3 planner checks
payloads separately before publishing its report. Each game has
79 unsupported force-feedback files. Outcast has 41 EAX environments and
Academy has 58 plus five weather files. No unknown extensions remained
in these inputs. The inventory reads archive directories without extracting
or verifying member payloads.

Run [the isolated inventory check](../../../tools/build/inventory_jkx_pk3.py)
with one or both game roots and the same staged client and scratch root as
the benchmark. Reports, logs and summary hashes stay under
`.tmp/jkx/pk3-inventory/<run>/`.

```text
python tools/build/inventory_jkx_pk3.py --q4 "<Quake 4>" --outcast "<Jedi Outcast/GameData/base>" --academy "<Jedi Academy/GameData/base>"
```

Two isolated Vulkan worker runs on the staged Windows Release client
(`d4eecb099d99` SHA-256 prefix) produced identical TSV hashes and summary
records. The validator checked every winning reference, normalized path and
native count. Five inventory tests, five benchmark tests, twelve archive
tests and the native material fixtures passed. This qualifies inventory
generation only. The earlier BSP timings retain their original build identity.

#### BSP conversion benchmark

Run [the benchmark](../../../tools/build/benchmark_jkx_bsp.py) with the staged
`.install` client, an existing `.tmp/jkx/test-profiles/converter-export/`
scratch root and pre-extracted retail BSPs in `.tmp/jkx/` or specify
`--bsp-dir`. Supply either or both title roots. Kejim's campaign exporter
checks previously converted assets, so stage its dependencies first. The
benchmark copies those inputs from `.install/jkx/` before timing each run.

```text
python tools/build/benchmark_jkx_bsp.py --q4 "<Quake 4>" --outcast "<Jedi Outcast/GameData/base>" --academy "<Jedi Academy/GameData/base>" --runs 3
python tools/build/benchmark_jkx_bsp.py --q4 "<Quake 4>" --bsp-only --runs 3
```

Use `--map kejim_post`, `--map yavin1` or `--map yavin1b` to narrow the
run. For Q1 and subsequent refactors supply `--compare <prior-results.json>`
with one or more matching reports. The preflight checks the BSP, scene
options, retail archives and staged dependencies before launching a worker.
The comparison allows executable changes, records build identities and
rejects changed brush counts or output hashes. Compare timings separately.
Keep results and logs under `.tmp/jkx/bsp-benchmark/`. Time the native
`scene` command separately from process startup and shutdown. It includes
scene dependencies and light trimming. It excludes BSP extraction, subsequent
surface refresh, `dmap`, light baking, PK4 writing and PBR enhancement.

The `--bsp-only` command uses the native export path without a retail asset
root. It produces different geometry and dependencies. Treat it as a separate
baseline. Subtracting these timings cannot isolate material conversion cost.
Each sample uses a fresh hidden Vulkan worker with isolated outputs. The OS
file cache may be warm. Compare brush counts, module SHA-256 and map, entity
and (for campaign scenes) script hashes across repeats within each mode.
Review warnings in the JSON and full logs. Repeated hashes establish
reproducibility of those files only. Review scene completeness separately.

Local Q0 baseline, three samples per cell, median native command time.
SHA-256 prefixes identify the staged client `ece27c726591`, game module
`a93af8791ade` and corresponding retail `assets0.pk3` BSPs.

| Scene | BSP SHA-256 | BSP only | Campaign scene | Campaign brushes | Converter warnings per campaign run |
|---|---|---:|---:|---:|---:|
| Kejim Post | `7758dd300182` | 0.733 s | 73.582 s | 6,098 | 34 |
| Yavin1 | `d953735df25f` | 1.168 s | 44.307 s | 5,776 | 0 |
| Yavin1b | `bc1a632f2615` | 1.834 s | 43.093 s | 11,640 | 1 |

All six repeat groups matched the checked hashes and brush counts. The
Kejim fixture used 95 previously staged files. Reject the preliminary run
that omitted the first walkway. The corrected run verified its callbacks
and receivers but retained patrol voice, actor, script, door and effect
warnings. Both Kejim and Yavin1b reported an unavailable trigger sound
(`sound/world/electro`). These are isolated export observations.

The first campaign samples logged 200 scene shader exports on Kejim Post,
96 on Yavin1 and 65 on Yavin1b. Their last scene shader receipts arrived
34.85, 18.23 and 11.90 seconds into the respective jobs. Sound and MD3
receipts continued almost to the end of each run. Instrument archive reads,
material conversion, model export and reusable dependency hits separately
in Q1 before deciding which jobs to move to setup.

### Ownership migration

Use the projected [sharing reviews](../jkx-sourcemap.md#implementation-sharing) to guide placement across JK2SP, JK2MP, JK3SP and JK3MP in one game DLL. Keep the X campaign paused during this structural pass. Preserve its open outcomes and evidence.

Before moving code, use clangd-resolverator's `ROADMAP.md` DB0a–DB0d checks to establish reference build coverage. JKX tooling selects OpenJK CMake targets, reconstructs Raven JK2MP project commands and records original release contexts separately. Keep generated `compile_commands.json` files untracked. Use `builddir/compile_commands.json` for JKX and trace its four runtime variants independently of compiler profiles.

L0 has the DB10 storage handoff for 6,597 placements across 3,305 mappings. The [focused review](../jkx-sourcemap-qualification.md#focused-reconciliation) reconciled the 14 changed reverse anchors and the three inline targets. For L1–L7, attach the per-target diagnostic report to the comparison. Record missing contexts with an owner and next check before moving any affected decision.

| Stage | Work | Exit check |
|---|---|---|
| L0 ✓ | Compare physical folders and reviewed participants with `python tools/jkx/sourcemap.py --ownership`. | [Placement baseline](../jkx-sourcemap-qualification.md#placement-baseline) reconciles every dashboard column and separates repeated, mixed, irregular, external and unresolved targets. |
| L1 ✓ | Establish dependency rules for all nine scopes and audit direct includes. | [Dependency checks](../jkx-sourcemap-qualification.md#direct-include-dependencies) cover sibling imports, cycles, dispatcher boundaries and policy leaks. |
| L2 ✓ | Extract Academy decisions used in both modes into `jk3/`. Start with saber bindings and fighter controls. | [Saber binding](../jkx-saber-source-inventory.md#l2-academy-ownership) and [fighter control](../jkx-vehicle-source-inventory.md#l2-academy-ownership) preserve independent SP and MP consumers. [Qualification](../jkx-sourcemap-qualification.md#l2-placement-checks). |
| L3 ✓ | Isolate verified Outcast cross-mode decisions in `jk2/`. Review Classic HUD and footstep consumers first. | [Outcast dials, campaign strip and retained footstep predicate](../jkx-presentation-source-inventory.md#l3-outcast-ownership). [Qualification](../jkx-sourcemap-qualification.md#l3-placement-checks). |
| L4 ✓ | Correct shared `sp/` and `mp/` placement. Trace MP lightning and throw helpers and campaign pickup eligibility. | [Five disjoint imports retired](../jkx-sourcemap-qualification.md#l4-placement-checks). Title-specific targeting and knockdown rules remain at their callers. |
| L5 ✓ | Split mixed implementations by decision where a boundary improves maintenance. | [Howler, script playback and brush ownership](../jkx-sourcemap-qualification.md#l5-placement-checks) retain mixed dispatchers and document irregular participants. |
| L6 ✓ | Move verified shared subsystems to explicit `common/` in small mechanical commits. | [Three placement groups](../jkx-sourcemap-qualification.md#l6-placement-checks) cover 30 files and 88 relocated targets. Native SDK and converter files stay in place. |
| L7 ✓ | Compare the final placement report with L0 and reconcile outstanding bindings. | [Final comparison and grouped regressions](../jkx-sourcemap-qualification.md#l7-binding-review) cover four variants. All 12,087 references resolve. X remains paused. |

Use one coherent dependency group per batch. Trace all four paths with Git history and warm clangd-rslvr before extraction. Preserve existing behavior and stable IDs, update evidence and rebind affected targets in each stage. Follow [batched qualification](../jkx-sourcemap-qualification.md) including save, prediction and replication checks. Record blockers with an owner and next check. Changes in placement alone earn no implementation credit.

### Gameplay cleanup campaign

**CL0–CL11 reviewed under JKX-R05.** See [grouped results and outstanding checks](../jkx-cleanup-review.md#cl11-disposition). Preserve the [XC11 stopping point](../jkx-sourcemap-qualification.md#xc11-stopping-point), [deferred blockers](#deferred-blocker-review), failed remote boot clearance and unverified runs. Cleanup preserves gameplay, enhancements, saves and networking across JK2SP, JK2MP, JK3SP and JK3MP. The XC compatibility exception does not apply.

#### Cleanup baseline

CL0 reproduced the counts below with `python tools/jkx/sourcemap_cleanup.py --check-intake` against register revision 636. Omit the flag for subsequent deltas. The local `.tmp/sourcemap/cleanup.json` groups recorded targets by path, USR, kind and fingerprint and retains each block ID, target ordinal, symbol and original location. It measures registered sharing without refreshing fingerprints. Check every nested `checkLocation` group before treating shifted coordinates as the same statement. Warm clangd 23.1.7 confirmed one match each in `jkxNPC::Think` (2340), `AttackRanged` (991) and `jkxMount::FireVehicleWeapon` (2306) at the baseline. The include check passed with 3,137 imports and 632 review pairs.

At JKX `cb3a3c446a` and schema 6 `ce03115c53`, 1,149 of 1,504 tracked files under `src/game/jkx/` had mapped targets. **355 files need classification.** Of 13,878 target reviews, 3,807 were external. Grouping the JKX targets by resolved range and taking the union of participating variants gave the following intake.

| Placement | Ranges | Required disposition |
|---|---:|---|
| Exact | 3,439 | Regression controls. Check individual decisions when editing a mixed range. |
| Broader folder | 2,140 | Narrow exclusive policy where practical. Explain retained shared execution, mixed files and irregular combinations. |
| Outside folder scope | 233 | Trace 509 crossing reviews in 47 files. Move, split, correct stale evidence or justify each exception. |

Count original ranges separately from their replacements. Track new files and findings as deltas. A move, a split or a deleted binding cannot by itself close an item. Recompute from the pinned register and current Git tree without relying on local audit exports or old line numbers.

The audit found 10,020 named definitions. Rebuild duplicate leads from comment-free bodies of at least 30 tokens, matching fragments of at least 80 tokens and identifier-normalized bodies of at least 40 tokens. Record changes in parser coverage or sampling separately. These thresholds guide discovery only.

Start fixture review with `TraceSaberSweep`, `SpecialDamageWindow`, `ForwardSpecialMP` and `InfantryScoutJK3MP`. Check the `chargeMeUp` random draw and `legacy_crystal_scale` event before removing writes. Preserve formatted reads such as `enemyLaggedPos%d` and fixture keys such as `turret_shots` and `saber_rendered`.

#### CL1 discovery handoff

Schema 6 revision 637 adds `ResponseCue` and `HasNextCamera` to reverse discovery. Revision 638 preserves the 58 blocked and 117 inactive verdicts. The copyright pass reopened 165 consumer checks in 106 responsibilities. All 133 affected files matched the previously recorded hashes at `4d619c3fff` and differed only by copyright notices and adjacent blank lines. Consumer bindings were unchanged. The explicit dependency review left zero pending checks.

The [file review](../jkx-cleanup-review.md) accounts for 355/355 paths. Shared, SP and MP reviewers traced 156, 91 and 108 files respectively. The primary roles are 198 decision leads, 141 declarations and 16 support files. After two verified reverse additions, 43 files have some reverse evidence. Of the 198 decision leads, 165 lack even a reverse anchor. These file-level discovery records still require decision-level comparison before placement or credit.

Carry the leads with the owning batch. CL4 checks common weapon charge reconciliation. CL5 checks the campaign breakable interface used by Siege. CL6 checks the camera and dialogue consumers. CL7 checks inherited MP saber flight and route contracts. CL8 checks the Academy concussion weapon across modes. CL9 checks the remaining paths against original and current callers. Track all 233 crossings and 2,140 broader placements separately until disposition. No gameplay outcomes changed at intake.

#### Cleanup milestones

The [CL2 liveness review](../jkx-cleanup-review.md#cl2-liveness) covers both orphan methods, eleven test-only helpers and all 28 spawn keys. Retain the 24 keys with diagnostic, script, dynamic or retail state roles and the four redundant yet script-visible writes. CL3 retargeted the fixtures before removing the two methods and eleven helpers. The combat fixture now fails on an incorrect enemy rating instead of returning success.

CL3 built the Release game module and passed the saber sweep and combat policy fixtures both before and after pruning. Fresh resolver diagnostics found no errors in six checked translation units. The include baseline held. The focused review checks blade submission, moving sweeps, saber power and both typed arena item lookups against the retained XC11 evidence. These structural changes earn no new gameplay credit. Keep staged live regression checks for CL11.

The [CL4 duplicate review](../jkx-cleanup-review.md#cl4-duplicate-review) accounts for four exact pairs, fifteen fragments and six renamed pairs. CL4 shares powered ascent, weapon phase timing, charge acknowledgements and thrown contact sampling. The held MP ascent owner moved out of jk2mp. Keep the listed flight and bolt checks with CL6, initial event and sight checks with CL7, and beast, saber, Mark II, suppression and preview checks with CL8.

CL4 checked 31 mappings with fresh descriptors and retained the CL3 results elsewhere. Three added headers have direct bindings. Of 1,507 files, 1,152 have direct targets and 355 lack them. Of 5,814 JKX ranges, 3,442 match exactly, 2,140 have a broader owner and 232 cross scope. There are 508 crossing targets. The 40 held reviews retain their verdicts after constant substitutions and the ascent extraction. The Academy wall gravity check around 500 ms remains open. Release linked, both native combat policy and saber sweep fixtures passed, and the include review stayed at 632 pairs. Keep live checks for CL11.

[CL5 cross-mode ownership](../jkx-cleanup-review.md#cl5-cross-mode-owners) refreshed 141 mappings. The 94 resolved crossings include 69 planned ICARUS ranges, eight adjacent script ranges, 12 effect runner ranges, four presentation ranges and mounted damage. Across 5,818 JKX ranges, 138 still cross scope (260 targets in 38 files), 2,244 have broader placement and 3,436 match exactly. Mixed dispatch moved to common with guarded leaves still under review. Of 1,509 files, 1,153 have direct targets. The 356 without direct targets include the new declaration-only BreakableCallbacks.h. Keep the 355 intake records separate from that delta.

Release linked and the combat policy and RBSP fixtures passed, including mixed-title placement rejection. Seven fresh diagnostic runs found no errors. Structural comparison preserved event include order and native damage restoration. All 21 affected dependency reviews retained their verdicts. CL6 includes the shared flight and bolt checks. Keep CL7 event envelope and CL9 narrower import reviews, plus staged script, effect and vehicle scenarios for CL11.

[CL6 campaign and shared NPC decisions](../jkx-cleanup-review.md#cl6-campaign-and-shared-npc-decisions) refreshed 28 mappings. Both campaigns now share the mouse camera and glass trace. Probe and Sentry share bolt creation. Interrogator and Sentry share the flight adjustment with native fallback. Academy MP shares dialogue selection and retains server delivery. Of 5,824 ranges, 3,444 match exactly, 2,246 have broader placement and 134 cross scope (255 targets in 37 files). Direct targets cover 1,156 of 1,510 files. The 354 remaining files without direct targets include declarations and support code. Preserve the original 355-file intake.

Release linked. Combat policy and saber sweep fixtures passed, including zero through four glass panes and arena taunt selection. Ten translation units and the standalone flight include had no fresh diagnostic errors after adding its direct NPC dependency. The 48 affected dependency reviews retained their verdicts. CL11 still owns live hover, scripted takeover, view exit, sight and voice checks. CL7 takes the MP sight and event review.

[CL7 arena ownership](../jkx-cleanup-review.md#cl7-arena-ownership) reviewed 141 mappings and resolved 85 crossing ranges. These cover 32 route ranges, 16 shield, 18 bot personality and combat, six movement, six seeker, five pickup and two saber decisions. The shared CTF scan now has both title bindings. The active-cut jump predicate is Outcast-only. Of 5,835 JKX ranges, 3,540 match exactly, 2,246 have broader placement and 49 cross scope (109 targets in 27 files). Direct targets cover 1,163 of 1,515 files. Keep the 352 files without direct targets distinct from the original intake.

Release linked. Combat policy, saber sweep, Raven text and bot goal contracts passed. Fifteen warm translation-unit checks found no errors. Of 3,161 imports, 642 require review under the ownership policy. All 36 changed dependency reviews retained their verdicts. CL11 still owns live replay, CTF orders and lifts, equipment deployment, joining-client state and specialist sight. CL8 reviews the remaining title-spanning decisions.

[CL8 cross-mode title decisions](../jkx-cleanup-review.md#cl8-cross-mode-title-decisions) moved seven Academy files and split nine new owners. Of 5,844 JKX ranges, 3,553 match exactly, 2,255 have broader placement and 36 cross scope (86 targets in 19 files, down from 49 ranges). Direct bindings cover 1,172 of 1,524 files. The 352 without direct bindings remain separate from the original intake. CL9 starts with those 36 crossings before broader placements.

[CL9 variant placement](../jkx-cleanup-review.md#cl9-variant-placement) cleared all 86 crossing targets across 36 ranges. The 5,845 current JKX ranges comprise 3,855 exact and 1,990 broader placements. Direct bindings cover 1,196 of 1,561 files. CL10 reconciles the 365 current files without direct bindings against the original 355, including new split files and retained mixed owners. Source review and fixtures passed. CL11 retains grouped gameplay qualification.

[CL10 reconciliation](../jkx-cleanup-review.md#cl10-reconciliation) traced all 5,812 baseline ranges and checked 56 additional ranges. Of 5,866 current ranges, 3,873 are exact and 1,993 broader with zero crossings. Of 1,561 files, 1,207 have direct bindings. The 354 remaining files include 351 original paths and three declaration headers. Retain the documented clone and script-key exceptions. CL11 must check the final staged binaries and runtime paths separately.

The focused review checked 56 symbols across 83 mappings and retained all 23 affected dependency verdicts. Release linked, 17 warm translation units had no errors and the saber sweep, combat policy and Raven text fixtures passed. The include audit records 645 review pairs among 3,176 imports. The timing comparison against ffadf884e9 found no saber power differences. CL11 retains live qualification.

CL11 added the missing SP seat input reset and mapped its restore callback at database revision 667. Grouped Vulkan checks reached both campaigns and arenas. Retain the [zero-warmup restart failure](../jkx-sourcemap-qualification.md#cl11-restart-dependency) under multiplayer lifecycle. The final review used a focused delta over CL10 after the user stopped the full scan.

| Stage | Requires | Work and exit check |
|---|---|---|
| CL0 | Audit baseline | Reproduce the file difference and placement counts from tracked paths and schema 6 descriptors. Key findings by path, symbol, block and target where available. Record drift, prior checks and owners. Capture the include baseline with `python tools/jkx/ownership_includes.py --check`. |
| CL1 | CL0 | Review all 355 files in shared, SP and MP groups. Trace definitions, headers, inline includes, native hooks and generated registrations. Classify decisions, supporting code, declarations, exclusions and unresolved dependencies. Bind missing decisions or open explicit discovery records. Recheck mixed mapped files before moving them. |
| CL2 | CL1 | Audit liveness before moving code. Trace the two unused MP methods, eleven test-only helpers and 28 literal spawn-key leads through Git history, resolver references, events, scripts, content, fixtures and dynamic keys. Give each a retain, retarget, remove or blocked verdict with evidence. |
| CL3 | CL2 | Retarget obsolete sweep, damage-window, forward-special and infantry-scout fixtures to active production paths first. Then prune proven orphans including `HasForcePowersJK3MP` and `ArenaItemSlot` if still unused. Preserve random draws, diagnostics and observable script state. Confirm retained tests exercise live decisions. |
| CL4 | CL3 | Compare the four exact body pairs, 15 repeated fragments and six renamed-body leads against retail decisions and current callers. Extract verified common weapon raise/lower timing and Force ascent math. Preserve weapon hooks, charge cancellation, jump coasting, prediction caps and title-specific wall checks. Compare fixed input traces before and after extraction. |
| CL5 | CL4 | Correct cross-mode ownership first. Review ICARUS AffectEvents, PropertyEvents and VariableEvents (69 crossing ranges), effect runners (12) and mounted damage. Keep both campaign callers and Academy MP server authority intact. Verify JK2MP rejection, event order and damage restoration. |
| CL6 | CL5 | Consolidate shared SP line-of-sight through breakable glass, Interrogator and Sentry flight, and both campaigns’ mouse camera. Preserve caller-specific target samples, native flight fallback and possession exit. Check zero through four panes, hover and scripted takeover. |
| CL7 | CL5 | Consolidate MP route traversal (32 crossings), portable shields (16), bot personality, seeker and movement helpers. Separate Academy mover, CTF and Force exceptions. Verify both arena callers, replay, roster and equipment restrictions. CL6 and CL7 can proceed independently after CL5. |
| CL8 | CL6, CL7 | Review JK2 and JK3 cross-mode owners before variant leaves. Share verified Academy beast throw vectors, kata mapping and saber menu dispatch. Preserve divergent damage windows and input gates. Review suppression math and preview lighting by actual callers. Keep JKX RmlUi generation separate from stock UI. |
| CL9 | CL8 | Place remaining title and mode exceptions, including Academy SP bomb behavior and Academy MP grip and hilt policy. Review all residual crossings and broad placements by related decision group. Retain justified mixed owners. Check includes, cycles, dispatch and native registrations after moves. |
| CL10 | CL9 | Reconcile the original file, range, clone and liveness queues against current bindings and newly discovered callers. Resolve stale or orphaned targets, rerun affected dependency checks and refresh the dashboard. Account for each retained exception and every new delta. |
| CL11 | CL10 | Run campaign-close validation and grouped Vulkan regressions in the matching staged runtime. Compare both campaigns and arenas for affected behavior, save continuation and prediction. Report retained differences, regressions, blocked checks and runtime evidence separately from cleanup counts. |

#### Cleanup acceptance

- At each handoff report reviewed versus remaining original files, crossing ranges, broad placements, duplicate groups and liveness leads separately. Retain the old-to-new binding trail and give each unresolved item a dependency, owner and next observable check.
- Require evidence for each disposition. A clean include graph cannot prove ownership. A test-only helper may be a valid reference implementation. A literal key may have a formatted reader or a runtime fixture consumer.
- Follow [batched qualification](../jkx-sourcemap-qualification.md). Keep generated queues local and durable findings in the register and owning crosswalks. Complete cleanup when every intake item and delta has a verified disposition or explicit blocker, with no unexplained loss of coverage or new unreviewed crossings. Preserve failed checks as open findings.

### Common-first campaigns

Use the [CL0–CL11 disposition](../jkx-cleanup-review.md#cl11-disposition) alongside the [XC11 stopping point](#completion-campaign). Preserve the [ownership migration](#ownership-migration) and [UI separation](#ui-separation-campaign) boundaries. Carry forward dependencies and qualification gates from the [four campaigns after Jedi AI](#four-campaigns-after-jedi-ai), [Saber](#saber-configuration-and-combat), [common NPC behavior](#common-npc-behavior), [specialist NPCs](#specialist-npcs) and [Jedi AI](#jedi-ai). Use the [dashboard](../jkx-sourcemap.md#implementation-sharing) to identify existing shared execution. For gaps, compare pinned Raven decisions, OpenJK changes and current JKX callers across all applicable variants. Document a proposed owner in the crosswalk until the decision executes in JKX. Only observed targets enter the sharing counts.

Within each campaign, follow this order where applicable.

1. Trace native Q4 and mixed Q4/JKX decisions through their consumers. Retain native equivalents and isolate the missing policy.
2. Complete verified common decisions across all four variants.
3. Complete shared SP and shared MP decisions. These can proceed independently when their prerequisites are satisfied.
4. Address rules shared across modes within one title and other verified combinations. Finish variant-specific exceptions through runtime dispatch.
5. Qualify affected paths together, reconcile changed blocks and callers, and refresh the dashboard. Report implementation, sharing and live evidence independently.

Prioritize dependencies and observable defects within each pass. Bring a blocking rule forward when needed and record its owner. Keep save/restore, prediction, authority, presentation and regression coverage alongside the behavior they serve. Follow [batched qualification](../jkx-sourcemap-qualification.md) and preserve separate structural and gameplay commits.

| Order | Phase | Campaign | Dependency or observable checkpoint |
|---:|---|---|---|
| 1 | Execution | Entity lifecycle, timers and persistence | Only the state needed to initialize, reset and restore actors |
| 2 | Execution | Player identity and skeletal bindings | Replace models and rebind equipment without stale handles |
| 3 | Execution | Animation execution and interruption | Channel ownership, events, holds and recovery |
| 4 | Execution | Input and prediction foundations | Command order, replay and authority boundaries before movement changes |
| 5 | Execution | Movement and environment | Ground, air, water, collision and locomotion under equivalent inputs |
| 6 | Mechanics | Damage, armor, knockback and recovery | Resolve hits against actor state and movement |
| 7 | Mechanics | World interaction and inventory | Touch, use, pickup eligibility and item ownership |
| 8 | Mechanics | Weapons and projectiles | Firing, ammunition, impacts and remote presentation |
| 9 | Mechanics | Force powers | Activation, costs, sustained effects, targeting and counters |
| 10 | Mechanics | Saber configuration and combat | Bindings, transitions, contacts, defense and locks |
| 11 | Mechanics | Advanced acrobatics and combat restrictions | Combine movement with Force costs, saber state and interruptions |
| 12 | Autonomous actors | Common NPC behavior | Perception, navigation, dispatch and combat requests |
| 13 | Autonomous actors | Specialists and creatures | Actor overrides, linked states and victim release |
| 14 | Autonomous actors | Jedi AI | Trace tactical requests through Force and saber acceptance |
| 15 | [Foundations](#foundations) | Game systems G0–G4 | Lifetime, timing and command authority |
| 16 | Foundations | Networking R0–R5 | Admission, snapshots, replay and remote ownership |
| 17 | [Gameplay](#gameplay) | Vehicles V0–V10 | Rider handoff, pilot decisions and damage recovery |
| 18 | Gameplay | Mission scripting M0–M13 | Tasks, cinematics, objectives and transitions through required actors |
| 19 | [Multiplayer](#multiplayer) | Game modes D0–D10 | Match rules, teams, objectives and round transitions |
| 20 | Multiplayer | Bots B0–B6 | Authoritative player commands under the applicable match rules |
| 21 | [Presentation](#presentation) | Client feedback and interface H0–H25 | World, cameras, audio, effects, HUD and menus |
| 22 | Completion | Integrated qualification H26 | Recheck dependent variants, transitions and regressions against staged builds |

Bring forward only the prerequisite needed to exercise a blocked path. Record it against its original milestone and recheck the consuming path when it becomes available.

### World, weapons and Force campaigns

Follow steps 7–9 in order across JK2SP, JK2MP, JK3SP and JK3MP. Build on the [player checks](../jkx-player-source-inventory.md#integrated-player-checks-at-35cb38c35) and [combat checks](../jkx-combat-source-inventory.md#combat-qualification-december-2026). Reuse command processing, animation channels, native collision, damage, scoring and death handling. Reopen their outstanding outcomes when the required producer becomes available.

At `02cb93445` the [register](../../../tools/jkx/sourcemap-db/) contains **661 partial or missing outcomes** in these three subsystems. Each outcome counts once per applicable variant here. The README weights progress by responsibility. Inactive paths stay visible separately.

| Campaign and crosswalk | Responsibilities | Implemented | Partial | Missing | Inactive |
|---|---:|---:|---:|---:|---:|
| [W · World entities](../jkx-world-source-inventory.md) | 144 | 52 | 100 | 291 | 3 |
| [A · Weapons and inventory](../jkx-weapon-source-inventory.md) | 92 | 122 | 137 | 42 | 4 |
| [F · Force powers](../jkx-force-source-inventory.md) | 32 | 42 | 65 | 26 | 0 |

Use the IDs below as entry points. At intake assign every unfinished outcome in the subsystem to a batch, including title and mode exceptions. At close compare the same IDs to intake and list new discoveries separately. Each applicable outcome needs an implementation or a documented dependency, responsible owner and reproducible acceptance check. A percentage alone cannot close a campaign.

#### World entities

Start with one complete interaction. Spawn a usable entity, activate it through normal input, then follow a released item until it settles. World owns placement, motion and activation. Weapons owns eligibility, grants and inventory. Combat decides when a dying actor releases equipment.

| Batch | Register entry points and scope | Acceptance |
|---|---|---|
| W0 | `world.spawn`, `world.activation-state`, `world.hull-clearance` | Check spawn filters, initial visibility, contents and occupancy on spawn, reset and restore. |
| W1 | `world.use-trace`, `world.swept-triggers`, buttons, delays and target chains | Reject blocked use. Preserve activator identity, order, repeat gates and one event per eligible touch. |
| W2 | `world.item-launch`, `world.dropped-item-motion`, loose objects and weapon toss | Trace launch, support, collision, no-drop rejection and expiry. Recheck all four `combat.death-drops` paths. |
| W3 | `world.binary-mover`, doors, platforms, trains and synchronized movers | Test locks, obstruction, reversal, rider displacement and NPC passage. |
| W4 | `world.breakable-brush`, models, glass, damage boxes and explosive objects | Check damage eligibility, collision removal, splash and exactly one target activation. |
| W5 | `world.health-station`, shields, ammunition, racks, keys and dispensers | Check capacity, depletion, reuse and access. Trace missing grants to A1 and A7. |
| W6 | `world.skeletal-turret`, emplacements, automated weapons and destruction | Check acquisition, aim, fire and wreck selection. Reopen Academy MP `combat.object-destruction` with a turbo G2 turret. |
| W7 | `world.hurt-trigger`, jump pads, teleporters, gravity and environmental hazards | Check entry, sustained effects, destination clearance and exit cleanup. |
| W8 | `world.script-occupancy`, remaining authored machinery, effects and variant exceptions | Compare authored target chains with native converter output. Check the [remaining World dependencies](../jkx-world-source-inventory.md#w8-world-dependency-ledger) by producer and variant. |
| W9 | Persistence and four-variant qualification | Restore during a delayed activation, moving platform and item flight. Check authoritative ownership, late joins and reset. [Recorded runs and intake comparison](../jkx-world-source-inventory.md#w9-live-qualification). |

#### Weapons and inventory A0–A9

[Intake assignments](../jkx-weapon-source-inventory.md#weapons-campaign-intake-at-08102e0e3) cover all 174 unfinished outcomes. Use W1–W2 to exercise pickups and drops, W4 for impacts and W5–W6 for stations and mounted attacks. Keep each shared projectile's simulation and presentation under their existing owners.

| Batch | Register entry points and scope | Acceptance |
|---|---|---|
| A0 | `weapon.item-definitions`, ammunition, fire definitions and slot eligibility | Resolve retail identifiers, quantities and allowed slots independently for each variant. |
| A1 | `weapon.pickup-touch`, grants, limits and respawn | Check full and empty inventories, contested pickups, denial and one authoritative grant. |
| A2 | `weapon.switch`, depletion, charging and fire windows | Replay switch, interruption and release at boundary frames. Recheck `player.channel-holds`. |
| A3 | `weapon.muzzle`, bolt launch, trajectory, interception and impact | Trace one shot from command to impact, hit credit and remote feedback without duplicate effects. |
| A4 | `weapon.bryar`, blasters, bowcaster, disruptor and DEMP2 | Compare primary and alternate fire, ammunition, spread, charge and scope timing. |
| A5 | `weapon.detpack`, rockets, thermals, mines and flechettes | Check attachment, fuse, proximity, splash, owner death and cleanup. |
| A6 | `weapon.academy-melee`, specialist attacks and Academy MP arsenal | Check reach, contact timing and missing slots. Revisit `combat.siege-heavy-melee` only with a real class grant and damage consumer. |
| A7 | `weapon.mp-holdable-grant`, campaign equipment, deployables and timed powerups | Check activation, consumption, interruption and expiry. Recheck `player.jetpack-pose` and Siege dispenser cues in `player.hazard-loop` with W5. |
| A8 | `weapon.npc-fire`, NPC charge, emplaced and mounted attacks | Exercise aim and accepted attacks through the actual owner. Leave tactical selection with NPC and vehicle AI. |
| A9 | `weapon.pull-disarm`, death drops and integrated qualification | Follow equipment from pickup through use, disarm or death and reacquisition. Recheck save/load, respawn and rejected prediction. |

#### Force powers F0–F9

Build on W2 object motion, A9 equipment transfer and Combat's damage and immunity paths. Separate power selection from execution so later Jedi AI and bots can issue the same requests as players.

| Batch | Register entry points and scope | Acceptance |
|---|---|---|
| F0 | `force.initial`, ranks, alignment, presets and MP validation | Check legal allocations, rejected requests and independent campaign progression. |
| F1 | `force.eligibility`, dispatch, buttons, lifecycle and reserves | Check press, hold, release, cost, regeneration and cooldown boundaries with command replay. |
| F2 | `force.counter`, visibility, target selection and immunities | Check obstruction, protected targets, counters and loss of a sustained target. |
| F3 | `force.throw`, Push, Pull and disarming | Verify impulse, object motion and weapon transfer exactly once, including rejected targets. |
| F4 | `force.charged-jump`, Speed and movement restrictions | Reopen `player.force-jump` and `player.speed-modifiers`. Compare ascent, expenditure, interruption and landing. |
| F5 | `force.grip`, Lightning and Drain | Check acquisition, tick timing, damage, transfer, interruption and release on death. |
| F6 | `force.heal`, Protect, Absorb, Rage and Sight | Compare resource caps, damage modifiers, reveals and recovery after restore. |
| F7 | `force.trick`, team recipients, scaling and mode exceptions | Verify concealment, eligibility and distribution with multiple recipients under server authority. |
| F8 | `force.cast-glow`, selection, poses and equipment conflicts | Check interruption during weapon changes, saber actions and cinematic takeover. Release channels and effects together. |
| F9 | Persistence, prediction and four-variant qualification | Save during sustained powers and replay rejected commands. Verify resources, affected actors and remote effects after recovery. |

#### Qualification and handoff

Follow [batched qualification](../jkx-sourcemap-qualification.md). Compile each implementation stage, run focused fixtures at batch boundaries and group live checks at W9, A9 and F9. Use Kejim Post and Yavin1b for interactions, Pit or Pit2 for controlled combat, and FFA Raven and Academy FFA2 for prediction and remote state. Add a team or Siege fixture where the producer requires it. Record the build, inputs and observed outcomes in the owning crosswalk and refresh the dashboard.

Carry unresolved hilt drops into S8 and missing Siege grants into class and loadout work. The [private duel trials](../jkx-modes-source-inventory.md#private-duel-qualification) established countdown and draw timing. S9 must follow the encounter through damage and termination.

### Saber, NPC and Jedi AI campaigns

These three subsystems cover steps 10–14. Recheck advanced acrobatics and combat restrictions in S4 and S9, then let NPCs and Jedi request the same verified actions. Keep common behavior and specialists in one NPC campaign with separate qualification at N9 and N19.

At `82615e790` the [register](../../../tools/jkx/sourcemap-db/) contains **422 responsibilities and 850 partial or missing outcomes** in these subsystems. Each outcome counts once per applicable variant. The [GitHub README](../../../.github/README.md) weights responsibilities separately. Neither measure establishes live verification.

| Campaign and crosswalk | Responsibilities | Partial | Missing | JK2SP left | JK2MP left | JK3SP left | JK3MP left | Total left |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [S · Saber](../jkx-saber-source-inventory.md) | 126 | 198 | 75 | 24 | 41 | 93 | 115 | 273 |
| [N · NPCs](../jkx-npc-source-inventory.md) | 242 | 162 | 328 | 119 | 2 | 181 | 188 | 490 |
| [J · Jedi AI](../jkx-jedi-source-inventory.md) | 54 | 36 | 51 | 5 | 1 | 35 | 46 | 87 |
| **Total** | **422** | **396** | **454** | **148** | **44** | **309** | **349** | **850** |

At intake, assign every partial or missing variant outcome to a milestone by stable ID. The examples below identify starting points. Check scope and consumers before extending SP behavior into MP. Retain inactive findings and track new discoveries separately. At each handoff, compare the same IDs against intake. Each remaining dependency needs a source condition, owner, affected variants, observable consequence and reproducible check.

#### Saber configuration and combat

Use the existing saber controller for move execution. Preserve native collision and animation, enhanced blades and shared projectile presentation. Separate predicted requests from authoritative contacts, damage and equipment transfers.

| ID | Scope | Acceptance |
|---|---|---|
| S0 | Definitions, hilt ownership and configuration | Trace `saber.profile-parse` and `saber.mp-loadout` through spawn, replacement, save and respawn. Reject invalid configurations without losing equipment. |
| S1 | Activation, blade length and bindings | Resolve each active blade from its hilt. Reset `saber.blade-history` on model changes without introducing a phantom sweep. |
| S2 | Stance, style cycling and restrictions | Choose an allowed style after equipment changes, including Academy single, dual and staff configurations. Restore the same style after reload. |
| S3 | Directional attacks, transitions and chains | Replay directional input through `saber.chain-link`, attack windows and recovery. Check interrupted and rejected moves. |
| S4 | Specials, kicks, kata and advanced acrobatics | Reopen dependent Player movement outcomes. Check clearance, Force costs, rolls, flips, jump attacks and channel release on interruption. |
| S5 | Sweeps, penetration and damage | Trace `saber.contact` through ordered hits, accumulated damage and reaction timing. Verify independent blades and prevent replayed damage. |
| S6 | Blocking, parries, deflection and broken guards | Check direction, timing and deliberate openings against blades and missiles. Distinguish defense requests from confirmed contacts. |
| S7 | Locks, pressure and finishing reactions | Both participants agree on entry, poses, pressure, release and interruption, including death and disconnect. |
| S8 | Throw, interception, disarm and recovery | Follow a hilt from launch to catch, drop or reacquisition. Close A9 ownership gaps and check `saber.flight-reflect` against remote projectiles. |
| S9 | Presentation, persistence and prediction | Qualify held and thrown blades, mid-action saves, replay rejection and remote effects. Finish private duels through damage, victory, simultaneous death, abandonment, spectators and third-party interference. |

[S9 qualification](../jkx-saber-source-inventory.md#s9-campaign-qualification) records 267 of 273 intake outcomes implemented, with both Academy variants awaiting wrist sockets, creature splash exclusions and menu previews. Carry creature eligibility into N10. Live samples and unverified cases are listed separately.

[S1 wrist equipment](../jkx-saber-source-inventory.md#s1-wrist-equipment-and-return) closes both Academy equipment outcomes at source level. Menu previews remain separate.

[S9 creature splash](../jkx-saber-source-inventory.md#s9-creature-capture-and-splash) resolves both capture exclusions at source level. [N9 recovery](../jkx-npc-source-inventory.md#n9-arena-throw-recovery) tracks the outstanding replicated throw and get-up checks.

[S9 arena previews](../jkx-saber-source-inventory.md#s9-academy-arena-saber-editor) and [Academy Moves](../jkx-presentation-source-inventory.md#academy-moves-demonstrations) cover pending multiplayer hilts and the single-player datapad. The [SP chooser](../jkx-saber-source-inventory.md#s9-academy-campaign-saber-chooser) previews standalone hilts as in the original menu. Yavin1b covers cancellation and reopening. The Moves page owns the character demonstration.

#### Common NPC behavior

[N0 initialization](../jkx-npc-source-inventory.md#n0-actor-initialization), [N1 perception](../jkx-npc-source-inventory.md#n1-perception-and-alerts) and [N2 navigation](../jkx-npc-source-inventory.md#n2-goals-routing-and-steering) cover 82 of 83 intake outcomes at source level. [Random crew](../jkx-npc-source-inventory.md#n0-random-crew-asset-recheck) lacks original Outcast model parts. [Academy MP patrol](../jkx-npc-source-inventory.md#n1-arena-infantry-recognition) and [humanoid gaze](../jkx-npc-source-inventory.md#n1-humanoid-look-ownership) now use N18 infantry. Two Vulkan clients matched combat targets. Recheck repeated use through enemy acquisition separately. Five native suites passed. Keep the N9 Vulkan checks open for server actor creation, route selection and replication.

[N3 movement and traversal](../jkx-npc-source-inventory.md#n3-movement-and-traversal) closes 15 of 20 intake outcomes at source. Keep three foot-contact checks open. [Arena gait and chase jumps](../jkx-npc-source-inventory.md#n3-arena-gait-and-chase-jumps) remain partial pending direct movement and guide stride checks. The [N3 to N5 fixture batch](../jkx-npc-source-inventory.md#n3-to-n5-fixture-batch) passed all five native programs. Group live checks at N9.

[N4 investigation, patrol and pursuit](../jkx-npc-source-inventory.md#n4-investigation-patrol-and-pursuit) implements 19 of 29 intake outcomes at source. One campaign reload outcome is inactive in Academy MP. Nine require arena script, infantry or specialist dispatch.

[N5 positioning, weapon choice and firing](../jkx-npc-source-inventory.md#n5-positioning-weapon-choice-and-firing) implements 14 of 28 intake outcomes. Three held-input branches are inactive. Three partial cases depend on N10 and N15, and eight missing arena cases need weapon-bearing NPC or script dispatch.

[N6 squads, formations and reservations](../jkx-npc-source-inventory.md#n6-squads-formations-and-reservations) implements the five open SP outcomes at source. The seven Academy MP outcomes require armed enemy infantry profiles and server dispatch. The [N6-N8 fixture batch](../jkx-npc-source-inventory.md#n6-n8-grouped-qualification) passed. See [N9 live results](../jkx-npc-source-inventory.md#n9-grouped-qualification) for the generator squad.

[N7 following and scripted routing](../jkx-npc-source-inventory.md#n7-following-and-scripted-routing) implements four campaign outcomes and the active Academy MP navigation branch. Legacy aerial routing depends on N12. Three leader outcomes need arena follower dispatch.

[N8 pain and recovery](../jkx-npc-source-inventory.md#n8-pain-and-recovery) closes six of 14 intake outcomes at source. Four partial outcomes depend on missing voice media, actor profiles or arena script support. Four require armed Academy MP infantry dispatch. N9 owns common NPC qualification.

[N9 orders and replication](../jkx-npc-source-inventory.md#n9-orders-and-replication) implements ten outcomes and identifies two inactive beam-out paths. Seven intake outcomes still need script, specialist or media support. [N9 qualification](../jkx-npc-source-inventory.md#n9-grouped-qualification) covers both companions, movement under cinematic control and late-join poses. Track remote gaze separately under player.network-pose.

| ID | Scope | Acceptance |
|---|---|---|
| N0 | Initialization, teams, attributes and dispatch | Trace actor title, session mode, equipment and script ownership to one behavior owner per tick. Verify mixed-title spawns and MP authority. |
| N1 | Perception, alerts and acquisition | Compare sight, hearing, stealth, `npc.alert-pool` expiration, target retention and loss. |
| N2 | Goals, routing and steering | Follow reachable, blocked and hazardous routes through native AAS. Check avoidance and the JK3MP navigator that supplies `player.push-command`. |
| N3 | Movement, posture, jumping and traversal | Check grounded speed, obstruction recovery, safe landings and locomotion blending on each eligible rig. |
| N4 | Investigation, patrol and pursuit | Follow detection through search, lost targets, disengagement and return to the authored behavior. |
| N5 | Positioning, weapon choice and firing | Check range, ammunition, fire lanes and attack acceptance through the weapon owner. |
| N6 | Squads, formations and reservations | Trace scout orders, flanks and contested destinations. Release reservations on arrival, interruption and death. |
| N7 | Following, assistance and scripted routing | Recheck Jan and Rosh through obstacles, scripted jumps, combat and resumption. Verify task completion and cancellation. |
| N8 | Pain, fleeing, surrender and weapon recovery | Exercise class exceptions and disarmed actors through recovery, death and cleanup. |
| N9 | Script handoff, persistence and replication | Restore active orders, recheck `player.network-pose` with the actor producing it and compare remote movement after late join. |

#### Specialist NPCs

Reuse N0–N9 wherever the same decisions apply. Give each specialist its own verified exceptions. Test interruption, persistence and applicable remote state with each family.

[N10 infantry](../jkx-npc-source-inventory.md#n10-infantry-and-officers), [profiles](../jkx-npc-source-inventory.md#n10-infantry-profiles) and [pursuit and firing](../jkx-npc-source-inventory.md#n10-infantry-recovery) cover 21 of 37 intake outcomes at source. Three Academy SP reactions have no live retail caller. The two partial and eleven missing Academy MP outcomes need the N18 armed actor and squad paths. Run the [qualification queue](../jkx-npc-source-inventory.md#n10-qualification-queue) with N11, N18 and N19.

[N11 specialist infantry](../jkx-npc-source-inventory.md#n11-specialist-infantry) covers eight of eleven Academy SP intake outcomes at source. Troop target eligibility, flight damping and unrouted jet retreat remain partial. Run the formation and flight scenarios at N19. [Arena profiles](../jkx-npc-source-inventory.md#n11-arena-profiles) feed the separate N18 actor path.

[N12 droids](../jkx-npc-source-inventory.md#n12-ground-droids) covers 38 of 92 intake outcomes at source (12 JK2SP, one JK2MP, 24 JK3SP and one JK3MP). 25 remain partial. N18 owns the 29 missing Academy arena outcomes and their spawner, flight and dispatch checks. N19 owns live flight, ground and deployable qualification.

[N13 mechanical combat](../jkx-npc-source-inventory.md#n13-mechanical-combat) covers five of 34 intake outcomes at source. 21 remain partial, including component surfaces, rig playback and replica restoration. N18 owns the eight missing OpenJK arena Mark outcomes. N19 owns live mechanical qualification.

[N14 small creatures](../jkx-npc-source-inventory.md#n14-small-creatures) adds 14 source implementations across 34 intake outcomes. One herd check has no live consumer. The remaining 19 are partial. N18 owns arena replicas and pain facing. N19 owns campaign rig, path and contact checks.

[N15 creature combat](../jkx-npc-source-inventory.md#n15-creature-combat) adds ten source implementations across 28 open specialist outcomes. N18 owns replica checks. N19 owns large-hull routes, interrupted holds, clean profile import and remaining combat effects.
[N16 campaign flight](../jkx-npc-source-inventory.md#n16-campaign-flight-and-combat) and [arena combat](../jkx-npc-source-inventory.md#n16-arena-flight-and-combat) cover five of ten intake outcomes at source. Two SP and three MP outcomes remain partial. Check server effects and replicated equipment in N18, interruption, facing and blocked flight routes in N19, then chase prediction in J2.

[N17 specialist dispatch and bosses](../jkx-npc-source-inventory.md#n17-specialist-dispatch-and-bosses) covers six of 24 intake outcomes at source. Nine remain partial. Nine Academy MP outcomes depend on actor imports, vehicle pain or a compatible turret producer. N18 owns arena integration, N19 owns campaign checks and J8 owns Jedi decisions.

[N18 actor integration](../jkx-npc-source-inventory.md#n18-actor-integration) covers three of seven intake outcomes at source. Four remain partial. N19 owns the integrated Vulkan checks for actor imports, flight, Wampa retention, infantry fire and late join. J8 owns thrown hilt and arena saber execution.

[N19 specialist qualification](../jkx-npc-source-inventory.md#n19-specialist-qualification) records Vulkan Galak, Kothos, infantry, bounty hunter, droid and Wampa trials. J8 owns outstanding saber execution.

| ID | Scope | Acceptance |
|---|---|---|
| N10 | Stormtroopers, officers, snipers and grenadiers | Check squad orders, aiming delays, relocation and explosive safety. |
| N11 | Hazard and rocket troopers, Tusken and Noghri | Exercise formation changes, flight and landing, and melee versus ranged weapon dispatch. |
| N12 | Ground droids, flying droids and seekers | Check patrol, obstacle clearance, pursuit, target loss and autonomous recovery. |
| N13 | Mark I, Mark II and mechanical damage | Verify shields, component loss, disabled attacks and one destruction event per actor. |
| N14 | Howlers, Mine Monsters and small creatures | Trace investigation, ambush, leap, sonic and melee contact, pain and death through animation events. |
| N15 | Wampas, Rancors and Sand Creatures | Revisit `player.monster-capture`. Verify attachment, collision suppression and release after interruption, death or reload. |
| N16 | Bounty hunters, jetpacks and traversal | Check tactical transitions, flight limits, interrupted evasions, retreat and re-entry. |
| N17 | Non-Jedi bosses and linked specialist behavior | Check partner loss, phase eligibility and forced cleanup. Assign remaining specialist dispatch here and route Jedi tactical choices to J8. |
| N18 | Academy MP actor integration | Verify server authority, replicated attacks, pose changes, removal and late joins for supported specialist spawns. |
| N19 | Specialist qualification | Compare the family fixtures with live encounters, including player and NPC opponents. Record absent rigs, maps and scripted dependencies separately. |

#### Jedi AI

[J0 initialization](../jkx-jedi-source-inventory.md#j0-control-and-initialization) separates SP spawn and script ownership from Academy MP server cadence. J9 owns integrated takeover, skill and remote checks.

[J1 aggression](../jkx-jedi-source-inventory.md#j1-aggression-and-disengagement) shares enemy rating, class limits and [spawn deadlines](../jkx-jedi-source-inventory.md#j1-saber-timers). J5 and J6 must supply Academy server combat events, attack refusal and Rage before J9 checks idle speech, victory and remote saber shutdown.

[J2 pursuit](../jkx-jedi-source-inventory.md#j2-prediction-and-pursuit) shares lead and clearance, restores Academy campaign patrol and follower rules, and adds arena pursuit. J3 owns landing safety. J5-J7 supply attack and flight inputs for J9.

[J3 movement](../jkx-jedi-source-inventory.md#j3-strafing-retreat-and-jump-safety) separates chase, retreat, support slides and evasion safety. J4 and J5 must produce server attack and evasion commands before J9 checks landing and recovery.

[J4 defense](../jkx-jedi-source-inventory.md#j4-threats-parries-and-dodges) connects campaign and arena threat checks, impact guards and MP Sight. Policy and staged profile checks passed. J5 supplies reciprocal arena attacks. Force, flight and named exceptions follow in J6-J8 before J9 gameplay checks.

[J5 attack selection](../jkx-jedi-source-inventory.md#j5-attack-requests-and-contact) adds campaign kick and kata choices, arena saber execution and contact feedback. J6 owns close Drain ordering. J7 owns NPC locks, flight and equipment-specific chains. J9 owns live qualification.

[J6 Force arbitration](../jkx-jedi-source-inventory.md#j6-force-and-saber-arbitration) covers campaign power choices, interrupted holds, Academy Rage and server NPC casting. Release, policy, RBSP and staged profile checks passed. J7 owns arena flight and locks, J8 named exceptions and J9 live qualification.

[J7 Cultists and Reborn](../jkx-jedi-source-inventory.md#j7-cultists-reborn-and-style-specialization) covers equipment styles, mirror attacks, blade contact and server NPC throws. Policy and staged roster checks passed. J8 owns named duelists. J9 owns arena locks, dropped hilts, remote feedback and integrated checks.

[J8 Named duelists and linked combat](../jkx-jedi-source-inventory.md#j8-named-duelists-and-linked-combat) covers campaign specials, twin healing, arena ambush and victory responses. J9 owns live checks. Conversion owns remaining custom voice and effect dependencies.

[J9 Locks, recovery and replication](../jkx-jedi-source-inventory.md#j9-locks-recovery-and-replication) adds arena follower decisions, detached hilt recovery, NPC lock pressure, replica poses and campaign interruption recovery. Qualification tracks each path separately.

Build on N1–N8 perception and movement, S0–S8 saber execution and F0–F9 Force decisions. Record both the chosen tactic and whether the receiving controller accepted it. Keep the existing Outcast duel behavior as a regression reference.

| ID | Scope | Acceptance |
|---|---|---|
| J0 | Initialization, rank and combat ownership | Trace Jedi dispatch through scripted takeover, autonomous combat and return to ordinary behavior. |
| J1 | Aggression, enemy rating and erosion | Compare combat events, rank, random draws, timer changes and disengagement thresholds. |
| J2 | Prediction, facing and pursuit | Test moving targets, predicted reach, blocked approaches and reacquisition. |
| J3 | Strafing, retreat and jump safety | Separate pursuit from evasion. Reject unsafe paths, drops and interrupted wall maneuvers. |
| J4 | Threat recognition, parries and dodging | Check real threats, near misses, busy states and difficulty-sensitive reactions. Trace the JK2MP Sight dodge in `jedi.dodge` through its player consumer. |
| J5 | Attacks, counters and styles | Check recovery windows, lock and parry opportunities, style restrictions and attack replacement. |
| J6 | Force and saber arbitration | Trace `jedi.power-arbitration` through eligibility, resistance, resource use, interruption and fallback. |
| J7 | Cultists, Reborn and style specialization | Verify fixed and unrestricted styles, Force specialists, Destroyers and independent dual or staff attacks. |
| J8 | Named duelists and linked combat | Exercise Kyle, Tavion, Alora, Dark Rosh and the Kothos twins. Separate autonomous attacks and partner effects from mission-controlled phases. |
| J9 | MP exceptions and integrated qualification | Verify NPC, player and bot call paths separately. Restore mid-action decisions and confirm remote attack, contact and recovery without duplicate effects. |

#### Campaign checks and next dependencies

Work in batches of **one to three complete milestones per turn**. Reuse shared, SP and MP agents on disjoint files. Trace Git history and warm clangd-rslvr callers, preserve relevant source rationale and keep structural changes separate from behavior corrections. Update schema 6 evidence, the owning crosswalk and the dashboard with each stage. Follow [batched qualification](../jkx-sourcemap-qualification.md) for incremental Release builds, deterministic fixtures at batch boundaries and grouped live checks.

| Gate | Live checks |
|---|---|
| S9 | Pit and Pit2 for SP combat and acrobatics. FFA Raven and Academy FFA2 for two-client prediction, contacts and duel outcomes. |
| N9 | Kejim Post and Yavin1b for squads and companions. Use controlled multiplayer spawns for authority and pose checks. |
| N19 | Yavin1b and the specialist arena for traversal, captures and linked states. Repeat applicable cases with remote observers. |
| J9 | Pit, Pit2 and Yavin1b for controlled duels, mixed titles and named actors. Repeat applicable MP reactions with two clients. |

### Four campaigns after Jedi AI

The [register](../../../tools/jkx/sourcemap-db/) at `10572a9` has **1,258 partial or missing outcomes across 528 responsibilities** in these seven subsystems. Each outcome is counted once per applicable variant. These unweighted counts size the work. Use the [dashboard](../jkx-sourcemap.md) for weighted completion and verification.

| Subsystem | Partial | Missing | JK2SP | JK2MP | JK3SP | JK3MP | Open |
|---|---:|---:|---:|---:|---:|---:|---:|
| [Game systems](../jkx-systems-source-inventory.md) | 29 | 11 | 9 | 8 | 10 | 13 | 40 |
| [Networking](../jkx-network-source-inventory.md) | 27 | 7 | 1 | 11 | 1 | 21 | 34 |
| [Vehicles](../jkx-vehicle-source-inventory.md) | 17 | 43 | 4 | 1 | 25 | 30 | 60 |
| [Mission scripting](../jkx-mission-source-inventory.md) | 116 | 124 | 75 | 3 | 88 | 74 | 240 |
| [Game modes](../jkx-modes-source-inventory.md) | 58 | 39 | 2 | 38 | 2 | 55 | 97 |
| [Bots](../jkx-bots-source-inventory.md) | 45 | 19 | 0 | 29 | 0 | 35 | 64 |
| [Presentation](../jkx-presentation-source-inventory.md) | 506 | 217 | 150 | 181 | 170 | 222 | 723 |
| **Total** | **798** | **460** | **241** | **271** | **296** | **450** | **1,258** |

Follow the [common-first order](#common-first-campaigns) **inside each milestone** and the [batch rules](#campaign-checks-and-next-dependencies) throughout. Take one to three complete milestones per turn, in table order. Each row owns the listed responsibility suffixes under its subsystem prefix. Re-read the current outcomes for all four variants before work. Preserve completed paths as regressions, including shared consumers outside the row.

Close a milestone only when each applicable outcome is implemented or has a concrete blocker with an owner, prerequisite and repeatable check. Keep blocked work scored and revisit it at the indicated handoff. Track pending live checks separately. A fixture can establish a decision while a missing map or asset still blocks live qualification.

#### Foundations

**74 outcomes.** Start G0–G2 with existing lifecycle, player and combat state. G3–G4 establish the authoritative frame that R0–R5 must transmit and replay.

| Milestone | `systems.` responsibilities | Observable check |
|---|---|---|
| **G0** Configuration | `cvar-registration`, `legacy-fix-switches`, `server-cvar-change` | Trace native defaults through title and mode overrides, including changes while a map is running. |
| **G1** Entity lifetime | `entity-parser`, `npc-client-storage`, `spawn-shield` | Spawn, recycle and restore clients without stale actor state or duplicate protection. |
| **G2** Time and motion | `timer-cleanup`, `timer-expiry`, `station-stop`, `trajectory-sampling` | Compare expiry, rescheduling and sampled positions at frame boundaries and after restore. |
| **G3** Command ownership | `client-commands`, `server-commands`, `client-end-frame` | Separate client intent from server authority and finalize state once per frame. |
| **G4** Accounting | `weapon-damage-stats`, `weapon-use-time`, `force-use-stats` | Attribute damage, elapsed use and power use once across death, replay and restart. |

| Milestone | `network.` responsibilities | Observable check |
|---|---|---|
| **R0** Admission | `address-filter`, `client-admission`, `password-advertisement`, `userinfo` | Reject invalid joins and revalidate changed identities before allocating gameplay state. |
| **R1** Snapshot ownership | `campaign-snapshots`, `academy-owner`, `snapshot`, `scaled-health` | Trace native payloads and SP exceptions. Round-trip ownership and health at limits without changing JK2MP wire layout. |
| **R2** Command replay | `stale-commands`, `command-replay`, `command-rng`, `command-events` | Replay accepted commands with identical random draws and no duplicate events after correction. |
| **R3** Remote actors | `remote-pose`, `skeletal-trace`, `special-broadcast` | Compare pose, visibility and hit traces for owner, observer and late joiner. |
| **R4** Match data | `scoreboard-rows`, `siege-teammate-stats`, `team-command` | Check recipient filtering and reset on team changes. Leave scoring and class policy to D. |
| **R5** Vehicle replay contract | `vehicle-replay` | Trace rider command routing and correction on seat loss. Repeat with actual mounted movement at V10. |

**Foundation gate.** Exercise SP restore and map changes on Kejim Post and Yavin1b. On FFA Raven and FFA2 compare two clients at zero latency and under impairment, including rejected commands, reconnect and spectator handoff. Reopen R5 at V10 for unavailable vehicle consumers.

#### Gameplay

**300 outcomes.** Use G1–G3 and R1–R3 for actor lifetime and control transfer. V10 returns mounted replay evidence to R5. M0–M3 establish the interpreter and task contracts before commands take ownership of actors or vehicles.

| Milestone | `vehicle.` responsibilities | Observable check |
|---|---|---|
| **V0** Profiles and activation | `profile`, `spawn-activation` | Resolve legacy and configurable spawns, bounds and available seats from authored data. [First pass](../jkx-vehicle-source-inventory.md#v0-vehicle-profiles-and-activation) covers named campaign ground mounts. Revisit arena seats at V1/V10, fighter profiles at V6 and scripted death on mission callback integration. |
| **V1** Control transfer | `boarding`, `transfer`, `ejection`, `rider-pose` | Prove exclusive control, rejected boarding and safe exit for mixed-title riders. [First pass](../jkx-vehicle-source-inventory.md#v1-seat-ownership-and-transfer) covers configured ground seats and SP transfer. Check moving swaps, blocked exits and late replica binding at V10. |
| **V2** Movement and contact | `oriented-hull`, `damage-volume`, `mp-impact` | Compare native hull traces, collision attribution and authority across ground and air. [Ground pass](../jkx-vehicle-source-inventory.md#v2-vehicle-hulls-and-impacts) covers Academy ground contact. V6 supplies fighter orientation, V8 supplies wing loss and V10 checks live attribution. |
| **V3** Legacy walkers | `legacy`, `autonomous` | [SP driver and AI pass](../jkx-vehicle-source-inventory.md#v3-legacy-walker-control-and-ai) implemented. V10 checks the wider NPC hull and driver restore. Academy MP autonomous fire needs arena NPC equipment. |
| **V4** Walker variants | `walker`, `mp-walker-boxes`, `walker-pose`, `walker-weapon-switch`, `walker-fire` | [Pilot controls and weapon timing](../jkx-vehicle-source-inventory.md#v4-walker-control-and-weapon-selection) compiled. JK2MP needs a replicated player form. V8 now supplies [arena electrification](../jkx-vehicle-source-inventory.md#ground-vehicle-ion-damage). Check occupied fire recovery at V10. |
| **V5** Ground mounts | `speeder`, `animal` | [Ground controls and gait](../jkx-vehicle-source-inventory.md#v5-ground-mounts) compiled and fixtures passed. V8 supplies MP shock timing, steering and throttle. Repeat terrain, turbo, correction and release at V10. |
| **V6** Flight | `flight-control`, `fighter-boarding`, `fighter-control`, `fighter-turn`, `fighter-landing` | [First pass](../jkx-vehicle-source-inventory.md#v6-fighter-flight) covers six Academy pilot profiles. V7 owns passengers, V8 damage and V9 forced turns. V10 checks launch, turning and landing. Outcast player-form flight awaits its model and weapon slot. |
| **V7** Mounted weapons | `mounted-aim`, `mounted-fire`, `rider-weapon`, `weapon-recharge`, `turret-aim`, `turret-passenger` | [First pass](../jkx-vehicle-source-inventory.md#v7-mounted-weapons) covers pilot banks, recharge and exposed riders. [Lambda transport](../jkx-vehicle-source-inventory.md#lambda-passengers) supports hidden passengers. Turrets await the assigned rig and replicated gunner slots. V10 checks aim, remote poses and handoff. |
| **V8** Damage and destruction | `shield-state`, `surface-damage`, `death-delay` | [First pass](../jkx-vehicle-source-inventory.md#v8-vehicle-damage) covers shield banks, arena component damage and destruction. V9 owns flight failure. V10 checks restoration and single ejection. |
| **V9** Exceptional flight states | `fighter-animation`, `fighter-failure`, `hyperspace` | [Flight decisions and fixtures](../jkx-vehicle-source-inventory.md#v9-exceptional-flight) cover five Academy outcomes. V10 checks live playback, control loss and transfer. |
| **V10** Mounted qualification | Integrated check | [Vulkan course results](../jkx-vehicle-source-inventory.md#v10-mounted-qualification) cover both walkers, pilot recovery, destruction and reload. [R5 replay](../jkx-network-source-inventory.md#v10-mobile-replay) includes observer handoff and pilot death. [Occupied shock](../jkx-vehicle-source-inventory.md#occupied-ground-replay) covers walker fire suppression and swoop steering under packet loss. [Timeout recovery](../jkx-vehicle-source-inventory.md#occupied-shock-through-timeout) preserves shock. [Trigger release](../jkx-network-source-inventory.md#timeout-release-qualification) passed in both arenas. [Re-entry](../jkx-vehicle-source-inventory.md#vacated-seat-qualification) passed for returning and replacement drivers. [Lambda handoff](../jkx-vehicle-source-inventory.md#lambda-handoff-qualification) passed with two clients. Full occupancy, disconnect, late join and [flight portals](../jkx-vehicle-source-inventory.md#passenger-and-portal-dependencies) remain open. |

| Milestone | `mission.` responsibilities | Observable check |
|---|---|---|
| **M0** Script loading | `ibi-decoding`, `script-registry`, `script-association`, `interpreter-lifetime` | [M0 loading and lifetime](../jkx-mission-source-inventory.md#m0-script-loading-and-receiver-lifetime) covers both campaigns and authoritative arena callbacks. M3 owns additional runner roots and MP AFFECT. |
| **M1** Expressions | `parameters`, `variables`, `server-variables`, `random`, `condition`, `loop` | [M1 register and branch decisions](../jkx-mission-source-inventory.md#m1-typed-expressions) cover campaigns and server callbacks. M2 owns task-loop scheduling and nested RUN draw order. M4 owns dynamic property comparisons. |
| **M2** Tasks | `sequence-dispatch`, `task-dispatch`, `named-task`, `wait`, `signal`, `interrupt`, `sequence-flush` | [M2 task ownership and recall](../jkx-mission-source-inventory.md#m2-task-ownership-and-recall) covers scoped joins, receiver waits and server signals. Cross-stream joins, nonlocal FLUSH and isolated thread restarts remain open. |
| **M3** Activation | `spawn`, `runner`, `runner-switch`, `relay`, `trigger`, `affect`, `retarget`, `named-use`, `entity-delay`, `entity-count` | [M3 activation and retargeting](../jkx-mission-source-inventory.md#m3-activation-and-retargeting) covers linked switches, counts, timing, aliases and arena callbacks. Sender identity and complex Siege triggers remain open. |
| **M4** Actor properties | `property-dispatch`, `actor-name`, `actor-stats`, `actor-vitals`, `actor-width`, `actor-senses`, `actor-gravity`, `actor-heading`, `actor-gait`, `actor-relocation`, `allegiance` | [M4 actor properties](../jkx-mission-source-inventory.md#m4-actor-properties) covers receiver state, collision, placement and team changes. M5 checks turn completion and movement takeover. |
| **M5** Movement orders | `navigation`, `insert-navigation`, `location-wait`, `movement-orders`, `scripted-movement`, `motion-input`, `look`, `aim-parameters` | [M5 movement orders](../jkx-mission-source-inventory.md#m5-movement-orders) covers task identity, facing, gaze and forced input. Check blocked arrival, reload and release to AI in the live batch. |
| **M6** Combat orders | `enemy-orders`, `server-aggression`, `squad-permission`, `fire-policy`, `attack-callback`, `damage-guards`, `cleanup-damage`, `named-kill`, `named-removal` | [M6 combat orders](../jkx-mission-source-inventory.md#m6-combat-orders) covers attack callbacks, targeting, damage flags, cleanup and victim selection. Check specialist fire, protected targets and removal at the Vulkan gate. |
| **M7** Equipment and powers | `equip-item`, `equip-weapon`, `hand-props`, `display-hilt`, `crystal-property`, `forced-pull`, `power-limits`, `alignment` | [M7 equipment and powers](../jkx-mission-source-inventory.md#m7-equipment-and-powers) covers grants, hand models, Force orders, alignment and arena callbacks. Check inventory, attachments and legal powers in the Vulkan batch. |
| **M8** World and animation | `solidity`, `area-portal`, `mover-tags`, `mover-interpolation`, `roff`, `roff-event`, `model-frames`, `animation`, `animation-query`, `lower-animation`, `render-flags` | [M8 world and animation](../jkx-mission-source-inventory.md#m8-world-and-animation) covers mover and portal orders, named tracks, solidity, model frames and animation channels. Check interruption, save/load and remote state in the Vulkan batch. |
| **M9** Camera and input | `camera`, `camera-follow`, `camera-ownership`, `camera-roll`, `camera-smoothing`, `camera-zoom`, `camera-destruction`, `remote-view`, `shake`, `freeze`, `player-lock`, `time-scale` | [M9 camera and input](../jkx-mission-source-inventory.md#m9-camera-and-input) covers camera orders, private views, player locks, freeze and scripted clocks. Check handoff, target loss and save restoration in the Vulkan batch. Academy camera ROFF zoom cues await a cinematic track owner. |
| **M10** Dialogue and interface | `voice`, `speech-policy`, `captions`, `subtitle-policy`, `loop-sound`, `text-display`, `interface`, `letterbox` | [M10 dialogue and interface](../jkx-mission-source-inventory.md#m10-dialogue-and-interface) covers receiver voice joins, caption replacement, script loops and display. Check package keys, moving MP emitters and Vulkan playback at integration. |
| **M11** Score and skip | `score-start`, `score-threat`, `score-crossfade`, `score-exit`, `skip-flush` | [M11 score and skip](../jkx-mission-source-inventory.md#m11-score-and-skip) covers all four map starts, SP battle music and USE skip cleanup. Compare receiver FLUSH, playback position and control handoff in the Vulkan batch. |
| **M12** Objectives | `guilt-deadline`, `key-drop`, `pilot-quota`, `victory-callback`, `prisoner-count`, `failure` | [M12 objectives and consequences](../jkx-mission-source-inventory.md#m12-objectives-and-consequences) covers failure precedence, counters, victory callbacks and key transfer. Check restore during the Vulkan batch. Academy inherited status strings remain partial. |
| **M13** Progression | `academy-force-ranks`, `selection`, `change-level` | [M13 progression](../jkx-mission-source-inventory.md#m13-mission-selection-and-travel) covers Back, loadouts, summaries and isolated arena travel. Check hub restoration and the Outcast loading report with their session and UI owners. |

**Gameplay gate.** [Integrated script qualification](../jkx-mission-source-inventory.md#integrated-script-qualification) tracks the refreshed SP scripts and travel checks. Use the dedicated vehicle arena for both titles, including competing pilots and a mid-action reload. Compare Kejim Post and Yavin1 → Yavin1b for actor orders, dialogue, skip and travel. Exercise later transitions in fixtures where maps are unavailable.

#### Multiplayer

**161 outcomes.** Build on G3–G4, R0–R4 and the relevant M3 and M12 target chains. Keep match objectives separate from campaign progression. At D10 revisit Academy MP NPC and Jedi AI blockers with their original owners. Check spawn eligibility, team targeting, remote pose and damage attribution before adding bot decisions.

| Milestone | `modes.` responsibilities | Observable check |
|---|---|---|
| **D0** Session identity | `match-identity`, `session`, `spectator-start`, `spectator-follow` | [D0 session identity](../jkx-modes-source-inventory.md#d0-session-identity) covers native map identity, arena spectator placement, voluntary follow and retained duel records. [Retained membership](../jkx-modes-source-inventory.md#retained-arena-membership) follows D1, D5 and D8 through restart and slot reuse. |
| **D1** Spawns and teams | `initial-start`, `outcast-ffa-starts`, `academy-ffa-starts`, `team-change`, `auto-team`, `team-spawn`, `force-team-eligibility` | [D1 spawns and teams](../jkx-modes-source-inventory.md#d1-spawns-and-teams) covers ordinary and team pools, admission and Academy Force-side kits. Verify live respawns, team leadership and D5/D8 interactions. Saga requires its own mode. |
| **D2** Results | `scoring`, `rank-refresh`, `suicide`, `exit`, `intermission-ready`, `intermission-camera`, `intermission-pose`, `map-rotation` | [D2 match results](../jkx-modes-source-inventory.md#d2-match-results) covers attribution, ties, readiness, fixed cameras and rotation. Verify the grouped match transitions and D4/D5/D8/D9 consumers. |
| **D3** Communication | `chat`, `voice-command`, `team-leader`, `team-status`, `team-task` | [D3 communication](../jkx-modes-source-inventory.md#d3-communication) covers chat, voice routing, status packets, team tasks and leader changes. Check D4 leader votes, voice assets, rewards and live audience isolation. |
| **D4** Voting | `match-vote`, `team-vote`, `vote-kick`, `vote-map`, `vote-withdrawal` | [D4 voting](../jkx-modes-source-inventory.md#d4-voting) covers both global channels, independent team votes and withdrawal. Check D5/D8 ruleset changes and grouped client delivery. |
| **D5** Duel rules | `duel-limit`, `duel-result`, `duel-rotation`, `power-duel`, `power-duel-switch` | [D5 Duel rules](../jkx-modes-source-inventory.md#d5-duel-rules) covers series, review turnover, disconnects and role changes. Verify grouped live rounds and D8 ruleset selectors. |
| **D6** Special rules | `holocron`, `jedi-master`, `master-saber`, `jedi-mercenary` | [D6 special FFA rules](../jkx-modes-source-inventory.md#d6-special-ffa-rules) covers map selection, relics and rank changes. Verify ownership and return with connected clients and authored placements. |
| **D7** Team objectives | `ctf`, `objective-award`, `objective-notice`, `dispenser-transfer` | [D7 team objectives](../jkx-modes-source-inventory.md#d7-team-objectives) covers CTF awards, dispenser eligibility and objective score dispatch. D8 owns Saga input and D10 owns late joins and round notices. |
| **D8** Saga and Siege setup | `saga-round`, `saga-notice`, `siege-definitions`, `siege-class`, `siege-round-spawn` | [D8 Saga and Siege admission](../jkx-modes-source-inventory.md#d8-saga-and-siege-admission) binds objectives, class requests, desired teams and the opening wave. Verify both sides and target order with clients. D10 owns later round transitions. |
| **D9** Siege interactions | `siege-brush-damage`, `siege-pain-trigger`, `siege-carry`, `siege-item-damage`, `siege-item-return`, `siege-repair` | [D9 Siege interactions](../jkx-modes-source-inventory.md#d9-siege-interactions) covers authority, delivery, repair and return. Check live chains through M3 and M12 after refreshing arenas, effect graphs and callback bindings. |
| **D10** Round transitions | `siege-round`, `siege-switch`, `siege-undo` | [D10 Siege round transitions](../jkx-modes-source-inventory.md#d10-siege-round-transitions) covers timed results, assignment, rollback and [reinforcements](../jkx-modes-source-inventory.md#d10-siege-reinforcements). Verify both legs, queued players and late joins against R4. |

| Milestone | `bots.` responsibilities | Observable check |
|---|---|---|
| **B0** Bot lifetime | `roster`, `join`, `delayed-entry`, `frame`, `dispatch`, `mass-removal` | [B0 Bot lifetime](../jkx-bots-source-inventory.md#b0-bot-lifetime) covers reservations, population, frame dispatch and Siege removal. [Roster identity](../jkx-bots-source-inventory.md#roster-identity) covers aliases and fractional skill. [Command publication](../jkx-bots-source-inventory.md#final-arena-command) covers use and jump arbitration. Verify queued slot reuse and team ownership at B6. |
| **B1** Route choice | `idle`, `goal-items`, `progress`, `shortcuts`, `jump`, `rmg-trail` | [B1 Authored trail choices](../jkx-bots-source-inventory.md#b1-authored-trail-choices) covers item weighting, jumps, shortcuts and fallback. [Inventory review](../jkx-bots-source-inventory.md#inventory-and-hearing) covers Force ammo and the dispenser exception. Academy procedural generation needs terrain collision. |
| **B2** Awareness | `perception`, `senses`, `attachment`, `chat` | [B2 Arena awareness](../jkx-bots-source-inventory.md#b2-arena-awareness) covers concealment, reactions, relationships and chat. [Hearing review](../jkx-bots-source-inventory.md#inventory-and-hearing) covers accepted command and pickup ordering. Check simultaneous events in both titles at B6. |
| **B3** Combat | `weapon`, `equipment`, `aim`, `fire`, `melee-approach`, `retreat`, `detonation`, `trap-placement` | [B3 Arena combat](../jkx-bots-source-inventory.md#b3-arena-combat) covers eight decisions in both MP variants. Compare accepted commands, ammo and damage at B6. |
| **B4** Position and roles | `guard-camp`, `camp-hold`, `duel`, `master-pursuit` | [B4 Position and roles](../jkx-bots-source-inventory.md#b4-position-and-roles) covers four decisions in both MP titles. Check live interruption, challenge and Master transfer at B6. |
| **B5** Team decisions | `team-aid`, `team-squad`, `outcast-ctf`, `academy-ctf` | [B5 Team decisions](../jkx-bots-source-inventory.md#b5-team-decisions) covers both titles. Check live aid, regroup, escort and carrier loss at B6. |
| **B6** Objective orders | `saga-orders`, `siege-orders` | [B6 Objective orders](../jkx-bots-source-inventory.md#b6-objective-orders) covers both titles in fixtures. [Raven and FFA2 retests](../jkx-bots-source-inventory.md#arena-route-retest) passed for pickup routing. Live objective traversal requires authored trails. Keep Siege population disabled. |

**Multiplayer gate.** Run FFA Raven and FFA2 with human and bot command traces. Check Duel rotation, Power Duel roles, CTF transfers and Saga or Siege round changes in supported arenas or controlled fixtures. Use human Siege clients for live checks until authored navigation is available.

#### Presentation

**276 responsibilities.** Consume the established gameplay events and ownership rules. Keep minimal feedback required for earlier checks with the producing milestone. H0–H6 establish client and camera state, H7–H13 cover sound and effects, H14–H21 cover the HUD and H22–H25 cover interaction. Verify native Q4 equivalents before adding UI code. H14–H21 must reproduce the original Jedi Knight graphical HUD for each title and mode in Classic. Compare retail menu coordinates, artwork, fonts, meter order, selector timing and overlay precedence against matched captures. Convert retail art locally with jkxQ3Convert. Preserve widescreen scaling, Stock selection and the existing lighting, saber and effect enhancements.

| Milestone | `presentation.` responsibilities | Observable check |
|---|---|---|
| **H0** Client state | `client-config`, `cvar-reactions`, `client-command-dispatch`, `server-command-dispatch`, `state-transition`, `map-change`, `disconnect` | [H0 client state](../jkx-presentation-source-inventory.md#h0-client-state) covers respawn and spectator cuts, model and team settings, command routing and connection warnings. H1 adds map notices and dynamic media. Revisit the remaining command consumers at H17–H25. |
| **H1** Media and loading | `loading`, `connection-progress`, `map-graphics`, `map-audio`, `campaign-model-media`, `weapon-media`, `deferred-models`, `npc-client-lifetime`, `network-model-reset` | [H1 media registration](../jkx-presentation-source-inventory.md#h1-media-registration) covers loading previews, map notices, registration and replacement. Check cold loads, deferred bodies and reconnects at H26. |
| **H2** Scene and visibility | `scene-dispatch`, `client-world`, `static-visibility`, `range-fog`, `sky-portal`, `portal-surface`, `cloud-layer`, `weather-command`, `light-styles`, `shader-cvar`, `entity-light` | [H2 scene and visibility](../jkx-presentation-source-inventory.md#h2-scene-and-visibility) covers sky views, arena weather zones and world styles. Compare portal occlusion, visibility cutoffs and switched lights at H26. |
| **H3** Entity poses | `entity-interpolation`, `actor-lerp`, `actor-radius`, `model-axis`, `general-model`, `mover-model`, `animated-prop`, `tag-placement`, `server-bone-pose`, `pose-aim` | [H3 entity poses](../jkx-presentation-source-inventory.md#h3-entity-poses) covers binding cuts, cull bounds, playback and aim. Check flag carriers, model and mover animation producers, R2 lens replication and remote corrections at qualification. |
| **H4** Actor events | `entity-events`, `player-events`, `client-notetrack`, `animation-cues`, `actor-face`, `speech-head-bob`, `speech-event`, `client-ragdoll`, `corpse-pose`, `actor-shadow`, `actor-splash` | [H4 actor events](../jkx-presentation-source-inventory.md#h4-actor-events) covers contact marks, speech, arena cues and copied bodies. Check ledges, corrected events and death transitions at qualification. |
| **H5** View control | `view-selection`, `mover-view`, `gun-camera`, `action-camera`, `attack-camera`, `mounted-camera`, `fighter-camera`, `third-person-camera`, `third-person-alpha`, `first-person-offset`, `script-input-lock` | [H5 view control](../jkx-presentation-source-inventory.md#h5-view-control) covers chase, attack and seat cameras. Check cuts, rotating platforms, passenger views and per-view opaque fading. |
| **H6** View feedback | `camera-shake`, `explosion-view`, `pain-twitch`, `slow-death`, `speed-smoothing`, `screen-tint`, `screen-effects`, `view-border`, `transient-fade`, `overlay-fade` | [H6 view feedback](../jkx-presentation-source-inventory.md#h6-view-feedback) covers shake, time, tints and fades. Check death, camera cuts, arena sight and viewport edges in H26. |
| **H7** World audio | `world-sound`, `world-speaker`, `ambient-sets`, `custom-sound`, `sound-tracking`, `brush-sound-stage`, `moving-loops`, `flight-sound`, `fall-audio`, `stick-sound` | [H7 world audio](../jkx-presentation-source-inventory.md#h7-world-audio) covers speaker banks, tracked channels, motor loops and positional cues. Check listener changes, attenuation and teardown in H26. |
| **H8** Effect lifetime | `effect-player`, `effect-delay`, `effect-lifetime`, `effect-curves`, `effect-emission`, `effect-loop`, `effect-death`, `effect-collision`, `effect-sound`, `continuous-effects`, `looped-fx-restore` | [H8 effect lifetime](../jkx-presentation-source-inventory.md#h8-effect-lifetime) covers cancellation, bolted loops and mover lighting. Revisit glass with H9/H11 and timeout children with H11. Verify event order and reload in H26. |
| **H9** Effect drawing | `effect-bezier`, `effect-cylinder`, `effect-electricity`, `effect-flash`, `effect-light`, `effect-line`, `effect-oriented-particle`, `effect-polygon`, `effect-tail`, `effect-trail`, `particle-area` | [H9 effect drawing](../jkx-presentation-source-inventory.md#h9-effect-drawing) adds scoped smoke, thermal rings, view flashes and glass. Check remaining producers with H10–H13 and compare geometry, duration and visibility in H26. |
| **H10** Weapon presentation | `remote-weapon-binding`, `weapon-pose`, `view-weapon-motion`, `muzzle-charge`, `weapon-discharge`, `bolt-flight`, `beam-render`, `concussion-beam`, `disruptor-beam`, `kothos-beam`, `target-beam`, `repeater-distortion` | [H10 weapon presentation](../jkx-presentation-source-inventory.md#h10-weapon-presentation) covers motion, charge, model generations and beam producers. H11 owns remaining impact graphs. Compare first-person, remote and predicted trajectories, poses and beam endpoints in H26. |
| **H11** Impacts | `impact`, `fragments`, `explosion-sprite`, `surface-debris`, `glass-shards`, `break-effects`, `smoke-puff`, `shield-impact`, `shield-surface`, `blood-effects`, `npc-death-effects`, `disintegration` | [H11 impacts](../jkx-presentation-source-inventory.md#h11-impacts) covers projected marks, shards, shields, mechanical deaths and disintegration. H26 checks refreshed assets, hit direction, lifetimes and duplicate suppression. World debris and MP vehicle damage dependencies remain. |
| **H12** Special effects | `actor-shock`, `boba-dust`, `haste-trail`, `matrix-trail`, `powerup-body`, `jetpack-model`, `sight-reveal`, `transport-shell` | [H12 special effects](../jkx-presentation-source-inventory.md#h12-special-effects) covers Speed trails, electrical arcs, Sight, powerups, jetpack attachment, camera orbits, hilt pulse and dust. H26 checks refreshed assets, activation, interruption and expiry. |
| **H13** Vehicle feedback | `vehicle-droid`, `vehicle-fire`, `vehicle-fx`, `vehicle-impact`, `vehicle-shield`, `walker-yaw`, `turret-aim` | [H13 vehicle feedback](../jkx-presentation-source-inventory.md#h13-vehicle-feedback) covers walker turns, sentries, mounted fire, impacts, hull effects and attached droids. H26 checks rider and observer views. Outcast MP needs the player walker transformation. |
| **H14** Text and layers | `localized-token`, `proportional-text`, `picture`, `scroll-text`, `center-print`, `server-print`, `hud-menu-data`, `hud-model`, `overlay-order` | [H14 text and layers](../jkx-presentation-source-inventory.md#h14-text-and-layers) imports retail layouts, glyphs and server strings. H15–H21 use those inputs. Compare scaling and Classic/Stock precedence at multiple aspect ratios in H26. |
| **H15** Meters | `dials`, `health-color`, `actor-health-bars`, `emplaced-health`, `vehicle-gauges`, `cloak-fuel`, `jetpack-fuel`, `action-timer`, `hack-progress`, `hit-feedback` | [H15 meters](../jkx-presentation-source-inventory.md#h15-meters) restores dial clocks, viewed resource bars and impact deflection. H26 checks original art and follow views. Timed trigger state and remote vehicle rounds and links need their gameplay owners. |
| **H16** Inventory | `inventory`, `inventory-command`, `inventory-strip`, `mp-holdables`, `selector-timing`, `auto-switch`, `low-ammo`, `pickup-notice`, `unavailable-pickup`, `item-use-cue`, `locked-weapon-voice` | [H16 inventory](../jkx-presentation-source-inventory.md#h16-inventory) restores campaign strips, pickup cues and arena timing. H26 checks rejection, respawn and spectator alignment. The retained UI still needs the MP switch preference. |
| **H17** Powers and targeting | `active-powers`, `campaign-active-powers`, `powerup-icons`, `holocron-icons`, `force-rank-event`, `reticle`, `crosshair-choice`, `rocket-lock`, `campaign-rocket-lock`, `zoom-mask`, `use-hint`, `actor-icons` | [H17 powers and targeting](../jkx-presentation-source-inventory.md#h17-powers-and-targeting) covers Classic status rows, hints, optics and projected locks. Check remote ownership, expiry, concealment, timing and zoom exits at H26. |
| **H18** Campaign screens | `campaign-item-pose`, `objective-notice`, `campaign-summary`, `campaign-result`, `credits` | [H18 campaign screens](../jkx-presentation-source-inventory.md#h18-campaign-screens) covers pickup poses, notices, results and credits. At H26 check both titles against M13 and compare the loading and failure screens with retail. |
| **H19** Match overlays | `match-board`, `match-clock`, `match-summary`, `warmup`, `spectate`, `duel-opponent`, `lagometer`, `obituary`, `score-plum`, `postgame-record` | [H19 match overlays](../jkx-presentation-source-inventory.md#h19-match-overlays) covers campaign clocks, arena boards, portraits and feedback. At H26 verify following, scoreboard precedence, packet loss and intermission. |
| **H20** Communications | `buffered-announcements`, `local-announcements`, `chat-stack`, `direct-chat`, `quick-chat`, `voice-chat-buffer`, `voice-menu-timeout`, `voice-taunt`, `team-orders`, `target-command`, `vote` | [H20 communications](../jkx-presentation-source-inventory.md#h20-communications) covers arena chat, orders, voice, votes and cues. Verify D3 and D4 routing and presentation at H26. |
| **H21** Team and objective displays | `team-overlay`, `flags`, `flag-messages`, `radar`, `automap`, `vehicle-brackets`, `saga-config`, `saga-objective`, `saga-round`, `siege`, `siege-class`, `siege-portrait`, `siege-radar` | [H21 team and objective displays](../jkx-presentation-source-inventory.md#h21-team-and-objective-displays) covers team rows, flags, radar, Saga notices and Siege selection. Check side swaps at H26. Renderer elevation filtering blocks automap. |
| **H22** Menu runtime | `menu-lifecycle`, `menu-layout`, `menu-paint`, `menu-focus`, `menu-groups`, `menu-conditions`, `menu-override`, `menu-actions`, `menu-script-state`, `menu-script-delay`, `menu-transitions`, `menu-sound`, `menu-cinematic`, `display-input` | [H22 menu runtime](../jkx-presentation-source-inventory.md#h22-menu-runtime) covers Classic page focus, transitions, cancellation and input return. Verify delayed settings actions and interactive handoff at H26. |
| **H23** Menu controls | `menu-bind`, `menu-edit`, `menu-list`, `menu-option`, `menu-slider`, `menu-text`, `menu-text-scroll`, `menu-preview`, `menu-model-choice` | [H23 menu controls](../jkx-presentation-source-inventory.md#h23-menu-controls) covers native controls, saber editing, preview lifetime and Siege text. Verify persisted choices at H24 and interactive behavior at H26. |
| **H24** Configuration | `character-choice`, `hilt-choice`, `force-presets`, `team-selection`, `match-setup`, `arena-list`, `bot-list` | [H24 configuration](../jkx-presentation-source-inventory.md#h24-configuration) covers campaign rewards, host selection, Force drafts and Siege identity. Compare requested and accepted state on respawn at H26. |
| **H25** Browser and local tools | `server-filter`, `server-join`, `server-refresh`, `server-status`, `save-list`, `demo-list`, `mod-selection`, `ui-settings`, `screenshot-format` | [H25 browser and local tools](../jkx-presentation-source-inventory.md#h25-browser-and-local-tools) covers stale list actions, refresh cancellation, campaign save slots and developer screenshot settings. Group end-to-end UI checks with H26. |
| **H26** Integrated qualification | Integrated check | [H26 Vulkan checks](../jkx-presentation-source-inventory.md#h26-integrated-qualification) covered both campaigns, both arenas, Sight restore and reconnect. [Direct return and campaign checks](../jkx-presentation-source-inventory.md#h26-direct-return-and-campaign-regression-checks) passed. Finish outstanding UI and match checks and full register validation. |

**Presentation gate.** Revisit Pit, Pit2, Kejim Post, Yavin and both FFA arenas. Compare matched camera positions, audio events, HUD scaling and interaction. Reconcile all affected blocks, run full sourcemap validation and revisit the 60% architecture review independently per variant.

For each gate use the matching staged build in `.install`, existing isolated profiles, Vulkan and muted 720p secondary-monitor sessions. Preserve campaign geometry and lighting. Exclude stock maps. Record build identity, scenarios, results and unresolved checks in the owning crosswalk.

### UI separation campaign

**U0–U7 complete under JKX-R05.** The separated JKX presentation is ready for the [completion campaign](#completion-campaign). Use the merged openQ4 tag `v0.16.0` (merge `8bef00b4c`) as the comparison point. At XL442 the delta includes 20 changed stock RmlUi documents, one added document, 16 changed and nine added UI scripts, and 14 changed retained runtime files. The [separation checks](../jkx-ui-separation.md#separation-checks) cover generation, staging and lookup. The counts describe the intake.

| Step | Work and exit check |
|---|---|
| U0 | [Ownership inventory](../jkx-ui-separation.md) complete. The 60 intake checks passed. U1 resolved the stale settings pair. U6 restored the connection gate. |
| U1 | Complete. JKX generation lives in `tools/jkx/ui/`. Derive only affected documents from upstream inputs with explicit JKX transformations. Run both generators in either order and confirm each leaves the other's output untouched. |
| U2 | Complete. Published JKX menus in `content/jkx/guis/menu/` and HUD documents in `content/jkx/guis/hud/`. Use the same virtual paths for overrides and keep JKX-only documents such as `connect.rui` in JKX. Verify actual file origins and content stamps for loose and packaged lookup. |
| U3 | Complete. Restored inherited documents and generators byte-for-byte from the reviewed tag, including touch and Awakening outputs. Remove accidental JKX additions from stock packages. Confirm upstream regeneration is clean and produces no JKX dependencies. Preserve independent fixes in a separate reviewed change. |
| U4 | Complete. [JKX session hooks](../jkx-ui-separation.md#separation-checks) own Classic input, title selection, saves, loading, settings, host and browser policy. Native session sequencing remains in place. Reset, title, focus and style fixtures passed. Live modal return and disconnect remain in U7. |
| U5 | Complete. [Retained capabilities](../jkx-ui-separation.md#u5-retained-capabilities) use explicit opt-ins. JKX adapters own model preview and command policy. Stock allowlists match the tag. Isolated slider, scrolling, motion, movie and model fixtures passed. |
| U6 | Complete. [Package and session checks](../jkx-ui-separation.md#u6-package-verification) passed for clean and incremental archives, staging, installer inputs, fallback and connection handling. U7 resolved the loose retail asset gaps independently. |
| U7 | Complete. [Live qualification and XC handoff](../jkx-ui-separation.md#u7-live-qualification). Scope covers both styles in JK2SP, JK2MP, JK3SP and JK3MP. Compare Classic layout, art, input and timings with original JK references. Check localized text, scaling, saves, join, host, setup and in-game overlays. Use package and fixture checks for upstream isolation, with live runs on JKX maps only. |

Keep upstream paths clean across later merges. Repeat the U0 comparison against each newly merged baseline. Do not copy entire stock trees or restore over unreviewed local edits. U7 hands off the working UI and a bounded list of remaining retail decisions to XC.

### Retained Jedi interface campaign

**RU0–RU11 · Qualified on the Windows Vulkan stage.** The selected Jedi
game owns startup and disconnect. The Classic interface uses retained
RmlUi across JK2SP, JK2MP, JK3SP and JK3MP.
[U0–U7](#ui-separation-campaign) established file ownership. This campaign
changes the visible entry point and retires title-specific immediate UI drawing.

#### Starting point

- The session still requests `guis/menu/title.rui`. JKX supplies
  `singleplayer.rui` and `multiplayer.rui` below that home. The Outcast
  and Academy fronts already exist in `tools/jkx/ui/retained_jedi.py` and
  `retained_play.py`. The SP generator already emits `jkOutcast` and
  `jkAcademy` controls gated by `jk.both`. Reuse their art, actions and
  translations. Inspect the active document and initial state before
  diagnosing a missing menu.
- `src/framework/jkx/CampaignRoutes.inl` checks for compiled opening maps.
  `CampaignPlay.inl` derives arena identity from `si_map`. Neither is a
  reliable front-end selection when assets are installed on demand.
- `PublishClassicLoading` in `src/framework/jkx/Loading.inl` selects Academy
  SP and both arenas but leaves Outcast SP without a Classic load token.
  `src/framework/ClassicLoading.inl` also requires MP art and paints directly.
  The Classic SP and MP HUDs still mix retained documents and native drawing.

#### Main menu contract

The selected title and preferred mode belong to the disconnected session.
Use the existing installation catalogue, campaign routes and arena commands.
Before a map loads, changing a page must never set gameplay mode, change a
live player, launch a map, join a server or write a campaign save.

| Current home | Other title | Other mode | Primary route |
|---|---|---|---|
| JK2SP | Jedi Academy → JK3SP | Multiplayer → JK2MP | Outcast difficulty and campaign start |
| JK3SP | Jedi Outcast → JK2SP | Multiplayer → JK3MP | Academy difficulty, creation and campaign start |
| JK2MP | Jedi Academy → JK3MP | Single Player → JK2SP | Outcast join, host, solo and setup |
| JK3MP | Jedi Outcast → JK2MP | Single Player → JK3SP | Academy join, host, solo and setup |

Use localized destination labels in the original menu style, outside retail
hit areas. Hide unavailable destinations from display, focus and shortcuts.
Each switch changes one dimension and replaces the root. Back from a child
returns to that root, never through a stack of previously selected games.
The first-run default is SP for the only installed title or Outcast SP
when both are available. Remember the last valid choice on subsequent runs.
Explicit launch, save and connection requests take precedence. If neither
title is available, open the existing setup or repair flow.

Disconnect, leave server and exit to menu return to the corresponding Jedi
home after teardown. Preserve an error or cancellation message above that
home when applicable. Escape during play opens only the active pause menu.
Neither switch exists there, including its keyboard routes and nested pages.
Resume, save, settings and return to menu retain their existing semantics.
Keep the HUD style preference independent of the front-end title and mode.
Preserve explicit Stock behavior and non-JKX defaults.

#### Implementation order

| ID | Depends on | Work and exit check |
|---|---|---|
| RU0 | U7 | [Source inventory complete](../jkx-presentation-source-inventory.md#ru0-retained-interface-baseline). Inventory the four retail menu trees, loading functions, shaders, fonts, sounds, console actions and HUD draws against the current JKX documents and callers. Capture reference states and classify every visible element as retained, simple bitmap, complex artwork, native UI or world rendering. Link each gap to its owning sourcemap decision. |
| RU1 | RU0 | Centralize installed title and mode availability, last choice, explicit launch precedence and fallback in JKX session policy. Resolve title from selected content independently of map compilation, old server settings and HUD style. Check single-title, dual-title, removed-title and first-run cases. |
| RU2 | RU0 | Extend native `jkxQ3Convert` PK3 discovery for all four interfaces. Publish title-qualified menu, levelshot, font, string, sound, material and artwork dependencies before first use, including on-demand installs. Record missing and ambiguous references with archive and consumer. Verify cold loose and PK4 lookup without exporting a BSP. |
| RU3 | RU2 | Build reusable retained geometry, labels and meters in `tools/jkx/ui/`. Derive dimensions, UVs, colors, alpha, anchors, clipping, timing and states from verified source definitions. Check a representative panel, localized button, tick bar and curved gauge against retail before migrating consumers. |
| RU4 | RU1–RU3 | Replace the JKX title root with the selected original SP or MP front. Reuse existing pages, bind both switches on every home and preserve original focus, audio, animation, input and quit prompts. Check all eight directed switch routes, repeated toggles and Back. No intermediate Q4 title or extra game picker. |
| RU5 | RU4 | Complete campaign start, restore, browser, host, profile, connection, cancellation, failure, disconnect and return routes. Clear old panels, music, cinematics and focus at the right boundary. Check pause isolation and direct launches with a stale map selection. |
| RU6 | RU2–RU5 | Restore Outcast SP loading first. Port the retail CG_DrawInformation and CG_LoadBar decisions, levelshot and unknown-map fallback, save screenshot, localized map message, Kejim opening text, mission completion and segmented progress. Exercise new game, transition and full restore separately. No dependency on MP artwork. |
| RU7 | RU6 | Move Academy SP, both arena loading screens and connection progress into retained documents. Preserve Academy opening, loadout, Siege and transfer states. Drive bars from real stage, byte or item progress, with cancellation and restart reset. Check the first and final visible frame and the existing continue preference. |
| RU8 | RU3, RU5 | Migrate both SP HUDs and pause overlays. Cover health, armor, ammo, Force, saber style, selectors, scope, targeting, pickups, boss bars, vehicle gauges, damage cues, subtitles, tutorial prompts, quest updates, datapads and failure screens. Reuse existing retained mission pages. Check timed fades, save/restore and cinematic suppression. |
| RU9 | RU3, RU5, RU8 | Migrate both MP HUDs using the same display components. Include per-player status, scoreboards, spectator and follow state, chat, votes, awards, kill notices, timers, team and flag state, Duel, Power Duel, Siege, radar, lagometer and loadout overlays. Take combat state from the viewed player and controls from the local client. Check death, respawn, reconnect and intermission. |
| RU10 | RU4–RU9 | Sweep remaining secondary pages, settings, controls, dialogs, credits, character and saber setup, touch variants and HUD fragments for baked text, simple art and direct draws. Remove superseded painters and unused simple exports after checking all consumers. Enforce an inventory check for regressions and keep upstream documents and generators clean. |
| RU11 | RU10 | Qualify all four variants together, compare against retail, checkpoint the register and publish the dashboard and remaining evidence. Run the full resolver and sourcemap checks once at closure. Record specific missing content or unsupported capabilities with owner and reproduction check. |

#### RU0 intake evidence

The [SP](../jkx-ui-sp.md) and [MP](../jkx-ui-mp.md) reference states cover
the four homes, pause routes, loading and HUD layers. The generated SP
document has 77 events and eight actions. MP has 222 events and 22 actions.
Both reference both titles. Only SP exposes a title toggle. No JKX title
root is staged. Five live clangd definitions and the retained home callers
confirm the session paths. The focused review reached seven mappings.
The packaged UI check passed. The 81 unclassified literal references and
dynamic image sources need material inspection in RU2–RU3 before replacement.
RU6 owns the reopened JK2SP loading finding. No game code changed in RU0.

#### RU1 home selection

The [session policy](../jkx-presentation-source-inventory.md#ru1-home-selection)
uses installed interface banks and the last valid choice. The native fixture
covered all 16 availability combinations and five prior choices. The focused
retained session fixture passed 2,512 checks including the switch, active play,
removed content, stale host settings and world versus declaration priority.
Release client and dedicated builds passed. RU2 checked cold exports as recorded below. RU4 owns title-screen promotion, missing-content
routing and visible switches. Live disconnect checks remain in RU5.

#### RU2 interface assets

Completed native menu media discovery and BSP-independent levelshot and font
resolution across both titles. The [asset review](../jkx-presentation-source-inventory.md#ru2-interface-assets)
records the outstanding secondary-page references and three incomplete retail
menu files. Cold conversion checked 203 catalog outputs and 30 loose plus
30 packed sample lookups. Release staging, menu inventory, campaign closure
and packaging checks passed after completing locale labels.
Playback and interactive routing remain RU4–RU5 checks.

#### RU3 retained components

[Retained component checks](../jkx-presentation-source-inventory.md#ru3-retained-components)
cover the local score panel, localized New and Play controls, nine-stage
loading bar and both Force dial designs. All eight native document runs
passed across four variants and two aspect ratios. RU4 starts the live
home replacement. Compare the rebuilt masks, text and focus effects in
context as their consumers migrate.

#### RU4 disconnected Jedi homes

[Four-way Classic title promotion](../jkx-presentation-source-inventory.md#ru4-disconnected-jedi-homes)
passed the Release build, 33 generated document checks and 2,573 focused
session checks. All four homes rendered under Vulkan. Both Outcast homes
were recaptured after correcting the flare transforms. RU5 follows the
routes into gameplay and back. Keep audible playback and input checks in
the integrated pass.

#### RU5 session routes

[Title-scoped navigation](../jkx-presentation-source-inventory.md#ru5-session-routes)
passed the Release build and 2,676 focused session checks. The staged game
module matched the linked DLL. Pit and Yavin1b corrected stale home choices
on direct launch and returned to their own SP titles on disconnect.
Keep successful live joins, physical input and end-to-end campaign
creation and save restoration in integrated qualification.

#### RU6 Outcast SP loading

[Classic Outcast loading](../jkx-presentation-source-inventory.md#ru6-outcast-loading)
restores the new-game card, mission statistics, levelshots and full-save
preview. The Release build, native loading fixture, 2,679 session checks,
34 document checks and 34 loose and packed origins passed. A second
Vulkan capture verified that the English labels and favorite weapon fit.
RU7 covers Academy SP and both arenas. RU11 retains intermediate frame,
localization and input qualification.

#### RU7 Academy, arena and connection loading

[Retained loading evidence](../jkx-presentation-source-inventory.md#ru7-retained-loading)
covers the Academy opening and equipment card, arena information, Siege
suppression and per-file progress. The session publishes data and retains
the existing continue preference. The Release build, native loading
fixture, 36 generated documents and 2,681 retained session checks passed.
Vulkan covered Yavin1, Yavin1b, FFA Raven, FFA2 and Siege Korriban.
RU11 retains populated campaign transitions, real package transfer and
restart, localization, input and intermediate frames.

#### RU8 campaign status and overlays

[Status and selectors](../jkx-presentation-source-inventory.md#ru8-status-and-selectors)
now use retained title dials and a shared selection strip in all four variants.
Both campaign HUDs use retained notices, pickups, meters and failure pages.
Vulkan checks covered both scales, campaign saves and multiplayer loopbacks.

[Campaign controls and view effects](../jkx-presentation-source-inventory.md#ru8-projected-effects-and-campaign-controls)
cover both pause menus, the Academy datapad and Moves preview, vehicle
and equipment gauges, damage sprite, status tints and projected rocket lock.
Vulkan covered campaign storage, setup and Tauntaun mounting.

[Optics and campaign overlays](../jkx-presentation-source-inventory.md#ru8-optics-and-campaign-overlays)
cover reticles, binoculars, goggles, disruptor scope, projected flashes,
Sight, cinematic bars, center and scrolling text and Academy portraits.
Both campaigns suppressed and restored their HUD during camera takeover.
Both multiplayer loopbacks checked the reticle at 1x and 1.5x.
RU9 owns match overlays, remote labels, Siege bars, arena vehicle
damage and follow state. Include partial charge, scroll expiry, projected
effects, other mounts, tutorials and first-frame timing in RU11 qualification.

#### RU9 match panels (complete)

[Scoreboards and spectator panels](../jkx-presentation-source-inventory.md#ru9-match-panels)
now share name colors and support both arena titles. The lagometer,
power strips, Academy pickup, Siege timers and radar use retained layers.
Vulkan loopbacks covered three-player FFA boards, local highlighting,
leader portraits, free spectating and following a bot in each title.

[Team and match notices](../jkx-presentation-source-inventory.md#ru9-team-and-match-notices)
now cover team rows, flags, clocks, comparisons, chat, input, votes, kills,
respawn, center prints and vehicle damage. The original clients disable
the 2D medal overlay. Vulkan Team DM checks covered both games at 1x
and 1.5x, including a before/after check of the team strip. Outcast also
showed self-kill, countdown, respawn prompt and message expiry.

[Arena loadouts](../jkx-presentation-source-inventory.md#ru9-arena-loadouts)
now include retained Force, bot, Academy voice and Siege panels. Both games
showed Force templates and CTF team state in Vulkan.
[Caption checks](../jkx-presentation-source-inventory.md#ru9-arena-caption-fit)
covered CTF1 spectator text, Korriban class and objective wrapping, location
names, radar and team briefing. Both FFA titles showed bot selection, lag,
death and intermission after reconnect. Outcast also showed respawn.

[Network and rank checks](../jkx-presentation-source-inventory.md#ru9-network-graph-and-rank)
verified the graph gap, voting, remote labels, compact standings and
respawn on both titles. Academy also passed mounted pilot and release
checks. Fixtures cover overflow rows and opponent damage panels. Rapid
bot admission during connection exposed a separate reliable queue overflow.

#### RU10 secondary interfaces

[Pause and controls](../jkx-presentation-source-inventory.md#ru10-pause-and-controls)
now share a retained label pass across all four variants. Two-client
Vulkan checks covered both arena strips, settings, vote and team dialogs,
local timer suppression and return to gameplay.
[Character and saber setup](../jkx-presentation-source-inventory.md#ru10-character-and-saber-setup)
now retain the name editor, captions, hilt lists, selection overlays
and campaign style descriptions around live model views. Both Academy
modes passed the dual hilt correction. [Retained text and pictures](../jkx-presentation-source-inventory.md#ru10-retained-text-and-pictures)
cover campaign credit cards, mission panels and both arena score lines.
The inventory gate rejects direct native primitives and static white
images. [Home credits and network layout](../jkx-presentation-source-inventory.md#ru10-home-credits-and-network-layout)
passed on all three original credit routes and both arena variants.
The Academy style rewards showed complete text for Fast and Strong.

The [artwork audit](../jkx-presentation-source-inventory.md#ru10-artwork-audit)
reduced 39 literal candidates to 20 across 70 pages.
[Geometry and labels](../jkx-presentation-source-inventory.md#ru10-geometry-and-labels)
cover list rails, flat focus and caption strips, Force ranks and Siege
headings. [Panels and exports](../jkx-presentation-source-inventory.md#ru10-panels-and-exports)
cover settings, warnings, host windows, Academy rails and retired bitmap
exports. Two clients verified Korriban class, objective and briefing pages.
The 18 helper sites only localize text. [Sliders and indicators](../jkx-presentation-source-inventory.md#ru10-slider-and-indicator-geometry)
cover the controls and HUD audit. [Named appearance controls](../jkx-presentation-source-inventory.md#ru10-named-appearance-controls)
replace the 64 numbered picture and fill layers. The document positions
the lists and frames around the model preview. The creation pages use
a retained fill for the plain white swatch. RU11 owns integrated qualification.
Retail skips the legacy big font and ignores the unstyled Force background.
Keep the absent `sound/misc/nomenu.wav` dependency explicit.

#### RU11 integrated qualification

[Combined-install checks](../jkx-presentation-source-inventory.md#ru11-integrated-session-checks)
covered four homes at three aspect ratios, both campaign restores, both
arenas, reconnect and loose precedence. Keep
[single-title bank isolation](../jkx-presentation-source-inventory.md#single-title-bank-isolation)
and [home localization](../jkx-presentation-source-inventory.md#home-language-coverage)
separate from installer qualification. [Follow-up checks](../jkx-presentation-source-inventory.md#ru11-follow-up-checks)
cover charge, expiry, mounting, tutorials and reloads. The
[input gate](../jkx-presentation-source-inventory.md#input-and-focus)
and [initialization](../jkx-presentation-source-inventory.md#startup-and-sound-lifecycle)
passed. [Round results and muted wipe](../jkx-presentation-source-inventory.md#ru11-siege-round-and-audio)
passed on Korriban, Kejim and Yavin. The two remaining
[unlinked menus](../jkx-presentation-source-inventory.md#ru11-menu-ownership-audit)
are console-only team orders. [Loading, damage and credits](../jkx-presentation-source-inventory.md#ru11-progress-projected-feedback-and-credits)
cover all four loading routes, both SP locks, Academy vehicle panels
and automatic credit return. [Campaign entry and Duel](../jkx-presentation-source-inventory.md#ru11-campaign-entry-and-duel)
cover both SP starts, both arena hosts, Duel and a repeatable three-player
Power Duel matchup. The [full resolver review](../jkx-presentation-source-inventory.md#ru11-full-resolver-review)
reconciled the single closing scan with the final edits at schema 6
revision 797. All 14,007 bindings passed the fingerprint and link checks.

Qualification limits and reproduction checks

- Networking owns live package transfer. With HTTP enabled and a packed
  pure arena, serve an extra PK4 over throttled loopback, cancel, retry and
  check progress reset and pure restart. This stage tested transfer state
  in fixtures. Its engine disables HTTP.
- The native asset importer reports the missing `sound/misc/nomenu.wav`
  cue. Check the original error-menu actions against the winning PK3
  entries if another retail revision supplies it. Do not invent a sound.
- The input owner verified controller mapping and focus with the retained
  fixture. For physical hardware, use a focused interactive session and
  repeat the four home switches. Hidden runs intentionally reject unfocused
  device input. Sound evidence comes from mixer traces.
- The UI inventory tracks console-only team orders separately. Recheck
  those layouts if a reachable retail entry point is identified. Complex
  portraits, illustrations, textured ornaments and movies stay as art.

#### Conversion and drawing boundary

- Keep retail interpretation in the native converter. Use the existing
  JKX generators for repository-owned templates and component composition.
  Put generated documents under `content/jkx/guis/menu/` and
  `content/jkx/guis/hud/`. Retain the normal virtual paths and package
  precedence. Do not fork upstream generators or commit extracted artwork.
- Replace standalone bitmap lines, borders, boxes, fills, gradients, ticks,
  wedges, arcs, simple symbols and text throughout the menus, loading screens
  and HUD. Use retained styles, geometry and localized font runs, including
  hover, selection, disabled and animated states. Preserve proportions,
  stroke widths, layering and original aspect behavior. Reuse generic
  primitives for bars, clipping and animation. Extend the shared retained
  runtime only for a demonstrated, title-neutral capability.
- Leave detailed illustrations, levelshots, portraits, intricate logos,
  textured ornaments, movies and complex icons intact. Reference those
  assets from the document. For a mixed bitmap with inseparable lettering,
  record the dependency and keep the original image until separately
  approved. Avoid double text and destructive image processing.
- Native code may publish state, timestamps, localized identifiers, actions,
  world projections and handles for existing 3D previews. Documents own
  visible layout, text, drawing order, clipping, interpolation and fades.
  No JK-specific screen-space draw calls, per-frame primitive command
  streams or native HUD textures hidden behind a retained wrapper.
  Preserve world effects, lighting, model rendering and gameplay timing.

#### Qualification and evidence

Update schema 6 and the owning crosswalks in coherent groups during this
campaign. Use the [manual refresh procedure](../jkx-sourcemap-qualification.md#manual-playtest-refresh)
for bounded edits and focused checks. Distinguish converted resources,
reachable UI, visual fidelity and live verification. Preserve prior evidence
and review the actual changed callers. Reserve the comprehensive scan for
RU11. Recheck blockers, links, dashboard generation, publication and pinning
after that scan. This exception to deferred playtest bookkeeping applies to
this campaign only.

Use batched compilation and fixtures. At close compare matched views at
4:3, 16:9 and ultrawide, with varied HUD scale, long translations and
accented glyphs. Check mouse, keyboard, controller and focus traversal.
Exercise JK2-only, JK3-only and combined installations, loose and packaged,
with Classic and Stock choices. Use the existing staged Vulkan runtime,
isolated profiles and JKX maps only. Include Kejim Post, Yavin1, an SP
restore, FFA Raven and an Academy arena. Check that the selected home
survives repeated session cycles without stale HUD, audio or input.
Record remaining complex art separately from unfinished simple elements.


### Completion campaign

**XC0–XC10 reviewed · XC11 stopped after grouped qualification.** The [dependency review](../jkx-sourcemap-qualification.md#xc0-review) reopened ten outcomes. All 140 registered decision checks have source resolutions. The [XC10 audit](../jkx-sourcemap-qualification.md#xc10-dependency-and-ownership-audit) renewed 58 blocked and 117 inactive outcomes and routed 509 placement conflicts. Academy cinematic fire has a receiver but still needs the scene cast. The [XC11 grouped run](../jkx-sourcemap-qualification.md#xc11-qualification) reproduced and corrected scripted crouch selection. The [grouped gameplay probes](../jkx-sourcemap-qualification.md#xc11-grouped-gameplay-probes) covered script equipment, emitter suspension, arena jump rejection and remote Jedi gait. The [last encounter](../jkx-sourcemap-qualification.md#xc11-stopping-point) failed remote boot clearance. Lock playback and the remaining optional runs are unverified. The repeat full scan was cancelled.

**Historical intake.** At [XL442](https://github.com/mrnuku/jkx-sourcemap-db/tree/f2656c83c45a2c8abde256dbe096a482ea0eebe6), the four variant audits contain 3,717 implemented, 99 partial, one missing, 67 blocked and 117 inactive outcomes. The 100 actionable outcomes span 29 responsibilities. Of the 67 blocked outcomes across 54 responsibilities, 8 are JK2SP, 7 JK2MP, 17 JK3SP and 35 JK3MP. These are unweighted counts. The GitHub table measures weighted implementation and the [dashboard](../jkx-sourcemap.md) reports verification separately.

| Step | Intake | Work and exit check |
|---|---:|---|
| XC0 | 67 blocked, 117 inactive | Complete. Recheck every dependency and caller, including held-only groups. Compare pinned Raven, OpenJK, current JKX, native Q4 and effective archive inventories. Classify stale evidence, newly actionable work, internal or renderer prerequisites, missing media, unreachable paths and external dependencies. Confirm inactivity independently. Deliver [automatic blocker invalidation](#automatic-blocker-invalidation) and refresh the queue. |
| XC1 | 110 actionable after XC0 | Complete. [Decision register](../jkx-sourcemap-qualification.md#xc1-decision-register) covers all 110. Give each outstanding decision a stable finding under its existing responsibility, variant and outcome. Record source and target blocks, discrepancy, dependency, owner, deterministic test and live scenario. Recount after XC0. Each finding has one primary owner and a reproducible closure condition. |
| XC2 | 72 decisions in nine groups | Complete. [Shared prerequisites and handoff](../jkx-sourcemap-qualification.md#xc2-shared-prerequisites). Implement shared prerequisites in dependency order, starting with those unlocking several consumers. Check renderer interfaces, vehicle state, collision, replication, importer capabilities and media availability. Send released findings to their owning milestones and retest dependents. |
| XC3 | 13 | [Ten implemented, three held](../jkx-sourcemap-qualification.md#xc3-settings-and-client-state). Finish client configuration, UI settings, cvar registration and server change handling. Check defaults, pending changes, replication, reconnect and resets before consuming state in menus. |
| XC4 | 16 | [Implemented, live checks pending](../jkx-sourcemap-qualification.md#xc4-effects). Close continuous effects and delayed scheduling first, then emission and sound. Verify attachment lifetime, timing, random sampling, collision and teardown through shared BSE execution. Preserve existing visual enhancements. |
| XC5 | 11 | [Ten implemented, one held](../jkx-sourcemap-qualification.md#xc5-gait-and-events). Academy SP needs the t1_sour cast and weapon cue receiver. XC11 checks grounded contact, remote playback, interruption and replay correction. |
| XC6 | 6 | [Script and death handoffs](../jkx-sourcemap-qualification.md#xc6-script-and-death-handoffs). Late callbacks exercised in both campaigns and Academy MP. XC11 checks seat orders, pose, corpse handoff and terminal effects. |
| XC7 | 6 plus reopened work | [Conditional worlds and operators](../jkx-sourcemap-qualification.md#xc7-conditional-worlds-and-operators). Corridor, effect conversion and standalone flight checks passed. XC11 checks live routes, operator transitions and emitter playback. |
| XC8 | 28 plus reopened work | [Retained menu inventory](../jkx-sourcemap-qualification.md#xc8-retained-menu-inventory). Input, focus, conditions, groups, layout, lifecycle, paint, hacking and Siege images reviewed. Keep unresolved document routes separate from runtime evidence. |
| XC9 | 20 | [Menu execution](../jkx-sourcemap-qualification.md#xc9-menu-execution). All 24 action, owner draw, script state, cue and transition findings reviewed. Recheck hardware input and live menu handoffs at XC11. |
| XC10 | Recompute | Repeat the dependency and exclusion audit. Reopen stale decisions, review residual ownership conflicts and newly reachable callers, and resolve or route every finding to its owner. No unassigned actionable work or pending blocker reviews may pass this gate. |
| XC11 | All affected variants | Run the complete sourcemap and fixture checks and grouped Vulkan gameplay regressions in the matching staged runtime. Record build identity, map, inputs, outcome, verification and remaining release risks separately. Return failures to their owners before assessing release readiness. |

XC1 registered 140 decision checks, including scope and qualification questions. They divide across XC3 (21), XC4 (21), XC5 (13), XC6 (15), XC7 (12), XC8 (34) and XC9 (24). The original intake column counts outcomes. Each finding belongs to one milestone even when a shared prerequisite affects several.

For XC2, use the prerequisite index in `.tmp/sourcemap/findings.json`. Check shared graph admission before emission or sound, pose phase before cue timing, and mounted operator identity before weapon grants. Resolve arena snapshots before remote visibility and hacking feedback. Separate static submap hulls from runtime selection and late script registration from precompiled bindings. Keep the Join and save feeder contracts together for the RmlUi work after settings. Route work to the owning milestone as soon as its prerequisite is available.

XC3–XC9 partition the original 100 outcomes exactly once. Reopened outcomes change the live totals. Keep the [XL queue](#xl-implementation-and-ownership) for discovery, dependencies and placement evidence. Use the XC milestones to select work. Verify retail decisions before sharing execution. Preserve the existing common-first order and both SP and MP regression controls.

Work one responsibility family through its outstanding findings. Aim for one to three related milestones per turn, with independent shared, SP and MP assignments where useful. Report findings closed, outcomes newly implemented, reopened dependencies and remaining checks. A partial outcome earns no extra headline credit as its findings close. Finish it only after every applicable decision has evidence. A new review must close a finding, identify a concrete discrepancy or establish a reproducible dependency.

#### Deferred blocker review

Revisit the [58 blocked outcomes at XC10](../jkx-sourcemap-qualification.md#xc10-dependency-and-ownership-audit) in a later campaign. Keep the 117 inactive paths separate. Group the current records by the dependency that would unlock them, retaining each variant, owner and regression check.

- Check which missing assets can be resolved when both retail games are installed. Verify rigs, attachment points, effects and sounds against their consumers. Preserve independent installations.
- Assess native renderer support for per-view player fading, fog range, selective glow and the Academy automap.
- Trace missing gameplay and script callers, including Outcast MP walker transformation, Academy terrain, fighter damage bounds, server settings and cinematic firing.
- Keep unavailable retail content blocked where neither title supplies a compatible asset. Record what evidence would reopen it.

This note schedules no implementation and changes no sourcemap status.

#### Automatic blocker invalidation

Use the [schema 6 held outcome checks](../jkx-sourcemap-qualification.md#held-outcome-checks) at each grouped handoff. External service edits refresh on the next JKX adapter connection.

1. Store stable dependency IDs and reviewed fingerprints for each blocked outcome. Include the dependent variant, owner, failing check, source/target or capability, last evidence and revision. Track absent assets by logical path and effective archive inventory, and missing callers by the relevant dispatch or registration site.
2. Maintain a reverse dependency index. On edits, checkpoint, startup with a changed pin, or a changed source, asset or capability inventory, compare affected inputs with their reviewed versions. Queue affected outcomes once, including held-only groups. A missing fingerprint or removed binding also requires review. Preserve unaffected siblings, prior evidence and sharing reviews.
3. Show **pending blocker review** separately on the dashboard and in the local queue with the changed dependency and affected IDs. Keep the previous status until review. Make the completion check fail on unresolved invalidations. Never infer implementation, verification or inactivity from a changed dependency.
4. Re-run the recorded check. If the dependency clears, return incomplete work to the owning campaign as missing or partial. Renew a genuine blocker with current evidence, owner and next check. Award implementation only after reviewing the consumer. Revisit inactive entries when reachability changes.
5. Exercise changed, removed, newly supplied and unchanged dependencies, multi-consumer fan-out, variant isolation, repeated events, checkpoint/restart and explicit resolution. Use JK3MP `presentation.hack-progress` as a regression case. The converter reads `usetime` and the player tracks a deadline. Verify the trigger path, replicated clocks, cancellation and HUD separately.

### XL implementation and ownership

**XL0 complete.** The [schema 6 intake](https://github.com/mrnuku/jkx-sourcemap-db/tree/cdcde455d6ed5de3db43539662542c8164e46817) covers 1,383 responsibilities. Of the 386 actionable variant outcomes, 371 were partial and 15 missing. The split was 79 JK2SP, 68 JK2MP, 106 JK3SP and 133 JK3MP. Planning does not change implementation credit. The [X record](#cross-subsystem-completion-campaigns) preserves earlier checks and outstanding dependencies.

Use the [XL queue](../jkx-sourcemap-qualification.md#discover-completion-batches) for stable IDs. Order numbers change as work closes. The [completion campaign](#completion-campaign) sets execution order. The table shows outstanding outcomes by variant, preceding batches with overlapping variants, separately held outcomes and first file reviews. A later batch touching the same file must check its own callers. An empty prerequisite column means no registered earlier work for that group. Verify external prerequisites at intake.

- Exercise menu lifecycle and focus before controls and delayed actions. Controls and replicated settings feed join and preview. Verify retained match state before objective widgets. Check the [MP interface dependencies](../jkx-presentation-source-inventory.md) for Siege equipment, vehicle threat data and late joining.
- Establish script registration, task lifetime and dispatch before actor orders or interrupted scenes. Check the pose owner before replaying animations, corpse handoff and character previews. Check the inventory and actor state before NPC weapon and Jedi decisions.
- Exercise effect scheduling before sampling and primitive submission. Verify world placement before ambient effects. Preserve current renderer, sound, lighting, saber and projectile enhancements.
- Verify rider ownership before mounted fire. Keep passenger handoff and turret tags, independent NPC weapon commands, legacy walker rigs and Wampa captive release as separate prerequisites for their held outcomes. Recheck the Galak media and original versus OpenJK dispatch before counting any Academy MP boss phase.

**XL1 menu.** [Classic controls](../jkx-presentation-source-inventory.md#xl1-classic-menu-controls) resolved all six assigned placement conflicts. [Layout and conditions](../jkx-presentation-source-inventory.md#xl1-menu-layout-and-conditions) cover imported datapad controls, Academy mission and loadout predicates and both arena setup pages. [Activation and focus](../jkx-presentation-source-inventory.md#xl1-menu-activation-and-focus) covers bound Tab, authored control traversal, campaign Help and preview, MP setup transfers, name dismissal and capture release. [Dynamic menu presentation](../jkx-presentation-source-inventory.md#xl1-dynamic-menu-presentation) covers Classic cursor bounds, appearance slots, focus colour, tier motion and the retained Academy galaxy screen. The 28 outcomes remain partial. [Briefing and summary](../jkx-presentation-source-inventory.md#xl1-retained-briefing-and-summary) now share the retained tier document with native speaker rendering. [Retained loadout](../jkx-presentation-source-inventory.md#xl1-retained-loadout) covers Academy Force, weapons, tutorials, Back and confirmation. [Retained arena setup](../jkx-presentation-source-inventory.md#xl1-retained-arena-setup) binds both games' original player setup frames, portrait lists and scrollbars to RmlUi. [Academy character editor](../jkx-presentation-source-inventory.md#xl1-academy-character-editor) follows the Custom button through list selection, preview, Apply and Back. Recheck live userinfo, class and team overrides with the preview batch. Trace save/load predicates and callbacks with actions and widgets.

**XL2 script.** [Loop dispatch](../jkx-mission-source-inventory.md#xl2-script-dispatch) restores immediate entry and guarded polling in both campaigns and Academy MP. [Motion groups](../jkx-mission-source-inventory.md#xl2-motion-groups) support delayed mover joins. [Arena restart](../jkx-mission-source-inventory.md#xl2-arena-restart) isolates JK3MP interpreter lifetimes. [Cross-file task routing](../jkx-mission-source-inventory.md#xl2-task-routing) shares names across synchronous RUN calls. [FLUSH continuations](../jkx-mission-source-inventory.md#xl2-flush-continuations) detach synchronous children, conditionals and loops. [Nested task calls](../jkx-mission-source-inventory.md#xl2-nested-task-calls) propagate synchronous completion and FLUSH through DO. [Parallel task channels](../jkx-mission-source-inventory.md#xl2-parallel-task-channels) join concurrent movement, rotation and speech. [Actor task channels](../jkx-mission-source-inventory.md#xl2-actor-task-channels) track animation and navigation replacements. [Facing and location](../jkx-mission-source-inventory.md#xl2-facing-and-location) separate actor turns from contact polling and preserve server warning behavior. [Behavior and playback](../jkx-mission-source-inventory.md#xl2-behavior-and-playback) join advance-fight and ROFF orders. [Runner identity](../jkx-mission-source-inventory.md#xl2-runner-identity) separates the sender from the activator. [Computed callbacks](../jkx-mission-source-inventory.md#xl2-computed-callbacks) resolve parameters and string variables through linked map programs. [Map sources](../jkx-mission-source-inventory.md#xl2-map-behavior-sources) link initial parameters and assignments across runners. [Behavior names](../jkx-mission-source-inventory.md#xl2-behavior-names) preserve USE and DELAYED reads, copies and NPC orders. [Receiver group lifetime](../jkx-mission-source-inventory.md#xl2-receiver-group-lifetime) covers registration and later AFFECT joins. [Independent callbacks](../jkx-mission-source-inventory.md#xl2-independent-callbacks) resolve receiver tasks across script runs and restore. [Animation assignment order](../jkx-mission-source-inventory.md#xl2-animation-assignment-order) restores immediate campaign holds and explicit joins. [AFFECT registration](../jkx-mission-source-inventory.md#xl2-affect-registration) routes recipient task names before dispatch. [Receiver lifetime](../jkx-mission-source-inventory.md#xl2-receiver-lifetime) guards callbacks and loop clears across saves and alias replacement. [AFFECT operands](../jkx-mission-source-inventory.md#xl2-affect-operands) resolve parameter receivers and validate nested dispatch independently of target names. [Retained polling](../jkx-mission-source-inventory.md#xl2-retained-polling) covers signed repetitions, zero waits and nested task sleeps. Check mixed SET operands next.

**XL3 widgets.** [Academy saber editor](../jkx-presentation-source-inventory.md#xl3-saber-editor) restores the original multiplayer layout in RmlUi with matching hilt and swatch hit areas. The [next three batches](../jkx-presentation-source-inventory.md#xl3-widget-navigation) added arena feeder keys and Academy briefing drag feedback, restored the retained campaign saber screens and moved shared artwork into jk3. The [edit and focus batches](../jkx-presentation-source-inventory.md#xl3-edit-fields-and-style-focus) cover arena name entry, proportional cursor painting and campaign style selection. The [movement binding batches](../jkx-presentation-source-inventory.md#xl3-movement-bindings) import the four retail layouts and wire the retained controls to native input. The [attack and weapon batches](../jkx-presentation-source-inventory.md#xl3-attack-and-weapon-bindings) add title-specific rows and tab selection. The [Force, inventory and quick-key batches](../jkx-presentation-source-inventory.md#xl3-force-inventory-and-quick-keys) cover the remaining PC binding groups. The [input options](../jkx-presentation-source-inventory.md#xl3-input-options) batches cover mouse, joystick, run and autoswitch. The [Classic pause](../jkx-presentation-source-inventory.md#xl3-classic-pause) batches connect campaign and arena navigation. [Quit and Leave](../jkx-presentation-source-inventory.md#xl3-quit-and-leave) now route confirmed actions. [About and Vote](../jkx-presentation-source-inventory.md#xl3-about-and-vote) now use live arena data and native ballot commands. [Call Vote](../jkx-presentation-source-inventory.md#xl3-call-vote) now exposes General, Game Type, Map and Kick in both arenas. [Campaign storage](../jkx-presentation-source-inventory.md#xl3-campaign-storage) now uses the two Classic save and load browsers. [Classic Setup](../jkx-presentation-source-inventory.md#xl3-classic-setup) covers Video 1, Sound and Defaults. [Video 2, gameplay options and language](../jkx-presentation-source-inventory.md#xl3-video-options-and-language) now use the four PC layouts. [Widget input and Siege scroll](../jkx-presentation-source-inventory.md#xl3-widget-input-and-siege-scroll) covers option stepping, campaign and arena list navigation and the Academy Siege frame. [Binding and edit fields](../jkx-presentation-source-inventory.md#xl3-binding-and-edit-fields) closes capture and editing across four variants at source level. [List feeders and option controls](../jkx-presentation-source-inventory.md#xl4-list-feeders-and-option-controls) covers save and arena selection, shared capture timing and the four PC slider layouts. [Text metrics and scrolling](../jkx-presentation-source-inventory.md#xl4-text-metrics-and-scrolling) covers Classic captions, campaign capture and the Siege description. [Academy loadout fields and Siege equipment](../jkx-presentation-source-inventory.md#xl4-loadout-fields-and-siege-equipment) adds independent Force scrolling and three equipment lists. [Classic Rules](../jkx-presentation-source-inventory.md#xl4-classic-rules) covers both MP topic readers and identifies the dormant Outcast SP widget. Retain animated previews and front-end navigation for presentation. [Driver information and Setup audio](../jkx-presentation-source-inventory.md#xl4-driver-information-and-setup-audio) restores the Classic SP action, the MP dialog and per-event interface samples. Keep MP front-end routing and generic scripts open. [Video continuations and focus](../jkx-presentation-source-inventory.md#xl4-video-continuations-and-focus) covers in-game warnings, conditional controls and arena navigation. [XL5 sights, optics and weapon poses](../jkx-presentation-source-inventory.md#xl5-sights-optics-and-weapon-poses) covers retained sight ranges, mounted targeting, SP goggles and hand interpolation. [XL6 campaign sabers and equipment](../jkx-presentation-source-inventory.md#xl6-campaign-sabers-and-equipment) covers the retained icons and focus art, SP owner drawing, signed grants, NPC pickups and mounted projection. [XL7 Classic menu actions](../jkx-presentation-source-inventory.md#xl7-classic-menu-actions) restores campaign shortcuts, authored control cues, Academy planet motion and arena character actions. [XL8 Effect drawing](../jkx-presentation-source-inventory.md#xl8-effect-drawing) restores retained popup art, title-specific Controls defaults, tail rebounds, target beams and Academy arena polygons. [XL9 Droid dispatch](../jkx-npc-source-inventory.md#xl9-droid-dispatch) updates profiles, mouse orders and Mark behavior alongside [retained Force allocation](../jkx-presentation-source-inventory.md#xl9-force-allocation). The [XL10-19 pass](../jkx-presentation-source-inventory.md#xl10-campaign-character) connects actor events, campaign creation, arena feedback and browser history. [XL4, XL7 and XL20–27](../jkx-presentation-source-inventory.md#xl20-siege-objectives) separate Academy Siege Objectives from Class, restore animal exits, align mounted aim and correct creature, probe and Galak decisions. Keep cloud media and overlapping explosion shakes open. [Team briefing and effects](../jkx-presentation-source-inventory.md#xl30-team-briefing) covers XL1, XL2, XL4, XL5, XL7, XL8, XL11, XL12, XL16 and XL26. Check Siege role changes, effect timing and script reads together at qualification. Keep the absent Mark rigs and Outcast ground profiles in scope. Keep generic menu script and cinematic support open for the retained UI owner. Remote tint and lock timing require network data, and Academy goggles still lack three source images. Group 15-20 related work packages per turn into one JKX implementation commit and one matching register checkpoint. Pin separately when the register requires the implementation hash.

**XL grouped review.** [Retained movie windows and Duel feedback](../jkx-presentation-source-inventory.md#xl40-retained-movies), runner expiry and [SP gait](../jkx-npc-source-inventory.md#xl40-gait) share a qualification checkpoint. Original movie consumers, remote visibility and ankle timing remain open.

**XL Classic UI and feedback.** [Original cursor stages, creation flow and match feedback](../jkx-presentation-source-inventory.md#xl50-classic-cursors) and [linked shader clocks](../jkx-mission-source-inventory.md#xl50-shader-clocks) share a build. Visual, remote and authored switch checks remain pending.

**XL grouped Classic presentation.** [Setup, network art, radar, preview and effect clocks](../jkx-presentation-source-inventory.md#xl60-classic-setup), [visibility](../jkx-npc-source-inventory.md#xl60-actor-cues) and [campaign input](../jkx-mission-source-inventory.md#xl60-script-state) passed focused checks. Live qualification remains grouped.

**XL grouped host and actor pass.** Reviewed 39 queued outcomes in 16 groups. [RmlUi host slots](../jkx-presentation-source-inventory.md#xl70-arena-slots), [actor orders](../jkx-npc-source-inventory.md#xl70-actor-orders) and [water friction](../jkx-vehicle-source-inventory.md#xl70-liquid-friction) passed focused checks. Live qualification remains grouped. Damage-source replication, effect graphs and missing rig media remain open.

**XL grouped pass.** [Force template controls, vehicle brackets and burst timing](../jkx-presentation-source-inventory.md#xl80-force-templates) and [campaign target conditions](../jkx-mission-source-inventory.md#xl80-target-reads) passed focused checks. Live qualification remains open.

**XL grouped pass.** [Arena difficulty, rocket locks, lights and scepter marks](../jkx-presentation-source-inventory.md#xl90-arena-difficulty) and [live script targets](../jkx-mission-source-inventory.md#xl90-live-targets) passed focused checks. Live qualification remains open.

**XL100.** [Force training and match results](../jkx-presentation-source-inventory.md#xl100-force-training), [rank visibility](../jkx-force-source-inventory.md#xl100-training-ranks), [receiver waits and task flushing](../jkx-mission-source-inventory.md#xl100-receiver-waits) and particle evaluation passed focused checks. Qualify both menus, duel review, live script interruption and reconverted line effects together.

**XL110.** [Training input, team HUD and electricity](../jkx-presentation-source-inventory.md#xl110-training-input), [rank keys](../jkx-force-source-inventory.md#xl110-rank-keys) and [actor callbacks](../jkx-mission-source-inventory.md#xl110-actor-callbacks) passed focused checks. Include title switching, Siege timing, callback reassignment and forked electrical effects in live qualification.

**XL120.** [Animated panels, targeting and effect admission](../jkx-presentation-source-inventory.md#xl120-animated-panels), [Force materials](../jkx-force-source-inventory.md#xl120-force-materials) and [RUN channels](../jkx-mission-source-inventory.md#xl120-run-channels) passed focused checks. Live playback and remote HUD checks remain pending.

**XL130.** [Classic materials, reticles and effects](../jkx-presentation-source-inventory.md#xl130-classic-materials) and [live operands](../jkx-mission-source-inventory.md#xl130-live-operands) passed focused checks. Regenerate changed converter outputs for grouped gameplay checks.

**XL140.** [RmlUi setup, roster art, attacker replies and oriented particles](../jkx-presentation-source-inventory.md#xl140-setup-commands) and [scripted NPC movement](../jkx-mission-source-inventory.md#xl140-scripted-axes) passed focused checks. Both player pages and control materials were refreshed. Regenerate the vehicle effects before grouped live qualification.

**XL150.** [Outcast RmlUi artwork, arena feedback and FX](../jkx-presentation-source-inventory.md#xl150-outcast-emblem), [script task ownership](../jkx-mission-source-inventory.md#xl150-receiver-ownership) and [Tavion’s ground ripples](../jkx-jedi-source-inventory.md#xl150-ground-ripples) passed focused checks. Refresh the duelists before grouped Vulkan checks. Child RUN and CAMERA joins remain open.

**XL160.** [Classic Controls, optics and walker flashes](../jkx-presentation-source-inventory.md#xl160-controls), [camera task joins](../jkx-mission-source-inventory.md#xl160-camera-tasks) and [free mode votes](../jkx-modes-source-inventory.md#xl160-free-modes) passed focused checks. Grouped live checks remain pending.

**XL442.** [Arena settings and actor feedback](../jkx-presentation-source-inventory.md#xl442-arena-settings-and-actor-feedback). Grouped menu, action, config, orders, pose, fx-clock, fx-sample and ambient. Check title switches, listener settings, actor hearing and fire timing.

**XL441.** [Feeder scrolling and Outcast flight](../jkx-presentation-source-inventory.md#xl441-feeder-scrolling-and-outcast-flight). Grouped menu, action, config, flight, world, ambient, fx-clock and fx-sample. Check paging and drag in each title, remote donor replacement, flight release and conditional child collision.

**XL440.** [Classic list controls and actor feedback](../jkx-presentation-source-inventory.md#xl440-classic-list-controls-and-actor-feedback). Grouped menu, action, config, orders, pose, death, fx-clock and fx-sample. Check feeder input across all four variants, Academy creature feet, copied bodies, jump cues and delayed lights.

**XL439.** [Server dialogs and combat timing](../jkx-presentation-source-inventory.md#xl439-server-dialogs-and-combat-timing). Grouped menu, action, config, orders, pose, fx-clock, fx-sample and ambient. Check Classic browser and host dialogs, Academy MP contact and gait at different rates, and Kejim effects together.

**XL438.** [Paint clock and world effects](../jkx-presentation-source-inventory.md#xl438-paint-clock-and-world-effects). Grouped menu, action, orders, pose, script, fx-clock, fx-sample, ambient and world work. Check Academy menu reversals and NPC poses alongside runner timing, stop orders and submap target resolution.

**XL437.** [Saber setup and actor effects](../jkx-presentation-source-inventory.md#xl437-saber-setup-and-actor-effects). Grouped menu, action, config, script, death, fx-clock, fx-sample and ambient. Verify saber motion, live NPC operands, AF handoff and Kejim emitters together.

**XL436.** [Classic video and character surfaces](../jkx-presentation-source-inventory.md#xl436-classic-video-and-character-surfaces). Grouped menu, action, config, script, pose, world, death, fx-clock, fx-sample and ambient. Check flare visibility, Tavion skins, corpse shells and Siege destruction after asset refresh.

**XL435.** [Downloads and actor presentation](../jkx-presentation-source-inventory.md#xl435-downloads-and-actor-presentation). Grouped menu, action, config, script, pose, world, fx-clock, fx-sample and ambient. Check download cancellation, gaze release, emplacement warnings and Post explosions together. Rechecked mounted-fire dependencies against both Academy modes.

**XL434.** [Connection and campaign effects](../jkx-presentation-source-inventory.md#xl434-connection-and-campaign-effects). Grouped menu, action, config, orders, fx-clock, fx-sample, ambient and mounted-fire. Check both connection frames, partial NPC input, Base runner activation and linked vehicle launches. Academy cloud shapes need the missing source image.

**XL433.** [Retry dialogs and contact effects](../jkx-presentation-source-inventory.md#xl433-retry-dialogs-and-contact-effects). Grouped menu, action, config, script, fx-clock, fx-sample and world. Restored Classic password challenges, outside clicks, computed SP orders, safe removal, jet cues, MP saber graphs and cut smoke. Check rejected connections, orders and late-join impacts together.

**XL432.** [Classic notices and impact feedback](../jkx-presentation-source-inventory.md#xl432-classic-notices-and-impact-feedback). Grouped menu, action, config, fx-clock, fx-sample, ambient, death and mounted-fire. Ported Classic warning frames and Academy melee graphs, aligned arena falling figures and delayed impact credit, and reviewed Outcast droid deaths. Check dismissal, contact, falling and seat changes together in Vulkan.

**XL431.** [Academy Mods and arena feedback](../jkx-presentation-source-inventory.md#xl431-academy-mods-and-arena-feedback). Grouped menu, action, config, fx-sample, flight, world and mounted-fire. Imported the Academy pause Mods page and warning path, restored arena saber cues, smoothed dropped objectives and corrected the impact origin. Reviewed the Academy SP flight dispatch. Check video cancellation, list input, MP sound positioning, mover drops, possession and delayed ram deaths together in Vulkan.

**XL430.** [Multiplayer titles and NPC cues](../jkx-presentation-source-inventory.md#xl430-multiplayer-titles-and-npc-cues). Grouped menu, action, config, orders, pose, fx-clock, fx-sample and ambient work. Restored the Classic MP title pages, isolated name editor decoration, applied grounded crouch limits, selected Academy NPC event banks and moved scripted blasts onto authored stages. Release, 2,341 retained checks, 163 interaction checks, 169 scene checks and native RBSP, gait, combat, Raven text and BSE fixtures passed. Staged game SHA-256 starts with 1D9C4F30CCA7. A fresh arena-actors export published 5,005 files. Model events for eight profiles, recovery clips and named duelists passed. Check direct navigation, NPC contact and overlapping effects in the grouped Vulkan run.

**XL429.** [Academy Profile and flight](../jkx-presentation-source-inventory.md#xl429-academy-profile-and-flight). Grouped the menu, action, config, flight, script, fx-clock, fx-sample and ambient queues. Reviewed mounted-fire dependencies separately. The retained editor follows the retail profile, custom player and saber pages. Release and native RBSP, ICARUS, rider, combat, Raven text and BSE tests passed alongside 2,333 retained checks, 163 interaction checks and 167 model scene checks. Staged game SHA-256 starts with EA74B43F5A5F. Check real menu navigation, model framing, SP flight release, computed hand props, overlapping shots and arena smoke timing in the grouped Vulkan run.

**XL428.** [Classic Setup and arena callbacks](../jkx-presentation-source-inventory.md#xl428-classic-setup-and-arena-callbacks). Grouped the RmlUi Mods list, Defaults and video restart layouts, deferred actions, [arena NPC callback registration](../jkx-mission-source-inventory.md#xl428-classic-setup-and-arena-callbacks), positional audio and [speeder water movement](../jkx-vehicle-source-inventory.md#xl428-classic-setup-and-arena-callbacks). Release, 2,328 retained checks, 163 interaction checks, 162 model scene checks and native RBSP, ICARUS, rider, combat, Raven text and BSE fixtures passed. Both native controls exports added three labels in each of four languages. Staged game SHA-256 starts with 5390D31DE9EE. Real menu input, water recovery, callback execution, positional playback and grouped Vulkan runs remain pending.

**XL427.** [Player Setup and shared effects](../jkx-presentation-source-inventory.md#xl427-player-setup-and-shared-effects). Restored the Outcast Player group, arena download controls and Academy warning placement. Rechecked delayed effect clocks, target-fed callbacks, Outcast actor cues, submap transforms, camera history, speeder friction and fighter exhaust. The retained gate passed 2,248 checks. Release, RBSP, ICARUS, Raven text, BSE, rider, combat, 163 interaction and 162 model scene checks passed. Staged game SHA-256 starts with 422AF3C5154D. Physical input, regenerated fighter profiles, animation contacts and grouped Vulkan runs remain pending.

**XL426.** [Arena options and Academy views](../jkx-presentation-source-inventory.md#xl426-arena-options-and-academy-views). Both Classic arena menus use multiplayer settings and warning layouts. Academy global fog respects view range. Computed campaign orders and visible vehicle projectile effects use native execution. The retained gate passed 2,153 checks and the native BSP and script fixtures passed. Regenerated content and visual comparisons remain pending.

**XL425.** [Controls and actor effects](../jkx-presentation-source-inventory.md#xl425-controls-and-actor-effects). Classic RmlUi restores title and mode specific tab highlights, group fades and video warning actions. Linked effects, Academy corpse positioning, multipart skins, trooper cues and mounted rocket media share this review. The retained gate passed 1,943 checks. The two-client Vulkan infantry and late join fixture passed. Classic menu visuals still need live comparison.

**XL424.** [Arena controls and NPC playback](../jkx-presentation-source-inventory.md#xl424-arena-controls-and-npc-playback). Both Classic multiplayer controls pages use the converted MP banks and original tab order. Includes 59 Outcast and 63 Academy binding rows, campaign gait playback, arena infantry discharge timing and 14 additional effect graphs. The retained gate passed 1,868 checks. Keep Vulkan menu comparisons, NPC boot contact and two-client infantry checks pending.

**XL423.** [Classic navigation and actor fields](../jkx-presentation-source-inventory.md#xl423-classic-navigation-and-actor-fields). Grouped both campaign toolbars, computed script fields, 12 additional effect graphs and Academy arena exit diagnostics. Release passed 1,862 retained checks, 160 scene checks, interaction, combat, particle, BSP and Raven text fixtures. Staged DLL matches linked output. Pending Vulkan checks include return routes, actor fields, effect lifetimes and final round messages.

**XL422.** [Controls and contact effects](../jkx-presentation-source-inventory.md#xl422-controls-and-contact-effects). Grouped both campaign device and preference panels, delayed loop selection, eight contact graphs and Academy arena infantry poses. Checked 21 option labels, hints and vertical positions against converted definitions. Release retained gate, scene (160 checks), interaction, combat, particle, BSP and Raven text fixtures passed. Pending Vulkan checks include sliders, delayed loop replacement, tail contacts and remote infantry. Network event history still limits rejected jump correction.

**XL421.** [Classic bindings and script operands](../jkx-presentation-source-inventory.md#xl421-classic-bindings-and-script-operands). Grouped both campaign binding layouts, computed ICARUS operands, impact graphs, vehicle team checks and rider blends. All 54 Outcast and 51 Academy binding labels and vertical positions matched converted data. Release retained gate, scene (160 checks), interaction, combat, particle, BSP and Raven text fixtures passed. Pending Vulkan checks include binding capture and device handoff, delayed actor orders, hit-only children, team impacts and remote boarding.

**XL420.** [Multiplayer modes and event dispatch](../jkx-presentation-source-inventory.md#xl420-multiplayer-modes-and-event-dispatch). Restored the shipped host and Join mode lists in Classic RmlUi, empty-map navigation, name limits and Solo selection. Grouped computed ICARUS workers, five campaign effect graphs, walker destruction, arena rocket timing and remote jump cues. Release retained gate (1,714 checks), scene (159 checks), interaction, combat, particle, BSP and Raven text fixtures passed. Live Vulkan checks pending after effect refresh, including remote infantry, rejected jump and delayed script orders.

**XL419.** [Classic demos and actor dispatch](../jkx-presentation-source-inventory.md#xl419-classic-demos-and-actor-dispatch). The Classic MP demo list, Outcast Jedi voices, Academy MP walker pursuit and computed ICARUS tasks passed source review. Release scene (159 checks), interaction, combat, particle, BSP, Raven text and retained UI fixtures passed. Both controls exports resolved three additional strings in four languages. Pending live checks include recording playback, regenerated actors and delayed script orders.

**XL418.** [Move demonstrations and effects](../jkx-presentation-source-inventory.md#xl418-move-demonstrations-and-effects). Academy MP Moves, shield and chrome projection, SP student colors and moving model effect graphs. The retained UI gate and the Release scene, interaction, combat, particle, BSP and Raven text fixtures passed. Live model, effect and shield checks pending after asset refresh.

**XL417.** [Classic play and Solo](../jkx-presentation-source-inventory.md#xl417-classic-play-and-solo). Retained multiplayer navigation, Rules, Academy Solo, arena Jedi selection, pilot feedback and bomber pulses. Native controls export verified in English, French, German and Spanish for both titles. Release module hash matched the staged DLL. The retained UI gate, network checks, 156 model scene checks, 163 interaction checks, particle math, BSP, combat and Raven text fixtures passed. Live UI, offline transport, remote visuals and effect playback pending.

**XL416.** [Classic host and simulation](../jkx-presentation-source-inventory.md#xl416-classic-host-and-simulation). Both retained host layouts, linked ICARUS destinations, SP flyby explosion timing and Academy MP water jumps. Retained gate, 140 scene checks, particle, combat, BSP and Raven text fixtures passed. Release stage hash matched. Live host interaction, effect playback, callback dispatch and network correction pending.

**XL415.** [Server browser and vehicle effects](../jkx-presentation-source-inventory.md#xl415-server-browser-and-vehicle-effects). Restored Classic joinserver layouts for both MP titles, Academy burner lifetimes, MP water movement and droid death ordering. Native control exports added 38 strings per title and language in four languages. Retained gate, 137 scene checks, particle, combat, BSP and Raven text fixtures passed. Release stage hash matched. Live qualification pending.

**XL414.** [Find Player and scripted movers](../jkx-presentation-source-inventory.md#xl414-find-player-and-scripted-movers). Both Classic MP browsers search rosters. Academy arena movers push through native physics and infantry consume forced attacks. Restore original Outcast spotlight and arena beam graphs. Release compilation, 134 retained scene checks, retained gate, particle, combat, BSP and Raven text fixtures passed. Staged game module hash matched. Live checks pending.

**XL413.** [Classic favorites and actor feedback](../jkx-presentation-source-inventory.md#xl413-classic-favorites-and-actor-feedback). This group touches 15 queue families including pose and rider binding reviews. Add the Classic browser action row and New Favorite popup, restore campaign saber gait selection, Outcast point emitters, Academy flybys and rider loops, and synchronize repeating Siege brush trajectories. The Release DLL matches the staged module at 9C274B0E0D65. Retained checks (1,608), scenes (133), interaction (163), server browser, combat policy, RBSP, text and BSE passed. Native conversion preserved eight existing language tables and added eight labels apiece. Live and visual qualification pending. Find Player currently opens the existing filter.

**XL412.** [Classic passwords and world effects](../jkx-presentation-source-inventory.md#xl412-classic-passwords-and-world-effects). Grouped review covers 15 XL queue families including a binding-only pose review. Restore the JK2MP and JK3MP RmlUi password dialog, Outcast Jedi variants, SP arc endpoints, Academy crystal shield stages, Interrogator death effects, scripted humanoid ragdoll eligibility, Siege brush tracks and pilot engine cues. Release game DLL matches stage at 03D6C92908C8. Retained checks (1,606), scenes (131), interaction (163), policy, RBSP, text, droid export and BSE passed. Four new labels per table in eight Classic tables. Native Jedi, Jedi2 and JediTrainer exports succeeded with yellow, orange and purple saber names and lieutenant, lieutenant and commander ranks. Live qualification and full outcome closure pending.

**XL411.** [Server information and frame events](../jkx-presentation-source-inventory.md#xl411-server-information-and-frame-events). Restore multiplayer RmlUi popup feedback and original labels, campaign effect graphs, animation cue filtering, ROFF note order and Academy pilot prediction. Release DLL matches stage at A86372EE924E. Native conversion added five labels in each of eight tables with existing lines preserved. Retained checks (1,602), scenes (130), interaction (163), policy, RBSP, text and BSE passed. Live qualification pending.

**XL410.** [Classic menus and arena effects](../jkx-presentation-source-inventory.md#xl410-classic-menus-and-arena-effects). Share the Academy video between retained screens and restore original section feedback in both campaigns. Batch train visibility, named prop motion, blast and smoke conversion, exhaust, shield lines and NPC flechettes. Release and staged game DLL match at B8FE7906A8C7. Native scenes (124), interaction (163), policy, RBSP, text and BSE checks passed. Staged gameplay review pending.

**XL409.** [Classic Setup and gameplay](../jkx-presentation-source-inventory.md#xl409-classic-setup-and-gameplay). Restore campaign Setup panels, row focus, conditional audio controls and restart feedback. Group Valley cylinder curves, Seeker effects, pilot limits and mounted pause clocks. Release and staged DLL match at D484515CC854. Retained UI (1,598), native scenes (119), interaction (163), policy, RBSP, text and BSE checks passed. Live review pending.

**XL408.** [Host controls and arena effects](../jkx-presentation-source-inventory.md#xl408-host-controls-and-arena-effects). Grouped Classic host editing, sounds, pickup projectors, shield expiry, [scripted props](../jkx-mission-source-inventory.md#xl408-host-controls-and-arena-effects) and [weather and submap filters](../jkx-world-source-inventory.md#xl408-host-controls-and-arena-effects). Release and staged DLL match at 6DA7083C8EA2. Retained gate (1,574), native scenes (119), interaction (163), policy, RBSP, text and BSE checks passed. Vulkan bolt-effects conversion produced 25 Outcast and 30 Academy outputs. Gameplay checks remain pending.

**XL407.** [Classic video and effect visibility](../jkx-presentation-source-inventory.md#xl407-classic-video-and-effect-visibility) restores campaign Video 1 and the deferred warning, arena effect visibility and Academy mechanical stats. [Registered skips](../jkx-mission-source-inventory.md#xl407-classic-video-and-effect-visibility) passed in both campaigns after reload. Check the original menu layout, distant marks and refreshed droid bindings live.

**XL406.** [Driver info and script assignments](../jkx-presentation-source-inventory.md#xl406-driver-info-and-script-assignments) covers Classic campaign driver panels, Academy arena script admission and blade colors, walker impacts and missing retail assets. Check live backend switching, late joins, converted NPCs and near and far projectile hits.

**XL405.** [More Video and arena admission](../jkx-presentation-source-inventory.md#xl405-more-video-and-arena-admission) covers Classic campaign calibration, arena latency controls, Academy replica contacts and particle counts. Check the original menu framing, remote admission and contact timing, and refreshed effect graphs in live qualification.

**XL404.** [Voice banks and mounted combat](../jkx-presentation-source-inventory.md#xl404-voice-banks-and-mounted-combat) groups Classic Setup voice selection, server popup layouts, character audio fallback, Academy script assignment joins, rider poses, drop timing, impact attribution and bolt heads. Release build and staged DLL hashes agree. Retained UI, scene, scrolling, RBSP and particle math checks passed. The targeted native exports produced 29 Outcast labels per retail language and 22 bolt assets. Live audio, host interaction, rider replication, scripted interruption and moving effects remain in grouped qualification.

**XL403.** [Campaign options and advanced host](../jkx-presentation-source-inventory.md#xl403-campaign-options-and-advanced-host) covers the two Classic campaign option layouts, inline Outcast host controls and Academy Advanced. Named ROFF dependencies, arena sample and note handling, rocket patrol lighting and NPC firing timing share this qualification group. Check the controls in-game, patrol lighting after a fresh export, multiplayer replication and scripted interruptions in the grouped live run.

**XL402.** [Campaign sound and arena options](../jkx-presentation-source-inventory.md#xl402-campaign-sound-and-arena-options) includes SP skeletal train playback, scaled cylinder detail, Vjun effects and Academy arena flame damage. Release and retained UI, BSE, RBSP, combat and Raven text fixtures passed. Group live mixer, host, cart, glider, reflector, generator and Fett checks after fresh exports.

**XL401.** [Arena settings and scripted props](../jkx-presentation-source-inventory.md#xl401-arena-settings-and-scripted-props) covers Classic host options, externally animated breakables, ignition, generator rings and vehicle lights. Release, retained UI, BSE, combat and native converter checks passed. Verify refreshed media, session settings and prop playback in grouped play.

**XL400.** [Campaign setup and shields](../jkx-presentation-source-inventory.md#xl400-campaign-setup-and-shields) restores the two campaign Setup pages, Academy student combat profiles and breath, arena shield replay and delayed joint effects. Release and focused UI, combat, BSE and BSP checks passed. Verify the retained frames, fresh cast and breath media, remote field corrections and portal timing in grouped play.

**XL390.** [Video warning and flight replay](../jkx-presentation-source-inventory.md#xl390-video-warning-and-flight-replay) restores the campaign warning panels, Academy Seeker profile and attack cues, both arena shrapnel paths and ship debris. Release, retained UI, BSE, projectile and converter fixtures passed. Check the warning, newly converted assets and first remote bounce in grouped play.

**XL380.** [Host controls and body queue](../jkx-presentation-source-inventory.md#xl380-host-controls-and-body-queue) restores Classic numeric host entries, Power Duel selection, campaign music tokens, corpse attachments and hull rings. Release and focused fixtures passed. Live network and visual checks remain open.

**XL370.** [Campaign saves and arena contacts](../jkx-presentation-source-inventory.md#xl370-campaign-saves-and-arena-contacts) covers Classic load previews, arena contact replay, returning hilts, camera cues and vehicle sound timing. Focused fixtures passed. Live visual and network checks remain open.

**XL360.** [Classic load and probe effects](../jkx-presentation-source-inventory.md#xl360-classic-load-and-probe-effects) restores Classic save and arena rows, campaign frame and score control, Academy contacts and probe effects. Release and focused fixtures passed. Visual checks and foot contact measurements remain open.

**XL350.** [Classic controls and trails](../jkx-presentation-source-inventory.md#xl350-classic-controls-and-trails) restores skin scrolling and saber focus, Duel and Siege host choices, emitter spacing and speeder decisions. Release and focused fixtures passed. Live review remains open.

**XL340.** [Creation and flight](../jkx-presentation-source-inventory.md#xl340-creation-and-flight) groups Classic RmlUi creation, host controls, Sight, loops and fighter control. Focused fixtures passed. Visual, audio and network checks remain open.

**XL330.** [Classic menus and combat](../jkx-presentation-source-inventory.md#xl330-classic-menus-and-combat) groups campaign difficulty, Quick Bots, levelshots, droid effects, captive release and Academy MP firing. Focused fixtures passed. Live review remains open.

**XL320.** [Classic motion and shared decisions](../jkx-presentation-source-inventory.md#xl320-classic-motion-and-shared-decisions) groups Academy rank and character transitions, campaign skip and spawning, droid clocks, arena votes, relics, effect scheduling and fighter handoff. Release and focused fixtures passed. Live qualification remains open.

**XL311.** [Campaign prompts and movement decisions](../jkx-presentation-source-inventory.md#xl311-campaign-prompts-and-movement-decisions) covers key notifications, shield edges, navigation pushes and fighter roll. Release, native fixtures and staged briefing checks passed. Remote dimensions and gameplay remain open.

**XL310.** [Classic load navigation and actor state](../jkx-presentation-source-inventory.md#xl310-classic-load-navigation-and-actor-state) covers SP menu routing, campaign frame operands, arena rosters and previews, beast contact timers and sound scheduling. Release, native fixtures and the retained gate passed. Live checks remain grouped.

**XL300.** [Classic confirmation and campaign callbacks](../jkx-presentation-source-inventory.md#xl300-classic-confirmation-and-campaign-callbacks) group SP quit screens, arena portraits and ballots, skip dependencies, protocol droids and cylindrical dust emission. Release, native fixtures, session gate and localized menu export passed. Live actor, particle and connected checks remain pending.

**XL290.** [Classic campaign entry and actor bindings](../jkx-presentation-source-inventory.md#xl290-classic-campaign-and-actor-bindings) cover RmlUi title panels, scripted props and operands, astromechs, Academy arena traces and tint scope. Release, retained and native fixtures passed. Live rig, UI, sound and duel checks remain grouped for qualification.

**XL280.** [Classic save browser and CTY](../jkx-presentation-source-inventory.md#xl280-classic-saves-and-runner-effects), [spark and explosion graphs](../jkx-world-source-inventory.md#xl280-classic-saves-and-runner-effects) and [creature contact](../jkx-npc-source-inventory.md#xl280-classic-saves-and-runner-effects) passed focused checks. Live Vulkan, passenger and mounted grant checks remain pending.

**XL270.** [Classic campaign routes](../jkx-presentation-source-inventory.md#xl270-classic-navigation-and-creature-effects), [Seeker orders and creature effects](../jkx-npc-source-inventory.md#xl270-classic-navigation-and-creature-effects), [CTY and brush damage](../jkx-modes-source-inventory.md#xl270-classic-navigation-and-creature-effects) passed focused checks. Arena media refresh and live Vulkan checks remain pending.

**XL260.** [Academy RmlUi previews](../jkx-presentation-source-inventory.md#xl260-classic-previews-and-actor-dispatch), [guard and idle orders](../jkx-npc-source-inventory.md#xl260-classic-previews-and-actor-dispatch), [Power Duel and Siege](../jkx-modes-source-inventory.md#xl260-classic-previews-and-actor-dispatch) and [tractor beams](../jkx-world-source-inventory.md#xl260-classic-previews-and-actor-dispatch) passed focused checks. Live Vulkan checks remain pending.

**XL250.** [Academy creation and particle impacts](../jkx-presentation-source-inventory.md#xl250-academy-creation-and-particle-impacts), [mechanical orders](../jkx-npc-source-inventory.md#xl250-mechanical-orders-and-lethal-damage), [mode votes](../jkx-modes-source-inventory.md#xl250-arena-mode-votes) and [setting notices](../jkx-systems-source-inventory.md#xl250-arena-setting-notices) passed focused checks. Live qualification remains pending.

**XL240.** [Classic campaign selection and emitter timing](../jkx-presentation-source-inventory.md#xl240-classic-campaign-selection), [script thresholds](../jkx-mission-source-inventory.md#xl240-campaign-thresholds) and [mounted camera](../jkx-vehicle-source-inventory.md#xl240-rider-focus) passed focused checks. Live qualification remains pending.

**XL230.** [Classic server information, target replication and explosion feedback](../jkx-presentation-source-inventory.md#xl230-server-information), [campaign protection and arena aliases](../jkx-mission-source-inventory.md#xl230-protection-and-targets) and [Rancor pain](../jkx-npc-source-inventory.md#xl230-rancor-pain) passed grouped checks. Live qualification remains pending.

**XL220.** [RmlUi character layers, arena feedback, effects and scale](../jkx-presentation-source-inventory.md#xl220-classic-layers-and-dependencies), [mechanical attacks and capture](../jkx-npc-source-inventory.md#xl220-mechanical-attacks-and-capture), [team votes](../jkx-modes-source-inventory.md#xl220-team-rule-votes) and [retail media gates](../jkx-world-source-inventory.md#xl220-retail-media-gates). Native fixtures passed. Live checks remain grouped.

**XL210.** [Retained menu motion](../jkx-presentation-source-inventory.md#xl210-retained-menu-motion) covers character zoom, saber panels, vote hover and tier rendering. Focused fixtures passed. Live comparison remains grouped.

**XL200.** [RmlUi rosters, arena order, server status and character previews](../jkx-presentation-source-inventory.md#xl200-host-and-previews) and [computed fields and linked callbacks](../jkx-mission-source-inventory.md#xl200-callbacks) passed focused checks. Live qualification remains grouped.

**XL190.** [RmlUi host controls and radar](../jkx-presentation-source-inventory.md#xl190-host-and-radar), [spatial operands](../jkx-mission-source-inventory.md#xl190-spatial-operands), [flight](../jkx-npc-source-inventory.md#xl190-flight) and [scepter effects](../jkx-jedi-source-inventory.md#xl190-scepter-effects) passed focused checks. Live qualification remains grouped.

**XL180.** [Academy RmlUi results](../jkx-presentation-source-inventory.md#xl180-academy-results), [script operands](../jkx-mission-source-inventory.md#xl180-live-script-operands), [Rancor and Galak](../jkx-npc-source-inventory.md#xl180-rancor-and-galak), [rider strikes](../jkx-vehicle-source-inventory.md#xl180-rider-strikes) and [Siege hull damage](../jkx-modes-source-inventory.md#xl180-siege-hull-damage) passed focused checks. Live qualification remains grouped.

**XL170.** [Original menu shaders, server scores and effect clocks](../jkx-presentation-source-inventory.md#xl170-classic-artwork), [script group assignments](../jkx-mission-source-inventory.md#xl170-grouped-script-assignments) and [mechanical patrols and mutant breath](../jkx-npc-source-inventory.md#xl170-mechanical-patrols-and-breath) passed focused qualification. Live checks remain grouped.

<!-- JKX XL begin -->
<!-- XL schedule 12e2c1d8c61e81bd19d714950a404932a78a8278e56946996ee64f57b4a8d5ba -->

XL0 found 0 actionable outcomes in 0 batches, 58 blocked and 117 inactive. The placement review covers 10,177 active JKX targets, including 0 scope conflicts. File reviews include 54 candidates, 399 mixed and 39 irregular files.

| Order | Batch | Shared check | After | JK2SP | JK2MP | JK3SP | JK3MP | Held | Files | Conflicts |
|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|

Held-only groups equip (1), pose (4), config (3), preview (1), join (1), match (1), siege (1), droid (12), capture (3), mech (6), mount (3), mounted-fire (8), flight (1), world (5), ambient (2), view (4), volumes (2).

Residual file reviews have no active implementation batch. Start with the most conflicts and check shared consumers before any move. Review includes candidates and files with conflicts. Controls are other mixed or irregular files.

| Primary area | Review | Controls | Conflicts |
|---|---:|---:|---:|
| npc | 8 | 59 | 0 |
| presentation | 8 | 95 | 0 |
| saber | 8 | 29 | 0 |
| world | 6 | 73 | 0 |
| player | 5 | 26 | 0 |
| combat | 4 | 9 | 0 |
| jedi | 4 | 18 | 0 |
| mission | 4 | 26 | 0 |
| force | 2 | 25 | 0 |
| vehicle | 2 | 11 | 0 |
| weapon | 2 | 40 | 0 |
| network | 1 | 1 | 0 |
| bots | 0 | 5 | 0 |
| modes | 0 | 19 | 0 |
| systems | 0 | 2 | 0 |

<!-- JKX XL end -->

**Closeout.** Revisit blocked outcomes with an owner and reproducible check, and review inactive decisions for applicability. Clear or justify remaining conflicts by block, target and actual variants. Retain mixed dispatchers with evidence. Compare grouped regression results across all four variants with the [L7 baseline](../jkx-sourcemap-qualification.md#l7-binding-review). Reconcile outstanding bindings and report gameplay credit, placement and verified behavior independently. Keep the 60% per-variant gates.

### Cross-subsystem completion campaigns

Historical X0–X12 evidence and frozen intake follow. The [XL schedule](#xl-implementation-and-ownership) supersedes this execution order.

**X0.1** reviewed 37 outcomes across 14 responsibilities. [Item feedback](../jkx-sourcemap-qualification.md#x0-item-feedback) records 28 source closures and the live checks. The generated row keeps nine partial outcomes visible. Revisit these with their owners before closing X0.

- Inventory and replication own signed ammo debt in all four variants. Check a negative grant followed by replenishment through travel and replay without aliasing infinite ammo.
- Campaign equipment and conversion own both death-drop reviews. Check Mark declarations per title, then hilt metadata and color through a death and reclaim.
- Academy campaign triggers and audio own team-restricted volumes, E-Web and remote view hints, and missing locked-weapon recordings. Check allowed and denied use, then audit the three clip IDs.
- Academy arena contact owns nonplayer pickup eligibility. Exercise an unarmed NPC against an old weapon drop with and without the authored allowance.

Keep the remaining qualification checks for rejected prediction, death drops, reticle feedback, sounds and expiry against the authoritative result.

**X1.1** reviewed 34 variant outcomes across ten responsibilities. The [effect scheduling review](../jkx-presentation-source-inventory.md#x1-effect-scheduling) records the changes and [qualification](../jkx-sourcemap-qualification.md#x1-effect-checks) separates observed results from queued checks. All 30 partial and four missing outcomes stay in the generated queue.

- Native BSE and conversion own `effect-curves`, `effect-delay`, `effect-emission`, `effect-collision` and `effect-death`. Compare non-sprite envelopes, burst spacing, trail density at two speeds and impact versus timeout children. No separate probe head producer was found.
- Client effects and audio own `effect-lifetime`, `continuous-effects` and `effect-sound`. Check slot exhaustion, moving brush centers, late-join light retirement and hidden actor speech independently.
- Academy SP actor and media owners retain `effect-loop` and `looped-fx-restore`. Check interrupted and restored pulses, then trace the sword, mutant breath and Kothos triggers.

Revisit the open scheduler paths as their primitive and actor inputs become available.

**X1.2, first geometry batch** reviewed 24 outcomes. [Particle geometry](../jkx-presentation-source-inventory.md#x1-particle-geometry) and [qualification](../jkx-sourcemap-qualification.md#x1-geometry-checks) cover all four `presentation.effect-bezier` outcomes and JK3MP `presentation.effect-electricity` at source. Nineteen partials remain.

- BSE and conversion own `effect-tail`, `effect-light` and the other three `effect-electricity` outcomes. Check bounce continuity, offscreen light lifetime and relative bolt movement.
- Weapon and view presentation own `effect-cylinder` and `effect-flash` with the converter. Compare attached radii and additional runner flashes through the existing accessibility controls.

**X1.2, second geometry batch** reviewed 22 outcomes. [Trail and beam geometry](../jkx-presentation-source-inventory.md#x1-trail-and-beam-geometry) and [batch checks](../jkx-sourcemap-qualification.md#x1-trail-and-beam-checks) cover 15 source implementations. The regenerated X1.2 retains 26 partial outcomes across the two batches.

- Converter and BSE owners still need moving normal offsets in all four variants and custom beam graphs and spark rebound ranges in both campaigns. Check a rotating bolt and a clipped beam with optional glow.
- Academy MP vehicle prediction and saber presentation own the optional vehicle box and clipped dynamic mark paths. Verify the debug bounds and fragment lifetimes separately.

**X1.3, Aim, charge and release** reviewed 35 outcomes across 13 responsibilities. Twenty advanced at source level. See [aim and release](../jkx-presentation-source-inventory.md#x1-aim-charge-and-release), [weapon dispatch](../jkx-weapon-source-inventory.md#x1-weapon-dispatch) and [batch checks](../jkx-sourcemap-qualification.md#x1-aim-and-release-checks).

- Weapon presentation owns interpolation between separate hand clips. Compare upper-body transitions and interrupted holsters in all four variants.
- UI and world targeting owners need retained slider bounds, mounted overrides, authored tint and remote allegiance checks. Compare hidden targets, fog and team changes. SP optics needs a light-level input for the goggles meter. Academy MP seat replication needs the remote lock clock checked across a pilot change.

**X1.4, Follow projectiles to impact** reviewed 22 outcomes across 12 responsibilities. Twelve advanced at source level. Academy MP has no active release caller for `weapon.lob-solution`. See [projectile presentation](../jkx-presentation-source-inventory.md#x1-projectile-presentation), [weapon decisions](../jkx-weapon-source-inventory.md#x1-projectile-decisions), [point weapons](../jkx-world-source-inventory.md#x1-point-weapon-repeats) and [checks](../jkx-sourcemap-qualification.md#x1-projectile-checks).

**X1.4 follow-up** closed the other nine source outcomes across four responsibilities. See [actor impacts and debris](../jkx-presentation-source-inventory.md#x1-actor-impacts-and-debris), [arena rifle defense](../jkx-weapon-source-inventory.md#x1-arena-rifle-defense) and [checks still requiring gameplay](../jkx-sourcemap-qualification.md#x1-actor-and-debris-checks). Keep earlier X1 geometry and aiming dependencies with their named owners.

**X2.1, Equip, strike and deflect** reviewed 15 outcomes across nine responsibilities. Fourteen advanced at source. See [equipment checks](../jkx-sourcemap-qualification.md#x2-equipment-checks). Academy SP `presentation.hilt-choice` stays partial pending the campaign UI entry point. Check that `UI_ResetSaberCvars` on new character creation restores `single_1` with an empty offhand and leaves loaded characters alone.

X3 casting and feedback advanced 20 variant outcomes including the recovered Outcast SP Speed trail. See [X3 Force checks](../jkx-sourcemap-qualification.md#x3-force-checks).
The [remaining X3 batch](../jkx-sourcemap-qualification.md#x3-force-orders-and-mastery) covered eleven outcomes, including the D6 Holocron lifecycle reconciliation. Runtime verification remains independent of implementation.
The [first X4 pose batch](../jkx-sourcemap-qualification.md#x4-actor-poses) advanced 18 of 19 outcomes. Keep presentation.deferred-models partial until the Q4 model manager exposes a bounded memory budget.
The [X4 mounted poses and holds batch](../jkx-sourcemap-qualification.md#x4-mounted-poses-and-holds) advanced four of eleven outcomes. Outcast random crew appearance needs the original segmented models.
The [X4 actor scale and arena receiver batch](../jkx-sourcemap-qualification.md#x4-actor-scale-and-arena-receivers) advanced four more outcomes. Retain the two partials in X4.1. The model manager needs bounded allocation headroom for Outcast's deferred models. Academy MP needs a replicated scale change for scripted movers. Revisit with those owners.

The [X4 event dispatch and animation batch](../jkx-sourcemap-qualification.md#x4-event-dispatch-and-animation-cues) advanced 17 of 25 outcomes. Retain the eight partials for rig media, frame event support and speculative movement corrections.

The [X4 damage and corpse cleanup batch](../jkx-sourcemap-qualification.md#x4-damage-and-corpse-cleanup) advanced 15 of 25 outcomes. Revisit the ten partials with campaign droid media, isolated figure physics, health-bar visibility and arena corpse and shield replication.

The [X5 dialogue and voice routing batch](../jkx-sourcemap-qualification.md#x5-dialogue-and-voice-routing) advanced 18 of 20 outcomes. Revisit `npc.flee-voice` with verified Jawa audio and `npc.probe-chatter` with an Academy arena probe controller.

The [X5 script registration and ordered dispatch batch](../jkx-sourcemap-qualification.md#x5-script-registration-and-ordered-dispatch) advanced 8 of 30 outcomes. Keep the 22 partials in scope for dynamic bindings, cross-program joins, loop scheduling, property operands and tournament restart isolation.

The [X5 scene interruption batch](../jkx-sourcemap-qualification.md#x5-interrupt-skip-and-resume-scenes) advanced Academy campaign camera zoom. Keep the 19 partial outcomes for callback joins, actor media, render flags, mover cues and authored activation checks.

The [first X6 loading and text pass](../jkx-sourcemap-qualification.md#x6-load-media-and-compose-text) advanced 17 of 31 outcomes across all four variants. The [second X6 overlay and menu data pass](../jkx-sourcemap-qualification.md#x6-overlays-and-menu-data) advanced 10 of 16. The [third pass](../jkx-sourcemap-qualification.md#x6-media-and-session-layers) advances the remaining 20 source outcomes for loading, media, console feedback and layer ordering. The [Classic menu pass](../jkx-sourcemap-qualification.md#x6-menu-input-and-lifecycle) added typed controls, Academy mission actions and preview transitions across the eight **Open, navigate and close menus** responsibilities. Keep their 32 outcomes partial. The [capture and conditions pass](../jkx-sourcemap-qualification.md#x6-menu-capture-and-conditions) covered local editor release, named campaign pages, nested Help, tier predicates and Siege team controls. The [menu event pass](../jkx-sourcemap-qualification.md#x6-menu-event-scripts) connected active datapad, mission, arena Force and Siege controls. The [layout pass](../jkx-sourcemap-qualification.md#x6-menu-layout-and-visibility) connected the two arena player pages and campaign visibility groups. The [character and control pass](../jkx-sourcemap-qualification.md#x6-character-and-control-editing) connected arena name editing, portrait scrolling, campaign part choices and retail Force commands. The [settings and text pass](../jkx-sourcemap-qualification.md#x6-settings-and-text) covered bounded sliders, screenshot preferences, campaign text scrolling, arena fonts and published server settings. Keep the remaining binding, preview, text layout and settings gaps open. The [campaign completion and libraries pass](../jkx-sourcemap-qualification.md#x6-campaign-completion-and-libraries) advanced 12 of 16 source outcomes. The [failure and scale pass](../jkx-sourcemap-qualification.md#x6-failure-and-scale) closed the remaining four source outcomes in **Save, restore and finish a mission**. The [X7 server and match setup pass](../jkx-sourcemap-qualification.md#x7-server-and-match-setup) advanced both clients' filtering and connection decisions plus Academy rotation. The procedural trail awaits random terrain. Keep the 18 partial setup outcomes in the return queue alongside earlier presentation work. The [X7 command and announcement pass](../jkx-sourcemap-qualification.md#x7-commands-and-announcements) closed 19 outcomes. Retain the five SP command, MP tell and Outcast order follow-ups. The [X7 follow, scores and rotation pass](../jkx-sourcemap-qualification.md#x7-follow-scores-and-rotation) closed 16 outcomes. Keep nine open, including winner retention, remote status, obituary detail and delayed snapshot flags. Outcast skirmish records require a verified launch context. The [X7 flags and objectives pass](../jkx-sourcemap-qualification.md#x7-flags-and-objectives) advanced nine outcomes. Seven remain partial across brush filters, pain scripts, Outcast CTY, radar threats and class equipment. The [X8 scripted actor placement pass](../jkx-sourcemap-qualification.md#x8-scripted-actor-placement) advanced twelve outcomes. Ten remain partial across relocation, callbacks, damage permissions and retargeting. Remote player visibility and collision need multiplayer protocol support. The [X8 navigation and orders pass](../jkx-sourcemap-qualification.md#x8-navigation-and-orders) advanced 15 of 24 outcomes. Yavin1b resumed the same navigation task through two nested inserts after reload. Pit passed the campaign restore regression. Keep the nine follow-ups for direct movement, aerial roles, foot placement, protected targets and push policy. [Investigate and form squads](../jkx-sourcemap-qualification.md#x8-investigate-and-form-squads) closed twelve Academy server outcomes at source. Revisit danger-response with sniper and grenadier dispatch. [Choose cover and engage](../jkx-sourcemap-qualification.md#x8-choose-cover-and-engage) closed twelve outcomes at source. Revisit hunt-and-kill with the Galak Mech lob attack. [Aim, equip and fire](../jkx-sourcemap-qualification.md#x8-aim-equip-and-fire) closed fifteen outcomes at source. Revisit mounted grants, gunner AI and unsupported windups with their equipment owners. [Patrol and reposition specialists](../jkx-sourcemap-qualification.md#x8-patrol-and-reposition-specialists) closed six Academy server decisions and two campaign shield outcomes at source. [Patrol and disable ground droids](../jkx-sourcemap-qualification.md#x8-patrol-and-disable-ground-droids) closed 21 source outcomes. [Acquire and pursue airborne targets](../jkx-sourcemap-qualification.md#x8-acquire-and-pursue-airborne-targets) closed 17 source outcomes. [Deploy sentries and seekers](../jkx-sourcemap-qualification.md#x8-deploy-sentries-and-seekers) closed 24 source outcomes. [Wake and pursue creatures](../jkx-sourcemap-qualification.md#x8-wake-and-pursue-creatures) advanced 19 source outcomes and separated three legacy media dependencies. [Capture and release victims](../jkx-sourcemap-qualification.md#x8-capture-and-release-victims) advanced 14 source outcomes and verified campaign Wampa contact. Seven outcomes remain partial. [Grouped X8 checks](../jkx-sourcemap-qualification.md#x8-grouped-qualification) covered both campaigns and Academy replication. Retain the seven residual batches for follow-up. [X9 tracking and pursuit](../jkx-jedi-source-inventory.md#x9-track-and-approach-opponents) reviewed 18 outcomes. Three spawn outcomes retain their cast and skin dependencies. [X9 reactions and counters](../jkx-jedi-source-inventory.md#x9-react-and-counter) reviewed 21 outcomes, including one inactive cue. [X9 boss phases](../jkx-jedi-source-inventory.md#x9-resolve-boss-phases) reviewed 24 outcomes. Five retain media gaps and six require the missing Academy mech assets. [X10 boarding and control](../jkx-vehicle-source-inventory.md#x10-boarding-and-control) reviewed 18 outcomes. Five remain open for passenger, rider pose, walker AI and camera work. [X10 mounted weapon control](../jkx-vehicle-source-inventory.md#x10-mounted-weapon-control) reviewed 18 outcomes. Eleven meet source criteria, one is inactive and six retain pose, camera, media or rig gaps. [X10 impacts and damage](../jkx-vehicle-source-inventory.md#x10-impacts-and-damage) reviewed 15 outcomes. Eleven meet source criteria, four retain terrain, shader and impact graph gaps. [X10 flight and recovery](../jkx-vehicle-source-inventory.md#x10-flight-and-recovery) reviewed 21 outcomes. Thirteen meet source criteria. Eight retain movement, media or actor dependencies. [X11 scene and visibility](../jkx-presentation-source-inventory.md#x11-scene-and-visibility) reviewed 23 outcomes. Thirteen meet source criteria. Ten retain rig, effect, fog, media or collision dependencies. [X11 camera and overlays](../jkx-presentation-source-inventory.md#x11-camera-and-overlays) reviewed 40 outcomes. Twenty-nine meet source criteria. Eleven retain effect, carrier or reflection work. [X11 breakage and ambience](../jkx-presentation-source-inventory.md#x11-breakage-and-ambience) reviewed 20 outcomes. Fourteen meet source criteria. Six retain graph, motor or rig dependencies. [X12 trajectories and triggers](../jkx-world-source-inventory.md#x12-trajectories-and-triggers) reviewed 11 outcomes. Nine meet source criteria. Both arenas retain a moving pellet replication gap. The first pass has reached X12. [X0 pickup follow-up](../jkx-weapon-source-inventory.md#x0-pickup-follow-up) revisited nine outcomes. Six meet source criteria. Both campaign Force crystal paths and Academy NPC equipment consumers remain open. Batch numbers shift when work closes.

Return to the X2.1 reset when character creation is available.

Work in campaign order. The scenario groups below come from [batch discovery](../jkx-sourcemap-qualification.md#discover-completion-batches). Read each bold subsystem as the prefix for the suffixes that follow it. Use the local JSON queue to select the actual variant and outcome IDs. Follow the [common-first order](#common-first-campaigns) within each group. Preserve existing visual enhancements and the Classic and Stock choices.

- **X0–X3** establish item events and effects before testing weapon, saber and Force responses. Reuse Pit, Pit2 and the two FFA arenas. Compare local, followed and remote actors.
- **X4–X6** check pose and event ownership before dialogue, script interruptions and interface changes. Use Kejim and Yavin to exercise save/load, cutscene skip, subtitles and mission transitions.
- **X7** checks team and match displays against replicated state, including rejected actions, spectator changes and reconnects. Carry forward the multiplayer campaign gates.
- **X8–X9** establish actor dispatch, movement and attack eligibility before duels and boss phases. Cover NPC opponents and the player. Use controlled fixtures for uncommon branches and compare difficulty settings.
- **X10–X11** check boarding, rider ownership, firing and ejection before camera, visibility and environmental changes. Use the vehicle arena and existing campaign scenes. Check restore and replay independently.
- **X12** closes remaining trigger and movement discrepancies and revisits dependencies across all campaigns. Reassign each newly discovered responsibility to the earliest applicable scenario. Record the owner and next observable check for any genuine blocker.

At each campaign boundary run its accumulated fixtures and grouped live checks on the matching staged build. Record actual behavior separately from code coverage. Follow [batched qualification](../jkx-sourcemap-qualification.md) and refresh the plan after the register changes.

<!-- JKX completion batches begin -->

172 responsibilities have 386 partial, missing or open variant outcomes in 36 batches. Another 35 outcomes are dependency-blocked. A responsibility can have both kinds of outcome. Counts are unweighted.

| Campaign | Batches | Responsibilities | JK2SP | JK2MP | JK3SP | JK3MP | Blocked |
|---|---:|---:|---:|---:|---:|---:|---:|
| X0 Item feedback | 1 | 2 | 1 | 0 | 1 | 1 | 0 |
| X1 Weapon presentation | 3 | 23 | 18 | 17 | 21 | 19 | 0 |
| X2 Saber presentation | 1 | 1 | 0 | 0 | 1 | 0 | 0 |
| X3 Force presentation | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| X4 Character feedback | 3 | 10 | 3 | 4 | 5 | 8 | 1 |
| X5 Speech and communication | 3 | 19 | 13 | 0 | 15 | 15 | 0 |
| X6 Campaign interface | 4 | 26 | 24 | 25 | 24 | 26 | 0 |
| X7 Multiplayer interface | 4 | 21 | 3 | 15 | 3 | 18 | 4 |
| X8 NPC intelligence | 7 | 30 | 9 | 0 | 15 | 22 | 6 |
| X9 Academy combat AI | 2 | 6 | 3 | 0 | 4 | 1 | 6 |
| X10 Mounted gameplay | 4 | 18 | 1 | 1 | 9 | 12 | 8 |
| X11 Environmental presentation | 3 | 15 | 4 | 5 | 8 | 10 | 7 |
| X12 Remaining exceptions | 1 | 1 | 0 | 1 | 0 | 1 | 3 |

| Batch | Qualification scenario | Outcomes | Responsibility IDs grouped by subsystem |
|---|---|---:|---|
| X0.1 | Pickup, rejection and selection | 3 | **weapon** pickup-touch, ammo-grant |
| X1.1 | Spawn, sustain and expire effects | 34 | **presentation** effect-lifetime, effect-sound, continuous-effects, effect-delay, effect-curves, effect-collision, effect-emission, looped-fx-restore, effect-loop, effect-death |
| X1.2 | Trace particle and beam geometry | 26 | **presentation** effect-cylinder, effect-electricity, effect-light, effect-oriented-particle, effect-tail, effect-flash, effect-polygon, target-beam |
| X1.3 | Aim, charge and release | 15 | **presentation** weapon-pose, reticle, crosshair-choice, zoom-mask, rocket-lock |
| X2.1 | Equip, strike and deflect | 1 | **presentation** hilt-choice |
| X4.1 | Bind actors and replay poses | 2 | **presentation** deferred-models, model-axis |
| X4.2 | Dispatch events and animation cues | 8 | **presentation** player-events, animation-cues · **npc** animation-events |
| X4.3 | Damage, death and corpse cleanup | 10 | **presentation** npc-death-effects, client-ragdoll, corpse-pose, shield-surface, actor-health-bars |
| X5.1 | Dialogue, alerts and voice routing | 2 | **npc** flee-voice, probe-chatter |
| X5.2 | Script registration and ordered dispatch | 22 | **mission** script-registry, sequence-dispatch, task-dispatch, named-task, runner-switch, loop, property-dispatch, interpreter-lifetime |
| X5.3 | Interrupt, skip and resume scenes | 19 | **mission** wait, skip-flush, sequence-flush, model-frames, animation, lower-animation, hand-props, render-flags, roff |
| X6.1 | Open, navigate and close menus | 32 | **presentation** menu-lifecycle, menu-actions, menu-focus, menu-sound, menu-conditions, menu-transitions, menu-layout, menu-groups |
| X6.2 | Open, navigate and close menus | 24 | **presentation** menu-paint, menu-override, display-input, menu-script-state, menu-script-delay, menu-cinematic |
| X6.3 | Configure character and controls | 22 | **presentation** menu-bind, menu-edit, menu-text, menu-text-scroll, menu-model-choice, menu-list |
| X6.4 | Configure character and controls | 21 | **presentation** menu-option, menu-preview, character-choice, ui-settings · **systems** cvar-registration, server-cvar-change |
| X7.1 | Join and configure a server | 18 | **presentation** server-refresh, server-status, arena-list, match-setup, team-selection, bot-list, client-config · **modes** vote-map |
| X7.2 | Route commands and announcements | 5 | **presentation** server-command-dispatch, direct-chat, team-orders |
| X7.3 | Follow, score and rotate players | 9 | **presentation** match-board, duel-opponent, lagometer, team-overlay, obituary |
| X7.4 | Carry flags and complete objectives | 7 | **presentation** flags, radar, siege-class · **modes** siege-brush-damage, siege-pain-trigger |
| X8.1 | Spawn and place scripted actors | 10 | **mission** actor-stats, damage-guards, retarget, actor-relocation |
| X8.2 | Navigate and accept orders | 9 | **mission** motion-input · **npc** follow-route, forward-gait, orders, stand-guard · **player** push-command |
| X8.3 | Investigate and form squads | 1 | **npc** danger-response |
| X8.4 | Choose cover and engage | 1 | **npc** hunt-and-kill |
| X8.5 | Aim, equip and fire | 4 | **npc** attack-delay, duel-fire · **mission** equip-weapon |
| X8.6 | Patrol and disable ground droids | 14 | **npc** droid-profile, mouse, mark1-fire, mark2-fire, mark1-corpse-fire, specialist-mark1, mark1-patrol, specialist-mark2, mark2-patrol, mark2-components |
| X8.7 | Capture and release victims | 7 | **npc** wampa-contact, rancor-contact, specialist-mutant, rancor-breakable, rancor-pursuit |
| X9.1 | Track and approach opponents | 3 | **jedi** spawn |
| X9.2 | Resolve boss phases | 5 | **jedi** scepter-contact, scepter-slam, sith-recharge · **npc** galak-dying, galak-laser |
| X10.1 | Approach, board and transfer control | 5 | **vehicle** rider-pose, ejection · **presentation** mounted-camera · **npc** walker-pursuit |
| X10.2 | Aim and fire mounted weapons | 6 | **vehicle** mounted-aim, rider-weapon · **presentation** vehicle-fire · **world** emplacement, map-turret |
| X10.3 | Respond to impacts and damage | 4 | **vehicle** mp-impact · **presentation** vehicle-shield, vehicle-impact |
| X10.4 | Control flight and recover | 8 | **vehicle** flight-control · **player** flight-dispatch · **npc** rocket-flight-control, jet-cycle, boba-flame · **world** fighter-flyby |
| X11.1 | Build the scene and cull surfaces | 10 | **presentation** client-world, mover-model, general-model, cloud-layer, animated-prop · **world** spotlight, weather, submap |
| X11.2 | Move the camera and blend overlays | 11 | **presentation** explosion-view, transient-fade, screen-tint, transport-shell |
| X11.3 | Break surfaces and update ambient effects | 6 | **presentation** moving-loops · **world** welder, effects |
| X12.1 | Move objects and test trigger volumes | 2 | **systems** trajectory-sampling |

**Blocked outcomes**

- X4 jk2sp `npc.random-appearance` / `rule`
- X7 jk3mp `bots.rmg-trail` / `rule`
- X7 jk2mp `presentation.postgame-record` / `rule`
- X7 jk3mp `presentation.automap` / `rule`
- X7 jk3mp `presentation.hack-progress` / `rule`
- X8 jk3mp `mission.solidity` / `visibility`
- X8 jk3mp `weapon.npc-fire` / `profile`
- X8 jk2sp `npc.creature-profile` / `legacy-media`
- X8 jk3sp `npc.creature-profile` / `legacy-media`
- X8 jk3mp `npc.creature-profile` / `legacy-media`
- X8 jk3sp `weapon.wampa-timing` / `rule`
- X9 jk3mp `npc.galak` / `campaign`
- X9 jk3mp `npc.galak` / `shield`
- X9 jk3mp `npc.galak-dying` / `rule`
- X9 jk3mp `npc.galak-gloat` / `rule`
- X9 jk3mp `npc.galak-laser` / `rule`
- X9 jk3mp `npc.galak-movement` / `rule`
- X10 jk3mp `vehicle.autonomous` / `behavior`
- X10 jk3sp `vehicle.oriented-hull` / `rule`
- X10 jk2mp `vehicle.mp-walker-boxes` / `rule`
- X10 jk2mp `presentation.walker-yaw` / `rule`
- X10 jk3mp `vehicle.turret-aim` / `rule`
- X10 jk3mp `vehicle.turret-passenger` / `rule`
- X10 jk3mp `vehicle.damage-volume` / `rule`
- X10 jk2sp `vehicle.flight-control` / `rule`
- X11 jk3sp `presentation.range-fog` / `rule`
- X11 jk3mp `presentation.range-fog` / `rule`
- X11 jk3mp `presentation.shader-cvar` / `rule`
- X11 jk2sp `presentation.third-person-alpha` / `rule`
- X11 jk3sp `presentation.third-person-alpha` / `rule`
- X11 jk3mp `presentation.third-person-alpha` / `rule`
- X11 jk2mp `presentation.camera-shake` / `rule`
- X12 jk2mp `world.damage-box` / `rule`
- X12 jk3mp `world.door-passability` / `rule`
- X12 jk3mp `world.escape-trigger` / `rule`

<!-- JKX completion batches end -->

### First campaign batches

Use stable IDs from the [responsibility register](../../../tools/jkx/sourcemap-db/). These are starting points for each batch. Check existing outcomes before changing code.

| Batch | Scope and example IDs | Acceptance |
|---|---|---|
| P0 | Lifecycle and timers, `systems.frame`, `systems.lifetime`, `systems.save`, `systems.timer-cleanup` | Spawn, restore and reset leave one owner for each timer and actor reference |
| P1 | Identity, `player.humanoid-binding`, `player.pose-bounds`, `player.network-appearance` | Spawn and model changes preserve valid joints, equipment and independent remote appearance |
| P2 | `player.animation-library`, `player.animation-loop`, `player.channel-holds` | Players, NPCs and bots interrupt and resume the expected channels without repeating events |
| P3 | `player.commands`, `player.direction-octant`, `player.movement-trace` | Fixed commands select the expected direction and reconcile after replay |
| P4 | `player.collision-impact`, `player.touch-dedup`, `player.unstick` | Contact, repeated touch and blocked movement produce the expected events and recovery |
| P5 | `player.stride`, `player.slope-poses`, `player.water-events` | Locomotion and footsteps follow terrain, landing and water transitions |
| P6 | SP and MP decisions, `player.command-sequence`, `player.network-pose` | Script ownership and remote pose updates respect their mode boundaries |
| P7 | Title and variant exceptions, `player.campaign-model-swap`, `player.mp-runwalk-fix` | Verify each applicable exception and record combat-dependent movement for campaign 11 |
| P8 | Batched qualification across all four variants | Compare deterministic decisions, then check affected paths on Kejim Post, Pit or Pit2, Yavin, FFA Raven and an Academy MP arena |

### Implementation checkpoints

#### C6–C8 combat scope at `cdadb644a`

The [remaining combat review](../jkx-combat-source-inventory.md#remaining-combat-review) starts with 57 implemented outcomes of 90 registered (89 applicable). Recheck the Academy Siege class dependency before closing C8.

| Batch | Combat responsibilities | Acceptance |
|---|---|---|
| C6 | radius (cover), accuracy, object-destruction | Test alternative exposure, legal hit credit and explosion callbacks on applicable objects. |
| C7 | environment, overmax-decay, campaign-suicide, campaign-score | Check elapsed time, immunity, award attribution and restoration. |
| C8 | death-drops, corpse-damage, corpse-queue, body-drag | Check eligibility, once-only transfers, removal and interrupted ownership. |

[C6–C8 qualification](../jkx-combat-source-inventory.md#combat-qualification-december-2026) brings combat to 83/90 registered outcomes, up 26. Four equipment transfers remain partial. The Academy MP turbo turret needs a runtime actor and Siege heavy melee needs an active granting class. One Outcast MP branch is inactive. Keep these distinctions when reopening the affected equipment, map and class owners.

#### C3–C5 combat scope at `70b9db875`

The [reaction and death review](../jkx-combat-source-inventory.md#reaction-and-death-review) starts with 35 applicable outcomes across ten responsibilities. Two have implementations, 26 are partial and seven are missing. Count pose and flight separately for each detach path. C4 also follows the attack momentum gate through wound handling and both multiplayer contact paths. This adds four outcomes to the review, one implemented and three partial at intake.

| Batch | Combat responsibilities | Acceptance |
|---|---|---|
| C3 | damage-impulse, knockdown-entry, ledge-dive | One push per hit, valid control lock, fall eligibility and supported landing traces |
| C4 | pain, npc-pain-pose, momentum | Separate campaign wound reactions from replicated pain events. Verify timing and regional poses. |
| C5 | death, death-pose, detach, reattach, ragdoll-response | Preserve the lethal contact and interrupted action, clean up once, check body substitution, physics and restoration on the next life. |

C3–C5 at `3c29b34aa` covers all 39 registered outcomes in this batch, up from three. The [qualification record](../jkx-combat-source-inventory.md#combat-qualification-at-3c29b34aa) separates native fixtures, staged observations and untested branches. The campaign excludes independently tracked death drops, corpse recycling and scoring.

#### C0–C2 combat scope at `52c844f67`

Start from [the four damage paths](../jkx-combat-source-inventory.md#combat-entry-points). Six responsibilities cover 15 applicable outcomes, five implemented, eight partial and two missing at intake.

| Batch | Decisions | Acceptance |
|---|---|---|
| C0 | Trace contact or environmental damage through the actor and player entry points | Separate eligibility, push, shield spend, health damage and feedback. Keep authoritative writes distinct from previews. |
| C1 | `combat.campaign-team`, `combat.shields`, `combat.siege-heavy-melee` | Check protected targets, self hits, immunity, bypass, shield depletion and Siege permissions. |
| C2 | `combat.hit-region`, `combat.region-multiplier`, `combat.arm-injury` | Check traced joints, point fallback, bypass and exactly one scaling step. Exercise injury thresholds and reset with the Academy MP option off and on. |

At [combat qualification](../jkx-combat-source-inventory.md#combat-qualification-at-b4ad5bcaf), 14 of 15 outcomes have implementations. Both campaigns cover 4/4 each, Outcast MP covers 2/2 and Academy MP covers 4/5. Academy Siege heavy melee still needs a class grant and a dismemberment consumer. The shipped Wookiee class comments out the grant. Keep this outcome open until the class and damage paths can exercise it.

#### P6–P8 scope at `fc8c2e9a7`

The twelve player responsibilities outside the P0–P5 lists have 24 applicable outcomes. Four are implemented, eleven partial and nine missing. Outcast MP has no automatic actor gaze and is excluded. Count each variant once per rule. Keep dependencies credited to their original batch.

- P6 covers `player.command-sequence`, `player.campaign-userinfo`, `player.look`, `player.item-gaze`, `player.network-animation` and `player.network-pose`. Compare local campaign ownership with server, predicted and remote actor updates.
- P7 covers `player.mp-runwalk-fix`, `player.campaign-model-swap`, `player.get-up`, `player.drag-target`, `player.limb-ik` and `player.monster-capture`. Check the actual holder and victim producers before attributing an arm or camera constraint.
- P8 checks the combined build across both campaigns and both multiplayer variants. Retain the prior model replacement and recovery evidence separately from fresh qualification.

At `35cb38c35`, the same 25 keys have 18 implemented, two partial, two blocked and three inactive outcomes. The two additional inactive keys are the disabled SP arm constraint and the non-final MP grab commands. The [Outcast channel review](../jkx-player-source-inventory.md#outcast-authoritative-skeletal-channels) separates weapon contact timing from pose admission. The [player checks](../jkx-player-source-inventory.md#p8-campaign-qualification) and [integrated rerun](../jkx-player-source-inventory.md#integrated-player-checks-at-35cb38c35) cover selected gameplay paths across all four variants.

| Remaining key | Dependency and acceptance |
|---|---|
| player.network-animation in JK3MP | Academy needs cumulative arm damage, broken-limb replication and the death pose before sever evaluation. Check disabled and enabled arm breakage independently. |
| player.network-pose in JK3MP | Academy NPC replication must provide the NPC pose inputs. Verify a non-player actor's turn, neck and equipment independently of player slots. |
| player.monster-capture in JK3SP and JK3MP | [N15 capture](../jkx-player-source-inventory.md#n15-monster-capture) supplies rig tags, captors and hold events. Check victim input, death, release, save restoration and MP ownership at N18 and N19 before claiming full coverage. |

#### P3–P5 scope at `df899b0de`

Count one status key per applicable variant and responsibility. The starting register contains 93 implemented, 70 partial and 39 missing outcomes in these 57 responsibilities. Seven inactive cases are excluded. Compare the same keys through each batch. Retest P1 bounds and P2 holds when movement commands unlock their dependent branches. Keep their credit in the original group.

| Phase | JK2SP | JK2MP | JK3SP | JK3MP | Total |
|---|---:|---:|---:|---:|---:|
| P3 commands and replay | 9/17 | 5/17 | 8/23 | 5/20 | 27/77 |
| P4 contact and recovery | 13/18 | 12/17 | 13/18 | 12/18 | 50/71 |
| P5 locomotion and feedback | 5/13 | 4/10 | 5/17 | 2/14 | 16/54 |

<details>
<summary>Registered movement responsibilities</summary>

- P3 · `player.commands`, `player.command-scale`, `player.view-input`, `player.direction-octant`, `player.movement-trace`, `player.move-timers`, `player.speed-modifiers`, `player.saber-speed`, `player.push-command`, `player.force-jump`, `player.wall-slowfall`, `player.wall-facing`, `player.academy-traversal`, `player.cartwheel-input`, `player.mp-wall-traversal`, `player.roll`, `player.roll-command`, `player.lean-eligibility`, `player.use-repeat`, `player.flight-dispatch`.
- P4 · `player.collision-impact`, `player.touch-dedup`, `player.unstick`, `player.support`, `player.slide`, `player.step`, `player.walk-move`, `player.air-move`, `player.acceleration`, `player.friction`, `player.mover-push`, `player.dead`, `player.noclip`, `player.duck`, `player.flight`, `player.swim`, `player.water-exit`, `player.fatal-fall`, `player.kick-flip-contact`, `player.wall-interruption`.
- P5 · `player.stride`, `player.slope-poses`, `player.water-events`, `player.touchdown`, `player.ground-ik`, `player.saber-gait`, `player.walk-classification`, `player.turn-pose`, `player.hazard-loop`, `player.mp-flip-pose`, `player.jetpack-pose`, `player.wind-pose`, `player.local-events`, `presentation.footstep-material`, `presentation.landing-fx`, `presentation.step-camera`, `npc.footstep-alert`.

</details>

#### P3–P5 dependency review after de385948f

The same 57 responsibilities now have 186 implemented outcomes, 11 partial and three missing. Two Academy MP entries moved from the applicable denominator to inactive after review. The forceKickFlip writes are commented out and the G_LetGoOfWall callers require g_debugMelee. Neither counts as an implementation gain.

| Phase | Before | JK2SP | JK2MP | JK3SP | JK3MP | Total |
|---|---:|---:|---:|---:|---:|---:|
| P3 commands and replay | 27/77 | 15/17 | 15/17 | 21/23 | 16/20 | 67/77 |
| P4 contact and recovery | 50/71 | 18/18 | 16/17 | 18/18 | 16/16 | 68/69 |
| P5 locomotion and feedback | 16/54 | 13/13 | 10/10 | 16/17 | 12/14 | 51/54 |
| **Applicable outcomes** | **93/202** | **46/48** | **41/44** | **55/58** | **44/50** | **186/200** |

Use [the outstanding input review](../jkx-player-source-inventory.md#p3-through-p5-remaining-inputs) when implementing controlled NPCs, vehicles, MP combat and bot inputs, object trajectories, Siege interactions or environmental weather. Keep the 14 dependencies open until the producer and consumer can run together. See [the qualification record](../jkx-player-source-inventory.md#p3-through-p5-integrated-checks) and [terrain conversion limits](../jkx-presentation-source-inventory.md#ground-contacts-and-listener-feedback). The ratio counts source implementation. Live checks cover selected commands, actors and maps.

#### P0–P2 dependency review after d9cdc5bf1

Compare the same 58 responsibilities at `a42d6a718` and the refreshed register. The 177 outcomes include three inactive branches. MP entity occupancy in both titles was reclassified inactive and Academy MP random crew remains inactive. The table excludes those three from both denominators. No implementation credit is assigned for a dependency.

| Phase | Before | Implemented | Partial | Missing | Applicable |
|---|---:|---:|---:|---:|---:|
| P0 lifecycle | 35 | 77 | 1 | 8 | 86 |
| P1 identity | 6 | 22 | 9 | 5 | 36 |
| P2 animation | 3 | 34 | 12 | 6 | 52 |
| Total | 44 | 133 | 22 | 19 | 174 |

JK2SP moved from 15 to 41 of 47, JK2MP from 7 to 20 of 25, JK3SP from 17 to 51 of 56 and JK3MP from 5 to 21 of 46. Four adjacent outcomes also closed, Outcast campaign style cycling, Academy campaign model replacement and [scripted facial deadlines](../jkx-mission-source-inventory.md#scripted-facial-deadlines) in both campaigns. Across the full register this moves 841 to 934 of 3,994 registered outcomes. This measures implementation, independently of live qualification and the formal milestone gate.

<details>
<summary>Reproduce the scope by stable responsibility ID</summary>

Count each status key under each variant of the following IDs once. Use the service-backed register at `tools/jkx/sourcemap-db/` and the original `tools/jkx/sourcemap.json` at the baseline in the local `main-legacy` archive.

- P0 · `systems.frame`, `systems.lifetime`, `systems.save`, `systems.timer-cleanup`, `systems.timer-expiry`, `systems.level-startup`, `systems.level-shutdown`, `systems.npc-client-storage`, `systems.save-eligibility`, `systems.travel`, `systems.campaign-start`, `systems.spawn-shield`, `npc.spawn-effects`, `npc.spawn-flags`, `npc.spawn-safety`, `mission.interpreter-lifetime`, `mission.task-save`, `mission.interrupt`, `presentation.client-reset`, `bots.reset`, `bots.library-lifetime`, `systems.entity-occupancy`, `mission.autosave`, `mission.spawn-loops`, `presentation.selector-restore`, `saber.style-persistence`, `modes.respawn`.
- P1 · `player.humanoid-binding`, `player.pose-bounds`, `player.network-appearance`, `player.academy-appearance`, `presentation.remote-weapon-binding`, `presentation.network-model-reset`, `presentation.npc-client-lifetime`, `presentation.deferred-models`, `npc.model-overrides`, `npc.random-appearance`, `presentation.corpse-pose`, `player.jump-attack-hull`, `saber.blade-history`.
- P2 · `player.animation-library`, `player.animation-loop`, `player.channel-holds`, `player.paired-holds`, `player.animation-events`, `player.animation-timescale`, `npc.animation-library`, `npc.animation-events`, `presentation.animation-cues`, `mission.animation-hold`, `mission.animation-query`, `mission.lower-animation`, `mission.animation`, `player.campaign-taunt`, `player.idle-variation`, `player.mp-taunt`, `force.lightning-pose`, `presentation.actor-face`.

</details>

**Dependencies for the 41 unfinished outcomes**

- P0 · All nine are Academy MP. [Server NPC creation](../jkx-systems-source-inventory.md#academy-mp-actor-lifecycle-prerequisites) must retain a non-player client record, initialize effects, flags and safe spawn, and own timer expiry and cleanup. The campaign runner rejects MP before interpreter creation or interruption. A Siege relay cannot supply either task. [Class grants](../jkx-systems-source-inventory.md#academy-siege-class-grant-dependency) require parsed team and class definitions plus an admitted class selection.
- P1 · [Astromech rigs and surface controls](../jkx-npc-source-inventory.md#astromech-appearance-prerequisites) gate three model overrides. [Outcast crew](../jkx-npc-source-inventory.md#outcast-random-crew-dependency) lacks both original and fallback body parts. The Academy MP NPC client and humanoid binding require a server identity. [Independent corpse copies and limb state](../jkx-presentation-source-inventory.md#replicated-corpse-and-limb-prerequisites) gate two remote weapons, two corpse poses and Academy reset. Both MP bounds need actual roll commands. Academy also needs carried and mounted states. Outcast model deferral lacks Raven's hunk allocator budget.
- P2 · Academy MP requires an NPC animation library and event stream plus a server interpreter for upper, lower and query commands. [Command producers](../jkx-player-source-inventory.md#channel-producers-outside-the-posture-pass) gate both MP holds, including Academy air kicks. Paired poses need a Wampa captor in SP and an admitted attacker and victim pair in MP. Neither campaign has the [Matrix orbit clock](../jkx-player-source-inventory.md#matrix-camera-time-dependency).
- P2 · NPC events and presentation cues share the five absent Outcast sound files and missing Academy specialist animation banks. Academy MP cues need NPC identities and material footprint metadata. [Facial playback](../jkx-presentation-source-inventory.md#gunner-facial-ownership) still needs modular head skins in Outcast SP and actor replicas in Academy MP. A compatible player or menu portrait cannot stand in for either.

Release `5CBE2ABB0BE2` passed [both respawns](../jkx-modes-source-inventory.md#held-respawn-press), [both openings, Kyle's gesture and Jaden's speech](../jkx-presentation-source-inventory.md#gunner-facial-ownership). Retain two sampling caveats from earlier builds. The [16 ms landing pulse](../jkx-player-source-inventory.md#multiplayer-landing-ownership) sometimes missed a command or exceeded the 64-unit boundary. The first [dual throw observation](../jkx-presentation-source-inventory.md#batched-pose-and-contact-qualification) missed the return. The repeat recorded it on the observer after adding snapshot traces. Neither failure proves a divergent gameplay decision.

Keep the known partial and missing results in the register. A missing gameplay prerequisite does not make the retail branch inactive. Retest each affected consumer when its producer is available.

#### P0–P2 evidence through ce3e70317

The four registers now credit 917 of the same 3,994 outcomes, up 76 since a42d6a718. JK2SP gained 25, JK2MP 11, JK3SP 30 and JK3MP 10. This increment includes both [campaign NPC default policies](../jkx-npc-source-inventory.md#script-flag-defaults-at-spawn) and [Jaden's equipment continuity](../jkx-player-source-inventory.md#equipment-during-model-replacement). The seven live observations confirmed existing equipment behavior.

- P0 still needs the Academy MP NPC client, timer and script owners. [Siege spawn exceptions](../jkx-systems-source-inventory.md#academy-siege-class-grant-dependency) require actual class declarations and a retained validated selection.
- P1 [standing occupancy](../jkx-player-source-inventory.md#standing-occupancy) uses the complete requested box in MP. Keep roll, thrown and mounted exceptions open for their command owners. Remote limb-loss, corpse and NPC state cannot be inferred from a player model change.
- P2 passed [short and high jumps](../jkx-player-source-inventory.md#multiplayer-landing-ownership) on the server and client in both titles. The Academy wall-run fixture initially lacked its map. Compiling that fixture resolved the connection failure. The Yavin1b [staff frame](../jkx-presentation-source-inventory.md#campaign-staff-event-qualification), normal continuation and authored skip passed. [Four WAV imports](../jkx-presentation-source-inventory.md#animation-waveform-import) were repaired. [Camera overlap](../jkx-player-source-inventory.md#matrix-camera-time-dependency), paired combat and other animation events remain distinct from these checks.

#### P0–P2 evidence through d032958b2

The register now credits 914 of the original 3,994 outcomes, up 73 from a42d6a718. JK2SP gained 24, JK2MP 11, JK3SP 28 and JK3MP 10. Two unused MP slot helpers moved to inactive without implementation credit.

- P0 and P1 verified [campaign stance carryover](../jkx-saber-source-inventory.md#campaign-stance-handoff) and [two retained clients per MP title](../jkx-saber-source-inventory.md#retained-multiplayer-seats). The Academy deferred body test retained both admitted hilts. The [Outcast random crew](../jkx-npc-source-inventory.md#outcast-random-crew-dependency) lacks its original model set.
- P2 verified [long leap admission](../jkx-player-source-inventory.md#long-leap-playback-order) and both [Kyle grab releases](../jkx-player-source-inventory.md#academy-grapple-command-ownership) through reload and hostile input. Wampa capture, Matrix camera timing and MP grapple ownership remain distinct dependencies. Outcast cinematic walk contacts passed two refreshes with 490 identical declaration hashes. Kejim Base live playback still needs the map leak resolved.

#### P0–P2 evidence through 17b28fb49

Between a42d6a718 and 17b28fb49, 841 → 907 of the same 3,994 registered outcomes reached implemented. The gains include confirmed existing behavior. The starting implementation count was unchanged at the 560819aa8 resume point.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP | Gain |
|---|---:|---:|---:|---:|---:|
| Game systems | 13 → 18 | 6 → 7 | 11 → 17 | 6 → 6 | 12 |
| Player | 29 → 33 | 21 → 26 | 28 → 34 | 18 → 23 | 20 |
| Mission scripting | 46 → 53 | 0 → 0 | 62 → 70 | 0 → 0 | 15 |
| NPCs | 55 → 58 | 1 → 1 | 49 → 52 | 0 → 0 | 6 |
| Presentation | 16 → 18 | 9 → 11 | 13 → 15 | 6 → 7 | 7 |
| Force | 10 → 10 | 9 → 9 | 13 → 14 | 8 → 9 | 2 |
| Bots | — | 9 → 11 | — | 6 → 8 | 4 |
| All subsystems | 326 → 347 | 137 → 147 | 282 → 308 | 96 → 105 | 66 |

The eight other subsystem totals stayed flat. The latest live evidence covers [both reset paths](../jkx-presentation-source-inventory.md#cross-title-client-reset), [three-peer slot reuse](../jkx-presentation-source-inventory.md#multiplayer-client-reset) and [death during a linked WAIT](../jkx-mission-source-inventory.md#suspended-student-lifetime).

P1 astromech surface changes need an R2 eye joint, R5 head surface and damage dispatch. Neither converted campaign has those actor profiles. Outcast R5 uses its own animation library while Academy binds it to R2. The MP deferred model path still lacks Raven's late listen-server addbot loaddefered notification. Neither Q4 title uses Outcast's fixed hunk allocator.

P2 MP landing and roll holds need movement commands from P3. Academy's grapple and combined get-up and Push need their own replicated action state. The animation bank alone cannot produce them. Keep per-saber swing timing and blade effects with the equipment and contact owners.

#### P0–P2 evidence through 5e5791849

Against 560819aa8, 61 additional outcomes have implementation evidence. JK2SP gained 20, JK2MP 9, JK3SP 24 and JK3MP 8. Two other MP outcomes advanced from missing to partial. The register now stores each subsystem in [its own file](../../../tools/jkx/sourcemap-db/) with the original review history and order.

- P0 verified both campaign checkpoint callbacks before saving and once only after reload. Academy also created its separate level-start checkpoint. The SP script adapter cannot supply Academy MP task or timer owners. The current MP seeker and sentry are inventory controllers, and bots occupy player slots. None creates a retail NPC client.
- P1 verified Jan's target reacquisition and Kejim Post → Yavin1b → Pit → Pit2 with the refreshed actor definitions. Replicated limb loss and Academy NPC model indices still need network state. The existing Horde entity definition alone cannot describe per-instance Academy saber, skin and surface changes.
- P2 verified both campaign Lightning holds and the selected Academy voice frames. Two [Outcast sound refreshes](../jkx-npc-source-inventory.md#outcast-model-sounds) reproduced the same 489 declarations. Five missing retail sound events remain documented. The [remote player cleanup](../jkx-presentation-source-inventory.md#remote-actor-visibility) has deterministic handle checks and live reconnection evidence.

#### P0–P2 evidence through 060f48261

Relative to 560819aa8, 58 additional outcomes have implementation evidence across JK2SP (+19), JK2MP (+9), JK3SP (+22) and JK3MP (+8). Two more moved from missing to partial. These totals include source reconciliation. Fresh runtime checks remain distinct from the full baseline gate.

- P0 passed [named Pit arrival](../jkx-systems-source-inventory.md#named-campaign-arrival-qualification), dynamic parameter recall, [detached task reload](../jkx-mission-source-inventory.md#receiver-and-worker-lifetimes) in both campaigns and bot slot reuse. Academy Siege grants still need an authoritative class selection.
- P1 passed six Jaden family changes including a mid-stride change, MP remote appearance deferral and humanoid library associations. Academy MP NPC presentation still needs a replicated NPC owner. Horde replicas carry their own class policy and lack the Academy model, saber and surface state.
- P2 passed independent Luke and Academy Reborn playback rates, split campaign channels through reload, and [MP casting poses](../jkx-force-source-inventory.md#academy-multiplayer-lightning-holds). A live mid-grab reload remains unobserved. Neither campaign has the retail Matrix camera owner that suppresses Speed compensation. MP roll and grapple poses depend on command and partner state respectively.

#### P0–P2 evidence through fd751f5ad

Compared with 560819aa8, 43 variant outcomes moved to implemented. Outcast gained 14 SP and 7 MP outcomes. Academy gained 17 SP and 5 MP outcomes. These counts include source reconciliation of existing behavior. They do not measure newly written functions or live test coverage.

| Batch | Confirmed in this pass | Remaining prerequisites and checks |
|---|---|---|
| P0 | [Campaign starts and travel](../jkx-systems-source-inventory.md#named-campaign-arrival), [MP grants](../jkx-systems-source-inventory.md#multiplayer-spawn-vitals) and [receiver save and recall](../jkx-mission-source-inventory.md#recalled-wait-duration) | Exercise a named start in a controlled map, verify dynamic parameter waits and detached tasks, and check bot slot reuse. Academy Siege grants need a selected class. |
| P1 | Compatible six-family rigs, owner and observer swaps, [actor teardown](../jkx-presentation-source-inventory.md#actor-presentation-lifetime) and [spectator release](../jkx-player-source-inventory.md#spectator-height) | Check model swaps during active movement. MP roll hull recovery requires the roll command path. Replicated limb loss and non-player model overrides need their own entity state. |
| P2 | Authored clip spans, [part-specific cues](../jkx-player-source-inventory.md#academy-channel-sounds), held SP channels and [timed grab restore](../jkx-player-source-inventory.md#timed-grab-restoration) | Check mid-grab reload, MP restart and override rules, alternate animation banks and actor voices. Academy MP grapples require paired attacker and victim state. |

Academy MP NPC ownership is a shared dependency across the three batches. The Siege converter currently omits the Rancor spawner. Native Horde replicas carry animation channels but do not select a retail NPC class, rig, skin or saber pair per instance. Confirm authoritative creation and replica initialization before crediting NPC client storage, death timer cleanup, attachment binding or animation events. Player-slot bots do not exercise this path. Keep these outcomes in the denominator.

#### Campaign acceptance

- **Foundations** — implement each confirmed common prerequisite or document the blocking dependency, owner and required check. Blocked outcomes retain their weight.
- **Player** — target at least 80% weighted implementation independently in each variant. Revisit deferred movement after campaign 11.
- **Combat** — target at least 60% weighted implementation in the Combat subsystem per variant.
- **Overall** — apply the [60% architecture review](#phase-3--60-architecture-review) independently to each variant. Continue toward 100% of applicable registered outcomes. Sharing has no percentage target.

### Original Academy port order (historical)

The following twelve steps record the original rollout and its checkpoints. Use the active campaigns above for scheduling.

Build on existing Yavin and Classic HUD work. Start each row by identifying what already works. Compare all four references before deciding which differences need new code. Keep the existing DLL, native Q4 execution and independent title and mode dispatch.

| Order | Responsibility | First observable checkpoint |
|---|---|---|
| 1 | Player and shared actor state | Jaden's appearance, loadout and animation bindings survive spawn and reload without changing Outcast actors. |
| 2 | Movement | [Player input and recovery evidence](../jkx-sp-sourcemap.md#academy-movement-qualification). Finish obstruction, interruption and equipment-dependent cases. |
| 3 | Weapons and inventory | Switch, fire, consume ammunition and pick up Academy weapons. Check NPC use of the shared firing path. |
| 4 | Force | Check selection, targeting, energy, sustained powers, cancellation and recovery. |
| 5 | Saber configuration | Yavin1b verifies paired hilts, staff sockets, toggles, reload and Reborn. Check campaign style unlocks and cinematic equipment. [Evidence](../jkx-sp-sourcemap.md#academy-saber-configuration-qualification) |
| 6 | Saber combat | Drive single, dual and staff attacks, defense, contacts, locks and recovery before tuning Jedi decisions. Revisit the Classic Moves page here. |
| 7 | Common NPC behavior | Actor-specific alerts, escort spacing, protected targets and native Academy search are integrated. Follower attack ownership, disarm eligibility, dropped-item pursuit and flight scoring now have fixtures. Qualify specialist actors and campaign animation dependencies. See [NPC evidence](../jkx-npc-source-inventory.md). |
| 8 | Jedi AI | Trace requested tactics separately from accepted moves and completed attacks for Academy duelists. |
| 9 | Specialized actors | Exercise Cultist, Reborn, bounty hunter, creature, droid and boss overrides where applicable. |
| 10 | Vehicles | [Course qualification](../jkx-vehicle-source-inventory.md#integrated-course-results) covers both SP walkers and eight Academy profiles. Close mounted combat, handling, autonomous behavior and lifecycle gaps. MP prediction remains separate. |
| 11 | Mission scripting | [Exit and tier selection](../jkx-mission-source-inventory.md#authored-academy-exit-qualification) exercised in isolation. Close five Yavin1b runner bindings, cinematic dependencies and campaign ICARUS gaps. |
| 12 | Multiplayer specialization | Check Academy prediction, loadouts, bots, scoring, Siege objectives and Power Duel roles in local sessions. |

The original plan placed the first playable Jaden review after step 6. Resolve blocking dependencies earlier when needed, including scripts required to reach a test encounter. Keep full subsystem qualification in its owning row. For each change, compare fixed inputs and decisions, then exercise the result in the existing staged runtime during [batched qualification](../jkx-sourcemap-qualification.md). Recheck affected Outcast paths on Kejim Post, Pit, Pit2 or FFA Raven and Academy paths on Yavin or suitable Academy content.

Step 1 evidence is in [Academy character qualification](../jkx-sp-sourcemap.md#academy-character-qualification). Six configurable families, shared skeleton checks, save restore and the opening transition passed. Death, restart and independent content staging still need qualification.

## Phase 3 — 60% architecture review

Require all of the following before declaring the milestone reached.

- All four source inventories are reproducible. Every indexed definition has a responsibility or documented disposition. List unresolved semantics and their owners.
- Every major applicable system has a working path. A stub, registration or asset conversion alone cannot satisfy this gate.
- Each of JK2SP, JK2MP, JK3SP and JK3MP independently reaches at least 60% implementation by unrounded weight. A stronger variant cannot offset another.
- Record representative playable SP progression and MP sessions for both titles, including player control, combat and a transition or respawn. Report verification coverage and failed or stale checks separately.
- Publish remaining outcomes by subsystem, impact and dependency. Review duplicated decisions, shared SDK changes, specialization boundaries, performance and regressions. Use the evidence to prioritize targeted refactors, missing behavior and qualification toward 100% in the existing roadmap.
