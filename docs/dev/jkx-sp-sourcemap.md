# Jedi Outcast single-player sourcemap evidence

> Archived evidence through 2026-12-13. Source locations reflect the recorded revisions. For current results see the [dashboard](jkx-sourcemap.md) and its subsystem links.

The reference is the installed Jedi Outcast PK3 stack and the original source
release mirror at `85f58467344d3ccbc6e2501a9af573ff4488a898`. OpenJK2 source at
`260c59c2907187af555a676fe0cc798893bf7757` supplies the readable reference
paths below. The Kejim campaign remains open in the roadmap. For function and variable ownership, see the [mission scripting, cinematics and camera crosswalk](jkx-mission-source-inventory.md).

## Common NPC follow-up, 2026-12-14

The [N03 and N08 comparisons](jkx-npc-source-inventory.md#academy-follower-combat-follow-up) cover follower target ownership, surrender eligibility, weapon goals and escape decisions. The dashboard credits those named outcomes only. The Academy fixtures use the actor title override on Kejim Post. They exercise the same Q4 actors and navigation as Outcast. They do not establish native Academy specialist animation coverage.

- An armed Academy follower retained its opponent and held fire through protection and a healer restriction. A wounded Academy guard kept its rifle under a boss veto and surrendered after release.
- The ordinary and fleeing receivers selected, recovered and used the nearer of two rifles. The flee case recovered it during the order. The route query follows native AAS, so path shape and shared-area boundaries can differ from Academy nodes.
- Class-specific cowering, Kothos encounter setup, nonhumanoid rigs and specialist pickup assets remain outside this evidence. Saber pursuit arbitration has policy checks. A live Academy saber follower encounter remains unverified.

## Common NPC behavior, 2026-12-14

The [NPC crosswalk](jkx-npc-source-inventory.md) records N02, N03, N06, N08 and N09. The actor selects its SP policy. Q4 owns collision, route execution and animation. Actor dictionaries already persist order state. No new save fields or multiplayer payloads were added.

- Mixed escort on Kejim Post started both followers 56 units away. Jan held her position and Rosh increased separation to 65.7 units. Yavin1b exercised Rosh's introduction, both saber-triggered trees and a restored crossing. This does not establish exact steering paths.
- Kejim Post passed the shuttle escort, officer and generator checks. The generator test saw six spawns, four orders and three shooters. A separate Jan fixture retained the opponent but suppressed attacks during surrender and forced march, then observed fire resume. The officer check needed a repeat. The first run ended without a shot.
- Outcast Jan restored search deadline 6485 and visited nodes 77, 208 and 77. Wander and both flee directions passed. Academy search on the same map restored area 7500 and deadline 7822. An uncontrolled opponent interrupted one earlier run. The repeat uses an explicit opponent to separate search from acquisition.
- A single process switched from Kejim Post through Yavin1b to Pit and Pit2. The title fixture checked movement, mixed actor damage and the Pit and Pit2 spawn loadouts. Specialized Jedi and trooper tactics remain separate milestones.

## Source coverage and evidence

The [gameplay inventory](jkx-sourcemap.md#subsystems) indexes Outcast gameplay, ICARUS, client presentation, conversion and shared SDK code. The comparison starts at JKX c28906818 against upstream 9453fe45b. The historical entries below retain their original scope. Current ownership takes precedence over earlier symbol names.

- [Movement](jkx-player-source-inventory.md) and [combat](jkx-combat-source-inventory.md) separate player decisions from Q4 contacts and distinguish armor expenditure from health loss.
- [World interactions](jkx-world-source-inventory.md), [client presentation](jkx-presentation-source-inventory.md) and [lifecycle](jkx-systems-source-inventory.md) cover the previously unindexed beam, trail, floor station and emplacement implementations.
- The old combined Force self action has separate ForceHeal and ForceSpeed entry points. The held saber, melee and flight findings retain their original evidence level. A source link alone cannot establish runtime parity.

## December 12, 2026 audit results

The shared SDK diff against 9453fe45b went from 9,587 to 7,486 added lines across 73 files. The 2,101-line reduction measures source placement. Extracted member definitions in JKX include files still compile with the owning SDK class. The move preserves event registration, saves and virtual interfaces.

The [inventory](jkx-sourcemap.md#subsystems) indexes 194 Outcast sources, 162 dedicated JKX files, 73 SDK files and 59 converter inputs. The eleven crosswalks directly cite 1,208 of 1,327 parsed JKX definition starts. Uncited inline definitions, multi-owner files and unresolved retail decisions still require review. The counts measure references, not semantic equivalence.

- **Player and combat.** Native fixtures cover roll vetoes and station deadlines. The Outcast live-enemy roll exception has no established player target equivalent. Occupied usable brushes and mid-task restoration remain separate checks.
- **NPCs and weapons.** The staged Kejim Post escort ended 165.6 units from Kyle after Jan rounded the crates. The shuttle guard independently acquired and fired. See the [weapon qualification](jkx-weapon-source-inventory.md) for controlled shots and the officer and animation findings below for the crash.
- **Saber and Force.** The recovered bridge and walkway hits below supersede the animation-only zero-damage result. At the Pit start Tavion's thrown blade hit Kyle. At 17,184 ms a player hit reduced her health from 375 to 373. The first input usage warning came after Kyle had died, so 60 scheduled intervals do not establish 60 accepted commands. Pit2 bound the player's strong start, cut and return clips. These samples do not requalify every Force power, lock or reload.
- **Mission and presentation.** Kejim Base remains blocked by the map leak. Camera and HUD ownership changes retain earlier evidence. Visual interpolation and all campaign transitions remain unqualified. Nine specialized AI implementations are missing. The Galak Mech campaign encounter remains deferred.

## Campaign coverage

`tools/validation/audit_jk2_campaign.py` starts at the retail opening map and
follows each BSP's `target_level_change` destination. It records BSP hashes,
entity classes, NPC types, explicit assets, compiled ICARUS identities and
resolvable embedded script references. Dynamic script dispatch and the
semantics of unconverted scripts remain **unverified**.

| Retail mission sequence | JKX campaign status |
| --- | --- |
| Kejim Post → Kejim Base | **Unverified** as a continuous campaign. Both have native campaign scenes, AAS and translated mission scripts. The Base exit recognizes Artus Mine as the boundary of the current conversion. |
| Artus Mine → Artus Detention → Artus Topside → Valley → Yavin Temple → Yavin Trial | **Missing** campaign conversion. Existing geometry and prefab exports cover separate development cases. |
| Nar Shaddaa Streets → Hideout → Starpad → Bespin Undercity → Streets → Platform | **Missing** campaign conversion. |
| Cairn Bay → Assembly → Reactor → Dock → Doom Communications → Detention → Shields | **Missing** campaign conversion. |
| Yavin Swamp → Canyon → Courtyard → Final | **Missing** campaign conversion. The retail terminal map has no further level-change target. |

The offline walk found 25 linked maps and 24 transitions. Use the generated
report under `.tmp/jkx/audits/` for per-map dependency and script evidence.

## Gameplay comparison

| Area | Retail evidence | JKX finding |
| --- | --- | --- |
| Movement and camera | `bg_pmove.cpp` `PM_Footsteps`, `PM_TryRoll`; `cg_players.cpp` `CG_PlayerAngles`; `cg_view.cpp` third-person camera | **Approximation.** Native hulls, movement and camera implement the Kejim paths. Force-assisted ascent, wall maneuvers and camera collision retain differences. |
| Weapons and damage | `g_weapon.cpp`, `g_items.cpp`, `g_combat.cpp`, retail `ext_data/weapons.dat` and `items.dat` | **Approximation.** The conventional arsenal, ammo and several usable items have native definitions. Alternate-fire details, AI skill scaling, armor rules and hit-location reactions differ. |
| Force and saber | `wp_saber.cpp` speed, push/pull, mind trick, saber locks and throw | **Approximation.** Native attacks, parries and implemented Force commands cover a subset. Saber throw and lock behavior and several ranked effects are **missing**. |
| AI and navigation | `NPC.cpp`, `NPC_behavior.cpp`, `AI_Stormtrooper.cpp`, `g_active.cpp` | **Approximation.** SDK AAS and native actor state cover Kejim. Retail group tactics, animation timing tied to authored movement, and much of the later roster remain **missing** or **unverified**. |
| NPC presentation | Retail GLA and `animation.cfg`, `bg_panimate.cpp` torso selection | **Approximation.** The converter provides original clip names and the SDK selects poses. Compare aim, movement and transition timing in separate Kejim NPC captures. |
| Interactables and puzzles | BSP entity keys, `g_trigger.cpp`, `g_target.cpp`, mission IBI files | **Approximation.** Native targets, movers, hazards, panels, secrets and breakables cover supported Kejim cases. Mission-specific interactions in unconverted scenes are **missing**. |
| Objectives and scripting | `Q3_Interface.cpp`, `objectives.h`, mission IBI files | **Approximation.** The native ICARUS translator covers supported Kejim instructions. Objective UI and script semantics need mission-by-mission qualification. |
| Cinematics and audio | Retail RoQs, ICARUS camera operations, dialogue, soundtrack and actor sound sets | **Approximation.** Kejim has RoQ playback, camera/script translation, subtitles and native audio. Later scenes and dialogue are **unverified**. |
| Saves and checkpoints | `sv_savegame.cpp` save and transition entry points | **Approximation.** Kejim uses SDK saves and native transitions. Campaign-wide restoration and the later level handoffs are **unverified** or **missing**. |

## NPC animation export and qualification

The converter publishes a content-addressed clip index and a binding per
native NPC mesh. Model declarations register the clip names and load pose
payloads on demand. Existing model aliases remain responsible for their
frame commands and any authored gameplay root-motion override. The single-frame
retail mouse droid mesh uses its existing static pose. The ceiling turret
uses procedural joints and a GLA with no retail animation table.

The Kejim refresh installed 17 bindings and six shared banks, with 12,880
clip names across the bound meshes. The banks contain 1,980 unique native
pose files (215.6 MiB). Every indexed file was present and its MD5 frame count
and rate matched the index. Clip data is shared where the skeleton, effective
table, joint conversion and conservative bounds are compatible.

Runtime follow-up is scoped to Kejim Post NPCs. An exported clip, a
diagnostic pose and a naturally reached combat transition establish different
levels of coverage. A Post follow diagnostic observed Jan reach the native
follow band and cycle the armed standing and relaxed rifle poses. During the
Post warehouse diagnostic, the authored Jan actor reported `crouch_idle` on
the legs and `TORSO_WEAPONREADY3` on the torso. The OpenJK2 run reached both
Post captures but did not frame the target NPC for a matched crouch comparison.
Full crouch and fire transitions, muzzle alignment across all weapons, and
uninterrupted campaign routes remain open.

OpenJK2 tests disable audio initialization with `s_initsound 0` and set
`s_volume`, `s_volumeVoice`, and `s_musicvolume` to zero in the isolated
profile. Voice has a separate volume control in the retail reference engine.

Kyle's native animation path selects the retail saber gait and directional
jump and landing clips. Its roll uses native collision and a ledge check.
The roll sets a 400-unit base speed with a 200-unit crouched ground target,
following the retail command clamp and crouch scale.
The special retail allowances for combat, unlocked doors and breakable glass
are still **unverified**. The in-game NPC check does not qualify Kyle's roll.

JK2's `CG_G2ClientSpineAngles` distributes half the view pitch across the
lower lumbar, upper lumbar and thoracic joints in a 40/40/20 split. Kyle
uses this bend during third-person gameplay, including relaxed poses. In an
isolated Kejim Post test at level and 60 degrees up and down, his back and
rifle followed the view while the root stayed level. Jan uses the same
pitch split in her aim-ready and firing poses. The scripted door and combat
burst checks still passed with her updated pose. A matched OpenJK2 visual
run was outside this check.

Kejim Post's `check_bigdoor.ibi` holds Jan's trigger for 750 ms after she
reaches `shoot_bigdoor` and faces `aim_at_door`. Retail `ext_data/npcs.cfg`
assigns Jan rank `lt`, which enables E-11 alternate fire in `NPC_spawn.cpp`.
JKX starts Jan in that mode for the scripted shot and enemy combat. Retail
`ext_data/weapons.dat` sets the E-11 alternate shot interval to 150 ms.
`NPC_combat.cpp` initializes the count to three on the opening shot and
counts down on subsequent attack requests. An uninterrupted burst can fire
four bolts before the skill-dependent recovery. JKX cancels combat follow-up
shots if the enemy changes, dies or can no longer be shot, and releasing the
scripted trigger cancels the scripted follow-ups. The scripted shots use the
authored aim marker from the rifle muzzle.

An isolated Kejim Post diagnostic at 1920×1080 placed Jan at the authored
door marker. It recorded four shots 160, 144 and 160 ms apart, and a capture
showed impacts around the door's center. Once enemy acquisition was
re-enabled, Jan independently acquired a retail stormtrooper and fired two
full bursts at the same measured intervals. The full approach and an
uninterrupted retail-to-JKX gameplay comparison were outside this diagnostic.
After Kyle's wait-here line, the retail callback clears the escort state
and permits Jan to fight. JKX disables the SDK's proximity sensing in
that callback's wait state. Jan holds her position while turning and
firing. Vision, hearing, teammate reports and scripted movement still
work. Assigning a leader ends the hold and restores proximity sensing.

The JK2 converter resolves local `target_speaker` sound sets from retail
`sound/sound.txt` at their BSP positions. Kejim Post's console set has one
loop and seven intermittent samples within a 300-unit radius. Native speakers
use the authored interval range and the midpoint of the authored one-shot
volume range. The worldspawn and trigger-controlled ambient beds are still
unverified.
The Kejim Post refresh staged 16 retail sources. An isolated check in the
console room confirmed an active OpenAL voice for the nearby loop and
distance culling for the other three console loops. The native speaker
timer also logged intermittent console sample starts.

### Upper chamber core lift encounter

Retail stormtroopers call `NPC_FaceEnemy` during combat and continue toward
pending ICARUS navigation goals. JKX now lets the native turn controller
update during a combat firing action. Script-directed facing and movement
retain priority.

When the upper chamber core spawns its squad, the actors' first catwalk
requests arrive before the lift reaches the upper floor. The previous build
reported unreachable goals and left pursuit disabled. The JKX navigation
task now waits on the platform and checks for a clear, supported walk onto
the static AAS network. Kejim Post diagnostics used the authored core
runner. All three normal-skill troopers and their officer left the platform,
reached their scripted positions and re-enabled pursuit. One diagnostic
also recorded E-11 shots at Kyle. This checks the encounter in isolation.
A continuous playthrough and matched retail visual comparison remain open.

### Lower generator and blue clearance

The lower generator route contains the blue-clearance pickup trigger 231,
generator force-field switch 285, and squad 18 trigger 320. The retail
`anger_gen` script explicitly assigns Kyle to the generator guards and
enables pursuit. Before the tactics change, the two named stormtroopers and
officer stayed at their spawn origins in the isolated diagnostic.

JKX now allows a rifle NPC with a script-assigned visible enemy to advance to
a closer authored combat point when chase is allowed. The existing nearest
point behavior takes precedence. The isolated Release diagnostic ran the
authored squad and alert callbacks. The officer and one named trooper
advanced using combat points 1231, 1222, 1223 and 1232. The other named
trooper held a firing position and shot at Kyle. The normal player route
through the switches and a matched retail run remain unverified.

### Jan's security-post rescue

At capture 46, the authored `need_jan` sequence leaves Jan in a scripted
ambush state. The rescue callback assigns Kyle as her leader. Previously
that assignment could leave the old movement and animation in control.
Selecting `BS_FOLLOW_LEADER` now ends that scripted state and restores the
normal torso and leg states.

A windowed Release diagnostic in Kejim Post entered the authored ambush
callback, applied a held pose to reproduce the stale state, and ran the
rescue callback. Jan left the held pose and followed Kyle to two positions
in the room. This checked the handoff in isolation. The original `jan1`
save was preserved. Its copy failed to restore on the current build at the
view weapon's pending GUI event count.

## Kejim mission objectives

The native objective state uses retail IDs and tracks visibility separately
from completion. The campaign export reads the original STRIP packages and
three clearance pictures into native language tables and GUI materials.
All nine selected entries matched the installed English, French, German and
Spanish text. The authored JKX tables cover all 15 openQ4 languages for
interface strings and supply objective translations for the other 11 locales.
Imperial Remnant and Wookiee retain their spellings in the authored translations.
Tab and M share the SDK objectives action.

Isolated Kejim Post checks called the three converted clearance scripts,
displayed their pictures, cleared the list, and restored a save containing
pending, visible completed and hidden completed objectives. A second Post
run used the native end-level target to reenter Post and verified that the
same objective states carried across the transition. This leaves the full
Post-to-Base campaign route open.
The Classic panel's title fields accommodate the longer Spanish clearance
instructions. A Hungarian run loaded its authored translations from `jkx.pk4`.
The Chinese table also loaded in Kejim Post. The Classic panel showed
question marks for its Chinese text, so CJK font rendering remains open.

## Kejim in-game dialogue captions

Retail JK2 enables cinematic captions by default and looks up the scripted
sound basename in the current level's STRIP package. The converter binds
the same references to the native sound cues. Kejim Post exported 59 caption
cues from `strip/kejim_post.sp`, including `01IO1001` for the intercepted
transmission in `scripts/cinematics/cinematic1.ibi`. The local refresh
reused the scene's conversion options and assets and left its compiled map,
audio and lighting intact.

The export preserves the installed English, French, German and Spanish
wording. The other eleven openQ4 locales each have 59 translated entries in
`<language>_jkx_captions.lang`, packaged in `jkx.pk4`. The new translations
keep English names, including Reborn and Imperial Remnant, with localized
forms for the Force and the Valley of the Jedi. Published examples include
Hungarian Erő, Brazilian Portuguese Força and Japanese フォース. The retail
Traditional Chinese caption uses 絕地之谷 for the valley. [LEGO Star Wars
Hungary](https://www.lego.com/hu-hu/page/star-wars-day-deals),
[Disney Brazil](https://www.disney.com.br/novidades/star-wars-o-que-e-a-forca),
[Star Wars Japan](https://starwars.disney.co.jp/mt4).

JKX starts with Subtitles
enabled in new profiles and uses the same saved setting and playback-driven
overlay as openQ4.

A background 1920×1080 Release run skipped the RoQs and showed Jan's opening
line and the Fyyar caption in the authored Raven's Claw scene. During the
same transmission, switching Subtitles off removed the text and the cue
continued playing. The playback selection and caption pagination tests passed.
The native loader read all 15 locale tables. The Hungarian opening caption
rendered at 1920×1080 with its accents visible.

Ordinary scripted JK2 voice uses Raven's 768-unit full-volume distance
and 2,018-unit cutoff, with direct distance through camera and portal
changes. Explicit attenuated and global voice declarations keep their own
range. A Kejim Post diagnostic played the original opening cue and moved
the listener from 68 to 595 units away in the same render area. The revised
cue kept the same OpenAL source, gain and advancing caption. An explicit
400-unit control using the same sample was silent at the far position.
The opening-scene trace found steady gain during the sampled portion of
Fyyar's transmission.

## Kejim turret, control booth and lock indicators

The mounted blaster now plays all three frames of the retail chair's firing
track at 12 Hz. A Release shot moved the converted barrel joint. A dismount
capture showed Kyle standing, and the player animation state returned to
`BOTH_STAND1`.

The booth officer keeps his target while the separate rifle shot trace
checks for a clear path. The controlled Post run gave him the same attack
with and without the booth obstruction. The blocked shot produced no impact
and the clear-side control did. The check used developer positioning and a
direct attack event.

The converted `tripmines_door2` material uses authored frame 0 while locked
and frame 1 after unlocking. The matched Release captures show red and
green respectively. These checks reused the existing scene and light grid.

## Kejim radar dish and radio

Capture 52 exposed a missing MD3 dish and a brush-only collision mover omitted
from the conversion. The retail trigger drives both through four quarter turns,
advances the `radarbutt` switch texture, and plays a distinct global radio cue
for each turn. The converter now exports the dish and its four authored
collision brushes. Both movers update during the cinematic. The switch thread
owns camera cleanup, including when a mover command fails.

The radar material retains the animated backing and the cutout dish texture.
The ordered cutout pass approximates Raven's per-vertex diffuse lighting.
The active map uses its existing compiled world and light grid.

In the isolated 1920×1080 Release test, four uses at the switch advanced the
dish and collision mover to 90°, 180°, 270°, and 360°. The switch frame sequence
was 0 → 1 → 2 → 3 → 0. The game started four distinct radio cues with reported
durations of 2.82, 13.17, 0.94, and 5.09 seconds. The view returned to the switch
after each cue. Audio verification used the playback events and durations in
the test log.

## Kejim shuttle guard and Jan gaits

In capture 48, the retail `start_level` script sends the shuttle guards to
`st_conv1` and `st_conv2` without forcing either gait. JK2's stormtrooper
patrol uses walking for those navigation goals. JKX now defaults authored
navigation moves to walking and honors explicit run orders. A background
Release run observed both guards walking during the opening conversation.

JK2 follows at a walk when the leader is visible and within 1.33 times the
authored follow distance, and runs to catch up outside that range. It can
also fire at a visible enemy while staying with the leader. JKX now preserves
the follow or stand-and-fire state while the follow order is active. An
isolated test in the same Kejim area observed Jan walk toward Kyle, stop at
the follow distance with a visible enemy, and run to catch up when Kyle was
moved farther away. The Jan test used controlled placements.

## Kejim generator shutdown

Capture 49 shows the generator shutdown console, source trigger 370. Its
retail ICARUS script changes the pipe shader frame and removes the four
ambient electrical effects. The retail generator starts with 50 health
and enables damage at spawn. JKX adds the requested powered-state damage
lock and releases it through the same `generator_off` target group that
changes the console.

The generated arc effect uses Outcast's blueLine image and the authored
emitter positions, aim points, delays and random intervals. Native BSE
supplies the electrical jitter and fade. Electrical traces use solid
geometry, so the generator's projectile hull does not cut off its own
arcs. The separate proximity-triggered bursts and shock volumes remain
outside this check.

The windowed Release test showed arcs on the powered model and confirmed
that a DetPack-strength blast left it at 50 health. Using the console
changed the panel and pipe frame, removed the arcs, and allowed the same
blast to destroy the generator. The current native lighting grid loaded
during the test.

## Kejim computer banks and bolt reflection

Capture 51 faces the brush-built computer banks. Their retail breakable
entities have 10,000 health and a `paintarget` that activates a separate
red force field. The converter now emits all six banks, their collision,
and their initially hidden shields. The brushless shield shells use a
box derived from the source model bounds.

The compiler carries Raven's force-field flag into native collision
materials. The runtime also marks switchable shields so their collision
proxies reflect direct bolts. The Release check took the closest bank
from 10,000 to 9,986 health with one Bryar shot and raised the shield.
Further shots reflected at full speed and left its health at 9,986.
Bryar bolts also reflected off world geometry in the room and the
generator hallway force field. The compiled map retained its 14 areas
and 24 portals, and loaded its existing light grid.

## Kejim clearance terminals

Kejim Post captures 69–71 show the chamber beam, adjacent digit controls, and
the combined symbol monitor. Retail effect `env/beam` pulses the two line
widths using a cosine wave. JKX uses that waveform and the authored 200 ms
pulse interval on its native beam layers. The retail moving light and bolt
emitter remains a separate effect.

The digit trigger hulls can both overlap the player's bounds. JKX keeps their
authored activation alias and uses a single aimed control per Use press for
the nine digits. A solid switch can sit on the world collision plane, so the
trace checks the switch hull within native collision tolerance of the first
world hit. The chamber script reveals the digit controls and restores their
collision. The three invisible Accept controls use the same aimed path and
retain their authored cooldowns.

The comparison monitors layer three additive symbol pieces over a coplanar
`textures/kejim/screen` world face. The converter applies a depth offset to
the puzzle materials. All three upper-display layers export only the symbol
faces. The remaining copied housing had hidden the left-input symbol on
each monitor in captures 76–78. Isolating that layer reproduced the blank
screen in all three colors and restored it with the symbol-only mesh.
Paired status brushes exchange their visibility on acceptance.

An isolated Windows Release run at windowed 1920×1080 activated the chamber
script, positioned Kyle at the controls, and entered red 0/1/3, green 2/3/2
and blue 1/2/1 using player input. The first accepted code moved the ramp
to its extended reference tag. The second hid the exit field. All three
Accept controls retired after validation, and the matched blue capture
showed all three pieces combined. Retail scripts open the exit door on the
third acceptance. Traversal through that door remains unverified. The user's
`terminal` save was preserved. Its copy restarted the map because the
staged script checksum differed.

## Kejim dropped weapon contact

Capture 72 shows the E-11 resting on the generic pickup box. The native
moveable item now builds its rigid-body hull from the reference mesh bounds
for opt-in JK2 weapons. The box is inset by up to the native quarter-unit
sweep clearance so the visible mesh can reach the floor. The pickup trigger
stays independent, and an explicit collision model still takes precedence.
An isolated Kejim Post run
checked the E-11 and DEMP 2 hulls against their loaded render models, with
the former E-11 box spawned alongside for comparison.

## Kejim security window edge

Capture 73 looks through world brush faces 10373 and 10374, separated by
16 units. Native wireframe views from both sides and ray checks against the
compiled triangles found no coplanar faces in the sampled window region.
Disabling native specular changed the appearance of the border in the
matched view. The original flicker remained unconfirmed, so the previous
material and converter behavior were restored.

OpenJK reference captures then showed the same printed border with a faint
reflection across the glass. The current conversion retains the retail
attenuation and alpha border and inserts the original reflection image
between them as an additive pass. It uses the pane UVs and 80% gain as an
approximation of Raven's view-dependent projection. The native material
parsed with all three stages, and the installed result was checked from
both sides at 1920×1080.

A second comparison aligned the OpenJK and JKX eye positions and fields
of view. It identified missing `textures/kejim/trim02` behind the glass,
including source surface 10364. Raven's glazing brush 4841 has a caulk
brush shader and solid translucent glass faces. The opaque native proxy
made dmap clip the trim. The converter now derives proxy opacity from
the visible faces of nodraw-backed brushes when all of those faces are
solid and translucent. The Kejim rebuild restored the trim and retained
the original portal list and map CRC.

## Kejim second walkway explosion

Capture 74 shows the opening left when retail `hall_fall2` breaks
`walkway2`. The same script activates `bhall_boom`, retail entity 1815.
The converter now binds that entity to the existing native huge explosion
and requires the receiver in the walkway validation. An isolated run
spawned the corresponding native receiver and triggered the original
converted callback. The effect rendered at the authored origin without
the earlier missing-target warning. The installed map received only the
new point-effect entity. Its existing compiled geometry and light grid
were retained.

## Kejim saber combat and presentation

Outcast's `bg_pmove.cpp` and `bg_panimate.cpp` provide the attack-quadrant
selection, linked animation names and eligibility conditions for the special
moves. `wp_saber.cpp` assigns no base damage to an active blade at rest.
`cg_players.cpp` supplies the wall contact behavior and the reference timing
for visible blade travel. JKX plays the converted retail clips through the
SDK animator and traces the blade from the bound hilt. Idle contact produces
feedback without dealing damage. Transition damage uses a reduced native
scale. The current implementation still applies one hit per target per move
and uses the JKX damage definitions and simplified momentum rules.

The Windows Release sweep fixture passed. A separate 1920×1080 Kejim Post run
used the quiet profile, skipped cinematics and removed unrelated actors.
It exercised first- and third-person ignition and retraction, the fast lunge,
medium attack chains, strong transitions, recovery and wall contact. The
converter exported six retail impact clips, and the engine loaded the wall
sound during play. A save made during a medium attack loaded and redrew the
blade with the new JKX save layout. Retest natural saber acquisition, rear
attacks, both medium flips, the strong leap, actor hit reactions, retail damage
values and the precise restored frame separately. Older JKX saves use an
incompatible layout.

The saber point light follows the visible blade midpoint. Its radius ramps
from 32 to 400 units during extension, using the charging-weapon falloff
texture. The moving light retains the saber's shadowless behavior. The staged
`jkx_saber_hum.wav` contains 38,058 mono
samples at 22,050 Hz. A Hann-windowed FFT put its strongest tone near 92.9 Hz.
A second FFT of the mean-subtracted RMS envelope, calculated in 44-sample
blocks, peaked near 16.7 Hz. The light material uses that amplitude pulse for
±4% brightness variation. At the crest, the blue light blends 25% toward
white. The other point-light colors keep their hue.

First person uses a camera-relative copy of the animated hilt, with a raised
grip and an inward cant. The blade and its trail follow that pose. Collision,
damage and the light source still use the third-person hand socket. The
presented blade also clips against walls in the first-person view.

The saber blade reuses the fixture-halo falloff across its width. Narrow
core and edge layers give way to a wider, dimmer colored halo. The swing
trail joins sampled poses with trapezoidal sections. The newest portion keeps
a near-white center and a narrow colored rim. Older sections fade through the
blade color within 20 ms. The beam and fresh trail blend their bright core
20% toward the blade color. Kejim Post captures checked the ready blade and
swings in both camera modes.

Kyle's saber color can be previewed live through the archived
jkx_saberColor console setting. It accepts blue, green, red, orange, yellow,
purple and default. The default uses the player's authored color, with blue
as the fallback. The same palette drives the beam, tip, trail and point light.

The saber halo reuses the fixture flare deform and quadratic falloff. It
follows the midpoint and orientation of the visible blade, reaches roughly
character size at full extension and brightens when the blade moves. The
first-person intensity falls off near the camera. Kejim Post captures checked
blue in both views and purple in third person. The archived jkx_saberHaloSize
setting scales the halo from 0 (off) to 2.5, with 1 as the default.

The camera-facing saber streak adds a narrow horizontal glow at the tip. It
fades in when the blade points within about 30 degrees of the eye, peaks
within about 8 degrees, and is blocked by solid geometry. The effect uses
the selected saber color. The archived jkx_saberStreakSize setting ranges
from 0 (off) to 2.5, with 1 as the default.

Outcast's ready-saber movement uses BOTH_RUN2 for both animation channels
while Kyle runs forward and BOTH_WALK1 on both while he walks forward. The
saber-wielding NPC walk uses BOTH_WALK2. JKX synchronizes Kyle's torso and
legs to the same gait while he holds a ready saber and selects his style
stance when he stops.

Outcast sets saberActive as it accepts an attack with the hilt in hand.
JKX now starts extension and the attack windup together on that input. A
quick press commits the swing, and an attack during retraction reverses the
blade from its current length.

Outcast's grounded saber attacks with neutral input drive both animation
channels. JKX now uses the same rule for windup, strike and recovery, and
returns the legs to locomotion when the next move starts with movement input.
A neutral attack looking more than 30 degrees up or down uses the overhead
cut. Holding attack without directional input recovers before starting another
strike. Outcast's target-selected attack directions remain a separate gap.

Outcast's CG_CreateSaberMarks joins consecutive blade contacts on solid
architecture. JKX now projects that path as a 2.6-unit-wide dark scorch. A
pale hot core and a wider amber halo fade to transparent over six seconds
as the dark mark fades in. The projector
clips against world surfaces and inline brush models and restarts the path
at a break in contact or a sharp
change of surface. In Kejim Post, the path was visible on a world wall and
a separate door brush after the glow cooled.

Outcast's Bryar primary and E-11 call the same blaster spark effect on wall
hits. JKX combines a short contact fan with longer flying streaks and small embers. Turret
and mounted-blaster impacts use the same spark family. The Repeater
primary uses its own small contact spark. The effect can play on native
door brushes and on invisible structural collision independently of decal
eligibility. In the Kejim Post Release test, captures showed the Bryar
and E-11 bursts on the same door. The log confirmed the Repeater contact
effect and the existing rocket explosion at that door. Turret impacts,
charged Bryar tiers and retail spark audio were outside this check.

Weapon marks project onto the visible architecture through a shallow
collision margin. A single decal carries the bright core, ember halo and
char, with an eased three-second crossfade and an eased fade before the
ten-second lifetime ends. Static door marks stay with the render model.
The Kejim Post door capture uses an isolated test light to show the char
on the dark panel.

The Bryar adds wall-impact particles in direct proportion to its one-second
charge, up to twice the normal count. The bolt carries the charge at release.
In Kejim Post, a deterministic BSE count pass produced 22 particles uncharged,
33 at half charge and 44 at full charge. A primary shot after full charge and
an E-11 shot each still produced 22.

The saber emits long streaks and small, motion-aligned flecks on entity hits.
Both use a tapered filament texture. The effect uses the existing contact
and damage paths, including hits between sampled swing poses. Kejim Post
checks covered a stormtrooper
and a turret. With particle-count variation disabled, the expanded burst
produced 7 streaks and 40 small embers on the stormtrooper.

The Outcast first-person stun baton attaches three separate pieces to
the hand model's barrel tags. The converter binds each piece to its
original track in the native idle, attack, raise and putaway clips. The
prongs retain both of Outcast's additive scrolling field layers. Native
material conversion approximates the source spatial turbulence with
animated UV scroll. The staged Kejim Post build showed the field in idle
and the pieces opening during the strike before returning to ready.

JKX rockets, thermal detonators, player trip mines, DetPacks and flechette
grenades play the native Q4 medium surface explosion used on Kejim's
explosive crates. Their projectile definitions request the burst at
detonation. Contact placement and bounces leave it quiet. The Kejim Post
Release checks recorded one burst per rocket, detonator, mine and pack,
and two for the flechette pair when their individual fuses expired. The
standard and alternate rocket shots hit the test door.

## Outcast single-player saber combat audit

Evidence baseline on November 24, 2026: JKX `0baaa8ad8`, local OpenJK `260c59c2` under `references/OpenJK/codeJK2/game/`, and installed Outcast `assets0.pk3`. The comparisons below use the single-player implementation and the default `g_saberRealisticCombat 0`. Prior Pit runs establish specific interactions. The source comparison does not establish distributions of human duel outcomes or equality with the closed retail executable.

### What makes Tavion different

The installed Pit BSP places one `NPC_Tavion` with origin and yaw only. There is no health override or combat script on her entity. Her differences from an ordinary Reborn start in `ext_data/npcs.cfg` and continue in the shared Jedi AI, animation rules and collision resolver. These are the authored values, before spawn adjustment, enemy rating and combat events.

| Retail actor | Rank field | Health | Aggression | Evasion | Reactions | Walk / run |
|---|---|---:|---:|---:|---:|---:|
| Tavion | commander | 300 | 3 | 4 | 3 | 55 / 200 |
| Luke | captain | 200 | 3 | 5 | 3 | 55 / 200 |
| Desann | captain | 500 | 3 | 5 | 3 | 55 / 200 |
| Reborn | unspecified in this entry | 40 | 1 | 1 | 1 | 45 / 180 |
| RebornFencer | ltjg | 100 | 4 | 2 | 3 | 55 / 200 |
| ShadowTrooper | ltcomm | 200 | 5 | 4 | 5 | 55 / 200 |

The values are inputs, not percentages. `NPC_Begin` in `NPC_spawn.cpp` gives explicit map health precedence. For Tavion's NPC-defined health it adds one quarter per difficulty step, yielding 300, 375 and 450. Reborn and Shadowtroopers are explicitly exempt. The JKX duelist exporter writes 300 for Tavion at every difficulty. `NPC_Jedi_RateNewEnemy` also computes an opening aggression from current health, the opponent's weapon and the previous aggression. For a full-health easy Pit Tavion rating saber Kyle, the formula gives ceil((9 + 7 + 3)/3) = 7. Starting her AI at 3 throughout the fight would also be inaccurate. JKX starts from a fallback of 6 and updates it through a subset of the events.

### One exchange, from input to recovery

| Decision | Outcast SP | Current JKX and consequence |
|---|---|---|
| Open a cut | Movement, current move, style and target context feed `PM_SaberAttackForMovement`. A move has a start quadrant, end quadrant, and legal transitions. Situational moves include rear attacks, lunges and aerial attacks. | Kyle has directional cuts, specials, transitions and returns. The NPC samples one of seven normal cuts when ready. A successful parry can skip the windup, but its follow-up direction is still sampled. |
| Continue or recover | `PM_SaberKataDone` constrains strong chains by angle and count, applies a randomized limit to medium, and exempts styles above three from the normal chain limit. Tavion uses style five. Selected style-five transitions play at 1.5 times their source rate. | Kyle has strong and medium chain limits. The NPC controller normally goes from strike directly into recovery; it has no equivalent style-five transition chain. Repeated separate attacks leave predictable openings even when individual clips look correct. |
| Anticipate the opponent | `Jedi_SaberBlock` compares the opponent's blade with the defender's vertical body axis. It reconstructs motion from previous and current hilt and tip poses and estimates the incoming hit. The fallback rejects a blade moving away. | `TrySaberMeleeParry` starts with the attacking segment already passing close to the defending blade. The guarded crossing is useful physical evidence, but it comes too late to make her raise her guard toward many incoming cuts. |
| Select a defense | `Jedi_SaberBlockGo` uses incoming height, side, direction, grounded state, weapon availability and animation constraints to choose among upper/lower parry, duck, dodge, leap and combined responses. Tavion is explicitly a quick reactor. On normal rules, her parry recalculation can be zero on medium and hard. Other gates still apply. | Tavion can interrupt windup and can butterfly on an eligible low crossing. Her ordinary strike and recovery phases reject a new melee parry. Her low evasion is downstream of blade intersection. Merely increasing its one-in-three roll leaves the missing threat cases unreachable. |
| Resolve blade contact | Both actors' attack/defense states and animation power matter. Retail distinguishes deflections, bounces, broken parries, knockaways and eligible locks. A special power-three unblockable is downgraded against Tavion, Luke and Desann for collision resolution. This exception does not cover every strong swing. | JKX has blade crossing, directional guard reactions, stagger and broken guards. It lacks the complete two-attacker deflection and lock outcomes. The order in which a strike meets the opposing blade or the body can therefore decide a different exchange. |
| Apply injury | `WP_SaberDamageTrace` sweeps from old to new blade poses. Ghoul2 entry and exit information contributes to a per-victim accumulation. Location, attack power, contact relative to the blade collision and final caps affect applied damage. The player has a separate 50-point cap in the saber-victim branch. | Kyle's melee checks the posed duelist mesh and applies a joint-derived location cap; it records a victim once per attack phase. Tavion's outgoing slash has its own hit flag, sampled time window and damage definition. A successful cut by Kyle and an equivalent cut by Tavion still do not pass through the same injury calculation. |
| Leave the exchange | The outcome sets flags consumed on subsequent decisions. A hit or parry can lower aggression, a broken defense can trigger a larger reduction, and selected skilled opponents can immediately counter after parrying. | Some event adjustments and a counter flag exist. SDK action completion now releases pursuit correctly. Persisting a fixed recovery after almost every normal strike still changes initiative. |

Primary paths: `bg_panimate.cpp` (`PM_PowerLevelForSaberAnim`, `PM_SaberKataDone`, `PM_SaberStartTransAnim`), `AI_Jedi.cpp` (`Jedi_ReCalcParryTime`, `Jedi_SaberBusy`, `Jedi_SaberBlockGo`, `Jedi_SaberBlock`, `Jedi_AttackDecide`), and `wp_saber.cpp` (`WP_SaberDamageEffects`, `WP_SaberDamageTrace`, `WP_SaberApplyDamage`). JKX counterparts are `weapon/WeaponSaber.cpp`, `weapon/SaberOffense.h`, `weapon/SaberSweep.h`, `ai/Jedi.cpp` and `idPlayer::TrySaberMeleeParry`.

### Movement, Force use and encounters

* **Spacing and facing.** `Jedi_Combat` predicts a moving opponent 300 ms ahead, subtracts saber reach and body allowance, updates aggression and movement, faces the opponent, evaluates evasion, applies movement timers and decides whether to attack. A distance of −16 means the enemy is inside estimated reach. JKX reproduces the prediction and close-retreat threshold. Its footwork is called from attack readiness and an accepted step returns before an attack can start. Retail can combine a strafe and an attack in the same command. This architectural difference can make JKX alternate between backing away and rushing in even at similar average separation.
* **Defensive timers.** Retail keeps separate decisions for recalculating a block, holding a parry, delaying a new attack and maintaining a strafe direction. Recalculation after zero milliseconds permits an early decision; it does not guarantee a successful block. Widening the blade-crossing tolerance would change actual collisions for every attack and would leave this timing difference intact.
* **Force choices.** Retail considers grounded state, distance, enemy weapon, ongoing powers, rank and class. Tavion has special cases for matching Speed and for attack follow-ups. JKX has actual energy use, Grip and Lightning channels, Push, Pull, Speed and saber flight. Its scheduler filters powers by eligibility and samples the remaining list. Power availability is stronger evidence than frequency or timing parity. A selection roll on every eligible decision has a different effect from a roll only after the relevant tactical event.
* **Bolts and thrown sabers.** Retail has incoming-projectile defense as well as melee threat prediction. Saber flight changes which evasions remain available. Kyle's JKX throw has rank-dependent steering/range and return behavior. NPC flight uses a different controller. A successful reflection or return does not establish that an exposed thrower can defend as in Outcast.
* **Locks.** Retail lock eligibility includes opponents on different teams, both grounded, mutual facing, a height difference of at most 18 and distance between 8 and 80 units, with further restrictions. `PM_SaberLocked` advances a paired contest and handles victory, draw and stalemate. A synchronized clash effect alone cannot reproduce the resulting change of initiative.
* **Non-duelists.** Retail's stormtrooper investigation path can notice an active, held saber earlier. Its group combat-point selector requests enemy avoidance with a distance of 256 against an active blade, then relaxes criteria if it cannot find a route. This is distinct from a blanket flee order. Allied Jedi also have a follow-leader path, reduce aggression out of combat, and can pursue a dropped saber. These paths require separate encounter tests; Pit with one opponent cannot qualify them.
* **Idle contact.** Under default retail rules the ready state sets base damage to zero and permits contact effects. Special settings and target-specific damage handling complicate the final result. Sparks or apparent blade shortening alone do not establish a damage tick rate. JKX also separates presentation contact from offensive sweeps; its 95/150 ms presentation timers are not damage frequencies.

Sources for these distinctions are `AI_Jedi.cpp` (`Jedi_CombatDistance`, `Jedi_SetEnemyInfo`, `Jedi_CombatTimersUpdate`, `Jedi_EvasionSaber`, `NPC_BSJedi_FollowLeader`), `AI_Stormtrooper.cpp` (saber awareness and `CP_AVOID_ENEMY`), `wp_saber.cpp` (`WP_SabersCheckLock`, `WP_SaberThrow`, incoming missile handling), and `bg_pmove.cpp` (`PM_SaberLocked`).

### Which differences to measure first

1. **Prediction and reaction eligibility.** Test overhead, lateral and low incoming cuts from both sides, plus a near miss moving away. Capture the attacker's blade poses, Tavion's first defensive input, reaction animation and first physical contact. Compare easy with medium and hard. The distinguishing result is whether she starts the correct response before contact and leaves a genuine near miss alone.
2. **Initiative and simultaneous movement.** Compare approach, strafe during a cut, retreat, successful parry and broken parry. Record whether she can move while attacking, which follow-up is selected, and elapsed time to the next offensive or defensive decision. Include an unsafe ledge on one side so an apparent dodge cannot pass through a missing navigation check.
3. **Damage in both directions.** Repeat a grazing arm hit, a deep torso cut and a blade interception before a body hit. Record target, location, move power and health delta. Separate landed-hit damage from the number of opportunities Kyle gets. Match starting health and difficulty when measuring behavior, then separately verify authored spawn health.
4. **Broader opponents.** Repeat with Luke, a basic Reborn, a fencer and a blaster-equipped opponent before generalizing a Tavion rule. Add a participant already in a lock and an airborne or disarmed opponent for the state-dependent branches.

Previous Pit captures verify selected attacks, parries, footwork and damage. One strong arm hit for 19 and one win by either side do not measure difficulty parity. Useful comparison evidence is a set of short exchanges with the same starting conditions, inputs and difficulty, summarized by reaction lead time, landed hits per attempted cut, recovery openings and damage by location. Video shows the visible result; synchronized state and blade traces distinguish why it happened.

### November 24 implementation and measured results

The comparison above describes the pre-port revision. The Release Pit spawn fixture
now measures Tavion at 300/375/450 and Luke at 200/250/300 on easy/medium/hard.
A map override of 71 yields 71 on all three settings. Duelists rate a newly
acquired enemy by current health, weapon and separation. They read the incoming
blade sweep before contact, choose directional guards or evasions, and follow the
previous cut's quadrant when chaining. The shared clip reader resolves reversed
transitions even where the source table mixes upper and lower case.

The ranged Force decision now follows the senior Jedi branch of
`Jedi_CombatDistance`. Against a non-saber opponent the decision gets a second
chance. Pull and lightning have separate rolls before grip and throw. The
channel times use the retail grip and ranked lightning ranges. Native cooldown,
energy and movement still affect how often these choices occur.

`tools/tests/pit_saber_exchange.py` captured five matching input intervals in
OpenJK2 and JKX on Pit. These are diagnostic encounters with repositioned Kyle.
They show divergent spacing and attacks. A second five-interval sequence using
`--from-spawn` kept each game's authored loadout and starting position. JKX
recorded Tavion guarding, starting a style-five cut, striking and recovering
on that route. The diagnostic run also recorded her left butterfly. The samples
cannot establish equality of decision frequencies. The native sweep fixture and staged Pit contact fixture
passed, with observed damage in both directions. Open items include paired
locks, per-location accumulated blade penetration, predictive missile defense,
complete jump and duck decisions, and repeated ordinary duels across difficulty levels.

The retail campaign inventory covers 2,059 NPC spawn entities across 25 maps.
Its 71 candidate NPC variant names resolve in the installed definitions. Source
entity IDs match staged map output for 117 of 124 Kejim Post spawners and 56 of
90 Kejim Base spawners. An ID match establishes export provenance only.
For ranged actors already using authored combat points, the selection now
prefers reachable points that avoid the enemy's active saber. The complete
retail squad dispatcher and specialist actor families still require separate
behavior checks.

The Pit spectator test (`pit_saber_exchange.py --spectator`) spawns Luke and
keeps Kyle untargetable in both games. In JKX the defense sampler had skipped
NPC blade motion during transitions and restricted quick reactions to style
five. Duelists now read those transitions and use defense rank and difficulty
for quick reactions. Their feet can also retreat or strafe during torso actions,
with an active step retaining its movement goal during tactical chase updates.
In the medium spectator run Luke played a back-left dodge and Tavion played a
front-right dodge and a left cartwheel. Twelve capture intervals establish that
both actors evaded in combat. Retail evasion frequency remains unqualified.

For full medium-difficulty Pit bouts, run `tools/tests/pit_saber_exchange.py`
with `--openjo` pointing to OpenJO SP, `--q4` pointing to the Q4 installation,
and `--battle near|flank|walkway|bridge` (one placement per invocation).
Apply `tools/tests/openjo_duel_trace.patch` to OpenJK revision `260c59c2`,
build its JK2 SP game module and pass the DLL via `--openjo-trace-module`.
The patch logs Jedi decisions and deaths. The harness loads it from the
isolated OpenJK profile for the duration of the run. Kyle observes with
notarget. JKX samples health, position and AI status about once per game
second. A death or the simulation-time limit ends the observation.

In one exchange per placement, Tavion defeated Luke from the close start
in 2.9 seconds in OpenJK2 and about 24 seconds in JKX. From the flank,
Luke defeated Tavion in 42 seconds in OpenJK2, while Tavion defeated Luke
in about 25 seconds in JKX. Retail Tavion also won from the bridge start
in 61 seconds, and Luke won from the walkway start in 39 seconds.
Times are measured from first observation. These runs use independent
random decisions and do not establish win rates.

OpenJK2 Tavion entered jumping flip slash, jumping flip stab, butterfly
and wall-run leg clips during the bridge bout. Counting only defensive
dodge selections misses part of the movement visible in a retail duel.
JKX also exhibits a distinct re-engagement issue when the opponents are on
different floors. The jump-chase gate requires a recorded ranged threat.
From the JKX bridge start Luke and Tavion stayed 80 units apart vertically
with their original 250 and 375 health through the 30-second observation.
On the walkway they traded damage, then Tavion dropped 80 units below Luke.
Both reported idle with no movement goal and remained at 140 and 202 health
respectively through the five-minute limit. Neither observation was a win.

### Pit pursuit and NPC duel spacing

The earlier stalls above were reproduced before changing pursuit. The combat
logs showed grounded opponents with a live enemy and no movement goal. Waiting
for an incoming bolt kept either saber fighter from attempting a jump. Native
visibility could also drop at the lip of the ledge. The duelist now tests its
walk path and floor support, tries native navigation for an obscured opponent,
and checks a full-hull ballistic path to a supported landing. Scripted moves
retain control. A hunt with no native route can try a collision-checked jump;
that last fallback differs from Outcast's sight test.

Kyle and the duelist share the forward and vertical launch for flip stab and
flip slash. The full-body NPC move has the retail 300 ms lead-in and trailing
damage exclusion. The one-sided flip-window and short-animation boundaries
are covered by the native saber-sweep fixture. Authored jump and damage
conditions still require independent checks for other acrobatics.

**Matched in source only.** Jedi combat spacing uses predicted saber reach,
aggression, a 250–1,000 ms backward command, a 500–2,000 ms forward command,
and a 1–2 second pause when reversing direction. The SDK tracks destinations,
so a duelist must protect its retreat from an intervening melee chase command.
See `Jedi_CombatDistance`, `Jedi_DebounceDirectionChanges` and
`Jedi_CombatTimersUpdate` in Outcast's `AI_Jedi.cpp`. A native path goal and
Outcast's movement command can still produce different displacements.

**Still open.** JKX resolves one damaging hit per victim per swing. Retail
accumulates posed body entry and exit distances across traces before applying
hit-location modifiers and damage limits. The paired lock contest, simultaneous
clashes, wall-running evasions, complete saber-flight interceptions, unsafe
landing rejection in a controlled fight and the full player-style matrix remain
unqualified. The OpenJK2 authored-spawn style capture originally showed Kyle
holding a pistol. It cannot establish player melee parity. The NPC spectator
matrix uses no attack input and logs the two opponents separately.

Reproduce the NPC matrix with `--trial 1`, `2` and `3` for each of the four
placements. Trials two and three advance the native SP random stream before
spawning the observer's opponent; SP otherwise resets the stream on each load.
`tools/tests/pit_battle_report.py` reads the two isolated profile logs and prints
each finish, observed duration, flip entries, health and separation. Close
means a three-dimensional origin separation of at most 100 units, sampled once
per observed game second. This is a spacing metric, not a blade contact.

**Verified in Pit, medium.** All twelve JKX bouts and twelve muted OpenJK2
bouts ended in a death. Observed fight times in game seconds, in trial order:

| Luke placement | OpenJK2 | JKX |
| --- | --- | --- |
| Bridge | 30.1 / 29.8 / 36.8 | 28.7 / 35.5 / 33.6 |
| Walkway | 46.5 / 46.9 / 43.9 | 19.9 / 51.1 / 64.8 |
| Flank | 21.6 / 6.3 / 33.2 | 100.0 / 40.4 / 31.6 |
| Near | 52.4 / 20.3 / 71.5 | 48.3 / 40.4 / 37.5 |

Before the directional movement changes, 484 of 539 JKX spacing samples
(90%) were inside 100 units. Afterward it was 384 of 515 (75%). OpenJK2
had 186 of 443 (42%). The bridge remains especially crowded: 92 of 93
JKX samples versus 42 of 98 in OpenJK2. Tavion entered 19 flip stabs or
slashes in JKX versus 46 in OpenJK2; Luke entered 12 versus 9. Tavion won
11 JKX bouts and 7 OpenJK2 bouts. These counts describe this matrix, not
estimated win probabilities. Native entries use move-start logs and retail
entries use changes in the AI tick's leg clip. The tick can miss a brief clip.

**Guard animation interruptions.** The medium near-placement fight had 19
Luke and 15 Tavion guard-to-guard starts less than 100 ms apart. Retail
`NPC_Think` runs behavior every 100 ms, or every 50 ms for saber users ranked
above lieutenant junior grade on hard. JKX now observes blade motion each
physics frame and evaluates its anticipatory guard on the behavior clock.
Blade interception still runs during combat sweeps. A fresh near-placement
fight ended with Luke's death. Its 21 Luke and 27 Tavion guard starts had
a minimum interval of 112 ms for each actor. The regression check rejects
sub-100 ms anticipatory guard starts on easy and medium. The earlier
24-fight matrix predates this change. Replacement spectator clips use
150 distinct captured frames at two fixed simulation steps per frame.

**Attack recoil.** Outcast's `PM_WeaponLightsaber` turns a directional
melee block during an ordinary cut into `BLOCKED_ATK_BOUNCE` and sets
weapon time from the recoil animation. JKX had played a directional guard
or treated recoil as interruptible recovery. The duelist now uses its
current cut's recoil and gives it its own phase. A threat prediction can
observe an attack through its wind-up, transition and strike. A physical
interception can interrupt it. This separates JKX's prediction from its
contact response; exact retail interruption eligibility is still open.

An intermediate run exposed one sampled idle torso pose between Luke's
two cuts at about 23 seconds. The SDK torso action and the duelist both
handled the end time in the same tick. The torso action now retains the
channel until the duelist releases the sequence. In the subsequent
near-placement medium fight, 31 ordinary cuts reached their end time
before the next requested move. Six were replaced early following a
logged clash. The 45 torso samples taken during cuts before a clash or
the end of the fight showed zero idle poses. Luke died in this run.
The final cut without a subsequent move is excluded from the timing
counts. These are sampled torso poses, not a frame-by-frame comparison.

An additional near-placement fight with per-hit logging recorded 17 NPC saber
damage events in JKX (median 25, range 5–30) and 31 in OpenJK2 (median 7,
range 2–100). This is one independent fight per engine. JKX logs the health
delta and the reference logs damage in the retail combat path. The distributions
point to contact resolution for further comparison, without establishing a
damage multiplier. No spectator blaster input was used in the 24-fight matrix.

The Pit spawn fixture verified Desann at 500/625/750 health across the three
difficulties and the ordinary Reborn at 40. Desann uses the larger compiled
navigation hull. The acrobat, fencer and Force-user Reborn variant bundles
were staged. The boss variant's torso uses a second alpha-blended
`alphaGen lightingSpecular` stage that the native material planner rejects.
That actor remains unqualified.

## Pit and Tavion

While testing Pit re-engagement, Tavion held a clear line of sight to Kyle with her saber phase ready and her torso playing looping idle. The SDK action remained active past the recorded recovery end and prevented both pursuit and new swings. Mobile saber moves now use their own phase end time for the native torso action and start playback through the actor animation API. The SDK still handles action cleanup and interruptions.

Duelists now try to retreat when predicted separation is at least 16 units inside saber reach. They can also choose a lateral step and back off at lower aggression after exchanges. This adapts Outcast's Jedi_CombatDistance, Jedi_Strafe and saber event rules to short native navigation goals. In the staged Pit exchange, Tavion played BOTH_WALKBACK1 at game times 9104 and 10480, then returned to a style-five attack recovery at 11344. Both combatants dealt damage. These samples verify retreat and renewed attacks. They do not establish retail decision frequencies.

Kyle's melee sweep against a living saber NPC now confirms the posed mesh and uses the nearest skeletal joint to approximate Outcast's per-location damage cap. The November 24 Pit strong-style test traced a hit on Tavion's left upper arm (joint 43) for 19 damage; the previous movement-hull path could award 100. The native game still applies one hit per victim per swing instead of accumulating Ghoul2 entry/exit distances. Retail NPC_Begin also scales Tavion's NPC-defined 300 base health on medium and hard; the current export still grants 300.

November 24 melee checks used a fresh Pit with zero starting armor. In a 1080p background JKX run Kyle approached, strafed, attacked, backed away and guarded. Repeating the same input sequence with strong style produced four broken-guard reactions and one Kyle parry. Kyle landed two 100-point strikes and lighter contacts. Tavion went from 300 health to 85 and landed two hits. With medium style Tavion parried Kyle and survived with 117 health after defeating him. Her opening style-five cut advanced about 54 units from windup through recovery. These are individual exchanges, not a balance target. The native geometry fixture checks the crossing point, separated segments, parallel blades and a collapsed blade.

The muted OpenJK2 Pit reference confirmed Tavion attacking and moving opposite a saber-equipped Kyle. Decision and reaction rules were traced separately in retail `AI_Jedi.cpp` (enemy prediction, attack choice and evasions), `bg_panimate.cpp` (animation power and reactions) and `wp_saber.cpp` (contact ordering and broken parries). Full lock contests, angle-dependent deflection into a new attack, simultaneous offensive clashes, full evasion selection and motion-dependent damage remain open. The input runs do not establish human timing or retail outcome frequencies.


The retail `maps/pit.bsp` has one NPC, `NPC_Tavion` (source entity 5).
JKX keeps Tavion's authored spawn and converts her retail model, skin, and
saber attachment. The shared humanoid export contains all 989 authored clips.
Outcast's `npcs.cfg`, `AI_Jedi.cpp`, `bg_pmove.cpp`, and `wp_saber.cpp` supply
the movement settings, 300 health, red blade, and level-five saber sequences.
The native encounter starts Kyle with an active saber loadout for duel testing.

Convert the actor with `q3Convert jk2-tavion <retail-base>` and the arena with
`q3Convert --namespace jk2 scene <pit.bsp> 0 pit <retail-base> inline-world`,
then compile the staged map with `dmap shadowOpt 1 maps/jk2/pit`. The Release
build compiled one render area and 446 reachable AAS32 areas without a leak.
The Pit preview scales the six retained lamps to one sixteenth of the default
native intensity to keep the authored scale-four lamps from washing out the
arena. The encounter uses no newly baked grid.

On the normal spawn route, Tavion pursued Kyle around the ring, played retail
level-five windups, strikes, and recoveries, and registered swept blade hits.
God mode prolonged that route. A separate close-range diagnostic with damage
enabled recorded three 28-point hits. Parry ripostes and butterfly evasion
have native paths and remain unqualified in game. Retail Force use, saber locks,
directional combo chaining, and mid-duel save restoration remain open.

Tavion shares Kyle's layered blade rendering, including the bright core and
tip cap, with the red blade tint. A staged Release run in Pit captured both
blades during level-five strikes and confirmed blade hits still register.

Outcast enables automatic saber blocking by default. JKX's passive guard
accepted only defense rank one, which excluded Pit's rank-three loadout.
The staged Release check confirmed front parries, Tavion's authored level-five
bounce animations, and a damaging hit after Kyle turned away. JKX still uses
its native facing check and top-block pose. Outcast's directional block
selection, blade collision volumes and saber locks remain open.

Outcast's missile scan acquires the hostile shooter, activates Tavion's blade,
and selects a block. A muted OpenJO ledge comparison also showed Tavion
starting a pursuit jump after the Bryar shots. JKX handles the direct bolt
before impact damage, selects an authored block clip, and sends the bolt back
at its original speed. An elevated ranged threat can then trigger a checked
jump to a nearby support surface using the native collision hull. JKX reacts
at bolt contact and does not yet reproduce Outcast's pre-impact evasion scan
or the difficulty-dependent reflection probabilities.
In the staged Release rerun, the first Bryar bolt triggered Tavion and was
reflected at 1,800 units per second. Tavion landed on Kyle's spawn ledge,
224 units above her starting floor. One later shot dealt 14 damage during the
sequence. Kyle fired from his authored spawn without movement input or a
teleport. His position changed after Tavion reached him.

Tavion's native windup and strike states now use the SDK's continuous enemy
facing command. At the end of a windup, she checks the target's angle, melee
range and line of sight before committing to the authored swing.
The final Release capture starts on Kyle's normal ledge with no movement input
or teleport. Kyle fires one Bryar shot and switches back to his lit saber.
Tavion deflects the shot, lands on the ledge, tracks Kyle and kills him. The
12-second capture includes the native third-person death camera at 1080p and
30 FPS. The capture itself stays local.

### Luke versus Tavion

`q3Convert jk2-luke <retail-base>` exports Luke's retail model, default skin,
hand attachment and full 989-clip humanoid table. The converter shares the
animation library with Tavion. Luke uses his authored green saber, player
team, 200 health, walk and run speeds, and turn rate. Spawn him on the arena
floor with `spawn jkx_luke` in a cheat-enabled Pit session.

Luke and Tavion use the same native duelist controller on opposing teams.
Luke selects from Outcast's three regular saber styles. The current selection
is randomized per attack. Tavion retains her dedicated level-five set. A
Release spectator run spawned Luke on the arena floor and recorded both NPCs
landing saber hits and parrying before Tavion defeated Luke. Luke's broader
behavior and Outcast's style-switching heuristics remain open.

Both converted duelists inherit the existing JKX humanoid death definition.
Luke stayed in the arena after Tavion's killing strike. A separate diagnostic
then applied lethal damage to Tavion. Both completed their retail death clip,
entered ragdoll from frame 40, and remained visible. The largest joint-position
change measured at either handoff was 0.233 units.

### NPC Force powers

The duelist AI uses the power ranks in Outcast's `WP_InitForcePowers`.
Luke has rank-three Push, Pull, Speed and Saber Throw. Tavion has rank-three
Push, Speed and Saber Throw, rank-two Pull, and rank-two Grip and Lightning.
The earlier jump-pursuit behavior remains available.

The shared saber offense gate now accepts the three retail ranks. Its old
rank-one-only condition prevented Pit's rank-three Kyle from attacking. A
Release run from the normal Pit spawn completed windup, strike and recovery
for all three saber styles. The sweep fixture rejects ranks below one and
above three while accepting ranks one through three.

The native combat scheduler chooses among powers by range, facing, line of
sight, energy and cooldown. Push and Pull displace opponents through native
collision. Speed accelerates ground movement. Saber Throw sweeps the spinning
hilt out and back, with one attack contact per throw. Tavion's Grip lifts and
holds a target, and her Lightning damages it while a clear line remains.
Force sounds and the Lightning beam share the existing player presentation.

Focused Release checks exercised all six powers. Push and Pull moved the
opponent in opposite directions, Grip lifted the opponent 48 units, Lightning
dealt repeated damage, and an opponent parried a thrown saber before it returned.
In an ordinary Pit duel without forced power selections, Tavion used Push and
Grip and Luke used Speed and Push. Outcast's exact tactical choices, cooldowns
and resistance rules remain approximations alongside the existing jump logic.

### Kyle's controlled saber throw

Alternate fire launches Kyle's saber. Releasing the button recalls it after
the retail one-second minimum. Rank one travels straight up to 256 units and
returns at range. Rank two follows view direction at a 400-unit range. Rank
three adds visible hostile-target seeking within that range, requires 20 Force
to launch, spends 10 at launch, and drains one point every 100 ms while held.
Lower ranks return after three seconds. Blade and hilt spin together using the
authored socket at the retail 600, 800 and 1,200 degrees per second. The blade
uses the same colors and layered core as the held saber, with its motion trail.

Pit grants retail rank-two throw. `give force` grants rank three, and translated
`SET_SABER_THROW` accepts ranks zero through three. The flight state is stored
with the weapon. The player cannot guard or swing while the saber is away.
The existing NPC throw uses the same corrected spinning model transform.

Release checks confirmed disabled rank zero, launch/return/catch for ranks
one through three, view steering at rank two, a hit on Tavion, first-person
flight, and catch after a solid obstruction. The local 1080p clip shows a
rank-two throw, camera steering and catch. Weapon switching and cinematic
interruption reset the current flight. Retail dropped-saber recovery, exact
swept-cut damage and mid-flight save restoration qualification remain open.

Pit uses Outcast's `WP_InitForcePowers` player defaults, including Heal, Jump,
Speed, Mind Trick, Grip and Saber Throw at rank two, Push, Pull and Lightning
at rank one, and saber offense and defense at rank three. The earlier export
omitted several powers. H resolves to `jkx_force heal`. The rank-two Release
check starts with 50 health and restores 25 points over five seconds at four
Force per point.

First-person saber placement now follows the animated character hand, as in
Outcast. Removed the additional 46-degree cant and seven-unit right/thirteen-unit
up displacement. Release captures compared all three styles with muted OpenJK2
after five seconds of settling, with multiple idle frames and a downward view.
Retail cycles Medium/yellow, Strong/red, then Fast/blue. The settled blade
directions now correspond across the styles. JKX retains its enhanced blade
rendering; the retail first-person arm skin remains an outstanding difference.


Player Force presentation now gives Push and Pull their retail casting clips,
even without a moved receiver. The native body controller retains the gesture
until completion instead of replacing it with a ready stance. Stationary,
standing casts use both channels; movement and crouching keep their leg gait.
Grip selects its hold and release clips. Lightning uses the rank-one gesture
or the higher-rank start/hold/release sequence. Successful actor Mind Trick uses
BOTH_MINDTRICK1; BOTH_MINDTRICK2 belongs to the separate distraction behavior.
Push/Pull weapon lockouts use the retail 650/200 ms durations.

Windowed 1080p quiet Release checks in Pit confirmed Push, Pull, rank-one
Lightning and higher-rank Lightning hold/release, followed by stance recovery.
Captures show the casting arm. Grip and Mind Trick are wired from source but
still need target-based runtime qualification. Rank-two/three Heal deliberately
has no gesture in retail; rank-one meditation remains an animation parity gap.
The staged module is updated; interactive saves and profiles are unchanged.


Target-based Force animation check: the current staged Release module was run
windowed at 1920x1080 with the quiet profile in Pit. A diagnostic stormtrooper
fixture used native AI, 300 health, and explicit grippable/mind-trickable flags.
Rank-two Grip selected BOTH_FORCEGRIP_HOLD, raised the actor from Z -31.75 to
16.25 (48 units), and reduced health to 288. Releasing cleared both ownership
and the player target, selected BOTH_FORCEGRIP_RELEASE, and restored the saber
stance. Rank-two Mind Trick selected BOTH_MINDTRICK1, assigned the caster and
a ten-second confusion deadline, then restored the saber stance. These are
controlled target checks, not ordinary encounter/AI-behavior qualification.
The held actor still displays a standing pose rather than a choking reaction.
The initially apparent early Grip release was asynchronous script reporting;
yielding one frame after each report confirmed ownership remained live while
held. No gameplay changes were required for these checks. The temporary script
override was removed; interactive profiles and saves were not changed.


Tavion combat-parry stall: the interactive Pit Quicksave1 reproduced a live,
visible 95-health enemy left in BOTH_P1_S1_T_ more than eight seconds after its
end, with no movement goal. The JKX melee-parry helper used the authored pose
path with scriptedEndWithIdle false, which intentionally leaves the native
AI state thread parked. Combat parries now request normal tactical resumption.
The duelist READY controller also returns an idle, non-scripted enemy-bearing
state thread to native tactics; it does not interrupt an active script or
reaction. No save layout, navigation, map, or lighting changes were made.

The staged Release module loaded a byte-identical copy of that save in the
existing windowed 1080p quiet profile. It resumed pursuit, Lightning, saber
attacks/recovery and Grip. A follow-up player-attack run continued combat until
Tavion died; it did not explicitly isolate a second Tavion melee parry. Matched
before/after captures confirm the stopped parry versus resumed casting. The
original interactive save is preserved. Changes remain uncommitted.


Naming refactor structural baseline: all 39 mod-owned classes now have separate
headers and implementations in their existing subsystem folders. Dedicated
sources moved in a content-identical commit before extraction. Shared helpers
retain their implementations; declarations now expose required cross-file
dependencies. The Release module built and staged successfully before class or
runtime naming changes. No gameplay or numerical lighting changes are intended.


### Naming and class ownership refactor

All 39 mod-owned classes use the jkx prefix in independent neutral-named
headers/implementations. The SDK SecurityCamera filename remains untouched;
the mod view camera is jkxSecurityViewCamera in SecurityViewCamera.h/.cpp.
The ten dedicated source moves were committed at 100% similarity before
extraction. Git blame with copy detection traces the extracted duelist class
back to JKXSaberDuelist.cpp and its earlier JKXTavion.cpp origin; trivial shared
lines remain subject to Git's heuristic attribution.

The versioned naming inventory records class, source-symbol, runtime and path
mappings. Native event collisions use playBodyAnim, setNamedEnemy,
setNamedLeader, useNamedTarget and removeNamedTarget rather than replacing SDK
events. Entities now use plain names such as luke and tavion. The converter
command is jkxQ3Convert; its classes and namespace retain their original names.
The mod/package, shared namespaces and localization identity remain JKX.

The stable .install tree was refreshed in place: 7,812 files required naming
or reference changes. Atomic replacement preserves old hard-linked cache
inputs. LWO changes are restricted to TAGS/SURF names, preserving geometry and
surface parameters. Checks retained 2,351 numerical geometry/animation/light
identities and all four grid payloads byte-for-byte. A second refresh found
zero changes. No geometry conversion, dmap rebuild or lighting bake was needed.
The existing base-map q3convert namespace is preserved in this naming pass;
its asset leaf names and declarations use the same canonical mappings.

Windowed 1080p quiet Release checks loaded Pit and Kejim Post, verified Force
Push, spawned luke, and exercised Luke/Tavion combat. Tavion parried Kyle twice
and resumed attacks and Force use afterward. A new-format Pit save reloaded.
The opening in-game cinematic rendered Kyle and Jan with captions; ROQs stayed
skipped. Kejim Post loaded the existing 14-area / 42-chunk grid. Surface and
untagged lights remained enabled; sublights remained disabled by default.
No missing material/image or game/script initialization errors were observed.
The game was closed after testing.

Save layout advanced to 0x4a4b5803 with no migration or old-name aliases.
Removed 203 incompatible JKX saves and their associated save previews (463
files); ordinary captures, OpenJK and retail installations were untouched.
Obsolete settings/bindings were removed from 30 interactive CFG files;
unrelated settings remain. Launchers regenerate the canonical control CFGs.
Full campaign parity remains open. Supporting runtime reports and captures
remain local under the existing scratch/profile directories.

The renamed converter command also parsed Kejim Post and reported all 301
retained lights (22 targeted); invoking q3Convert was rejected as unknown.
Fresh clangd diagnostics for SaberDuelist and WeaponSaber reported no errors
or warnings. Native saber/combat fixtures, naming/LWO/hard-link/collision
fixtures, incremental staging tests and repository path checks passed.

The final infix-name pass also removes weapon_jkx_* / def_jkx_* branding
(22 additional staged reference rewrites). Proposed definition names were
checked against 2,248 stock Q4 definitions without a collision. Localization
identifiers and caption/objective language filenames remain unchanged.

The renamed converter command also parsed Kejim Post and reported all 301
retained lights (22 targeted); invoking q3Convert was rejected as unknown.
Fresh clangd diagnostics for SaberDuelist and WeaponSaber reported no errors
or warnings. Native saber/combat fixtures, naming/LWO/hard-link/collision
fixtures, incremental staging tests and repository path checks passed.


### Tavion and Luke retail voices

The converter now reads sndjedi alongside snd/sndcombat/sndextra through the
existing idLexer NPC metadata path. The seven-profile bundle includes Tavion
and Luke: regular pain/death/falling samples plus available Jedi combat cues.
Tavion uses the numbered taunt set. Luke has no numbered Jedi taunts; his
retail unnumbered taunt supplies that cue. Missing optional groups are reported
and omitted, rather than referencing nonexistent sound files. The batch
exported 178 unique native WAV samples across the seven profiles.

Both duelist definitions assign their voice_profile. Shared AI binding resolves
any provided voice definition instead of hardcoding five actor names. Duelist
profiles choose taunt as their combat chatter and use five-to-ten-second actor
and six-second team debounce. Other profiles retain their prior timing and
cover/chase selection. This fixes generic chase barks consuming Tavion's voice
budget before a taunt could play. The native pain/death path is retained;
victory notification and available deflect/jump cues use the shared voice path.
Exact reproduction of every retail Jedi speech decision remains unqualified.

A quiet windowed 1080p Pit fixture ran Luke and Tavion with extended health for
22 seconds, then applied diagnostic damage and lethal hits. Playback events
confirmed Tavion's battle cue and three taunts, Luke's three taunts, and both
death groups. Selected death lengths were 2,586 ms and 731 ms. Decoded pain,
taunt and death WAVs have valid nonzero PCM durations. Visible combat/death
captures were inspected; this is not an external audio loopback recording.

Only changed audio/declarations and the two actor voice bindings were staged
into the existing .install runtime (62 files initially, then one chatter
metadata update). Maps, animation bundles and lighting/grids were not rebuilt.
Full future duelist exports include the same voice binding. Use a fresh Pit
spawn to receive the new actor defaults; no save migration is supplied.


### Shared player and NPC saber presentation

Kyle, Tavion and Luke now use `jkxSaberPresentation` in the weapon subsystem.
The component owns the blade render handles, 20-ms swept ribbon, optical halo,
view-aligned horizontal flare, local omni light and surface-scorch history.
Player input and NPC attack selection remain separate native controllers;
held and thrown blades submit their live poses through the shared visual path.
The existing `saberHaloSize` and `saberStreakSize` controls apply to all three.
The flare still requires an unobstructed blade tip aimed toward the camera.

The missing NPC effects came from incomplete reuse: NPCs submitted the common
blade geometry, but the extra presentation and scorch code lived only in the
player weapon. The shared owner frees its render definitions on deactivation,
death, removal and destruction. Dynamic models remain per-instance and are
freed with that owner. These are transient visuals; no save fields or migration
were added. Native scorch projection retains the player widths, surface
exclusions and heated-to-cooled crossfade, and now runs for NPCs and throws.

Light settings remain 400 units at full extension, RGB `tint * 0.65`, the same
hum modulation, and no shadows. Kyle already submitted that light in Pit;
normal-map-view contrast was weak compared with the bright map lighting.
An isolated-light capture with the grid disabled confirmed illumination on the
nearby floor as well as the central hole. The hole walls face the source more
directly than distant horizontal floor receivers. No map materials, ambient,
grid, range or brightness were changed to amplify the comparison.

The quiet background 1920x1080 Pit check used fresh actors and the same profile,
cache and staged runtime. Native light inventories reported three saber lights,
zero with weapon FX disabled, three after restoration, one after both NPC deaths,
and zero after Kyle completed retraction. Both NPCs produced halo, trail and
camera-aligned flare submissions. Natural duel contacts produced shared scorch
segments for Tavion (about 15 units) and Luke (about 7-10 units); inspected
captures show colored receiver illumination and the blade effects. Camera and
actor positions remain in ignored test inputs, not game code. Release builds,
fresh shared-component clangd diagnostics and whitespace checks passed.


### Shared JK2 arsenal firing and effects

`jkxWeaponFire` now supplies the implemented JK2 arsenal's primary/alternate
cadence, ammunition costs, spread, projectile counts and charge quantization.
It reuses the internal `jkx::weapon_t` identities (formerly `jk2::weapon_t`)
and canonical definition-name mapping. Both native controllers use its Flechette scatter/bounces, Repeater
lob kick, Thermal throw scaling, charged Disruptor penetration and rocket
lock-resolution helper. Baton strikes share the same range/damage trace.
Trip mines and DetPacks continue using the same native deployed-charge class;
remote detonation remains available independently of remaining ammunition.

`jkxWeaponPresentation` owns charging sprites/lights, muzzle lights, effects
and fire cues for player and NPC shots. The three charging-light profiles retain
their previous dimensions/colors, with no charging light for Disruptor or
Thermal. Muzzle lights retain the SDK's no-shadow policy. Weapon shader shot
parameters use the same helper on held models. First-person view restrictions
and model placement remain adapters around those common effects.

NPC fire events now resolve the equipped canonical weapon and its primary or
alternate attack definition. Existing explicit NPC E-11/pistol damage and speed
tuning stays in `def_npcprojectile`/`def_npcaltprojectile` overrides. Those
variants inherit the player projectile definitions, so their body, light,
impact effects and wall marks cannot drift into Q4 defaults. Actor accuracy,
burst decisions, target selection and inventory policy remain controller-owned;
this does not qualify all campaign NPC tactics or remove deliberate tuning.
Scripted charge requests use bounded native events, cancel on weapon change,
hiding or death, and retain target spawn identity until release.

Humanoid animation fire callbacks now request `weapon`, resolved through the
actor's equipped weapon, rather than hardcoding E-11 or Bryar. Existing authored
attachments are retained. Other supported held models reuse the actor's hand
mount, their canonical world model and muzzle joint; models without that joint
use the same native front-bound fallback already used by player charge effects.
A separate test confirmed automatic animation callbacks keep a Repeater equipped
and fire its projectiles without reverting to E-11. Per-model hand/animation
fidelity across the rest of the campaign remains unqualified.

The full quiet background 1920x1080 Pit fixture exercised 48 actor/mode cases:
12 implemented non-saber weapons, primary and alternate, through player and NPC
entry points. Each produced its expected common fire cue. NPC Bryar, Bowcaster
and DEMP2 submitted visible charging presentation; captures were inspected.
A targeted interrupted-charge check switched an NPC to E-11 before release:
no late Bryar projectile or lingering charge light remained. This is a diagnostic
firing/presentation check, not a damage-balance, navigation or campaign-route
qualification. Native sound requests were checked, without external loopback.

The sweep also caught the give-command's obsolete prefix-length check. Grants
now recognize canonical JK2 identities, so Q4 weapon names cannot prevent the
intended arsenal from being installed. The reusable fixture is
`tools/tests/shared_weapon_runtime.py --q4 <retail Quake 4 directory>`.
It preserves interactive saves, uses the existing profile/cache and rejects
wrong weapon cues or an E-11 fallback during the automatic Repeater check.

Only matching binaries and seven changed actor/weapon definition files were
published into the existing `.install` tree. Models, textures, maps and light
grids were reused. Converter output templates contain the same inheritance
and generic callback changes. Release compilation, fresh clangd checks and
whitespace checks passed; changes remain uncommitted for review.

## Fresh stable Kejim refresh, 18 November 2026

`Start-Kejim.cmd` and its windowed variant now validate the freshly generated
campaign at `jk2/kejim_post` and `jk2/kejim_base`. The converter resolves the
Base destination through the selected namespace. Fresh ICARUS RUN calls and
the coolant shutdown wrapper use their generated function names. Generated
sound declarations remain at the native top-level discovery location, with
title-qualified filenames.

The refresh uses `.tmp/jkx/converter-scratch`, the shared image cache, and
read-only lookups of existing staged actor/weapon assets. Both new map scripts
initialized before either bake began. Native `shadowOpt 1` compilation and
the existing surface-volume ray trims were retained; no lighting parameters,
geometry rules or visibility settings were changed. There are 14 areas per
map. At `size64 samples64 blends1 bounce1 limit585 grid (64 64 128)`, Base has
5,968 probes (2,841 valid), and Post has 4,729 probes (2,335 valid).

The existing `.install` tree received changed files only. Old Base map paths,
extra navigation hulls and superseded Kejim sound files were removed without
backup copies. Interactive saves and captures were preserved. Both canonical
maps initialized in the reusable quiet, hidden windowed 1920×1080 profile and
loaded their new packed grids. Spawn captures were inspected and the runtime
closed. Base's spawn capture still contains conspicuous transparent geometry;
startup checks do not qualify that visual defect or the campaign route.
Local evidence is `kejim-refresh.log`, `kejim-stage-verification.log` and the
`refresh-kejim_*.png` captures in the existing test profile. Launcher and asset
cache tests pass (six checks), as do the Release client build and whitespace
check. The matching fresh campaign is staged in `.install`.

## Saber flesh-contact smoke, 18 November 2026

Retail `code/game/wp_saber.cpp` selects `blood_sparks` for organic character
hits and `saber_cut` for mechanical targets. Installed `effects/blood_sparks.efx`
invokes `blaster/flesh_impact`, whose smoke component emits 4-5 particles for
800-1200 ms, grows from 2-6 to 6-10 units and drifts outward/upward.

The shared native saber contact helper now adds that smoke component to hits
on players and organic actors. Existing converted humanoid ragdoll identity
supplies the default when no explicit `bleed` key exists; explicit overrides
remain honored. Parry/deflection callers suppress flesh smoke. Ordinary NPC
melee strikes now invoke the same contact helper as player and thrown sabers.
The original spark budgets and damage rules remain unchanged.

`effects/saber_flesh_smoke` uses Q4's existing blacksmokepuff image with its
native inverse-color filter blend. RGB fades to black so the filtered smoke
dissolves without an opaque sprite square. This is a native approximation,
not a new renderer or an exact retail particle conversion.

Release module/package compilation and incremental staging passed.
`tools/tests/saber_contact_runtime.py` exercised actual Pit saber contacts in
both directions: the stationary stormtrooper lost 63 health, and Tavion's
confirmed melee hits reduced Kyle to 17 health. Inspected quiet background
1920x1080 captures show sparks and smoke without the initial rejected blend
artifact. No map conversion or grid bake was needed. The original interactive
saves were untouched and the runtime was closed. Local current evidence is
`.tmp/jkx/saber-smoke-verification.log` and the `saber-smoke-*.png` captures in
the existing `charge-light` test profile. The matching module and package
are staged in `.install`.


## Rifle-ready locomotion regression (#91, 2026-11-19)

Retail `bg_panimate.cpp` drives the Motion bone with lower_lumbar's torso clip.
`CG_G2ClientSpineAngles` in `cg_players.cpp` samples that live bone whenever
torso and leg clips differ, not only while firing. JKX left Motion on the leg
channel and compensated only the isolated firing clip. Consequently the ready
torso inherited the running pelvis lean/twist without the proper reference.

All six converter humanoid-channel emission sites now assign Motion to the
torso and exclude it from the legs, retaining face-channel ownership. The NPC
spine controller samples the live blended Motion joint in ready and firing
states. Existing correction limits, target visibility checks, script/cinematic
gates and death cleanup are unchanged. Eleven existing generated model
declaration files were refreshed with precisely those channel substitutions;
no animation payload, model mesh, map, grid or save was regenerated. Local
before/after hashes are in `light-sweep/humanoid-channel-refresh.json`.

Background quiet windowed 1080p Kejim Post check uses a stormtrooper with native
rush tactics, a real player enemy and the unchanged authored rifle-ready clip.
It moved from X=1400 to about X=1531 toward the player, with move status 1 and
`TORSO_WEAPONREADY3` active. Captures at two points show the corrected upper body
and helmet facing the player. A removable test-only point light makes the final
pose visible; delivered map lighting is unchanged. An earlier stationary setup
with no movement tactic was not treated as a running qualification. Final
evidence is `npc-running-final.log` and `npc-running-final[-2].png` in the reused
light-sweep test profile. Other refreshed humanoid declarations load, but their
individual run/cinematic behaviors were not separately qualified in this check.

Release module and client builds pass; native RBSP fixtures pass. Fresh clangd
checks have no errors (AI.cpp retains existing unrelated warnings). Runtime is
closed and the changes remain uncommitted and unstaged.

## Held saber move controller and Pit playback

The input paths are the human player's `usercmd` and the Jedi NPC's combat decisions. The controlled model supplies its animator and hilt attachment. Raven's Outcast SP `bg_panimate.cpp` supplies the move rows and quadrant transitions. `bg_pmove.cpp` supplies the weapon decision-order reference. The table check compares every field, including animation, blend, blocking and successors, against the local OpenJK2 checkout.

| Staged check | Result |
| --- | --- |
| Retail data and converted bindings | 118 complete rows and 64 transitions match. All 420 distinct style-resolved clips exist on each of eight supported presentation libraries. |
| Player input | All seven medium-style directional cuts advanced through multiple rendered torso frames. Separate authored-start runs exercised player styles 1, 2 and 3. |
| Same move on different actors | Five medium cuts occurred on all three wielders (player, Luke and Tavion) in the final run, and seven in the preceding run in the normalized-style fixture. Each had the same duration on all three wielders and moving world-space blade tips. The diagonal `BOTH_A2_TL_BR` ran for 360 ms on each. Ordinary bouts kept each NPC's authored styles. |
| Mid-cut save | A player overhead cut saved at frame 4 resumed at frame 5. Move ID, both channel frames, start/end times (12864/13064 ms) and both blade endpoints matched the uninterrupted timeline at the first resumed tick. |
| NPC restore and scripted hold | Luke and Tavion each resumed a recoil with the same torso, legs and blade endpoints on the first tick as in uninterrupted playback. Luke yielded to a scripted stand for the sampled 400 ms. |
| Genuine and missed contact | The native sweep fixture accepts a crossing or in-tolerance pass and rejects a near miss. Pit actor hits reduced health in both player/NPC directions. Actual blade parries, recoil, broken guard and Tavion's flip slash occurred in the NPC traces. |
| Bridge | 34 ordinary cuts reached their end before the next request, 14 were replaced early following a clash. 680 committed torso samples matched the requested cut and 71 full-body spin samples matched on both channels. |
| Walkway | 44 ordinary cuts reached their end before the next request, 12 were replaced early following a clash. 679 committed torso samples matched the requested cut and 50 full-body spin samples matched on both channels. |

An additional E-11 fixture fired a real bolt at the standing player. The projectile logged a deflection and the player animator sampled the expected upper reflection clip. Luke's authored hold also takes ownership from aerial saber specials.

The instrumented OpenJK2 module sampled both Ghoul2 channels, fractional frames, clip ranges, playback rate, requested move blend and physical blade endpoints. The bridge trace contains 132 Luke and 177 Tavion AI ticks. On the walkway it contains 754 and 796 respectively. Selected same-clip comparisons are below. Frames are one-based within the clip. Blade turn is the angle between the two observed hilt-to-tip directions. It includes body motion and timing differences between the independently simulated fights.

| Pit placement, actor and move | Frames | OpenJK2 elapsed / turn | JKX elapsed / turn |
| --- | --- | --- | --- |
| Bridge, Luke, `BOTH_A1_TR_BL` | 1�5 | 150 ms / 139�, 200 ms / 154� | 208 ms / 158� |
| Bridge, Tavion, `BOTH_A5_T__B_` | 2�9 | 250 ms / 133�140� | 224 ms / 136� |
| Walkway, Luke, `BOTH_A3__L__R` | 2�12 | 350 ms / 161� | 320 ms / 162� |
| Walkway, Tavion, `BOTH_A5_BR_TL` | 2�11 | 300 ms / 117� | 288 ms / 93�114� |
| Authored start, player, `BOTH_A2__L__R` | 1�15 | 250 ms / 157� | 288 ms / 126� |
| Authored start, Tavion, `BOTH_A5_T__B_` | 1�10 | 250 ms / 134� | 304 ms / 136� |

The medium-style authored-start run used nine movement and attack intervals. Tavion acquired the player in OpenJK2 and made a right cartwheel. The player's observed left-to-right cut still differs in timing and blade turn. Sampling cadence, facing, locomotion and blend history differ between the runs. These measurements establish a remaining discrepancy without attributing it to one cause.

Both staged JKX and muted OpenJK2 fights ended in Luke's death. Reference death timestamps were 21800 and 86650 ms. Each row above counts only the observed bout. A clash associates a logged event with the subsequent replacement. Counts exclude an unfinished attack at death.

Reproduce with `tools/tests/saber_move_data.py`, `tools/tests/saber_move_restore.py --q4 <retail-Q4>`, the native saber sweep fixture, and `tools/tests/pit_saber_exchange.py --battle bridge` or `--battle walkway` with the installed paths. The latter reports each ordinary cut replaced before its expected end and fails on an unexplained replacement or a wrong sampled torso. The native trace includes game time, actual torso and leg frames and blade endpoints. The sibling OpenJK2 trace records AI decisions and physical pose samples. Pass the instrumented module to collect and compare them. Per-frame cross-engine blend weights and actor-local blade trajectories, all special and guard successors under identical inputs, and restoring after a damaging hit on the same victim remain unqualified. Paired locks and per-victim contact-depth damage are separate parity work.

<details>
<summary>Early replacements in both native bouts (game milliseconds)</summary>

Bridge

```text
tavion BOTH_A5_T__B_ -> BOTH_B5_T____: expected end 2974, replaced 2864, event JKX_SABER_PARRY
tavion BOTH_A5_BR_TL -> BOTH_B5_BR___: expected end 7903, replaced 7760, event JKX_SABER_PARRY
tavion BOTH_A5_BR_TL -> BOTH_B5_BR___: expected end 9903, replaced 9600, event JKX_SABER_PARRY
tavion BOTH_A5_BL_TR -> BOTH_B5_BL___: expected end 12347, replaced 12176, event JKX_SABER_PARRY
luke BOTH_A2__R__L -> BOTH_B2__R___: expected end 12780, replaced 12592, event JKX_SABER_PARRY
tavion BOTH_A5_BR_TL -> BOTH_B5_BR___: expected end 15215, replaced 14976, event JKX_SABER_PARRY
luke BOTH_A1_T__B_ -> BOTH_B1_T____: expected end 15530, replaced 15392, event JKX_SABER_PARRY
tavion BOTH_A5_T__B_ -> BOTH_B5_T____: expected end 15790, replaced 15648, event JKX_SABER_PARRY
luke BOTH_A2_TR_BL -> BOTH_B2_TR___: expected end 16296, replaced 16080, event JKX_SABER_PARRY
tavion BOTH_A5__R__L -> BOTH_B5__R___: expected end 16632, replaced 16544, event JKX_SABER_PARRY
luke BOTH_A1_TL_BR -> BOTH_B1_TL___: expected end 18199, replaced 18112, event JKX_SABER_PARRY
tavion BOTH_A5_T__B_ -> BOTH_B5_T____: expected end 18510, replaced 18368, event JKX_SABER_PARRY
tavion BOTH_A5_TR_BL -> BOTH_B5_TR___: expected end 20842, replaced 20736, event JKX_SABER_PARRY
luke BOTH_A1_T__B_ -> BOTH_B1_T____: expected end 21802, replaced 21648, event JKX_SABER_PARRY
```

Walkway

```text
luke BOTH_A2__R__L -> BOTH_B2__R___: expected end 716, replaced 464, event JKX_SABER_PARRY
tavion BOTH_A5_BL_TR -> BOTH_B5_BL___: expected end 3307, replaced 3088, event JKX_SABER_PARRY
luke BOTH_A1_TR_BL -> BOTH_B1_TR___: expected end 3706, replaced 3600, event JKX_SABER_PARRY
luke BOTH_A2__L__R -> BOTH_B2__L___: expected end 4800, replaced 4560, event JKX_SABER_PARRY
tavion BOTH_A5_BL_TR -> BOTH_B5_BL___: expected end 5851, replaced 5648, event JKX_SABER_PARRY
tavion BOTH_A5__L__R -> BOTH_B5__L___: expected end 6312, replaced 6208, event JKX_SABER_PARRY
luke BOTH_A1_TL_BR -> BOTH_B1_TL___: expected end 12759, replaced 12656, event JKX_SABER_PARRY
tavion BOTH_A5__R__L -> BOTH_B5__R___: expected end 13208, replaced 13056, event JKX_SABER_PARRY
luke BOTH_A1_TL_BR -> BOTH_B1_TL___: expected end 13639, replaced 13568, event JKX_SABER_PARRY
tavion BOTH_A5__L__R -> BOTH_B5__L___: expected end 16440, replaced 16368, event JKX_SABER_PARRY
tavion BOTH_A5_BL_TR -> BOTH_B5_BL___: expected end 23979, replaced 23776, event JKX_SABER_PARRY
luke BOTH_A1_BR_TL -> BOTH_B1_BR___: expected end 25351, replaced 25264, event JKX_SABER_PARRY
```

</details>

## Shared held-saber execution

Tested the Release JKX module in the staged Pit map using an isolated 1920×1080
profile and text traces. The source reference was Outcast SP
`PM_SetSaberMove`, `PM_WeaponLightsaber`, `PM_SaberKataDone` and the quadrant
table. The table audit checked 118 moves and 64 transitions. All 420 distinct
style-resolved clips were available on each of eight staged actor libraries.

| Medium Luke–Tavion placement | Cuts reaching end before next move | Early cuts with confirmed contact | Unexplained early cuts | Windups/transitions reaching a cut on the first eligible tick | Synchronized spin samples | Final damaging hit, game ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Bridge | 17 | 12 | 0 | 21 | 75 | 11264 |
| Walkway | 49 | 13 | 0 | 47 | 375 | 20704 |

Both fights ended with Tavion killing Luke. The cut counts cover ordinary
cuts followed by another move before the first death. Each early replacement
had an actor-specific controller event, expected end time and replacement
time. One bridge cut had an expected end of 4615 ms and changed to a bounce
at 4528 ms on blade contact. On the walkway a broken guard was also observed.
Predicted guards use the Jedi defense decision interval. A physical contact
can request a parry between those decisions.

The authored-start player exchanges exercised fast, medium and strong styles.
Moving cuts bound the torso while locomotion retained the legs. Native sweep
tests distinguish blade interception from a near miss. These results qualify
JKX execution against the source rules and sampled in-game poses. Paired
locks, retail contact-depth damage accumulation and frame-for-frame trajectory
agreement with Ghoul2 remain open.

The expanded restore fixture waits for a real NPC bounce before saving. A
fixed 470 ms delay had sometimes saved an ordinary cut instead. The JKX save
payload stores the observed opponent and previous blade endpoints used to
calculate incoming blade velocity. During development one moving recoil
showed a 0.02-unit difference at the blade tip after reload. The check still
compares the timestamp, clip, frame, both channels and both world endpoints
at the precision emitted by the trace.

All seven named medium cuts advanced through frames on the player, Luke
and Tavion. The same clip had the same blend, playback rate and duration
across all three. The player resumed the overhead cut from frame 4 at frame 5.
Both NPCs resumed their original recoil with matching first-tick world blade
endpoints. The scripted hold relinquished Luke's saber channel, and an E-11
bolt triggered the player's reflection move.

Reproduce with `tools/tests/saber_move_data.py`,
`tools/tests/saber_move_restore.py --q4 <retail-q4>` and
`tools/tests/pit_saber_exchange.py --native-only --battle bridge --q4 <retail-q4>`.
Repeat the last command with `walkway`, or replace `--battle bridge` with
`--from-spawn --style 2` to drive the player. Ordinary runs produce text only.

### Held-saber contact geometry in Pit

The staged diagnostic `tools/tests/saber_body_intervals.py` samples 1,944 rays per actor on three axes. Tavion had 660 single intervals, 138 rays with separated intervals, 38 open-skin rays and 1,108 misses. The player had 710 single, 200 separated, 76 open and 958 misses. Shortening each closed interval to its middle half produced 934 Tavion and 1,130 player segments with the expected depth (0.01-unit tolerance) and a valid joint. The native sweep fixture also covers a tangent, start inside, two disjoint slabs with distinct joints and bounded output. An open skin contributes to the segment endpoint only when the segment itself crosses it, following Outcast's entry-only or exit-only damage rule.

An initial held-contact run through the staged Pit map ended in Tavion's death at game time 8,736 ms on the bridge and 10,992 ms on the walkway. The bridge trace classified 16 completed cuts and one early replacement. The walkway classified 30 and ten respectively. Every early replacement had a blade-contact event. The authored-start medium-style run recorded a Tavion hit on the player. These are single-run observations. The damage-pass history changes the JKX save layout to 0x4a4b5808.

The simultaneous-guard pass evaluates the frozen fighter poses in both traversal orders with battle diagnostics enabled. A differing defender move, break, or accepted interception fails the run. On the Pit walkway the staged build reached Tavion's death with 95 completed cuts, eight early replacements attributed to blade contact, 1,547 matching torso samples and 425 matching spin samples. This reverses contact decisions on identical inputs, without changing the AI random stream. The native fixture checks fractions before, on and beyond an intercepted blade, including carry-through after a broken guard.

### Paired held-saber contacts and restoration

The staged Pit bridge fight ended with Tavion's death at 4,512 ms. Five ordinary cuts completed and zero were replaced early. The walkway fight ended with Luke's death at 36,800 ms. It recorded 125 completed cuts, six explained early replacements, 2,038 matching torso samples and 525 matching spin samples. These are individual encounters. The controller trace also recorded a mutual strike in a controlled fight at 8,368 ms. Tavion dealt 42 damage to Luke and Luke dealt 25 to Tavion on the same tick.

The paired-lock fixture uses the real Pit actors, checks both clips before aligning the fighters, and initiates a known overhead lock through the diagnostic command. Both channels held frame 22. At 1,776 ms the uninterrupted and restored runs agreed on the partners, frame, deadline and both health values. Both released at 4,816 ms with the same victory. A second save followed a hit at 11,952 ms. At 12,016 ms both timelines applied exactly 77 damage, leaving Tavion with 161 health at contact fraction 0.1664. Removing the partner released the survivor to fight a new opponent. Separate reloads verified the scripted standing pose and the surviving actor's return to attack after the partner died.

A controlled ray reached two separately posed actors at fractions 0.1471 and 0.7998. Collected damage before caps was 56 and 43. The idle contact found both with zero base damage. Raising the segment above them found neither. The geometric fixture also checks tangency, entry from inside and disjoint spans. The lock and prior sweep state are part of JKX save layout 0x4a4b5809. Start a new JKX save.

Reproduce with the native saber sweep fixture, then run `tools/tests/saber_lock_restore.py --q4 <retail-q4>` against the staged build. The contact query resolves hit locations from joints on the converted model. Exact correspondence with every retail Ghoul2 surface and continuous interception between two fast-moving blades remain open. The reverse-order diagnostic compares guard decisions on frozen inputs. It does not reverse the entire AI scheduler.

The authored-start medium-style player route completed nine input intervals. Tavion hit the player for 23 damage at 10,368 ms. Two easy civilian-ranked Reborn supplied the timeout control: neither pressed attack and both held frame 22 for 9,504 ms. With offense level one the contest ended in stalemate. With level three it ended in a draw. Reproduce with `tools/tests/saber_lock_timeout.py --q4 <retail-q4>`. The player's button-edge contribution to a lock was reviewed in source. The lock contest and reload fixtures used NPC participants.

### Jedi tactics around another pair's saber lock

Outcast's `Jedi_CombatDistance` requests retreat when a third Jedi is within 64 units of predicted saber reach of a locked enemy. `Jedi_AttackDecide` withholds a new saber attack throughout that lock. JKX now reads the opponent's shared lock state for movement and attack selection, including the decision to chain another cut.

The staged Pit timeout fixture adds a third Reborn after lock entry. The observer acquired the opposing participant, moved away from the pair and started no cut during their 9,504 ms contest. The fixture checks the target, retreat request and attack trace separately.

### Jedi combat decision order

The native combat-policy fixture checks movement requests on the two sides of the 64-unit lock and 256-unit approach boundaries, low aggression, airborne targets, and a held parry. Pursuit now tests the predicted path before choosing distance or defensive tactics. The native jump executor still checks hull clearance and a supported landing.

The defense pass uses the authored NPC rank for dodge eligibility, parry recalculation and parry holds. The combat-policy fixture separates crewman and fencer eligibility from civilian and ensign. Predicted defenses use separate recalculation and hold deadlines. DUEL_REQUEST and DUEL_REJECT distinguish a requested clip from its existing playback trace.
The attack fixture checks the priority of a third-party lock, a recently won lock, a counter after a parry or knockaway, and an ordinary cut. It also checks deliberate holds outside reach, during a parry and under a firing restriction. The guard fixture exercises the high, middle and low contact bands, including a horizontal incoming blade at eye height. The shared move controller accepts the parry-counter event only while a parry or knockaway owns the move. Blade interception and damage still come from the contact resolver.

The first bridge investigation found fighters at different elevations with no damaging exchange. A chase now tries forward movement on a short jump and retries a failed route using a hull-tested arc. As in Outcast's Jedi_Jump, changing launch speed changes the arc. JKX requires support at the destination. The opt-in jump trace identifies a pursuit or evasion request and reports clearance separately from saber animation playback.

The archived muted OpenJK2 medium fights ended at map times 33.35, 33.10 and 40.05 seconds on the bridge and 49.85, 50.15 and 47.15 seconds on the walkway. These independent fights establish that the placements are traversable in retail. Their opponents and random draws have diverged by the time the duels finish.

Staged Release qualification, medium difficulty, Pit. Times below are the map timestamps of the lethal contact in seconds. Jump columns count accepted pursuit and evasion requests respectively. The height range is Luke's sampled origin Z minus Tavion's, rounded to world units.

| Placement and trial | Winner | Lethal contact | Height range | Pursuit / evasion jumps | Clip starts | Early cuts |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Bridge 1 | Tavion | 51.71 | -104 to +14 | 7 / 3 | 324 | 2 |
| Bridge 2 | Luke | 53.65 | -80 to +18 | 7 / 2 | 362 | 8 |
| Bridge 3 | Tavion | 126.27 | -131 to +3 | 9 / 2 | 864 | 4 |
| Walkway 1 | Tavion | 19.86 | -35 to +44 | 2 / 4 | 141 | 4 |
| Walkway 2 | Luke | 19.47 | -13 to +32 | 0 / 0 | 128 | 0 |
| Walkway 3 | Tavion | 10.58 | 0 to +36 | 1 / 1 | 84 | 1 |

All 1,903 requested clips started. Of the ordinary cuts with an observed successor, 804 finished and 19 ended early on a logged event. No fight reached the timeout. The short walkway bouts did not recreate an 80-unit drop with Tavion below Luke. The controlled Desann and Reborn encounters accounted for 58 and 49 clip starts. The authored-start player input sequence completed nine intervals without a recorded duelist damaging hit.

Decision parity remains partial. The fixtures check isolated retail thresholds and priorities. They do not replay a full retail decision tick with identical random draws, world queries and timers. The aerial, duck, wall-maneuver and Force paths still use native execution, and the clip audit starts when a request reaches animation selection. The traces do not account for every earlier choice to do nothing. The difference between the retail and JKX fight durations remains open.

Outcast's Jedi_AttackDecide calls WeaponThink at predicted reach below 64. ShootThink explicitly issues attack without testing visibility. JKX removed its extra 30-degree cone and second visibility check at this decision. The existing pursuit, physical obstruction and body contact checks still apply. A commander-ranked Jedi trainer now uses rank when pressing a lock win; only a Reborn fencer uses the five-in-31 threshold. The native fixture covers these actor exceptions. Ordinary cuts keep the existing saber style until a style decision changes it. The medium Pit bridge trial reached Tavion's defeat, with all 311 requested clips accounted for.

NPC_Think runs saber tactics every 100 ms on medium and every 50 ms on hard for ranks above lieutenant junior grade. NPC_ExecuteBState normally clears attack in the second 50 ms command. JKX now schedules tactical decisions on their own clock while the blade and shared controller continue updating each simulation frame. The medium bridge trial logged 368 cut, 11 counter and 63 hold decisions; the walkway logged 304, 9 and 29 respectively. Both finished through death. Every requested clip started. Validate the behavior deadlines in the trace because a 100 ms interval spans alternating counts of 16 ms physics frames.

Held-saber damage, parries, blocked attacks and bolt deflections now feed pending Jedi combat flags. The combat decision consumes those flags in the order used by Jedi_CombatTimersUpdate. A pending enemy hit survives a busy weapon. On the staged walkway Luke consumed the blocked flag (32) at 3360 ms while retaining his hit flag (1); he consumed the hit at 5152 ms. Both the bridge and walkway third-placement fights reached death. All 193 requested clips started, and both early ordinary-cut replacements had recorded causes. Exact random-draw equivalence, gloat speech and other combat-idle branches remain open.

Jedi_CombatIdle now has a matching roll-sequence fixture at the 64- and 200-unit reach boundaries. It checks friendly and hostile lower-saber choices, an active parry and a saber in flight. The retail humanoid animation table and the staged duelist library both resolve BOTH_GESTURE1 at frames 7330 through 7459. The staged medium walkway trial logged Tavion lowering her saber at 205.6 units, reigniting at 62.0 and resuming combat. Its 236 clip requests all started. The lowered-saber gesture branch was exercised in the decision fixture; actual gesture playback was not observed in that fight. Spoken taunts still use the SDK voice cooldowns.

**Incoming attacks and failed strafes.** Jedi evasion reads the outbound saber trajectory and active lightning for either opponent type. Returning sabers do not request outbound-throw evasion. The failed-strafe fixture checks the retail hold, block, push and jump alternatives with controlled draws. In medium Pit trial 1 both placements reached Luke's defeat. The bridge started all 130 requested clips and the walkway all 216. The bridge accepted one evasive jump and the walkway rejected one on entity obstruction. All early cut replacements had a logged cause. Hard Desann and Reborn diagnostic exchanges completed 12 input intervals each with 56 and 23 clip starts respectively. These runs establish execution for the observed requests. They do not establish the frequency of each retail defense or exercise every thrown-saber branch.

**Held-blade parry timing.** Ordinary guards now honor both deadlines from retail Jedi_SaberBlockGo and Jedi_SaberBlock and preserve an existing parry hold. A fixed-draw native test covers Tavion on all three difficulties, hard non-Tavion defense, the high-rank fast parry and civilian timing. On the staged build a hard Reborn parried at 1456 ms with defense locked until 1593 ms and guard reconsideration due at 1507 ms. The opponent started all 66 requested clips across the two actors. The authored-start player exchange completed nine input intervals. Dodge and duck timing remain separate qualification work.

The preceding evasion revision (ad53e09c0) completed three medium bridge fights and three medium walkway fights. All six ended in death. The trace accounted for all 1,571 AI clip requests and all 14 early cut replacements. These six repetitions qualify that revision's re-engagement at the tested placements.

**Grounded saber duck and duck-parry.** Outcast's Jedi_SaberBlockGo selects a 500–1500 ms duck for the middle height band, with separate high-side and overhead probabilities. PM_Footsteps chooses BOTH_CROUCH1 while stationary and directional crouch walks while moving. The native policy fixture checks the thresholds, draw order, duration endpoints and ordinary duck-parry cooldown. The projected held-blade miss test now uses displacement toward the actor in units per sample and releases the parry hold on a miss, as in Jedi_SaberBlock.

In the staged medium Pit walkway fight Luke requested an 817 ms duck at 1488 ms with hull height 40. At 1504 ms his legs played BOTH_CROUCH1WALK beneath BOTH_P1_S1_T_. At 2304 ms the stationary legs held BOTH_CROUCH1 and by 2336 ms both channels played his next cut. Tavion also ducked in this encounter. All 113 requested clips started and the fight reached Luke's defeat. These traces qualify the grounded, available-blade path. Busy-blade and airborne defenses remain open.

**Defending during a cut and jumping over a low blade.** Jedi_SaberBlockGo evaluates the approaching blade while a cut is playing. A busy saber (over 300 ms remaining in an applicable move, without quick reactions) can request a body evasion independently of raising a guard. The native movement path now checks the low-blade jump trajectory and landing, distinguishes the 225 normal jump from the 320 charged request, and can tuck the legs in the air. Predicted guard requests remain subject to controller arbitration. Fixed draws check the crewman and senior-rank charge branches and the busy threshold. The staged medium bridge fight exercised 14 accepted and three rejected evasive jumps, with 111 ordinary cuts reaching their end and one replaced by confirmed blade contact. Both initial bridge and walkway trials reached death. After restoring the chase cooldown to the separate tactical jump paths, a final staged walkway repeat also reached death, with two accepted evasive jumps and one rejected on entity obstruction. Wall-based acrobatics and retail playback on eligible predicted blocks still require separate qualification.

**Reactive Force Speed.** The retail end-of-decision rank/difficulty check now runs separately from choosing a ranged attack. Tavion can respond on easy, Desann can respond above easy, and other duelists compare rank with the retail random threshold. The target must be the human player using Speed. The deterministic fixture checks the rank roll, the difficulty draws and deliberate inaction. In an authored-start medium Pit exchange, player input impulse 56 activated Speed and Tavion responded with rank-three Speed against player1. All nine input intervals completed. The NPC-versus-NPC case cannot trigger this player-specific power response. Other ranged Force choices and their cooldowns remain under audit.

### Active duel ranged Force choices

Outcast's Jedi_CombatDistance gates the ordinary ranged Force opportunity on predicted reach above 50 and at most 256 units, with a distinct do-not-fire distance gate. The decision fixture checks range edges, eligible ranks, enemy saber throw, and random draw order. JKX now evaluates the opportunity on the normal decision tick before choosing advance. The native policy fixture and Release JKX module built and passed their applicable checks.

Staged medium bridge, walkway, flank and wider-start Luke–Tavion exchanges completed through death. The wider start yielded 75 uninterrupted completed ordinary cuts, 0 unclassified replacements, and 308 clip requests with recorded outcomes. These exchanges did not establish live execution of the rare ranged power branches. Power execution and timed recovery remain open.

### Jumping during a committed saber cut

Outcast PM_CheckJump permits an acrobat or senior Jedi in medium or Tavion style to convert an ordinary jump during the first 500 ms of a cut or transition into a flip stab or slash. Both this path and PM_AttackForEnemyPos require a live opponent in front (horizontal facing dot above 0.3), within 100 units in three dimensions, outside the grounded knockdown or early get-up pose. The NPC move request now goes through the same jump-attack event as the player's. The native policy fixture checks rank, style, levitation, distance and facing boundaries. Native clearance checks precede the launch.

On the staged Release runtime all three medium bridge and three medium walkway fights finished through death. Of the 262 ordinary cuts followed by another action, 248 finished and 14 had a logged early replacement. Five replacements were jumps, nine were blade contacts. In bridge trial 1 Tavion began a flip stab at 2416 ms (cut due at 2479) and a flip slash at 10336 ms (cut due at 10408). The verifier checked the outgoing move and jump window and found matching leg/torso frames in all 1,776 sampled flip-attack poses. These runs establish selection and playback for the observed flips. Wall evasions and strong-style jump attacks still require their own comparison.

### Low-blade butterfly and defensive recovery

Outcast's Jedi_SaberBlockGo considers Tavion's butterfly on an ordinary jump before Jedi_CheckFlipEvasions rolls the lateral acrobatics. The butterfly sets vertical velocity to 225 and keeps horizontal velocity. JKX previously gave the lateral roll first choice and tested an unrelated landing 48 units to the side. The port uses the retail directional draw, excludes occupied attack/roll/knockdown poses, and preserves the subsequent evasion classification when scheduling the defense, rethink and hold timers. Dives and cartwheels use their animation duration where Jedi_ReCalcParryTime calls for it.

The Release JKX build and native policy fixture passed. Four staged medium Luke–Tavion fights (bridge trials 1 and 2, walkway trial 2, flank trial 1) reached death with 260 ordinary cuts finishing and all 13 early replacements accounted for. In bridge trial 1 Tavion performed three left and two right butterflies. All 767 observed pose samples matched the selected clip and frame on torso and legs. Substituting an idle leg pose for one sampled tick makes the playback check fail. The other three fights contained no butterfly. These observations establish the executed move and its playback; frequency parity, lateral evasion during a committed cut, and wall maneuvers remain open.

### Legs-only lateral evasion during a cut

In OpenJK2 walkway trial 1 at 10200 ms, Tavion's legs played BOTH_ARIAL_LEFT while the torso played BOTH_A5__L__R; trial 3 at 11500 ms showed the right aerial with the same cut. In Jedi_CheckFlipEvasions, an ordinary attack or start selects the legs channel. The 128-unit lateral probe tests world solid, monster clip and bot clip (the converter maps the latter to native AAS solid). The leg animation timer holds off the next attack.

The JKX bridge trial 1 produced three left cartwheels during different ordinary cuts. At 2912 ms Tavion kept BOTH_A5_T__B_ on the torso and ran the leg clip to its 3812 ms deadline. All 171 samples across the three maneuvers preserved the requested cut, move identity and leg pose. A one-tick leg-pose substitution was detected by the playback verifier. The Release build passed and the staged bridge fight reached death with all early cut replacements explained. Wall actions are a distinct remaining gap. The OpenJK2 flank trial 3 log shows BOTH_WALL_FLIP_RIGHT on both channels at 32100 ms and 50.7 units of reported combat distance.

### Wall flip against a low incoming blade

Outcast's Jedi_CheckFlipEvasions can turn a blocked cartwheel into a push off the wall. Its initial probe uses a signed distance, the wall must face the probe unless the hit object is a non-brush entity, and the opposite side must be clear. The native policy fixture covers the side asymmetry and the speed, normal and clip thresholds. Both the wall flip and butterfly now receive Outcast's half-gravity fall until landing.

In staged medium Pit flank trial 3, Tavion pushed off at 10080 ms with horizontal speed 150 and vertical speed 262.22. Her legs started BOTH_WALL_FLIP_RIGHT while her torso continued BOTH_T5_BL_TL. At 10096 ms her measured vertical speed was 253.69 under half the native map gravity (533 units/s²). She landed at 11072 ms. All 72 ordinary cuts with successors finished or had a recorded reason for replacement. Changing the trace to full gravity or substituting an idle leg clip makes the corresponding verifier fail. The OpenJK2 flank reference used the same wall flip on both channels at 32100 ms. These are different combat states; the captures establish the move in both engines, not identical timing or frequency. Wall running, its mid-run flip, and strong-style jump attacks remain separate checks.

The bridge and walkway trial 3 fights also reached death. Luke performed the same right wall flip on the walkway at 21888 ms. Across all three fights, 192 ordinary cuts reached their ends and 17 ended early with recorded causes. The final runtime showed the legs-only branch for both actors. Full-body wall flip playback on this build remains unverified.

### Strong-style forward jump during a cut

In the existing Outcast walkway trial 3, Luke held BOTH_A3_T__B_ at 9500 ms with forward and up both 127. At 9600 ms both channels played BOTH_FORCELEAP2_T__B_. PM_CheckJump allows a recent cut or transition to become that leap in strong style, with an additional coin toss for eligible Desann styles. PM_SaberJumpAttackMove sets yaw-forward speed to 200, vertical velocity to 180 and half gravity until landing. The decision fixture checks the two entry paths, actor rank, levitation, both outcomes of Desann's draw, and when the draw must be skipped.

In staged medium walkway trial 1, Luke requested a short pursuit jump and replaced his diagonal cut at 26096 ms, before its 26267 ms deadline. All 92 samples through the leap's 27563 ms animation deadline matched on torso and legs. At 26112 ms his measured vertical speed was 171.47, after 16 ms of gravity at 533 units/s². He landed at 26768 ms and continued the exchange. The corrected flip-stab/flip-slash draw and half-gravity trajectory are also applied to NPC flip attacks.

Three bridge and three walkway Luke–Tavion fights reached death. Of the ordinary cuts with successors, 320 finished and 31 had recorded early replacement causes. The verifier now recognizes retail windup names containing S1 and a leg-only wall flip during a spin when the log identifies the exact override and the torso retains its binding. Strong leap execution is established for Luke. Its frequency, Desann's live selection and active-duel wall running remain open.

The controlled Luke–Desann and Luke–Reborn walkway fights also reached death. The authored-start player–Tavion strong-style check completed nine input intervals. These runs exercised the actors without proving every counter or Force choice. Pit tests now show the window without activation; a DPI-aware Win32 check during bridge trial 2 confirmed a visible, unminimized 1920×1080 client while another window retained foreground focus.

### Wall runs during blocked evasions

Outcast's Jedi_CheckFlipEvasions probes both sides before choosing a wall run. PM_AdjustAngleForWallRun follows the wall tangent, clears crouch input during the run and plays the stop animation on losing the wall. The native collision and timing fixture covers the side probes and the mid-run jump window.

In the staged bridge trial 3 Tavion entered BOTH_WALL_RUN_LEFT at 10368 ms. Her legs continued through a low saber threat at 10480 ms. Loss of wall contact at 10576 ms started the two-channel stop, interrupting a cut due at 10747 ms. Luke died. Of 74 ordinary cuts with successors, 71 finished and all three early replacements had recorded causes. In a separate walkway trial 3 Tavion died.

A controlled walkway with two additional collision walls exercised a two-channel wall run for Tavion at 3408 ms and a legs-only run for Luke at 10480 ms. Luke kept his spin on the torso through the legs-only override. All 57 ordinary cuts with successors finished or had recorded causes. These fixtures establish selection and movement in JKX. A mid-run push-off in ordinary combat and the retail frequency of wall runs remain unverified.

### Evasive jump clearance

Outcast Jedi_CheckJumps accepts a vertical jump immediately. For a moving jump it tests the hull in 500 ms steps, includes botclip on ascent, then checks for support below the first obstruction. The floor probe extends 128 units below the lower of takeoff and contact height. A drop greater than 400 units or an authored breakable glass brush rejects the jump. JKX previously rejected an evasion at its first wall contact without checking for floor support. Pursuit still uses a separate landing test. The converter records the glass brush flag on newly converted assets.

In medium walkway trial 3 Luke's vertical jump at 8864 ms took the vertical branch. His four other evasion requests passed the floor probe. On the bridge all six evasion requests passed. Both encounters reached death and passed the early-replacement check. Native fixtures cover both sides of the 400-unit limit, the upper bound on floor-probe height and export of the glass brush flag. Actual evasions over breakable glass have not been observed in Pit.

Across the six normal medium fights for the jump-clearance change (three bridge, three walkway), all reached death. Of 452 ordinary cuts with a successor, 423 reached their deadline and 29 ended early with a recorded cause. Walking off or failing to re-enter reach did not end any of these observations.

### NPC Force selection and energy

Outcast WP_ForcePowerAvailable checks energy, while WP_ForcePowerUsable also checks the actor knows the power. The AI can request a power that execution declines. Grip and lightning each require one point to be considered, while ForceGrip requires 26 to start and ForceLightning requires 25. WP_ForcePowerDrain immediately returns for NPCs. JKX previously charged Jedi for starting a power and again for each grip or lightning tick. The Jedi path now preserves their energy and applies the retail lightning restart delay (three seconds at level one, one second above it).

In the authored medium Pit exchange Tavion responded to the player's Force Speed and kept 100 of 100 energy on activation. The nine input intervals completed. Bridge trial 2 reached Tavion's death with 60 ordinary cuts finishing and five explained early replacements. Native fixtures cover the grip/lightning energy boundary and lightning debounce expiry. Live sustained grip and lightning recovery are still open.

### Directional takeoff pose

PM_JumpForDir sets the legs on a normal jump. ForceJump chooses the directional flip or Force jump by rank and sets both channels unless the weapon is busy. In WP_GetVelocityForForceJump the two VectorMA calls each start from current velocity. The second supplies the lateral impulse; forward input still selects the animation. The SDK adapter projects the requested movement into local forward and right commands. It marks a launching Jedi airborne for saber channel selection before the next physics step.

The old JKX walkway trace showed Luke running the walk and backward-walk clips after two confirmed charged takeoffs. On the corrected medium bridge trial 2 Luke played BOTH_FLIP_R at 6800 ms and BOTH_FLIP_F at 28704 ms. Tavion played BOTH_FLIP_L at 24192 ms. All three kept their current attack channel. All 13 logged takeoffs in that fight matched their sampled leg poses. Seventy ordinary cuts ended on time. Tavion replaced the remaining cut with a flip stab 78 ms before its deadline. The existing Outcast walkway trial 3 has Tavion's forward flip on the legs with a parry at 21200 ms and an attacking torso at 21300 ms.

The verifier checks the sampled channels, accounting for a subsequent saber bind only when its actor, timestamp, clip and channel mask agree. Replacing a sampled lateral flip with walk makes it fail. These checks cover takeoff and separate torso playback. Landing transitions and the distribution of jump choices still require separate evidence.

All six final medium Luke–Tavion fights (three bridge, three walkway) reached death. Fifty takeoffs matched the sampled leg clip. The six traces recorded 303 ordinary cuts reaching their deadline and 22 early replacements with identified causes. On walkway trial 2 Luke selected both channels for a charged forward flip at 25680 ms, then requested a predicted guard in the same tick. The sampled legs retained BOTH_FLIP_F while the torso played BOTH_P1_S1_BL.

### Lower guard on an evasive Force jump

Outcast's Jedi_EvasionSaber draws the chase delay (2000–5000 ms), forward/backward command and lower guard in that order before testing jump safety. PM_WeaponLightsaber consumes the block and returns for that movement tick. The native policy fixture checks both guard directions and the random draw bounds.

The controlled Pit check grants the player rank-two Lightning through a target_setkeyval and holds the actual input. Before enforcing the block tick, Tavion accepted a lower-right guard at 6448 ms and immediately sampled an attack transition instead. With the correction, the trace recorded a backward takeoff at 11968 ms, BOTH_FLIP_B on the legs and BOTH_P1_S1_BL on the torso. The native harness checks the move and pose on every accepted jump-guard tick. This qualifies the successful takeoff case. A rejected landing retaining its guard still needs runtime evidence.

### Duel strafe clearance

Jedi_Strafe passes the current forward command and a full left or right command to NPC_MoveDirClear. The projected distances are half the signed command values. Both the lateral sweep and its downward support test use the actor hull with the bottom raised by 18 units. The support depth is 73 units plus the elevation difference to a lower movement goal. A hit before 60% of the horizontal sweep rejects that direction unless the obstacle is the enemy or movement goal. Ordinary and defensive strafes now make these queries in the staged game. The Q4 stationary trace covers initial overlap before each translation. The backward retreat destination and AAS routing are separate from this check.

In the first medium walkway fight the staged game logged 23 supported steps, one permitted bump into the goal, and one blocked direction. Luke and Tavion made 365 clip requests with a recorded outcome for each and fought through Luke's death. The harness checks the signed commands and obstacle threshold on the emitted traces. These results establish the clearance decisions at those positions. They do not establish identical movement speeds or gait choices across engines.

The six medium clearance trials (three per bridge and walkway) reached death. Their traces recorded 96 supported directions, 113 wall rejections, 10 permitted bumps into the enemy/goal and two rejected drops. Of the ordinary cuts, 363 reached their deadline and 33 early replacements had a recorded cause.

### Walking during a duel strafe

Outcast's Jedi_Strafe can arm the walking timer for an ordinary strafe. Jedi_ApplyTimers requests walking while that timer is active and the debounced forward command is zero. A taunt requests walking independently; the evasion decision cancels both timers. The duelist now sends that choice through the native locomotion state. Scripted movement, tethers, crouching and explicit gait restrictions retain SDK ownership.

The native fixture checks pure and diagonal steps, taunts and exact timer expiry. In the staged medium walkway fight Tavion switched to walking at 22384 ms with forward command zero and a walking deadline of 23404 ms. Her legs sampled walk at 22384, 22400 and 22416 ms while the torso continued BOTH_R5_B__S1. Walking selection and simultaneous upper-body recovery were observed. Exact retail ground speed remains unmeasured.

### Force Grip against a Jedi

Retail ForceGrip requires 26 energy before acquisition. Desann repels Grip at every rank. The other named Jedi classes repel rank one above civilian NPC rank. A successful higher-rank Grip on a Jedi is therefore possible. Both player input and AI-selected Grip now ask the defending duelist to resolve repulsion. Rank one holds a grounded target without lifting it. Higher ranks charge the player's energy on damaging pulses; a Jedi caster retains the retail NPC energy exemption.

The first rank-one pulse is due after 250 ms and does zero damage. Higher ranks allow the target 1000 ms before the first damaging pulse, then apply 6 or 9 base damage. The retail debounce is strict. Delays against NPCs are 250–1000 ms at ranks one and two, or 150–750 ms at rank three. Player targets use 100–600 ms. Fixed-draw native fixtures check the shared amounts and bounds. These are requested damage values before ordinary damage processing.

At the authored Pit start, two aimed rank-one player inputs were repelled by Tavion, with both counter-pushes recorded and no held-target sample. A rank-two repeat recorded the held target twice. The controlled Desann–Luke bridge fight reached Luke's death without an observed NPC Grip tick. An escape roll during an established hold, rank-three carrying by NPCs and release recovery still require separate work.

### Escaping an established Force Grip

WP_ForcePowerRun tests whether a held saber NPC knows Push and draws Q_irand(0, 100 - 10 * evasion - 10 * skill). Zero ends Grip and requests a counter-push. This runs through the caster's ClientThink: once per player command or once per 50 ms NPC movement tick. Both JKX casters now consult the same defender rule. A declined counter-push still releases the hold. The native fixture checks the random bounds and both outcomes.

The converter now exports the retail evasion stat. A definition-only refresh of the seven installed Pit duelists matched assets0.pk3: Tavion 4, Luke and Desann 5, Reborn 1, acrobat 3, fencer and Force user 2. The staged authored-start test recorded Tavion escaping the player's rank-two Grip at 8976 ms with evasion 4 on medium and starting Push. All three post-release samples showed cleared ownership on the caster and defender. This distinguishes escape after acquisition from repelling rank one before acquisition. An ordinary NPC-cast hold and its release recovery still need separate runtime evidence.

### Ranged decisions during held saber moves

Outcast `Jedi_CombatDistance` tests weapon time before trying to Grip an opponent who threw a saber. The ordinary mid-range choice still runs during a cut. `ForceGrip` checks weapon time at activation, while `ForceLightning`, `ForceThrow` and `WP_SaberThrow` have their own activation checks. JKX now tests readiness at those Grip gates. A fresh trace to the target still gates power execution. The SDK's cached visibility flag previously also suppressed the choice. In the ranged Pit fixture, Desann had direct sight of Luke at 3008 ms while that flag was clear.

During diagnosis, Desann requested a saber throw at 11264 ms with a predicted reach of 159 units. His `BOTH_A4_TL_BR` had a scheduled end of 11504 ms. The playback gate flagged the 240 ms replacement. NPC guidance now uses Outcast's `BOTH_SABERPULL` pose. The verifier recognizes Force interruptions only for the matching actor, successful power, timestamp and clip. A fresh ranged run observed Desann use the corrected pose at 1328 ms and 186.4 units of predicted reach. Luke died. Of 23 ordinary cuts followed by another move, 21 finished and two ended early with logged events. This establishes the throw choice and binding. It does not qualify the other powers' held-button and release sequences.

Medium Luke–Tavion trial 2 finished through death at both placements. At the bridge all 22 observed cuts reached their end, with three pursuit and two evasive jumps accepted. On the walkway 119 cuts reached their end and four ended early with recorded events. Twelve pursuit and thirteen evasive jumps were accepted. Neither fight showed an ordinary ranged Force choice. The ranged Desann run used the same executable and isolated profile.

### NPC Force choice and Lightning playback

The medium ranged Pit diagnostic keeps Luke passive and disables Desann's competing Grip, Pull and saber throw at execution. Desann still chooses through Jedi_CombatDistance. With the previous bounded integer draws he could request Grip, Pull and throw repeatedly without choosing Lightning. The hand-power test requires an even low bit. After the Pull test consumes the next draw, the following Lightning test requires an odd low bit. With the SDK LCG the third draw always has the same low bit as the first. At ordinary energy this excluded Lightning entirely.

The ranged-choice path now uses the integer draw shared by Raven's Outcast irand and Q4 rvRandom::irand. It advances the saved game seed with the retail recurrence and scales the upper 15 bits into the requested range. The fixed-seed fixture checks consecutive decisions including the unsuccessful and successful Lightning outcomes. Other combat decision families still need their random draws audited.

Outcast ForceLightning plays a single torso clip at rank one. Higher ranks play START, advance to HOLD at the end of the authored startup and play RELEASE when the power expires. A held command refreshes duration for 500 ms. The native check inspects actual torso and leg samples. Desann's rank-one burst ran from 12448 to 13348 ms. At rank two startup, hold and release were sampled at 12448, 12560 and 15152 ms. Rank three reached those phases at 1552, 1664 and 5376 ms. The legs kept their own pose. The three controlled runs used a 15-second observation limit. The ordinary medium bridge trial 3 ended in Luke's death with four successful pursuit jumps and one evasion jump.

The final staged build repeated the rank-three sequence at 1552, 1664 and 5376 ms. The medium Luke–Tavion walkway trial 3 finished with three pursuit jumps and two evasive jumps accepted.

### Retail random draws for pursuit and evasion

Jedi_CheckFlipEvasions rolls once for an attempt, then rolls again for the aerial or cartwheel. After a successful attempt the previous low-bit draw always picked the cartwheel. jkxJedi now uses the retail scaled draw for attack, evasion, aggression, pursuit and timers, including the fractional facing threshold in Jedi_EvasionSaber. The fixed-input fixture covers both lateral clips, the occupied gate after the attempt roll, and Desann and rank exclusions before either roll. Grip damage pulse spacing remains in the shared weapon policy.

During screening, NPCs completed five of six medium Pit runs with all clip transitions classified. Tavion requested BOTH_ARIAL_LEFT and a full-body butterfly. Walkway trial 3 exposed a separate landing error. Luke bound BOTH_JUMPFLIPSLASHDOWN1 at 6784 ms, due to finish at 8734. A legal leg-only evasion took off at 7584. At 8336 his legs switched to walk while his torso was still in the flip. The playback gate rejected that run. The jump overlays and native ground transition need qualification against PM_CrashLand; an eventual death cannot clear that gate. The optional state trace now includes ground elevation so the harness can report a paired ledge sample and the next landed saber hit.

In the final staged bridge trial 1 both actors had ground contact at 2000 ms, with Luke 80 units below Tavion. Luke struck Tavion at 6768 ms. The fight proceeded through death.

### Jedi landing during a committed saber attack

Outcast's `PM_CrashLand` and `PM_GetLandingAnim` bind the landing to the legs. In `PM_Footsteps` a stationary actor holds the landing, while a lateral movement request can override it. The charged backward flip uses the stored backwards-jump flag for landing selection. JKX now makes this choice on ground contact for controller-owned takeoffs. The jump state dispatches a moving actor directly to locomotion.

In the staged medium Pit walkway trial 3, Luke started the torso flip slash at 6784 ms (end 8734), took off with a separate backward flip at 7584, landed with BOTH_LAND1 at 8224 and resumed walking at 8240. The torso slash stayed bound. Tavion died. Of 55 ordinary cuts followed by another move, 49 completed and six had an explicit early replacement event. All 236 AI clip requests had a recorded disposition. This run did not sample the post-hit walkway ledge with both actors grounded. The combat policy fixture checks charged flips, saved backward direction, and independent lateral landing selection.

Three medium bridge and three medium walkway fights on 4bce694d1 reached death. Of 331 ordinary cuts followed by another move, 310 completed and 21 had a recorded early replacement. In every bridge trial Luke was grounded 80 units below grounded Tavion before damage. The next saber hits were at 7600, 14096 and 12240 ms. None of the three walkway trials established the reverse post-hit grounded separation.

### Grip lift, carry and release

Outcast's WP_ForcePowerRun compares the target's posed head with the caster's posed left hand. Rank two lifts toward a fixed head position 48 units above its initial position. Rank three moves the head toward a point 128–256 units along the caster's view with 10 degrees of upward pitch. Its speed is the square of one third of the remaining distance, with a minimum nonzero speed of 25. WP_ForcePowerStop caps retained velocity at 500 units/second for ranks two and three. Jedi_FaceEnemy holds the caster's view while either higher rank is active.

In the staged ranged Pit fixture Desann selected rank-three Grip through Jedi_CombatDistance. With Luke passive and Push disabled, one hold produced 187 samples. Luke rose 16.42 units and moved 310.11 units horizontally from his original position; Desann released him at 25 units/second. With chase disabled for this controlled test, Luke fell onto the lower level and both survived the five-minute limit. This fixture measures carrying and release independently of pursuit.

Desann's rank-one request was repelled. Rank two moved Luke up 45.62 units with zero horizontal displacement in 240 hold samples, then released him. In the five-minute rank-three diagnostic the last damage was a 9-point Grip tick at 3808 ms. At timeout Luke had 205 health, position (659.32, -1086.47, -111.74) and goal (825, -1359, -9.8). Desann had 625 health, position (860, -1092, -31.75) and goal (860, -1092, -31.7). The controlled fixture can now stop at the first repulsion or release. Ordinary fights retain their death or five-minute gate.

Authored-start player checks also completed nine input intervals per rank. Tavion repelled rank one. At rank two she escaped twice before the sampling points. Rank three produced one held sample and two escapes. All three post-release samples per run had cleared ownership and hold timers. The native rank-two and rank-three displacement measurements above are from the controlled Desann fixture. Recovery and the victim's choke animation still need qualification.

The grounded-pair trace now samples each new landing when the opponent is already grounded, as well as keeping the periodic state samples. The three subsequent walkway fights yielded 18, 7 and 13 paired landing samples. All reached death; none demonstrated Tavion grounded 80 units below Luke after a damaging exchange. The verifier fails a witnessed separation with no later damaging hit. Reproducing that specific post-hit approach remains open.

### Grip victim pose and next Jedi decision

The existing Luke model animation library includes BOTH_CHOKE1 and BOTH_CHOKE3. Outcast WP_ForcePowerRun uses the two-handed clip for an unarmed victim and the left-handed clip when holding a weapon. Rank one requests the torso. Stronger ranks request torso and legs together. WP_ForcePowerStop postpones the next NPC behavior decision by 200 ms per rank for saber wielders and 500 ms per rank for others, with immediate recovery after a successful escape push.

The controlled Desann fixture samples Luke's actual torso, legs, frames and blade state after actor updates. During observed rank-two and rank-three holds, both channels advanced together through BOTH_CHOKE3 and the blade stayed off. With rank two, Luke resumed at 14128 ms after release at 13728. With rank three, he resumed at 17232 ms after release at 16624 (deadline 17224, next 16-ms tick). Both resumed in idle on both channels. The check ties the sampled hold, release and recovery to one cast. A separate authored-start rank-three player Grip run completed nine input intervals and its release checks. Grounded unarmed presentation, facing the caster and independent release of the torso animation timer before the next decision remain open.

### Jedi attack strafe

The final ordinary attack branch of Outcast's Jedi_AttackDecide can add a lateral movement command when the actor is not already strafing. The deterministic fixture checks the one-in-four draw and verifies that holding, countering, pressing a won lock, and continuing a strafe consume no draw. JKX checks native ground support and collision before accepting a destination. In the staged medium Pit bridge trial, Luke accepted 36 of 53 requested steps and Tavion accepted 54 of 61. Luke started 80 units below Tavion at 624 ms. The next damaging hit came at 10320 ms and the fight continued through Tavion's death. Of 94 ordinary cuts followed by another move, 89 completed and five had a recorded jump attack or blade contact. These counts establish execution in this fight, not a retail frequency target.

### NPC moving cuts and quadrant follow-ups

Outcast SP bg_pmove.cpp selects movement or a quadrant draw according to saber style and rank. Its ordinary quadrant branch uses a second draw only if the first draw rejects the first choice. The upper quadrant has its own two outcomes and the bottom quadrant permits a rank-dependent lunge. The native policy fixture checks the named moves, draw bounds and consumed draws, including deliberate inaction. The shared controller keeps the requested transition or special and uses the retail windup for an ordinary opening cut. Special-attack selection from the enemy position, rear attacks and the forward movement interval of the lunge still require separate execution checks.

The controlled walkway edge placement starts both actors once before gameplay. An early run exposed a second charged evasion replacing Tavion's aerial leg pose with 258 ms left. PM_CheckJump excludes active special jump animations. With the corresponding check, the staged run rejected two such requests and passed the pose verifier through death. Luke requested 14 movement-directed cuts and Tavion 10. Seventy ordinary cuts reached their end and five had logged interruptions. The stricter post-hit ledge test still failed because neither actor pair sample showed the required reverse separation after both dealt damage. This encounter does not establish recovery from that drop.

### Rear attacks and lower-floor re-engagement

On 6e82e2098 the six medium standard fights reached death. Of 320 ordinary cuts with a successor, 302 finished and 18 had logged interruptions. Each bridge fight regained reach. In walkway trial three Tavion hit Luke at 3184 ms, was grounded 80.2 units below him at 4320, and Luke hit her at 9552. This establishes reverse re-engagement after damage. Luke's first damaging hit was after the drop, so the exact sequence where both land hits before the drop remains unverified. The player completed nine input intervals. Both the Desann and Reborn checks ran through death.

Outcast uses distinct rear-target tests when backing up and when choosing an attack from enemy position. The former uses the raw origin displacement and a two-outcome Tavion draw. The latter uses a normalized eye direction, checks the opponent's ground state, and uses a three-outcome Tavion draw. A fast stab requires a standing fencer or higher; medium and higher styles can use standing or crouched back slashes. Native policy fixtures cover these boundaries and the locomotion command gate. Outcast assigns full attack power to rear strikes and lunges; only flip stab and flip slash exclude 300 ms at each end. The NPC had applied the flip exclusion to all these moves. The player and Jedi now share that interval calculation.

On the staged rear-attack build, ordinary walkway trial three showed all three variants. Tavion started the crouched back slash at 3344 ms, Luke started a backstab at 6192, and Tavion started a standing back slash at 22944. Each request matched the controller binding and actual torso and leg poses at the same timestamp. Tavion's crouched back slash dealt damage. The reverse grounded separation was 80.2 units at 5408, with renewed damage at 8528. Starting Luke behind Tavion in a separate probe did not itself elicit a rear attack. Use the ordinary walkway trial three with --require-rear to check the observed attack behavior. Lunge forward travel and secondary targets behind an actor with a different primary enemy remain open.

### Grounded lunge travel and rear target selection

On the staged three-actor walkway trial, Luke's forward command was active at 527 and 511 ms remaining and cleared at 495 ms. His grounded origin advanced 1.7 units by that tick and another 3.2 units while decelerating. Horizontal speed fell from 57.6 units per second to zero by 399 ms remaining. All 21 AI clip requests had recorded controller outcomes, and the fight ended with Tavion's death. The new native policy fixtures cover positional lunges and rear-target trace range and selection. No secondary rear-target attack started in this run. Its runtime selection remains open.

### Force Grip release channels

Outcast WP_ForcePowerStop clears the choke timer on the legs immediately, limits the torso timer to the shorter of its remaining clip and the recovery interval, and sets the NPC behavior deadline independently. The staged Desann–Luke ranged Pit fixture checked a rank-two cast (187 held samples) and rank-three casts (561 held samples). On the rank-three release at 6992 ms, Luke's legs had returned to idle on the next simulation sample at 7008. His torso still played BOTH_CHOKE3 at 7440 and returned to idle at 7456, the first tick after its 7450 deadline. The AI recovery deadline for that release was 7592. The fixture checks the actual channels against their release deadlines and the held frames against each other. Grip facing is a separate decision.

On Pit2, the player's quicksave restored both animation channels to BOTH_CHOKE3 after Grip had ended. Before the fix they still held the expired pose at 45968 ms. With player channel recovery enabled, the saber stance started at 39584 ms, one simulation tick after the restored pose was sampled. Both channels played BOTH_WALK1 on forward input at 44416 ms without an attack.

### Facing the Force Grip caster

During a rank-two or rank-three hold, WP_ForcePowerRun directs an NPC opposite the caster's aim after applying the retail ten-degree pitch offset. NPC_UpdateAngles advances yaw and pitch using the actor's authored yawSpeed on a 50 ms command cadence. The staged rank-two Pit trace showed Luke at 24, 48, 72, then 82.53 degrees of yaw across 160 ms, with pitch settled at 11.69 degrees. The Desann rank-two and rank-three captures both passed the facing checks on the victim's actual view axes as well as the lift, carry, pose, and release checks. These captures exercised an NPC caster and victim.

### Facing during backward saber attacks

Jedi_FaceEnemy reverses the head-to-head direction while the legs play BOTH_A2_STABBACK1, BOTH_ATTACK_BACK or BOTH_CROUCHATTACKBACK1 with the blade in hand. JKX now uses that direction in its combat request and the SDK watch point used by body turning and head focus. On the staged medium walkway trial three, four rear attacks began on both channels. During Tavion's standing back slash her actual yaw progressed from 17.69 through zero to the requested 344.76 degrees while Luke stayed behind her. The fight reached Luke's death. Settled reverse facing was observed for the standing slash; the stab and crouched variants share the source rule.

The playback verifier now follows a logged leg-only takeoff through landing into an ordinary moving gait during a spinning torso transition. PM_Footsteps tests the legs for an active spin. In the first run, Luke's airborne legs landed at 26768 and went to run at 26784 with the same torso binding. Removing that landing-to-gait event from the trace made the verifier reject the 26784 pose. The untouched trace passed.

### Injured downhill pursuit

The six ordinary medium bridge/walkway fights on a4746a059 ended in death. Across the six, 234 ordinary cuts with a successor completed and 18 had a logged interruption. Bridge trial one recorded actual and requested reverse yaw within one degree for all three rear-attack clips on Tavion. All three bridge placements re-engaged across 80 units. Walkway trial one showed the reverse separation after Tavion damaged Luke and before his first hit.

In Jedi_TryJump a fighter below 30 health facing a lower opponent can advance without jumping. The same branch applies below 150 health for drops greater than 128 units within the chase range. It clears the duck command and postpones the next chase jump by 2–5 seconds. A controlled bridge fixture starts Tavion at 29 health above Luke. An initial route-based implementation selected advance repeatedly but AAS returned no route, and they stayed separated for over 90 seconds of game time before the test was stopped. The staged direct forward command uses the same grounded acceleration and collision path as the lunge. Tavion advanced 5.22 units within the first sampled command, waited until each retry deadline, and issued five downhill advances for the 80-unit drop. Luke hit her at 19040 ms and defeated her at 25376. The native fixture covers the strict health, distance and drop boundaries. The controlled placement is test data.

### Chase jump landing selection

Outcast's Jedi_TryJump probes cumulative offsets along world X and Y, using independent random choices and 1.25 times the corresponding enemy hull extent. After ten misses it tries the enemy origin. A navigation goal goes directly to its destination. The JKX native fixture checks the offsets, draw count and fallback. JKX retains native floor, occupancy and swept-arc safety checks.

In staged medium Pit bridge trial one, Luke started 80 units below Tavion at 624 ms. His first supported landing candidate at 688 ms was 20 units west and 20 north of Tavion. Luke hit her at 5248 ms. The fight ended in Luke's death with six accepted pursuit jumps, sixteen completed ordinary cuts with successors and no unexplained early replacements. This verifies bridge re-engagement on the updated build.

### Airborne chase and post-trade ledge recovery

In staged bridge trial two Luke launched a long chase at 2080 ms. With the SDK scripted animation his duel decision loop produced no airborne facing request. Jedi_TryJump instead sets both animation channels, locks the weapon for the torso clip duration, and sets independent chase (2–3 s) and jump retry (2–5 s) timers. Jedi_Jumping faces the moving enemy. JKX now uses its combat torso and jump leg bindings. With the same placement and draw offset, Luke requested enemy yaw 320.08 degrees at 2176 ms and 214.65 at 2288 while airborne. His actual yaw moved from 354.82 to 341.88. The fight reached death; 26 ordinary cuts with successors finished without early replacement. This checks the yaw request, not full rotational-speed or pitch parity.

The strict unassisted walkway trial three did not produce the specified grounded drop after a mutual trade. A separate controlled fixture places the surviving wounded fighters on opposite sides of the real ledge once, and checks subsequent grounded poses and damage. On the staged build, Tavion was 80 units below Luke at 7104 ms and hit him again at 10512. All 16 ordinary cuts with successors finished, and Luke died. This establishes re-engagement from the post-trade state. Naturally entering that same state remains unverified.

### Flip attack selection from movement or enemy position

PM_NPCSaberAttackFromQuad can request a positional special during an attack or counter. PM_SaberAttackForMovement also checks flips for straight forward movement and eligible stationary attacks. The rank roll follows the style, Force and recent-ground checks. Jumping bypasses a failed first random roll but still requires the rank roll. JKX now chooses the flip at these decision points and applies its launch when the controller accepts the move. The native policy fixture checks random draw order and the grounded and airborne cases.

The preceding chase build finished all six ordinary fights with 290 completed cuts with successors and 20 classified early replacements. On the flip selection build, medium trial one produced four accepted flip choices on the bridge and three on the walkway. At 20608 ms Tavion entered a full-body flip stab while airborne, at 22704 a grounded flip slash, and at 26016 another stab from a preceding cut. Each launch had 150 units/s horizontal speed. Both fights ended in death, with 62 completed ordinary cuts and six classified early replacements between them. Flip choice and initial launch are verified here; the in-flight turn is a separate execution check.

PM_AdjustAnglesForSpinningFlip starts the half turn 300 ms into the stab or slash and finishes at 1400 ms. JKX retains the takeoff yaw across frames and drives body yaw from the leg clip clock. Until the last 300 ms, an NPC movement command adds 10 units/s along the takeoff heading if velocity in that direction is below 100. Native fixtures check both yaw boundaries and the midpoint. In medium bridge and walkway trial one, the measured actor yaw matched the retail curve in 828 frames. The trace checked 328 forward impulses. Both Luke and Tavion played both moves on the walkway. Both fights ended in death, with 91 completed ordinary cuts and eight classified interruptions.

### Saber recovery and attack spacing

Retail ChangeWeapon sets saber burst spacing to zero. ShootThink therefore adds no NPC shot delay. PM_WeaponLightsaber waits for the committed torso animation and handles the next command after its timer expires. JKX previously added a separate 150 ms delay when UpdatePhase returned to stance. The ordinary move controller now owns that boundary; a chase jump keeps its own torso deadline. In medium bridge trial one Tavion completed her lunge at 2320 ms and started her next advance move at 2336. Luke finished a return at 2528 and started his next advance move 48 ms later. The trace checks that each reported controller release follows the move's saved end time. Both fighters re-engaged across the ledge and the fight reached Tavion's death.

### Jedi lateral movement timers

Outcast selects ordinary strafes in Jedi_CombatTimersUpdate before consuming saber combat events. Defensive strafes use the same side selection with a shorter duration. Jedi_ApplyTimers applies facing restrictions before Jedi_DebounceDirectionChanges holds or centers the lateral command. The native fixture checks direction reversal and timer boundaries. The staged medium bridge and walkway fights both ended in Luke's death. From an 80-unit elevation difference the next hits came at game times 7312 and 8704 ms respectively. The walkway recorded seven evasive strafe requests from Luke and six from Tavion. Across both fights 102 ordinary cuts reached their end before replacement and eight were interrupted by logged events. The takeoff check reads both actual animation channels on the launch tick even when the saber is off. These measurements verify the requests, poses and re-engagement in those two trials. They do not measure retail-equivalent lateral displacement.

### Facing and navigation on a blocked approach

Outcast calls NPC_FaceEnemy before attempting to jump to a visible or recently seen opponent. NPC_UpdateAngles advances both axes by the authored yaw speed and writes short-angle commands. NPC_FacePosition checks a two-degree cone using wrapped yaw error and direct pitch error. Native fixtures cover both sides of the wrap, the asymmetric yaw test and a partial turn. The navigation fallback distinguishes a route in progress, a blocked destination and arrival. Native MoveToEnemy returns success even when ReachedPos stopped movement. Letting that last result consume the decision left Luke and Tavion idle for the remainder of a five-minute controlled run. Their final health was 151 and 319, separated vertically by 40.25 units. The last damaging hit was at 11824 ms.

After restoring combat decisions on arrival, the staged controlled run observed Tavion 80 units below Luke at 1440 ms after both had dealt damage. Tavion hit him at 7440 ms and the encounter continued through death. The aim trace verified 39 accepted and 10 still-turning commands across the two actors. The ordinary bridge fight also resumed across 80 units and reached death. The actor underfoot was not identified in the earlier timeout. A blocked world-point jump uses the selected navigation destination and receives no opponent collision exemption. Live coverage of that fallback is tracked independently of direct jumps to a fighter.

### Evasion against a moving attacker

Jedi_EvasionSaber uses the attacker's present direction to judge an approach, then uses the predicted enemy direction and the defender's pitched view for the close defense draw. Outcast also evaluates this decision in the air. The movement path can reject an airborne takeoff independently. Desann's aggression can exceed 12, where Outcast still uses a signed random range. The native fixture checks both draw extremes for aggression 20 and the exact facing and reach boundaries. On the staged build the first two medium bridge fights reached death. One observed Tavion choice was 11 at aggression 9, facing 1.0 and predicted reach 15.02.

The transition verifier now recognizes a retail butterfly evasion between a transition and the next attack. In the preceding walkway run Tavion replaced BOTH_T5__L_T_ at 11616 ms, eight milliseconds before its deadline. Both channels then played BOTH_BUTTERFLY_RIGHT until 14366 ms. Changing the preceding trace to an active windup failed the verifier. This exception applies to the observed native butterfly binding and retains the pose checks throughout its playback.

On revision ee52d7697, all three medium bridge trials and two of three medium walkway trials reached a death. In the controlled reverse-ledge case Tavion stood 80 units below Luke at 20096 ms, landed a hit at 28592 ms, and eventually killed him. The third ordinary walkway trial timed out at five minutes. Luke last dealt 5 damage at 23584 ms. At timeout Luke had 14 health at (684.76, -1051.56, -111.75), and Tavion had 113 at (984.85, -619.10, 8.25). Both stood on world geometry and each movement goal matched that actor's own position to reported precision. This stall remains open independently of the observed cases where one fighter lands on another.

In the controlled bridge landing Luke issued a left command while standing on Tavion at 336 ms. His launch velocity was (0, 100, 320). At 1008 ms his ground contact was clear and at 2000 ms he stood on the world again. Tavion played BOTH_ARIAL_LEFT from 1216 ms through 2466 ms after her prior transition expired at 1208 ms. The next attack began at 2480 ms. The playback verifier recognizes that intervening full-body move after an expired transition. Damage reactions and knockdown of the supporting actor remain unqualified.

Outcast Jedi_Combat refreshes enemyLastSeenTime after the distance decision even without line of sight. A successful hunt or jump returns before this refresh. The blocked approach admits a recent opponent for strictly less than 500 ms. JKX now tracks this timestamp by opponent identity. The ordinary third walkway rerun ended with Luke dead. A separate fixture placed both live opponents at the previously recorded timeout positions after trading damage. At 9008 ms Tavion had no line of sight and stood on world geometry. She hit Luke at 20560 ms and the fight ended with Tavion dead. This exercises re-engagement from the recorded locations without assuming identical combat state or random draws.

Pit notarget check: after losing the player Tavion lowered the saber when Jedi_AggressionErosion reached its shutdown threshold. On the staged Release run the put-away began at 33344 ms. The posed blade measured 34.2, 25.3, 16.3 and 7.4 units as BOTH_STAND2TO1 advanced. On reacquisition the draw began at 46464 ms. BOTH_STAND1TO2 advanced from frame 1 to 15 and the measured blade grew from 1.9 to 28.8 units over those samples. The one-second travel in either direction follows the Ghoul2 branch of Outcast CG_Player.

In Jedi_Combat, a failed hunt falls through to Jedi_CombatDistance even without sight. Removed the JKX-only LOS and 32-unit elevation veto on grounded footwork decisions. In the controlled walkway trace Luke requested hold at 6688 ms and advance at 6784 ms with LOS 0 and Tavion 120 units above him. Tavion hit him at 18128 ms. The fight reached death with 26 ordinary cuts completing and one early replacement explained by a logged event. This qualifies the distance decision in this placement, not all AAS route outcomes.

NPC_Jedi_Pain checks the attacker's equipped weapon. Saber pain clears the held parry and sets a defense delay of (3 - skill) times 50 ms for Desann, 100 for ranks LT_JG and above, or 200 otherwise. Style reconsideration and aggression loss use separate retail draws. Other weapons raise aggression. Pain stops an active Grip and then delegates to native actor pain. On medium, staged Pit recorded Luke taking 38 damage at 9328 ms and Tavion taking 36 at 33872 ms, each with a 200 ms defense delay. The bridge fight reached death with 47 cuts completed and both early replacements attributed. Native fixtures cover the three delay branches on easy, medium and hard. Pain-triggered ceiling ambush release, retargeting and pushed speech remain separate.

### Landing on another Jedi

Outcast ClientThink_real sends zero-damage pain to the grounded actor and then tests their class, saber, rank and team for knockdown. A roll or ordinary flip by the jumper can suppress their jump-off while still allowing the reaction underneath. In the controlled Pit bridge encounter Luke landed on Tavion at 336 ms. In the observed knockdown she played BOTH_KNOCKDOWN1 on torso and legs, started BOTH_FORCE_GETUP_B4 at 1536 ms and resumed her attack sequence at 2336 ms. Other trials exercised a landing without a fall. The native policy fixture checks the strict rank boundary, draw count and the Luke/Desann exceptions. The Pit fixture checks pose advancement on both channels for an opening knockdown and get-up. This evidence covers a standing Jedi supporting another Jedi. Crouched and obstructed get-ups, landing on a player and mid-fall save restoration still need gameplay coverage.

### Ceiling ambush

Retail NPC_spawn.cpp uses JSF_AMBUSH (16) to suspend a Jedi at spawn. Jedi_CheckAmbushPlayer accepts a valid visible player directly below the actor, with additional distance and field-of-view checks farther out. Inspection of the installed maps found the ceiling flag on three NPC_Reborn entries in bespin_platform, entities 39, 820 and 821. They occupy the same authored point and have different difficulty exclusion flags. Pit has no authored ceiling ambush.

The controlled staged Pit fixture spawns a Reborn with flag 16. It remained at Z 96.25 through two samples with the player untargetable, including a sample with the player beneath it. After the player became targetable, the actor played BOTH_CEILING_DROP, descended to Z 90.11 within the clip and later stood at Z 33.25. The held pose was BOTH_CEILING_CLING. Run tools/tests/duelist_spawn_runtime.py with --ambush for the text trace. This verifies the near-player release in a controlled scene. The Bespin campaign spawn path, cloak, danger events and pain-specific release behavior remain open.

NPC_Jedi_Pain releases the ceiling hold after ordinary NPC pain. Only channels still playing BOTH_CEILING_CLING switch to BOTH_CEILING_DROP. Slow fall and the acquisition delay belong to the sight ambush. The Pit pain fixture initially found that the stationary Reborn had already lost the cling clip on both channels; Jedi_Patrol maintains it while waiting in retail. After fixing the held pose, damage from the untargetable player reduced health from 40 to 20, both channels were still clinging on impact, and the actor fell from Z 96.25 to 83.97 at the first sample and 33.26 at the last. At the same placement sight release retained 40 health and slow fall, reaching Z 90.11 at the first sample and 33.25 at the last. The single-channel replacement branch is matched in source only.

### Jedi patrol acquisition

Jedi_Patrol scans hostile clients in entity-slot order within its PVS. Immediate acquisition uses a strict 220-unit sphere, a sufficiently investigated armed opponent, or an approaching thrown blade. A more distant NPC needs clear sight. Against the player the first watch lasts 3000-5000 ms, later investigations last 4000-10000 ms, and the facing and ignition branches use 440 and 330 units respectively. The staged Pit patrol fixture placed a Reborn and Kyle 295 horizontal units apart, then moved Kyle to 110 units. On the final run the Reborn remained without an enemy at the first two samples, showed watch deadlines of 3597 and 8532 game ms, advanced its investigation count from zero to one and had an active blade. The third sample showed Kyle as its enemy. This qualifies the initial player-watch and near approach; it does not qualify incoming throws, obstructed PVS acquisition, multiple targets, or every watch interval. Run tools/tests/duelist_spawn_runtime.py --patrol using the existing JKX test profile.

A second staged run kept Kyle at the same 295-unit starting distance until acquisition. The Reborn watched without an enemy at counts zero and one, then acquired the stationary player at count three. Its last recorded watch deadline was 24312 ms. The separate medium bridge fight also reached death: Luke stood 80 units below Tavion at 624 ms, hit her at 6384 ms and subsequently died. All 26 ordinary cuts with a successor reached their recorded end.

### Jedi combat target reconsideration

Outcast's NPC_BSJedi_Default runs its replacement check after Jedi_Attack. NPC_CheckEnemy can keep the opponent, or choose a nearer visible opponent after the debounce expires. The Jedi-specific implementation preserves the previous opponent's spawn identity across a switch. Pain clears the deadline. The check uses the actor's visibility range, distinct from the reach of a saber attack.

Three staged medium bridge fights and three walkway fights reached death. At the bridge Luke was 80 units below Tavion at 624 ms in each run and hit her at 7360, 6160 and 5760 ms respectively. Luke died in the first fight and Tavion in the other two. Luke died in all three walkway fights. None sampled the reverse grounded ledge separation during ordinary play. Of 173 ordinary cuts with a recorded successor, 167 reached their end and six had an identified early event. Those counts describe the six runs and do not establish every defensive decision.

The --retarget fixture held the Reborn in place and sampled its live enemy. It initially watched Kyle, acquired Luke at 250 units, kept Luke 200 ms after Kyle moved nearer, and switched to Kyle at 13568 ms. Kyle was then 205 units away and Luke 345; all three remained at their test elevations. The next check deadline was 14997 ms. The initial-selection fixture also runs without movement restrictions via --patrol-targets.

### Jedi patrol gaze and acquisition order

Jedi_Patrol uses a persistent look target for a distant visible player. JKX now drives the SDK target-focus state for this branch, clearing it on expired watch time with obstructed sight. In the --patrol-gaze fixture the Reborn faced a player 590 horizontal units away. At 3376 game ms the first investigation recorded the player as its look target and AIFOCUS_TARGET as its actual focus state; the next sample still had no combat enemy. This tests focus selection; head rotation on each actor model remains unmeasured.

Retail G_SetEnemy rates a new opponent before Jedi_Patrol explicitly sets aggression to three. JKX now applies the rating in that order so the following Think does not rerate the same opponent. The staged --retarget check still switched from Luke to Kyle at 7312 ms with a deadline of 8828. In the controlled walkway run (--walkway-edge --separate-after-trade) Tavion stood 80 units below Luke at 14400 ms after trading hits. They regained reach; Luke hit her at 25312 ms and the fight reached her death.

### Ceiling ambush with an externally assigned enemy

NPC_BSJedi_Default calls Jedi_Ambush directly when the ceiling guard already has an enemy. That path omits the random sight-acquisition delay. In staged Pit, --ambush-assigned left Kyle untargetable and used the SDK setEnemy event to assign Luke. The Reborn held at Z 96.25 until assignment, entered BOTH_CEILING_DROP at full health, and descended to Z 91.34 with slow fall and no sight delay. The sight and pain fixtures also passed on the same binary. Sight set a deadline of 3783 game ms and slow fall; pain reduced health from 40 to 20 and released with ordinary gravity.

Jedi_CheckDanger remains a separate acquisition path. The retail check accepts an alert at danger severity or higher from the Jedi itself or another actor on its team. NPC_senses selects events by audibility or sight, severity and recency, and retains up to 32 alerts for 200 ms. The SDK last-alert actor only supplies an actor reference for one frame; it cannot identify event severity, position or radius. Script assignment alone does not exercise danger perception.

### Shadowtrooper actor prerequisites

Both retail NPC definitions use the shadowtrooper player model with its default skin and a red saber. ShadowTrooper has ltcomm rank and shadow1 audio. ShadowTrooper2 has lt rank and shadow2 audio. NPC_Begin excludes both from difficulty health scaling. WP_InitForcePowers gives both lightning level one, grip and pull level two, and push level three. WP_SaberInitBladeData selects an initial style from one through three for the class. The converter now exports these definitions, their actor bundles and their retail voice samples. The idle combat decision reads the class from the NPC definition.

The staged Pit --shadowtroopers fixture spawned both variants on easy, medium and hard. All six had 200 health, their expected ranks, level-one Lightning and their own death sound shader bound on the live actor. Initial styles one and three occurred in the final run. Actual vocal playback, cloak presentation and matchups against the player remain separate checks. Generate with tools/build/stage_pit_duelists.py shadowtrooper shadowtrooper2 --export using the retail and Q4 installation arguments.

### Shadowtrooper cloak decisions and item-channel audio

NPC_Begin cloaks Shadowtroopers on spawn. Jedi_CheckCloak reveals an active blade, thrown saber, gripped actor, actor in pain or dead actor. At the exact pain deadline the retail decision leaves the prior state alone. Cloak and decloak each arm a 2000 ms transition and play a different retail WAV on the item channel. The accepted pain reaction sets its deadline from the selected pain clip. Actor state and deadlines use the saved entity dictionary.

In staged Pit, --cloak sampled cloaked at spawn, uncloaked during the controlled grip interval, recloaked on release, uncloaked on a real 20-damage hit, recloaked after the pain clip and uncloaked on death. State changed at game times 416, 1104, 1536, 2048 and 2976 ms. Native playback reported 1526 ms for decloak and 1387 ms for cloak. A separate Luke versus Shadowtrooper bridge fight reached the Shadowtrooper's death and exercised four accepted evasion jumps. These traces verify decisions and native sound submission. The visible chrome material, two-pass crossfade, thrown-saber condition and save/load during a fade still need runtime qualification.

### Hostile Jedi after killing their opponent

Outcast player_die records the killer on the corpse. Jedi_Attack uses that identity and the current enemy to distinguish a hostile victor from an ally or a bystander. JKX records the matching opponent at death, before the Q4 AI drops its target. The victor faces the body, requests a walk beyond 64 horizontal units when pursuit is allowed, and continues looking for a live opponent. While armed, each due aggression erosion subtracts three and the behavior renews a ten-second deadline. Retracting the held saber can start a victory voice with a three-second speech debounce.

In staged Pit, duelist_spawn_runtime.py --gloat observed Tavion requesting Luke as her movement goal, reducing aggression from nine to three, and starting a 2560 ms victory sound at game time 8784. The last decision was at 18688 against a deadline of 18784. The final sample found the blade off and the corpse reference cleared. --gloat-ally and --gloat-third-party each observed a dead victim with no victory sequence. In --gloat-retarget Tavion selected a newly visible Luke at 1152 ms, cleared the corpse reference and kept her saber active. These controlled checks exercise target ownership, the native sound submission and the expiry. Script interruption, save restoration during victory and ordinary player death still need separate checks.

The staged --gloat-save fixture saved after saber retraction, while Tavion still owned her corpse goal. It wrote a marker to the actor after saving and verified its disappearance on load. Victim health (-999), spawn identity (73774), retracted blade and deadline (11360 game ms) matched before and after restoration. The restored behavior continued to target the corpse until expiry, cleared the reference, and issued no further victory speech request. This fixture uses the isolated Pit profile.

### Allied Jedi jumping toward their leader

NPC_BSJedi_FollowLeader checks the raised movement hull against the path to its goal. A blocked path to a visible leader can request Jedi_TryJump after facing the leader. The retail landing search applies random side offsets only when the goal is the enemy. JKX had required a live enemy even to enter its shared jump calculation. Allied Jedi can now use the authored follow distance (retail default 96) and request a clearance-tested jump toward their leader's actual position.

In staged Pit, --follow-ledge began with Luke at Z -111.57 and Kyle at -31.55. Luke had no enemy, jumped and settled on the upper floor at -31.75. In --follow-no-acrobatics the same actor and placement produced no jump and he stayed at -111.57. A separate rim position (Kyle at 668, -1160, -31) produced a jump request at 1856 ms and airborne motion but Luke landed back on the lower floor. The approach to that rim, alternate blocked destinations, and retrieving a stationary saber remain open.

### Default ally leader and Pit rim contact

NPC_SetMiscDefaultData in Outcast assigns the player as the default leader for allied NPCs, except the cinematic flag and Kyle class. JKX now applies that assignment on Jedi post-spawn and preserves an explicit SDK leader. Staged --follow-defaults read four live leader references. Ordinary Luke followed the player, flag-32 Luke had no leader, an explicitly assigned escort retained its NPC leader, and hostile Tavion had none.

In the --follow-rim diagnostic, the native next-frame hull trace first struck the stationary player at game time 2.096 seconds, with a horizontal normal (0, 1, 0). Luke was still rising at 141.72 units/s. His velocity toward the player then fell from -208.17 to +0.21 on Y. The second contact was a diagonal side face and the third was the lower floor. The original Jedi_Jump accepts an arc when its trace strikes the goal entity. This explains the accepted jump and the JKX miss. Whether retail movement recovers from this exact collision remains open. The adjacent --follow-ledge placement still ended on the upper floor.
With the new default leader, the ordinary staged bridge fight still reached death. Luke stood 80 units below Tavion at 624 ms, hit her at 2752 ms and eventually defeated her. Of 60 ordinary cuts with a following move, 57 reached their end and three were replaced by a recorded combat event.

### Allied Jedi choosing their NPC leader's opponent

Outcast NPC_BSFollowLeader first calls NPC_CheckEnemy, then processes eligible alerts. If the follower still has no enemy it can take a live opponent from its leader. Sight and inherited targets use a random 3000-10000 ms recheck delay. The inherited target additionally sets the last-seen time. The patrol investigation aggression of three belongs to Jedi_Patrol. JKX now uses its visible-enemy search for followers, and routes NPC leader targets through the enemy team list and the normal SDK SetEnemy checks.

In staged Pit, --follow-enemy observed Luke with no opponent while an enemy stood behind him. The guide briefly targeted Luke himself without Luke acquiring an opponent. After the guide targeted the hostile actor, Luke selected it through the leader path at 1264 ms, setting a recheck deadline of 10701. In --follow-sight a second hostile appeared in Luke's field of view on the same script tick as the guide's assignment. Luke selected the visible hostile at 1280 ms. Non-NPC targetables, the player's enemy reference, and the intervening alert-event path remain unqualified.
Both staged regression fights reached death. On the bridge Luke started 80 units below Tavion at 624 ms and hit her at 2752 ms. On the controlled walkway Tavion was 80 units below Luke at 11712 ms after the initial trade, and Luke hit her at 19344 ms. Tavion died in both runs.

### Following the player's damage target

Outcast G_Damage remembers an opponent on the player after dealing or receiving damage. An incoming saber wielder can replace a shooter and then retains priority through another shooter's hit. The outgoing rule also considers the equipped weapon and whether the damage came from the saber. JKX records actor spawn identities on accepted actor health damage for the JK2 player. The follower reads this identity through the same team and target eligibility checks as the NPC leader path.

Three isolated staged Pit checks passed. With the enemy behind Luke, --follow-player-hit reduced Tavion from 375 to 365 health. --follow-player-hurt reduced the player from 100 to 91. On both runs Luke had no initial enemy and selected Tavion through the leader path at 880 game ms. --follow-player-priority applied three controlled hits from a stormtrooper, Tavion and the stormtrooper again. Player health was 95, 90 and 85, and the stored target changed from 81968 to 65580 and remained 65580. These fixtures verify actor damage and incoming priority. The outgoing saber-versus-other-damage priority, friendly-fire exceptions, armor-only hits, player look targets and non-actor targets have no runtime qualification here.

Outcast subtracts armor absorption before its player-enemy update inside the take-damage branch of G_Damage. In staged Pit, --follow-player-shield applied the same E-11 damage twice. At 100 shield, the hit spent ten shield, left health at 100 and gave neither the player nor Luke a target. Starting at 50 shield, it spent four shield, cost five health and Luke inherited Tavion. In --follow-player-outgoing Kyle held weapon_saber throughout. A saber hit on Tavion cost six health and recorded her as his opponent. A controlled E-11 hit on a stormtrooper cost five health and preserved Tavion as the opponent. A saber hit on the same trooper cost nine more health and selected the trooper. These checks use real damage resolution with controlled impact inputs.

### Jedi hearing and sight alerts

Outcast's NPC_senses.cpp ranks sound and sight independently. The latest eligible event of equal severity wins within a sense, and sound wins a tie across senses. Earshot and event radius both constrain hearing. Only quiet sounds require sight of their origin. Sight also requires horizontal and vertical FOV and an unobstructed trace. NPC_BSFollowLeader checks the winning alert between its visible-enemy scan and the leader's opponent. The owner/team test happens after ranking, so a higher-priority friendly event can mask a lower-priority enemy event. Jedi_CheckDanger has a different owner rule: a ceiling ambusher responds to danger from its own team.

The native combat-policy fixture covers equal-priority and higher-priority events, blocked sight, quiet sound, direct sound, FOV, and the separate radius and sense limits. The staged Pit --follow-alert fixture limits the follower's vision to one unit and points the player's E-11 away from it, excluding a blade defense or a direct hit as the acquisition path. It checks ignored gunfire, expiry before re-enabling alerts, acquisition on the next shot, and the two retail delays. Player muzzle events and NPC thrown-blade danger have producers. The latter's ceiling-drop outcome, missile flight, impact and other alert producers, exceptional transparent-brush traces, and save/load with an unexpired event still require qualification.

The JKX save layout now includes the bounded level alert list and its event IDs. The existing Pit --gloat-save check passed across a victory reload. This change requires a fresh start for saves from the previous JKX layout.

Staged Pit also passes --follow-alert-save. One E-11 shot was saved while the follower ignored alerts. After 450 ms the follower heard nothing. Reloading and enabling hearing after 16 ms acquired player1 from event 0 at game time 2256 ms, with attackDelay 3204. Reloading the same save and leaving hearing disabled for 400 ms again yielded no enemy or event ID. The shot fired once across all three paths.

The player and NPC thrown-saber paths now use the same Outcast danger draw at the traced flight position. In staged Pit --ambush-danger the player threw past a ceiling-clinging allied Luke. The ally cannot satisfy Jedi_CheckAmbushPlayer by spotting a member of his team. The trace twice recorded danger event 6, owner player1, at 3552 ms, and BOTH_CEILING_DROP started on that tick. The attack delay was 998 ms and Luke retained 250 health. This verifies a throw triggering Jedi_CheckDanger without a damage reaction or an assigned enemy. The same-team owner requirement follows AI_Jedi.cpp. The fixture only qualifies the player's thrown blade as the producer.

Outcast G_RunMissile submits a sight event throughout a bolt's flight. G_MissileImpacted adds a suspicious sound within 256 units and discovered sight within 512. The JKX bolt subclass now submits those events from its simulation and collision paths. Its non-splash bolts also have the retail one-in-eleven chance of a danger sight within 48 units.

In staged Pit, --follow-bolt positioned the fighter outside muzzle range for its configured senses. Hearing was one unit. The follower acquired the distant player through sight event 7 at (818.8, -1223.2, 23), before impact. --follow-impact limited sight to one unit; a separate E-11 shot into the floor gave sound event 7 at (758.5, -1224, -30.5), matching the collision trace. --follow-npc-bolt used a stormtrooper firing an actual E-11 across Luke's view. Luke acquired the stormtrooper from sight event 15 at (837.4, -1226.3, 17.3) before collision. None of the three acquisitions used the saber bolt-parry alert. The single-shot save/expiry fixture still passed. These checks cover the E-11 paths. Splash danger, sticky missiles and other JK2 projectile classes remain open.

Outcast's sticky-missile branch in `g_missile.cpp` reports two discovered alerts at the point of attachment. Four isolated staged Pit runs of `--follow-charge` tested hearing and sight independently. A Reborn following a leader acquired the player on trip-mine attachment at (797.6, -1220, -28.8), with sound radius 100 and sight radius 400. A DetPack attached at (793.8, -1220, -28.8), with sound radius 128 and sight radius 256. Each listener began without an enemy and acquired the thrower through the logged attachment event. The sight fixture places the leader ahead of the follower so its field of view includes the landing site. These runs cover attachment; remote detonation and explosive flight remain unqualified.

A medium walkway run exposed a missing trace outcome for Tavion's lower guard at 10400 ms. The staged rerun reproduced the same request and recorded a scripted-animation rejection. Her torso was still playing BOTH_SABERTHROW1STOP with an expected end of 10408 ms. All 155 clip requests in this rerun had an outcome. StartPhase now records every rejection reason. The battle harness also reports health, last movement goals, elevation and last damaging contact on timeout.

Outcast WP_SaberCatch restores the held weapon without starting a recovery animation. Its anims.h identifies BOTH_SABERTHROW1STOP as a Desann cinematic clip. JKX now releases its saber-pull animation on catch and returns to ready. In medium Pit walkway trial 1, Luke threw at 1680 ms, caught at 2336 ms, started BOTH_A1_TR_BL at 3856 ms and later hit Tavion. The native battle harness checks the actual sampled poses for the cinematic clip and offers --require-catch to require this branch. In a separate trial, moving flight guidance onto the torso alone allowed a Grip counter to replace Luke's flight state before catch. Flight is still tied to the tactic; independently tracking a thrown saber during other Force actions remains open.

NPC saber flight now has its own saved launch time. Outcast tracks the thrown blade independently via saberInFlight in wp_saber.cpp and uses a torso guiding pose in bg_pmove.cpp. In staged medium Pit walkway trial 1, Luke threw at 1680 ms. With Tavion's ordinary Grip he caught at 2368 ms while BOTH_CHOKE3 was still on his torso. The fight reached death; the optional assertion requiring Luke himself to cast another power correctly failed in that run. The controlled --require-force-during-throw case sets Tavion's Grip to rank one. Luke repelled her with Push at 1920 ms and caught at 2528 ms. That fight reached death with 29 clip requests accounted for and six ordinary cuts reaching their ends. The clock for the flight and the timer for the concurrent action survive independently in JKX save layout 0x4a4b580b. Start fresh for old JKX saves. The gloat-save reload fixture passed; a reload while the saber is airborne has not yet been qualified.

The staged Pit --native-only --battle walkway --reload-throw fixture saved after Luke threw at 1680 ms and repelled rank-one Grip with Push at 1920 ms. Both uninterrupted play and reload produced exactly one catch at 2528 ms. The first held-blade sample at 2544 ms matched in move, torso and leg pose, blade base and tip. Luke retained 250 health and Tavion 375 in both runs. The save and load used the isolated profile.

Jedi_CombatDistance compares integer predicted enemy reach with the commanded saber distance while the blade is away. The lower side requests retreat. The higher side requests advance only above 100 units. Equality holds. JKX now evaluates these choices ahead of ordinary aggression, taunts and lock-winner footwork, then applies the existing movement timers. WP_SaberLaunch sets the commanded radius to 256 or 400 by rank. On return the command shrinks by 25 per update and is bounded by the distance to the hand.

In the staged reload fixture Luke requested retreat at 1680, 1776 and 1888 ms (reach 234, command 400) and advance at 2528 ms (reach 449, command zero). In all four samples the movement timers yielded a final forward direction of zero. This verifies requests and deliberate holds, with identical return requests after load. The native combat-policy test also covers equality and the strict 100-unit advance threshold. Rank-three target selection can replace the launch distance with the distance from hand to target in Outcast. JKX's outbound target selection and collision-driven distance adjustments still need that work.

Jedi battle taunts follow Outcast's Jedi_BattleTaunt decision inside Jedi_CombatIdle. The native fixture checks strict speaker and team deadlines, the one-in-four draw, the trainee's silence and the commander's fixed training event. Generic AI chatter previously offered a taunt independently of that decision. The staged Pit bridge trace recorded Tavion choosing event 1 at 19,440 ms, a 2,716 ms sound, a Jedi-team deadline of 25,440 ms and her next chatter eligibility at 26,663 ms. The converted Luke and Tavion taunt cues each contain one sample. Playback of distinct variants on other actors and the separate chase, lost, Grip and hit-gloat speech branches remain open.

Jedi pursuit speech now follows the two distinct Outcast branches in Jedi_CombatDistance and Jedi_Combat. Above 384 predicted units the chase roll can consume a three-second team and speaker cooldown even with no line of sight. Below 384 units a successful hunt can instead announce a lost enemy; seeing the target leaves the cooldown available. Native decision fixtures exercise both visibility outcomes and the threshold. Numbered voice events select the corresponding sample of the native voice shader and use its first sample for missing variants. On staged medium walkway trial 1, Luke requested taunt 2 (4,101 ms) and Tavion requested taunt 3 (2,716 ms), using their single-sample cues. Luke died and five pursuit jumps were accepted. This fight produced neither a pursuit speech event nor a paired grounded sample of the ledge. Chase/lost audio delivery therefore remains unverified in ordinary gameplay.

Outcast updates the taunt in Jedi_CombatDistance after a blocked approach has had its chance to return. At integer predicted reach <=64 it presses attack and reignites the held blade. At greater reach it can reignite during the final <2000 ms of BOTH_GESTURE1 without cancelling the taunt. JKX now evaluates this on decision ticks and keeps blade extension/retraction from replacing a playing gesture. The native fixture distinguishes reach 64/65, remaining time 1999/2000 and the torso clip. In the controlled staged Pit near-placement run (--taunt-approach), Luke started with a lowered blade and a running taunt timer. At 176 ms with predicted reach 15 he ignited, requested CUT, and started BOTH_S1_S1__L on the same tick. The greater-distance gesture case is fixture-verified only. In ordinary bridge trial 2 Luke was 80 units below Tavion at 624 ms, struck her at 1536 ms, and later died.

Saber lock release now supplies the Jedi pursuit decision with the retail loser pain deadline (end of the release pose +500 ms) and the initiating NPC's advantage after a draw or victory. A stalemate leaves both without an advantage. Jedi_CombatDistance expires both strafe orders while pressing this advantage, independently of the subsequent directional debounce. Lock pressure now reads the same NPC rank as pursuit and defense. The separate parser formerly interpreted the authored ltjg and ltcomm values as civilian.

The staged easy Pit lock fixture produced all three results. Two civilian pairs held frame 22 for 9,504 ms and released with a stalemate and a draw. A third Jedi approached the locked opponent, retreated and started no cut before release. In the draw the second duelist's pose ended at 11,708 ms and its pain deadline was 12,208 ms. The authored Reborn fencer won against a civilian 4,032 ms after entry. The loser's pose ended at 6,236 ms with a 6,736 ms deadline. The winner received the advantage in both cases. Post-release path choice, pain/pushed voice selection and conditional finishing moves are separate checks.

The easy Pit fencer fixture now samples both physical origins and health during the ranked contest. After the victory release clip ended at 6,186 ms, the fencer held position at predicted reach -47.75 and entered BOTH_S1_S1__R at 6,192 ms. It requested the lock-advantage attack at 6,304 ms without restarting that clip. When the opponent withdrew, the fencer requested advance at 6,400 ms and entered the actual cut BOTH_A1__R__L at 6,448 ms. From 6,368 to 6,880 ms the winner displaced 57.8 horizontal units along the initial direction toward the opponent, whose health fell from 40 to 9. This verifies close-range holding and subsequent pursuit in this encounter; it does not quantify footwork for other release poses or ranks.

Outcast selects the Grip taunt before the power is executed in both Jedi_CombatDistance Grip branches. A due chatter timer and expired speaker and Jedi-team deadlines allow one numbered event. Its three deadlines advance by 3,000 ms even when the cast or audio is declined. The native fixture checks equality and random draws. In ordinary staged walkway trial 1 Tavion selected event 3 at 32,336 ms; the sound ran for 2,716 ms, the cooldown ended at 35,336 ms, and weaponBusy prevented the cast. In the controlled Desann rank-two ranged fight, event 1 at 8,304 ms accompanied a successful cast, but produced zero sound duration. His staged actor names a desann voice profile with no matching converted voice declaration. Across this encounter the Grip fixture observed 415 held samples and two releases. The optional concurrent-throw check on a separate walkway fight did not exercise a Force action during flight and failed its coverage gate.

Desann and Reborn now resolve retail voice directories through jkxQ3Convert jk2-jedi-voices. The Pit actor publisher stages the bundle for either family; --voices-only publishes it without converting models or maps. The four profiles reference 137 distinct decoded samples (Desann 36, Reborn1 36, Reborn2 33, Reborn3 32). All WAVs opened with nonzero frames. Repeat staging changed zero files. In the staged ranged Pit --npc-grip 2 --require-grip-voice check, Desann selected taunt3 at 20,656 ms before starting Grip, and the reported playback length of 2,011 ms matched the staged sample to within 1 ms. Reborn and Reborn fencer also produced their respective battle calls in Pit. The boss profile is asset-verified only. Enabling voices consumes random draws for variants and cooldowns: the uncontrolled lock check produced two stalemates instead of exercising its draw branch. The lock-outcome fixture now explicitly silences its three test participants and again verifies the stalemate, draw, victory and post-lock movement. Ordinary battles retain voice playback.

### Jedi hit reactions and Pit re-engagement

Outcast's `Jedi_CombatTimersUpdate` can trigger a gloat after a completed enemy hit reduces aggression. It rolls the one-in-four chance before testing the speaker and team deadlines, then checks that the pain deadline passed more than a second ago. A successful decision selects one of three retail lines and reserves speech for three seconds. JKX now follows that order. The combat-policy fixture covers the exact deadline boundaries and random draws. Refreshing the staged Desann and Reborn voice profiles added ten retail samples and updated two declarations. In the second medium Pit bridge trial against Luke, Desann selected gloat 3 at 12,336 ms. Playback reported 2,011 ms, matching his decoded retail WAV.

On the staged revision immediately preceding this speech change, all six medium Luke–Tavion fights (three bridge, three walkway) reached a death. All bridge trials observed Luke 80 units below Tavion at 624 ms. Their next damaging exchanges were at 7,808, 1,536 and 27,232 ms respectively. Across the six traces, 166 ordinary cuts with observed successors reached their end and eight were replaced early with a recorded cause. The ordinary walkway runs did not sample the paired grounded drop.

The controlled walkway follow-up at trial 2 recorded Tavion grounded 80 units below Luke at 17,104 ms after they traded hits. Luke landed the next damaging saber contact at 19,680 ms. The fight ended with Tavion defeated and all 34 ordinary cuts with a successor reaching their recorded end. In trial 1 the duel ended before the placement script ran.

After a hostile Jedi shuts down their saber over a defeated opponent, Outcast selects one of three victory events before checking whether speech is available. Common victory events obey the no-combat-talk flag. The separate Jedi taunt, chase, lost and gloat events lie outside the two ranges suppressed by that flag in `NPC_sounds.cpp`. In the staged Pit corpse-approach check, Tavion played victory2 at 8,608 ms for 2,560 ms, the duration of her retail sample. Her speech deadline was 11,608 ms.

### Aggression against an opponent with a ranged weapon

Outcast's `Jedi_CombatTimersUpdate` independently increases aggression when a ranged opponent's attack deadline has passed and when predicted saber reach is below 256 units. At the exact deadline, the time condition remains false. `NPC_combat.cpp` sets the NPC deadline from the weapon, fire mode and difficulty. JKX now records it after an NPC fires and reads the equipped weapon when evaluating the opponent. Ordinary player weapon fire in Outcast does not write the NPC shot deadline.

The Release combat-policy fixture checks all eight eligible weapons at the distance and time boundaries, and the existing saber-on and saber-off responses. The initial fixed-height, static fixture left the Reborn unsupported and was discarded. The staged medium Pit fixture now sweeps each actor's hull down, gives it a settling interval and checks the Reborn's ground contact. He moved from X 820 to 804.7 on a level surface at Z -31.75, and the capture shows both boots at the floor. Against a player holding an E-11 at 59 units of predicted reach he gained two aggression points. Against a stormtrooper that fired, he gained one at 2,592 and 2,880 ms with a deadline of 3,278 ms, then two at 4,080 ms.

### Jedi resistance to Mind Trick

In Outcast, `ForceTelepathy` spends 20 Force and plays the caster's torso gesture on an opposing saber wielder. The target keeps its allegiance and receives no confusion timer. `NPC_Jedi_PlayConfusionSound` selects a confusion line for Tavion and Desann. Other Jedi randomly taunt or gloat. The authored `SET_NO_MINDTRICK` flag suppresses the target reaction while the cast still costs energy.

The staged rank-three Pit fixture used player impulse 58 on each grounded actor, first with the ICARUS flag enabled, then cleared. On both casts the player went from 100 to 80 and requested BOTH_MINDTRICK1. Every target retained zero mind-trick owner and duration. The protected casts had no reaction. After release Tavion played confuse3 (1,933 ms), Desann played confuse3 (1,724 ms) and Reborn played taunt1 (1,436 ms). A separate Reborn run selected gloat3 (2,951 ms).

### Jedi Grip request and release

Outcast's Jedi_CombatDistance clears an interrupted Grip request on the next eligible decision and draws a new attackDelay of 0–1,000 ms. Rank-two and rank-three held input renews the power for 100 ms at a time. In staged Pit tests, Desann's rank-one Grip was repelled at 4,672 ms. His decision cleared the request at 4,784 ms and set attackDelay to 5,068 ms. Rank two and three each completed a hold and release, with measured rises of 39.27 and 20.53 units. These checks cover rejection, hold and release. Evasion during an active Grip remains open.

Outcast ForceGrip starts BOTH_FORCEGRIP_HOLD on the torso. Using a full-body scripted animation had also prevented JKX from running its Jedi decision tick. The caster now keeps its leg channel and evaluates incoming saber motion during a high-rank hold. An accepted block can relinquish the victim without replacing the new guard animation. In the staged medium Pit tests, rank one was repelled and ranks two and three lifted and released Luke. The fixture requires Desann to keep deciding without requesting a melee attack during sustained holds, and rejects any sample that copies the Grip torso onto idle or moving legs. The first implementation failed that pose check when the SDK synchronized idle legs. The JK2 library pose now uses the native prevent_idle_override flag. These passive-target trials qualify uninterrupted holds. A live incoming blade interrupting the caster remains to be demonstrated.

### Rank-three NPC saber throw targeting and spacing

Outcast WP_SaberFindEnemy rates candidates from the flying saber using distance and facing. The designated enemy seeds the search and receives the close-range visibility exception. Additional actors must pass PVS and line of sight. An outbound throw that acquires a target sets saberEntityDist to the right-hand joint's distance from the actor origin. Jedi_CombatDistance consumes that value on its next decision. The staged medium ranged Pit fight with Desann (trial 2) observed four such decisions. At 464 ms Desann measured 282.80 units to Luke. At 480 ms his predicted reach was 186 and he requested retreat against 282.80. Luke died in that fight. Ordinary walkway trial 1 also reached a death but produced no homing sample. The optional --require-throw-tracking gate checks hand and target coordinates and the distance consumed by footwork. The fixed-time walkway reload fixture did not exercise a throw in its save window on this build. Mid-flight restore on this revision, alternate target selection, and returning-wall contacts still require qualification.

Outcast WP_SaberImpact measures from the right hand to the impact before sweeping the hilt ten units along the wall normal. It sets the distance command to the excess over 50 units, then ordinary return logic reduces it by up to 25. In staged medium Pit, the ranged Desann trial 2 with --return-wall inserted a solid behind his outbound throw. On return his saber hit the named panel at hand distances 131.76, 55.80 and 22.27, produced impact commands 81.76, 5.80 and zero, and cleared ten units each time. Desann caught it at 1,072 ms. A later world impact at 13,664 ms produced 25.15, followed by a spacing decision with desired distance 0.15 at 13,680 ms. Both controlled and ordinary ranged fights reached a death. This check covers impacts against solids; bounce exhaustion, dropped flight and the existing forced catch timeout remain distinct from the measured spacing behavior.

### Jedi pushed speech after zero-damage pain

NPC_Jedi_Pain draws one of three pushed events for a living actor after generic pain handles a zero-damage reaction. NPC_sounds.cpp excludes those event numbers from both scripted talk-suppression ranges and checks the individual speaker deadline. In staged medium Pit, Luke jumped off Tavion at 368 ms with combat talk disabled and her voice deadline clear. Tavion played pushed2 for 626 ms and set her next speech deadline to 2,368 ms. With the speaker deadline set to 100,000 ms, the same landing at 400 ms selected a variant and suppressed playback. The ready and busy tests each ran through a death. This exercises the actor landing path into Pain.

NPC saber catches now check the retail 16-unit hand radius, the body-axis-to-wrist solid trace at hand height, and broken parry. Elapsed flight time alone no longer equips the saber. The staged medium Pit ranged Desann trial 2 with --wrist-wall placed a solid at the caster during return. At 1,024 ms his wrist was 13.66 units from the hilt, the trace started inside solid, and he kept the saber in flight. At 1,040 ms the moving arm had a clear trace at 10.49 units and Desann caught it. The fight ended with Luke defeated. The fixture also exposed an obsolete test assumption after physical knockdown: a confirmed landing interrupted a windup, then the next back attack began after the getup. The chain check now records the observed knockdown as that move boundary. This fixture does not exercise a stationary dropped hilt or its five-second NPC recovery.

Outcast Jedi_Ambush ignites the blade and requests one numbered anger line on the ceiling-drop tick. NPC_Jedi_Pain has its own release path. In staged Pit the assigned-enemy Reborn requested anger at 1,536 ms, played 1,488 ms of audio and set his personal speech deadline to 2,536 ms. The fixture holds the generic team acquisition voice on cooldown to distinguish the two calls. Luke released from a friendly thrown-saber danger alert at 3,296 ms and requested anger on that tick; his staged cue produced zero audio duration. The damage-only Reborn dropped from 40 to 20 health without requesting ambush anger.

Dropped-hilt source audit: WP_SaberLose is active. A knockaway can disarm the attacking NPC below defense rank two. A broken guard uses a separate one-in-three draw against the defender below that rank, with the NPC/realistic-combat gate evaluated on the attacker. Lock finishers can disarm the loser. WP_SaberImpact also drops a thrown hilt on contact with a living Luke, Desann or Tavion, providing a direct test case independent of the lock and guard rolls. The five-second NPC fallback is measured from settlement, not launch. These disarm/retrieval cases remain open.

### Boss impacts and dropped-hilt recovery

In Outcast WP_SaberImpact a living Luke, Tavion or Desann can slap down the hilt. WP_SaberLaunch sets its collision bounds to ±3 units. G_BounceMissile reflects the falling velocity at impact time, halves it and settles on a floor with normal Z above 0.7 and outgoing vertical speed below 40. The native NPC flight path now uses these bounds and rules. The dropped hilt travels unlit. A stationary hilt can become a pursuit goal, and an eligible pull checks the full hilt hull to the right hand. The automatic catch becomes eligible strictly more than five seconds after settlement.

Staged medium Pit ranged trial 2, Desann vs Luke: --hilt-recovery clear recorded slap at 736 ms, settlement at 1,616, pull at 1,632 and wrist catch at 1,840. With --hilt-recovery blocked, a test solid enclosed the settled hilt. The slap was at 720, settlement at 1,600 and automatic recovery at 6,608, with no intervening pull. Neither run emitted a held-blade pose or reignition during the loss. Both battles ended in Luke's death. In the separate wall checks Desann rejected 36 obstructed wrist checks before catching and his returning hilt hit the midpoint panel five times, with ten units of clearance each time. The wrist check used a 15-second observation window and ended with both actors alive. Repeated wall impacts exhausting the bounce budget, handheld disarms on broken guards and lock finishes, and persistence across a mid-drop reload remain open.

Staged Pit mid-drop save/restore now has an event-driven check (--battle ranged --opponent desann --trial 2 --hilt-recovery reload). Luke remains passive and Desann retains his ranged throw while competing powers and pursuit are disabled in this fixture. The test waits for Luke to knock the real thrown hilt down, saves while it is falling, then compares the uninterrupted and restored trajectories. Test setup is compiled from the temporary Pit map script because idProgram::Restore recompiles saved script filenames and transient console source has no backing file. In two independent runs every sampled game timestamp, position and velocity matched across the reload (50 and 48 samples respectively). Settlement/pull/catch times were 3152/3168/3344 ms and 1712/1728/2000 ms. Each replay caught once and neither repeated the original impact. This covers the falling hilt; saving during a guided outbound throw with concurrent Grip remains a separate case.

Outcast WP_SaberReturn arms 300 bounces. WP_SaberImpact consumes one per solid impact, checks exhaustion, then deducts another 25 when the hilt and the hand are outside each other's potential visibility set. Its nonzero-count guard also applies on the next impact. JKX now follows this order and hands an exhausted hilt to dropped-saber physics before applying the ordinary wall clearance. The staged medium Pit --return-wall --exhaust-return fixture observed 299 remaining on Desann's first visible panel impact at 1696 ms, set the budget to two, and observed one at 1712 ms. The next real impact dropped the hilt at 1728 ms. It settled at 2208, was pulled at 2224 and caught at 2368. Luke died later in the fight. This directly tests the visible-wall boundaries and recovery. An actual impact outside the owner's PVS and a full uninterrupted sequence of 300 wall contacts remain unmeasured.

### Pit fight qualification at 194487fc5

Staged JKX, medium difficulty, one visible nonactivating 1080p window and the shared isolated Pit profile. Each ordinary fight ran to death with the five-minute game-time ceiling. Luke started 80 units below Tavion at 624 ms in all three bridge trials. Luke landed the first subsequent hit at 3,904, 1,536 and 13,520 ms respectively.

| Placement / trial | Defeated | Killing hit (game ms) | Cuts finishing / interrupted | Accepted pursuit / evasive jumps |
| --- | --- | ---: | ---: | ---: |
| Bridge 1 | Tavion | 33408 | 51 / 3 | 4 / 10 |
| Bridge 2 | Luke | 31072 | 49 / 0 | 5 / 9 |
| Bridge 3 | Luke | 25728 | 28 / 0 | 4 / 3 |
| Walkway 1 | Tavion | 32112 | 46 / 4 | 5 / 5 |
| Walkway 2 | Luke | 20848 | 17 / 2 | 2 / 3 |
| Walkway 3 | Tavion | 35936 | 45 / 4 | 7 / 5 |

Across 249 ordinary cuts with an observed successor, 236 reached their deadline. Ten transitioned early on blade contact and three on a jump attack. Every clip request in these six traces had a recorded acceptance or rejection. The ordinary walkway trials did not sample the original grounded reverse separation. In a separate --walkway-edge --separate-after-trade trial, both fighters dealt damage before the fixture separated them. At 25,888 ms Tavion was grounded 80 units below Luke. Luke next hit her at 45,040 ms and Tavion eventually killed him. Recovery took 19,152 ms in this run. Timing equivalence with Outcast remains open.

The standard authored-start player input ran nine intervals without a damaging hit. The additional --from-spawn --engage-tavion fixture aims the player's forward and strafing attack inputs at the moving opponent. It requires shared-resolver damage in both directions, using the authored spawn and loadout. In the first aimed exchange Tavion hit the player at 9,696 ms, the player hit her at 10,448 ms, both bound contact-response moves and Tavion landed the killing blow at 11,520 ms.

Source review found another outstanding decision difference. The ranged Force Pull branch of Jedi_CombatDistance sets the duck timer to three times predicted reach and makes a separate random draw for attack input after requesting ForceThrow. The current TryForcePower selects and applies Pull but omits those two requests. These fight results do not qualify that branch.
The aimed exchange did not reproduce reciprocal hits consistently. One repeat produced no contacts. In the repeat with periodic jump input, Tavion landed four hits (34, 34, 23 and 49 damage) and the player landed none. The reciprocal-damage gate failed. Player exchange qualification remains open.

### Ranged Jedi Force Pull follow-up

Outcast Jedi_CombatDistance sets the duck deadline after attempting Pull and draws once for attack, even when ForceThrow cannot activate. WP_ForcePowerAvailable checks energy; knowing the power is a separate activation check. The JKX decision now forwards that attack input through the same arbitration as other distance decisions. The controlled ranged Pit fixture uses Desann and a passive Luke, with other ranged powers disabled. At rank three, Desann requested a 558 ms duck at reach 186 with attack released, and a 342 ms duck at reach 114 with attack pressed. Both casts started. Rank zero also produced duck and attack decisions while activation failed. The fixture checks every deadline and follows each pressed input through the final decision on the same tick. These checks cover the decision and native activation; physical crouch clearance, shot impact and a mid-Pull save were not measured.

### Pursuit speech and chase-disabled Jedi movement

Retail Jedi_Attack clears forward and lateral input after Jedi_Combat when SCF_CHASE_ENEMIES is off. The native pursuit path honored the flag, but a duel strafe still installed a position goal. Desann moved from (860, -1092) to (504.84, -1328.02) during a controlled ranged encounter with a passive Luke. JKX now clears the horizontal command and cancels duel-owned movement after the decision, preserving speech and attack selection. This change covers horizontal combat orders; special-attack impulses and the retail jump-charge cancellation need a separate check.

Staged Pit --battle ranged --chase-voice --trial 2 ran both Desann and Reborn at medium difficulty. Every sampled horizontal position stayed within half a unit of spawn. Desann at 441 predicted units requested jchase3, played its 2481 ms sample and set both deadlines three seconds ahead. Reborn at 444 requested variant three; his retail voice set has only two numbered samples. The 966 ms playback matches jchase1, the missing-variant fallback. The saved reverse-ledge fight also supplies the previously missing lost-enemy evidence: at 26208 ms Tavion hunted at predicted reach 33, selected jlost3, played 1280 ms (matching the staged WAV) and set the deadline to 29208 ms. Chase was tested with controlled spacing, lost speech during gameplay after a controlled separation.
The ordinary chase-enabled Reborn bridge trial 2 also ran to death. Reborn moved along the upper floor, descended to the lower floor, hit Luke at 12512 ms and took the killing hit at 22192 ms. This qualifies that specific placement for combat. The earlier report of a visually embedded Reborn at another placement remains unresolved.

### Follower jump facing and blocked destinations

Outcast NPC_BSJedi_FollowLeader calls Jedi_Jumping on the current goal before choosing a fresh jump. JKX previously stopped updating the desired facing once the jump animation owned the actor. The follower now turns toward the current leader position on each decision while forceJumpChasing is active. The retail blocked-destination fallback also clears the jump retry deadline and tries the stored point when vertical separation exceeds 64 units in either direction. JKX uses the attempted leader origin recorded by MoveToEntity and the native blocked flag. Passing a point leaves the normal destination support and arc tests active. A native decision fixture checks both sides of the 64-unit boundary and rejects unblocked movement and unrelated goals. Execution of a jump via this alternate branch during ordinary following remains unverified.

In staged medium Pit, --follow-turn moved the guide sideways immediately after Luke took off without an enemy. On consecutive decision ticks Luke's desired yaw tracked the new bearing; his body yaw moved from -120.65 to -164.20 degrees during the jump. He settled at -31.75 from -111.57, on the guide's storey. The stationary-guide ledge also passed and no-acrobatics kept Luke on the lower floor. The separate rim case still hit the player's side and landed below. These tests establish moving-leader yaw tracking and the two ledge outcomes; the rim case still needs a matched Outcast encounter.

### Alternate targets for an NPC's thrown saber

WP_SaberFindEnemy rates other visible enemies from the outbound hilt while the designated enemy seeds the search. Retail G_ClearLOS checks SPOT_ORIGIN then SPOT_HEAD_LEAN. JKX previously checked only the head, and used the native feet origin for range and rating. The client origin for a normal Outcast character is 24 units above the hull bottom (DEFAULT_MINS_2). The native Jedi now uses that reference for range, rating and the target point halfway from that origin to the hull top. The PVS and distance checks still apply.

In staged medium Pit, four --throw-alternate cases introduced a second passive Luke after Desann's rank-three saber was already tracking the original Luke. At 496 ms Desann still designated the original Luke in all four runs. The saber selected the alternate when both sight traces passed, when only the origin passed and when only the head passed. With both blocked it kept the original target. Each fixture checks the actual visibility pair and target on the same simulation tick. The obstruction supplies both solid and opaque contents; in Q4 collision alone does not block an AI visibility trace. These are controlled ten-second homing checks, not full fights.

The mid-drop reload fixture matched 23 position and velocity samples. Both paths settled at 1280 ms, pulled at 1296 and caught at 1760. A new throw began at 2464 ms uninterrupted and 1968 ms after restore. The comparison now delimits the saved hilt at the next independent launch and still rejects any duplicate impact, pull or catch within its lifetime. The post-catch decision timing difference remains open. Retail's separate allowance for tracing through glass and its distance-dependent flight speed have not been qualified here.
In the ordinary medium ranged Desann–Luke trial 2, six outbound footwork decisions consumed the preceding homing distance. Both actors caught their sabers; Desann defeated Luke at 27360 ms. All 170 animation requests had an outcome.

### NPC saber flight speed and held disarm decisions

Outcast's `Jedi_Attack` checks `painDebounceTime` independently of the torso override timer cleared on a catch. `NPC_ChoosePainAnimation` sets the deadline with `PM_AnimLength`, counting all frames. Both retail humanoid saber pain clips have 19 frames at 20 fps. The Q4 pose spans 900 ms between its first and last frames, but the decision delay lasts 950 ms. In a fresh near-placement Pit fight Reborn entered `BOTH_PAIN2` at 9312 ms, with deadline 10262 ms, and took the pain-facing decision at 9360 ms. Luke defeated Reborn before the end of the test. This run verifies the corrected deadline, not a new disarm.

In the staged Pit near-placement fight, Luke disarmed Reborn at 13824 ms. Pain replaced Reborn's broken guard that tick. At 13840 ms the falling hilt was 4.25 units from the hand, the clearance trace was unobstructed, and the current move had left broken parry. Reborn caught the hilt without a pull before the 14724 ms pain deadline. Outcast's `WP_SaberDrop` immediately marks a dropped hilt returning. `WP_SaberThrow` checks a 16-unit hand radius and clearance before running flight or considering attack input, and `WP_SaberCatch` checks health and broken guard. The Pit fixture distinguishes this passive catch from a deliberate pull during pain. Outcast then requests `TORSO_HANDRETRACT1` with torso override. The installed humanoid animation table has no such clip, and `PM_SetAnimFinal` skips the channel when `PM_HasAnimation` fails. JKX retained the same `BOTH_PAIN2` start time in the first post-catch sample at 13856 ms. Outcast clears the overridden torso timer before testing clip availability, so this comparison establishes the visible catch pose only, not eligibility for the next move.

Outcast WP_RunSaber uses 500 units per second on return and at ordinary outbound range. It recalculates approach speed for a steered throw; a rank-one outbound throw retains its launch velocity. JKX now also uses the current flight speed when an impact releases a hilt into dropped physics. The medium Pit ranged Desann–Luke trial 2 checked actual displacement on 30 ordinary outbound steps, 13 approach steps and 25 return steps. Six footwork decisions used the preceding homing distance, and the encounter ended with Luke's death. The rank-three flight and recovery were observed in game. Rank-one launch speed retention and the untracked near-goal formula have no corresponding ordinary fight observation yet.

The next held-blade decision depends on the kind of contact. In wp_saber.cpp a weak attacker can lose the hilt on a defender's knockaway, whereas a broken guard has a separate one-in-three disarm test for the defender. The latter tests the attacking actor's player/NPC identity. JKX DecideGuards currently records ordinary blocking and carry-through but does not distinguish that knockaway on the defending side. Wiring disarm directly to every bounced swing would select the wrong victims.

### Retail saber skill on Pit's named duelists

WP_InitForcePowers explicitly gives Luke, Tavion and Desann rank three in both saber offense and defense. The converted NPC declarations omitted both keys; the lock resolver consequently read offense one and defense zero. The player_pit declaration in Tavion's file had separate player values. A definition-only refresh with the rebuilt converter verified both rank-three keys on each of the three named NPC entityDefs.

### NPC knockaway, attacker recoil and a released hilt

On an actual interception after lock selection, an ordinary weak or medium cut against a ready or parrying master can now select the directional LS_K1 knockaway and the attacker's LS_V1 broken parry together. The defender rolls against the current style; Tavion style five is excluded by WP_SaberApplyDamage. A low-defense NPC losing that exchange can release the hilt from its right hand with the directional velocity from PM_VelocityForBlockedMove. The native fixture covers cut power, guard state, style and defense boundaries. Both families of broken parry now feed Jedi aggression and prevent premature hilt retrieval.

With the refreshed master ranks, medium trial one finished through death on the bridge (Luke hit Tavion at 3904 ms) and walkway. The traces accounted for all 208 and 210 AI animation requests respectively. The ordinary near placement with Reborn also ran through death. These ordinary runs did not demonstrate a disarm.

In the increased-health near fixture Luke knocked away Reborn's overhead cut at 40448 ms. Both models bound their reaction on that tick. The hilt left Reborn's hand with velocity (294.34, 475.25, -250) and settled at 41008. His recoil clip ended at 41248, but the fight still reported that move past 54016. UpdatePhase had suppressed all held-move completion during flight. The fix lets the shared controller finish a broken parry while the saber is loose. A subsequent 90-second trial did not produce the prerequisite knockaway. Defender disarm on a broken guard and lock-finisher disarm are separate branches.

The post-fix trial-three increased-health encounter sampled the complete sequence. Luke and Reborn bound their contact clips at 6304 ms; the hilt settled at 6848, Reborn finished recoil and pulled at 7408, and he caught it at 7504. The fixture required the expected reaction on each actor, the recoil deadline and the ordered recovery. It stopped on that observation. Eleven ordinary cuts reached their deadlines and the one early replacement had a recorded cause.

### Winning pressure in a saber lock

PM_SaberLocked tests timeout before consuming attack input, and a tap reaching the end of an animation wins immediately. JKX previously summed both actors' taps, allowing a reply to cancel a winning tap. The shared resolver now steps the first and second participant in stable entity order, stopping on victory and passing the remaining frame distance to the partner's own clip. The native fixture checks both directions and different clip lengths. A controlled medium Pit Luke–Reborn lock ended at 3248 ms with Luke's strength-six tap. Reloading mid-lock reproduced every sampled frame and the same winner, frame and strength. The broader save-and-contact fixture did not sample two qualifying body hits on one subsequent swing in its observation window; its mid-contact check remains unverified on this build.

### NPC saber-lock victory finishers

PM_SaberLockBreak can end a victory over an eligible NPC with an upward disarm or a lethal right-hand strike. The winning tap supplies the strength. Outcast tests offense, actor class and health before the hand and disarm rolls. The native sweep fixture checks the draw bounds and decision thresholds. A BF2 finisher uses BOTH_D1_TL___ and LS_D1_TL. A hand strike reserves the winner's weapon for 500 ms beyond the release clip. The added deadline is saved in JKX layout 0x4a4b580c.

In staged medium Pit, Luke finished Reborn at 3248 ms. The native death path selected BOTH_RIGHTHANDCHOPPEDOFF and health fell from 40 to -10. With five initial random draws, Luke instead disarmed Reborn at 3360 ms. The hilt left the right hand at velocity (0, 0, 350) and Reborn retained 40 health. Each controlled lock reproduced every sampled contest frame, the winning tap, and exactly one identical finisher after reloading mid-lock. The disarm hilt was inside Reborn's bounds and was caught on the next tick. Retail permits automatic pull inside the owner bounds; the exact timing of this catch has no matched retail observation. These fixtures establish NPC victim outcomes. Detached hand geometry and execution against a low-health human player remain open.

### Jedi Force Push during a saber lock

AI_Jedi.cpp checks for rank-three Push with strictly less than five seconds remaining before rolling an attack tap. The one-in-eleven Push choice consumes the decision. On the other branch the attack roll is consumed even while the button is held. JKX now obtains this choice from jkxJedi. The paired controller releases both participants before the Force action and records the caster, opponent, remaining time and cast result. The NPC push/pull cooldown is 200 ms, as in ForceThrow. The native fixture exercises the exact five-second boundary, insufficient rank, successful Push and held-button inaction with their random draws.

In an isolated Pit lock on easy, both actors had civilian rank to keep the pressure contest open. Reborn had rank-three Push. At 6944 ms, with 4736 ms remaining, Reborn cast Push against Luke. The mid-lock reload reproduced the contest frames and cast tick. Both attacked again on each path. This is a controlled decision and execution check. In the ordinary medium bridge trial 2, Luke began 80 units below Tavion at 624 ms and hit her at 1536 ms. Tavion eventually killed Luke. The run recorded five accepted pursuit jumps and nine accepted evasion jumps, and all 201 animation requests had an outcome.

### Breaking the defender's guard and disarming the defender

WP_SaberApplyDamage gives a defender below saber-defense rank two a one-in-three disarm chance on a broken parry from an NPC attack. The attacker's identity gates the roll. The disarm uses the attack's view-relative start and end quadrants. PM_VelocityForSaberMove overwrites its intermediate scale; a back attack with matching quadrants therefore imparts just two units per second forward. This differs from the 250-scaled velocity when a knockaway disarms the attacker. Native tests check the draw gate, all three roll values and the horizontal and vertical cut velocities.

The initial 90-second Pit trial exposed an additional mismatch: Luke's BOTH_ATTACK_BACK was met with an ordinary parry. Outcast gives this special attack power three against Reborn. The revised guard check recognizes the retail special clips, the two flips' active intervals, Desann's ordinary style and the named master exceptions. On the staged build, at the same contact at 54784 ms Luke broke Reborn's guard and the hilt left with velocity (0.56,-1.92,0). Reborn played BOTH_H1_S1_T_, settled the hilt at 55584, finished recoil and pulled at 55936, and caught it at 56016. All 238 animation requests had an outcome. The controlled near trial used extra health and Luke's strong style; Reborn had world ground contact at 1008 ms and subsequently moved and attacked. This verifies a guard-break disarm against an NPC. Player-victim hilt loss, probabilistic lower-power guard breaks and their knockdown branches remain open.

### Wounded Shadowtrooper recovery across a reload

Cloak and dropped-hilt decisions now read the actor pain deadline also set on a saber-lock loss. Accepted pain animations set that saved deadline to their duration. In staged Pit, `duelist_spawn_runtime.py --cloak-save` restored the wounded Shadowtrooper at 180 health with its cloak off. Both executions recloaked at 5328 ms, with one activation sound per execution. The death transition then decloaked the actor. A lost lock followed by recloaking remains verified in source only.

### Wall-run stop during a saber windup

In the medium Pit walkway trace, Luke started BOTH_S2_S1_T_ at 7680 ms. His wall trace lost the vertical wall at 7856 ms (normal Z 0.939793). Outcast's bg_pangles.cpp selects the full-body wall-stop clip with override and hold on losing the wall. JKX played BOTH_WALL_RUN_LEFT_STOP through its 8606 ms deadline and started BOTH_ATTACK_BACK at 8608 ms, the next simulation tick. The validator had kept the interrupted windup's 7911 ms deadline. It now recognizes the matching actor, side and wall-loss tick and checks the replacement's own deadline. Replaying the trace verified 70 ordinary transition boundaries. Removing the wall-loss event or advancing the back attack one tick early each failed the check.

### First patrol detection speech

Outcast Jedi_Patrol requests JDETECTED1–3 when the first watch timer expires and investigateCount is still zero. G_AddVoiceEvent gives the speaker a three-second deadline. These events are outside the no-combat-talk suppression ranges. JKX previously used generic combat speech, which suppressed this cue with no_combat_talk. In staged Pit, the distant Reborn kept its focus on the player and played jdetected3.wav at 3600 ms despite that flag. Its duration matched the retail sample (1488 ms) and its personal deadline was 6600 ms. The patrol-gaze fixture checks the numbered sample, deadline and observation tick together.

Separate audit finding: Jedi_Ambush requests EV_ANGER1–3, mapped to anger WAVs in the combat voice set by G_SpeechEvent. JKX currently plays the patrol detection cue during the ceiling drop. The earlier ambush test established that a sound played but did not identify its retail sample.

The ambush now uses its own combat-set anger cue. Refreshing the Jedi voice bundle published nine retail samples (three each for reborn1, reborn2 and reborn3) plus the two updated declarations. On the staged assigned-enemy test the ceiling Reborn played anger1 at 1552 ms for 783 ms and set a 1000 ms speaker deadline. The fixture resolves the actual actor's cue and compares the selected variant's WAV duration. The pain-only drop stayed silent, and Luke's danger-triggered drop still started on the alert tick.

### Lower-power cuts against an active guard

WP_GetSaberDeflectionAngle compares blade motion against the defending blade's axis at interception. Only the open interval (-0.25, 0.25) is perpendicular. WP_SaberDamageTrace can break an active guard on such an ordinary weak cut after knockaway has been considered. The break compares attack power with defense. A second draw compares offense with defense to decide whether the attacker follows through or bounces. The native sweep fixture checks the four combinations of draws, draw bounds, and both excluded angular endpoints.

In the staged medium Pit near encounter, trial 2 with --weak-guard gave the fighters extra health and Luke medium style. At 23168 ms his power-two attack against Reborn's defense one produced dot -0.224 and follow-through. Reborn bound BOTH_H1_S1_B_ on that tick, lost his hilt, and Luke had no recoil. No body damage was recorded on that tick. All 149 clip requests had an outcome. The no-follow-through branch is fixture-tested. Knockdown after the break, inactive player defense and directional deflection playback remain open.

An ordinary near fight ended in Reborn's death with 21 completed cuts. A separate extended first trial exposed a pose discrepancy at 115280 ms. Reborn's legs switched from BOTH_JUMPBACK1 to walk on landing while his torso had 56 ms left in BOTH_T1__R_BL. The pose qualification for that run failed and needs comparison with Outcast's landing rules.

### Defensive crouch during takeoff and landing

The failed Reborn pose at 115280 ms followed a duck request at 114992 lasting 1299 ms. He had touched down at 115264 with the crouched hull. PM_CrashLand skips its landing clip on negative upmove. PM_Footsteps protects a spin on the legs, but after a leg-only jump those legs are playing the takeoff. A ducked, non-flipping actor can use BOTH_CROUCH1 in the air, then the stationary or moving crouch on landing. JKX kept the ordinary takeoff in the air and sent the actor to the SDK's standing gait on touchdown.

Staged medium Pit near trial 2, --duck-landing: Reborn entered BOTH_CROUCH1 from BOTH_JUMP1 at 104480. He retained it on landing at 104928 and took his first BOTH_CROUCH1WALK frame at 104960. His torso continued BOTH_S1_S1__R across all three landing samples, with its start fixed at 104752. Luke also crouched during an ordinary jump and stayed crouched at 8400. The controlled run used extra health and stopped after observing the landing. All 682 clip requests had outcomes; 165 ordinary cuts finished and all five early replacements had recorded causes. The original trace with a standing walk still fails the pose check. The new Reborn example was a windup; the earlier spin and backward takeoff combination has not been observed again.

### Saber pain clip selection and cloak recovery

NPC_Jedi_Pain passes the incoming damage to NPC_Pain. NPC_ChoosePainAnimation selects BOTH_PAIN2 or BOTH_PAIN3 for an equipped saber. Both clips are present in the shared converted humanoid animation library. JKX now selects between those clips for accepted Jedi pain and uses the selected duration for the recovery deadline. In the staged Pit cloak-save fixture the wounded Shadowtrooper selected BOTH_PAIN3 at 4848 ms, with a 5748 ms deadline. It recloaked on the next simulation tick at 5760 ms in both executions. This check measures clip selection and recovery. The actual torso and leg playback during a combat interruption, retail flinch eligibility and the subsequent fast attack remain open.

### Pain during protected saber moves

Outcast NPC_ChoosePainAnimation checks the playing torso and legs independently. Special attacks, spinning legs, knockdowns and active get-ups, rolls and non-cartwheel flips protect the pose. G_CheckForStrongAttackMomentum additionally protects matching strong or Desann cuts and transitions, starts more than 750 ms in and returns with more than 750 ms remaining. The native combat policy fixture tests both strict timing boundaries, a mismatched torso and Tavion's lower attack power. JKX applies pose protection when the hit arrives and when the SDK would start a queued pain action. Damage callbacks and tactical reactions still run.

In staged medium Pit bridge trial 2, Tavion took 48 damage at 6592 ms during BOTH_ATTACK_BACK. At 6608 her torso and legs advanced from frame 24 to 25 with the same start and end. Luke took 65 at 20704 during BOTH_FLIP_R on the legs, with a strong windup on the torso. Both animation channels retained their poses on the next tick. The fight reached Tavion's death, with 24 completed ordinary cuts and two early replacements attributed to jump attacks. Separate work remains on the chance of taking a flinch, channel choice for an accepted flinch, and resetting the move and style after it.

### Jedi flinch decisions

NPC_GetPainChance uses health after the hit and maximum health at spawn. Ordinary damage scales with difficulty, with separate rules for surprise and damage strictly greater than half maximum. NPC_ChoosePainAnimation checks the attacking weapon and damage type before applying Desann's half chance. A player hitting an ally has its own branch. JKX now makes the retail floating-point draw before testing the protected pose. Melee and electrocution may roll again during pain recovery. Native fixtures cover the ordinary skill multipliers, half-health boundary, ally, saber, melee rank, electrocution and crushing.

In the staged medium Pit ranged encounter, trial 2, Desann took 38 damage at 12464 ms and rejected a flinch (0.83453 against 0.5). He took another 17 damage 64 ms later and selected BOTH_PAIN3 (0.34674 against 0.5). The cooldown extended to 13428 ms. Luke died; all 18 measured ordinary cuts completed. In the separate cloak-save fixture a surprised Shadowtrooper took 20 damage, passed a chance of 1.0 and recloaked on the same tick after reloading. The force damage and melee probability branches have native fixture coverage only. Combat playback for accepted flinches and the subsequent attack style still need qualification.

### Playing Jedi pain on the retail channels

NPC_ChoosePainAnimation resets the held move to LS_READY and sets fast style directly when a saber wielder flinches. Crouch and cartwheel poses take pain on the legs only. Standing actors use both channels. PM_SetAnimFinal skips a channel already playing the selected clip at the same speed. JKX binds the selected channels during the hit and records the displaced move, deadline, actual channel names and start times. An SDK torso-idle sync had copied leg-only pain onto the torso one tick later. The fight verifier rejects that recorded failure.

In staged medium Pit ranged trial 2, Luke was crouch-walking when hit at 3712 ms. At 3728 and 3744 the legs played BOTH_PAIN2 while the torso kept its parry from 3664. The second crouched hit at 12208 also retained its torso on the next tick. At 10544 Desann replaced his style-four windup (due 10726) with BOTH_PAIN2 on both channels. His next offensive start at 11776 and overhead cut at 12032 both used style one. Luke died, and all 24 measured ordinary cuts reached their deadlines. The cartwheel channel choice matches the source but has no sampled combat hit here. Grip-specific choke speech and friendly-fire handling remain separate.

The wounded ceiling ambush fixture previously required BOTH_CEILING_DROP after every hit. In NPC_Jedi_Pain the remaining-channel check follows NPC_Pain. Both staged variations descended under ordinary gravity. The normal hit replaced the cling with full-body pain before the check. With ignore_pain the same hit left both channels clinging and both played the drop. Wounded Shadowtrooper recovery across save/load also passed.

### Directional recoil on a glancing interception

Outcast's WP_GetSaberDeflectionAngle projects the swing against the defender's blade and chooses the attacker's recoil relative to yaw. A perpendicular interception can bounce the cut straight back. A glancing interception chooses a directional LS_D1 move. JKX previously calculated the dot product for weak guard breaks but discarded the recoil direction. The native sweep fixture now checks the nine signed right/up combinations and the quarter-unit thresholds. The Pit verifier cross-checks accepted deflections against the animation binding on the contact tick.

The staged medium bridge trial 2 ended in Tavion's death. Luke regained reach from 80 units below her and hit at 1536 ms. All 149 AI animation requests had a recorded outcome. Of 32 ordinary cuts followed by another move, 28 finished and four had explained interruptions. This fight selected no directional deflections, so it verifies ordinary pursuit and playback only.

The increased-health Luke–Reborn run subsequently selected two glances. At 239472 ms Luke selected upper left (right -0.789295, up +0.602568) and bound BOTH_D1_TL___. Its reported deadline equaled the contact time. At 239488 the next cut was already on the torso. At 262016 ms an upward deflection bound BOTH_B2_T____ for 200 ms. Retail assets0.pk3 defines BOTH_D1_TL___ as a single frame at 30 FPS; NPC_stats rounds its positive frameLerp up to 34 ms, and PM_SetAnimFinal uses that interval for a single-frame HOLDLESS clip at normal speed. The original native binding therefore selected the correct direction while giving the first pose too little time. This near trial timed out with Luke at 3612 health and Reborn at 2606. Reborn last hit Luke at 294960 ms. It did not sample the separate perpendicular guard break requested by the fixture.

The staged repeat selected six glancing deflections and bound all six. Luke held BOTH_D1__L___ on the torso at 121648, 121664 and 121680 while his legs crouched. This clip has two retail frames. At 157424 his perpendicular cut stopped against Reborn's broken guard. All 23 early cut replacements had a logged cause. The repeat exercised a single-frame deflection at the reduced civilian rate, where Outcast takes the scaled timing branch. A normal-speed, single-frame hold still requires a direct playback sample.

### Choke speech during Force Grip

In NPC_ChoosePainAnimation, a successful flinch roll while gripped requests a numbered choke voice instead of selecting a pain pose. G_AddVoiceEvent supplies a five-second speech deadline. The unset pain animation has zero duration. JKX now keeps normal damage callbacks while taking that voice branch.

In staged medium ranged Pit trial 2, Desann dealt nine Grip damage at 2272 ms. Luke was playing BOTH_CHOKE3 on both channels and played choke1.wav for 1175 ms, matching the retail sample's duration. His speech deadline was 7272 ms. Four further pain decisions during the hold examined choke variants without starting another sound. The test detected no ordinary pain clip selection on the speaking tick.

In the separate single-frame fixture Luke and Reborn started in fast style, with Reborn at ensign rank for normal playback speed. Reborn's upper-left blade contact bound BOTH_D1_TL___ at 116848 with a move deadline of 116882. The torso retained the clip at 116864 and 116880 while his legs ran. The successor transition started at 116896, the first simulation tick after the deadline. Replaying the trace with the old zero-duration deadline fails the fixture.

The first verification pass reported a late transition-to-cut on Luke. He was in a quadrant transition at 54544 when a full-body left cartwheel displaced it. Jedi_CheckFlipEvasions selects both channels during this transition and sets weaponTime to the leg timer. Luke's next attack started at 55456, 12 ms after the cartwheel ended. The verifier now checks the cartwheel deadline for that sequence and continues to check committed cuts separately. The recorded fight passed the corrected playback checks.

### Jedi deflection speech

Jedi_PlayDeflectSound checks the individual actor's speech deadline before choosing one of three numbered samples. It reserves speech for 3000 ms even if the voice channel was occupied. EV_DEFLECT is outside the no-combat-talk range in G_AddVoiceEvent. This governs repelling Grip and slapping a thrown hilt. An ordinary bolt reflection in G_MissileImpact sets SEF_DEFLECTED and plays the reflection effect without requesting this speech.

In the authored-start Pit test the player tried rank-one Grip. With ordinary speech already on cooldown Tavion repelled it twice without a line. With combat chatter suppressed and the initial speech timer cleared, Tavion played deflect2 at 8688 ms (1541 ms) and deflect3 at 13712 ms (548 ms). Both responses matched the shipped sample durations and set three-second deadlines. The thrown-hilt caller uses the same helper and still needs a live voice observation.

### Strong cuts against an upper guard

Outcast's WP_SaberDamageTrace rolls for a knockdown after selecting the parry outcome. For strong style the odds are one in seven on an ordinary parry, one in six on a broken guard and one in four when disarmed. Desann style uses one in four, one in four and one in two respectively. WP_BrokenParryKnockDown then checks the pre-contact move. It chooses BOTH_KNOCKDOWN4 for crouching legs and BOTH_KNOCKDOWN1 otherwise. The pain event carries the victim's current health.

The native sweep test checks every roll range, the six eligible prior moves, a missed roll, and the distinction between a lower guard consuming a roll and an ineligible style skipping it. The controlled Pit fixture starts Luke in strong style, suppresses his ordinary pain flinch and increases both actors' health. It requires a real interception, the defender's knockdown and get-up deadlines in sequence, and an attack after recovery. Ordinary Pit trials retain their authored health and pain behavior.

For the allied pain audit, G_FriendlyFireReaction counts a direct player hit on an unengaged ally only after its 500 ms debounce. NPC_Think decrements the counter on its own three-second timer. NPC_Pain uses thresholds of seven, five and three for easy, medium and hard, gives an authored friendly-fire script priority, and treats allied hits during an existing fight as accidents. These branches still need implementation and qualification together.

Medium Pit near trial 2 ran to the five-minute limit with increased health. Reborn lost the hilt on three knockaways and a lock; this trial did not observe the broken-guard disarm. At 60336 ms Reborn landed from a backward jump during a torso transition and, after DUEL_LAND_MOVE, resumed BOTH_WALKBACK1 on the legs. PM_Footsteps selects this backward gait. The verifier now recognizes the retail backwards clips when checking that specific moving-landing transition. Reanalysis recorded 385 ordinary cuts that finished and 21 explained early replacements.

The retail English assets1.pk3 contains ffwarn and ffturn in the jedi1, jedi2 and Jan voice directories. Luke uses his own combat voice directory and has neither recording there. A Luke sound alone cannot qualify allied warning playback. In JKX the stock idActor::Damage same-team branch zeroes direct player damage before ordinary pain, which also prevents an implementation confined to jkxJedi::Pain from counting those hits.

In the controlled Pit encounter Luke broke Reborn's upper guard with an overhead strong cut at 176944 ms. The physical hilt left his hand on that tick. Reborn caught it 32 ms later and stayed down. Every available pose sample during the fall retained BOTH_KNOCKDOWN1 on both channels. BOTH_FORCE_GETUP_B3 began at the 178144 ms fall deadline, and the first subsequent cut began at 180352 ms. All 200 ordinary cuts in the trace finished or had a logged cause. Changing a sampled leg pose to idle makes the verifier fail.

The replacement-opponent Pit fixture now sweeps the spawned actor's own hull to find a walkable surface, verifies overhead clearance and records the resulting origin. A medium near run placed Reborn at (860, -1092, -31.5) on an upward normal. His first sampled moving origin was (874.15, -1131.71, -31.75). He fought until Luke killed him. This verifies the replacement-opponent setup on that walkway; each future run checks its own placement.

### Allied Jedi damage on direct hits and splash

G_Damage handles same-team damage to TEAM_PLAYER NPCs separately. A direct hit takes health. Ordinary radius damage leaves health intact and still calls GEntity_PainFunc. JKX previously inherited the stock Q4 player-to-ally damage suppression for both. The JKX Jedi path now distinguishes the radius call at its source and retains normal location scaling and pain processing.

In staged medium Pit a settled Luke started at 250 health. A player-attributed E-11 radius hit left him at 250 and bound BOTH_PAIN3. A direct shot from the player's E-11 then reduced him to 230. Luke remained allied throughout. This qualifies the damage inputs for the friendly-fire decision. Warning, escalation and mission consequences remain open.

### Force Push and Pull during leg evasions

Retail ForceThrow starts with the torso and adds the legs for a stationary, standing actor outside knockdown. In ordinary walkway trial 1 Tavion finished moving during a left aerial and pulled Luke at 40080 ms. Her preceding cut had already expired at 39326. The recorded zero velocity and standing posture permitted BOTH_FORCEPULL on both channels. The rerun finished at Tavion's death with 67 completed ordinary cuts and seven explained early replacements.

The previous NPC implementation always took both channels. In the separate controlled walkway trial Tavion pushed while moving at 24784 ms. The staged fix bound BOTH_FORCEPUSH to her torso and kept BOTH_FLIP_L on her legs, which advanced from frame two to three on the next tick. The verifier checks channel choice against motion, crouch and knockdown; relabeling the stationary full-body sample as moving fails it. Retail also specifies a separate weapon lockout of 200 ms for Pull and 650 ms for Push, scaled during Force Speed. Channel selection alone does not qualify those timers.

### NPC weapon recovery after Force Push and Pull

Outcast ForceThrow sets weaponTime independently of the gesture clip. Pull holds the weapon for 200 ms and Push for 650 ms. Active Force Speed scales that interval. In staged Pit walkway trial 1 Tavion pulled at 40080 ms. Her torso clip would end at 40630. The weapon deadline was 40280, recovery ended at 40288 (the first simulation tick after the deadline), and BOTH_S5_S1__R began at 40304. The pose samples before and at recovery still showed BOTH_FORCEPULL. The fight continued until Tavion died. The native policy fixture also checks unscaled Push and Pull and fractional, truncated Force Speed durations. The scaled cases have fixture coverage only.

### Friendly-fire counting outside combat

For a surviving allied Jedi, G_FriendlyFireReaction counts a direct player hit when neither has an enemy and the debounce is strictly past. NPC_Think decays one hit when its independent fade timer expires. Both timers initially start at zero, so the first counted hit can fade on the next think. The next fade is due 3000 ms later.

In staged Pit the E-11 splash left Luke at 250 health and zero hits. Direct shots counted at 2736, 3440 and 4144 ms. The first hit faded immediately. The burst left Luke at 150 health and two counted hits, falling to one while resting with the same health. He stayed allied. This run covers surviving damage, debounce and decay. Warnings, threshold reactions and godmode damage handling require separate coverage.

### Allied warning on a pain reaction

NPC_Pain chooses between ordinary pain and EV_FFWARN on eligible friendly hits. NPC_ChoosePainAnimation keeps this choice separate from the pain pose. The warning uses the combat voice directory's unnumbered ffwarn sample and reserves speech for 2000–4000 ms. Luke has no such sample in retail assets1.pk3. In the staged Pit allied-hit test at 2064 ms he took the pain pose, selected the warning, and reserved speech for 3925 ms with zero sound duration. No replacement voice is supplied. Playback on an actor with an authored warning remains unverified.

### Allied Jedi retaliation

NPC_Pain turns an allied Jedi against the player at seven counted hits on easy, five on medium, or three on hard when neither actor is already engaged. Retail retains the team and locks the player as enemy. The initial hard Pit run reached three, then the SDK discarded the same-team enemy before Luke could attack. Reapplying the target on subsequent hits produced sixteen false turn events. The fix preserves the explicitly locked relationship for AI target retention, player damage eligibility, and held-saber contacts.

The Pit fixture shoots a grounded Luke with the player's E-11. It checks one threshold crossing, the exact count, a subsequent saber move request, and the player still locked as enemy at the end. The separate below-threshold fixture checks warning and decay. This fixture uses player godmode to isolate the decision. It cannot qualify damage received by the player or the ten-second guilt death.

All three staged trials passed. Luke turned once at 5952 ms on hard (three counted hits), 8064 ms on medium (five), and 10176 ms on easy (seven). Each trace had a subsequent saber move request and a final locked player target.

### Retaliating Jedi blade contact with the player

The follow-up Pit fixture removes player godmode and armor. It requires a live player target after the turn, a saber request, and a positive health delta attributed to the Jedi's blade. It rejects any damaging contact before the turn. It accepts release of the target after player death. The first hard run exposed that distinction when Luke dealt 25 then 100 damage and cleared the dead player from his target.

All three difficulties passed. On hard Luke turned at 5952 ms and took 26 health at 14384 ms. On medium he turned at 8064 ms and took 69 at 10336 ms. On easy he turned at 10176 ms and took 23 at 13328 ms. These are measured first contacts for these fights, not prescribed damage values. The ten-second guilt-death consequence for a player who survives the attacks remains separate.

### Surviving allied retaliation until the guilt-death deadline

G_CheckEndLevelTimers and G_PlayerGuiltDeath simulate the player's death on the first tick strictly after ten seconds. The surviving player enters BOTH_FORCEHEAL_START and can respawn after a further two seconds. In retail assets0.pk3 the clip starts at frame 6726 and spans 20 frames at 20 FPS. The existing cinematic2_kyle mesh binding already supplies it from the shared humanoid animation library. The JKX event is owned by the player so removing the attacking Jedi cannot cancel the deadline. A normal earlier death keeps its own presentation.

In the staged hard Pit trial, Luke turned at 5968 ms. Player godmode isolated the scripted consequence from saber damage. The player still had 100 health with a rendered blade before expiry. At 15984 ms the full-body channel reported BOTH_FORCEHEAL_START and the respawn deadline was 17984. The next sample showed zero health, no rendered blade, and the formerly undying Luke at 25 health (retail cap 5–40). The camera selects a front-facing death view; its framing still needs qualification. The native failed-objective state prevents saving. Campaign exit suppression and halting converted ICARUS tasks are separate outstanding checks.

### Campaign exit during allied retaliation

Outcast G_ChangeMap rejects a dead player or an active killPlayerTimer. The staged Pit fixture activated three independent campaign boundary targets with the local player. The first reached the boundary with 100 health before Luke turned. During the ten-second timer the second remained inactive at 100 health. After guilt death the third remained inactive at zero health. These checks exercise target activation without leaving Pit.

### Allied retaliation stops converted ICARUS tasks

Outcast NPC_Pain sets stop_icarus when the ally turns. Its task managers stop advancing across the level while combat and ordinary game updates continue. Converted callbacks and AFFECT tasks now carry that ownership, including child script threads. The JKX thread save layout records it. This layout change requires a new JKX save.

In the staged hard Pit run a script_runner and its child each entered a six-second wait before Luke turned at 5968 ms. Neither resumed during the countdown or after death at 15984 ms. A fresh activation after death also failed to enter the script. The ordinary diagnostic thread ran through the same interval and checked campaign exits, the blade and health.

### Pit qualification after allied retaliation changes

All six medium Luke–Tavion fights on revision 6979d26cd ran to death. Luke started 80 units below Tavion at 624 ms in all three bridge trials. His next hits came at 3904, 1536 and 13392 ms. Tavion died in the first two fights and Luke in the third. In walkway trial two Tavion stood 80 units below Luke at 56352 ms after earlier combat, hit him at 68928 ms and won. The first and third walkway fights ended with Tavion dead without sampling that reverse separation. Across the six trials 301 ordinary cuts reached their end before the next move and 34 were replaced early with recorded causes. Zero replacements were unclassified. These counts describe cuts followed by another move.

### Detecting a returning saber on patrol

Jedi_Patrol checks an active flying blade within 200 units heading toward the watcher (dot product above 0.5). WP_SaberReturn leaves a thrown blade lit, while WP_SaberDrop extinguishes it. Jedi_EvasionSaber separately excludes the return phase when deciding on missile evasion. The patrol now reads the player's or NPC's current flight direction on either leg. Combat evasion still requests the outbound leg only.

In the staged medium Pit fixture the player threw a rank-two saber past a grounded Reborn and became targetable on return. The Reborn was more than 220 units from the player. It detected the returning blade at 2864 ms, 161.69 units away with heading dot 0.775, and acquired the player. An earlier placement intersected the outbound blade and killed the Reborn, so it provided no detection evidence. Acquisition from an NPC-owned returning blade shares the code and has not been observed separately.

### Actor controls and speech on hilt impact

On 6831ca1cf the authored-start medium-style player exchanged damaging cuts with Tavion in both directions. Luke and Desann finished their walkway fight with Luke dead; 42 ordinary cuts completed, three had a logged early replacement, and all 210 animation requests had outcomes. Reborn settled on world collision at Z -31.75 by 1008 ms after a successful hull clearance check. His first damaging cut hit Luke at 7504 ms for 38 damage near (917, -1217, 35), over 120 horizontal units from the Reborn spawn. He subsequently landed multiple hits and died in combat. All 146 requests had outcomes and all three early cut replacements were accounted for.

The ordinary Luke–Tavion walkway trial three on 6979d26cd recorded a hilt slap and Tavion's deflect3 on the same tick at 27072 ms. Playback lasted 548 ms and the next eligible speech time was 30072. In the new Desann control Luke slapped the hilt at 4672 and reserved speech until 7672, with zero playback. The retail archives contain no Luke deflect variants. The battle verifier matches the defender and tick and checks the duration of played samples against the staged wave.

### A held Jedi saber in water or slime

Outcast CG_CheckSaberInWater samples the blade socket. Jedi_Attack suppresses attack buttons for a submerged held weapon, and CG_Player turns it off. Testing the staged Pit Reborn before the change left his blade lit throughout a water volume. JKX now checks the posed socket and preserves the decision tick while suppressing the resulting cut and ignition while submerged.

The water and slime trials each observed an active blade on dry ground and with liquid at foot height, an inactive blade with the socket immersed, and an active blade again after draining. The Reborn retained the player as his enemy and issued zero cuts over 12 immersed decision ticks in each run. The first slime attempt killed the 40-health Reborn through ordinary environmental damage; the qualification raised only the fixture actor's health. These tests cover the NPC's held blade.

### Secondary rear-opponent decision and playback

PM_AttackForEnemyPos measures the primary actor's eyes from the attacker's player-state origin. The native SDK hull instead starts at the feet. JKX now uses the Outcast actor origin for this vector, and both actor origins for the movement variant. Both retail paths also permit the rear trace when the primary target is already dead, irrespective of distance. The Release policy test checks the 100-, 128- and 164-unit rear probes after target death and the living-target thresholds.

The controlled medium Pit fixture sends the player toward Tavion with a second friendly Jedi behind her. On two runs at 4560 ms her primary enemy remained player1. A 100-unit rear trace hit the grounded secondary actor at fraction 0.438. On that same tick she requested move 11 and played BOTH_A2_STABBACK1 on both channels, with 100 ms blend and playback rate 1.0. A later probe reached the same secondary actor without ground contact and produced no rear-target request. An earlier fixture held the secondary actor static, preventing ground contact and correctly producing no qualifying attack. These observations qualify selection and playback in a controlled approach, not frequency in an ordinary duel.

### Allied follower blocked waypoint

Outcast NPC_GetMoveInformation initializes blockedDest from the current goal entity. NAVNEW_MoveToGoal updates it with the attempted waypoint on a blocked route or a steep approach. On the SDK follow path, MoveToEntity stores the leader origin in goalEntityOrigin, while AnimMove passes the AAS waypoint in goalPos to CheckObstacleAvoidance. The previous implementation always retried the leader origin. A blocked follower now tries the route waypoint when navigation supplies one and retains the entity destination for an unreachable route, where GetMovePos can produce a temporary wander point.

In the staged Pit ledge control Luke climbed from Z -111.57 to -31.75. With acrobatics disabled he stayed at -111.57. At the rim his first collision was the leader at 2.096 s while rising at 141.72 units/s, and he landed on the lower floor at -111.74. These controls cover the direct approach. A live retry toward a distinct blocked waypoint remains unverified.

The retail portable assault sentry has two additional Jedi decisions. In AI_Jedi.cpp the stationary PAS can trigger advance and an in-front Force knockdown. An empty PAS triggers a separate choice to acquire its valid owner or clear the enemy. Its entity is created by g_turret.cpp from the deployed inventory item. A campaign NPC_Droid_Sentry is a different actor and cannot qualify these branches.

### Patrol acquisition from an NPC-owned returning saber

In the controlled medium Pit encounter Desann selected a rank-three throw against the player. The player moved away during outbound tracking. On return the fixture placed a leaderless allied Luke on a hull-traced floor along the flight path, 261.16 units from Desann. At 1408 ms the patrol detected the lit hilt at 97.51 units with heading dot 0.727 and selected Desann as its enemy while the saber was returning. The initial trial's watcher acquired Desann by sight without a blade detection event; that trial failed the verifier. Together with the player-owned return fixture this qualifies patrol acquisition from both owner types.

### Combat distance to non-actor objects

Outcast Jedi_SetEnemyInfo uses a non-client target's current origin with its lower Z bound plus 24, stationary for prediction. It measures the full distance. Only clients receive 300 ms of velocity prediction and the saber-reach deduction. Previously JKX applied the client calculation to both. For the SDK feet-based origins the two 24-unit offsets cancel when expressing the non-client destination relative to the wielder. The route check and reach calculation now use the same predicted position.

The staged Pit nonactor-reach fixture assigned a damageable SDK object to a grounded Reborn through setEnemy. With a horizontal separation of 200, an origin elevation difference of 70, and object minimum Z of -32, the expected distance was 203.579. At 1008 ms the ignition trace reported 203.6 and the combat decision used integer reach 203. This verifies distance to an actual non-actor enemy. Deploying the personal assault sentry, toppling it and transferring the target to its owner remain open.

### Blocked combat route and leg-only pain during a spin

In Jedi_Combat a failed Jedi_Hunt still reaches the blocked-destination retry. The old decision fixture incorrectly required hunting to succeed. The revised fixture distinguishes failure with a blocked destination, failure without one, and an already completed SDK move. JKX now captures the attempted waypoint and its owning enemy before MoveToEnemy can replace the route. A timed movement step belongs to the hunt only while it is active against that same opponent. The Release combat policy executable passed. Execution of the distinct-waypoint jump remains a separate live gate.

The controlled Pit duck-landing run also exposed an incorrect playback assertion. At 11808 ms Reborn took 13 damage while his legs played BOTH_CROUCH1 and his torso was in BOTH_T1_BR__L. Outcast NPC_ChoosePainAnimation resets saberMove to LS_READY and binds pain only on the legs for crouching or cartwheeling actors. The next JKX pose retained the previous torso binding and showed BOTH_PAIN2 on the legs. The verifier now accepts that exact combination within the logged pain interval. Replacing the sampled leg clip with BOTH_PAIN3 fails the check. Reanalysis counted 28 completed ordinary cuts and two explained interruptions.
The full staged rerun observed Reborn landing crouched at 172432 ms and retaining BOTH_CROUCH1 before its 172651 ms deadline. It recorded 241 completed ordinary cuts, 18 explained interruptions and outcomes for all 1007 animation requests. No blocked-waypoint retry was observed in that run.

### Portable assault sentry assets

The retail deployable uses models/items/psgun.glm with the matching GLA. Its packed pose is frame 0, deployment plays all 11 frames at 16 FPS, and the deployed pose holds frame 10. The converted mesh exposes Bone_barrel. The native material parser retained the two scrolling passes, including the 2 Hz additive pulse, and the alpha-tested outer shell. It reported seven material approximations; visual fidelity has not been qualified. The Release material fixture passed. A clean targeted conversion reproduced all nine output files byte for byte. Eight runtime files were staged alongside the packaged model declaration. This establishes the asset prerequisite for testing the Jedi response to a player-deployed sentry.

### Jedi knockdown of the player-deployed sentry

The staged medium Pit fixture used give all and use_sentry on a traced floor. A downward trace found the deployed PAS and the player had four sentries left. The fixture explicitly assigned the sentry as the grounded Reborn's enemy. At 3760 ms he requested its knockdown and at 3776 ms selected its player owner. This covers the stationary-target response and the valid-owner handoff. Independent acquisition from gunfire, ammunition depletion by firing, invalid-owner rejection and physical topple sampling remain separate checks.

The two staged owner trials sampled the real sentry transform each simulation frame. Both recorded 15 intermediate poses consistent with the retail 250 ms linear trajectory, finishing 12 units above the original position and pitched 100 degrees. With the owner targetable, Reborn pushed at 3760 ms and acquired player1 at 3776 ms. With player notarget retained, he pushed at 2576 ms and cleared the enemy at 2592 ms. The first targetable trial stopped sampling after 96 ms of motion and failed; the fixture now waits long enough to observe the endpoint and checks the intermediate trajectory as well.

### Jedi acquisition under portable sentry fire

The native skeletal inspector identifies the deployed model's single rigid tag, *flash02, on Bone_barrel. The bolt starts at its joint-local origin (14.943595, 3.744082, 0.005574) and travels along its positive Y tag axis at 900 units/s. Outcast pas_think waits 1200 ms after starting its deploy clip, steps yaw and pitch by at most 10 and 4 degrees per think, and can fire while still turning. pas_fire attributes the 2-damage bolt to the sentry itself.

In two fresh medium Pit runs the player deployed the sentry with use_sentry and remained untargetable. Neither combatant received setEnemy. In the second run Reborn was idle at 40 health before the first shot at 4720 ms. He acquired the sentry and was at 32 health at 6000 ms and 22 health at 7008 ms. He toppled it at 7568 ms and cleared the enemy at 7584 ms. The first run also showed a second empty-target check after a previously launched bolt reached him. The existing SDK pain reaction was sufficient for acquisition. These tests cover deploying, firing and reacting to the deployed sentry; exhausting its ammunition through firing is separate.

A separate ammo-depletion fixture spawned a PAS with retail count 2. Its first firing opportunity emitted one bolt at 4480 ms, leaving count 1. There were no subsequent bolts or Force knockdowns. Reborn was then explicitly assigned the still-upright sentry; at 6928 ms he took the empty-ammo branch and cleared his enemy. This distinguishes the final firing opportunity consuming ammunition without emitting a bolt from an ordinary missed shot or a turret toppled by Force Push.

### Instant-hit dodge reproduction on Pit

The staged medium-difficulty Disruptor fixture fired one primary shot at the thoracic joint of a grounded Reborn. Before firing he had 40 health. At game time 2512 ms the shot dealt 14 damage, started pain, and left him at 26 health with no Force Speed deadline. A separate run reproduced the 14-damage hit at 2416 ms. The fixture now gives the script a frame to print health before injecting attack input and requires the shot to fall between its two samples.

Outcast's primary and alternate Disruptor paths consult `Jedi_DodgeEvasion` before applying damage to a saber wielder. Its location rules use the Ghoul2 surface actually intersected. The staged Reborn MD5 mesh reuses `reborn_skin_2/material` across multiple mesh sections. The native model trace computes the intersected surface ID while selecting the nearest joint, but returns only the joint and material to gameplay. Inferring the hit surface from the material would lose information. Successful upper-body dodge, low-hit jump and pass-through remain open.

### Pit authored-start player exchanges by saber style

Three medium-difficulty runs used the same 61 input intervals with explicit fast, medium and strong styles. In fast style the player hit Tavion for 5 at 11872 ms. In medium style the player hit her for 50 at 13264 ms and 6 at 17184 ms. Both exchanges also recorded incoming damage. In strong style Tavion dealt 23, 48 and 43 damage; the player landed no damaging contact. The reciprocal-hit check failed on that run. These samples establish successful player contact in two styles. A missed hit gate on a randomized encounter does not identify its cause.

The strong-style trace also supplies the live combat blocked-waypoint retry. At 12160 ms Tavion had sight of the player and both occupied AAS area 291. She tried the navigation destination (701.68, -1113.97, -111.75) while the player's origin was (704.58, -1081.44, -47.50). The jump trace returned entity_obstruction and she selected a right-to-left cut on that decision tick. At 13488 ms she hit the player for 48. This verifies the distinct destination, rejected jump and subsequent combat recovery. It does not verify an accepted jump toward a blocked waypoint or the allied follower branch.

At the same 12160 ms tick the player's left-to-right cut was still playing. Its blade extended from (670.29, -1084.81, -1.49) to (630.51, -1085.96, -5.50), away from Tavion at (703.84, -1107.29, -111.75). This sample shows a genuine separation in both height and facing. It cannot account for every missed strong cut in that fight.

### Jedi Disruptor torso dodge

Two staged primary shots targeted the grounded Reborn's thoracic joint. The posed trace identified the authored torso surface in both runs, including after a process restart. At 2528 ms the Jedi selected BOTH_DODGE_BR, and at 2512 ms he selected BOTH_DODGE_R. Each time health stayed at 40 and Force Speed lasted 450 ms. The same fixture previously dealt 14 damage. All ten installed Pit duelist meshes were refreshed from their retail model with existing skin material bindings. The torso fixture does not exercise low hits, airborne rejection, a second victim behind the dodge, alternate fire or Lightning.

### Low, airborne, scoped and pass-through Disruptor checks

Five isolated medium Pit checks used weapon input against the same settled Reborn. A shot aimed at his right tibia intersected the hips surface at 2512 ms. The Jedi requested a 320-charge vertical jump on that tick, stayed at 40 health and rose from Z -31.57 to 9.74. With no_acrobatics set, the same shot took him from 40 to 26 and his height stayed at -31.57. A chest shot during a controlled airborne trajectory also took him from 40 to 26. In the grounded pass-through case, a damageable backstop 54 units behind the Jedi took all 14 damage while his health stayed at 40. Finally a full ten-unit scoped release at 4160 ms selected BOTH_DODGE_FR and left him at 40 with Force Speed through 4610 ms. The pass-through result covers primary fire; charged penetration through multiple victims has separate rules.

### Narrow Force Lightning and Jedi dodge arbitration

Outcast ForceShootLightning traces from the left hand along the caster's view direction for 2048 units at ranks one and two. Unlike Disruptor fire, it continues *past* a saber NPC when Jedi_DodgeEvasion returns false. When the dodge succeeds, ForceLightningDamage evaluates that Jedi, including the saber damage roll or Luke/Desann resistance. Rank-three Lightning traverses a separate cone branch.

In the staged rank-two player fixture, Reborn accepted a dodge at 2528 ms and received a Lightning damage roll of 1. At 2640 ms his declined dodge let the same tick reach the damageable object behind him for a roll of 2. A separate low-shot fixture with acrobatics disabled recorded declined dodges at 2512, 2736 and 2848 ms, each followed by a hit on that object. Its health fell from 100 to 97. These runs exercise actual Force input, skin geometry and damage. They do not establish rank-three cone parity.

In the staged Desann–Luke ranged fixture, Desann started rank-two Lightning at 1072 ms, entered the hold at 1184 ms and released at 3232 ms. Luke requested a jump from a hips hit and resisted on the same tick at 1088 ms. His sampled torso played BOTH_RESISTPUSH at 1104 ms. The resistance verifier rejected the same trace with the torso clip replaced by idle. A previous fight exposed takeoffs triggered after the defender's own update; the pose trace now records the originating tick and the tick at which the defender actually sampled the pose.

Rank three remains a distinct behavior gap. Retail tests the distance to each target's nearest bounding-box point within 512 units, uses a forward dot threshold of 0.5, and checks sight from the hand. The current NPC implementation damages its selected enemy, and the player implementation measures center distance and caps candidates and hits. Both need the retail multi-target path and its Luke/Desann resistance checks.

### Rank-three Force Lightning cone and damage

The subsequent port feeds player and Jedi casts through the same wide query. In the staged Pit player check, two forward receivers each took 4 damage at 2512, 2624, 2736 and 2848 ms. They finished at 84 health each, while the receiver behind the player stayed at 100. The first run ended at 96 because the SDK ignored the damage scale for ordinary entities until the Lightning damage definition opted in. The verifier checks applied health against each receiver's individual rolls.

In a controlled five-minute Pit test Desann cast at a passive Luke. At 976 ms the cone reached both Luke, who resisted, and an off-axis object, which received a damage roll of 4. Desann's first cast started at 960 ms, held at 1072 ms and released at 4464 ms. Both actors survived the timeout. This verifies multi-target casting and resistance. Galak's shield and generalized shocked appearance and audio are separate from those checks.

In a rank-two run at 10400 ms, Luke started Pull, then explicitly bound and accepted the lower jump guard on the same tick. Retail Jedi_EvasionSaber sets saberBlocked in this case; PM_WeaponLightsaber dispatches that lower guard before the weapon-time gate. The playback check now verifies the replacement clip and still rejects the trace with the accepted guard removed. At 55328 ms Desann's legs copied his Lightning hold after crouching. Outcast assigns all four Lightning clips to the torso. The imported animation flags now protect these clips when the SDK selects an idle leg animation. Full-fight verification of that last change is pending.

The next staged rank-two fight ran through Desann's death and passed the leg-channel check. The first cast started at 960 ms, held at 1072 ms and released at 4464 ms. Luke resisted at 976 ms and showed the expected pose at 992 ms. The playback trace recorded 55 ordinary cuts reaching their end and one early replacement with a logged cause.

### Reborn reacting to an opponent's special attack

The source audit found that the active end of Jedi_Combat calls Jedi_CheckEnemyMovement. For a mutually targeted opponent, an ordinary Reborn can give a flip slash or flip stab room, step behind the velocity of an airborne wall-flipping opponent, or move toward the back of a nearby opponent doing a backward stab. These decisions use the opponent's current leg animation. Luke, Tavion and Desann are exempt. The backward-stab test uses horizontal facing and predicted saber reach; it draws a rank-dependent chance only for an eligible opponent.

Three staged Pit decision fixtures drove the opponent's leg animation explicitly. Reborn requested a stop for BOTH_JUMPFLIPSLASHDOWN1 at 1264 ms, a step for airborne BOTH_WALL_FLIP_LEFT at 1472 ms and a step for BOTH_A2_STABBACK1 at 1264 ms. Ordinary bridge and ranged Luke–Reborn encounters both ended in Reborn's death; neither established that all three reactions occur in ordinary play. The controlled traces establish the movement requests. Displacement, negative cases and same-tick cancellation of a previously requested jump still need qualification. JKX currently executes some jump impulses before this decision; Outcast can clear upmove and forceJumpCharge before pmove.

A second authored-start strong-style run again produced only incoming damage: 23 at 11808 ms, 69 at 11872 ms and 23 at 17840 ms. The reciprocal contact gate remains open.

The movement fixture now samples Reborn's physics origin each frame. Between a decision and the next scheduled think, the backward-stab response reduced horizontal distance to its accepted goal by 4.72 units, and the wall-flip response reduced it by 5.74 units. During the slash stop Reborn stayed at the decision position to the trace precision of 0.01 units. One wall trial never selected the response and failed the gate; the measured result is from the repeat. These are deliberately posed attacker clips, with the defender making its own decision.

In a staged near-placement Luke–Reborn fight, Luke selected his own flip slash. At 21024 ms Reborn requested a 225-charge jump, passed the vertical clearance test, then yielded to Luke's attack before takeoff. His physics origin remained (743.37, -1310.16, -23.75) through the next decision at 21120 ms. Combat now holds an ordinary evasion's velocity, takeoff animation and sound until the decision finishes. The temporary command lives only during that call; pursuit jumps and already-started special attacks retain their own execution paths. The cancellation check rejected an injected takeoff at the same tick.

That fight also exposed a verifier assumption about strafe timers. Reborn started an evasive strafe at 7680 ms and yielded on the same tick, expiring both strafe orders as in retail. The old verifier rejected his next evasive strafe at 7984 ms based on the expired timer. The revised verifier processes starts and explicit expirations in trace order and checks the replacement noStrafe deadline against the retail 500–1000 ms range. The full run with the new timer trace remains a separate gate.

The repeated near encounter with the strafe-deadline verifier passed. Luke's attacks cancelled two otherwise safe evasion jumps. Of the ordinary cuts followed by another move, 86 reached their end and all five early replacements had a logged cause. The controlled run reached its crouched landing at 65104 ms; it terminated at its observation gate rather than testing a winner.

### Strong-style player contact at the authored Pit start

The original 61-interval advancing sequence still missed. The native resolver recorded 86 attack damage passes, including six obstructed hilts. Only two passes reached posed actor tests, and neither registered body contact. No pass intercepted another blade. This separates the misses from a successful body hit subsequently losing its damage.

An additional on-foot sequence alternates lateral attack inputs and releases attack during forward movement. It uses the same authored player start, medium difficulty, Tavion AI, contact resolver and health. In strong style, 9 of 39 attack passes tested a posed actor and two produced victim contact. At 22320 ms the player dealt 57, and at 24432 ms dealt 30, both with move 5 and power 3. Tavion dealt damage at 18800, 19248, 22880 and 25616 ms. This establishes reciprocal contact in strong style without changing gameplay or relaxing the hit gate. It does not measure win rate or establish that every missed swing should miss in retail.

### Obstructed allied follow on the Pit ledge

In a six-second staged check with an intervening solid, Luke received the follow request. His native movement code attempted to route from AAS area 291 to the player's area 294 on 23 occasions. Each route failed before `MoveToEntity` installed a movement command or waypoint. Luke stayed at (712, -1072, -111.57) while the player stood at (648, -1180, -31.55). The blocked-waypoint acceptance check failed. The result identifies an unreachable approach in this fixture. Testing a retry toward a distinct waypoint requires a navigation query that actually supplies one.

Reversing the placements gave 23 failed route attempts from 294 to 291. The staged Pit AAS supplies walk edges from 294 to 292 and a walk-off-ledge edge from 292 to 291. A traversal restricted to ordinary walking cannot reach 291 from 294. The reverse ascent has no path even with walk-off-ledge edges enabled. This is why reversing the fixture is insufficient. Outcast clears NPCAI_BLOCKED before navigation and can return WAYPOINT_NONE without setting it when it finds no waypoint. A failed route alone therefore cannot establish a blocked-waypoint retry.

### Pit pursuit and playback on 20e98b94a

All six ordinary medium-difficulty Luke–Tavion trials ended in death. On the bridge, Luke was grounded 80 units below Tavion at 624 ms in each trial. He next hit her at 3904, 1536 and 17424 ms respectively. Tavion died in the first two and Luke in the third. On the walkway Tavion died once and Luke twice. Those three fights did not sample Tavion grounded 80 units below Luke after a trade. Across the six traces, 179 ordinary cuts reached their end before the next move and 24 ended early with a recorded event. These counts exclude the last move when there is no successor.

In walkway-edge trial one Luke started BOTH_S3_S1_BL at 15584 ms. Lightning triggered a dodge and a full-body BOTH_RESISTPUSH at 15696 ms. Both channels actually played the resistance until its 16696 ms deadline. Luke started BOTH_ATTACK_BACK at 16704 ms, the first eligible tick. The previous verifier retained the windup's obsolete 16284 ms deadline. The updated check requires the actor's resistance event and a matching sampled torso start before replacing the preceding binding. Replaying the trace passed with 45 completed cuts and ten explained interruptions. Removing the resistance event reproduced the original failure.

A separate source audit found an audio difference. Outcast selects the enemy saber-off sample during aggression erosion and combat taunts, and the enemy ignition sample in CG_Player. The installed assets0.pk3 has distinct allied and enemy samples. JKX currently exports one on/off pair and uses it for both teams. This presentation discrepancy remains open.

Three further trials starting Tavion at the walkway lip ended without sampling the required post-trade separation. In the controlled repeat of trial one, the fixture separated the fighters once after both had inflicted damage. At 26368 ms Tavion stood 80 units below Luke; Luke landed the next hit 2960 ms later at 29328. The fight continued through Luke's death. The controlled result verifies recovery from that state. It does not establish how often the separation occurs naturally or that either fighter jumped toward a blocked navigation waypoint.

### Team-specific held saber sounds

The subsequent staged Release restores the two enemy samples through the native sound converter. At the ordinary Pit bridge start Luke selected saber_on at 176 ms with duration 1645 ms and Tavion selected enemy_saber_on at 208 ms with duration 1593 ms. Luke struck Tavion after the 80-unit bridge separation and the duel ended in Tavion's death. In the post-victory fixture Tavion played enemy_saber_off at 8160 ms on the same tick as her victory speech, on a separate channel. The duration matched the staged PCM sample (809 ms) on the repeated run. These checks verify sample selection and engine playback duration. They cover held sabers.

### Script-disabled Jedi patrol search

Outcast Jedi_Patrol calls Jedi_AggressionErosion only inside SCF_LOOK_FOR_ENEMIES when the search finds no candidate. NPC_BSJedi_FollowLeader calls erosion whenever the follower has no enemy. Before the correction, a Reborn given SET_LOOK_FOR_ENEMIES 0 decayed from aggression 4 to 3, scheduled another decay and extinguished the saber during a six-second hold.

In the staged Pit fixture, leaderless Luke held aggression 4, the lit blade and the original zero roam deadline for six seconds with the search disabled. A scripted reduction to 3 kept his blade lit. Restoring search reduced aggression to 2, extinguished the blade and armed roamTime. As the player's follower, with search disabled and aggression reset to 4, Luke reduced it to 3 and extinguished the blade. All four observations had no enemy. The independent Reborn gaze fixture continued to play the detection cue and focus on the player.

### Script-disabled pursuit and pending evasive jumps

Outcast clears forceJumpCharge when SCF_CHASE_ENEMIES is disabled at the end of Jedi_Attack. The staged near-placement Luke–Reborn fight exercised this after a safe defensive jump request at 54672 and 56880 ms. Reborn cancelled charge 225 on both ticks before takeoff. The fight ended in Reborn's death. Of 24 ordinary cuts with successors, 19 completed and five had a recorded early replacement.

### Script-disabled fire after a Jedi parry

In Outcast, winning a lock or having an eligible parry can request attack before Jedi_Attack clears both attack buttons for SCF_DONT_FIRE. JKX honored this flag for ordinary cuts but allowed those earlier decisions through. The staged near-placement Luke–Tavion fixture observed a predicted guard at 8288 ms. Tavion requested a counter on that tick and the final decision was HOLD. She continued to defend, and all 47 attempted counters through 98976 ms were suppressed. The verifier also checks subsequent ordinary cut bindings and rejected a replay with a cut inserted at 100000 ms.

### Attack speech in Jedi_Attack

After updating the saber style, an attacking enemy Jedi rolls against style, current and maximum health, then a one-in-four chance before selecting EV_COMBAT1 through EV_COMBAT3. The native fixture checks short-circuit random consumption, the strict health boundary and the rare full-health case. These Jedi events fall outside both script silence ranges in G_AddVoiceEvent. They use a personal one-second speech deadline.

In the staged Pit bridge fight Tavion, at 29 health, selected combat3 at 10912 ms and combat1 at 12208 ms. Her retail voice directory has no combat1–3 sample. Both events reserved speech for one second with zero playback. In the near Luke–Reborn fixture, Reborn played combat1 at 18960 ms (886 health, 1384 ms) and combat2 at 21856 ms (732 health, 1541 ms). The verifier checked the attack decision, individual deadline and duration against the matching converted PCM sample.

### Scripted fire permission and Jedi saber throws

Jedi_CombatDistance requests a throw through alt attack, and Jedi_Attack clears that button for SCF_DONT_FIRE. JKX previously launched directly when the power was selected. In the staged 25-second ranged Pit fixture, Desann declined otherwise eligible throws during the initial hold. He launched once at 8896 ms after permission was restored. The script disabled fire in flight, Luke knocked the hilt down at 9520 ms, and Desann caught it at 10560 ms. He made no further launches. Both survived the timed fixture.

WP_SaberThrow tests released input strictly after the one-second launch debounce. Native policy fixtures cover the equality boundary, unguided rank one, guided rank two, Force Speed, a broken parry, and script suppression. Luke intercepted the hilt 624 ms after launch in the runtime check, so that encounter does not qualify an uninterrupted airborne return caused by the deadline alone.

### Allied Jedi retries an intermediate waypoint on Kejim Post

The staged Kejim Post follower fixture places Luke at the foot of a ramp with four collision obstacles and the player beyond the turn. At 2224 ms Luke had a valid route with blocked local movement. His first waypoint was only 6.33 units above him and he made no retry. At 2432 ms the next waypoint was (-2357.11, 2272.18, 1748), 211.95 units above Luke. The leader and the navigation route end were both (-2560, 2672, 1648.25). Luke retried the elevated intermediate waypoint that tick. The landing probe found support, but he stayed grounded inside the enclosure. This qualifies the allied retry decision. A successful combat jump to a distinct blocked waypoint is a separate gate.

### Combat jump toward an intermediate blocked waypoint on Kejim Post

The controlled combat variant lowers the four obstacles from 168 to 40 units and uses the Reborn's authored aas32 hull. At 2320 ms Reborn was grounded at Z 1536.05, with the player at 1648.25. At 3024 ms the blocked approach selected (-2357.11, 2272.18, 1748), while the player was at (-2560, 2672, 1648.25). The trajectory passed clearance, and both sampled channels played BOTH_FORCEJUMP1. At 4368 ms Reborn was grounded on the player's level. The verifier rejects the recorded trace independently when the accepted waypoint decision, takeoff pose, or grounded upper-floor sample is removed. This qualifies the combat waypoint jump. It does not require every approach to succeed or assert a landing at the exact waypoint coordinates.

An initial Desann run requested aas48, which the staged Kejim Post did not load. Reborn and Luke request aas32, so their results verify routes from the navigation graph actually loaded by the game.

### Uninterrupted NPC saber guidance and timed recall

Outcast steers a rank-two throw from the wielder's view each tick and gives rank three the additional enemy-seeking query. Rank one keeps its launch direction. Reaching the aim point in open space does not trigger a return. WP_SaberThrow independently checks release after the first second, the three-second outbound limit below rank three, and the rank-one distance limit. JKX previously kept rank two aimed at the enemy's original center and used proximity to the aim point as an extra return condition.

In staged Pit, Desann launched a rank-two throw at 8896 ms. Disabling fire during that flight produced its first returning step at 9904 ms, after 1008 ms of contact-free flight; he caught it at 10640 ms. With fire still enabled, a second throw launched at 8752 ms, returned at 11760 ms (3008 ms outbound), and was caught at 12528 ms. Both reversals occurred on the first simulation tick after the retail deadline. Removing the release event, first returning step or catch from the recorded release trace independently failed the check.

The rank-one control began returning after 512 ms. In the rank-three control Luke intercepted the hilt after 624 ms and Desann recovered it. These are controlled flight checks with a passive opponent, not comparative measures of duel outcomes.

The ordinary staged bridge repeat after the guidance change placed Luke 80 units below Tavion at 624 ms. Tavion hit Luke at 11136 ms and the fight ended in Tavion's death. The trace recorded six accepted pursuit jumps and eight accepted evasive jumps.

### Enemy search during guided saber flight

In NPC_BSJedi_Default, a living opponent can be reconsidered when no command button is down, no Force power is active, and the search deadline has passed. WP_ForcePowerStart does not mark FP_SABERTHROW as an active bit. Jedi_CombatDistance holds alternate attack while guiding a rank-two or rank-three outbound saber. Returning flight alone therefore cannot suppress this search. The held button and timed release now use the same guided-throw predicate in JKX.

In staged Pit, Desann launched at 8368 ms. The fixture expired his search timer. He kept guiding without rechecking Luke, recalled at 11376 ms, ran a search at 11456 ms with fire still permitted, and caught the hilt at 12144 ms. Luke remained the selected enemy. The verifier rejected both an inserted outbound search and removal of the inbound search. This checks search eligibility with a live opponent. Dropped-hilt pickup and switching between two actual candidates are separate decisions.

The six ordinary fights on the preceding guidance revision 3807663d0 all reached death. Each bridge run sampled Luke grounded 80 units below Tavion at 624 ms. The next hit occurred at 11136, 10896 and 4416 ms respectively. None of the three ordinary walkway runs sampled the grounded reverse separation. Across both placements, 255 ordinary cuts with an observed successor reached their deadline and all 22 early replacements had an event. The archived OpenJK2 walkway decision traces record distance and commands but omit grounded world heights, so they cannot establish matched recovery latency from that separation.

### Enemy selection while disarmed

Jedi_Attack and NPC_BSJedi_FollowLeader request pickup of a stationary hilt. An airborne dropped hilt sets no pickup button. NPC_BSJedi_Default can therefore reconsider a living enemy while the hilt falls. The staged game now uses the pickup request for this decision and for movement toward the settled hilt.

In the blocked ranged Pit fixture Luke slapped Desann's saber down at 1072 ms. A second, closer friendly-to-Luke actor entered view, and the fixture expired Desann's search timer. Desann changed from Luke to the alternate at 1184 ms, before the hilt settled at 1792 ms. The fixture obstructed the pull and expired the search timer again. Desann made no further search during the stationary pickup attempts and recovered the hilt at 6800 ms, 5008 ms after settlement. In the clear control the hilt settled at 1712 ms, was pulled at 1728 and caught at 2256. These cases verify actual target reassignment while falling and suppression of a new search during the obstructed pickup.

Source audit: Jedi_Track and Jedi_Flee are commented out in the retail translation unit. Jedi_FindEnemyInCone is active and called externally by G_ReflectMissile. JKX TrySaberBoltParry currently aims at the designated enemy. The retail alternate-target cone query on an eligible reflection is an outstanding decision difference.

### Reflected-bolt target selection

Outcast G_ReflectMissile gives an accepted held-blade reflection a second decision. Rank one scatters the return toward the shooter. Rank two draws once for a one-in-four aimed return. Rank three aims without that draw. With a combat enemy, three of four aimed choices select that enemy directly. The remaining choice calls Jedi_FindEnemyInCone with the existing enemy as fallback. Its search uses a 1024-unit half-extent box, opposing live actors, origin PVS, a 0.3 forward dot threshold and an unobstructed origin-to-origin shot. The original JKX port selected the nearest qualifying actor. The native policy fixture checks both rank-two outcomes and verifies that ranks one and three consume no rank-selection draw.

In the staged Pit fixture, Desann faced two opponents as an independent E-11 emitter fired at him. His designated enemy remained Luke. At rank three, 28 accepted reflections selected Luke directly; three searches selected the closer alternate in the open lane. Once a solid screen covered the alternate, all six searches selected Luke. At rank one, eight accepted reflections returned toward the emitter with spread. These observations qualify target choice for accepted NPC reflections. The interception chance by difficulty and bolt type, the player's separate reflection path and resulting hit rates were outside this measurement.

### Timed lateral movement during a saber throw

Outcast Jedi_Combat calls Jedi_TimersApply before testing saberInFlight for Jedi_AttackDecide. A thrown saber still permits the timed lateral request and direction debounce. When both side timers are active the left timer takes precedence even if desired yaw suppresses its movement. JKX previously skipped the application of both timers in flight.

In the controlled ranged Pit check, Desann launched at 9984 ms. The fixture enabled chase and supplied a right strafe timer during the throw. At 10096 ms he requested retreat and right movement together, found floor support and accepted the goal. At 10192 ms his X had moved from 860 to 855.51. At the last sampled rightward goal his X was 656.19; he caught the hilt at 11888 ms. Removing the movement requests, flattening the sampled X positions, or removing the catch each failed the verifier. This fixture establishes execution after a timed request; it does not measure the frequency of choosing a strafe in ordinary fights.

The ordinary bridge control ended in Tavion's death. Luke was grounded 80 units below Tavion at 624 ms and their next damaging exchange was at 11136 ms. Of 42 ordinary cuts with a recorded successor, 36 finished and all six early replacements had a recorded event.

### Direct pursuit of a non-character target

Outcast's Jedi_Combat can face a visible damageable object before trying a jump. NPC_FaceEntity aims at its origin, and Jedi_TryJump checks the target's ground state only for characters. JKX previously required an actor for the facing decision and ground contacts for every target. Static objects do not supply that actor movement state.

In the staged Pit nonactor-reach fixture the existing distance check returned 203 units. A hull trace placed Reborn on the walkway at Z 6.08. With a barrier between Reborn and the object, the 1808 ms sample recorded a clear pursuit arc and BOTH_FORCEJUMP1 on both channels. Reborn was airborne at 2000 ms and grounded on object_target at 3008 ms. A separate ordinary Luke–Tavion walkway fight ended in Tavion's death, with 16 ordinary cuts finishing on time, two accepted pursuit jumps and two accepted evasion jumps. That fight did not reproduce the post-trade ledge drop.

### Held Jedi saber reflection rolls

Outcast G_MissileImpact tests defense before G_ReflectMissile aims the return. Rank zero has no successful roll. Rank one draws once with two outcomes. Higher ranks first accept three of four outcomes, then try the rank-one roll if the first fails (seven of eight overall). A failed roll on a blade impact ends the direct missile there. JKX had redirected every eligible bolt and only used rank to aim it. NPC held guards now distinguish a missed guard, a stopped bolt and a returned bolt. The native policy fixture checks the short-circuit draw order and both rejection paths.

In staged Pit, the controlled E-11 emitter fired 56 shots. At rank three Desann aimed 16 directly at Luke and selected the alternate twice in the open lane. Two searches behind the solid screen selected Luke. At rank one he returned two shots toward the emitter. He also stopped two bolts at rank three and two at rank one without returning them or losing health on those shots. The four rank-zero bolts reached his body and each cost eight health. These counts describe the fixture, not the theoretical probabilities. JKX still dispatches this guard check from actor collision. Separate blade-volume interception, weapon exclusions by difficulty and the impact presentation remain distinct qualification items.

### Saber recovery and chase-jump leg poses

Jedi_TryJump excludes the five knockdowns, active get-ups and four active cardinal rolls by the actual lower-body animation. An ordinary saber return is eligible for the short forward jump. JKX previously gated that jump on its combat phase and missed a roll playing independently on the legs. The short-jump path now accepts a saber return and leaves the torso with its move controller. The charged jump's two-channel interruption policy still needs separate qualification.

In the staged non-character pursuit control Reborn took off at 1808 ms and landed on the target. On the second approach the fixture held BOTH_ROLL_F on the legs. Seven pursuit decisions from 5216 through 5808 ms rejected the jump while the sampled roll timer was positive, with no takeoff on those ticks. This is a deliberately imposed roll. A short chase during a naturally playing saber return still needs a matched pose sample.

### Full-body dodge during Force Push recovery

In the medium Pit bridge fight Luke started Push at 72672 ms with a weapon deadline of 73322. Jedi_SaberBlockGo sets weaponTime to the torso timer when a full-body dodge takes over. At 72784 both of Luke's channels sampled BOTH_DODGE_BR, ending at 73234. He resumed attacking at 73248, the first simulation tick after the dodge ended. The verifier now recognizes this replacement only when the requested clip actually starts on both channels. Replaying the trace with an early release at 73232, or substituting a standing leg pose on the binding tick, failed the check in each case.

The repeated bridge fight ended with Luke's death. Luke started 80 units below Tavion at 624 ms and hit her at 10896 ms.

### Chase jump releases the combat duck timer

In Jedi_TryJump the low-health advance, short jump and charged jump all request full forward input and expire the duck timer after accepting the chase. JKX had applied those two commands only to the grounded advance. In the staged Pit control Reborn started with a pending duck deadline at 100000 ms. Before the fix, his clear takeoff at 1808 ms left that deadline intact and forward input at zero. With the same setup, the takeoff expired duck at 1808 and requested forward 127. Reborn was standing on the target by 3008. This changes the accepted chase command, preserving native clearance checks and the separate authored combat-point crouch state.

Ordinary medium walkway trial 3 ended with Luke's death. Four pursuit jumps passed clearance and one was rejected by an entity obstruction. The trial did not contain the specified post-trade ledge drop.

Source audit: Jedi_PlayBlockedPushSound is called by WP_ResistForcePush after a successful Push/Pull resistance. The retail action chooses its pose channels, may penalize movement and weapon use, and starts a three-second individual speech debounce. The native player push path currently applies an impulse and the NPC caster path sets velocity directly. Neither performs the retail NPC target resistance decision. The existing Lightning resistance is a different call path. Push/Pull resistance and its speech still need implementation and observation.

### Jedi resistance to another Jedi's Push or Pull

Outcast ForceThrow tests the defender's equipment, health, ground contact, facing and remaining weapon time. Its NPC cast rolls against three outcomes, with another roll for Desann. WP_ResistForcePush selects the body channels and penalty separately. Luke and Desann can use the running resistance at speed or with rank-three Push or Pull. Its 600 ms weapon hold permits movement. The stationary resistance stops velocity and holds movement and weapon use for 1000 ms, scaled during Force Speed. Jedi_PlayBlockedPushSound requests the unnumbered pushfail cue and reserves three seconds of individual speech time. NPC-to-NPC Push and Pull now run the target decision before applying knockback. The target's rank-three Push knockdown branch selects the fall by crouch, facing and the Desann exception.

In the staged controlled ranged Pit case, Desann cast Pull at 1280, 3472 and 5184 ms. On the third cast Luke entered running resistance, with weapon recovery due at 5784 and a 522 ms voice sample. Luke updated before Desann that tick. At 5200 his torso sampled BOTH_RESISTPUSH with start time 5184, while his legs remained idle. The test restores the passive target to the firing lane after displacement. It verifies the decision and pose, not natural evasion frequency. The stationary and knockdown outcomes and speech suppression still require live checks.

Correction to the preceding source audit: the player targeting in `UseJK2ForceThrow` (now `ForceThrow`) accepts movable props. Its impulse is not a player-to-Jedi implementation. Human casts against Jedi, resistance by the player, the scripted no-penalty path, knockdown ledge responses and effect presentation are separate outstanding work.

### Stationary Pull resistance

With Luke's Push and Pull reduced to rank one, Desann's Pull at 5184 ms selected the stationary resistance. The sampled torso and legs both played BOTH_RESISTPUSH. Both reached frame 20 at 6176, eight milliseconds before the 6184 weapon deadline. Luke exited recovery at 6192, the first simulation tick after expiry. The voice sample lasted 522 ms. This controlled check uses the same Pit lane as the rank-three running-resistance test. It establishes the channels and recovery duration; script repositioning in this fixture precludes using it to measure ordinary pursuit.

### Knockback after failed Jedi resistance

ForceThrow derives strength from caster-to-target distance and power rank. G_Throw scales the three-dimensional impulse by target mass and gravity, adds it to existing velocity, and ForceThrow then applies the upward minimum. Native fixtures check Push and Pull attenuation on both sides of the rank thresholds. The staged medium Desann–Luke Pull test recorded three unresisted throws at 1280, 7680 and 9184 ms. All three met the 200 strength cap and matched the normalized impulse and resulting velocity within 0.002 units/s. At 1280 the impulse was (100.878, 793.240, -45.715) and the resulting vertical speed was 200. The controlled target was stationary at all three casts. Nonzero initial velocity and natural post-throw landing still need runtime coverage.

### Player Push and Pull against a Jedi

Player input now sends a Jedi reached by the direct trace or cone through the same resistance and knockback path as a duelist cast. Retail ForceThrow gives a player caster a second random resistance draw if the first fails. The staged Pit test uses input impulses 54 and 55. With Tavion facing away, rank-one Push at 1136 ms gave X velocity -130.148 and rank-three Pull at 2576 ms gave +479.096. Facing the player, she resisted a Push at 4128 ms. The repeated facing attempts allow the retail random decision to decline resistance. This qualifies combat targeting and these defender outcomes; player resistance to an NPC cast, scripted immunity presentation and paired-lock exceptions remain separate.

### Script-protected Jedi resist without a movement penalty

Outcast ForceThrow checks SCF_NO_FORCE inside its initial box, before aiming, visibility and normal resistance rolls. An ICARUS SET_NO_FORCE now sets or clears the actor immunity bit. A nearby protected saber Jedi takes the resistance pose and pushfail cue while retaining its weapon and movement deadlines. The converter fixture covers both Boolean values. With the player aiming away, the controlled staged Pit test recorded Tavion resisting at 1136 ms, both channels playing BOTH_RESISTPUSH, movement deadline zero and hand-effect deadline 2636. Clearing the flag allowed the next direct Push and cone Pull to displace her. This checks a stationary defender receiving a player cast. An already-moving protected defender and NPC-cast presentation remain unqualified.

### NPC Pull beside a falling protected Jedi

In the staged medium ranged Pit fixture, Desann chose Pull against Luke at 2064 ms. An off-axis Reborn with SET_NO_FORCE played BOTH_RESISTPUSH on the torso while its legs stayed idle. Four consecutive physics samples covered the same uninterrupted fall. Vertical speed changed by -17.056 units/s every 16 ms before, during and after the cast. Height fell from 50.489 to 43.666 across the two steps spanning contact, matching the prior velocity each step within 0.01 units. The movement deadline stayed zero and the hand-effect deadline advanced to 3564. The fixture resets the bystander's fall between opportunities and rejects samples spanning any reset. This measures the protected reaction during motion and does not qualify ordinary chase or landing behavior.

### Player Force input during a paired lock

ForceThrow returns on Pull or Push below rank three during a lock. Rank-three Push clears the caster's lock before the energy check. In staged easy Pit the player and an armed Reborn entered a controlled lock. Rank-three Pull and rank-two Push left both contest frames advancing through nine and eight sampled ticks respectively, with energy at 100 and no cast deadline. Rank-three Push released the player's side, and the Reborn observed the broken link. The charged player spent 15 energy. The depleted rerun released the lock at zero energy without starting a cast. This qualifies the caster-side gate. The locked defender's strong-Push reaction and weapon penalty are separate.

### Defender handling on a lock-breaking Push

ForceThrow checks the defender's lock partner and Push rank after the normal automatic-defense roll. An eligible partner facing a rank-three Push from the other contestant clears the caster's pain debounce and replaces ordinary weapon recovery with 500 ms, scaled during Force Speed. It then runs the existing knockdown or resistance choice. A third party or a rank-three defender cannot claim that shortened recovery. NPC casters now release their own side first so the defender can inspect the pairing during the cast.

Staged easy Pit recorded the player's Push at 6512 ms against a low-rank Reborn. Both resistance channels played and the player weapon deadline was 7012. A second observed draw selected BOTH_KNOCKDOWN1, with both channels reaching frame four. An unsuccessful defense instead gave the Reborn a horizontal impulse and left the player's 650 ms hold. The separate rank-three defender case kept that ordinary hold, and the zero-energy control released the lock without casting. During the NPC lock fixture Reborn pushed at 9072 ms and Luke selected a 600 ms torso resistance. Reloading the paired save reproduced the decision and both actors subsequently attacked. The Force Speed variant and a third-party cast into an unrelated lock remain source-only checks.

### Third-party Push against a locked opponent

The staged outside-lock-push test puts the player in front of a Reborn whose lock partner is Luke. The Reborn has rank-one Push. Three rank-three player casts from the same saved contest used different random offsets. At 6560 ms two selected the third-party resistance branch and one failed the automatic defense roll and received an impulse. On both successful defenses the same contest deadline was still active 16 and 160 ms later. All three casts cost 15 energy and retained the ordinary 650 ms weapon recovery. A failed resistance roll therefore remains a distinct possible outcome.

Force Speed recovery remains open in ordinary player combat. Outcast WP_ForcePowerRun adjusts the time scale toward the rank-dependent speed value. JKX currently scales player movement speed, leaving the SDK clock running at its ordinary rate. A test that manually sets the timescale would exercise the recovery formula alone.

### Unresisted NPC throw against the player

The native Jedi and player receivers now share the ForceThrow distance/rank calculation and G_Throw impulse. Player movement uses idPhysics_Player::SetKnockBack, which preserves an existing movement timer. In staged Pit, Desann cast rank-three Pull at an E-11-equipped player 272.212 units away. The 2176 ms trace recorded a strength of 200, impulse (102.861, 784.682, -219.417), and velocity (102.861, 784.682, 200) after the upward minimum. The player rose and moved toward Desann, travelling 25.99 units over the next 32 ms. This covers the unresisted path against a blaster wielder. Player saber resistance, active counter-Push, and landing reactions are separate gates.

### Saber-equipped player resisting an NPC Pull

The first player-specific counter in Outcast ForceThrow checks equipment, grounding, weapon time, facing, the player's own Push window and the relative power ranks. A successful counter releases the current held-saber move. The stationary and moving resistance share the Jedi leg-animation exclusions. In staged medium Pit, six Desann trials from a saved setup exercised the rank-three player with varied random draws. Three resistance events had a 600 ms weapon hold, no same-tick impulse, and actual BOTH_RESISTPUSH torso playback with independent legs. The E-11 control still travelled 25.99 units over 32 ms. The secondary mutual-push branch, low-rank full-body playback, resistance voice and Force Speed timing require separate qualification.

### Pit ground placement for controlled Jedi tests

The spawn-health fixture supplied the same starting Z at four different floor heights. On all three difficulties the Reborn started at -31.50 over a supporting origin of -23.75, and Desann started at -31.50 over a supporting origin of 8.25. The patrol Reborn started 7 units below its supporting origin. Both fixtures now sweep each actor's hull down the specified column and require a walkable normal and clear standing space before recording a valid placement. The three difficulty health rows passed. The patrol Reborn watched, investigated and acquired the player.

A separate ordinary medium walkway duel (trial 1) confirmed the replacement Reborn at (860, -1092, -31.5) with floor normal (0, 0, 1). Both fighters took off and the fight ended in Reborn's death. All 29 clip requests had outcomes. Five ordinary cuts completed and the sole early replacement was Luke's blade contact. These results identify two embedded test placements, but do not identify the exact run seen on screen.

### Medium Pit repeat qualification at 53251484a

The staged Luke–Tavion bridge and walkway fights ran three times each through death. All 983 AI clip requests had controller outcomes. Of the ordinary attacks followed by another move, 193 reached their deadline and 15 had an identified early replacement. The checker now continues inspecting torso playback through a leg-only pain bind. In bridge trial 3 Tavion took damage at 4416 ms. Her cut stayed on the torso through its 4520 ms deadline while the legs played BOTH_PAIN3. Substituting a single neutral torso sample at 4432 ms in memory made the corrected checker fail at that frame.

| Placement and trial | Defeated | Completed ordinary cuts | Early replacements |
| --- | --- | ---: | ---: |
| Bridge 1 | Tavion | 37 | 3 |
| Bridge 2 | Luke | 36 | 4 |
| Bridge 3 | Luke | 46 | 3 |
| Walkway 1 | Tavion | 3 | 0 |
| Walkway 2 | Luke | 49 | 4 |
| Walkway 3 | Luke | 22 | 1 |

Luke started 80 units below Tavion on the bridge and landed the next hit at 14160, 10896 and 4416 ms respectively. None of the ordinary walkway repetitions sampled the opposite grounded separation. In a separate controlled walkway trial, both actors had already dealt damage before placement. Tavion stood 80 units below Luke at 22032 ms, Luke hit her at 27408 ms and the fight ended in Luke's death. This establishes resumed contact, without attributing the closure to a particular actor's jump.

### Jedi decisions and live facing during sustained Grip

Jedi_FaceEnemy holds the caster's current view at Grip ranks two and three. WP_ForcePowerRun uses the live view on each update for the rank-two cone and the rank-three carry. The attack gate in Jedi_Combat follows evasion and movement timers. JKX now preserves the current caster yaw during ordinary AI turning, samples the live view for Grip, and processes movement timers and the opponent's special move while suppressing held-cast melee attacks.

In staged ranged Pit the controlled fixture turned Desann 30 degrees during a live hold. Before correction, he drifted 8.34 degrees toward the old bearing and Luke's desired facing still followed the cast-start view. At both ranks Desann subsequently held -67.12 degrees and Luke's measured yaw reached 112.88 degrees with Grip still active 300 ms later. The same runs verified Luke's held pose and release and no melee requests during sustained Grip. Rank one still allowed Luke to repel Desann. These fixtures do not exercise every special-move response during a hold.

### Player contact by authored style at dd1f523c3

Medium Pit runs started from the authored player spawn and fed movement and attack through usercmd. Reciprocal health loss occurred in all three styles. The player check now joins each inflicted hit to its active damage-trace pass, victim contact, move identity and actual torso pose at the same simulation time. Transition damage alone cannot satisfy the basic-cut check. Confirmed examples were 22 damage from BOTH_A1__L__R at 9024 ms, 18 from BOTH_A2__L__R at 12688 ms and 36 from BOTH_A3_T__B_ at 8928 ms. Tavion's fast-style opponent also elicited a predicted top guard at 27264 ms: the controller bound BOTH_P1_S1_T_ and the sampled torso played it on that tick. The player's sweep had zero victims there.

### Saber-busy defense reads the playing torso

Outcast Jedi_SaberBusy uses torsoAnimTimer and the actual torso animation. The earlier JKX test used the held-move controller deadline and treated its full-body flag as the spin/special test. The guard decision now reads the torso blend's end and clip, alongside the move's attack/broken-parry state. The native quick-reaction exception and strict greater-than-300 ms threshold remain in effect. The shared animation list matches all 79 distinct Outcast spin, flip and roll names. The special-attack predicate adds the three retail names outside that union. The native combat-policy fixture passed the quick-reaction, broken-parry and 300/301 ms cases.

On the staged build the easy walkway and medium bridge Reborn encounters reached death. Neither produced a busy-guard sample. Those encounters qualify ordinary combat only; the changed decision for an independently bound, long-running torso still needs a controlled runtime observation. A separate authored strong-style exchange on foot produced reciprocal damage, with a 38-damage lateral cut confirmed on the player's rendered torso.

### Occupied torso and quick reactions against a live blade

In the staged Pit near placement, Luke attacked normally while the fixture put BOTH_ROLL_F on Reborn's torso independently of the saber controller. Both difficulties used defense rank three, inhibited offensive attacks and raised fixture health to 1000 so Reborn could face multiple decisions. The ordinary 40-health control died on Luke's first 54-damage hit before a qualifying defensive sample.

On easy, at 4784 ms the torso had 807 ms left and the saber move deadline was zero. Reborn requested a duck against an upper-body threat and played the crouch on his legs the next simulation tick, retaining the same roll binding on his torso. On hard, at 1360 ms Luke's incoming blade triggered the retail quick-reaction exception. Reborn played BOTH_P1_S1_T_ immediately, with 887 ms still left on the preceding roll. The fixture checks actual channels and deadlines in both cases. It establishes the defensive response to the controlled pose, not the frequency of an ordinary Reborn choosing that animation.

### Full-body dodge eligibility during a leg roll

Outcast Jedi_SaberBlockGo checks the current leg roll, knockdown/get-up, duck timer, saber attack/start and actual spinning or special torso pose before replacing both channels with a dodge. JKX now checks those inputs on the held-blade path. In the controlled hard Pit fight Luke attacked normally and Reborn had a timed leg roll independent of his torso. At 6176 ms the other dodge gates passed, but the roll still had 951 ms remaining. Reborn did not bind a full-body dodge. All six observed ordinary cuts with successors completed. A separate hard torso-roll control still produced a predicted parry. These runs establish the roll decision; knockdown, get-up and duck-deadline boundaries have not each been exercised in a live dodge.

### Occupied poses for butterfly and lateral evasion

Outcast Jedi_CheckFlipEvasions and Jedi_SaberBlockGo check the four active cardinal rolls, the actual knockdown or timed get-up, and the eleven special torso attacks. A normal saber attack or start rules out a butterfly, but leaves the legs available for a lateral flip. JKX now makes those choices from the playing channels and shared saber move. The duck timer follows TIMER_Start and TIMER_Done: a further threat cannot extend an active timer, and the deadline tick still counts. The native fixture covers absence and the ticks before, on and after expiry.

On the staged medium Pit bridge trial 1, the trace had 57 independent torso/lateral-evasion samples. Forty ordinary cuts finished and four had a logged contact or pain interruption. Walkway trial 1 had 172 matching full-body butterfly samples. Both fights reached death. The walkway run did not establish a reverse ledge re-engagement.

In controlled hard Reborn tests, the knockdown blocked a body dodge at 5280 ms with the clip due at 6336. The flank trial 2 get-up blocked it at 14608 and 14896 ms with the same clip due at 15884. The initial near test constantly restarted the get-up and timed out at 302 seconds with 32 units of elevation difference and the last hit at 5024 ms. Allowing the clip to finish restored opportunities to fight; the near retry ended before sampling the decision. These checks cover active poses. The difference between an expired get-up and a held final knockdown frame is established in source.

### Low-blade jump selection and wall-run recovery

Jedi_SaberBlockGo reads forward/right movement commands for its conditional charged-jump draw. JKX previously used the SDK moving flag and allowed a selected charge while knocked down. The rank and movement draws now precede the acrobatics and knockdown checks. A rejected charge supplies zero jump input without falling through to an ordinary jump. On the ordinary-jump branch Tavion retains her separate butterfly decision. Jedi_CheckFlipEvasions also excludes an existing wall-run leg clip from selecting a new lateral aerial. In ordinary Outcast pmove, PM_GroundTrace forces that clip airborne with more than 300 ms left. The defensive push-off would require grounded low-blade selection and more than 400 ms left. The independently reached movement-command push-off remains separate. Difference between weapon lockout and saber-move commitment during wall animation channel selection still needs qualification.

The native fixture passed for the rank draws and suppressed charge. Three staged medium bridge and three walkway fights reached death. Of the ordinary cuts with observed successors, 234 finished on time and 15 had a logged interruption. Each bridge run observed Luke on the lower floor and a subsequent saber hit. No ordinary walkway run sampled the reverse post-trade ledge. With controlled separation after the exchange, Tavion stood 80 units below Luke at 18480 ms, Luke hit her at 22640 ms, and she eventually killed him. The wall-lane control also reached death but did not demonstrate a mid-run wall release. These fights qualify continued combat; a suppressed charge during a live knockdown remains fixture-only.

### Direct pursuit from an occupied hull and interrupted combat poses

Jedi_ClearPathToSpot rejects startsolid before accepting a sweep into its target. Its downward support samples accept either a hit or initial overlap. JKX now checks initial occupancy with the native stationary hull query and uses the actor's clip mask for both probes. The ordinary support hit takes one trace; the occupancy check runs only after a downward miss. In the staged Pit near fixture a temporary solid intersected Luke's raised movement hull. He rejected that path at 1088, 1184, 1280 and 1376 ms. After the solid was removed he reached Tavion and damaged her. This directly qualifies initial overlap on the pursuit trace. The support-sample initial-overlap branch is matched in source.

Three medium bridge and three walkway fights reached death across the direct-path builds. The traces included two Force interruptions the verifier had previously missed. On walkway trial two, Tavion cast Push and Luke replaced his lateral cut with the torso-only resist at 15120 ms, 154 ms before the cut deadline. WP_ResistForcePush explicitly overrides the torso for Luke's running resistance. Removing the cast, target resistance event or same-tick pose independently failed classification. Walkway trial one recorded Tavion's own push pose and successful cast at 11472 ms.

On the final build, bridge trial three recorded Tavion's low-blade decision at 34448 ms with incoming height -56.02. She replaced move 80's recoil with a left aerial on both channels, 40 ms before the recoil deadline. Jedi_CheckFlipEvasions preserves the torso for an attack or start; this was a bounce. Removing the decision or changing its prior move failed the verifier. That run counted 98 ordinary cuts finishing and three logged interruptions. The final overlap fixture also passed. No muted OpenJK rerun was needed for these explicit retail branches.

### Reborn saber style follows current rank

Outcast Jedi_AdjustSaberAnimLevel assigns enemy civilians and junior lieutenants fast style and crewmen and ensigns medium style before applying the ordinary offense cap. Tavion and Desann retain their class styles. Four converted Reborn definitions now use the runtime rule. The native fixture covers team, rank and offense. Two staged medium Pit checks used the same Reborn definition against Luke with different spawn ranks. The ensign bound and played BOTH_A2__R__L at 1312 ms. The civilian bound and played a fast basic cut. Both checks required the matching torso pose on the binding tick. The placement trace found floor support, and both actors exchanged attack requests during these checks. Idle style changes during nonweapon poses still need separate qualification.

### Class-specific blade reach during pursuit and contact

Outcast WP_SaberInitBladeData gives Desann a 48-unit maximum, Reborn variants 32 and other classes 40. Jedi_SetEnemyInfo subtracts the wielder's maximum when predicting reach to an actor. JKX previously used 40 for all duelists. The exported class length now feeds predicted reach, blade extension and retraction, held and thrown endpoints, and the corresponding traces. Five staged actor definitions were refreshed. The native sweep fixture passed.

In two staged medium Pit fights, the maximum distance between the sampled hilt and clipped tip was 48.01 across 3,246 Desann poses and 32.01 across 1,438 Reborn poses. Luke measured 40.01 in both controls. Trace coordinates are rounded to hundredths. Desann defeated Luke and Luke defeated Reborn. These fights qualify the endpoints used during combat. They do not independently qualify thrown contact at maximum range.

The floor-support fallback in Jedi_ClearPathToSpot is reached only after the same raised hull has swept through the whole segment unobstructed, without even hitting its target. Placing an ordinary solid at an intermediate sample intercepts the preceding hull sweep. The existing start-overlap fixture therefore cannot demonstrate the support fallback for that same solid. The fallback remains source-matched.

A separate opening-style discrepancy remains. WP_SaberInitBladeData gives an enemy lieutenant the strong opening style after the Shadowtrooper exception, and randomly selects the opening style for ordinary allied Jedi. JKX currently passes style one at spawn for non-Shadowtroopers without a specific override. Later adjustments and opening selection are distinct retail rules.

### Jedi opening style before the first combat adjustment

WP_SaberInitBladeData selects the opening style independently of the later offense cap. Enemy lieutenants start strong unless the Shadowtrooper class rule takes precedence. Ordinary allied Jedi draw from all three styles. Enemy rank overrides precede the Shadowtrooper draw, and the Kyle-class NPC fallback reads the player's selected style. The native policy fixture checks branch precedence and draw consumption. The opening style is recorded at spawn before any decision tick.

In staged medium Pit the same basic Reborn definition with lieutenant rank opened strong and played BOTH_A3__L__R at 1920 ms despite its one-point offense. In two ensign trials it opened medium both times. Luke opened fast in trial 2 and medium in trial 3. A separate ordinary bridge and walkway fight each reached death. Across both, 65 ordinary cuts reached their deadlines and one had a classified interruption. On the bridge Luke was 80 units below Tavion at 624 ms and hit her at 2688 ms. The ordinary walkway run did not sample the reverse separation.

### Style changes while guiding a thrown saber

Jedi_CheckDecreaseSaberAnimLevel checks both attack buttons and the existing weapon timer before pmove advances the saber. WP_SaberLaunch and the guiding pose do not install a weapon timer for the entire flight. JKX now evaluates style before advancing the held move and uses the same outgoing throw input for enemy reconsideration and style. Expired moves no longer reserve style changes just because their phase has not advanced yet. A lock release and its extra finisher delay contribute their saved weapon deadline.

During the sustained rank-two Pit test Desann had primary attack and weapon lockout both clear at 8480 ms. Holding alternate attack advanced the style deadline to 12674 ms. Recall began 3008 ms after launch and catch followed at 3776 ms. No alternate-attack style refresh occurred between recall and catch. Removing the outgoing samples or injecting an incoming hold independently failed the verifier. The changed lock deadline lookup is source-matched; this throw fixture does not exercise a hand-finisher cooldown against a second enemy. Other differences between action timing and weapon timing remain, including independent lateral leg animations and wall-maneuver channel selection.
Both medium Pit trial-one fights reached death. Across the bridge and walkway, 78 ordinary cuts with observed successors finished on time and five had classified interruptions.

### Weapon recovery during lateral wall evasions

Outcast's Jedi_CheckFlipEvasions assigns weaponTime from the legs timer for a clear-lane cartwheel or aerial. A wall run or wall flip instead uses the existing weapon timer to decide whether the torso is available. Losing the wall plays the wall-run stop on both channels without imposing a fresh weapon delay. JKX now tracks the cartwheel deadline independently of the playing legs and lets wall maneuvers use the normal combat animation channels.

In the staged medium Pit walkway wall lane Luke started a left wall run at 6576 ms, lost the wall at 6624 ms and began a strong right windup at 6784 ms. The sampled torso played BOTH_S3_S1__R while the legs continued BOTH_WALL_RUN_LEFT_STOP at frame four, 590 ms before the original stop deadline. Substituting a standing leg pose in that sample failed the verifier. Across that fight 39 ordinary cuts finished and one ended early from pain. In the ordinary bridge fight 22 finished and two had classified interruptions. Luke started 80 units below Tavion and contact resumed at 4400 ms. A voluntary mid-run push-off still needs an observed gameplay case.

### Pit wall lane orientation and sustained contact

The console spawn command defaults each entity's angle to spectator yaw plus 180 degrees. With the test spectator facing 90 degrees, both 768-unit fixture walls crossed the spawn rather than running beside the fighters. Luke's pursuit hull reported initial overlap with the right fixture wall. The earlier wall-stop torso sample is valid for a lost wall; the old lane cannot establish how long a Jedi runs along a continuous wall.

The fixture now sets the intended wall orientation explicitly. At two stations 128 units apart, four native traces must hit the named inner faces about 38 units from the centerline. Three medium walkway trials with the corrected geometry reached death, with no initial-overlap report against a fixture wall. Trial three passed all four face probes. Luke began a leg-only wall run at 14688 ms and followed the wall through 15360 ms, when he jumped off Tavion underneath him. Tavion began hers at 18496 ms and followed the wall through 19312 ms. Both passed the 400 ms minimum elapsed time; neither recorded a voluntary wall release. Across these controlled fights 84 ordinary cuts finished and four had classified interruptions.

### A short chase command when movement rejects takeoff

In Outcast Jedi_TryJump, selecting a short jump sets forward/up, expires the duck timer, draws a 2–5 second retry delay and returns control to movement. JKX had used the takeoff result as the return value of the AI decision, which let navigation replace the accepted chase immediately. The decision now retains forward input and its retry deadline even when the movement code rejects the vertical impulse.

Medium Pit bridge trial two exercised this distinction at 27104 ms. Luke's legs were playing BOTH_CARTWHEEL_LEFT, so the movement code rejected an ordinary second jump. He retained forward input 127, chose no attack and set the retry deadline to 29111 ms. The next route request was at 27200 ms. Removing the forward command or inserting same-tick navigation after the rejection independently failed the trace check.

The ordinary walkway fights also exercised the previously unobserved short chase during saber recovery. Tavion's torso advanced from frame 7 to frame 8 of BOTH_R5_B__S1 as her legs changed from running backward to BOTH_JUMP1 at 10016 ms. Her original torso start (9776) and end (10043) survived the takeoff. Luke also kept BOTH_R3_BL_S1 on his torso at his trial-two takeoff. This covers short jumps; the charged chase uses a separate full-body animation.

Three bridge and three walkway repetitions reached death. Bridge trial three was slow to re-engage. The grounded 80-unit separation at 624 ms preceded the next saber hit at 56256 ms. At both 19 and 37 seconds both actors were grounded with no direct LOS; their hunt decisions resumed combat with no active movement command. The origin of that navigation delay remains open.

### Charged chase arcs that land short of the opponent

In the slow third bridge trial both actors faced the target and tried the seven chase speeds. At 19008 ms Tavion's final arc struck walkable world geometry 248.55 units short. Luke's seven hull sweeps at that separation hit a vertical face. A grounded opponent and a successful destination probe therefore did not establish a traversable arc. Both actors subsequently tried navigation with no active move.

Outcast Jedi_Jump assigns the last tested shotVel even when all seven predictions collided. JKX now accepts that final velocity if the native hull finds a walkable landing short of the target. An initial overlap, a vertical obstruction and missing support still reject the arc. The solver checks initial occupancy, includes monster clip on ascent, and checks for support below a clear endpoint. A test with the retail 500 ms sampling interval rejected every arc in the Reborn object-pursuit fixture. The existing 24 subdivisions resolve the top of the barrier more accurately in native physics. Reborn took off at 1808 ms using the second speed and stood on the object at 3008 ms. The fixture now recognizes the expired duck timer value -1.

With the supported final velocity, the third medium bridge trial resumed damaging contact at 18704 ms, previously 56256 ms from the same start. The first two trials hit at 4400 and 3968 ms. All measured separations began at 624 ms. On trial three Tavion accepted short supported arcs at 4208 and 8912 ms. Her first sampled position after each was still grounded on the upper level. She later moved along the upper floor, regained sight and hit Luke. The improvement is measured across the whole encounter; neither attempt shows a jump landing beside Luke. The native acceptance rule intentionally differs from Outcast for an unsupported final arc.

### Voluntary push-off during a Jedi wall run

Outcast PM_CheckJump processes a new upward movement command during a wall run only for an acrobatic rank with levitation, normal gravity and water below waist level. WP_ForcePowerAvailable always accepts levitation regardless of current energy. The timing window is strictly more than 400 ms from either end of the leg animation. JKX now checks the crewman or above-junior-lieutenant rank exception, gravity and the foot/waist liquid samples on this path. Rank, levitation and both strict timing boundaries passed the native fixture. The liquid and gravity exclusions have source coverage only.

In two controlled medium Pit fights the harness waited for Luke to start his own left wall run. It then presented Tavion on a traced floor ahead of him, added cover, and expired the chase cooldown. The ordinary chase decision supplied the jump input. At 400 ms Luke requested a short chase but stayed on the wall. With the target presented 100 ms later he requested the chase 496 ms into the run, and the ordinary movement path selected BOTH_WALL_RUN_LEFT_FLIP. His departing velocity was (87.50, -150.06, -2.15); vertical velocity was -2.15 immediately before release. His torso advanced from frame 19 to 20 of BOTH_R2_BR_S1 with the same start and end times, while his legs switched to the flip. Removing the release event or replacing the sampled flip with standing legs failed verification. The unmodified lane also ran through death; the voluntary release was observed with a controlled change of target position.

The eligible trial also exposed a verifier omission. At 28448 ms pain reset Luke's move while his original attack remained on the torso. At 28576 ms the defender's blade-contact guard replaced that visible attack and Tavion's matching deflection bound on the same tick. The checker now recognizes the preserved attack pose, leg-only pain and both contact outcomes. Removing the deflection leaves that interruption unclassified.

### Victory after defeating the player and scripted interruption

In the staged medium Pit player run, the player moved forward from the authored start and Tavion landed two 59-damage hits. The second killed the player at 12240 ms. She began gloating at 12256 ms. At 13040 ms she shut down the saber and played victory line 2 (2560 ms). She last attended the corpse at 22944 ms, one decision before the ten-second deadline at 23040 ms. The test uses ordinary damage, with no forced kill or enemy assignment.

In a separate controlled fight Tavion was approaching Luke's corpse when a looping SDK scripted animation took ownership. The corpse reference cleared, the script remained active 1500 ms later, and no further gloat or victory call occurred during the observation. These cases run through `duelist_spawn_runtime.py --gloat-player` and `--gloat-script`. Both passed against the staged gameplay from 940509315.

### Allied blocked-waypoint jump with landing clearance

The earlier Kejim Post follower check already established that Luke requested a retry toward an intermediate AAS waypoint. On the current staged build, lowering the same four obstacles from 168 to 40 units let that decision execute. At 2432 ms, following the player with no combat target, Luke selected the waypoint at (-2357.11, 2272.18, 1748). The player and the final route destination were at (-2560, 2672, 1648.25). The pursuit arc cleared, both channels played BOTH_FLIP_F, and Luke rose from Z 1536.05. At 3008 ms he was airborne at Z 1812.25; at 4000 ms he was grounded on the player's level. With the tall enclosure the same waypoint was retried at 2432 ms and takeoff was rejected. Reproduce with `--kejim-follow-clearance` and `--kejim-follow-route` respectively.

### Pursuit when the destination has no floor

In the controlled Pit object chase the target was raised 200 units above Reborn. A lip blocked his direct approach while leaving the object visible. At 1808 ms all ten offset probes and the probe at the object's origin missed the floor. Reborn stayed grounded and attempted navigation on that decision. The target had no reachable AAS area. After the fixture reset the approach and lowered the same target, Reborn took off at 3312 ms and landed on it. The verifier samples peak height every frame because a short jump can fit between the ordinary one-second diagnostic samples.

Both `--unsupported-chase` and the original `--nonactor-reach` passed. Retail falls back to the enemy origin after the ten misses and may assign the seventh velocity even after an obstruction. JKX enforces the requested unsafe-landing rejection. This case verifies a missing **destination** floor; a wall intercepting an arc to a supported destination is a different case.

### Final chase arc intercepted by a wall

On the seventh speed, Jedi_Jump uses the original launch velocity even when its prediction hits a wall. JKX now evaluates the remaining flight after an upright world-wall impact using the native monster slide velocity and a swept hull under gravity. A walkable world hit within the 128-unit drop allowance qualifies the original takeoff. Initial overlap, monster clip, a second wall, or a missing floor still rejects this fallback. This is a landing prediction, not steering or a change to collision response.

In medium Pit bridge trial three Luke was grounded at Z -111.75 before the decision. At 5184 ms his 800-unit/s prediction hit a vertical world face 263.62 units from the destination. The slide had floor support and Luke took off. At 5920 ms he was grounded at Z -31.75 on the upper level. Tavion hit him at 7728 ms, 7.10 seconds after the measured separation (previous build 18.08 seconds). The fight ended in Luke's death. Of 54 ordinary cuts with a successor, 51 finished and three were interrupted by pain. Removing the qualifying arc from the trace caused the verifier to reject the launch. The Pit unsupported-destination control also passed on this build. These are outcomes for this placement and trial.

### Water depth during an active wall run

Two medium Pit walkway trial-three controls introduced a 200 ms water volume during Luke's left wall run. Both received the chase command at 15184 ms, 496 ms into the clip, with wet feet at Z 39.01. With a dry waist at Z 65.01, Luke pushed off and kept the recovering torso. With his waist submerged he stayed on the wall and retained forward input 127 with a chase retry deadline of 18059 ms. Reproduce using `--wall-lane --wall-chase feet` and `--wall-lane --wall-chase waist`. The opt-in diagnostic samples the same points as the movement decision.

Zero gravity is a separate movement rule. In retail PM_CheckJump, nonpositive gravity traces eight units behind the actor and can push the actor forward. The installed doom_shields BSP contains global target_gravity_change entities setting 0 and 800, plus Reborn and Shadowtrooper spawners. That inventory does not establish whether the actors are alive when the trigger fires. The shared SDK UpdateGravity coerces zero to one and does not reset each living AI's physics gravity. Changing the console cvar in an existing Pit duel therefore does not qualify zero-gravity movement.

### Switching enemies during saber lock finisher recovery

PM_SaberLockBreak applies a full HOLD to the release clip. PM_SetAnimFinal includes the final source frame in the timer. The native animator's end time for the single-frame BOTH_D1_TL___ was its start time. The shared controller now computes the hold from frame count and the rounded frame interval and uses the same duration when restoring the release pose.

In the staged medium Pit lock Luke killed Reborn at 2576 ms and acquired a second Reborn on that tick. The release pose ended at 2610 ms (previously 2576). Five decisions from 2624 through 3024 ms reported a busy weapon against the new opponent. The extra 500 ms expired at 3110 ms. Luke began his next windup at 3136 ms and its cut at 3872 ms. Reloading mid-lock reproduced the finisher and recovery check. Reproduce with `saber_lock_restore.py --lock-only reborn --expect-finisher hand --next-enemy --rng-offset 12` and the retail Q4 path.

### Who can be present during the Doom Shields gravity change

The retail `doom_shields` entity lump links Galak's `NPC_target` to `damage_level`. The matching script runner calls `doom_shields/damage_level`, whose compiled script uses `gravity`. Entity 108 is the global zero-gravity receiver. Entity 1659 restores 800 through `gravity2`. The script references `spawn_squad18` and `spawn_squad19`. Their four NPC receivers (130, 1049, 1050 and 1051) are Mark I droids. The two Reborn (154 and 999) and the Shadowtrooper (164) are activated separately by the ordinary `trigger_once` brushes `*54` and `*56`. None of the three has an authored death target that directly gates the gravity change. This establishes that the switch does not spawn a Jedi. Whether a previously activated Jedi survives into the zero-gravity encounter still needs a gameplay observation.


### Pit qualification after the lock recovery and pursuit changes

All six ordinary medium Luke and Tavion fights ran to death on gameplay revision `7c761f2fe`. The built and staged JKX game DLLs had SHA-256 `ddc17cea0a55f46f9ad4d8f38070a75a471c07d8d6f5f5f0d3aa9779aafdf78e`. Run `pit_saber_exchange.py --native-only --battle PLACE --trial N --q4 PATH` for each row. The timings below begin at a sampled grounded separation and end on the next damaging saber hit.

| Placement | Trial | Defeated | Cuts reaching deadline | Early replacements with a cause | Time to next hit after separation |
|---|---:|---|---:|---:|---|
| Bridge | 1 | Tavion | 22 | 2 | 3.776 s |
| Bridge | 2 | Luke | 64 | 2 | 3.344 s |
| Bridge | 3 | Luke | 51 | 3 | 7.104 s |
| Walkway | 1 | Luke | 38 | 3 | 8.080 s |
| Walkway | 2 | Tavion | 89 | 7 | No qualifying separation observed |
| Walkway | 3 | Tavion | 74 | 6 | No qualifying separation observed |

On the bridge Luke began 80 units below Tavion at 624 ms in every trial. Walkway trial one also passed the stricter two-way trade check: both actors dealt damage before Tavion dropped 90.9 units below Luke. She hit him again at 27568 ms. All 361 ordinary cuts with an observed successor had a classified outcome. This measures the two reported stalls and early animation replacements in these fights.

The controlled near-placement fights used the native opponent hull for floor and overhead clearance. Both Reborn and Desann started at (860, -1092, -31.5) on an upward normal. Reborn took off twice with BOTH_JUMP1 and died in combat. Desann jumped and defeated Luke. The playback verifier found one classified early replacement in each fight.

The two authored-start player exchanges failed the reciprocal-damage gate on this revision. With aimed movement the player had 39 attacking sweep passes, five testing posed geometry, with no body or blade contacts. Tavion hit for 95 at 10016 ms. With strong style and on-foot lateral cuts the player had 53 attacking passes, including 12 with an obstructed hilt and three testing posed geometry. Again no pass found body or blade contact; Tavion hit for 37 and 95. These checks do not distinguish an accurate miss from a pose or sweep error. Compare the endpoints with the posed target at those candidate passes before changing AI or damage.

### Player cut endpoints against Tavion's posed model

The opt-in battle log records the world-clipped ray in the target's model coordinates, segment overlap with the render bounds, hits on the native posed model from either end, and the number of body intervals recovered by the contact resolver. The direct model queries and interval recovery share the native posed collision mesh. Agreement checks the interval logic; it cannot independently establish the accuracy of that mesh against Outcast.

On a fresh aimed authored-start run, 48 candidate rays reached Tavion's broad phase. Twenty crossed the render bounds. Two intersected a posed triangle. Both produced body intervals and damage: 8 at 12192 ms and 38 at 19040 ms. Tavion hit the player twice. The on-foot strong-style run failed reciprocal damage. Of its five candidate rays, two crossed the bounds at 38496 ms. Neither segment hit the posed skin from either direction. Neither produced a body interval. The other three missed the render bounds. Thirty-two of 71 attacking passes were blocked from the actor center to the hilt. Both logs accounted for every candidate query. These are new fights; the earlier traces did not record ray endpoints.

### Zero-gravity short chase with and without rear support

Outcast's Jedi_TryJump requests forward/up for a short obstructed pursuit. PM_CheckJump consumes that up input before considering ordinary wall maneuvers in nonpositive gravity. It sweeps the actor hull eight units behind the view direction. A hit adds half the integer JUMP_VELOCITY (112 units/s) along that direction and restarts BOTH_FORCEJUMP1 on the legs. The staged JKX test uses the SDK gravityDir spawn key on Reborn so the other actors and the map keep their ordinary gravity.

In Pit at 1808 ms the hull hit the rear wall at fraction 0.4769. From rest the impulse gave velocity (-110.08, 0, -20.64), the leg clip played, the character jump sound lasted 444 ms, and the actor traveled (-3.52, 0, -0.66) in two frames. Removing only the rear wall produced fraction 1 and no impulse; the short pursuit still retained forward input and set its retry deadline. Both variants passed duelist_spawn_runtime.py --zero-gravity-chase wall/open. The ordinary --nonactor-reach control still took off, landed on the target, and rejected a second chase during a roll. This qualifies the actor movement rule. Map-wide gravity switching, long zero-gravity chase trajectories and the presence of a surviving Jedi during the Doom Shields switch remain separate.

### Long chase launches with individual gravity

In retail Jedi_Jump the vertical launch correction uses NPC player-state gravity. EvaluateTrajectory evaluates TR_GRAVITY against the global g_gravity instead. For an actor with individual zero gravity in an ordinary room, the AI can therefore predict a floor impact even though the actual launch has a constant velocity. JKX now preserves these two inputs. The existing supported-destination requirement still applies.

With duelist_spawn_runtime.py --zero-gravity-chase long, the staged Pit actor had zero gravity and the world had 1066. The 300-unit/s prediction hit the world floor. Reborn accepted a 500-unit/s shot toward an offset 160 units forward, 30 sideways and 24 up. On two runs (opposite lateral offsets), the actor traveled 15.56 units forward, 2.92 sideways and 2.33 up in 32 ms, consistent with the assigned velocity. The test measures decision and launch; it does not exercise Doom Shields' global switch.

Ordinary non-actor pursuit passed. The unsupported-destination test rejected the missing floor, but its subsequent supported recovery varied: one run selected a short jump blocked by an entity and missed the fixture's takeoff deadline. The repeat selected a charged jump at 3312 ms and passed. Bridge trial three again reached a death, with contact 7.104 s after the 80-unit separation; 51 observed cuts finished and the three early replacements were due to pain.

### Jedi movement timer expiration

Outcast's TIMER_Done keeps an assigned timer active at the exact deadline. JKX now uses that boundary for chase retry, jump facing, walking, taunting, strafing and retreat holds. In the staged Pit retry fixture, Reborn hunted the target at 2048 ms with the retry timer still active and requested the short jump at the next decision, 2160 ms. The rear hull trace had fraction 1, so the request produced no wall impulse. The native combat policy fixture passed and the medium walkway trial 1 reached Luke's death. Walking and taunting deadline checks are native fixtures; the ordinary fight does not isolate those deadlines.

### Direction changes and movement holds

Both axes of Jedi_DebounceDirectionChanges use named timers. The native lateral fixture reversed the request during a held left strafe. The right request still produced zero at the neutral deadline (1120 ms), took effect at 1121, persisted without input through 1371, and cleared at 1372. The sequence consumed three duration draws. Forward/backward pursuit and wall-run speed selection now read their movement holds with the same inclusive deadline.

Two apparent pursuit gaps in an inventory of the retail functions are unreachable in Outcast SP. The only Jedi_Track call in Jedi_Combat is inside a block comment, after the hunt branch. Jedi_Flee is file-local with no caller. Neither is a missing active duel decision.

In staged Pit bridge trial 2 Luke was 80 units below Tavion at 624 ms. Tavion hit him at 3968 ms and the fight reached his death. Of 66 ordinary cuts with successors, 64 reached the end and two were interrupted by pain. The trace recorded nine accepted pursuit jumps and six accepted evasive jumps.

### Grounded Reborn and ordinary Pit fights on 97155c6fa

The medium walkway trial used Reborn's actual hull. It settled on world geometry at Z -31.75 from the verified clear placement (860, -1092, -31.5), with a vertical floor normal. The first live inventory sample placed him at (804.32, -1126.76, -31.75), over 65 units horizontally from spawn. Later samples reached the adjacent floor at Z -23.75. At 7088 ms he struck Luke for five damage. Luke eventually killed him. Of the 27 ordinary cuts with successors, 25 finished and the other two ended on blade contact and pain. This rerun establishes grounding, travel and combat for the ordinary replacement on the walkway; it does not retrospectively establish the placement of earlier fixtures.

All six medium Luke–Tavion fights used the same revision. Each ran through a death. "Finished" counts ordinary cuts with an observed successor. Every early replacement had a recorded cause.

| Placement | Trial | Defeated | Finished | Early | Observed ledge separation and next damaging hit |
| --- | ---: | --- | ---: | ---: | --- |
| Bridge | 1 | Tavion | 22 | 2 | Luke 80 units below at 624 ms, Tavion hit at 4400 ms |
| Bridge | 2 | Luke | 64 | 2 | Luke 80 units below at 624 ms, Tavion hit at 3968 ms |
| Bridge | 3 | Luke | 51 | 3 | Luke 80 units below at 624 ms, Tavion hit at 7728 ms |
| Walkway | 1 | Luke | 38 | 3 | Tavion 90.9 units below at 19488 ms, Tavion hit at 27568 ms |
| Walkway | 2 | Tavion | 89 | 7 | No qualifying grounded separation sampled |
| Walkway | 3 | Tavion | 19 | 2 | No qualifying grounded separation sampled |

Desann's medium ranged-placement fight used the same hull check and finished with Luke's death. Forty-five ordinary cuts reached their end and four had logged early replacements.

The source review of named timers found additional exact-deadline differences in CombatDecisions (now `Combat`) (roaming and Grip recovery), SetDefenseTimers (parry renewal), the Lightning hold in UpdateForcePower, victory expiry in UpdateGloat and speech eligibility in JediGripTaunt/JediTauntEvent. Outcast tests named timers with TIMER_Done there. Its team speech deadline and native weapon/animation times have their own comparisons. The six fights above do not exercise these exact boundary cases individually.

From the authored start the human-input fixture advanced on foot. Tavion first damaged the player at 7456 ms and the player first damaged Tavion at 7840. Six player passes dealt damage. Eight of the 49 candidate rays hit posed triangles, and all eight produced body intervals. Tavion killed the player at 19744 ms. The fixture completed 61 input intervals.

### Named timers in Jedi decisions, patrol and Force commands

In the retail decision code, an assigned named timer remains active at its deadline. The chase/footwork rule now also covers parry hold and recalculation, patrol watch, roaming aggression, victory expiry, chatter, Grip input/recovery and the Lightning command hold. The native speech cases check that the exact chatter deadline suppresses both the line and its random selection; one millisecond later a line can be selected. Team and individual voice deadlines retain their separate retail comparisons.

The staged rank-three Grip check observed five damage ticks, 191 hold samples and a release. The target rose 139.11 units and moved 60.31 units horizontally during a hold. This demonstrates execution after the timer change. It does not isolate an exact-deadline decision for every consumer.

One remaining decision/execution distinction surfaced in the source audit. Jedi_CanPullBackSaber checks the blocked-parry flag together with parryTime before requesting a grounded hilt. NPC_BSJedi_FollowLeader clears the flag before that decision. JKX RequestsHiltPickup currently gates on the playing broken-parry move. Retail wp_saber also checks the move during actual retrieval. Qualification needs to distinguish the decision to approach the hilt from the ability to pull or catch it.

Desann's rank-three Lightning began at 4256 ms, entered its sustained torso clip at 4368 and released at 6368. The controlled ranged test reached its five-minute limit with scripted Luke on 250 health and Desann on 625, grounded eight units apart vertically, at goals (827.3, -1353.4, -23.8) and (860, -1092, -31.7). There was no damaging saber exchange; Luke resisted the Lightning. In the patrol rerun, Reborn first watched without acquiring the stationary player, then investigated once, and acquired him on the third investigation. Victory save/load preserved the same corpse reference and 11376 ms deadline, then cleared the reference after expiry.

### Selecting a dropped hilt during recoil

NPC_BSJedi_FollowLeader clears saberBlocked before testing retrieval. Jedi_Attack returns during pain before reaching that test. PM_SetSaberMove clears the NPC block event when entering the broken-parry move, while WP_SaberPull and WP_SaberCatch continue checking the move itself. JKX now allows an eligible grounded hilt to become the movement goal before the broken-parry animation ends. The actual pull still waits. The native policy fixture covers a fighter in pain and followers with and without enemies, including the named actors' pain exemption.

In the staged Pit reload fixture, 35 falling-hilt samples matched across save/load. Desann's hilt settled at 2320 ms, was pulled at 2336 and caught at 2736 on both paths. With a solid placed over the settled hilt, it settled at 1872 and recovered at 6880 without a pull through the obstruction. The latter diagnostic ended at its 18-second observation limit with both fighters on the same floor; the last logged exchange was Desann hitting Luke for 76. These checks qualify physical retrieval; neither recorded a hilt settling during a playing broken-parry clip. The higher-level decision priority relative to ordinary combat movement still requires examination.

### Movement ownership while a grounded saber is obstructed

Before this change Desann ran ordinary enemy footwork at 2080, 2176 and 2288 ms while requesting his obstructed hilt. Jedi_Attack instead gives the hilt priority and still considers evasion against a saber opponent. FollowLeader tries the route and, on failure, can face and attempt a jump to the hilt. JKX now selects these branches on the behavior tick. Hilt physics continues on each simulation frame.

In the staged 18-second blocked-hilt fixture, Desann made 51 decisions from settlement at 1616 ms until recovery at 6624. He selected the hilt on all 32 decisions outside pain. None of those ticks ran ordinary footwork, hunt or target search. The other 19 fell within two recorded pain holds. The prior assertion incorrectly prohibited even the four target rechecks during pain, when the hilt was no longer requested. The revised check accounts for each eligible tick. Both fighters survived the short observation on the same floor. Fifteen ordinary footwork ticks during pain remain a separate discrepancy with Jedi_Attack's initial pain return.

### Pain decisions and the actor's behavior clock

Jedi_Attack checks pain before combat and hilt pursuit. On each such decision it rolls whether to face the enemy, updates angles and returns. NPC_BSJedi_Default may still recheck its target afterward. NPC_Think schedules the next decision on the actor. Changing targets does not clear that deadline. An intermediate staged trace exposed two switches within 16 ms that previously reran Desann's decision. The test now checks each actor's clock across opponent changes.

With the settled hilt obstructed, Desann made 34 hilt decisions and 16 pain decisions. He requested facing on 11 pain ticks and held on five. Ordinary footwork had run 15 times in the previous test and ran zero times between settlement and recovery on this build. The hilt settled at 1872 ms and recovered at 6880. Both actors survived the short diagnostic. They finished on the same floor with Luke at 55 health and Desann at 391. Desann dealt the last 68 damage at 19456 ms.

In an ordinary medium Pit bridge fight Luke started 80 units below Tavion. Tavion hit him at 9520 ms and eventually killed him. Thirty-four ordinary cuts completed; one was replaced by a logged jump attack. The test observed three accepted pursuit jumps and five accepted evasive jumps. These observations qualify decision suppression during pain, not physical stillness under knockback or exact pose parity for every pain animation.

### Jedi combat decision order (2026-12-07)

- **Native Q4 equivalent, chase and landing.** During a chase jump, Combat faces the opponent and calls AttackDecide before ordinary hunt, roam and strafe logic. ThinkNPC clears the chase timer on native grounded support. The blocked-path Hunt snapshots the owning route and waypoint before MoveToEnemy can replace them. Successful navigation or a held route consumes this decision.
- **Source-matched, expired parry.** Outcast clears a pending block direction before hunting when parryTime has expired, except for attack bounce and broken parry. JKX delivers contacts to the move controller, selects counters from its current move and gates ordinary cuts on the parry deadline, and advances a committed guard in UpdatePhase. There is no outstanding direction field to clear. The exact expiry tick during a blocked hunt has not been isolated in a fight.
- **Missing retail position update.** After a failed hunt falls through to ordinary combat, both games refresh the sight timestamp. Outcast also copies the enemy origin for a non-client enemy or when both actors have ground support. Q4's UpdateEnemyPosition writes lastKnownPosition on visibility or a forced update, subject to its origin lock. An unseen, grounded opponent can therefore leave different stored positions. Outcast's Jedi_Track caller in this path is commented out. A change to the actual route from this discrepancy has not been demonstrated.
- **Baseline and timer extraction.** Ten compiled single-tick replays used the same inputs and random draws against the original and extracted Combat bodies with controlled world queries. Requests, ordered movement calls, key writes and random draws matched. The ordinary bridge fight reproduced all 2,326 selected decision and movement trace lines, including 120 hunt returns and 31 airborne returns. The baseline walkway playback check flagged Tavion starting BOTH_D1_TR___ before recoil expiry. It remains a separate playback finding.
- **Distance and attack arbitration.** CombatDistance returns the attack button generated by a close taunt or Pull. Combat samples strong Grip again after that phase, faces or evades, applies lateral timers, then arbitrates the saber request. The controlled replay observed a newly started strong Grip hold yaw and withhold the swing. With AttackDecide returning HOLD, the close-taunt and attack-enabled Pull cases each produced CUT. At the exact strafe deadline the lateral request was still active. One millisecond later the replay released it and resumed the strafe-selection draws.
- **Airborne hunt difference, source only.** Outside a timed chase jump or strong Grip, retail still checks the direct path when the actor is falling. Under downward gravity JKX requires ground support or a wall run before testing that path. An ordinary airborne decision can therefore reach the combat timers without first considering a blocked hunt. Its effect on the subsequent landing or route has not been isolated.
- **Missing blocked-strafe reset.** After a rejected final movement direction, Outcast clears both strafe orders and can retry macro navigation. JKX uses the Q4 ground probe and MoveTo. ApplyStrafe stops an owned invalid strafe goal, but leaves the left/right order deadlines in place. A later decision can retry the same side until expiry. The retention is source-confirmed; its effect on a particular encounter remains unverified. Any correction should use Q4's existing route and support queries.
- **Open playback finding.** On the baseline walkway at 47,344 ms two blade-contact binds reached Tavion on the same tick. The first started BOTH_B1__R___, due at 47,444 ms. The second started BOTH_D1_TR___ immediately. Luke dealt the lethal hit at 60,128 ms. The fight completed, but the recoil invariant failed. Whether retail allows that second contact to replace recoil needs separate contact-resolution evidence.

Final qualification on the staged Release DLL matched the pre-refactor trace event-for-event on both placements: 2,326 selected events on the bridge and 2,108 on the walkway. The walkway included 66 hunt and nine chase-jump returns. Both runs reached a death. The walkway recoil check still failed with the same two binds. All eleven controlled decision cases matched across the baseline and both extractions. Fresh clangd diagnostics reported no errors, and the native combat policy, saber sweep and move-table fixtures passed. To repeat the ordered comparison, supply a saved log from the same placement and settings to `pit_saber_exchange.py --native-only --battle <placement> --compare-combat-log <baseline-log>`.

### Contact-driven recoil (2026-12-07)

The walkway trace establishes one fresh interception at 47,344 ms. The two binds previously described as two contacts came from different paths. After submitting Tavion's new cut, ThinkNPC used the previous clash's 250 ms stagger deadline to bind a bounce. ResolveContacts subsequently found Luke's blade and selected the glancing deflection. The player weapon contained the same deadline-driven bounce. Outcast consumes a pending blocked attack in PM_WeaponLightsaber and clears saberBlocked after processing it. It does not infer a new impact from the time remaining on an older one.

Both wielders now receive held recoil through contact resolution. A weak attack stopped by a passive guard receives its ordinary bounce there; a successful follow-through receives none. The playback gate that rejects interrupted recoil remains enabled. The pre-change trace also contains a premature Tavion bounce at 22,240 ms. The contact-only Release build completed the ordinary walkway duel through Luke's death and passed the playback gate.

### Jedi combat navigation corrections (2026-12-07)

The prior combat-flow comparison left three behavior differences open. A Jedi falling in ordinary gravity previously skipped the blocked-path hunt entirely. Outcast still considers routing there. JKX now permits the hunt, while the existing Q4 ground and wall checks in TryJumpChase retain ownership of takeoff. After an unsuccessful hunt, Outcast updates enemyLastSeenTime and, for client opponents, copies the position when both actors have support. JKX previously refreshed only the time at this point. It now writes the native enemy memory subject to lockOrigin. The combat policy fixture exercises both unsupported sides, a non-actor opponent and locked memory. Enemy memory has not been independently observed across a controlled failed hunt in Pit.

A rejected timed strafe previously kept both retail strafe orders live. ApplyStrafe now expires them on a failed local hull or floor probe. A strafe-owned movement goal can yield to native pursuit. TimersApply excludes scripted movement. Ordinary bridge and walkway fights recorded 39 and 10 unsupported hunts with no second airborne chase launch, and 18 and 4 rejected strafes respectively with both orders cleared. Luke hit Tavion at 6992 ms after starting 80 units below her on the bridge. Both fights ended in Tavion's death. The ordinary walkway run did not reproduce the post-trade elevation split. There were no unexplained early cuts in either fight. A medium-style player cut in the authored-start exchange dealt 38 and 76 on successive damage passes.

### Clash feedback and paired lock evidence (2026-12-07)

WP_SaberDamageTrace emits feedback at an intercepted firing blade even if the defender does not bind a new guard animation. JKX previously emitted feedback from the winning animation response. The resolver now processes confirmed powered intersections separately. Reciprocal sweeps of one pair yield one effect, and a second attacker reaching the same guard owns a distinct impact. The native sweep fixture checks this in both traversal orders. The existing screen flash still uses a single time and position, as in Outcast. In a three-Jedi Pit fight the instrumentation recorded 19 impacts across both opponent pairs. No tick in that fight contained independent simultaneous impacts against the same defender. That case has deterministic pair-selection coverage only.

The controlled post-trade walkway fixture put Tavion 80.1 units below Luke at 14720 ms. Damage resumed at 34704 ms and the fight played through Luke's death without an unexplained cut replacement. In the three-Jedi run the final-step clearance check also exposed an obsolete fixture assumption. Expiring a blocked strafe allows the next evasive strafe before the original movement deadline. The separate noStrafe cooldown still applies to an ordinary strafe.

**Parried body damage.** In the three-Jedi Pit fight, the second Luke's moving blade entered Tavion at fraction 0.0396 and reached her guard at 0.7195. She bound BOTH_P1_S1_BL at 9680 ms yet lost two health from that attacker on the same tick. The existing fraction test alone explained the result. WP_SaberParry explicitly calls WP_SaberClearDamageForEntNum even when the body was reached earlier. JKX now removes that victim's accumulated samples on a successful ordinary parry, knockaway or stopped weak cut. Broken-guard follow-through, other victims and the retail exception for realistic combat above level one keep their own damage tests. With the correction the same attacker, defender, time and contact fractions reproduced. The parry removed the 3.00 raw damage and no health was lost to that attacker. Luke's later parry contact at 15360 ms also cleared. The fixture checks each clearing against the actual damage events.

### Held saber, lock and flight qualification (2026-12-07)

- **Held moves and contact.** The move-data fixture matched 118 complete rows, 64 quadrant transitions, seven lock entry cuts and all 50 spin clips against local Outcast SP. The player replay advanced all seven directional cuts and resumed the saved overhead strike on frame five. Guard and missile fixtures retained the automatic, manual, grace-period and expired-block outcomes. The sweep fixture retained the ordered body/guard, two-victim, idle-blade, near-miss and floor-clipping cases. Adding the old two-health hit to a copy of the corrected three-Jedi trace, with all clearing diagnostics removed, made the independent playback check fail at 9680 ms.
- **Pursuit.** At 528 ms on the bridge the old build skipped Luke's blocked-path hunt while he was falling; the corrected build queried areas 284 and 285 and issued no jump. The final bridge fight resumed damage at 6992 ms. In the controlled walkway fight Tavion was 79.9 units below Luke at 13840 ms and hit Luke at 19088 ms. Neither fight had an unclassified cut interruption.
- **Player styles.** In separate authored-start input runs a fast overhead cut hit for 7 and a medium overhead cut hit for 57 and 35 on successive passes. In the strong lateral run the player landed eight damaging passes; Tavion never hit back, so the reciprocal-damage assertion failed. The stationary fast and strong runs never reached Tavion's posed body at all. Those runs do not establish failed hit registration.
- **Paired locks.** The previous axial placement assertion failed for Tavion because the actors had moved sideways before lock entry. The measured center distance was 32.434. The separation along the contacted face matched 32.125 within the original 0.002-unit tolerance. The revised fixture checks that face using both pre-trace origins and the native trace normal. Against Luke, Tavion replayed 292 paired poses through release after losing at 3360 ms. Desann and Reborn also reproduced contest inputs and release across reload. Replacing a lock pose with pain on neither, one or both participants exercised all four interruption cases.
- **Flight.** The three throw ranks passed launch, steering and catch; outbound and returning saves restored audio and caught at 4464 ms. A returning blade struck Luke's posed body at 4016 ms, switched off and dropped, but that did not exercise the direct hilt trace. For that separate case the fixture gives Luke time to ready the guard away from the outbound path, then places him ahead of the returning hilt with no inherited fall velocity. The hilt struck his guard at 4640 ms; it dropped on the same tick and was subsequently caught. The direct-impact assertion is unchanged.
- **Galak Mech.** The actor is available in staged Pit. Its shield deflected the throw while up, exposed armor took damage, and a recharged shield absorbed the test hit both live and after reload. The mixed sample reached antenna then neck armor; the fixture requires antenna then torso. The antenna-only trajectory missed and health stayed at 976. Both antenna checks and the remaining Galak implementation are deferred to the `doom_shields` campaign port (Doomgiver's Shields, mission 20). Kyle faces Galak there. Pit saber-duel acceptance is independent of this boss encounter. No collision tolerance or trajectory change is justified by these samples.

### Active AI_Jedi source inventory

Current aggression bounds use the retail lower and upper thresholds. EvasionSaber owns the approach-defense decision, while DodgeEvasion handles an instant shot. Jumping owns ongoing chase-jump facing. Combat still owns attack arbitration on that tick. The [Jedi NPC function and variable crosswalk](jkx-jedi-source-inventory.md) links the current decision owners, timers and actor state to Outcast.

December 8 naming and chase-facing checks on the staged Release module: in the Pit bridge fight Luke started 80 units below Tavion and hit her at 6,992 ms. On the walkway, Tavion damaged Luke at 25,120 ms and both remained alive at the 30-second observation limit. That run did not reproduce the paired grounded ledge sample. In the controlled follower test the Jedi reached the leader’s level from 80 units below, while the no-acrobatics control stayed at the lower elevation.

The local Outcast SP AI_Jedi.cpp has 55 function definitions after excluding comments and the local DuelTraceEnabled instrumentation. The table assigns each to an implementation or an explicit investigation. It indexes evidence by behavior; an observed fight does not prove every conditional inside its routines. The two NPC_BSJedi entry points are dispatched separately in NPC.cpp. External users of this translation unit also include spawn, damage, missile reflection and Force code.

| Retail definitions | JKX implementation or audit finding | Evidence and limits |
| --- | --- | --- |
| NPC_ShadowTrooper_Precache, Jedi_ClearTimers | Shadowtrooper assets and Jedi spawn/decision timers | Cloak sound was exercised. See the spawn and force-crystal findings below. |
| Jedi_PlayBlockedPushSound, Jedi_PlayDeflectSound, NPC_Jedi_PlayConfusionSound | ResistJediThrow/PlayThrowResistance, PlayDeflectSound, ResistMindTrick | Push resistance, reflection and mind-trick tests cover event selection. Audio duration depends on the actor's retail voice set. |
| Jedi_Cloak, Jedi_Decloak, Jedi_CheckCloak | SetCloaked, CheckCloak | Shadowtrooper cloak, pain and save/restore checks. |
| Jedi_Aggression, Jedi_AggressionErosion, NPC_Jedi_RateNewEnemy, Jedi_BattleTaunt | Aggression, RateNewEnemy, UpdateGloat, BattleTaunt and JediTactics policies | Patrol erosion, target acquisition, combat speech and exact timer tests. |
| Jedi_ClearPathToSpot, NPC_MoveDirClear, Jedi_HoldPosition, Jedi_Move, Jedi_Hunt, Jedi_Retreat, Jedi_Advance, Jedi_Strafe | ClearPathToSpot, Hunt, MoveToEnemy, TryFootwork, RequestStrafe, ApplyStrafe and SDK movement | Direct and blocked approaches, world and actor obstacles, unsupported destinations, Kejim intermediate waypoints and Pit ledges. Hull sweeps establish local clearance; navigation outcomes also depend on native AAS. |
| Jedi_AdjustSaberAnimLevel, Jedi_CheckDecreaseSaberAnimLevel | AdjustSaberAnimLevel, CheckDecreaseSaberAnimLevel | Rank fixtures and opening, ordinary, locked and thrown-saber style traces. |
| Jedi_CombatDistance, Jedi_SetEnemyInfo, Jedi_FaceEnemy, Jedi_DebounceDirectionChanges, Jedi_TimersApply, Jedi_CombatTimersUpdate | CombatDistance, predicted position and reach, FaceDuelOpponent, TryFootwork, TimersApply, ApplyStrafe, CombatTimersUpdate, ConsumeSaberEvents | Pursuit, facing, aggression, Grip facing, thrown-saber movement and directional deadline fixtures. |
| Jedi_DodgeEvasion, Jedi_CheckFlipEvasions, Jedi_ReCalcParryTime, Jedi_QuickReactions, Jedi_SaberBusy, Jedi_SaberBlockGo, Jedi_SaberBlock, Jedi_EvasionSaber | DodgeEvasion, SaberBlockGo, SetDefenseTimers, QuickReactions, ReadIncomingSwing, EvasionSaber and JediTactics policies | Disruptor hit-location dodges, occupied torso/legs, high/low blade threats, jumps and wall maneuvers. Not every roll, duck and knockdown boundary has occurred in ordinary combat. |
| Jedi_FindEnemyInCone | FindEnemyInCone and missile defense | Reflected-bolt targeting, visibility, rank and fallback checks. |
| Jedi_CombatIdle, Jedi_AttackDecide, Jedi_CheckEnemyMovement | CombatIdle, AttackDecide, CheckEnemyMovement and shared move controller | Timed holds, attacks, counters and reactions to special moves. Recorded clip successors distinguish interruptions from completed cuts. |
| Jedi_Jump, Jedi_TryJump, Jedi_Jumping, Jedi_CheckJumps | TryJumpChase, JumpTrajectoryClear, JumpWithClearance, ApplyJumpCommand and approach facing | Supported/unsupported landings, rear-wall push, zero-gravity actor launch, and bridge/walkway recovery. In the shelf fixture Desann took off toward the settled hilt at 1408 ms and landed on the shelf by 3008 ms. |
| Jedi_Combat, Jedi_Attack, NPC_BSJedi_Default | Combat, Think, ReconsiderEnemy and shared controller | Ordinary Pit fights, pain, hilt priority, player/NPC targets and retarget cadence. Retain the distinction between route ownership and actual movement during pain. |
| NPC_Jedi_Pain | Damage, Pain, ReactToPainSource and SDK damage callbacks | Saber/ranged damage, protected poses, class/rank reactions, friendly retaliation and pain decision ticks. |
| Jedi_CheckDanger, Jedi_CheckAmbushPlayer, Jedi_Ambush, Jedi_WaitingAmbush, Jedi_Patrol | CheckForEnemy, CheckAmbushPlayer, ReleaseCeilingHold and scripted actor controls | Alert ownership, external targets, ceiling poses, repeated watch and staged acquisition. |
| Jedi_CanPullBackSaber, NPC_BSJedi_FollowLeader | RequestsHiltPickup, UpdateDroppedHilt, FindFollowerEnemy and FollowLeaderJump | Grounded recovery, save/load, follower sight, leader-assigned enemies and route clearance. Reborn selected the settled hilt during broken parry, both when pain interrupted the recoil and when the recoil finished. |


**Spawn and dependency findings.** NPC_Begin schedules the first retail NPC_Think for FRAMETIME plus 0�100 ms in the future, then calls NPC_SetMiscDefaultData, which initializes the Jedi timers. TIMER_Set stores the current time plus the duration. All 21 zero-duration timers have therefore expired by the first ordinary retail behavior tick. JKX reads absent timers as expired. This explains why populating 21 spawnargs with zeros is unnecessary for this case. The first-think fixture below checks the inclusive 0-100 ms draw and the first eligible simulation tick.

Outcast registers AMMO_FORCE in NPC_ShadowTrooper_Precache and drops it on Shadowtrooper death in g_combat.cpp. JKX now precaches ammo_force on Shadowtrooper spawn, launches its native moveable pickup on death and applies the retail overcharge limits in idPlayer::Give. The staged Pit fixture (tools/tests/duelist_spawn_runtime.py --force-crystals) counted zero crystals after killing a Reborn and two after killing one of each Shadowtrooper variant. Touching a crystal at 200 Force left it available. At 45 Force the first pickup raised the pool to 125, and the second raised it to 150.

### A blocked approach under a scripted hold order

Outcast evaluates direct-path clearance and a possible chase jump before Jedi_Hunt reads SCF_CHASE_ENEMIES. With aggression above one, a held hunter can consume the decision without starting a route. Jedi_Attack clears positive movement input afterward. That suppresses a short input-driven jump, while a successful long ballistic jump has already set velocity. Previously JKX bypassed this whole blocked-path branch under the hold order.

In the staged Pit bridge fixture, Luke started 80 units below Tavion with chase and acrobatics disabled. He selected the held hunt 69 times. Every such tick returned HOLD without ordinary footwork. After Tavion closed the distance, Luke hit her at 9200 ms. Both were on the same floor at the diagnostic limit. This checks the hold decision with an obstructed approach and subsequent fighting in reach. It does not independently exercise a long scripted chase jump.

An ordinary walkway trace also exposed an omission in the animation evidence checker. At 59808 ms Tavion replaced a still-visible cut due at 59879 with a knockaway after leg-only pain. Both participants bound the recorded contact poses on that tick. Accounting for the paired event explains all seven early replacements in that trace. Removing the knockaway record makes the same check fail again.

### First Jedi behavior tick after spawn

Outcast NPC_Begin schedules NPC_Think for 100 ms plus an inclusive 0–100 ms draw. It separately runs spawn scripts and a neutral ClientThink to initialize the actor. JKX previously ran immediate patrol and combat decisions. The staged Jedi now retain that randomized first deadline in their saved actor arguments. Native SDK physics, animation and blade updates proceed before the decision.

In the first two medium Pit bridge trials Luke spawned at 160 ms. His deadlines were 309 and 325 ms, and his first behavior ticks ran at 320 and 336 respectively on 16 ms frames. In trial one Luke was still airborne on that tick, reached Tavion from the lower level, hit her at 8544 ms and won the fight. Changing the recorded first tick to 308 ms made the timing check reject the trace. This checks the decision deadline relative to actor initialization. Conversion and native physics can still affect when a given spawn settles on the floor.

### Ground movement under a Jedi pain hold

NPC_Think starts a behavior tick with neutral movement commands. Jedi_Attack can update facing during pain and returns without supplying locomotion. Falling and momentum still belong to pmove. A staged Desann trace showed why matching the high-level return was insufficient. With his hilt obstructed, native route command 10 kept driving the legs at 200 units/s through BOTH_PAIN2. Its requested direction even changed during the hold. JKX now consumes that neutral decision in grounded movement, reusing its dry-floor friction and preserving velocity, gravity and the route itself.

The blocked-hilt diagnostic restricts the opening to a real saber throw, releases pursuit after Luke intercepts it, presents a closer passive enemy and delivers four controlled damage events during the approach. Desann switched to the alternate opponent before settlement. The hilt fell at 1184 ms, settled at 1904 and recovered at 6912. There were 32 hilt decisions and 18 pain decisions. Across 113 grounded pain samples the initial 200 units/s fell to 180.8, then 163.44. In 96 samples the horizontal speed was zero while the existing route still requested displacement. The sampled position stayed fixed after stopping. This exercises a grounded damage reaction and resumption; externally launched airborne knockback remains a separate physics case.

On the spawn-clock build all six medium bridge and walkway encounters ended in death. Walkway trial two needed two evidence-checker corrections. At 18112 ms Luke kept BOTH_ARIAL_LEFT on the legs while his torso resisted Tavion's Force Push, matching the running resist branch in wp_saber. At 23952 he bound BOTH_DODGE_FR to both channels during a saber transition; its deadline was 24402, and his positional back attack began at 24416. Removing either the caster's push record or the accepted dodge request independently made the corresponding transition fail verification. The recorded trial had 42 completed cuts and three explained early replacements.

### Follower goal while a settled saber is out of reach

With no enemy, NPC_BSJedi_FollowLeader assigns the stationary hilt as its goal before checking jump facing, visibility and the blocked waypoint. JKX previously submitted the hilt as a walk destination from the per-frame saber physics update but aimed the follower's jump checks at its leader. Retrieval now uses the same position for the walk, the view test and the jump, on the follower behavior clock. The ordinary leader retains the authored follow distance.

The staged Pit follower fixture uses a real thrown saber intercepted by Luke. It encloses the settled hilt and gives Desann a leader while clearing his enemy. The hilt was at (817.82, -1351.93, -20.75), the leader at (806, -1370, -63.50). All 50 decisions between settlement and recovery used the hilt position. The obstruction prevented a wrist pull. This verifies destination ownership; the navigable floor underneath the obstruction did not require an actual leap.

A separate controlled follower case placed Desann's already disarmed hilt over a static shelf while Luke remained his enemy. The hilt fell onto the shelf at 1392 ms, 311.25 units above takeoff. Native navigation returned no walking route. On the same behavior tick at 1408 he found supported landing space and launched toward the hilt. He pulled at 1824, caught at 2032 in flight and was grounded on the shelf by 3008. This verifies the jump fallback for a follower with a live enemy. A lower test shelf produced a valid projected AAS goal and did not exercise that fallback.

### Airborne pain during hilt pursuit

The ranged Pit airborne fixture applies 240 units/s of vertical velocity during Desann's pain hold and samples his actual height every frame. He rose 28.95 units and made pain decisions at 3600, 3712 and 3808 ms above the 12-unit measurement threshold. Ground friction was absent on those decisions. The saber settled at 1904 and recovered at 6912 ms. This controlled measurement isolates movement during pain. The separate blocked-hilt fixture retains its grounded deceleration and stop requirements.

### Reborn selects a settled hilt while still recoiling

The medium near-placement disarm trace establishes the previously missing overlap. Reborn entered BOTH_H1_S1_T_ and dropped the weapon at 195072 ms. It settled at 195584. At 195648 and 195744 he selected it as the movement goal during recoil. Luke dealt 9 damage at 195808 and BOTH_PAIN2 replaced the torso and legs before the recoil deadline of 196222. Outcast NPC_ChoosePainAnimation protects strong attacks, special attacks and several leg poses; an ordinary broken guard has no general protection. Reborn's pain expired at 196708. He pulled at 196720, caught at 196880 and started his next cut at 197280. Replaying the trace now distinguishes this interruption from ordinary completion. Replacing the recorded prior pose or moving the pull into the pain hold correctly fails the check.

### Saber defense with the hilt out of hand

Jedi_EvasionSaber skips the initial held-blade block when the saber is in flight. Its failed-strafe fallback can still call Jedi_SaberBlock against an attacker. Jedi_SaberBlockGo treats the missing weapon as busy, allowing a body evasion. JKX now observes the attacker's blade independently of the defender's ignition and applies the in-flight restriction to the initial block. On easy and ordinary medium difficulty, eligible in-flight recalculations draw 50, 100 or 150 ms. Dodge and cartwheel retain their animation-based delays. A thrown enemy saber also ends a taunt and reignites an available held blade before defense selection.

The second medium Reborn disarm trial exercised uninterrupted recoil. Reborn dropped the hilt at 143776 ms, selected it at 144800 and 144912, finished recoil at 144928 and caught at 144992. All 157 ordinary cuts with successors were accounted for. The in-flight failed-strafe branch was not selected in this trial; its live execution remains open.

### Unarmed evasion in ordinary NPC combat

At ebe054697 all six medium bridge/walkway fights ended in a death. The three bridge runs resumed contact at 8544, 12880 and 18064 ms after Luke started 80 units below Tavion at 624 ms. Ordinary cuts with a recorded successor totaled 284 completions and 19 explained early replacements across the six fights. The ordinary walkway trials did not sample the specific post-hit ledge separation.

Walkway trial one provides both defensive outcomes without a forced move. Tavion knocked Luke's airborne hilt down at 11280 ms. Luke took no action on the 12192 ms fallback. At 12288 ms he ducked a swing passing 6.2 units below eye height with a 40-unit hull and an 1101 ms duck request. His saber defense debounce was 150 ms. The hilt settled 16 ms later. No held blade was submitted during either decision. The trace checker rejects an executed duck without its accepted decision, a mismatched deadline or a held blade on the decision tick.

In a separate authored-start exchange Tavion killed the player. Of 16 attacking rays tested against her, two crossed her render bounds and none intersected posed triangles. Reciprocal damage was not observed in that run.

### Reverse ledge, player contact and occupied leg poses

The controlled walkway trial separated the fighters after they traded damage. At 17856 ms Tavion was grounded 80 units below Luke. Luke hit Tavion again at 21456 ms and the fight ended in Luke's death. In the authored-start fast-style player exchange, Tavion landed two strikes and the player hit her with BOTH_A1_T__B_ at 9616 ms for six damage. One of twelve player rays intersected her posed triangles and produced a body interval. The earlier two player runs remain examples of misses.

Both Jedi_SaberBlockGo and the strafe/jump alternatives in Jedi_EvasionSaber consult PM_InKnockDown. JKX now uses the same five falling poses and timed get-up list for those decisions. On the staged Release build, with fixture-controlled legs and ordinary incoming cuts, Reborn rejected otherwise eligible full-body dodges at 7904 and 8000 ms during BOTH_KNOCKDOWN1, and at 1600, 4576, 6464 and 6768 during BOTH_GETUP1. Matching torso samples confirm the dodge did not bind. A combined knockdown and chase-hold trial also exercised the leg gate but ended before a chase-jump decision; the standalone knockdown trial passed.

### The last crouch command outlives its decision timer

Jedi_Attack samples the duck timer when it writes the NPC movement command. Between decisions NPC_Think copies last_ucmd into ClientThink, including upmove. Previously JKX released its hull every physics frame as soon as the timer expired. In the baseline trace Tavion's timer ended at 3823 ms and JKX processed the expiry at 3824 despite the next decision being due at 3908.

The repeated walkway fight sampled Tavion exactly at her 13152 ms deadline. Her hull stayed at 40 units on that tick and the next three ticks. At 13216, the first simulation tick reaching her 13208 decision deadline, she stood to 64 units. Luke did the same at his 69008 deadline on the bridge and stood at 69072. The walkway trace contains 33 measured transitions from a held crouch past expiry to a standing hull on a decision. Both ordinary fights reached death; 194 cuts with successors reached their end and all 17 early replacements had a recorded cause. The air and landing pose paths also use the applied crouch command.

### Jedi behavior dispatch and speech ownership

Outcast schedules nextBStateThink before NPC_ExecuteBState. JKX now carries one decision deadline through patrol, ambush, follow, combat and gloating. The Shadowtrooper checks its cloak on the default behavior tick. Death still decloaks it immediately. The cloak fixture originally used real-time waits against a game-time grip deadline. With fixed simulation ticks it observed all five cloak transitions. Reloading during a 900 ms pain clip reproduced the original first eligible recloak tick and sound once.

In the authored player fight, Tavion's generic acquisition line played for 2089 ms and reserved her speech until 12327 ms. Her victory request at 6448 ms fell inside that reservation. Outcast gives Jedi their own patrol, attack and post-kill speech decisions. Removing the generic acquisition and chatter path let her speak and extinguish the blade together at 43552 ms in the repeated encounter. The first run ended before its ten-second gloat expired. The fixture now budgets simulation ticks for the rest of the sequence.

### Pit qualification after behavior dispatch changes

The staged JKX module SHA-256 was 164bb479384d3a9a2d32967ac5e02a908abeba136fe81f9640ae27c3d3d5daa5. Three medium bridge and three medium walkway runs all reached a death. On the bridge the low fighter started 80 units below the other at 624 ms. The next damaging hits were at 3200, 6048 and 7296 ms. In those six traces 235 ordinary cuts with successors reached their end, and 15 early replacements had a recorded cause. On walkway trial one Luke cast Force Push at 45232 ms after Tavion's pose had already been sampled. Her first subsequent sample at 45248 showed BOTH_RESISTPUSH starting at 45232. Removing the cast, the resistance event or that pose independently made the playback verifier reject the interruption.

In separate fights Luke defeated Desann and Reborn. Each opponent started on a floor with upward normal at (860, -1092, -31.5). Reborn launched a force jump, received a knockaway and ducked without his saber at 13328 ms with a measured 40-unit hull. In the first fast-style human-input exchange Tavion landed three hits. The player's only ray crossing her model bounds missed her posed triangles, so that run gives no evidence of reciprocal damage.

The reverse ledge fixture separated the combatants after a damaging exchange. Tavion stood 80 units below Luke at 19200 ms. Luke hit her at 25632 ms and was ultimately defeated. The Shadowtrooper save reproduced a single recloak at 3856 ms. Patrol watch, assigned and alert-driven ambush, follower target inheritance, and script takeover during gloating also passed on this module.

In the authored player-death fixture Tavion killed the player at 9104 ms, spoke and extinguished her saber at 12048, and made her final gloat decision at 22048. The 10000 ms deadline is inclusive. Every intervening gloat decision matched her behavior clock and the clock continued after expiry. The fixture observes death before using the SDK death-test setting to keep the map available through that deadline. A separate controlled kill played victory2.wav for 2560 ms.

The second player-input test aimed at the collision-box center: 13 of 22 rays crossed the render bounds but none hit a posed triangle. For the repeated medium-style lateral exchange, the input driver tracked the authored thoracic joint. Both actors still used ordinary movement and damage. Four posed contacts dealt 25, 5, 6 and 26 damage to Tavion. She landed four hits, the first at 25152 ms, and one blade interception was recorded.

### Outcast reference at the follower's Pit rim

The muted SP reference used the two guide placements from the staged follower fixture. Both used the authored Luke NPC. The diagnostic command assigns his leader and BS_FOLLOW_LEADER and samples the real playerstate; it does not set a movement goal, velocity or jump. It reports world-space feet so that Outcast's negative hull minimum does not shift the comparison. With the guide at (668, -1160), Luke rose from the lower floor at (712, -1072). His Y velocity went from -562.92 to +0.56 while still rising as he reached the player's side. He landed on the world at Z -31.87, on the guide's floor. On the adjacent (648, -1180) control he also finished grounded at Z -31.87. Each check sampled 58 distinct game ticks without an enemy.

Apply tools/tests/openjo_follow_trace.patch to the local OpenJK reference, rebuild the jospgame module, and run tools/tests/openjo_follow_reference.py with --openjo and --module. Add --ledge for the control. The module override exists only for that run in the existing isolated reference profile.

### Follower jump clearance on native collision geometry

Outcast checks half-second trajectory chords before selecting its jump velocity. JKX tests that candidate first against the moving actor clip model used by native monster physics. At the adjacent Pit ledge the stationary bounding-box test reported a world overlap with an upward normal at every candidate speed. The moving clip model allowed Luke to take off and land at Z -31.75. At the rim he touched the leader while rising at 1936 ms and also finished grounded at Z -31.75. The matched Outcast result was -31.87 at both placements. In Kejim, Luke jumped the low obstruction and declined the taller obstruction at the same intermediate waypoint.

### Active Jedi decision port qualification on 41352d598

The staged Release JKX game module SHA-256 was e9f4ff98f4946fb4151e1ccba8da60de3c131e7a39644dd81070723abe2eb748. Three medium bridge fights and three medium walkway fights reached a death. All three bridge trials observed Luke grounded 80 units below Tavion at 624 ms and a subsequent damaging exchange (3200, 6048 and 7296 ms). The separate post-trade walkway test observed Tavion 80 units below Luke at 19200 ms and a hit at 25632 ms. Across the six ordinary fights, 235 cuts with observed successors finished and 15 were replaced early with a recorded cause. The bridge runs initially stopped in postprocessing at an assertion expecting the first native clearance probe always to use speed 300. Rechecking their retained game traces verified the preferred-first probe order, attack playback, elevation recovery and terminal deaths. Separate Luke encounters with Desann and Reborn also reached a death.

One ordinary medium-style player run registered neither a player hit nor a Tavion hit. An independent run of the same input fixture registered two posed player hits (5 and 39 damage), two blade interceptions and two Tavion hits (23 and 95 damage). This verifies reciprocal contact in a live exchange without prescribing a winner or claiming that every run reaches contact.

For non-actor distance the fixture now reads the ignition decision before moving the target. It measured 203.6 units against an independently computed 203.577744. The preceding version compared a later roaming tick after relocation. The supported-target fixture now gives its target a 64-unit rise, selecting the long-jump branch whose takeoff pose it asserts. The previous 24-unit rise could legitimately select a blocked short hop. The unsupported destination still requires all eleven landing probes to miss on a hunt decision, followed by a successful takeoff after relocation. The separate zero-gravity cases retain their original offsets.

The 55-definition inventory above distinguishes shared policies and direct observations from source-only rules. The Shadowtrooper death and pickup paths now have a separate Pit check, documented above.

The same staged module passed patrol watch, assigned and danger-triggered ambush, wounded cloak reload, follower enemy selection and scripted interruption of gloating. The native combat policy and saber sweep fixtures passed.

### Outcast NPC roster and ranged Imperial behavior ownership

The [non-Jedi NPC function and variable crosswalk](jkx-npc-source-inventory.md) records current actor bindings, squad ownership and Galak Mech shield support. Current shared sources use `SearchStart`, `ReachedGoal` and `visRange`. The current infantry and squad decision owners are `Investigate` and `Commander`. Interrogator pursuit is `Hunt`, flying sentry fire is `Fire`, and ceiling turret acquisition is `FindEnemies`. The roster below preserves the earlier audit.

Source inventory, not a gameplay qualification. The installed SP assets0.pk3 ext_data/npcs.cfg has 78 named blocks across 42 class values, including test and cinematic definitions. This counts definitions rather than campaign appearances, spawn commands or independent brains. NPC_RunBehavior in references/OpenJK/codeJK2/game/NPC.cpp dispatches using current weapon, team, class, script flags and behavior state.

| Retail roster grouping | Named definitions |
| --- | --- |
| Player, story and cinematic | munro, Kyle, test, Lando, Reelo, Jan, Galak, MonMothma, Bartender, MorganKatarn |
| Imperial personnel | Imperial, ImpOfficer, ImpCommander, ImpWorker, ImpWorker2, ImpWorker3 |
| Troopers | StormTrooper, StormTrooper2, STOfficer, StormPilot, STOfficerAlt, STCommander, RocketTrooper, SwampTrooper, SwampTrooper2 |
| Rebels, prisoners, Bespin and civilian NPCs | Rebel, Rebel2, Prisoner, Prisoner2, BespinCop, BespinCop2, Ugnaught, Ugnaught2 |
| Other armed humanoids | Gran, Gran2, GranShooter, GranBoxer, Rodian, Rodian2, Weequay, Weequay2, Weequay3, Weequay4, Trandoshan |
| Saber roster | Tavion, Desann, Luke, Jedi, Jedi2, JediF, JediTrainer, RebornAcrobat, Reborn, RebornForceUser, RebornFencer, RebornBoss, ShadowTrooper, ShadowTrooper2 |
| Droids, walkers and mech | protocol, protocol_imp, r2d2, r2d2_imp, r5d2, r5d2_imp, gonk, mouse, seeker, remote, sentry, interrogator, probe, mark1, mark2, atst, Galak_Mech |
| Creatures | Howler, Minemonster, Glider |

The non-Jedi retail AI files comprise Default, Stormtrooper, Sniper, Grenadier, Droid, ImperialProbe, Remote, Sentry, Seeker, Interrogator, Mark1, Mark2, Atst, GalakMech, MineMonster and Howler. AI_Utils is shared. Glider has a definition but no dedicated branch in NPC_RunBehavior. Neutral protocol droids and Ugnaughts use Default; other neutrals take Droid. Seeker has its own branch on the allied/default team path. Cinematic, emplaced gun, forced march and charm can change dispatch. A roster entry alone does not establish which branch a placed actor takes.

The staged project has individual implementations for mouse, Gonk, Imperial probe, interrogator and sentry. Their existence does not establish all retail branches or the behavior of the other droids. No equivalent dedicated JKX behavior port was identified here for Remote, Seeker, Mark1, Mark2, AT-ST, Galak's mech, MineMonster, Howler, Sniper or Grenadier. For later humanoids, model availability, map spawning and tactical parity need separate accounting.

Both ordinary armed troopers and Imperial officers fall through to the retail Stormtrooper behavior set. Disruptor alt-fire and thermal/melee select Sniper and Grenadier first. Unarmed flight and surrender have separate conditions. The ordinary ranged family has sleep, patrol, suspicion/investigation, attack, fire-state checks, and a group commander that assigns movement and combat-point roles. CLASS_IMPERIAL has a specific condition when the actor is the group's commander. A stormtrooper officer is a distinct uniform/class family from an Imperial officer. NPC_spawn.cpp selects ImpOfficer/ImpCommander with bits 1/2; the stormtrooper spawner selects STOfficer/STCommander/STOfficerAlt/RocketTrooper with bits 1/2/4/8 in reverse priority, otherwise randomly selecting one of two ordinary troopers.

JKX generates stormtrooper, default_imperial and base_security_officer as idAI with humanoid_death, aas32 and separate torso ranged actions. Generated base settings are 30 HP/E-11/rate 0.8, 20 HP/Bryar/rate 0.4, and 40 HP/E-11/rate 0.8 respectively. post_booth_officer inherits base_security_officer and supplies a key drop. These are declaration defaults; maps, scripts and difficulty can affect encounters. Source model animation, equipment, voice, script targets and drops are independent of tactical decision ownership. Some converter routes still select specific Kejim actors by source entity index in Q3Convert.cpp.

SDK idAI::State_CombatRanged handles engagement. Authored cover or script-enemy orders can enter UpdateCombatPoint; the native path can reserve markers, reject an occupied point, and reject dangerous approaches to a saber. RangedChaseEnabled consults the JK2 world title and no_enemy_chase. These pieces give a single soldier meaningful cover, pursuit and firing behavior. They do not establish the retail ST_Commander group orders, covering fire and flank coordination, graded investigation, surrender or equipment-specific dispatch. An idAI performing a similar visible action is not evidence for the retail decision that selects it.

Retail reference values: StormTrooper has 30 HP and crewman rank; STOfficer and STCommander each have 60 HP and ensign rank. Imperial, ImpOfficer and ImpCommander have 20/40/80 HP and lt/ltcomm/commander ranks, with reactions, aim, aggression and evasion each at 2/3/4 respectively. Inspect the effective placed spawnargs before equating these values with a JKX officer. The converter's attack accuracy key and the retail aim rating are different fields.

### Default NPC behavior dispatch

Outcast's single-player `NPC_BehaviorSet_Default` in `codeJK2/game/NPC.cpp` dispatches the following twelve states. The table identifies the behavior exercised by the staged JKX checks. The switches belong to `tools/tests/kejim_npc_runtime.py`. Earlier measurements and source references for each check are under JKX-05 in the roadmap.

| Retail state | Behavior exercised | Kejim Post check |
| --- | --- | --- |
| BS_DEFAULT | Switch from following to infantry combat, share a combat point, obey scripted hold and alarm orders | Controlled combat-point tests and `--exterior-alarm-generator` |
| BS_FOLLOW_LEADER | Approach, back away, acquire an opponent, resume after waiting, distinguish leg attacks from torso fire | `--escort`, `--escort-backup`, `--escort-attack`, `--escort-sight`, `--follow-target` |
| BS_ADVANCE_FIGHT | Use the capture target, complete the stationary order, recognize an enemy while holding fire | `--capture-goal`, `--advance-fight`, `--advance-hold-fire` |
| BS_SLEEP | Hear an alert and activate the authored wake callback | `--sleep-order` |
| BS_JUMP | Jump to level and raised goals, restore midair, handle interruption | `--jump-order raised` |
| BS_REMOVE | Remain in the player's visibility set, then activate the third target and disappear | `--remove-order` |
| BS_SEARCH | Travel waypoint links, pause and resume after loading, react to contact | `--waypoint-order search`, `--search-reload travel`, `--search-reload pause` |
| BS_NOCLIP | Reach a scripted goal through a floor, then return to grounded movement | `--noclip-order` |
| BS_WANDER | Select and follow waypoint links, including guard pauses | `--waypoint-order wander` |
| BS_FLEE | Escape along a safe branch and reverse course when branches lead into danger | `--flee-order` |
| BS_WAIT | Stay put after the leader moves, resume on a new order | `--escort` |
| BS_CINEMATIC | Honor authored movement, facing and fire | `--cinematic-order` |

The generator route positions Kyle between encounters and leaves Jan under mission control. It establishes script handoffs. Allied cover selection was observed in a controlled Kejim encounter. The Pit ledge check exercises Luke's use of shared follower behavior. These checks establish specific decisions and outcomes. They do not measure every branch or reproduce every movement frame in OpenJK2.

#### Armed follower aim after a clear shot

Kejim escort-shot recorded 7 shots with the target exposed, 6 with its head covered, 0 behind full cover and 6 after cover cleared. This qualifies shot release. Bolt trajectory remains open.

In Outcast, NPC_BSFollowLeader starts from SPOT_HEAD. NPC_AimWiggle applies a held lateral and vertical offset. NPC_UpdateFiringAngles limits each pitch and yaw correction to seven degrees per decision before applying the held aim error. Offset and error share a 250-2000 ms refresh deadline. FireWeapon derives ordinary E-11 forward from the resulting view angles before WP_FireBlaster applies spread. See NPC_behavior.cpp, NPC_utils.cpp, g_weapon.cpp and wp_blaster_rifle.cpp in codeJK2/game.

JKX now uses the held firing angles for E-11 followers. The head, spine, facing request and bolt use that direction. The lateral target-step fixture checks successive pitch and yaw decisions and emitted bolt directions. The door script retains its authored direction. The test does not measure the animated joint angles or other weapon classes.

The ordinary follower now samples the equipped ranged weapon's muzzle. A Kejim target step produced 18 E-11 turn pairs and a maximum bolt deviation of 1.41 degrees per axis. The same follower then fired two repeater bolts within 1.18 degrees per axis and one Bryar bolt at aim rating five with no measurable spread. Cover-phase E-11 shot counts were 7/6/0/6. Weapon-specific release paths such as the scoped disruptor still require separate qualification. These tests sample emitted directions rather than the rendered barrel.

The two five-second aimTime assignments in Outcast Q3_Interface.cpp are inside block comments in Q3_SetBState and Q3_SetTempBState. The ordinary follower cannot enter that timed firing-angle lock through either command. Authored facing and scripted weapon shots have their own paths.

Kejim follower attachment check. The SDK muzzle helper returns actor facing as its axis. For an independent pose measurement, --escort-shot now takes the rendered held model basis at release, rotates the retail GLM muzzle tag direction into world space, and compares it with the emitted bolt. CG_Player reads negative Y from the Ghoul2 bolt matrix. ReadRavenRigidTag supplies the equivalent local basis and the MD5 export rotates it +90 degrees about Z. In one run the E-11 flash-to-bolt angle was 4.02 to 9.51 degrees (median 6.96, 21 releases), the repeater 20.73 to 21.72 (two releases), and the Bryar 17.18 (one release). This establishes JKX pose measurements. Retail ordinary weapon fire uses view angles independently of that visual tag; a zero-angle acceptance threshold would be unjustified. Matched retail pose measurements remain open.

Scoped disruptor aiming passed a moving-target check in Kejim. On the controlled release at 33136 ms the follower changed yaw from 29.67 to 23.01 degrees and fired along the former direction, as required by the NPC exception in FireWeapon. Four ordinary releases occurred between decisions. The stored view is part of the saved actor spawnargs. This measures aim only: wp_disruptor.cpp independently gives NPC alternate fire full penetration and difficulty-based damage. The current shared JKX hit profile uses charge for those properties; weapon damage parity is open.

The follower uses three subject points for the vertical and horizontal aperture in NPC_senses.cpp::InFOV. In Kejim Post --escort-fov exercises an opponent who moves above and below the held viewing direction. The follower's input is its held view. Retail can also take the observer direction from the animated *head_eyes tag; this is present in retail Jan, Imperial, stormtrooper and Luke meshes. Matching that tag's placement and facing remains open.

The staged NPC sight check now reads the converted *head_eyes joint, local offset and negative-Y direction. Outcast g_client.cpp binds the tag, cg_players.cpp reads its animated transform, and NPC_utils.cpp centers an NPC's head point over its hull. Kejim --escort-fov independently recomputes each decision from the measured world eye pose and the three target points. Raising the target took three decisions before Jan saw it and fired twice. On lowering it, the head was already in view at the first decision and Jan fired three times. The routine falls back to the existing view on actors without a binding. This verifies the sight decision on the JKX pose; the absolute head height and motion in matched retail animations have not been measured.

Q3_SetViewTarget calls Q3_SetDPitch with positive-down pitch. JKX had passed the opposite elevation to the SDK focus controller. In staged Kejim Post, Jan's above and below targets requested +44 and -44 degrees of SDK elevation. Explicit angles 350, 1 and 0 requested +10, -1 and 0 degrees. The shuttle guard requested -29 degrees for a downward angle of 75, using the retail StormTrooper profile's 30-degree down range. A run during the opening skip kept elevation unchanged as in retail. The ordinary weapon fixture still observed Jan's door burst. These are requested elevations; no measurement of the resulting retail head pose was made. Of 1,356 distinct IBI files in the installed Outcast assets archives, none contained the literal SET_DPITCH field. The view-target command reaches the same setter internally.

FollowLeader, CanSee and CanShoot call CalcEntitySpot in the retail code. The staged game now uses the centered animated head point for the corresponding follower queries. The elevation fixture independently reconstructed every requested pitch and yaw in its raised and lowered phases from the measured muzzle, target head and held aim offset, within 0.01 degrees. Jan took three and two decisions respectively to regain sight. In the cover fixture she fired 7/6/0/6 times. The rendered E-11 muzzle-to-bolt angle ranged from 1.62 to 6.47 degrees across 21 releases. These JKX measurements still need a corresponding retail pose sample.

Retail follower release reference. Apply tools/tests/openjo_follow_trace.patch and git apply --unidiff-zero tools/tests/openjo_follower_shots.patch in the OpenJK reference checkout (supply the actual paths), rebuild jospgame, then use tools/tests/openjo_follow_reference.py --shots --openjo <executable> --module <built module>. The muted Kejim Post run supplies Jan a leader and a stormtrooper opponent. The trace records the rendered eye height above the engine's absolute lower bound, muzzle axis, pose timestamp, torso and leg clips, and actual emitted missile direction. Two independent runs each recorded eight E-11 alternate releases under BS_FOLLOW_LEADER in two groups of four. Within each burst releases were 100 ms apart. On medium the next burst started 1000 ms after the preceding final release. Across those runs the rendered muzzle-to-bolt angle was 5.35 to 24.27 degrees. The two engines' fixtures do not synchronize opponents or animation frames. This is a behavioral reference and a range of observed poses.

The NPC alternate E-11 was applying both the player's 150 ms refire deadline and the queued burst schedule. A follow-up arriving one simulation frame before the rounded deadline could cancel the remaining combat shots. Outcast PM_Weapon leaves NPC refire to ShootThink. On staged Kejim Post three complete open-lane bursts had cumulative release offsets 0/112/208/304 ms, within one 16 ms tick of retail. The measured gap from the fourth release to the next burst was 1072 ms in JKX and 1000 ms in the retail run; JKX still starts through its action animation. Cover phase shot counts were 15/11/0/12. JKX E-11 muzzle-to-bolt divergence was 1.37 to 6.71 degrees over 42 releases. The larger retail range is a comparison of distinct encounters. Equivalent motion, sightline and time within the firing clip are needed to establish a pose discrepancy.

In the open lane, the fourth bolt at 4000 ms made Jan eligible again at 5000 ms. The SDK accepted the action at 5008 ms and the converted ranged_attack frame-two command released the bolt at 5072 ms. For ordinary follower alternate E-11 fire, the accepted action now issues the opening shot immediately through the same muzzle, sight and burst checks. The deadline consumes the later frame command. On medium, four complete open-lane bursts began at 3568, 4880, 6192 and 7504 ms, with 1008 ms between each final and next opening bolt. Full cover blocked all releases. Scripted fire retains its authored frame event.

Unopposed follower facing. NPC_BSFollowLeader subtracts the two SPOT_HEAD positions when facing the leader, including when the follower is unarmed and has an enemy. JKX now passes that direction to the SDK focus and turn paths using the animated NPC head height. In staged Kejim Post Jan backed away from 36.0 to 48.8 units. The obstruction and full-body attack checks passed. In Pit Luke climbed from 80 units below the leader to the same elevation. These checks exercise movement; the requested facing direction matches the source and the resulting head pitch has not been compared frame by frame.

Alert memory differs by behavior. AI_Default.cpp::NPC_BSDefault compares the discovered event ID with lastAlertID; NPC_behavior.cpp::NPC_BSFollowLeader also writes the ID before checking hostility. In Kejim Post --escort-alert two surviving Jan actors saw alerts from Kyle firing an E-11. The default actor inspected the same event more than once and retained its previous ID. The follower stored an ID from the recorded player alerts. This exercises friendly alerts under both orders.

Cinematic watch-target facing. Both SPOT_HEAD_LEAN in NPC_BSCinematic and SPOT_HEAD in NPC_BSFollowLeader center the horizontal NPC coordinates after reading the animated eyes in NPC_utils.cpp. JKX now uses the same head-to-head direction for both orders. The Kejim cinematic fixture kept Kyle in view while Jan backed 169 units to the authored mark; she fired five shots while moving and twelve at the mark under explicit fire orders. The Pit ledge regression passed. These checks establish movement, body yaw and command ownership; they do not measure final head-joint pitch.

Moving rifle releases. In Kejim Post both fixtures place Kyle at XY (395, -1760) and sample horizontal follower velocity on the release tick. Run openjo_follow_reference.py --moving-shots and kejim_npc_runtime.py --escort-moving-shot. Across two muted OpenJK2 runs Jan fired four bolts while moving at 140, 68, 55 and 55 units/s. The opening rendered muzzle sampled 60 ms before release was 94.61 and 99.99 degrees from the bolt. Subsequent moving samples ranged from 12.64 to 21.83 degrees. JKX fired one moving bolt at 200 units/s and 6.74 degrees. She stopped within follow distance. Spawning and target acquisition timing differ; the frames and speeds do not match. These values qualify concurrent escort movement and shooting, and do not justify a static weapon-angle correction.

Moving-fire fixture correction: Kejim Post source entity 347 specifies action_rangedAttack_overrideLegs 0. The earlier controlled Jan inherited the SDK default of 1 and stopped moving during her rifle animation. With the campaign setting and the same positions, three consecutive bolts were released at 200, 200 and 157.2 units/s. Their muzzle-to-bolt deviations were 6.57, 4.69 and 3.20 degrees. The original one-moving-bolt result describes the fixture. Retail NPC_SlideMoveToGoal selects combatMove and the commanded walk/run speed; Jan uses 55/200 units/s. The 140 units/s retail sample was an instantaneous velocity.

Follower firing timer. NPC_BSFollowLeader records attackDelay on alert acquisition, but its firing path calls WeaponThink and ShootThink, which gate releases on weapon state and shotTime. Infantry independently consults attackDelay. With that timer set beyond the test duration, the staged moving follower produced zero moving releases before the correction and three consecutive moving releases afterward. The fourth bolt of the group was released at 2560 ms. The torso action and weapon burst recovery still apply.

First contact with a mobile trooper. Kejim Post --escort-contact lets Jan acquire the spawned defender without assigning an enemy. The first in-FOV decision was at 3504 ms. From 3552 through 4896 ms both the center and head rays encountered Kyle, more than 32 units short of the target. During the obstruction Jan had a ready torso, an available action and no E-11 burst deadline. She released at 4928 ms, 32 ms after the last sampled obstruction. Outcast CanShoot also rejects a living friendly blocking both rays outside its 32-unit near-target allowance. The trace accounts for the delay at this placement; it does not require changing firing speed or the rifle pose.

Follower firing decisions on 6e0bdda8d. Outcast checks visibility before updating follower aim and uses that result for both aim adjustment and the fire request. JKX now samples the lane once per decision and retains the release-time obstruction check. In staged Kejim Post, Kyle intercepted both rays from 3488 to 4800 ms, with one blocked check per decision. Jan fired at 4912 ms. The open, head-covered, fully covered and reopened lanes yielded 17, 11, 0 and 12 shots. Three moving releases occurred at 200, 200 and 157.2 units/s. Raising and lowering the opponent took three and two decisions to regain visibility respectively. The staged Pit follower cleared the 80-unit ledge. All twelve dispatch states above have runtime coverage. Exact cross-engine animation frames and scoped disruptor damage remain independently unqualified.

### Kejim Post Gonk and shared ground-droid behavior

Outcast dispatches BS_DEFAULT, BS_STAND_GUARD and BS_PATROL through NPC_BehaviorSet_Droid in NPC.cpp. AI_Droid.cpp selects patrol when SCF_LOOK_FOR_ENEMIES is set. With that flag cleared Droid_Run issues a forward command of 64 even without a navigation goal. Gonk skips the astromech patrol eye and turning animations. NPC_spawn.cpp assigns NPC_Droid_Pain; the Gonk case falls through to NPC_Pain. JKX delegates hits to its existing actor pain and script callback path. Gonk retains the battery and destruction behavior. The two patrol voice samples come from the converted retail sound shader.

Run tools/tests/kejim_npc_runtime.py --gonk with the Quake 4 installation supplied via --q4. On medium this fixture activates the original squad 8 Gonk spawner (source 200) and leaves the three destinations and waits under the authored script. It reloads a save on the first leg, compares the pending goal and chatter deadline, and follows all three stops through a repeat. A separate Gonk exercises each order with and without the look flag. Battery checks use the player's activation event. The hits check health and removal; exact pain animation timing and the sound mix are not measured. Existing SDK warnings about walk_speed and run_speed script names also occurred on the structural-only build before the behavior port.

On 0329f950c the restored chatter deadline was 17445 ms on both sides of the reload. The goal sequence was 131, 1472, 865, 131, 1472. With no goal, the three half-second patrol samples moved zero units. The corresponding run samples moved 6.78, 7.09 and 7.41 units. Medium-skill battery transfers supplied 100 and 1775 units, then zero on exhaustion. A nonlethal hit left 99 health and lethal damage removed the actor.

Gonk actor interactions. In staged Kejim Post the ordinary hit and the two 15-point DEMP2 damage definitions left 99, 69 and 39 health. After both battery transfers and exhaustion, toggling SET_NO_RESPONSE enabled exactly one audible-response start. The retail NPC_Use runs the transfer independently of the response decision. The destruction fixture (--gonk-death) activates the placed actor and captures its effect at 200 ms. The native effect uses the seven retail explosion1 frames at 7 Hz, steam and both spark populations from env/med_explode. The original image data stays local. The capture verifies the fire and sparks in game; exact particle trajectories and fade curves have not been matched frame by frame.

The staged Kejim Post callback fixture (`--gonk-callbacks`) observed one use event and then one pain event on source actor 200. Both handlers received the Gonk itself. The fixture attaches distinct diagnostic handlers to the real actor and uses native activation and nonlethal damage.

Ground movement has two independent paths in Outcast. ClientThink clears the ordinary strafe and jump commands for Gonk, but NPC walking reads ps.moveDir directly when a navigation goal supplies it (NPC_move.cpp, G_UcmdMoveForDir; bg_pmove.cpp, PM_WalkMove). NPC_behavior.cpp also assigns velocity directly for an explicit scripted jump. Restricting all goal movement to the facing axis or prohibiting script-assigned jump velocity would change retail behavior. The Gonk definition grants neither force_grippable nor mind_trickable; both organic-target actions reject it in JKX source.

Gonk electrical hit feedback. Retail g_missile.cpp briefly electrifies a droid on a direct missile hit when fewer than 100 ms remain on its previous shock. ForceLightningDamage in wp_saber.cpp gives it a four-second shock. The shared ground-droid path implements both deadlines. The native model overlay alternates the two authored scrolling lightning3 patterns, with intermittent crackle audio and a final half-second fade. JKX samples the flicker during simulation updates and uses native overlay geometry. The Kejim callback fixture checked expiration of a lightning damage event and then fired the player’s actual blaster at the placed Gonk. Both started and cleared their shock windows; each hit also invoked the pain callback. The visual capture shows blue electrical arcs on the body.

The player-input continuation of --gonk-callbacks aimed Grip, Mind Trick and then rank-three lightning at the same Gonk. Grip and Mind Trick gave it no owner. Lightning caused three additional pain callbacks and set the shock deadline. The three-stop patrol, save/load, no-goal movement, battery and death regression fixture also passed after the electrical change. The staged animation library exposes all nine named retail rows, including both reverse walk aliases. No pain clip is authored for this model. At that revision SET_VIEWENTITY supported only the mouse droid.


Kejim Post --gonk-control drove the Gonk through SET_VIEWENTITY after loading a save taken inside its camera. Side input produced zero displacement. Forward and backward commands played walk and LEGS_WALKBACK1; the round trip ended 0.96 units from the starting point. Kyle stayed at the same position throughout. Jump released control and subsequent input moved Kyle 29.96 units. The camera uses the droid's eye position and suppresses its own mesh for that view. The separate --gonk-contact fixture found reserves of 2000/1875/1250 on easy/medium/hard, left an aged E-11 on the floor with the unarmed Gonk, and measured 68 damage from Kyle's saber against a 5000-health diagnostic Gonk.

The shared Outcast pain dispatch gives an authored flee behavior priority at or below one third of spawn health. The callback fixture attached the flee behavior to the source spawner. The actor ran ordinary pain callbacks above the threshold, chose flee at 29 health, and fell back to pain on the next hit after the flee slot was cleared. The separate pain target switched from black to white on the first hit and back to black on the second.

In the camera regression check a mouse droid addressed by its existing alias traveled 92.16 units. Taking control of the mission Gonk paused its movement with q3_navgoal_131 pending. Releasing control resumed that same leg and it traveled 28.81 units in one second. The final patrol run visited 131, 1472, 865, 131 and 1472. Its chatter deadline was 17445 ms on both sides of the reload. Destruction was checked again in the staged runtime. Sound mix and individual particle trajectories have no frame-by-frame comparison.

Outcast NPC_CheckAttacker remembers an eligible attacker after a hit even on a non-hunting droid. In the Kejim callback fixture the Gonk recognized the player after a real projectile hit. Using the wounded droid transferred the missing 100 battery units and suppressed its ordinary use chatter.

The Kejim Post mouse now uses the ground-droid NPC and its shared navigation and camera controls. The normal generator-trigger fixture spawned all six actors before and after this change. The mouse advanced from mouse_secret1 to mouse_secret2 under its original script. Outcast clears rightmove and upmove for both Mouse and Gonk. Its NPC definition specifies 150 walking and 500 running. JKX save layout 0x4a4b5810 reflects the new actor hierarchy.

### Kejim Post mouse droid qualification

The isolated 1080p Release fixture runs with --mouse in tools/tests/kejim_npc_runtime.py. Normal movement across the generator trigger spawned the one-shot mouse. It drove to mouse_secret1 and mouse_secret2 across a save/load during the first leg. Both the commanded-motion motor and a separate patrol call started. The single-frame retail lower.md3 supplies the whole visible model. Its native pose state leaves translation to ground physics. Outcast's 16-unit hull and -4 standing view offset put the remote camera 12 units above the hull floor.

Controlled tests in the same map landed the player on a grounded 200-health mouse. It backed away without losing health. Ordinary damage then left 199 health; primary and alternate DEMP2 left 169 and 139. The mouse consumes its backing command on one decision. DEMP2 spin exits on the next decision in retail because the mouse never starts the astromech roam timer. Its independent 3000 ms electrical deadline survived save/load and expired. The remote strafe test measured zero lateral travel. Killing the controlled mouse released the camera and a subsequent forward command moved Kyle.

A repeatable spawner test used two activations while the first mouse lived and observed one replacement after its death. The player's blaster then destroyed the second droid with the spawner removed. Copies of the single-frame pose and explosion captures are in the isolated profile (mouse-alive.png and mouse-destruction.png). The authored Kejim Post mouse is a one-shot spawn; the repeatable case exercised the same spawner class with diagnostic data. The motor, patrol and death references use retail samples. Mix level and particle-by-particle matching were not measured.

Regression runs: --generator spawned all six squad members, --gonk completed the three-stop patrol and battery cases, and --gonk-control passed mouse camera steering and Gonk patrol resumption.

The Kejim Base terminal (trigger 244) now drives the authored mouse at the 180/300 speeds set by its spawn script. Before correcting the shared NPC setter, the first and replacement mice had no script speed values and traveled 60 and 45.6 units. Afterward the same inputs moved them 72 and 54.72 units. The Base fixture uses player Use on the terminal, releases with jump, and destroys the first mouse to exercise the nextmouse replacement.

The mouse impact fixture now distinguishes the first grounded step from repeated contact. At 200 health the first step selected the pain event with probability 1. Subsequent zero-damage touches from the remembered player selected no event. The steering requests went from 0 to 5 to 10 degrees and the mouse moved backwards before resuming forward motion. A second mouse spawned at 90 degrees backed towards a desired heading of 95 degrees after a 20-damage baton hit. Its last navigation yaw was still zero and it withheld the pain voice. Primary and alternate DEMP2 still interrupted retreat. The native combat-policy fixture checks the shared pain probability by damage source, health, rank and difficulty.

The source audit followed the mouse dispatch in NPC.cpp through Droid_Run, Droid_Patrol and NPC_Droid_Pain in AI_Droid.cpp. Movement, motor sound, control release, damage, item restrictions, and saber/Force classification also have rules outside that file. The model has no skeletal pain or turning clips. The retreat reuses the 100 ms decision and 50 ms command cadence and applies the ground-speed and turning rules through the native Q4 hull. The Kejim checks establish the decisions, direction of travel and camera handoff. Exact collision trajectories, sound mix, and particle sequences have no paired OpenJK measurement.

### Imperial probe flight on Kejim Post

The native decision fixture checks the 8-unit height dead band, 16-unit correction cap, 128-unit advance boundary and strict 90-percent strafe clearance from Outcast AI_ImperialProbe.cpp. The staged medium-skill radar encounter spawned source actors 399, 600 and 601 with 250 health. The clearance traces recorded rejected lateral moves (0.121 and 0.263) and accepted moves (1.000). Combat uses native hull physics and fly AAS routing for an unseen opponent.

Probe combat and impact. The retail projectile uses Bryar presentation, originates at the gun bolt, travels 1600 units/second and aims at the chest. Its own collision resolves obstructions after the attack decision. In the Post fixture the nearby floor intersected the 128-unit downward trace at fraction 0.211. Alternate DEMP2 reduced health from 250 to 175 and left drop clear. Primary DEMP2 reduced it to 100 and set drop. At fraction 1.000 the alternate hit also set drop. The airborne probe restored with health 175 and its shock deadline, then died on approach to the floor.

Retail ext_data/npcs.cfg selects playerModel probe. The PK3 supplies model.glm, probe.gla, animation.cfg, skin and texture. CG_RegisterClientModelname sets the separate headModel handle only for a segmented head.md3. This probe has no such asset. NPC_Probe_Pain guards the head removal, two head effects and gravity change behind that handle. DEMP impulse, the electrical timer and drop state are outside that guard. The native actor preserves the single model. Its death effect is submitted at origin plus 50 vertical units.

The Kejim Post radar trigger brought three probes into play. Its lift travelled from Z −736 to −352 and returned. A radar probe fired at the player on easy, medium and hard during the encounter. The approach included a player shot, so this run does not establish sight-only acquisition. Probe patrol uses the same Outcast stealth check as stormtroopers. The patrol fixture activated source spawner 1534 directly and observed the authored two-marker script reach its second goal. Walking and running both resolved to BOTH_RUN1. Native AAS provided the route; the fixture checks arrival, not frame-for-frame flight trajectory.

The low and high DEMP2 cases each produced one destruction event. The high probe resumed its fall after loading the isolated save. JKX still uses its existing explosion visual. Particle and debris parity with the retail probe explosion remains open.

After extracting the shared perception and shock handling, the shuttle stormtrooper acquired Kyle and fired without a scripted target. The generator mouse completed both authored goals and passed its damage, shock restoration and death checks.

Probe sight-only acquisition. Outcast NPC_stats.cpp parses the retail probe horizontal FOV of 120 degrees per side and integer-divides its vertical setting of 45 by two. InFOV compares absolute angular error against those half-angles. The JKX declaration now supplies 240 by 44 degrees to the SDK. In the isolated Kejim Post fixture Kyle stood behind the probe, then appeared ahead at 160 horizontal units without firing. The probe gave a cautious look at 5168 ms, acquired Kyle at 12112 ms, and fired at 13792 ms after its 1654 ms attack delay. The radar room remains a separate combat check.

The probe now plays a dedicated BSE translation of probeexplosion1 at its origin plus 50 units, facing upward as in G_PlayEffect. DeathFX's active CLASS_PROBE branch plays only this effect. The separate small_chunks call is inside a commented-out team dispatch. Native conversion exports both retail MD3 legs and thirteen sprite images. The effect includes the animated blast, sparks, smoke, dust, camera shake, flash, fragments and bouncing legs. Two native BSE child-effect selections independently draw from the two retail leg models. BSE uses its own interpolation envelopes. The staged screenshot probe-explosion.png shows fragments, sparks and bolt-on parts in flight. Both electrical deaths occurred exactly once, including after loading mid-fall.

Probe flight qualification. The Post script sets running before moving to probe_patrol1 and probe_patrol2. Starting twice from the same isolated save, the probe covered 217.18 units under SET_RUNNING and 80.52 units under SET_WALKING in 1.6 seconds. The source speeds are 150 and 50 units/second. The native fixture also checks the Outcast fly/swim vertical correction at −100, +25 and +100 units of height difference (−64, +25 and +64 units/second). The probe uses this correction after native waypoint selection, disables SDK flight bob, and retains the last route yaw for its pain response. The SDK's default flight-speed implementation remains the inherited behavior for other flyers. Both patrol goals were reached. The fixed seed is not required for acquisition, and the fixture checks the actual chosen delay. In the final run it was 2809 ms after cautious interrogation; fire began 2912 ms after notice.

The Release native fixture and staged Post run cover the probe's patrol, combat and electrical-impact decisions. They compare behavior and boundary values. Native AAS chooses the route and native physics resolves collisions, so these checks do not establish identical per-frame coordinates to Outcast. Likewise, the particle counts, assets and major timings derive from Outcast but rendering and interpolation use BSE.

### Kejim Post ceiling guns

The six hanging guns are Outcast `misc_turret` map objects. Their reference runs from `TurretPain` through `finish_spawning_turret` in `codeJK2/game/g_turret.cpp`. The sixfold electrical damage multiplier comes from `G_Damage` in `g_combat.cpp`. The NS turrets, ion cannon and player-operated guns have separate behavior.

The converter reads the positive Y axis of the Ghoul2 `*flash03` tag in the barrel joint's frame. Each shot starts 15 units forward along the current posed axis. The mount approaches the target at up to 70 degrees of yaw per second and three degrees of requested pitch per decision, blended over 100 ms. A new target gets a sound alert at 256 units and a sight alert at 512 units with 20 additional light units. Loss of sight leaves the existing target eligible for fire for 2000–2150 ms. Shutdown arms the five-second search ping. The mapper's wait value is in milliseconds. The default is rolled once per turret at spawn.

The staged Windows Release run used `tools/tests/kejim_npc_runtime.py --ceiling-turret` on a fresh Kejim Post at 1920×1080. All six authored entities (275, 924–928) fired at medium difficulty. Easy spawned 924, 925 and 928. Gun 925 acquired the player at 4016 ms, set its fire deadline to 5416 ms, and fired on its next eligible decision at 5472 ms. Its rolled interval was 177 ms, with observed shots 224 ms apart on the native simulation clock. This is continuous fire while tracking. Outcast has no fixed four-shot burst in this gun's firing function.

Gun 925 had fired 16 bolts when switched off. It held at 16 over both disabled samples and reached 24 after reactivation. A DEMP2 primary hit took it from 100 health to 10 and temporarily stopped fire. Loading that save restored 10 health and the gun resumed shooting. A DEMP2 pulse destroyed it. The bolt graphic comes from the E-11 path. The pain and explosion use native BSE translations of `spark_exp_nosnd` and `turret/explode`, with the retail thermal explosion sound and burn mark.

A controlled floor mount in the same map fired upward, kept shooting briefly after the player left its room, then lost the target. Its acquisition and destruction each activated their named receiver. A nearby splash witness finished with 93 health and a farther witness stayed at 100. The separate `--turret-target` check passed for Jan, including friendly and neutral controls, actual E-11 damage, and opponent inheritance from Kyle.

The tests establish gameplay outcomes against the source rules. The exact sound mix, per-particle paths and Ghoul2 interpolation curve were not compared frame by frame in OpenJK2. Native BSE supplies the effect interpolation and the SDK supplies collision and simulation ticks. Desktop captures and detailed event times remain in the isolated charge-light test profile.

### Rifle scout reacquisition on Kejim Post

Outcast's `ST_CheckMoveState` distinguishes a direct hunt from movement toward
the squad's last sighting. A direct hunt ends on sight and a clear muzzle lane
inside the firing cone. A scout moving to a last-known position can finish when
it sees the enemy within 100 units, with the retail attack and roaming delays.
Pending scripted movement and a reserved combat point have separate ownership.

In the staged Release runtime, the `--scout-stop` fixture recorded the solo
trooper pursuing an obscured target, stopping at 204.9 units when the firing
lane reopened, then firing its E-11. In a separate squad run, the actor was
moving in scout state after losing sight and stopped at 80.4 units upon
reacquisition. The reservation fixture retained and transferred the shuttle
combat point after its occupant died. The forced-march fixture completed the
original navigation goal after release.

### Kejim Post shuttle escort

Outcast's `NPC_BSFollowLeader` calls `NPC_SlideMoveToGoal`, preserving facing while the movement command follows the navigation direction. JKX selected a detour around the shuttle crates but used the current view yaw to turn forward animation movement into displacement. Jan faced toward the encounter and kept running into crate 386. The same stall occurred with the chase and idle-pose changes removed from the game module.

The `--shuttle-escort` test triggers the opening follow order and positions Kyle near the grey officer. Jan now uses the local avoidance direction for horizontal escort movement while retaining animation speed and aim. The reproduced failure was the crate stall. The separate drop into the abyss was observed by the player.

### Grounded humanoid foot placement

The gameplay player model now uses Kyle's anatomical MD5 hierarchy. The cinematic Kyle mesh has femur, tibia and talus parented independently to the pelvis. A two-bone solve on that model cannot move the lower leg by rotating the hip. Gameplay Kyle retains his authored animation names, footstep events and hand tag. The calibrated model references the shared anatomical clip library. Jan, the anatomical stormtrooper, both Imperial officer models, Tavion, Luke, Desann, Reborn, Reborn Acrobat, Reborn Fencer, Reborn Force User and both Shadowtrooper variants have converted walk-IK bindings. Live Kejim guards use the anatomical stormtrooper. Its flattened presentation variant fails the tibia ancestry check. Cinematic actors and droids have no gameplay walk-IK binding.

The native solver samples the tarsal and targets the animated ankle at its original height plus the terrain difference. It takes the knee bend direction from the reference idle. The foot retains its animated orientation. On a missed floor trace that leg receives zero terrain shift. The controller releases joint overrides on leaving a grounded gait. The human collision hull and navigation do not use these offsets.

Kejim Post measurements from the staged Release runtime, in map units. The diagnostic casts up into the posed boot mesh at each tarsal and down onto collision. A negative gap is penetration at that sample. These measurements do not describe the entire sole.

| Actor and pose | Left boot gap | Right boot gap |
| --- | ---: | ---: |
| Kyle, flat idle | 0.14 | 0.01 |
| Kyle, cross-slope idle | 0.80 | 0.68 |
| Kyle, left foot up one 8-unit tread, IK off | 6.92 | 14.79 |
| Kyle, same pose, IK on | 0.14 | 0.01 |
| Kyle, right foot uphill, IK on | 0.14 | 0.01 |
| Jan, both stair orientations | 0.13 | −0.01 |
| Jan, cross-slope | 0.79 | 0.65 |
| Stormtrooper, stairs | −0.22 | 0.02 |
| Armed Imperial officer, stairs | −0.07 | 0.07 |

Reproduce the paired stair captures using `python tools/tests/walk_ik_stairs.py --q4 <retail-Q4-root>`. Refresh staged declarations with `tools/build/refresh_walk_ik.py --retail <Outcast-GameData/base> --q4 <retail-Q4-root>` after staging the engine and JKX module. The isolated charge-light profile holds the 1080p captures under `jkx/screenshots/STAIRS_*` and the matched measurements under `jkx/logs/walk-ik-stairs.log`. The `testMission feet <actor>` command reports each floor and skin hit independently. Only a sample with both hits gives a measured gap.

The Kejim checks included walking, running, turning, crouch walking, a foot losing support and reloading a save on split treads. Running retained an airborne swing foot with about 15 units of clearance. Jan, the test guard and the officer completed the death-animation to articulated-figure handoff. On Pit the player returned from BOTH_JUMP1 to BOTH_STAND2 with boot gaps of -0.05 and +0.05 units, and a 20-second bridge duel recorded Luke and Tavion taking off into flips. The repeated stair measurements qualify the listed rigs and poses; the unobserved Reborn and Shadowtrooper variants share the validated bindings.

## E-11 rifle

Current code shares the mode’s `fireTime` and `energyPerShot` between player and NPC firing. The absolute refire deadline is `nextAttackTime`. [Weapon crosswalk](jkx-weapon-source-inventory.md)

Reference: Outcast SP `wp_blaster_rifle.cpp`, `PM_Weapon`, `WP_TraceSetStart`, `G_GetHitLocFromSurfName`, `G_Damage`, `FX_BlasterProjectileThink`, and retail `ext_data/weapons.dat`. Player and NPC bolts use independent pitch and yaw errors. Primary trooper spread also uses current aim. The retail player and NPC trail definitions use different lengths. Weapon energy is spent from the shared blaster reserve.

Reproduce with `python tools/tests/kejim_npc_runtime.py --q4 "<Quake 4 root>" --weapons`. The fixture runs the staged game in Kejim Post. It aims from the HUD’s nominal shot ray and fires real bolts at the posed model. A primary head hit took a fresh guard from 30 to -10 health, and a separate torso hit from 30 to 10. Three primary shots spent three cells, then six alternate shots spent twelve. Refire deadlines are 350 and 150 ms with sub-tick remainder retained. Holding alternate with one cell left preserved it and selected the loaded rocket launcher. Guard launch diagnostics measured 1150, 1150 and 1610 units/s on easy, medium and hard, with base damage 6, 12 and 16. Jan retained her scripted door burst.

Named meshes use the struck surface and local limb landmarks. Previously converted unnamed meshes use the posed triangle’s weighted joint. Kejim’s existing guard mesh exercised that second path. Exact boundary hits across every skin, shield and saber reflections, and droid impact presentation have not been independently matched in OpenJK2.

## Bryar pistol

Both ranged paths use `jkxBoltProjectile::TraceSetStart` to clear the muzzle before launch. [Weapon crosswalk](jkx-weapon-source-inventory.md)

Outcast's references are wp_bryar_pistol.cpp, PM_Weapon, FX_BryarPistol.cpp, the charge sprite in cg_weapons.cpp, and retail ext_data/weapons.dat. Primary fire has a 400 ms refire and costs one cell. Alternate fire samples held time in 200 ms units, clamped to one through five and to the remaining cells. Each unit adds 14 base damage. Both shooters launch bolts at 1,800 units/s. NPC primary fire uses the shorter two-layer trail from effects/bryar/npcshot.efx. The charging light and charge-scaled wall sparks retain their JKX presentation.

Run tools/tests/kejim_npc_runtime.py --weapons with --q4 pointing to the retail Q4 root. The fixture samples all five charges, held primary, a one-cell release, empty-weapon selection, player head and torso damage, and the officer's projectile speed. It captures the held charge while turning in both camera modes. The first-person sprite previously remained at the simulation muzzle between draws. The presentation pass now positions it using the submitted weapon mesh and joints. Third person uses the displayed world weapon.

Kejim Post measured three primary launches 400 ms apart. Five successive alternate releases spent 1, 2, 3, 4 and 5 cells and launched at 14, 28, 42, 56 and 70 base damage. A fully held charge with one cell left fired at 14. A player primary dealt 28 to the head and 14 to the torso. The officer fired a 1,800 units/s projectile. The moving first- and third-person captures are bryar-charge-turn-0.tga and bryar-charge-turn-1.tga in the fixture profile.

## Stun baton

The current player and NPC strike entry point is `jkxWeaponFire::FireStunBaton`. [Weapon crosswalk](jkx-weapon-source-inventory.md)

Outcast's WP_FireStunBaton and WP_TraceSetStart supply the five-unit trace hull, 25-unit reach from the muzzle, 22 damage and 1,500 ms victim shock. Both inputs use the 400 ms fire interval and spend no ammo. The equipped hum comes from weapons.dat. The contact flash follows stunBaton/flesh_impact and the actor overlay follows CG_Player's fading, intermittent shock. CG_Weapon_f selects the baton on key 1 until the player owns a saber.

On a fresh Kejim Post, tools/tests/stun_baton_runtime.py measured stormtrooper health 100, 78 and 56 across primary and alternate hits. A distant swing left 56. Holding attack for 970 ms landed three strikes. A 500-health ordinary prop survived untouched, glass lost 999 health, and grate 373 changed from 10 health and solid to hidden with zero contents. The shock deadline expired. The same input selected native slot 12 before acquiring the saber and slot 2 afterwards. Two further presses extinguished and reignited the blade. In the recovered-weapon fixture a stormtrooper picked up the baton and damaged Kyle.

The converter marks retail glass brushes and material-12 breakables. The incremental refresh uses the source entity inventories for existing converted brushes. Kejim Base source entity 252 lacks a staged breakable and remains a map-conversion gap.

### Player saber contact in Pit

During an uninterrupted medium overhead cut, the pre-fix player trace missed the damage pass at 12,480 ms. The hand stayed within the position continuity limit while rotation moved the tip over 64 units. Held contact now checks the hilt for discontinuous translation. The Pit fixture checks the damage-pass timeline against consecutive samples of the same cut.

A separate pre-fix contact at 11,648 ms on move 31 was a legal zero. In Outcast SP, `PM_SaberInTransitionAny` accepts every wind-up, the quadrant transitions and only the first return (`LS_R_TL2BR`). `WP_SaberDamageTrace` also checks the playing torso. JKX uses that rule for transition damage and guard eligibility. A native fixture checks all start and return identities. The move-table audit matches 118 identities and 64 quadrant transitions, with 420 distinct clips resolving on each staged duelist.

The damage cap in `WP_SaberApplyDamage` depends on the victim's equipped weapon. The player previously failed the check because the weapon declaration's `saber_player_attack` value is a clip name. A medium-difficulty fight recorded a 95-health loss in one pass. With the equipped weapon check the traced Tavion hits in the strong-style exchange took 5, 47, 12 and 47 health. Organic body impacts select the embers and dark smoke from the retail flesh-impact recipe. Mechanical strikes and parries keep their spark effect. In the left-route strong-style repeat, seven basic cuts hit Tavion for 7 to 100 damage. A separate paired-lock reload reproduced the first lock frame and Luke's victory, but released at 6720 ms instead of 5264 ms. The save contained seed -953706143, but restoring objects advanced it to 774501548 before simulation resumed. Reinstating the saved JKX simulation seed after reconstruction reproduced every lock frame and Luke's strength-six winning tap at 5264 ms. The lock-only fixture also compares each actor's request and random seed on every decision.

In the controlled Pit player lock, a Reborn disarmed the 20-health player at 10192 ms with an upward hilt velocity of 350. The hilt returned through the owner-bounds pickup path, and the player caught it. A second contest disarmed the player at 10528 ms and also ended in a catch. This exercises the nonlethal lock finisher and immediate recovery. The isolated offset-replay fixture then saved the hilt airborne and placed a solid between the displaced player and the hilt. With and without loading that save, it settled at (827.55, -1100.08, -28.75) at 11664 ms, refused the obstructed pull, and recovered automatically at 26672 ms, the first tick more than 15 seconds after settlement. At 10 starting health the Reborn also won a lethal contest at 11360 ms. The player reached -10 health and the torso played the retail BOTH_RIGHTHANDCHOPPEDOFF clip. Player death destroys the equipped weapon, so this outcome is delivered to the player after weapon Think, within the same simulation tick. This verifies the death and the selected pose. Detached hand and cap geometry remain open. The staged contact fixture also verified all three ordinary throw ranks after the wrist-clearance change.

Outcast's WP_SaberLaunch requires 20 Force at every rank. Ranks one and two spend 20 immediately; rank three spends 10 on launch and drains while the hilt is out. In the staged Pit input fixture, all three refused 19 Force. Starting at 20, the logged launch balances were 0, 0 and 10. Launch and catch use the animated right wrist; launch checks both the three-unit hull at the wrist and the trace from the actor's origin. Separate aimed throws struck living Tavion, Desann and Luke. Each deflected the hilt, switched the blade off and left the hilt to settle under gravity. The ordinary stormtrooper still took thrown-blade damage. The shielded Galak mech branch requires a working mech actor and remains open.


Player throws use the same target visibility, rating and flight-speed rules as the Jedi path, and sample posed blade contact with outbound base damage 10 and returning base damage 0.1. The three-rank fixture checks launch, both flight phases and catch. Immersing an active hilt in native water switches it off. The scripted upper-arena target is separate from the ordinary authored-start duel.

Player and Jedi throws now share Outcast's solid-impact clearance and bounce budget. In the staged Pit fixture the player's outbound hilt hit the panel 79.09 units from the wrist, shortened its distance command to 29.09, cleared the panel by 10 units and returned to hand. Desann's returning hilt hit a panel at 153.79 and 153.29 units, cleared it by 10 each time and reached his wrist at 2832 ms. The NPC fixture holds Luke at range and disables competing Force attacks so that the obstruction is exercised. The ordinary uncontrolled fight can end without a throw.

Loose hilts retain their yaw rate on release, tumble in pitch and roll, change spin at a bounce, and stop with the blade socket horizontal on landing. In a staged Pit lock finisher, reloading an airborne player hilt reproduced all 82 sampled poses through landing. The hilt settled at 11920 ms with socket direction (-0.409, 0.912, 0). In the clear-path Jedi fixture Luke knocked Desann's hilt loose at 1152 ms. It tumbled, settled at 1840 ms and was caught at 2368 ms. In the blocked fixture it stayed flat until automatic recovery; that fixture failed its separate pain-coasting check because Desann was already stationary in the sampled pain frames. The retail hilt sounds are now converted through the same native sound command as the Jedi blade switches. In a later Desann trial Luke deflected the hilt at 1552 ms. The sound engine played the 809 ms shutdown at the impact point, followed by four positional bounce sounds. Desann caught it and reignited on the same tick at 2768 ms. The catch cue lasted 261 ms. The player lock fixture compared every bounce and catch cue, tick, position and decoded WAV duration before and after a midair reload. This checks engine playback and emitter placement, without a listening comparison.

Reselecting the saber with weapon-slot input also follows the flight state. In the Pit fixture, impulse 2 extinguished an outbound saber and let it settle under gravity. When used after the hilt struck the panel and began returning, the same input extinguished the blade at 23232 ms. It reached the hand at 23296 ms with no intervening blade damage pass. Switching weapons previously cleared the hilt when the SDK destroyed the saber weapon. A loose hilt now persists as an independent animated entity. In staged Pit a slot change from an outbound saber to the Bryar dropped the hilt. A settled-hilt save restored with the Bryar equipped. Waiting 15 seconds recovered the hilt with the Bryar still equipped. Reloading the same save and selecting the saber instead left the hilt out until an attack input pulled it into the hand. Killing the player during a separate throw left a visible-model entity whose hilt settled at 24000 ms and expired at 28112 ms, 5008 ms after death, without a catch sound.

The Pit pickup fixture also moved the player into contact with the settled hilt while the Bryar was equipped. The catch sound played, the saber became the equipped weapon and the in-flight flag cleared. Selecting the saber after automatic recovery ignited it. Selecting it while it was still on the floor left it extinguished until the catch, matching the true weapon-switch condition in Outcast's `PM_FinishWeaponChange`.

The authored-start test walks diagonally left before aiming at Tavion. Short approach commands sample floor support ahead, and timed samples of player position reject falls to the lower central floor. A run with no damaging basic cut remains a failed observation even when another move connects. Thrown blades now use the same posed sweep for player and NPC wielders. Outcast's outbound base damage is 10 for the player and 2.5 for an NPC. Both use 0.1 on return. In the ranged Pit fixture Desann redirected an airborne saber to Jan. At 1248 ms the blade registered one victim, dealt 57 damage and left her at 43 health. In a separate guided throw, a grounded Jan at the midpoint was below the returning blade and took no damage. Placing her closer to the wrist put her in its descending path. The blade registered 0.1 base damage and accumulated one point on each of two passes, at 9968 and 10032 ms. Outcast sets a 25-point minimum against a target without a saber. Each pass cost Jan 25 health, taking her from 250 to 200 before the catch.

Outcast distinguishes blade knockaway from physical hilt impact. Luke and Desann can knock away a thrown blade when its sweep reaches them or their guard. Tavion shares their special behavior on hilt impact. In the Pit return-panel check Luke intercepted Desann's blade at 1504 ms with zero damage. The now-extinguished hilt underwent two wall impacts and reached Desann at 2736 ms. Before the fix the same sweep dealt Luke 16 damage, and his hilt-impact response only ran 48 ms later.

Outcast's `WP_SaberInFlightReflectCheck` tests moving missiles every flight update. In staged Pit, the player's thrown saber reflected an E-11 bolt at 15.13 units from the blade. Desann's reflected one at 18.84 units. Both bolts retained their incoming speed of 1,500 units per second. Desann's blade let a bolt outside the 32-unit envelope pass and detonated a rocket 12.60 units from the hilt. Luke took splash damage. The retail deflection sound played, and the native deflection effect loaded. Visual fidelity of its particles remains unverified.

In the Pit crossing-throws fixture, Desann threw at 10976 ms. The player's input followed the observed launch. Desann intercepted the player's lit hilt at 11104 ms, and the player's returning blade intercepted Desann's outbound hilt at 11120 ms. Both owners caught their sabers. The fixture synchronizes to Desann's actual launch because his decision time varies between fights.

When a Jedi dies during a throw, Outcast drops the extinguished hilt under gravity. JKX previously cleared its render entity on death. In the staged Pit owner-death fixture Desann died at 8704 ms during an outbound throw. His hilt bounced, settled at 9424 ms, and expired at 13712 ms, the first simulation tick more than five seconds after death. This test uses a scripted kill during an otherwise normal NPC throw.

Outcast's right-hand finisher uses the `r_hand` surface, `r_hand_cap_r_arm_off` on the severed hand, and `r_arm_cap_r_hand_off` on the arm (`g_combat.cpp`). Both cap surfaces in retail Tavion's GLM carry flag 2 (initially off). Their shader resolves through `shaders/common.shader` to a base texture and an additive noise-modulated glow. The converter now emits two additional MD5 meshes using the GLM parent hierarchy. Verification against the staged models found that Tavion, Luke, Desann and Reborn each retain their complete original joint table, that the hand and wrist share no mesh surfaces, and that together they contain every intact surface with its original material plus the two caps. The ordinary actor mesh still excludes the hidden caps. Kyle’s gameplay rig also has both variants. The finisher snapshots the animated joints before lethal damage, displays the wrist mesh on the existing actor animator, and places the detached hand at the strike pose with its held saber. In controlled Pit locks both Reborn and Kyle had 73 joints, with less than 0.0001 unit of measured wrist displacement at detachment. At 2688 ms Luke defeated Reborn with BOTH_RIGHTHANDCHOPPEDOFF. Saving the moving hand and reloading preserved its wrist model, position (744.011, −1000.331, −27.807) and velocity (−71.962, 98.755, −38.717). Reloading the earlier mid-lock save also reproduced the separation. Q4 rigid-body physics handles the flight and bounce. Its complete landing trajectory has not been matched to retail.

Separate open items include shielded Galak, remaining lock finishers in ordinary play, and Force Speed damage scaling.

Outcast's ordinary saber damage passes through `CheckArmor`. The three generated JKX style declarations had inherited an armor bypass. With the bypass removed, the staged Pit fixture `duelist_spawn_runtime.py --saber-shield` measured unshielded hits of 20, 30 and 50. With 50 shield points those hits cost 12, 18 and 30 health and consumed 8, 12 and 20 shield points. With 100 shield points they cost zero health. These controlled impacts exercise the damage declarations and player damage pipeline independently of blade placement.

For a mild pass (`baseDamage <= 1`), `WP_SaberApplyDamage` protects the player and saber wielders from a killing blow. The staged fixture delivered the mild damage declaration to Kyle and Tavion at three health and observed one health afterward on both. In the separate returning-blade fixture Desann's saber still dealt 25 per pass to Jan, who carries a blaster. Galak's boss-specific damage rules remain open.

A real return sweep also crossed a grounded Reborn with three health in Pit. The fixture assigns him to the opposing team so friendly-fire rejection cannot hide the contact. He lost two health and survived the return. Luke intercepted the hilt when used as the receiver, exercising a different branch.

Outcast has no Force Protect power. Its shared force enumeration in OpenJK's code/qcommon/q_shared.h places Protect and Absorb inside the Jedi Academy-only block. WP_SaberDamageTrace does have an interaction with player Force Speed: it uses offense power three and multiplies base damage by one minus the current time scale. JKX accelerates player movement with the world clock at normal speed. The retail time-scale and damage interaction remains open.

Outcast checks the current torso animation and firing state for ordinary saber cuts in WP_SaberDamageTrace. Only the two flip attacks have the 300 ms unpowered margins in PM_PowerLevelForSaberAnim. JKX previously suppressed the first and last 15 percent of every ordinary NPC cut, independently of blade position. The shared contact controller now checks the actual torso pose for both player and Jedi. In the staged Pit lateral-cut exchange, Kyle damaged Tavion three times. Tavion’s BOTH_A1__L__R started at 30640 ms and ended at 30890 ms. It dealt 20 damage at 30816 ms and 10 at 30880 ms. The latter contact was 96 percent through the swing and was previously ineligible.

WP_SaberDamageEffects raises the per-unit contact damage to at least 10 against an enemy-team NPC without a saber, except Galak Mech. This happens before multiplying by the length inside the model. A held ready blade has zero base power but also carries DAMAGE_NO_KILL. In the staged Pit idle-blade fixture, the standing player issued no attack and the contact trace remained in LS_READY. A stormtrooper at 180 health lost 83 and 96 health on successive passes and survived the rest of the 1.5-second hold at one health. A Reborn in the same fixture registered a posed-body contact and stayed at 180. The returning blade has no held-ready flag. On the revised build Desann's actual returning blade took 67 and 80 health from Jan on separate passes, superseding the earlier 25-damage observation. The retail torso hit-location thresholds use the Ghoul2 surface and the impact offset from the posed chest. Before the surface-location pass, JKX used the nearest triangle joint for saber hit-location weights.

The shared humanoid surface lookup now follows the Outcast SP surface branches in G_GetHitLocFromSurfName. Each saber ray carries its first struck mesh surface and crossing position through the depth calculation. WP_SaberDamageAdd keeps the more critical location across rays by comparing the retail health fractions. The native interval fixture distinguishes an exit surface when starting inside from an entry surface when starting outside. The Pit safe-left lateral-cut run produced three player hits on Tavion (38, 82 and 5 damage). Tavion hit three regions on the player's torso surface, weighted as upper center (2x), side chest (1x) and arm (0.5x). Her hit on the arm surface near the hand received the hand modifier (0.25x). These are weights before contact depth, caps and armor. The tests use converted MD5 joint positions for retail limb-bolt proximity checks. Exact positional equivalence of every limb tag remains unmeasured.
The staged Kejim Post weapon regression also passed after sharing the surface lookup: one E-11 headshot took the 30-health target to -10, a torso shot left 10, and the Bryar head/body damage checks passed.

The converter now exports the hand, foot and knee hit markers from vertex 2 of each authored tag, including its bone weights. The shared saber and blaster hit-location lookup evaluates those markers on the current pose. The staged mesh check reconstructed all 132 markers on 23 humanoid declarations within 0.001 units of the retail bind-pose positions. Tavion’s previous joint centers missed the hands by 3.16–3.19 units and feet by 4.69–4.74. Her knee markers blend the femur and tibia. Stormtroopers have neither knee marker, so a hips hit on those models no longer qualifies as a knee hit. A fresh safe-left Pit run completed 72 input intervals and recorded three damaging player strikes on Tavion. The mesh comparison measures bind pose; the fight sampled hips and leg contacts and does not individually establish every moving marker.

Held-saber lock eligibility now uses the retail attack, powered transition, special torso animation, and parry predicates. Broken guards and reflected shots no longer count as parries for lock entry. The directional lock is chosen from the playing torso cut. The native saber sweep fixture covers the state boundaries. In the staged safe-left Pit run, 315 player attack passes produced 14 damaging player contacts on Tavion, including hits classified at both feet and the knee. None of those attack passes intercepted her blade. A separately initiated Luke–Tavion contest ended at 5264 ms; every paired frame and the winning press matched after reload. This verifies restoration, not natural lock entry.

A remaining difference precedes the lock decision itself. After a trace enters the saber collision entity, Outcast checks both swept blades in WP_SabersIntersect and the current inter-blade separation in WP_SabersDistance. For held blades on medium, the close-distance test is strictly below 10 units; the swept-intersection path has separate distance gates. JKX SampleRay (now `SaberDamageForTrace`) currently requires the sample segment to pass within two units of the opponent’s current blade. Any port of this check also needs the retail collision-entity gate and wall ordering so a nearby opponent alone cannot trigger a lock.

Held-blade contacts now trace the sample ray against the opposing guard bounds, stop at world geometry, and test the two animated blades. Close blades use current segment distance. At greater separation the four swept-triangle pairs must intersect within the retail distance limit. The native fixture covers crossing, separated, coplanar and stationary-blade cases. Guard bounds use the JKX controller's committed/guard states for the retail weaponTime and pending block decisions; exact tick equivalence of those states remains unverified.

In the staged Pit bridge fight, Tavion intercepted Luke at 31680 ms with 17.037 units of current separation. The moving blades crossed between poses. At 31744 ms the fight entered BOTH_CWCIRCLELOCK/BOTH_CCWCIRCLELOCK on frame 15 through ordinary combat. Luke won at 33872 ms and both actors later dealt damage. In a separate safe-left player run, Tavion intercepted the player's sweep at 21024 ms with 11.891 units of current separation. That run failed the reciprocal damage criterion: Tavion killed the player before he hit her. An earlier run failed in the opposite direction. The strong-style run passed with one player attack interception, two damaging player cuts and four damaging hits from Tavion. These encounters establish ordinary NPC lock entry and player blade interception; player lock entry and lock finishers in ordinary play remain open.

Lock entry now uses the shared Outcast field-of-view check, standing hull tops for pitch, and collision-clipped movement along the three-dimensional line between the actors. WP_SabersCheckLock2 computes its spacing adjustment from the length of the authored NPC scale vector; default scale leaves the adjustment at zero. The converter reads the individual NPC definitions. The controlled Luke–Desann top lock measured 42.706 units between origins, with opposing pitches of 17.496 degrees. Reloading mid-lock reproduced each paired frame, input and Luke's rank-three Push at 7392 ms. The controlled player–Reborn top lock measured 37.025 units; the player's view reported 10 degrees down after starting at 35. This checks legal placement on the flat Pit floor. Obstructed alignment on a slope remains unmeasured.

The authored-start, safe-left medium-style player exchange entered a circular lock with Tavion at 27552 ms through combat. The actors were 48 units apart and started at frame 23. Tavion broke the lock with Force Push at 32704 ms, and the player's controller released on the next simulation tick. The player hit Tavion again at 35088 ms and she hit the player at 41488 ms. The exchange completed all 72 input intervals. This establishes ordinary player lock entry, a Force interruption, and recovery on both sides. A hand or disarm finisher in ordinary play remains unverified.

### Force Speed during saber combat on Pit

Outcast SP uses simulation scales of 0.75, 0.5 and 0.25 for the three ranks. Its active duration is 10,000 ms multiplied by that scale. During player Speed, a damaging saber cut uses power three and its base damage is multiplied by one minus the scale. An NPC matching Speed compensates its animation, movement and facing against the player's slowed world clock. The source rules are in `wp_saber.cpp` (Force Speed and blade damage), `bg_panimate.cpp` (animation rate), `bg_pmove.cpp` (movement frame time) and `NPC_utils.cpp` (turn rate).

The staged medium-style player–Tavion exchange used the safe left approach from Pit spawn. Rank two produced exactly 5,000 game ms of 8 ms simulation steps, 48 powered damage passes at base damage 3.75, and double-rate player cut playback. The simulation returned to 16 ms ticks and subsequent cuts played at normal rate. Eight damaging basic cuts were attributed to the player's displayed attack pose, four during Speed. Tavion activated her own Speed twice. The fast-sweep check now follows the recorded simulation steps until the first tick that crosses 50 game ms. It verified 41 uninterrupted high-travel passes. Rank one, rank three on the player, mid-Speed reload and weapon-wheel overlap still lack runtime qualification.

The same staged Pit exchange now checks all player Speed ranks. Rank one ran 7,500 simulation ms on 12 ms ticks with 65 powered passes, base damage 1.875 and 1.333× cut playback. Rank three ran 2,500 simulation ms on 4 ms ticks with 22 powered passes, base damage 5.625 and 4× cut playback. Both returned to normal timing and produced reciprocal player–Tavion damage. The first rank-three trial met the timing and damage-pass checks but had no confirmed player surface contact. The repeat recorded nine damaging player basic cuts across the encounter. The rank two figures above are from its separate run.

The wheel's instant reset now reapplies the active player Force scale. In the Pit reload fixture the player saved at simulation time 1544 with scale 0.500, let Speed expire, and reloaded. At 1568 the clock was again 0.500. Opening the wheel reached 0.090, cancelling immediately restored 0.500, and expiry restored 1.000. Run with `python tools/tests/weapon_wheel_time_scale.py --pit-reload "<Q4 installation>"`.

### Dropped saber catch order and Force inputs during a lock

Outcast `WP_SaberDrop` marks a loose hilt as returning immediately. `WP_SaberThrow` then tests the current wrist distance (16 units) and the trace from the actor axis to the wrist before running gravity, pulling or advancing the guided flight. JKX skipped that check for a falling equipped hilt and ran it after moving an independently simulated hilt. The player, NPC and independent hilt now test the current position first. The listed `TORSO_HANDRETRACT1` has no entry in the installed retail humanoid animation table.

In the controlled Luke–Reborn lock, Luke disarmed Reborn at 3920 ms. The new hilt began at the wrist with 350 units/s upward velocity. Reborn's wrist trace was clear, distance 0, with no broken parry. He caught it on that tick. Reloading mid-lock reproduced the outcome and timestamp. Exact frame scheduling of this immediate reacquisition still lacks an OpenJK2 observation. In the separate Desann ranged fixture the hilt was away from the wrist. Its 37 falling samples matched across reload, then it settled at 1760 ms, was pulled at 1776 and caught at 2288.

Outcast `ForceSpeed` and `ForceHeal` both reject activation during a saber lock. In the staged Pit player–Reborn fixture, a player at 75 health with 100 energy requested each power through its gameplay impulse. The lock persisted for 24 and 25 sampled ticks respectively, with health and energy unchanged. Pull and weak Push also retained the lock. Rank-three Push released it and consumed 15 energy.

#### Catch recovery and mid-contact steering

Outcast's `WP_SaberCatch` leaves the existing weapon timer alone. At the authored Pit start, holding primary while the saber returned started `BOTH_S2_S1__R` at 4848 ms after a 4832 ms catch. The previous JKX build started it at 5040 ms. Reproduce with `tools/tests/saber_contact_runtime.py --catch-attack` and the retail Q4 path.

The paired-lock fixture also saves immediately after Luke hits Tavion, then compares the next damaging contact with uninterrupted play. The per-frame AI scheduling queue controls whose movement goal gets a full steering update. Rebuilding that queue in entity order changed Luke's next turn and increased damage from 12 to 18 although his animation frame matched. JKX now restores the queue after actor restoration. Both runs hit at 6336 ms, fraction 0.4256, for 12 damage. The lock release, survivor pose and two-victim checks also passed. This changes the JKX save layout to `0x4a4b5812`.

#### Thrown hilt versus breakable brushes

Outcast's `WP_SaberImpact` handles a damageable brush before the normal return/bounce decision. A hilt deals twice the remaining health, capped at 20 for non-glass brushes above 50 health. A separate blade sweep can damage the same brush through `WP_SaberApplyDamage`. JKX's former player-only hilt path requested scaled damage from a fixed 60-damage definition. NPC hilts omitted the brush rule entirely.

The staged Pit `saber_contact_runtime.py --brush-throw` fixture launched one player throw through a 100-health pane and into a 200-health solid panel. Glass took 200 at 3520 ms. At 3600 ms the blade's accumulated 20 applied the retail minimum of 25 to the solid panel. At 3616 ms the hilt took a further 20, leaving 155. Both hilt impacts emitted the player's discovered sound and sight events at radii 256 and 512. In separate 10-second ranged Pit fixtures (`pit_saber_exchange.py --native-only --battle ranged --opponent desann --trial 2 --return-wall brush` or `glass`), Desann's returning hilt reached a 100-health panel, dealt 20 to solid or 200 to glass, and returned to his hand. These fixtures cover brush contact and recovery. The shared blade pass now raises the camera flare at the damage point for non-actor targets with damage enabled, as in retail. Matched 1080p Pit captures taken 14 ticks after the throw input show the flare over the panel. The hit still applied 25 damage at 3600 ms. The existing flare draw path checks camera direction and solid occlusion and expires after 100 ms.

Outcast also tests line of sight to a maglock's origin before applying blade damage. An inventory of the 45 installed BSPs found eight authored `misc_maglock` entities across Bespin Streets (2), Bespin Undercity (1), Nar Shaddaa Hideout (2), Starpad (1), Streets (1) and Yavin Trial (1). Pit has none. The converter lacks a dedicated maglock path. The source rule and its gameplay qualification remain open.

#### Thrown saber impact alerts

`WP_SaberImpact` emits player-owned sound and sight events on ordinary impacts at radii 128 and 256. Their level depends on remaining blade length. The lit sight event adds 50 to the perception light value. An extinguished hilt adds zero. Breakable brushes keep their separate 256/512 discovered events. `WP_RunSaber` adds 100 to the occasional in-flight danger sight event.

The staged Pit brush-throw fixture also replays a throw into a solid wall and a throw interrupted by extinguishing the blade. The outbound lit hilt hit the wall at 3760 ms and emitted both discovered events at the impact position. The dropped hilt bounced off the floor at 5024 ms, emitted both suspicious events there and settled at 5616 ms. These observations verify event generation. An NPC listener's decision to investigate was outside this fixture.

#### Player attack input during a saber lock

Outcast's `PM_SaberLocked` advances the locked pose only on a new primary attack press. The staged Pit `duelist_spawn_runtime.py --player-lock-pressure` fixture enters a controlled lock with attack already down, using easy difficulty, player offense two and Reborn offense zero to isolate player pressure. The paired frame stayed at 22 across all 23 entry samples. Each subsequent 200 ms attack press changed the frame exactly once by two. Releasing attack preserved the frame. The eleventh press reached zero and awarded the player victory with strength two. This establishes input handling after controlled entry. The earlier 27552 ms player versus Tavion entry above verifies acquisition in ordinary combat.

#### Saber lock release voice and top-lock spacing

Outcast's `PM_SaberLockBreak` sends `EV_JUMP` to the initiating fighter and to the opponent on a stalemate. The client resolves that event through the actor's basic jump voice. In the controlled Pit pressure fixture the player won on press eleven at 9088 ms. The native sound emitter played Kyle's retail jump sample for 548 ms on that tick. Luke's voice profile resolved to a 914 ms sample on his 5264 ms victory in both continuations of the paired save. The separate loser pain and pushed-voice rules still require comparison.

The Tavion top-lock restore fixture failed its entry-spacing assertion before those releases: the requested separation was 32 units and the actual separation was 38.4. Luke advanced the requested 6.4 units. Tavion's 6.4-unit approach immediately hit Luke (trace fraction zero). Retail also clips both approaches; whether these two contact hulls agree with retail here remains unverified. The replayed release sounds alone do not qualify the full fixture. A fresh safe-left medium-style Pit exchange completed 72 input intervals with damage in both directions and no lock.

#### Paired lock entry clearance

At top-lock entry the native sweep against Luke returned a downward contact normal while Tavion was still 6.4 units from his near face. Repeating the sweep with an explicit axis-aligned moving box returned the same result. Both physics bodies measured 32 units across. Outcast's `WP_SabersCheckLock2` uses the other actor's movement bounds with `G2_NOCOLLIDE`. Its six-plane box trace (`CM_PlaneCollision`) uses the latest entering face and a 0.125-unit clip epsilon. JKX now applies that rule to the paired actor. A separate native sweep retains world and other entity obstructions, and the earlier of the two contacts limits travel.

On the staged Pit runtime, Tavion stopped against Luke's near face at 32.125 units with normal (1, 0, 0). Luke won at 5264 ms. Reborn reached the authored 37.025-unit separation and Luke won at 3136 ms. Desann reached 42.706 units and Luke broke the lock with Force Push at 7392 ms. All three `saber_lock_restore.py --lock-only` fixtures reproduced every paired frame, pressure input, and release after reloading the lock. The Tavion fixture also checks the near-face normal and the retail separation tolerance.

The full Pit restore fixture also reproduced the next damage event after saving at the 16896 ms hit. Killing the locked Tavion interrupted the pair, and Luke resumed attacking. The replacement Tavion now has a distinct fixture name so a later lock with the living replacement cannot be mistaken for continued pressure against the dead partner.

#### Random draws during paired locks and player hilt recovery

Outcast uses `Q_irand` for lock strength, timeout draws, and the hand-strike and disarm checks. JKX now feeds these branches through the existing Raven integer generator using the saved game RNG. The health gates, roll bounds and comparison operators retain their retail values. The separate pain or pushed-voice draw before a finisher is still missing, so an identical initial seed alone does not establish an identical retail contest.

With the updated module in Pit, a Reborn disarmed the 20-health player at 10144 ms. Reloading with the hilt airborne reproduced all 82 recorded position and orientation samples through landing at 11664 ms. The unobstructed pickup, blocked pull, bounce sounds and timed recovery passed. Against the 10-health player, four controlled trials produced the hand finisher. Each played BOTH_RIGHTHANDCHOPPEDOFF, left health at -10, and detached the held hilt with a 73-joint hand and zero wrist displacement at the logged precision. The player-finisher fixture checks the mesh and kill within the same trial. These forced lock entries verify the outcome paths. They do not measure the rate of finishers in an ordinary Pit fight.

After the RNG change, the Luke–Tavion restored contest again matched every paired frame, input and release. Luke won at 5936 ms with strength five. In the separate medium-style safe-left player run, Tavion struck at 23136 and 23200 ms and killed the player. The fixture observed 17 fast player damage passes, zero attacking rays against Tavion, and no lock. That run failed its reciprocal contact requirement.

#### Directional attacks after a completed saber return

In the failed medium-style player exchange recorded above, 44 damaging pass ticks had both a player pose and Tavion's origin. Sampling 129 points along each current blade segment put the nearest of those samples about 45.7 units outside Tavion's movement box. This measures the displayed segment at the recorded tick, not the entire swept arc. The runtime reported no Tavion candidate on the damaging attack rays. At 13920 ms the sweep did reach one victim on move 31 (`BOTH_R2_B__S1`), with base damage zero. Outcast's `PM_SaberInReturn` recognizes only `LS_R_TL2BR` for this damage calculation. The overhead return therefore remains effects-only.

After a completed return, `PM_WeaponLightsaber` can accept a new directional attack. `PM_SaberAnimTransitionAnim` connects it using the return's end quadrant. JKX had unconditionally returned to ready. The shared controller now honors the submitted player or Jedi request, including the retail chain limit. The medium and strong chain-limit draws use the saved Raven integer generator. In the staged `saber_move_restore.py --player-only` check, the medium overhead return ended at 15675 ms, the right-to-left transition started at 15680 and ended at 16047, and the requested left-to-right cut began at 16048. All seven directional cuts and the mid-cut reload also passed.

With the return change staged, the medium-style safe-left exchange completed 72 input intervals. The player dealt 25 and 47 damage on separate passes of an overhead cut. Tavion also dealt damage, including six on the same tick as the player's first hit. The bridge NPC duel ended with Luke defeated. After Luke started 80 units below Tavion, Tavion hit him at 19904 ms. Seventeen ordinary cuts reached their end and five were interrupted by logged contact or pain. No early replacement was unclassified. Neither result establishes how often finishers occur in ordinary player combat.

#### Losing a paired saber lock

Outcast's `PM_SaberLockBreak` rolls pain or a pushed voice on a victory or draw. The pain event carries a random parameter from 0 through 75 which selects the sample independently of the loser's health. The pushed variant is rolled for both actor types, but `G_AddVoiceEvent` requires an NPC. JKX now makes both draws before the finisher check and plays the result after deciding the exchange. This keeps native sound diversity from changing the finisher roll.

In the staged Pit fixture, Tavion played her 757 ms pain sample (parameter 44) at 5936 ms. Advancing the initial RNG by one draw produced pushed variant two (626 ms) at 5264 ms. Both trials matched the full lock, reaction, and release after reload. The player played 757 ms and 731 ms pain samples for parameters 38 and 14. Pushed variants two and three correctly produced no player voice. The 20-health disarm landed at 7440 ms and the subsequent reload reproduced all 82 airborne hilt samples through landing at 8960 ms.

#### Ordinary Pit lock pressure

The seven random comparisons that nominate a blade clash for a lock in `WP_SaberDamageTrace` use Outcast's integer generator. JKX now uses that generator in both the attack-against-attack and attack-against-guard branches. The staged fixture's `--engage-tavion --tap-attacks` sequence walks the safe-left route from spawn and repeatedly presses and releases attack. It reports offense, actual lock winners, paired health at release, and any finisher. It uses the authored actors and leaves their health and lock state under gameplay control.

On medium difficulty with medium style and offense three, the player won a 48-unit circular lock at 29440 ms with strength three. Tavion had 282 health. Tavion won the second lock at 36832 ms with strength four, while the player had 40 health. Each side subsequently landed another damaging cut. Neither losing fighter met the retail finisher health gate (50 for Tavion, 25 for the player). On easy with strong style the two actors exchanged damage without locking over 240 input intervals. This verifies an ordinary player lock victory; an ordinary player disarm or hand finisher remains open.

#### Lock entry when a blade meets a guard

Outcast's `WP_SaberDamageTrace` rolls for lock entry after a damaging trace meets the other blade. When the defending blade traces into the swinging one, it checks the guard pose and defense rank. When the swinging blade traces into the guard, it also requires active defense, after the first probability draw. JKX previously used the same guard gate in both directions and could choose the effects-only trace when both blades reported the contact. It now selects a damaging trace and tests active defense in the appropriate direction. The native sweep fixture checks an inactive guard in both directions, the first random draw and the ready-stance threshold.

The staged medium-style, medium-difficulty safe-left fight recorded 60 player attack passes, one player blade interception, and two damaging contacts on Tavion (5 and 44 damage). On easy with fast style, the player reduced Tavion to 27 health at 36128 ms and killed her with an ordinary cut at 36384 ms. Neither run entered a lock. These fights exercise normal damage alongside the new decision fixture; a finisher from a low-health lock in ordinary play remains unverified.

#### Optional manual saber block

In Outcast, `g_saberAutoBlocking` defaults to 1. With it set to 0, holding block suppresses primary and alternate attack and refreshes the player's defense deadline to 100 ms after the current tick (`g_active.cpp`, `ClientThink_real` and `ClientThink`). The held-blade parry and wide player guard require a deadline strictly later than the current tick (`wp_saber.cpp`, `WP_SaberParry` and the saber bounds update). JKX exposes the held action as `_block`, which can be bound with `bind <key> "_block"`. It uses the existing user-command flag byte. The Pit fixture exercises automatic, unguarded, held, released and expired defense against the same E-11 projectile.

In the staged Pit run, the same 1,500-unit/s E-11 bolt left the player at 100 health with automatic block, held manual block and released manual block. On release the parry began 64 simulation milliseconds after the last held tick. Idle and expired manual defense both left 93 health. All seven directional cuts advanced and the saved overhead cut resumed at frame 5 with identical blade endpoints.

On the safe-left route with automatic block, medium difficulty and medium style, 240 player input intervals produced ten damaging contacts on Tavion and four on the player, including mutual damage at 16992 ms. Four player attack passes reported blade interception. No lock or finisher occurred in this fight.

#### Saber damage to door maglocks

Outcast's `WP_SaberApplyDamage` traces horizontally to the maglock origin from the wielder for a held blade and from the hilt in flight. JKX applies that test before accepting accumulated blade damage. On the staged Pit runtime, the same player attack sequence dealt 50 damage to an exposed test lock, zero to one with a thin obstruction covering its center, and 50 to ordinary breakable scenery behind the same obstruction. The thrown-hilt brush regression still destroyed the glass and damaged the solid panel. The subsequent run below covers the thrown blade.

The retail BSP fixture `tools/tests/saber_maglock_doors.py` checks eight lock origins against solid door-brush planes. The two Hideout locks lie 12 and 14 units from their doors, Starpad's lies 10 units out, and Nar Shaddaa Streets' lies 6 units out. The other four are flush. Bespin Streets lock 171 meets both leaves of team `mars`; Undercity lock 78 meets both leaves of team `famine`. These are brush intersections in the source data. Runtime door association, the shared activation count, destruction targets and the conversion of the actual campaign lock remain open.

The flight damage trace now uses the submitted hilt position. The animated blade base and hilt position are separate inputs to the sweep. The expanded Pit fixture uses a damageable panel without the breakable-brush impact flag, matching the distinction in Outcast's `WP_SaberImpact`. Two staged runs produced the same outcomes. The held swing dealt 120 damage across two contacts with the exposed lock and zero when its center was covered. The thrown blade dealt 60 with the center exposed, zero when it was covered at the lock, and 60 when the obstruction was back toward the player. The covered ordinary panel took 60 from the throw. All four throws registered a blade candidate at 3440 ms; none applied hilt-impact brush damage. These fixture values establish the visibility rule, not the authored lock's health or destruction effect.

The converter now collects `misc_maglock` with its retail door-lock MD3, yaw, independent destruction target and cargo explosion sound. The native RBSP writer fixture checks the declaration, asset references and failure on a missing converted model. `jkxMaglock` follows the source-facing trace to the door, snaps to its face normal, and counts locks on the activation receiver. Its eight-unit half-extent collision body receives saber sweeps without blocking player movement. The authored lock model does not receive the separate thrown-hilt brush damage.

The staged Pit `saber_contact_runtime.py --maglock-release` fixture linked two locks at 10 health. A railgun damage request left the first at 10. A player attack destroyed it and left the door locked with one lock. A diagnostic saber hit on the remaining lock unlocked the door. Reloading the one-lock save restored both the count and the locked state, and the final hit unlocked it again. This fixture uses a single door. Named-trigger activation, teamed doors and authored destruction particles still need runtime qualification.

Retail Yavin Trial passed native campaign runner preparation and exported a 233010-byte script. Full scene export stopped at the existing fog-volume check for `textures/yavin/water_yavintrail` and rolled back its generated dependencies. No playable Yavin Trial map was staged. The eight BSP placement checks and the Pit test do not establish in-map campaign acceptance.

A second staged Pit setup placed one maglock on each of two teamed door leaves. Both resolved to the same named brush trigger. Requests to activate that trigger with two locks and again with one lock left both leaves stationary. After the last lock broke, the same request moved the leaves 20.15 units in opposite directions. Destroying the first lock also activated its independent named destruction target while the team remained closed. Locks without a destruction target now skip the lookup, eliminating a spurious empty-target warning. This is runtime evidence for teamed leaves and named triggers in a controlled encounter.

In a separate ordinary fast-style, medium-difficulty fight on the safe-left route, seven player cuts damaged Tavion and Tavion dealt five damaging contacts in return. There was one blade interception and no lock entry over 240 input intervals. A low-health finisher under ordinary input remains unverified.

#### Contact point when a sweep starts inside a posed body

Outcast's Ghoul2 trace uses the first surface crossing as the contact point. When the ray starts inside, its damage fraction is zero and its first crossing is an exit. JKX previously placed the effect at the interior start even when the exit was known. The shared sweep now uses the exit for the contact point while preserving the zero damage fraction for guard ordering. A segment wholly inside the body retains its interior contact. The native sweep fixture passed with an exit at 3 units, a second entry at 6, and a 2-unit fully interior segment. Impact direction still comes from the sweep in JKX. Outcast records the surface normal.

The staged hard-difficulty medium-style Pit run completed 240 input intervals on the safe-left route. The player and Tavion each dealt damage on six passes. Tavion won a lock at 26944 ms with the player at 61 health. Both landed damage afterward. The trace qualifies ordinary combat and lock recovery. Only the native fixture distinguishes the inside-origin effect positions.

Outcast records the first Ghoul2 collision normal for damage direction and uses that normal to orient its body-hit effect. JKX now carries the world-space posed-triangle normal through both entry and exit crossings. A sample wholly inside the body has no crossed face and keeps the existing sweep direction. The native fixture checks opposite oblique normals for an entry and an inside-origin exit.

In the staged medium-difficulty strong-style fight on the safe-left route, five samples crossed Tavion's posed surface. All five normals were unit length within 0.003, and four had an absolute dot product below 0.95 with blade travel. At 15072 ms one right-leg sample returned a normal of (0.997, -0.057, -0.004) for blade travel (-0.325, 0.441, -0.837). The player dealt damage on four passes and Tavion on five. Neither entered a lock. These are collision and gameplay traces; they do not measure the rendered particle distribution.

#### Move state on a saber lock release

Outcast's PM_SaberLockWinAnim and PM_SaberLockLoseAnim select both full-body release clips. PM_WeaponLightsaber then clears the initiating fighter's saberMove on return from PM_SaberLocked. The opponent retains any move assigned by the loss animation. When attack input resumes with no current move, the retail weapon logic selects from ready. JKX now carries these distinct states through the paired release and resumes from ready at the end of the hold.

The staged Pit fixture started its Reborn with ignited blades. After a 9504 ms stalemate both played BOTH_A3_T__B_ on torso and legs in the same tick. The initiator reported LS_NONE and its opponent LS_A_T2B. A second lock timed out as a draw. In the third, the fencer disarmed its 40-health opponent at 6992 ms, started an overhead cut at 7104 ms, requested PRESS_LOCK during the strike at 7408 ms, advanced 41.3 units over the sampled half-second, and dealt 13 damage at 9920 ms. The follow-up check verifies the pressure request before the loser's recovery expires and requires attributed damage and observed health loss after closing range. Reloading a separate Luke–Tavion contest reproduced every paired frame and input, Luke's strength-five victory at 5936 ms and Tavion's loss reaction.

In ordinary play on the safe-left route (fast style, hard difficulty) Tavion and the player entered a circular lock at 20576 ms. Tavion broke out with rank-three Force Push at 25728 ms. Both subsequently dealt saber damage. This verifies an interruption, not an ordinary low-health finisher.

#### Maglock swipe-length damage

Outcast's WP_SaberDamageForTrace weights a collision-box hit by the length of the trace remaining after entry. A trace starting inside contributes half the swipe if it exits, or the whole swipe if it stays inside. WP_SaberDamageAdd preserves the fractional amount until the pass is applied. The native maglock now follows these rules and uses the existing scaled entity damage definition. Posed actor damage retains its separate per-sample rounding.

In the staged Pit fixture the same held cut at 3488 ms previously accumulated 6 and the entity applied the fixed style damage of 40. The new pass accumulated 25.16 and applied 26, taking the 10-health maglock to -16. The second lock continued to hold its door, including across reload. The native fixture checks outside entry, an inside-origin exit, a wholly contained trace and a sub-unit trace. Ordinary non-maglock scenery still needs the corresponding brush versus model damage audit. The easy, medium-style safe-left player fight produced four damaging contacts in each direction and one blade interception over 240 input intervals, with no lock.

### Retail maglock door gallery

Run `python tools/tests/saber_maglock_gallery.py "<Outcast GameData/base>" "<Quake 4 installation>" --visible` to rebuild the room and watch the Bespin lock test. To explore it manually, enter `devmap jk2/maglock_gallery`. The fixture scans the retail BSPs and copies the door brushes, face UVs, movement directions, original lock standoffs and paired leaves into eight lit bays. Campaign script receivers and surrounding mission geometry are outside the fixture.

The staged JKX run found eight mounted, damageable locks across ten leaves from six maps. The player saber destroyed Bespin Streets lock 147 and forward input took the player from X=100 through the frame to X=178.87. The remaining seven locks passed the mounting check; traversal after destruction was exercised only on the first door.

### NPC class in saber locks

Outcast uses the actor's NPC class for the Luke and Desann lock-strength bonus and for the boss health threshold in lock finishers. The JKX lock controller now reads the authored class, falling back to the definition name for actors without a class key. A controlled Pit test gave the Luke definition Reborn class and saber offense 1. At medium difficulty its nine post-save strength draws were all 1 or 2. Reloading reproduced each draw, every paired frame, and Tavion's victory at 5376 ms. This fixture checks strength and restore. The class-dependent finisher health threshold was compared in source only.

The boss health threshold is now verified on the staged Pit map. The test spawns the Reborn definition with Tavion's NPC class, saves during a lock at 50 health, and replays the same contest at 50 and 51. Luke won at 3024 ms with strength six each time. At 50 health he disarmed the opponent, including after reload. At 51 the opponent retained the saber. Every paired frame, input and release matched between the two 50-health runs.

Outcast also uses NPC class when deciding how often a Jedi presses attack during a lock. On medium, Tavion's upper bound for the random draw is 3, while a civilian's is 1. The fixture replayed the engine's recorded random seeds; three button decisions distinguished those rules. Run `saber_lock_restore.py --lock-only reborn --boss-threshold --rng-offset 12` with the retail Q4 path. This exercises a controlled lock and does not establish finisher frequency in ordinary play.

An ordinary hard-difficulty, strong-style player exchange on the safe-left Pit route failed the contact check. Tavion killed the player on the upper floor before the trace recorded any player blade crossing her posed surface. No lock occurred. This run supplies no ordinary finisher evidence.

### Damage applied to ordinary scenery

On the older staged build a held saber contact with an ordinary solid panel accumulated 5 but removed 60 health. A thrown contact accumulated 30 and also removed 60. The ordinary entity damage path consumed the fixed style definition. The shared saber pass now supplies its scaled scenery damage definition to all non-actor receivers. In a fresh visible Pit fixture, the held strike accumulated and applied 32. The thrown blade accumulated 1 and applied the unarmed-victim minimum of 25. Covering the test lock's center prevented damage in both cases. This checks delivery of the accumulated amount; the retail sampling difference between brush solids and placed models remains open.

The failed hard strong-style safe-left fight recorded 162 attack passes and two blade interceptions. Of the 22 candidate rays tested against Tavion, only two crossed her render bounds. Both occurred at 20640 ms, ended at local heights 8.04 and 6.76, and returned zero posed intervals and zero renderer triangle hits in either direction. Tavion landed five hits. In a separate lateral-cut run, neither of the two candidate rays entered her render bounds and Tavion landed two hits. These runs did not establish that the body tracer dropped a real contact. The exchange check now prints the ray, guard and damage counts before reporting a failed contact gate.

Outcast's exterior solid hit in `WP_SaberDamageForTrace` weights damage by the remaining swipe distance. Brush models cap the incoming sample at one before distance weighting. Converted BSP inline entities now carry their brush identity even when their visible model is an external mesh. In the visible Pit panel fixture the same held attack removed 100 health from the ordinary model and 38 from its brush counterpart. The thrown blade removed 25 from each. Covering the lock center prevented damage in both modes. The fixtures use synthetic receivers. Initial penetration of an ordinary solid and the behavior of an authored breakable door remain unverified.

The medium-difficulty, medium-style safe-left Pit exchange completed 240 input intervals with eight damaging player hits and seven from Tavion. The trace recorded five player attack passes with a blade interception. Neither actor entered a lock during this run.

The visible maglock gallery extracted eight retail lock assemblies across six maps. On every assembly, a player saber swing registered damage, the lock disappeared, and forward movement carried the player past the frame to X = ±196.56 (frame outer edge ±160). The extracted gallery exercises the door leaves and lock linkage. Campaign triggers and scripted consequences require separate checks in their original maps.

### Saber contact while the blade changes length

Outcast constructs the previous tip at the current blade length before comparing poses in WP_SaberDamageTrace. A stationary hilt and direction therefore use the full radial trace during extension and retraction. The previous length still limits the intermediate samples on a moving cut. A blade one unit long or shorter contributes no damage. JKX now applies these rules and uses the component tolerance from VectorCompare2.

In the staged Pit two-victim probe, the same blade at the same final length accumulated 142 damage with a stationary, extending, or retracting blade. The one-unit control accumulated zero with its base inside the first actor. The mid-contact restore reproduced the next damage event after the hit at 6944 ms. A medium-style authored-start exchange on the safe-left route completed 60 intervals. The player dealt 76 and 29 damage on overhead cuts, and Tavion landed seven hits. A separate repeated-tap run left the upper arena floor while the player still had 100 health and failed the route gate. Neither fight produced an ordinary lock finisher.

### A saber swipe into world geometry

In Outcast, WP_SaberDamageForTrace reports a world hit to WP_SaberDamageTrace. The moving blade still samples its first intermediate point after a base hit, ends the intermediate sweep on a world hit, and tests the tip separately. JKX previously clipped each ray to the world but continued sampling the remaining points and arc segments. The shared sweep now propagates that hit. A closer confirmed posed-body contact takes precedence over the world behind it.

In the staged Pit floor probe, the same 48-unit blade translated downward two units. At four units of clearance the extrapolated rays reached the floor and three samples ran (base, first intermediate point, tip). At 52 units of clearance all six ran. Run saber_lock_restore.py with --sweep-only and the retail Q4 path to repeat this check independently. The full paired-lock restore also passed.

On the safe-left route the medium-style player failed the damaging-contact check: four tested rays entered Tavion's render bounds but none crossed her posed triangles. Tavion landed three hits. In the easy strong-style exchange the player dealt 19, 24 and 36 damage and Tavion landed two hits. Both attacks and reload checks used the staged module. Neither ordinary exchange entered a lock.

### Blade interception during a moving sweep

WP_SaberDamageTrace clips the hilt displacement and interpolates blade direction after a base interception. Within an arc it records the tip before interpolating the direction for the next radial sample. It finishes that group of radial samples, skips later arc segments, and traces the adjusted tip. The shared JKX moving sweep now follows this order.

In the visible Pit sweep probe the blade translated 16 units. A guard eight units into the extrapolated 32-unit ray intercepted at fraction 0.25. Both a hilt interception and an interception 20 units along the blade reduced forward tip travel to 4.00 units. Raising the guard eight units clear preserved all 16.00 units. With a 90-degree turn at the same base interception, forward travel measured 6.30 units for a six-unit blade and 4.29 for a 48-unit blade. The longer blade crossed four radial sampling positions. These five checks run with saber_lock_restore.py --sweep-only.

In a safe-left, medium-style player exchange the trace recorded a player interception at 13280 ms with fraction 0.7433 and tip displacement 33.520 units from the unobstructed endpoint. Tavion won a lock at 16192 ms while both actors had full health. Both landed subsequent hits. The player dealt 8, 33, 8 and 10 damage, and the route completed 60 input intervals. The lock did not reach the health gate for a finisher.

### Which saber movements trace a curved sweep

WP_SaberDamageTrace uses the move, playing torso animation and time scale to decide whether to subdivide a wide swing. JKX previously selected subdivisions by base damage. Held and thrown traces now consult the wielder's current move and torso. The source audit compares all 50 spinning clips, 24 special jumps and 11 special attacks to their respective Outcast predicates. Some clips belong to more than one set.

In the staged Pit probe, each case used the same two-unit hilt motion, 48-unit blade and 90-degree turn. A basic cut, wall-run stop, spinning transition and lunge each generated 18 rays at zero base damage. Ready and ordinary roll generated six. A non-spinning transition generated six at normal speed and 18 with the slow-time branch selected. The probe supplies that branch input directly. Ordinary Force Speed timing remains a separate check.

The medium-style safe-left player exchange failed the damaging-contact check. Only one of five tested rays entered Tavion's render bounds, ending at local (21.78, 2.62, 53.08). It returned zero posed triangles in both directions. Tavion landed five hits.

An easy strong-style run also failed the contact gate: none of its five candidate rays crossed Tavion's render bounds. A medium-style lateral-cut run on the same route completed 72 input intervals. The player dealt damage on six passes and Tavion on two. No lock was observed in these trials. The final integration samples the move, pose and slow-time decision when each due blade pass is submitted, before the shared resolver processes both actors.

On the final staged build the lateral-input exchange again completed 72 intervals on the upper floor. The trace recorded seven crossings of Tavion's posed surfaces and five player damage events. The separate paired-lock fixture reproduced Luke's victory at 5936 ms and the next damage event after the 6944 ms contact save.

Outcast's WP_SabersCheckLock reads the current torso backstab and its remaining time on both fighters. In the staged Pit fixture, an independently played backstab previously admitted the first lock. With the playback check in place, Luke and then Tavion each blocked entry with 1,334 ms remaining, and the ready pair entered. The controlled Pit follow-up held the fighters' decisions while the torso animation advanced. Tavion blocked entry with 310 ms remaining and entered the lock one simulation tick later with 294 ms remaining. The pose trace still showed BOTH_A2_STABBACK1 on the accepted tick. The paired restore fixture reproduced every frame through Luke's victory at 5,936 ms. The safe-left player exchange completed 72 intervals with damage in both directions and no lock or finisher.

Outcast rejects paired locks between actors on the same playerTeam, even after one targets the other. In staged Pit, the team-entry fixture explicitly targeted the player with Luke and then Tavion from the same position. Previously both entered the lock. With team equality checked at lock entry, Luke was rejected and Tavion entered. A separate ordinary medium-style safe-left exchange completed 72 input intervals, with two damaging player cuts and three damaging Tavion contacts. No lock occurred in that exchange.

The ordinary safe-left Pit tap sequence now explicitly releases injected input between attack presses. A hard, medium-style fight completed all 240 input intervals with six player blade interceptions, 14 player damage events and seven Tavion damage events. No lock began. A controlled player lock separately advanced from frame 22 to 18 on press, held 18, then reached 14 on the next press. The existing player-lock-pressure fixture covers the held-button case.

One remaining source difference is audible during the contest itself. After a nonwinning press, PM_SaberLocked can issue an exertion event to the attacker and, for two partner poses, a reaction to the defender. The native controller advances the frames but currently emits its lock voice events at release. This affects both the sounds and which random draws the subsequent contest consumes.

Mid-lock exertion and defender reactions now follow the event branches in PM_SaberLocked. A nonwinning attack press can select a jump or numbered vocalization. The opponent reaction is eligible in BOTH_CWCIRCLELOCK and BOTH_BF1LOCK. The player pressure fixture held frame 22 for 23 ticks without a player cue, then won on the eleventh press. The sound emitter reported all three Kyle pushed samples (888, 705 and 1018 ms), the jump (548 ms), and a Reborn pushfail response (1201 ms). In the Luke–Tavion fixture the four mid-lock decisions, sample durations, contest frames, inputs and release repeated after restore. Tavion requested a gloat with zero duration; the retail English archives have no Tavion gloat sample.

Neither ordinary medium-style safe-left trial entered a lock. The lateral trial recorded damage in both directions but failed the basic-cut gate. The separate 240-interval tap run passed with five damage events confirmed against an active medium-style basic cut. A naturally occurring lock finisher remains unverified.

After the mid-lock voice port, the controlled offset-12 Luke–Reborn contest produced the hand finisher at 3808 ms. The former fixed 100-frame hand checkpoint saved the still-locked fighters. The fixture now times the defeat in the uninterrupted contest and loads the initial pair for a separate hand checkpoint. All three playbacks detached the same posed hand with its hilt. The wrist position and velocity matched at reload and again eight simulation frames later while the hand was moving. Luke acquired the second Reborn during recovery and started his next attack at 4576 ms, after the 4342 ms weapon deadline.

On the same staged build, the controlled player disarm occurred at 9744 ms with 20 health remaining. The player loose-hilt fixture reproduced 81 airborne positions and orientations, landed at 11248 ms, rejected an obstructed pull and returned the hilt at 26256 ms in both timelines. Both finishers used controlled lock entry.

In Outcast SP, PM_SaberLocked checks both torso animations. When an external action replaces either lock clip, the active pain timers decide the result. The staged Pit fixture restored one settled Luke–Tavion lock four times. A scripted standing pose produced a stalemate. Nonlethal world damage bound BOTH_PAIN2 or BOTH_PAIN3 on the injured Jedi at 1808 ms. A single injured fighter lost, while injuring both produced a draw. Each case released once at 1824 ms with zero contest strength. Ordinary SDK locomotion no longer advances the paired torso and legs during the contest. The player pressure fixture uses simulation-frame waits and verified 23 held-input ticks without advancement followed by victory on press 11.
The medium-style safe-left Pit run completed 240 input intervals with six damaging basic-cut contacts and damage in both directions. It produced no natural lock. The uninterrupted controlled Luke–Tavion contest repeated all frames and eight voice decisions after restore and ended at 5264 ms in both timelines.

Outcast WP_SaberDamageTrace lowers the tracing fighter's power-3 special to power 2 against Luke, Tavion or Desann before considering a lock. The native sweep fixture covers master and ordinary defenders, a basic cut, an inactive special window and power 4. SABER_LOCK_CHANCE records the two powers, effective tracing power and eligibility.

A safe-left Pit fight on medium difficulty produced five lock decisions. At 21024 ms two medium-power overhead cuts intercepted and entered the paired poses on frame 22. Tavion broke the contest with Force Push at 26176 ms with 4848 ms left. Both sides subsequently dealt damage. This verifies ordinary lock entry and Push escape. The special-power reduction and a disarm finisher were not exercised in this fight.

Held blade power now follows PM_PowerLevelForSaberAnim using the playing torso. Outcast returns 1 for the entire parry-through-broken-parry enum range, including the knockaways inside it, before the later switch is reached. Unrelated poses return 0. Desann and Tavion attack groups use power 4 and 2 respectively. Player Force Speed overrides only the tracing player's power; the opponent reads the player's actual pose. Basic cut, transition, and guard-break decisions now use those pose-derived values.

The previous medium-style safe-left trace reported power 2 for 110 walking, 52 standing and 26 choke sweeps. After the change the staged Pit fixture joined all 527 player sweeps to the torso pose on the same tick and compared with the retail enum order: 170 at power 0 and 357 at power 2, all matched. Four damaging medium-style basic cuts were verified, with damage also coming from Tavion. This run contained no lock or finisher.
In a separate staged safe-left fight with rank-2 Force Speed, the player maintained the power-3 override for 25 powered damage passes during the 5000 ms interval. The test verified normal timing and normal-rate cuts after expiry.

The staged safe-left player fight matched all 487 player and 407 Tavion sweeps to the retail power of the torso playing on the same tick. In the medium Pit bridge duel the same check matched 1065 Luke sweeps and 1066 Tavion sweeps. Tavion launched five forward flip attacks. Across her flip slashes, 19 opening and 19 closing sweeps had power 0 and 85 interior sweeps had power 3. Her flip stab had 5 opening, 21 interior and 4 closing sweeps with the same power transitions.

The bridge trace also exercised the master defense adjustment in combat: Tavion traced at power 3 against Luke and used effective power 2, with both accepted and rejected lock-chance rolls observed. Later the two entered a circle lock at 60672 ms. Luke won it at 61456 ms with strength 6, without a finisher. Both resumed combat and Tavion ultimately defeated Luke.

The retained Pit near-placement weak-guard trial 2 records a finisher from an AI-initiated contest. Luke and the Reborn were both in overhead attacks at 39712 ms, entered BF1/BF2 on frame 22, and remained paired until Luke won at 42288 ms with strength 6. At that tick the Reborn released the hilt with velocity (0, 0, 350), cause lock, and the disarm was applied. This was a prolonged encounter with 5000 starting health on both actors and an explicit style override. It establishes spontaneous entry and disarm in that fixture. It does not establish finisher frequency in ordinary gameplay.

Three fresh native Pit near-placement Luke versus Reborn trials on medium with ordinary health all ended in Reborn deaths without a lock entry. The battle harness now checks recorded NPC finishers against the same pair's winning release, a physical disarm or the hand death pose as appropriate. It detected both a removed hilt-release event and a mismatched winning timestamp when replaying altered copies of the retained trace in memory. A normal-health spontaneous finisher remains open.

The staged ranged Pit owner-death fixture now saves while Desann's unlit hilt is airborne after his death and plays through its expiration on both sides of the load. WP_SaberDrop records the dead owner's drop time. WP_SaberUpdate checks a settled hilt against that time with a strict greater-than-5000-ms comparison. In the fixed-tick run the drop occurred at 8688 ms. Position, velocity, owner and death timestamp matched on restoration. Both timelines settled at 9408 ms and expired once at 13696 ms, the first eligible 16 ms tick. The test uses a scripted kill during an actual throw.

### Holstered saber recovery on Pit

The focused `--holstered-hilt` fixture reloads one dropped hilt with the Bryar equipped. The timed catch at 18592 ms kept the Bryar selected. Manual saber selection and recall restored the active blade. During a close pickup with the Bryar still selected, the hilt dropped back to gravity at 4496 and 4528 ms, sounding at its moving origin both times. The catch followed at 4544 ms at the second drop position and selected the saber. Outcast's `WP_SaberDrop` preserves existing yaw spin on these repeated drops. Spin preservation is matched in source.

### Player input with an immersed saber hilt

Outcast suppresses primary and alternate attack in PM_WeaponLightsaber when SEF_INWATER is set, and WP_SaberThrow also checks the flag before launch. The JKX presentation extinguished the blade but the previous Pit run still launched a rank-one throw and spent 20 Force underwater. In the staged safe-left `--wet-input` check, immersion extinguished the equipped blade. Primary and throw produced no cut or launch. After draining the same volume, throw launched from the same position with the full 20 Force available. This verifies held-player input separately from airborne saber behavior.

### Which fighter can lose the saber on a broken guard

In Outcast WP_SaberDamageTrace the broken-guard roll checks the attacker's entity number and the defender's defense rank. At the default realistic-combat setting, an NPC attacking a player with defense below rank two qualifies for the one-in-three draw. JKX additionally required the defender to be a Jedi NPC, which excluded the player before the draw. The shared resolver now dispatches a successful disarm to the wielder of the broken guard. The separate knockaway of an attacker retains its own eligibility rule. No lock threshold or probability changed.

The native sweep fixture passed its draw and impulse checks. In a medium-style, medium-difficulty safe-left Pit exchange the player dealt 25, 21 and 5 damage, and Tavion landed four hits. There was no lock or broken-guard disarm. Player eligibility for this branch is matched in source and awaits a witnessed broken-guard release.

The separate 20-health lock checkpoint exposed a fixture issue: with notarget, the Reborn could extinguish its saber and interrupt the pair on the first tick. Keeping the player targetable exercised an actual contest. Offset seven produced the disarm at 5792 ms. The airborne checkpoint replay matched 84 hilt positions and orientations through landing at 7344 ms. Both runs rejected an obstructed pull and timed out at 22352 ms. This is a lock-finisher regression test, separate from breaking a standing guard.

### A Reborn physically breaks the player's guard on Pit

The focused `duelist_spawn_runtime.py --player-guard-disarm` encounter starts the player at 100 health with rank-one defense and aims at a strong-style Reborn. Normal attacks, damage and the one-in-three disarm roll remain active. With automatic blocking disabled in the reused test profile, blades intercepted but the player never bound a guard reaction. The encounter and the authored-start Tavion test now explicitly select retail automatic blocking.

At 7600 ms the blades intercepted at fraction 0.9297, the player bound BOTH_H1_S1_TL, and the Reborn knocked the hilt loose. It settled at 8368 ms and the player caught it. A second trial registered an interception at 6512 ms before any recorded damage to the player, bound BOTH_H1_S1_T_, and landed the hilt at 7168 ms. The verifier requires the interception and broken-guard clip on the release tick, followed by landing and catch in the same trial. Removing either interception or landing from the trace failed the check.

In a separate medium-style authored-start fight, Tavion entered BOTH_CCWCIRCLELOCK at 65376 ms and won at 67952 ms with the player on six health. PM_SaberLockBreak excludes her winning BOTH_CCWCIRCLEBREAK release from the finisher roll even at that health. The player subsequently landed two more damaging hits. A spontaneous eligible paired-lock finisher in an ordinary player fight remains unverified.

### Manual block released at blade contact

WP_SaberDamageTrace distinguishes a defender holding a ready or parry pose from one actively blocking. With manual block released, an actual attacking blade intercept breaks the defender's ready or parry pose. JKX previously discarded that contact reaction before either weak or strong cuts could break the guard. The staged resolver keeps the narrow blade volume in manual mode, checks the incoming move, and selects the broken pose using PM_BrokenParryForParry. From LS_READY the pose is BOTH_H1_S1_B_. The native sweep fixture checks each parry direction, both outcomes from a top parry, and that only a top parry draws randomly.

On the upper Pit floor, the rank-one player faced the Reborn with manual block released. A strong cut disarmed the player at 7600 ms and the hilt landed at 8352 ms. A medium cut at power two crossed the blade in the swept interval at 5872 ms, bound BOTH_H1_S1_B_, and released the hilt. It settled at 6624 ms and was caught. With automatic blocking enabled, a strong cut broke the ready pose at 10544 ms, with landing at 11296 ms and a subsequent catch. Use the three modes of `duelist_spawn_runtime.py --player-guard-disarm` to reproduce them.

The normal medium-style safe-left test failed its contact gate: Tavion dealt four hits and killed the player before a player attack crossed her posed mesh. The fast-style run completed 60 intervals and recorded ten basic-cut damage events against her. Tavion won a paired lock with the player still at 85 health; both fighters subsequently landed hits. The player was above the retail 25-health finisher threshold at release.

### Maglock gallery strike placement

The visible gallery test now measures approach distance from each extracted door leaf and pitches the standing cut for the authored lock height. A level cut from a common aisle position missed Bespin Streets 147 (56 units high) and Nar Shaddaa Hideout 1104 (50 units high). Adjusting pitch alone recovered Bespin. The Hideout lock attaches at X=141.75, recessed 14 units behind the Bespin lock. With the approach distance measured from the door, all eight strikes damaged and removed their locks and forward input crossed every frame. The fixture used the staged player saber and original door geometry throughout.

### Player parry knockdown and recovery on Pit

Outcast's WP_BrokenParryKnockDown accepts the player as well as NPCs. The shared interception resolver now routes a successful knockdown roll to the player's full-body fall. PM_CrouchAnim selects the standing or crouched fall from the legs. PM_GettingUpFromKnockDown uses a crouched recovery when crouch is requested or standing clearance is obstructed. A player can request a Force get-up with jump at levitation rank two or higher. An NPC with levitation at rank one can select it independently.

The native saber sweep fixture checks recovery selection for all five fall identities. In the staged Pit runtime, the controlled player fall resumed from frame 7 after loading a mid-fall save. Both timelines started BOTH_GETUP1 at 3920 ms and the restored player could swing again. The crouching run played BOTH_KNOCKDOWN4 then BOTH_GETUP_CROUCH_B1; holding jump at rank two selected BOTH_FORCE_GETUP_B4. Both animation channels were sampled. Reproduce with duelist_spawn_runtime.py --player-parry-fall. This fixture explicitly starts the fall and does not qualify its frequency in combat.

In the separate six-trial guard encounter a Reborn broke the player's guard at 6512 ms, the hilt landed at 7136 ms and was recovered. No eligible player fall was observed in that run. A spontaneous player parry knockdown and a low-ceiling player recovery remain gameplay checks.

The staged Pit clearance test repeats the crouched fall with identical input on the same upper-floor spot. Crouch is released three frames after the fall starts. With a solid ceiling 48 units above the feet, between the 40-unit crouched and 64-unit standing hulls, both channels played BOTH_GETUP_CROUCH_B1. After removing that ceiling, both played BOTH_GETUP4. Two visible runs passed these checks along with the mid-fall reload and Force get-up.

### Signed guard-break draws on lower-offense swings

WP_SaberDamageTrace consumes Q_irand(0, power - defense) for an eligible weak cut against an active guard and tests whether the result is positive. For a released guard the follow-through test instead accepts any nonzero Q_irand(0, offense - defense). With offense one and defense three, Raven's signed multiply and shift normally produce -1; the old clamp always produced zero. The saber resolver now uses those two comparisons and advances the saved Raven random stream even for a zero-width range. Native fixtures cover negative values, a zero sample, zero width and a positive range.

In the staged upper-floor Pit encounter (--player-guard-follow), the Reborn's medium cut intercepted the player's released blade at 4592 ms. The skill roll returned -1, the player's two channels took BOTH_H1_S1_B_, and the attacker advanced from frame 8 to 9 of BOTH_A2__L__R with its original start and end times. Removing the interception, bind, or signed result from the recorded trace makes the verifier fail. In the rank-one defense control, a separate medium cut disarmed the player at 5872 ms, the hilt landed at 6496 ms, and the player recovered it.

### Recoil from the bottom quadrant

PM_SaberBounceForAttack maps Q_B and Q_BR to LS_B1_BR. The shared JKX controller previously indexed eight quadrants into seven bounce moves. For a bottom-origin move such as LS_A_LUNGE that selected the first deflection instead. The native fixture checks all eight directions. An authored-start fast-style Pit exchange still produced four damaging player contacts, with no paired lock or bottom-quadrant rebound observed in that run.

### Rank-one player melee parry

Outcast assigns 300 ms of weapon time to a player with rank-one saber defense on an ordinary melee parry. In the staged Pit test a Reborn intercepted the player's blade at 8368 ms. The lower parry clip ended at 8418 ms. Both channels still displayed its final frame at 8656 ms with the parry move active. The controller returned to ready at 8672 ms, the first simulation tick after the 8668 ms deadline. This check covers melee contact with the equipped blade.

### Deflection and knockaway of special attacks

Outcast SP tests the attacking move or special torso pose before resolving deflection. It reduces a power-three special to power two against Luke, Tavion, or Desann. JKX used that exception for lock eligibility but subsequently restricted deflection and knockaway to the seven basic cuts. The shared contact resolver now uses the same attack classification and effective power here. The weak guard-break skill roll still uses the attacker's original animation power.

The native saber fixture covers a lunge, a flip slash against a master and an ordinary defender, an ineligible transition, and the knockaway skill draw. In the staged Pit bridge encounter Luke knocked away two ordinary Reborn cuts. At 6400 ms both models bound the reaction and Reborn lost his hilt. He caught it at 6608 ms and attacked again. All seven early cut replacements had blade-contact events. Special-attack eligibility is fixture-verified; neither runtime knockaway was a special.

### Player fast-style crouch lunge

PM_SaberAttackForMovement accepts a forward crouch lunge from one of the three standing saber poses or within 500 ms of rest. PM_Move records rest at zero velocity with no horizontal command or positive up command. JKX had required ground contact and counted speeds up to 16 units/s as rest. The player now uses the authored stance and input/velocity predicates and checks zoom before selecting a special.

In the staged authored-start safe-left Pit encounter with --player-lunge --style 1, ordinary input started six full-body lunges. One hit Tavion for 82 at 22944 ms. At 23584 ms Tavion intercepted the same lunge on frame 22. The glancing dot was -0.743179. Tavion bound her top-left parry and the player bound BOTH_D1_TL___ on that tick, 47 ms before the original lunge deadline. This was a directional deflection. Tavion uses style five, which excludes the separate knockaway reaction.

### Special knockaway and player takeoff sound

In an ordinary Luke–Tavion bridge fight, Tavion started a lunge at 36976 ms. At 37248 ms her blade crossed Luke's on frame 9. Luke bound BOTH_K1_S1_T_ and Tavion bound the bottom-quadrant recoil BOTH_V1_B__S1 on that same tick. Luke subsequently lost the duel.

Outcast's player lunge emits EV_JUMP, while the jump attack and flips also play the Force jump on the body channel. The staged player's safe-left Pit fight recorded four lunges and four 548 ms jump samples, with no Force jump sample on any lunge. The runtime verifier now checks a lunge contacting Tavion or her saber and one takeoff sound per accepted lunge. The Force sound on a player flip or jump attack was matched to source but was not exercised in this encounter.

### Jump input during the opening of a strong cut

Outcast PM_CheckJump permits a forward jump attack during the first 500 ms of an ordinary cut or PM_SaberInTransitionAny, which includes the attack starts. JKX rejected starts in the weapon and again in the shared move controller. Both now use the same retail move and time predicate. The player checks the current leg pose for a spin and accepts the authored saber stances for the strong jump's stationary gate.

In the staged Pit test (--native-only --from-spawn --engage-tavion --style 3 --player-jump-attack), player input started BOTH_S3_S1_T_ at 11360 ms and bound the full-body BOTH_FORCELEAP2_T__B_ at 11520 ms. The jump and Force sound durations on that tick were 548 and 1410 ms. The player rose from Z -31.75 to 69.88 in the sampled poses and landed back at -31.75. The test aims at a fixed upper-floor landing on the safe-left approach, and measures takeoff rather than damage to Tavion. The native move fixture includes the 499/500 ms boundary and excluded moves.

#### Player facing at saber lock entry

Outcast checks the observer's posed head in InFOV when eye angles are available. JKX now samples the converted player sight joint for this check. The staged Pit pressure fixture recorded an animated player head before lock alignment and released on the eleventh tap. In an ordinary medium-style, medium-difficulty fight from spawn, the lock began at 28,272 ms and ended at 31,520 ms. At release the player had 42 health and Tavion had 254. Tavion won from BOTH_CCWCIRCLELOCK. Both the winning counterclockwise release and the player's health independently excluded a finisher. The low-health finisher remains open in ordinary gameplay. Opt-in traces report why a lock candidate failed an entry condition.

#### Random draws after a saber guard breaks

Outcast uses Q_irand for the guard disarm, the strong-style fall chance and the top parry's recoil direction. JKX now uses its Raven integer sampler for all three. In the six-trial staged Pit rank-one guard test, the Reborn disarmed the player five times. On the first release at 6576 ms, the hilt settled at 7328 ms and was recovered. All 32 Reborn interceptions had LS_READY in the last sampled player pose. A ready guard can be disarmed but does not qualify for WP_BrokenParryKnockDown. These trials therefore do not establish the spontaneous knockdown; the next encounter needs a second interception while an upper parry is still held.

#### Melee parry direction from the posed eyes

Outcast WP_SaberBlockNonRandom measures contact height from the animated eye bolt and the horizontal side from view yaw. JKX's player and Jedi now use the same sampled point for melee parry selection, retaining horizontal head displacement. In the staged rank-one Pit test a player interception at 12528 ms was 16.967 units below the posed eye and 22.917 below the hull eye. The hull would select a lower parry. The posed sample selected BOTH_P1_S1_T_. A separate top parry started at 6384 ms and released at 6688 ms, the first tick past its 300 ms deadline. Removing the posed-eye flag from the trace fails the fixture. This checks the ordinary parry, not a knockdown.

#### Two attackers against a player upper parry

The opt-in Pit fixture `duelist_spawn_runtime.py --player-crossed-guard` spawns a fast and a strong Reborn on the upper floor. Both choose their own attacks. The player aims at the strong opponent with rank-one automatic defense. Across six trials the strong Reborn intercepted the player's blade 36 times. Four interceptions coincided with an active upper-left player parry, all during BOTH_R3_B__S1, the recovery from an overhead swing. Outcast PM_SaberInReturn includes only LS_R_TL2BR. Those four recoveries therefore do not qualify as strong attacks, despite the logged style power of three. No player fall occurred and this qualification remains open. Tracking the fast opponent instead gave 17 interceptions and two upper-parry overlaps, both with the strong opponent in ready state. The fixture requires a real interception and a two-channel player fall to pass.

#### Thrown saber steering from the animated eyes

Outcast WP_RunSaber constructs its steering destination from renderInfo.eyePoint when commanded distance is at least 100 units, and from handRPoint below 100. Player and Jedi now share that choice. The visible staged Pit fixture `saber_contact_runtime.py --throw-ranks` checks the launch reserve, blade damage on both flight legs and a catch at each rank. Launch commands were 256, 400 and 400 units. All three posed player eye points differed from the hull eye by 12.953 units. The first hand-origin samples were at commanded distances 75.863, 75.980 and 98.028, each with zero offset from the animated hand. The broader contact smoke also completed. In the visible ranged Luke–Desann encounter with `--hold-throw 2 --sustain-throw`, Desann launched from a 400-unit aim command with a 5.453-unit eye offset. At 11776 ms the 75-unit return command used the hand. These distances describe the commanded point, not the hilt's distance traveled.

#### Natural low-health Pit checkpoint

The opt-in `pit_saber_exchange.py --native-only --from-spawn --engage-tavion --style 1 --skill 1 --wounded-checkpoint` samples both fighters during normal input on the safe-left route. It saves once when the living player reaches 25 health or less, reloads after the original exchange and drives a second fight from the saved state. In the visible staged run the restored player had 14 health at (661.73, -967.44, -31.75) and Tavion had 362 health. The replay resumed player blade sweeps and reached five lock chance evaluations. None passed the entry draw. The two timelines are evaluated separately. This isolated save can reproduce a naturally wounded encounter; neither a low-health lock nor its finisher occurred.

Eight input schedules replayed that same checkpoint in the staged Pit runtime. All eight stayed on the upper floor and together reached 27 lock-chance evaluations. One draw passed at 29088 ms, with player health 14 and Tavion health 333. Their separation was 84.93 units, outside the 80-unit lock limit. No lock or finisher started. A ninth exploratory forward input left the upper floor and was excluded from the fixture. These repeated timelines share a saved random state.

#### Jedi saber immersion in Pit

Outcast checks water, slime and lava at the blade muzzle in `WP_SaberDamageTrace`. Before the fix the staged Jedi kept its blade lit through lava and issued an attack request. With the native liquid query used at the held socket and throw origin, `duelist_spawn_runtime.py --submerged-saber` recorded lit, lit, off, lit through dry, shallow, submerged and drained conditions in all three liquids. All submerged decisions requested no attack (13 lava, 13 slime, 12 water). This fixture exercises a held blade; it does not force a throw attempt.

#### Wounded player lock on the safe-left Pit route

Run the wounded checkpoint replay with `--style 2 --replay-wound --require-wounded-lock`. Each load reapplies the requested style. The saved fast cut can finish first. The fixture checks the played torso clips and pairs lock entry with release and both health values. In the medium-style trial with a three-tick delay and 30-tick attack pulses, the player swung right to left into Tavion's upper-right parry. Their sabers locked at 33376 ms, 48 units apart. Tavion won at 37632 ms with strength four; the player had 14 health and Tavion had 333. Her counterclockwise victory release excludes a finisher in Outcast PM_SaberLockBreak. Across eight strong-style trials, two draws passed but entry failed on cut pose and facing respectively. The 84.93-unit fast-style rejection also agrees with WP_SabersCheckLock: both engines test the squared three-dimensional distance between actor origins against 64 through 6400 inclusive. Ordinary low-health lock entry and release are observed. An eligible finisher remains open.

The optional `--wound-directions` replay changes one attack pulse at the known clash and checks the played medium-style cuts. The stationary control reproduced the 4256 ms Tavion victory. Left, right, forward and forward-left inputs reached no lock. Forward-right produced BOTH_A2_TL_BR; the subsequent lock began at 34336 ms with Tavion counterclockwise and the player clockwise. The player won at 36640 ms with 14 HP against Tavion at 333 HP, above her 50 HP boss-finisher threshold. All six timelines stayed on the upper floor at the sampled positions.

Source audit: Outcast G_ChooseLookEnemy rates nearby actors and PM_SaberAttackForMovement consults PM_AttackForEnemyPos for a neutral attack from ready when g_saberAutoAim is enabled. When disabled, retail draws one of seven basic cuts. The current JKX player ready path selects from movement and view pitch without that target or cvar. Neutral cut selection therefore remains a parity gap independently of lock-entry distance or finisher chance.

#### Player neutral attacks and saber auto-aim

A player attacking from ready without a movement direction now selects a visible nearby opponent using distance, facing and combat interest, and uses the posed eye direction for the cut. Frontal side and elevation thresholds are shared with Jedi AI. With g_saberAutoAim disabled the player draws from the seven retail basic cuts. This lookup runs at attack selection; Outcast also maintains a player look target between selections and can retain it when no better enemy is found. Persistent look ownership and running auto-aim against non-saber opponents remain separate gaps.

In the staged medium-style Pit wounded replay with --check-neutral-aim, both cases started a cut at 27104 ms. Enabled selected Tavion and played BOTH_A2_T__B_; disabled drew the top-left to bottom-right cut and played BOTH_A2_TL_BR. Both stayed on the upper floor. After the selection fix none of the eight prior --require-wounded-lock schedules reached a lock. The previous 14-HP lock timing is historical evidence; that gate remains open on this build.

A fresh medium-style exchange from the authored Pit spawn completed 60 input intervals on the safe-left route. Both fighters dealt damage. The player landed an upward diagonal for 24 and an overhead for 26. No lock started.

#### Forward player cuts against ranged opponents

Outcast PM_SaberAttackForMovement calls PM_AttackForEnemyPos(false) when the player attacks straight forward toward an opponent without a saber and g_saberAutoAim is on. The frontal choice draws one of two diagonals before applying the lateral and elevation thresholds. The staged Pit --check-neutral-aim fixture replaces Tavion with a stationary E-11 stormtrooper in two controlled trials and retains Tavion for the saber control. Against the centered trooper, forward attack played BOTH_A2_TL_BR and BOTH_A2_TR_BL with auto-aim enabled and BOTH_A2_T__B_ with it disabled. Against Tavion the forward attack played BOTH_A2_T__B_ and the non-saber selection path did not run. The trooper has extra health for repeated attacks and starts beyond reach of the cut already playing in the save. The neutral controls passed in the same run. Player target persistence between attacks remains open.

#### Player saber target retention

Outcast's g_active.cpp keeps the player look target between decisions. In the staged Pit fixture the player acquired the first trooper at 26,944 ms. A closer trooper became the target at 27,952 ms, the first decision tick after the one-second interval. Loading a save made during the interval reproduced that timestamp. The player retained the second trooper when a solid obstacle blocked sight at close range and acquired a replacement after the trooper was removed. This covers living opponents used for saber aiming. Corpse, turret and scripted gaze selection remain outside this check.

#### Wounded fast-style lock after target retention

At b7a8ccea6 the staged Pit replay from the naturally wounded safe-left checkpoint completed a paired lock on fast style. Run pit_saber_exchange.py with --native-only --from-spawn --engage-tavion --skill 1 --style 1 --replay-wound --require-wounded-lock and the installed Q4 path. The three-tick delay, 30-tick attack trial locked at 32928 ms and released at 37744 ms. Tavion won with strength three and 244 health. The player had 14 health. The counterclockwise winning release excludes the retail finisher. Across eight schedules seven of 39 candidate exchanges passed the initial lock decision. Ground (two), pain (two) and separation beyond 80 units (two) accounted for the six subsequent rejections. The schedules share a saved random state.

The strong-style authored-start tap run on the same build had nine lock checks. Eight had trace power three against lower power: four unequal attacking pairs and four attack/guard pairs. Neither branch can start a lock at those powers in WP_SaberDamageTrace. The remaining exchange had Tavion at power two against the player's ready move. Its trace establishes rejection before alignment but does not identify a particular random draw. Nine player damage passes and three Tavion damage passes occurred.

The fast-style --wound-directions check changes the input pulse beginning at 32720 ms. All five directions produced their expected torso cut. Left, right, forward and forward-right never entered a lock. Forward-left and the stationary control both entered at 32928 ms. Only the stationary control completed with a winner. In the forward-left replay Tavion began BOTH_FORCEPUSH at 37968 ms, and the player reported SABER_LOCK_INTERRUPTED at 37984 ms with both actors alive and the peer link cleared. This interruption is observable in JKX; whether its ordering matches Outcast remains open. No finisher occurred.

The forward-left fast-style replay now verifies the player reaction to an ordinary Tavion lock escape. AI_Jedi permits a rank-three Push in the last five seconds. ForceThrow clears the caster's lock, denies a locked player the ordinary counter, and calls WP_ForceKnockdown after launch. JKX had applied the launch velocity alone. In the staged replay Tavion pushed at 37968 ms with 4960 ms remaining. The standing player facing her played BOTH_KNOCKDOWN2 on torso and legs, followed by BOTH_GETUP2 on both channels, then resumed a fast-style attack. The stationary control retained its original lock victory. This verifies a Force-induced fall; a fall caused by a broken saber parry and a spontaneous eligible lock finisher are separate outcomes.

#### Broken-parry falls against Desann

Outcast AI_Jedi.cpp Jedi_AdjustSaberAnimLevel selects style five for Tavion and four for Desann. NPC_reactions.cpp temporarily selects fast style on a flinch. WP_SaberDamageTrace allows a parry knockdown from styles three and four, and WP_BrokenParryKnockDown checks the defender's existing saber move. Tavion in her normal stance cannot supply this acceptance case. The native saber sweep fixture passes its style, random draw and guard eligibility checks.

The staged Pit --from-spawn --engage-tavion --native-only --replay-wound --desann-guard run loads the isolated naturally wounded player checkpoint and substitutes an ordinary spawned Desann on the upper floor. Three input schedules produced style-four attacks and five Desann damage passes in total. On his three traced lock checks, the player was in ready, returning from a swing or starting a swing. None was an upper parry. The player did play broken-guard clips after blade contact, but no parry knockdown occurred. The fixture reports each outcome without forcing either actor's pose or the random result.

#### Saber-only brush inventory

The visible staged maglock gallery passed after the player Force-fall change: a player swing damaged and removed each of the eight locks, and forward input crossed all eight extracted doorframes. Across 45 distinct BSP paths in the installed Outcast base PK3s, no func_door had positive authored health. The retail saber-only damage flag instead belongs to func_breakable (g_breakable.cpp, SP_func_breakable; g_combat.cpp, G_Damage). An entity-lump inventory found 28 such brushes: four on doom_shields, two on ns_hideout, seven on yavin_final and fifteen on yavin_trial. Only the Doom Shields four specify health (5); Outcast defaults the other 24 to 10. The Hideout brushes combine bit 16 with 2048, and one Yavin Trial brush combines it with CRUSHER. They must be assessed separately from shooting or unlocking a door leaf.

The normal converter breakable flag mask in Q3Convert.cpp accepts THIN and HEAVY_WEAP and omits SABERONLY. Q3Map.cpp emits a native heavy damage filter but no saber-only filter. Door traversal therefore passes without qualifying these damageable brush receivers. Doom Shields entities 1091, 1101, 1105 and 1109 provide low-health source cases with independent destruction targets.

The native converter now accepts SABERONLY on supported breakables, emits the SDK damage_filter, and gives saber brush damage the matching filter key. SABERONLY takes precedence over HEAVY_WEAP as in SP_func_breakable. In the staged visible saber_only_brush.py fixture, a converted 10-health solid brush remained visible and solid at 10 health after a Bryar damage request. Twelve points of saber brush damage reduced it to -2, hid it and cleared its contents. The fixture validates the exported destruction target name. These diagnostic damage calls exercise filtering independently of blade geometry. The twenty-eight retail placements and their downstream mission events have not been qualified; combinations with additional unsupported flags remain deferred.

The visible saber-only fixture now uses the Pit player rig and matching rendered and collision faces. A held player attack contacted the lit target at (105.2, -87.8, 35.1), dealt 25 damage, took health from 10 to -15, cleared collision, and invoked its synthetic destruction script exactly once. The previous synthetic player lacked the saber attachment joint.

The same visible fixture reloads the intact brush and throws the player saber from 80 units in front of its near face. WP_SaberImpact in Outcast doubles the remaining health of a breakable at this health. The staged hilt dealt 20 to the 10-health brush, invoked its target once and left the brush hidden with zero contents. The held cut independently dealt 25 before the reload.

The staged safe-left wounded replay now includes both backward diagonals among its seven directed cuts and stationary control. In fast style the lower-right transition ended at 33182 ms and the upward cut began at 33184 ms. On lower-left, Tavion killed the player at 32992 ms, 24 ms before the transition deadline. The stationary control reproduced Tavion's counterclockwise victory; the forward-left lock ended in Force Push. The previous medium-style input pulse landed after the player's death on the current build. Moving that input earlier produced both upward cuts in medium style. None of the eight medium timelines entered a lock. These replays share a checkpoint and do not estimate finisher frequency.

The staged fast-style wounded directional test now saves during the stationary trial's natural paired lock and repeats the remaining player input. Across the save boundary all 245 lock ticks, 35 AI input decisions, 19 strength draws, both release records, the loss cue, seven subsequent damage events, and 840 torso/leg pose records (excluding blade endpoints) matched. Tavion won at 37744 ms in both timelines. Blade placement remains open: at 33840 ms the restored player tip was at Z -29.03 versus 57.70 live, despite both being on frame 18. The following tick matched. At 38048 ms both actors also differed in endpoint coordinates. The fixture prints the mismatching samples separately from the lock and damage assertions.

Fixed the first-tick lock displacement at 33840 ms. The native animator saves useFrameBlend but omits frameBlend; the duelist controller already saves the contest frame. On restore the controller reapplies that frame to the two animation channels if the actor still plays the saved lock pose. The natural Pit replay requires identical blade endpoints at the trace's printed precision for both actors on every sample before release. The first rebuild also showed two post-release endpoint differences at 38048 ms. In the final staged run all 840 complete pose records matched, including those two. Reproducibility of that later difference remains open.

The --wound-timing fast-style Pit check replays eight delays (0 through 112 ms) from one checkpoint before blade contact. At 32928 ms the control player's BOTH_A1_TR_BL met Tavion's BOTH_A5__L__R. Outcast WP_SabersCheckLock checks the horizontal cut before that downward diagonal, and LOCK_L assigns Tavion the counterclockwise pose. Seven schedules locked at the same tick. Six ended in Tavion victories with the player at 14 health; PM_SaberLockBreak excludes their winning release before the finisher draw. The 32 ms delay instead ended in a Force Push at 37968 ms. At 112 ms the contact was an attack against guard and failed lock eligibility. These timelines share a checkpoint; a finisher needs a different exchange.

Source audit of lock selection: saber_move_data.py now reads the 14 live branches of WP_SabersCheckLock and all seven WP_SabersCheckLock2 setup cases. It compares cut priority, tie order, the five style clips for each cut, each participant's lock clip, and the starting frame fraction with the JKX controller and lock table. All matched. This covers the source rules for picking a pose after eligibility; it does not establish how often a particular pose occurs in a fight.

Airborne player recovery on the upper Pit floor now has paired input controls in duelist_spawn_runtime.py --player-lock-disarm. After the controlled Reborn finisher at 7024 ms, a solid barrier blocked attack-driven pull of the falling hilt. Removing it and pressing attack caught the hilt at 7744 ms with one catch sound. From the same airborne save, clearing the barrier with attack released left the hilt to land at 8576 ms. The original save/load check reproduced 84 airborne positions and orientations. This matches the attack and hull-clearance branches of WP_SaberThrow before landing. The controlled setup can miss lock entry if the actors turn during warmup; that is reported as a fixture failure.

The two Nar Shaddaa Hideout panels (entities 51 and 2348, inline models *12 and *310) have spawnflags 2064 and omit health. The converter now accepts NO_EXPLOSION alongside SABER_ONLY. In Outcast this bit suppresses the model explosion, while the saber damage restriction and chunk emission are independent. A staged lit brush fixture with these flags and no health key started with 10 health, kept 10 after Bryar damage, and lost collision after a 25-point held cut. After reload a thrown saber dealt 20 and fired the destruction target once. This checks converted behavior on the fixture. The two original ten-brush models and Yavin Trial's scripted crusher cage still need campaign qualification.

#### Pit lock eligibility and fixed-frame playback

In the recorded medium fast-style authored-start fight, Tavion won a front lock (BF2) at 22640 ms. The player entered it at 32 health and next took damage at 23392 ms. That victory missed the player finisher threshold by seven health. In the wounded replay Tavion won a counterclockwise lock at 37744 ms with the player at 14 health. The counterclockwise release excludes a finisher before the offense roll. Neither case tests a failed random draw on an eligible victim. A fresh hard fast-style run from the safe left approach completed 60 input intervals and produced nine damaging basic cuts by the player, with zero lock entries.

A separate playback discrepancy is source-confirmed. Outcast PM_SetAnimFrame requests BONE_ANIM_BLEND for 150 ms when lock pressure changes the frozen frame. G2_Set_Bone_Anim_Index retains the previous frame as the blend source. JKX ShowFrame passes the same frame twice at full weight to idAnimator::SetFrame, which calls PushAnims with zero blend time. Contest progress and victory tests use discrete frames in both implementations. Matching visible movement between those frames, including across a mid-blend reload, remains open.

Lock pressure now blends the torso and legs between the old and new contest frames over 150 ms. Save layout 0x4a4b5813 stores the source frame and start time for each participant. In staged Pit, duelist_spawn_runtime.py --player-lock-pressure saved partway through the first two-frame advance. Each actor's next ten blade base/tip samples matched its uninterrupted run at the logged precision. Kyle's blade tip moved through seven distinct positions and then settled. Holding attack across entry left the contest at frame 22 for 23 ticks. Eleven separate presses won. In a separate ordinary medium fast-style run from the safe-left authored start, the wounded checkpoint reloaded at 20 player health and 314 Tavion health. Neither that run nor its replay entered a lock.

Loose-hilt tumble speeds and bounce sound variants now draw from the Outcast integer sampler in the shared hilt simulation. In the staged Pit disarm check the Reborn won at 7824 ms against a 20-health player. Two runs from the airborne save reproduced 84 hilt positions and orientations through landing at 9376 ms. With the barrier cleared, attack recovered the airborne hilt at 8544 ms or the already resting hilt at 10864 ms. With the barrier kept in place the automatic catch occurred at 24384 ms, 15008 ms after landing. The fixture places the opponent back at the measured start separation after ignition warmup and lets it settle before forcing the lock.

#### Disarm during a normal Pit duel

From the safe-left wounded checkpoint (Kyle 20 health, Tavion 314), medium-style attack pulses produced a clockwise lock at 40352 ms. Tavion won at 43152 ms with strength 3 and disarmed Kyle. Before the correction, switching off the loose blade canceled the broken-parry release. Kyle caught it 16 ms after the loss and started another attack after 32 ms. Outcast's PM_SaberLockLoseAnim holds the losing weapon through the torso timer, and WP_SaberCatch rejects a catch during broken parry.

With the corrected staged module, the same exchange left the release in control until 44352 ms. Kyle caught the saber at 44432 ms, started the next cut at 44448 ms, and hit Tavion for 5 at 47200 ms. Tavion hit back at 47472 ms. The player stayed on the upper floor. The --wounded-disarm option of pit_saber_exchange.py checks the ordering from this naturally acquired checkpoint, including the catch sound. This qualifies player disarm in ordinary combat. The shared Jedi-side change still needs a corresponding NPC-loser trace.

#### NPC loss of a clockwise lock

The staged Pit fixture now accepts an authored basic cut for lock entry. The default overhead cut exercises a different loser animation. For the diagonal case run saber_lock_restore.py with --q4 pointing at the retail Q4 install and --lock-only reborn --expect-finisher disarm --clockwise-disarm. The diagnostic requests the lock once. Both Jedi then supply their own contest input.

Luke disarmed the 40-health Reborn at 2352 ms. The first catch check had zero distance and a clear wrist trace, but broken parry denied pickup. The release deadline was 3552 ms. In both the uninterrupted duel and the mid-lock reload, Luke killed the Reborn at 3472 ms, still inside recovery. A third playback removed Luke immediately after the confirmed disarm so the loser could survive. The hilt settled at 4496 ms and the Reborn recovered it at 9504 ms, the first 16 ms simulation tick more than five seconds after landing. This verifies the NPC catch restriction and recovery under controlled entry. The control removes the opponent, so it does not measure a contested pickup.

A fourth playback keeps Luke fighting. The fixture raises the Reborn from 40 to 500 health only after the disarm, letting the loser survive the same incoming attacks. Luke landed six hits before pickup. At 3952 ms, 400 ms after recoil ended, the wrist was 15.06 units from the hilt with full clearance. The Reborn caught it and subsequently hit Luke for five damage at 9792 ms. This verifies contested recovery and renewed weapon use in staged Pit under controlled health. At authored health the same combat sequence killed the Reborn before pickup.

#### Returning saber against a solid wall

In the ranged Pit fixture, --return-wall --exhaust-return now holds one wall across Desann's return path. The fixture leaves the game-owned bounce count alone. The first 299 visible impacts logged every remaining count from 299 through 1. Contact 300 exhausted the return at 12288 ms. The loose hilt landed at 13168, Desann pulled it at 13184 and caught it at 13488 ms. This verifies the full visible-impact budget and transition back to combat. The extra 25-count penalty for an impact outside the owner's PVS still needs a separate two-area case.

Galak's thrown-saber exception depends on live shield state. Outcast WP_SaberImpact includes Tavion for a hilt collision, while WP_SaberDamageForTrace's blade test includes Luke, Desann and the shielded mech. AI_GalakMech initializes, clears and restores PW_GALAK_SHIELD. The converted cinematic officer Galak lacks that mech behavior. Shield-up versus shield-down impacts remain open pending a playable mech with its shield lifecycle.

The two-area player fixture saber_return_portal.py compiles a lit room pair with one native visibility portal. Both runs throw from the same wrist origin and insert the same solid panel beyond the portal. With the portal open, the first impact at 3840 ms reduced the budget to 299. There were 213 visible impacts during observation. With the portal closed, the first impact at the same tick reduced the budget to 274, then 248 on the next impact. Outcast WP_SaberImpact checks exhaustion after the one-point debit and before the additional 25-point penalty. The twelfth closed-portal impact left -12; the thirteenth exhausted the return at 4224 ms. The hilt landed at 5136 ms. The staged player throw and the full visible NPC budget now cover both visibility branches.

#### Player saber launch and optics

Outcast WP_SaberLaunch rejects every active cg.zoomMode, including light amplification (3) and electrobinoculars (1). The two retail optic commands also refuse activation while a lit blade is in flight. JKX previously checked only the SDK weapon zoom flag. In the staged Pit fixture a rank-one throw with the goggles selected consumed the player's 20 Force and left the hand. After the correction, selecting either optic and pressing alternate fire preserves all 20 Force and leaves the blade held. With the optics off, the same input launches the lit blade, spends 20, and both optic commands are rejected in flight. The goggles activate again after catch. Reproduce with saber_contact_runtime.py --throw-optics and the retail Q4 path. The controlled Pit Reborn lock replay (duelist_spawn_runtime.py --player-lock-disarm --lock-rng-offset 8) reached the same disarm finisher at 8336 ms with 20 player health in both runs. Clear vision released the hilt. With light amplification active the player kept the lit saber and all 100 Force. The released hilt replayed 84 airborne pose samples through landing at 9888 ms.
Outcast also gates third-person special attacks on cg.zoomMode in bg_panimate.cpp. The Pit optics fixture now feeds the same fast-style forward crouch attack with each optic and with clear vision. Clear vision bound BOTH_LUNGE2_B__T_ at 3120 ms. Neither optic started the lunge. The separate --rear-optics fixture starts a medium or strong backward attack after tracking a stormtrooper, turning away and placing the target 64 units off-axis and 140 units behind the player. Both styles bound BOTH_ATTACK_BACK on both channels with clear vision. Goggles substituted a normal overhead attack start and binoculars produced no attack start. This verifies move selection, not damage at that distance. PM_SaberAttackForMovement checks the tracked enemy first; only its fallback performs a straight rear trace. The Pit fixture also clears the tracked target, holds auto-acquisition and puts a grounded actor 96 units directly behind the player. A strong-style backward attack acquired the enemy trooper and started BOTH_A2_STABBACK1. A solid barrier prevented acquisition and produced a normal cut. Before the team check was corrected, an identically placed neutral trooper also triggered the backstab. Afterward it received the same ordinary cut selection as the blocked case and remained untracked. This tests PM_CheckEnemyInBack at 96 units. The --rear-range staged Pit fixture checks the tracked opponent before and after each backward input and the animation actually bound. With opponents 160 units ahead and 96 behind, fast style switched to the rear guard and stabbed; medium kept the front guard and cut overhead. With guards 240 ahead and 152 behind, medium switched and spun, strong switched and stabbed, and fast kept its original target. A fast-style control at 100 ahead/96 behind and medium at 240 ahead/200 behind both kept the forward target. These are starting center distances; traces contact the collision hull. Exact endpoint equality was not measured.

#### Player look target after a saber opponent dies

Outcast's G_ValidateLookEnemy and G_ChooseLookEnemy allow a recently killed enemy in front to attract attention while the player is idle. An ordinary corpse has one tenth of its living rating. Pressing attack or alternate fire excludes corpses from new selection. Existing target retention still uses the retail debounce. JKX now records the first death time on the NPC and uses horizontal facing for corpse validation. In the staged Pit fixture (saber_contact_runtime.py --look-corpse), clearing the target reacquired the same dead stormtrooper while idle, left the target empty while attacking, and reacquired it after release. The target expired after the three-second interest window and debounce. Reloading the fresh corpse and adding a farther living stormtrooper selected the living one. The exceptional weighting for an actor still carrying a message is source-matched only. Retail key retention versus the JKX key drop remains separate.

#### Direct saber contact with a player ally

The Outcast SP blade sweep accumulates player contact against allied bodies. G_Damage permits a direct hit against a TEAM_PLAYER NPC and protects the player from accidental allied hits. The JKX sweep previously discarded allied bodies before the victim damage path. In Pit on the staged runtime, --allied-contact produced no damaging cut against allied Luke before the correction. The same medium-style attack input then dealt 5, 38 and 5 health at 2400, 3232 and 3296 ms. This fixture uses a high-health Luke and measures direct held-blade hits. It does not qualify friendly-fire escalation against every companion. The separate --sweep-only probe retained two victims totaling 142 before applying caps, zero victims on the near miss and the original guard and world-clipping fractions.

#### Reload after a saber-lock partner disappears

The staged Pit fixture `saber_lock_restore.py --partner-removal` restores a paired checkpoint, removes either actor, then saves and reloads the survivor. Luke and Tavion each released the missing partner at 1808 ms without a victory or another paired tick. The fixture spawns a new opponent with the removed actor's name and assigns both enemies explicitly. Luke then started BOTH_A1__R__L at 2432 ms and Tavion started BOTH_A5_BL_TR at 2256 ms in the reverse case. This qualifies attack recovery after a second save boundary. Without explicit enemy assignment Luke followed the spectator and made no cut during the observation window.

#### Disarmed player recalling an airborne hilt

Outcast's WP_SaberThrow checks BUTTON_ATTACK for a deliberate pull of a dropped saber. In staged Pit, after a Reborn disarmed the player at 10576 ms, the fixture reloaded the airborne hilt and removed the obstruction. Primary attack caught it at 11280 ms. Holding alternate fire alone reproduced all 84 passive airborne positions and orientations, including the landing time and position at 12128 ms. Primary attack after landing retrieved it at 13600 ms. The barrier blocked an earlier primary pull. Reproduce with duelist_spawn_runtime.py --player-lock-disarm --lock-rng-offset 8.

#### Blade endpoints through paired release

The staged Pit Luke–Tavion lock replay matched 530 logged torso, leg, blade-base and blade-tip samples through both release animations at the printed coordinate precision. Luke won at 5264 ms and the later release animation ended at 6014 ms. Reproduce with saber_lock_restore.py --lock-only tavion.

The earlier post-release player discrepancy remains open. In the current stationary wounded replay the player went from 20 health to -30 before the scheduled checkpoint, with zero paired ticks. The save command failed and the engine attempted to read a previous fixture save. The harness now clears its own intermediate lock save before launch and reports the missing live contest. A fresh safe-left fast-style encounter also failed to produce the required low-health checkpoint.

#### Player lock save through a natural Tavion disarm

In the staged medium-style wounded replay, the fourth attack-input trial produced a clockwise lock through ordinary blade contact at 40352 ms. From the mid-lock checkpoint the live and restored timelines matched for 140 paired ticks, 20 lock inputs, 11 strength draws, 886 player and Tavion pose records including blade endpoints, 45 airborne hilt samples, and three subsequent damage events. Tavion disarmed the player at 43152 ms with 20 health remaining. The losing animation ended at 44352 ms, the catch sounded at 44432 ms, and the player started a new attack at 44448 ms and dealt 5 damage at 47200 ms. Reproduce with pit_saber_exchange.py --native-only --from-spawn --engage-tavion --replay-wound --style 2 --wounded-disarm and the isolated wounded checkpoint. The original fast-style observation used a different checkpoint (14 health, versus 20 in the current save). This medium-style result establishes endpoint parity through this disarm and recovery only.

#### Player Force recovery during saber flight

Outcast WP_ForcePowersUpdate treats the owned saber's linear flight as active Force use. Gravity and stationary trajectories allow regeneration. JKX now checks the equipped saber's outbound/return phase and a detached hilt's active pull, and leaves the existing recovery deadline intact on launch, disarm and rank-three drain. The Pit rank fixture makes recovery due during a rank-two throw starting with 20 Force. Previously it regenerated to 2 before catch. With the new check all five in-flight readings remained zero and the first post-catch reading was 1. All three ranks completed their launch, steering, return and catch checks. In the separate holstered-hilt replay, the loose saber stayed out while energy rose from 0 to 3 over 40 ticks with the Bryar equipped. These checks cover eligibility. The shared player regeneration cadence remains 250 ms, compared with Outcast's strict elapsed-100-ms threshold.

#### Force recovery cadence after catching the saber

WP_ForcePowersUpdate advances the recovery deadline by 100 ms from each eligible update and uses a strict greater-than comparison. WP_ForcePowerRegenerate caps the reserve, while the deadline continues advancing at full energy. With that timing in JKX, the staged Pit rank-two test recorded five zero-energy samples during controlled flight and twelve consecutive one-point recovery steps after catch, 112 ms apart at the fixture's 16 ms simulation step. With the Bryar equipped and the saber loose, energy rose from zero to six over 40 ticks. Starting at 99 then reached 100 and stayed capped while the deadline advanced another 112 ms. This resolves the cadence discrepancy above. Other Force powers have their own eligibility and activation delays.

#### Scripted player weapon lock in Pit

Outcast ICARUS applies SET_LOCK_PLAYER_WEAPONS to the player even when another entity runs the instruction. The converter emits that scope for both boolean values. In the staged throw-rank fixture, an attempted Bryar selection and saber throw left the saber equipped with 20 Force. Releasing the script lock allowed Bryar selection. All three throw ranks passed. Replaying the same Reborn lock finisher at 8192 ms with the script flag set and goggles off prevented the disarm and preserved 100 Force. The unlocked replay disarmed the player and matched 84 airborne hilt samples across reload. These checks cover saber launch, disarm and direct selection. Other Force powers under the script flag remain unaudited.

The staged Pit throw-rank fixture also exercised next weapon (impulse 14) and previous weapon (15). Both retained the held saber under the script lock. After release, both inputs changed the equipped weapon in sequence from Bryar to E-11 and back to Bryar.

Outcast PM_CheckJump tests FL_LOCK_PLAYER_WEAPONS before converting a forward saber windup to the strong leap or medium flip. JKX applies the flag after the crouched fast lunge decision. On the safe-left Pit route, the strong-style control launched at 11840 ms with both takeoff sounds. With the lock set, the same input sequence started a strong windup and produced no leap. The fixture now schedules these inputs in frames under fixed tic. Wall-clock waits had missed the windup in the unlocked control. The medium flip shares the check but has not been observed under the lock.

#### Medium flip against the tracked opponent

In PM_CheckJump, medium style permits jumping during a committed cut with neutral forward input. The tracked living opponent must be within 100 units, have a horizontal facing dot above 0.3, stand high enough above its Outcast origin, and be outside the grounded knockdown or early get-up pose. PM_SaberFlipOverAttackMove applies its launch without an overhead clearance trace. JKX used a straight-ahead body trace and required forward input. The player now tests the tracked opponent using the retail distance, facing and pose checks.

The staged Pit fixture reloaded one upper-floor checkpoint for four cases. A stormtrooper 48 units forward and 48 to the side was the tracked opponent throughout the windup and the player entered a full-body flip slash on jump input with no forward movement. The identical offset with weapons locked produced no flip. Neither the distant (80, 80) nor the outside-cone (70 sideways, 8 forward) case produced a flip. All four produced a medium windup. Prone and recovering targets are matched in source only. Reproduce with tools/tests/saber_contact_runtime.py --medium-flip.

The upper-floor Pit flip fixture now plays the target's authored knockdown and get-up clips. It samples both animation channels around a single 16 ms jump input and verifies the same tracked stormtrooper and medium windup in each trial. BOTH_KNOCKDOWN1 at 240 ms and BOTH_GETUP1 at 496 ms each withheld the flip. At 512 ms in the same BOTH_GETUP1 clip the player entered BOTH_JUMPFLIPSLASHDOWN1. These controlled poses exercise the two adjacent simulation ticks around Outcast’s 500 ms get-up cutoff. The four standing, weapon-lock, distance and facing controls passed alongside them.

#### Player saber aerial attack physics

Outcast sets PMF_SLOW_MO_FALL on both the strong forward leap and the medium flip. PM_AirMove zeros the desired air velocity, and PmoveSingle halves local gravity until landing. JKX applied these rules to Jedi NPCs but used ordinary player gravity for the same moves. The player now enters slow fall at takeoff. The fast crouched lunge retains ordinary physics.

On the upper Pit floor, the off-axis flip previously peaked at Z 0.19. With the same launch, the corrected flip peaked at Z 28.10 and landed back at Z -31.75. The fixture measured 533.0 units/s² during the flip and 1066.0 during the ordinary jump from the weapon-locked control. During the flip the sampled horizontal velocity stayed at 150 units/s forward under lateral input. The ordinary jump responded to that input. The slow-fall flag cleared on landing. All seven medium-flip selection cases passed. In a separate safe-left authored-start Pit run, the strong leap started at 11840 ms with both takeoff sounds; that run did not independently measure its gravity.

#### Strong leap and Pit gravity

PM_SaberJumpAttackMove sets horizontal speed to 200 and vertical speed to 180. In the staged safe-left Pit fight the physics samples matched both on the animation bind tick. Vertical acceleration over the next seven ticks was half the local world gravity and the slow-fall flag cleared on landing. The default staged run peaked at Z 2.69 and landed at Z -31.75.

There is still a map-level difference. Retail assets0.pk3 maps/pit.bsp gives worldspawn only a classname, so Outcast SP_worldspawn takes its gravity default of 800. The staged converted Pit runs at 1066. A controlled JKX run changing only the gravity setting after the approach measured 400 units/s² during the leap, reached Z 12.27 and landed at -31.75. The ordinary staged run measured 533.1 units/s². Reproduce with pit_saber_exchange.py --native-only --from-spawn --engage-tavion --style 3 --player-jump-attack, adding --retail-leap-gravity for the comparison. Neither run measured the original OpenJK2 trajectory. Before changing world gravity, audit the converted projectile gravity scales including the existing 800/1066 factor.

### Dropped saber and owner gravity

Outcast evaluates a disarmed saber's TR_GRAVITY trajectory with world gravity in bg_misc.cpp. JKX now uses map gravity for the shared dropped-hilt step. In staged Pit, the Reborn disarmed the player at 12880 ms. The hilt accelerated at 1069.3 units/s² with world gravity 1066. After reloading the airborne save with gravity 800, it accelerated at 800.8 units/s² while the player fell at 400 units/s² inside a local gravity area. The ordinary save replay matched all 84 airborne positions and orientations through landing at 14432 ms. Run duelist_spawn_runtime.py --player-lock-disarm --lock-rng-offset 8 with the installed Q4 asset path. This checks player disarm and recovery; NPC hilts use the same trajectory function.

### Maglock gallery strike selection

A visible run in the staged gallery struck, removed and crossed all eight retail maglocks using forward plus attack. The trace shows the strong overhead start (BOTH_S3_S1_T_) and cut (BOTH_A3_T__B_). All eight endpoints were beyond the outer doorframe at ±160 units. The standing control selected BOTH_A3__R__L and opened three of eight from the original poses. Passing the moving test establishes that these eight doors can be unlocked by player saber contact. It does not establish standing-swing aim parity. Use --stationary-cut to reproduce that control, including its failed bays.

### Stationary saber selection without an enemy

Outcast PM_SaberAttackForMovement uses an overhead cut when absolute view pitch exceeds 30 degrees and auto-aim has no enemy. Below that threshold PM_WeaponLightsaber falls back to the Ready row's LS_S_R2L successor. In the gallery, four grounded strong-style inputs with auto-aim enabled selected right-to-left at ±29 degrees and overhead at ±31. The trace records both channels for the start, cut and recovery. All eight original gallery approach pitches are within ±29.75 degrees, so the right-to-left choice in the stationary control agrees with retail. The retail blade trajectory against those five missed locks has not been measured.

### Style-specific held saber sounds

PM_SetSaberMove uses saberhup1–3 for fast and Tavion cuts, 4–6 for medium, 7–9 for strong and Desann, and 1–3 for special attacks. Strong starts have a separate 1–3 cue. The shared JKX move controller now plays that sound when the pose binds and the extending blade exceeds one unit. The first sample already ships as saber_swing.wav. The converter stages the eight additional retail samples with the existing Jedi blade audio bundle.

In the safe-left staged Pit exchange (--from-spawn --engage-tavion --style 3 --native-only), the player played all three strong windup variants across 11 starts and all three strong strike variants across nine cuts. Tavion played all three light variants across 22 cuts. All reported positive mixer durations. The player and Tavion both dealt damage. Medium and Desann choices are source-matched; their playback was not observed in this run. Unmapped NPC acrobatics outside the move controller and saber-throw sounds remain separate.

Pit sound qualification now compares each selected cue with the retail move/style group and its staged WAV duration. Use --check-swing-audio with a styled authored-start fight or --battle near --opponent desann. On the safe-left route the medium player played all three medium samples (4–6), and Tavion used the fast group. The first held-input medium run passed the audio check but recorded one interception and no posed body hit on Tavion. In the separate near-placement fight, Desann played heavy cue 7 on the overhead cut and light cue 2 on a lunge, then defeated Luke. With the new sound draws enabled, --lock-only desann reproduced every paired frame, input and release and all seven mid-lock voice decisions after loading. Luke won that controlled contest at 5376 ms with strength five.

An independent flight-audio gap remains. Outcast CG_StopWeaponSounds suppresses the held loop while the hilt is away. CG_General uses saberspin3, 2, or 1 for an active outbound hilt at throw ranks one, two, or three and attaches the owner's hum to the returning hilt. CG_SaberHumSoundForEnt distinguishes Kyle, Luke, Desann, enemies and other allies. The current player and Jedi throw paths start a swing sound on launch. Swing cue qualification does not cover these moving loops.

The independent medium tap-input run also passed swing audio but failed the player-contact gate. Across 18 powered passes only two considered Tavion, at 17312 and 17376 ms. Four rays tested her, one crossed her render bounds and none intersected a posed triangle. Tavion landed three damaging contacts. These traces do not distinguish a correctly missed cut from a blade-path discrepancy; medium player hit registration remains open.

Outcast's `WP_SaberDamageForTrace` gives the player, player-team allies, Tavion, Desann and Shadowtroopers two units of trace radius. Other enemies use a line. JKX now carries this distinction through world clipping, guard bounds and native posed-body traces. For a wide trace, Ghoul2 marks every polygon contact as an entry. `WP_SaberDamageEffects` uses the first and last records for depth and the remaining ray length for a lone entry. Native model tracing expands triangle edges in their plane. Ghoul2 uses ray-aligned cull planes, so exact grazing acceptance across the two mesh formats remains unverified.

In the staged Pit sweep fixture, the powered blade reached both posed victims and the near miss reached neither. A floor sweep ending one unit above the floor clipped, and a guard eight units ahead intercepted the extrapolated sweep at 6/32. In the medium safe-left tap-input exchange, 10 of 71 attacking rays tested against Tavion yielded body intervals. Eleven player contacts dealt damage, including five during named medium basic cuts. Tavion damaged the player four times. This run verifies both directions of contact. The earlier misses occurred with different poses and cannot be attributed individually to trace width.

#### Save during the NPC's disarmed flight

The clockwise Pit lock fixture now saves a second time after Luke disarms the Reborn, while the hilt is airborne and the loser is still in broken-parry recovery. On the wider-contact build the first sampled airborne pose was at 2976 ms, inside the release deadline of 3552 ms. The original and restored runs produced the same 58 ordered records for hilt pose, catch checks, pickup and damage. At the fixture's original 40 health the Reborn survived three hits, caught the hilt with three health at 3808 ms and died at 4176 ms. In the separate survival control it caught the hilt at the same tick and hit Luke at 14256 ms. These fights use controlled lock entry.

With `--grounded-follow`, the fixture tests the spectator placement separately after the losing Reborn dies. The original noclip player origin at (806, -1370, -63.5) was 71.75 units below the playable floor at that XY. Luke walked in place at the lip. With noclip off and both floor samples confirming support at Z 8.25, Luke approached within 79.1 horizontal units, inside his 96-unit follow distance. He retained the player as leader and had no enemy. The same combat checkpoint was used in both cases.

#### Held saber hum

Outcast's CG_SaberHumSoundForEnt selects sample 4 for Kyle, 5 for Luke, 2 for Desann, 3 for other enemies and 1 for other allies. CG_StopWeaponSounds omits the held loop during flight or when the blade is inactive. JKX selects the held cue for the player and Jedi on the weapon model's sound channel, including after a catch. All five staged WAVs have identical PCM frames to their retail PK3 samples. The staged Pit mixer reported 1562 ms for Kyle, 2632 ms for Luke, 3064 ms for Desann and 1836 ms for Tavion. On the player's panel throw the held channel stopped at 3408 ms and restarted after the catch at 5040 ms. These checks cover held playback. The rank-specific outbound spin and the returning hum at the moving hilt still need implementation.

The staged brush-throw fixture now marks its synthetic panels as brush models, matching the bmodel check in WP_SaberDamageForTrace. With the two-unit trace, the first blade pass accumulated 9.43 damage and applied the 25-point minimum on the solid panel. The separate hilt impact applied 20 on the following tick. The fixture also verifies one held-hum stop on launch and one restart after catch, with the duration taken from Kyle's staged WAV.

Outcast CG_General plays a positional spin loop on the outbound hilt and the owner's hum on its lit return. In staged Pit the three player ranks played saberspin3, saberspin2 and saberspin1 (624, 459 and 274 ms), each switching once to Kyle's 1,562 ms hum before catch. In the ranged Luke–Desann fixture Desann's rank-two spin started at 8,464 ms and changed to his 3,064 ms hum at 11,472 ms. These are mixer traces. The separate walkway Grip-counter reload run did not produce Luke's throw, so it did not establish loop continuity on restore.

The staged Pit player fixture `saber_contact_runtime.py --flight-audio-reload` saved a rank-one saber outbound and again on its lit return. OpenAL reported exactly one matching playing voice at each checkpoint after restore and after catch. Restoring the outbound save reproduced the switch to Kyle's hum at 3920 ms at (800.62, -954.56, 21.95). Restoring the returning save resumed the hum without another launch or return cue. All three catches resumed the held hum at 4432 ms. These checks establish voice identity and gameplay timing, not sample-exact playback phase or a Jedi save.

The ranged Pit fixture with Desann, --hold-throw 2 --sustain-throw --reload-flight-audio, saves his saber outbound and again during its return. Restoring the first save reproduced all 213 subsequent hilt poses. Restoring the second reproduced all 41 remaining poses. OpenAL reported one matching playing spin or return hum at the airborne checks. Each path caught at 12352 ms and started the held hum one tick later. The flight matched despite a difference in Desann's randomized enemy recheck deadline (13163 vs 13501 ms). In an earlier trial the outbound reload also permitted a second throw after the measured catch. Determinism of subsequent combat decisions remains open.

Rebinding the restored player saber called the ordinary view-weapon initialization. That cleared the decoded sound handle and replaced the saved spawn arguments (including heldSaberHum). The resulting first-tick hum restart used a game RNG draw for sample diversity. Rebinding now preserves the decoded view-model audio and state. The Desann fixture now schedules its checkpoints by simulation frames. Two staged runs kept the spectator hum playing through both loads without a start event. In uninterrupted and outbound-restored play Desann reconsidered Luke at 11344 ms, set the next check to 13901 ms, obeyed the script hold and caught at 12032 ms. All 194 remaining outbound-checkpoint poses and 22 return-checkpoint poses matched. This qualifies the observed decision in this fixture.

Disarmed Desann in Pit kept BOTH_PAIN3 on the torso through 7072 ms even though its clip ended at 3732 ms and the legs had resumed running. Outcast PM_TorsoAnimation uses the legs for the torso when the dropped saber is stationary and a protected animation does not own it. The staged blocked-hilt run now observed BOTH_RUNBACK1 and BOTH_WALKBACK1 on both channels after pain. The hilt stayed grounded until timed recovery. Pit also needed its aas48 regenerated: the previous file contained zero areas, and rebuilding with player flood produced 458. The fixture checks for populated navigation before measuring route movement and distinguishes a pending move command from animation displacement. The timed observation tests disarm and recovery; it does not qualify a full duel.

In the clear Pit hilt-recovery fixture, Desann's hilt settled at 1728 ms. His torso entered BOTH_SABERPULL on the pull tick at 1744 ms and he caught the hilt at 2256 ms. The test checks that the guiding animation starts once between pull and catch. Outcast selects this torso pose in PM_TorsoAnimation while the saber is moving independently of its owner.

Player hilt recovery on the upper Pit floor now releases the guiding torso when the hilt settles and takes it again during a pull. After the Reborn lock disarm at 9968 ms, save/load reproduced 88 airborne positions and orientations through landing at 11584 ms. Primary attack after landing started BOTH_SABERPULL once at 12736 ms and caught the hilt at 12992 ms. The blocked-pull, passive landing, and timed recovery checks also passed.

The staged player lock-pressure replay now repeats the same attack and release inputs beyond both recovery clips. Both timelines recorded 602 identical fighter samples (torso, legs and both blade endpoints), the same paired ticks, and the same player victory on press 11 at 5120 ms. The Luke–Tavion replay independently reproduced 530 samples through 6014 ms. The historical natural wounded-player save now fails its script checksum and restarts Pit at spawn. A fresh safe-left run went from 45 health to death in one strike, without passing through the required 1–25 HP range. The natural wounded encounter therefore remains unverified on this build. Its verifier now rejects a restarted map and checks post-release endpoints as strictly as mid-lock endpoints.

Outcast excludes active Force powers from energy regeneration. In the safe-left rank-two Speed duel, the player spent 50 Force and previously regenerated from 50 to 89 before Speed expired. Sampling once per simulation tick now measured a maximum of 50 over the active interval. The same run recorded 5000 game milliseconds of Speed, 34 powered damage passes, and normal playback and simulation timing after expiry.

A medium-style safe-left Pit run recorded a real wound at 9 HP against Tavion at 325 HP. Q4 applies the inherited minRestoreHealth value during player restore and previously raised the same saved player to 10 HP. The JKX save now keeps serialized health. The restore uses the loaded mod identity because the player can be restored before the worldspawn title. Four loads of the same checkpoint returned 9 and 325 HP. The stationary trial died at -29 before lock entry, so this checkpoint qualifies health restoration only.

At the 9-HP checkpoint the immediate medium cut intercepted Tavion at 55968 ms. Its lock chance passed. The pain deadline was 55924 ms, so the additional 1000 ms exclusion in WP_SabersCheckLock still had 956 ms left. Pit reproduced this rejection twice. With --wound-rest 84 the stationary player died at 56768 ms, before eligibility at 56924 ms. A 16-tick backstep followed by waiting survived longer, to 57280 ms. Its two earlier interceptions recorded player attack power zero and neither passed the lock chance. These observations qualify the rejection only.

### Player reactions to saber wounds

Outcast SP `PlayerPain` in `g_combat.cpp` can interrupt a saber move after damage reaches health. Both pain clips already resolve through the player's converted animation library. The player now requests the authored pose and holds the weapon until the torso finishes. The ordinary damage path still handles sound, health and death.

In the staged medium Pit exchange from the authored start via the left approach, 5 and 13 health damage started BOTH_PAIN2 at 10960 and 13152 ms. Both channels advanced together for each 900 ms clip. The first reached frame 18 at 11856 and gameplay idle resumed at 11888. Another 5-health hit started BOTH_PAIN3 at 30192. Kyle subsequently hitting Tavion was observed after the first two reactions. A second fight took 50 damage during BOTH_ATTACK_BACK at 20032 without interrupting the protected move. That fight produced no completed flinch and failed the optional positive-case check. The source comparison covers clip availability and flip, roll and special-jump classifications. Torso-only wounds while running, heavy-hit movement recovery and a save during the flinch need separate gameplay qualification.

The final staged build passed the safe-left medium Pit exchange with short attack presses and the player-pain gate. At 20000 ms a 5-health hit started BOTH_PAIN2. Its 900 ms hold ended at 20900 and Kyle started a new medium windup at 20912. The 13-health reaction at 22240 also played to its end and released to standing. The run recorded one paired lock entry and subsequent damaging cuts against Tavion.

Saving during a saber wound is verified in staged Pit. With medium style and tap attacks on the left approach, Tavion dealt 25 damage at 23328 ms. The isolated save restored Kyle at 75 health in BOTH_PAIN3 frame 9. All 32 subsequent in-reaction samples matched the original game timestamps, move, torso and leg frames, animation start and 24228 ms deadline. The original hit did not replay, and the restored torso yielded within 64 ms of the deadline. Reproduce with the authored-start exchange and --engage-tavion --native-only --style 2 --tap-attacks --reload-player-pain --check-player-pain.

Outcast's PlayerPain and G_CheckClampUcmd share a deadline for a heavy grounded wound. The physics timer changes acceleration, while the command clamp suppresses movement and buttons through the torso hold. In the staged Pit --from-spawn --native-only --wound-movement fixture, a 40-health cut from rest previously allowed 19.34 units of lateral travel under held input in 20 ticks. The corrected run measured zero, then 13.8 units by the final sample after release. Two 20-health hits eight ticks apart also held position, then allowed 24.0 units of travel. The single 30-health boundary control travelled 13.8 units under the same input during pain. When already running, the same 40-health cut played BOTH_PAIN3 on the torso, kept the running legs and travelled 56.2 units over the first 20 ticks. These four cases use controlled saber damage definitions and real movement input.

Outcast G_BounceMissile samples gravity at the integer millisecond of impact and sets the reflected trajectory's start to ten milliseconds before impact. The shared dropped-hilt path now carries that elapsed time into the next trace. In staged Pit ranged trial 2 Luke knocked Desann's hilt down at 1632 ms. Three unobstructed post-bounce render positions matched the retail trajectory calculation within 0.0071 units. The hilt settled at 2224 ms and Desann caught it at 2752. Both actors survived the short observation window. A separate mid-fall save reproduced 31 position/velocity samples, settlement at 1712, pull at 1728 and catch at 2240.

In the staged Pit holstered-hilt fixture, the player switched to the Bryar and the saber settled at 3408 ms. Both uninterrupted play and loading that checkpoint played one catch at 18416 ms, the first simulation tick past Outcast's 15-second recovery deadline. Both left the Bryar equipped and the blade inactive. This comparison checks equipment and timeout behavior independently of the hilt's trajectory.

Outcast's WP_SaberLaunch checks the player's Saber Throw power independently of Saber Offense. In staged Pit the player equipped the saber and set melee offense to zero. All three learned throw ranks launched at 20 Force, returned and caught successfully. The 19-Force controls rejected launch. The script weapon lock still blocked the throw. Run saber_contact_runtime.py --throw-ranks to reproduce.

The staged Pit Reborn lock replay tested the Force reserve that WP_SaberLose checks through WP_SaberLaunch. The same finisher at 11232 ms set the player's Saber Throw rank from 3 to 1 in both trials, matching Outcast's assignment before launch eligibility. At 19 Force the player retained the hilt and all 19 points. At 20 Force the hilt dropped and energy reached zero. These are controlled lock releases. Run duelist_spawn_runtime.py --player-lock-disarm --lock-rng-offset 8 to reproduce.

Outcast PM_Weapon dispatches an equipped saber to PM_WeaponLightsaber without an offense-rank threshold. JKX previously rejected basic attacks at rank zero. The staged upper-floor Pit input fixture with zero offense played the medium overhead cut BOTH_A2_T__B_ for 200 ms and registered powered hits on the stormtrooper. The native saber sweep test passed and all three subsequent throw ranks still launched, returned and caught.

In the strong-style safe-left wounded Pit replay, eight input schedules from the same 9-HP player checkpoint produced 20 lock-chance checks. Two passed the chance check. At 56576 ms the player's overhead windup met Tavion's flip slash, with neither torso in one of the seven basic strike clips accepted by WP_SabersCheckLock. At 62208 ms the player's overhead strike met Tavion's aerial flip stab. Tavion had 19 HP and lacked ground contact. Both exclusions match the retail entry rules. No lock began in these eight replays. The ordinary low-health finisher is still unverified. Reproduce with pit_saber_exchange.py --native-only --from-spawn --engage-tavion --replay-wound --style 3 --wound-rest 48.

Outcast PM_SaberLocked computes the partner's frame on a fresh attack press even when the wielder rolls zero strength. JKX now distinguishes that press from holding attack. The native unequal-length fixture uses 20- and 22-frame clips: no press leaves both at 12, while zero strength leaves the wielder at 12 and maps the partner to 14. In the staged Pit pressure fixture the player held frame 22 for 23 ticks, won on press eleven, and reloading reproduced all 602 pose samples through release. The unequal-length case was checked in the native fixture.

The staged Pit lock fixture with Reborn, a second enemy and RNG offset 1 reached the hand finisher at 3136 ms. Saving after the defeat and restoring during Luke's recovery preserved the second target and the 3670 ms weapon deadline. The first new saber animation started at 3680 ms in both runs. Offset 12 produced a nonlethal disarm in the same setup. These are controlled lock outcomes. The retail lock-strength and guard-break rules also read the actual offense rank. JKX now treats an absent offense key as rank zero in those rules, consistent with the player weapon path. The named Pit actors have explicit ranks, so this encounter does not exercise the missing-key case.

The Pit fixture now removes the offense entry from a test copy of the staged Reborn declaration. On medium difficulty his press at 2464 ms recorded base 0 and total strength 0 on both sides of a mid-lock reload. Luke won at 3024 ms in both runs. The actor-side style cap and quick-reaction checks also use the actual offense and defense levels, and the Tavion and Jedi commander exceptions read the NPC class. Those reaction exceptions were checked against Jedi_QuickReactions in AI_Jedi.cpp and were outside this lock encounter.

WP_SaberInitBladeData and Jedi_AdjustSaberAnimLevel both select Tavion and Desann styles by NPC class before consulting enemy rank. In two staged Pit fights against Luke, a civilian Reborn with its original definition and npc_class set to tavion started and played BOTH_A5__R__L at 1808 ms. With npc_class set to desann it started and played BOTH_A4_T__B_ at 1568 ms. Both opening styles and the actual torso poses matched. These fixtures check the opening and first observed basic cut.

Outcast restores each Force rank on level travel (g_client.cpp). JKX previously carried saber offense and defense but lost saber throw. In the staged Pit exit fixture an assigned rank one became the map default of two after player respawn. With saber_throw included in SavePersistantInfo, listSpawnArgs returned one before and after the native level exit, and a transient player marker disappeared as expected. From the upper Pit fixture floor, the player then launched a rank-one saber and caught it. An earlier throw from the authored spawn registered the correct rank but did not record a catch within 180 frames; that trajectory is unqualified.

A repeat of the post-travel rank-one throw from the authored Pit spawn recorded the ordinary return and catch. From the launch at 2224 ms to the catch at 3248 ms was 1024 ms of game time, with no wall bounce, deflection or timeout. The upper-floor throw also returned and was caught. A separate upper-floor run recorded Tavion deflecting the hilt at 6624 ms and the player catching it at 6640 ms. The fixture now checks the ordered recovery events for each throw separately, with fixed simulation ticks. The earlier 180-frame observation alone did not establish that the hilt was stuck.

In the staged medium-style, medium-difficulty Pit fight from spawn on the safe-left route, 240 tap-input intervals yielded 41 powered player attack passes. Of 69 rays tested against Tavion, 39 crossed her render bounds and 10 intersected posed triangles with recovered body intervals. Five passes damaged Tavion: BOTH_A2_TR_BL dealt 5 and 25, and BOTH_A2__L__R dealt 25, 6 and 60. Tavion also landed hits. This verifies live medium-style registration in this fight; it does not establish that the prior four rays that missed the posed mesh should have landed.

WP_SaberThrow increments the player mission statistic saberThrownCnt only after a successful attack throw. JKX updates that key on the player when StartThrow (now `LaunchSaber`) enters outbound flight. In the staged Pit travel fixture one launch before the exit produced count 1. The next level started with no count, the next two throws produced 2, and loading the checkpoint after the first restored 1. An attempted throw at 19 Force left the count at 1 and spent no energy. This covers the gameplay statistic; the mission summary display is separate.

The shared projectile redirect credits saberBlocksCnt to the player who deflected the missile. In staged Pit E-11 tests, automatic guard, held manual guard and the 64 ms release grace each recorded one block and retained 100 health. Idle and expired manual guards recorded zero and fell to 93. A separate bolt crossing the airborne blade at 1500 units/s kept its speed and recorded one block. Outcast G_MissileImpact also counts a physical missile hit on the blade before its difficulty and defense rolls, including impacts without reflection. JKX player guard currently returns a reflection or a miss, so those non-reflecting blade impacts remain open.

Held E-11 guard now uses the Outcast defense-rank reflection roll for the player and Jedi. A guarded shot can stop or reflect. In a staged Pit volley, eight consecutive rank-one contacts on the player gave four stops and four reflections, preserved 100 health, and advanced the mission block count from zero to eight. The automatic, held, and release-grace cases preserved 100 health, while idle and expired manual guard each left 93. The release-grace contact arrived 64 game milliseconds after the last held tick. The native combat-policy fixture checks the random draw bounds and short-circuit order. This check covers held E-11 guard. Other weapon and difficulty exclusions and physical blade interception outside guard remain open.

Held missile reflection now checks Outcast's weapon and difficulty rule before the defense roll. In the staged Pit player fixture, DEMP2 and flechette shots stopped on medium, and bowcaster and repeater shots stopped on hard. All four contacts left health at 100. With rank-one defense on easy, DEMP2 reached the roll and stopped, and flechette reflected. On medium, bowcaster and repeater reached the roll and reflected. The native fixture checks eligibility at all four SDK skill values, including E-11 as the unrestricted control. Jedi use the same eligibility gate. These eight gameplay shots used the player as defender.

The remaining held-contact gap is spatial. Outcast's wp_saber.cpp builds a forward-offset guard volume or a smaller volume around the posed blade according to the move's blocking mode. JKX's held-bolt guard runs on an actor collision, so a shot that crosses the blade but misses the actor can escape that check. The separately implemented in-flight missile scan follows a different Outcast rule and calls G_ReflectMissile directly.

The idle wide guard from Outcast WP_SaberUpdate now participates in Q4 direct-bolt collision queries. It uses the actor hull expanded by eight units on each side and shifted twelve units along facing yaw. In staged Pit, an E-11 passing 21 units beside the player previously continued to the wall at (821, -1647.7, 10.2). With the guard linked, the same shot reflected and reached the opposite wall at (821, -528.3, 10.2). The centered control also reflected. The 32-unit outside control continued behind the player to (832, -1643.2, 10.2). All three left player health at 100. The held guard and eight-case weapon/difficulty fixture passed, including a release-grace interception at 48 game milliseconds. This measures idle wide guard on the player. The smaller volume around a moving or tightly guarded blade and an independent Jedi edge measurement remain open.

For tight blocking moves, the native held guard follows the midpoint between the animated blade endpoints. WP_SaberUpdate pads each axial half-span by eight units and applies minimum extents during active blocking or an attack. A direct bolt can now contact that volume during a committed cut without requesting a new animation. In the staged Pit crossing-shot fixture, five E-11 shots traversed the same line during separate medium overhead cuts. Launch frames 16 and 18 missed and reached the wall. Launch frames 20, 22 and 24 intercepted move 10 (BOTH_A2_T__B_). Each attack continued through its final simulation interval. The manual guard fixture aims eight units toward the opposite shoulder so it can distinguish leaving the torso exposed from an incidental hit on the resting blade. Idle and expired guards took seven damage there, while held guard and release grace protected the player. The Jedi physical-contact path shares the clip shape and can process a missile during a committed move. Equivalent NPC edge and swing timing measurements remain open.

The staged Pit Jedi volley fixture starts independent Luke–Tavion encounters from the same empty upper-floor checkpoint. Both choose their own combat moves. A controlled E-11 volley crosses the selected actor; a diagnostic reads the native guard contact and the bolt origin’s distance outside the actor bounds. In one run Luke had six off-body contacts during basic cuts that played to the final simulation interval. One reflection was 50.16 units outside his body, 284 ms before the right-to-left cut ended. Tavion had four such contacts, including a reflection 22.43 units outside her body and a stopped bolt 7.78 units outside during a left-to-right cut. Both also intercepted shots outside their body bounds with the controller in its ready move. The fixture measures blade contact and animation continuity; volley totals include repeated reflections and do not measure ordinary duel frequency.

Outgoing direction still differs from Outcast G_ReflectMissile. The player currently redirects along view forward. Jedi choose targets and apply rank-dependent spread, but the held path lacks retail’s additional move-dependent spread. The separate in-flight path already varies its spread with movement.

Held bolts now use shared G_ReflectMissile direction rules for the player and Jedi. The defense-rank draw selects aimed reflection. A current enemy can take priority over the visibility-cone search. With no selected target the return is toward the shooter. Outcast's head offsets, rank spread and extra move-dependent spread are applied to unit directions using the saved random stream. Q4 continues to own projectile motion and retains incoming speed on redirect.

In the staged Pit off-axis fixture the player faced +Y. Nine rank-one returns went toward the emitter on the right. At rank three, 14 redirects went left toward the stationary stormtrooper, reducing its health from 1000 to 888. In the Desann fixture 27 rank-three redirects selected Luke directly, five searches selected the visible alternate, and two searches rejected the occluded alternate. Ten rank-one redirects selected the emitter. The native combat-policy fixture passed. Exact multi-candidate enumeration remains open: the JKX cone search retains the nearest visible actor, whereas the local Outcast Jedi_FindEnemyInCone assigns bestDist to dist rather than updating bestDist, leaving selection dependent on enumeration order. The two-engine candidate order has not been measured.

The revised held-saber cone search accepts the last eligible actor visited, matching the assignment in Outcast's Jedi_FindEnemyInCone. JKX enumerates Q4's enemy-team list. Outcast traverses world sectors, so the exact actor chosen from tied eligible sets can differ. In the staged Pit fixture Desann visited Luke at 78.29 units and the alternate at 122.02 units in the same search, and redirected to the alternate. After the screen rose, the alternate was excluded. This change is confined to target choice and its opt-in diagnostic.

Held and airborne bolt returns now share Outcast's move-dependent spread calculation. An airborne reflection directs the bolt back toward its shooter, draws three Raven flrand offsets in the range ±0.8, then applies the additional offsets for the active move and torso clip. In the staged Pit player flight-bolt fixture a 1500-unit/s E-11 bolt passed 20.51 units from the blade, retained its speed and counted once. In Desann's ranged flight-missiles fixture the returning blade intercepted an E-11 at 18.84 units and retained its 1500-unit/s speed. The near-miss passed and a rocket detonated 12.59 units from his hilt. These encounters verify contact and its gameplay outcome. The special-attack spread branch was compared in source.

PM_SaberFlipOverAttackMove selects stab or slash with one Q_irand(0,1). The player, Jedi mid-cut jump and Jedi attack selection now share that Raven draw and the original move table. In the upper Pit medium-flip fixture, five replays of the same off-axis player input varied the random stream by zero through four draws. The full-body attacks were slash, stab, slash, slash and stab. The scripted weapon lock, distance, cone, knockdown and early get-up controls rejected the special. The late get-up allowed it. In the independent bridge duel Luke regained reach from 80 units below Tavion and hit her at 6864 ms. All three early cut replacements had a recorded gameplay cause. Neither Jedi selected an offensive flip in that fight.

Outcast checks the player's forward takeoff or forward in-air leg clip when PM_SaberAttackForMovement opens a medium flip. PM_CheckJump has a separate route during a committed cut. Previously the upper Pit player could jump right, press forward and attack, and start a flip stab directly from BOTH_JUMPRIGHT1. The corrected ready-state path checks the authored leg clip and accepts an actual jump on its descending arc, using Q4's existing takeoff state until landing. In saber_contact_runtime.py --medium-flip, attacking from BOTH_JUMP1 started a flip stab; BOTH_JUMPRIGHT1 produced an ordinary medium windup. The forward in-air attack started a flip slash after player Z fell from 30.64 to 29.26 over one simulation tick. The mid-cut flip and its five rejection controls passed in the same run.

The player's rank-three outbound throw now seeds WP_SaberFindEnemy with the live tracked opponent, as the Jedi path already does. In the staged upper Pit throw-tracking replay the player acquired a stormtrooper, turned away and threw. Horizontal distance from the hilt to the opponent fell from 151.9 to 23.1 units before return. Repeating the same input from the same save with the tracked target cleared increased that distance from 166.9 to 365.8. Both hilts returned and were caught. Target health stayed at 10000 in the tracked trial, so the measurement establishes steering only. The three-rank launch, steering, return, catch and Force checks also passed.

Outcast calls WP_SaberImpact before WP_SaberDamageTrace reads the flight state. The JKX damage pass now reads the post-impact state for player and Jedi throws. In the staged Pit throw-tracking replay an eight-unit shift of the target made hilt impact coincide with a blade damage pass at 3616 ms. The player pass used the returning base damage of 0.10 on that tick. In the Desann rank-two ranged Pit fixture, a solid obstacle intercepted the hilt at trace fraction 0.44464. His previous outbound pass at 8816 ms used 2.50, the impact pass at 8880 ms used 0.10, and he caught the saber at 9008 ms. Both impact tests measure the phase used for damage calculation.

Outcast WP_SaberLaunch gives the flying hilt solid and lightsaber contents. WP_RunSaber removes lightsaber contents while the blade is extinguished. JKX uses those contents for both the player and Jedi hilt traces, leaving ordinary body damage to the blade sweep. In the unchanged tracked upper Pit encounter the hilt previously returned 23 units short of the stormtrooper without a hit. It now reaches the target and the posed blade damages him on nine outbound passes, beginning at 3616 ms. Clearing the tracked enemy produces no hits. Placing a solid panel around the target still initiates the return at 3616 ms. In the ranged Jedi encounter Luke intercepted Desann's blade at 23248 ms and Desann recovered his hilt after it settled.

Returning blade damage on the upper Pit fixture follows WP_SaberDamageEffects and WP_SaberApplyDamage. The flight base is 0.10. Against an enemy trooper wielding a blaster, Outcast raises the per-unit damage to 10 before multiplying by penetration depth and rounding each sample upward. JKX measured 43 accumulated and 43 applied in the tracked case, and 149 accumulated and 100 applied in the solid-panel case. The cleared throw produced no body samples. Against the saber-equipped Reborn, Desann retained the 0.10 rate on three samples of 2.59, 6.57 and 1.95 units at 10416 ms. Those accumulated to 3 and the wounded Reborn survived at 1 HP. These figures measure JKX execution of the retail rules.

After the flying-hilt collision mask change, the staged Pit paired-lock replay matched all 530 sampled Luke and Tavion poses through release. Luke won at 5264 ms before and after loading the lock. In the separate ranged encounter, saving after Luke knocked Desann's hilt away reproduced 33 falling samples, the settlement at 1824 ms, the pull at 1840 ms, all 24 returning hilt movement steps, and the catch and ignition at 2240 ms. The reload fixture compares the native movement trace for every recorded return step as well as the recovery events.

Player saber throw during a basic cut. Outcast ClientThink calls WP_SaberUpdate before Pmove advances the current swing. WP_SaberThrow checks a fresh alternate-attack press and WP_SaberLaunch checks the throw rank, Force reserve and hand clearance. JKX previously polled this input only in the idle weapon state. In staged upper Pit, pressing throw during a medium cut now launches at 13744 ms, 240 ms before the cut's scheduled end. At 19 Force the cut still advanced to its recovery without a launch. At 20 the throw succeeded and was caught. Holding attack across a separate catch started a fresh cut 16 ms later. The submerged-hilt input fixture also passed.

Throw during a player saber special. Outcast's G_CheckClampUcmd constrains movement during special attacks, and WP_SaberUpdate can still consume a fresh alternate attack. PM_WeaponLightsaber selects the guiding torso while the legs retain their existing animation timer. In the staged upper Pit medium flip fixture the previous build ignored the throw. With the same inputs the player launched and caught the saber once, retained BOTH_JUMPFLIPSTABDOWN on the legs while the torso played BOTH_SABERPULL, then returned to BOTH_STAND2. The runtime check covers the flip stab directly. Other specials share the input path and have not been individually replayed.

Force gesture during saber launch. Outcast PM_WeaponLightsaber defers BOTH_SABERPULL while a PM_ForceAnim torso gesture has at least 300 ms remaining. In the upper Pit catch-attack fixture Kyle cast rank-three Force pull and launched the saber after the 200 ms weapon hold. The previous build replaced the torso with 326 ms left. The staged fix preserved the original gesture start and end across launch and began guiding on the first eligible simulation tick, with 294 ms left. The throw completed and Kyle caught the hilt. The other gesture identities match PM_ForceAnim in source; this runtime measurement covers Force pull.

Force push and pull during a held cut. Outcast ForceThrow resets the saber move to LS_READY on a successful cast even when the cast finds no target. Previously the staged player kept playing BOTH_A2_TR_BL through a successful pull. On upper Pit, the corrected pull and push each interrupted that diagonal strike with 264 ms remaining, played their respective torso gestures, and allowed a fresh attack afterward. A zero-energy pull preserved the original strike and its deadline. The charged paired-lock fixture also passed: pull and weak push preserved the contest, while rank-three push spent 15 Force and broke it.

Force pull after launching the saber. Outcast ForceThrow can take the torso while the hilt is airborne. In the upper Pit fixture the previous build queued the gesture behind the guiding pose and first showed it 16 ms after the catch. On the updated build the gesture started at 31632 ms during the flight. The torso resumed guiding at 31888 ms with 294 ms of the gesture remaining. The hilt returned once and Kyle resumed locomotion after the catch. This complements the cast-before-launch and cast-during-cut cases.

Player lock-finisher health boundary. PM_SaberLockBreak permits a disarm against the player at 25 HP or below. In the staged upper Pit Reborn fixture, restoring the same contest and varying only player health reproduced all 396 recorded lock frames and the Reborn victory at 12480 ms. At 25 HP the Reborn disarmed the player; at 26 HP there was no finisher. The separate 10 HP hand trial ended at 10496 ms with BOTH_RIGHTHANDCHOPPEDOFF, player health -10 and the hilt attached to the detached hand. Both encounters started from a fixture-requested lock.

The current staged medium-style wounded replay on the safe upper Pit route produced an ordinary lock at 60704 ms. Tavion won at 65184 ms against Kyle at 4 HP with strength 4. Her counterclockwise release excludes a finisher in PM_SaberLockBreak. The optional --wound-cut-pulse varies one player input while comparing the complete blade poses leading up to it. With --wound-rest 16 --wound-cut-pulse 7, the seven directional replays agreed with each other, but one of the 524 pre-input records differed from the stationary run. At 55920 ms the player had the same move, clip and frame, but the blade tip differed by 1.41 units in X and 0.4 in Y. The poses matched again on the next tick. The comparison reports this as a failure. The difference predates the changed input, so these trials cannot establish its causal effect on the lock. Its origin and a spontaneous eligible finisher on the current build remain open.

Throw release and Force drain. Outcast WP_SaberThrow checks for released alternate attack after the one-second hold before considering rank-three upkeep. If broken parry prevents WP_SaberReturn, it still skips that drain. The player now follows that branch order. Broken-parry release is source-matched only. The staged Pit throw-ranks fixture passed launch, steering, return and catch at all three ranks. Sampling across release and catch recorded zero Force on 35 rank-two flight samples and 20 single-point recovery steps spaced 112 ms apart. The ordinary wounded strong-style Pit replay with 16 ticks of rest produced no locks across eight input schedules.

Wounded replay stance at load. The pulse-zero comparison exposed a first-tick input difference: at 55616 ms Kyle entered BOTH_SABERSLOW_STANCE in the first trial and kept BOTH_STAND in the others. Setting the requested saberStyle before loading the checkpoint made all 34 pre-input player and Tavion pose records agree in all eight trials. With medium style and 16 ticks of rest, the stationary input reproduced the 4 HP counterclockwise loss; the seven first-cut direction changes yielded no lock. Rerunning pulse seven still failed at 55920 ms on one of 524 pre-input poses. The stance selection accounts for the early idle difference only.

The pulse-seven replay now traces the simulated aim command during the first attack. At 55904 ms every trial sampled the same thoracic joint and dealt 5 damage to Tavion. At 55920 the stationary run aimed at (666.3265, -941.3005, 10.5084); the seven replays aimed at (665.1796, -942.7017, 10.2643). Kyle’s eye and Tavion’s physics origin agreed across all eight. This was the only difference among 29 aim samples per run. The blade-tip difference therefore follows an already different player aim request. The cause of the differing thoracic joint sample after contact remains open. The replay rejects both input and pose differences.

At 55920 ms the outgoing torso and leg transition BOTH_T5_BR_BL reaches its deadline. Model origin, rotation and clip start times agreed. On the first load the thoracic joint retained its 55904 model-space position (11.3051, 1.1313, 42.2584); later loads returned (13.0923, 1.4215, 42.0143). In a diagnostic repeat of the stationary and left inputs with r_showSkel 1, both returned the latter position and orientation at the deadline. The native idAnimator::CreateFrame stopped-animation cache check is conditional on r_showSkel; idAnimBlend::IsDone treats this exact end time as complete. This implicates final-frame evaluation. It does not establish why the later reloads evaluate that frame. The ordinary fixture still uses the original display settings and comparison gate. Pulse eight also reproduced the 4 HP counterclockwise loss; none of the seven alternative cuts produced a finisher.

Selected saber style across save/load. Outcast saves the client player state, including saberAnimLevel. JKX previously kept the selected style only in an archived cvar. In the staged Pit style-reload test a fast-style save replayed a strong cut after the player changed style. A strong-style save with the Bryar equipped likewise replayed a fast cut. JKX now captures the selection in the player dictionary at save time and restores it before binding the equipped weapon. Both checks passed with the same directional attack: the saber save restored BOTH_A1__L__R and the Bryar save restored BOTH_A3__L__R after re-equipping. The test also checked both equipped weapons across the loads. Run saber_contact_runtime.py --style-reload to reproduce.

Outcast Player_RestoreFromPrevLevel reads saberActive and saberAnimLevel from player travel data. On the earlier JKX build Kyle extinguished the saber before the Pit level exit, but the new player lacked saber_active and the weapon defaulted to on. JKX now carries the explicit blade state and selected style through native single-player travel. In saber_contact_runtime.py --travel-rank the arriving player retained saber_active 0, strong style and rank-one throw. Primary attack ignited the saber and played BOTH_A3__L__R. The spawn throw returned and was caught. On the upper floor Tavion deflected the hilt at 10416 ms; it settled at 11008 ms and primary attack recalled it, with a catch at 12656 ms. The separate saber- and Bryar-equipped style-reload checks also passed.

Pending player style changes follow the move phase in Outcast PM_WeaponLightsaber. The Pit style-reload fixture requests strong during fast startup and requests the opposite cut during recovery. Previously the second cut still used BOTH_A1__R__L. The fast cut and its return now finish, then BOTH_S3_S1__R starts at the return deadline and leads into BOTH_A3__R__L. The fixture checks each transition within one simulation tick.

Natural player disarm and death on the staged Pit upper floor. From the fresh fast-style 11 HP wounded checkpoint, the medium-style replay with a three-tick delay and 30-tick attack pulses entered a lock at 20000 ms. Tavion won at 25040 ms with strength 3, extinguished and disarmed the player, then dealt 5 and 38 damage at 25648 and 25712 ms. The second hit killed the player before the 26240 ms release deadline. Reloading the mid-lock save reproduced all 480 sampled fighter poses, both hits, the disarm and 98 loose-hilt flight samples. The player never caught the hilt. Reproduce with pit_saber_exchange.py --native-only --from-spawn --engage-tavion --replay-wound --style 2 --wounded-disarm death after creating the --style 1 --wounded-checkpoint. The separate recover fixture requires a surviving player and a subsequent attack.

Surviving the same natural disarm. With --wounded-disarm evade Kyle uses crouch and backward input across the release. The lock still ended at 25040 ms with Tavion winning at strength 3. Her follow-up dealt 5 damage at 25712 ms, leaving Kyle at 6 HP. The release ended at 26240 ms, Kyle caught the loose hilt once at 26480 ms, and a medium attack began at 26496 ms. The fixture requires a subsequent medium strike and positive health through the observation. Reloading mid-lock reproduced 889 fighter pose samples, lock decisions, damage, flight and catch. Both branches ran in the staged Pit runtime with medium difficulty and normal combat rules.

Outcast WP_SaberApplyDamage increments one mission hit-location counter for each player victim receiving positive damage in a trace pass. JKX now carries the region alongside the selected hit weight through accumulation and updates the player dictionary before applying damage. The staged Pit allied-contact fixture recorded two damaging passes on Luke at 2400 and 2464 ms (8 and 13 damage), one arm and one other hit. Leg and torso categories follow the source mapping and were not exercised in this exchange. In a separate holstered-hilt check the Bryar consumed one cell while the saber stayed loose and unlit. Its timeout restored the hilt after 15008 ms with the pistol still selected, both live and after reload. Manual reselect and contact pickup each ended with a lit saber equipped.

Pit hit-region coverage and save restoration. The allied-contact fixture now reloads one standing checkpoint for two additional attacks. Aiming at Luke’s pelvis recorded three torso hits and one other hit. With Luke on a 32-unit step, a crouched attack aimed at his left shin recorded two leg hits and one arm hit. Each trial checks that the posed target surface was crossed and the increase in counters equals the number of damaging player passes. Restoring the initial strike save brought the four counters back to 0 legs, 1 torso, 1 arm and 0 other after both trials. Run saber_contact_runtime.py --allied-contact against the staged Pit map.

Player saber inputs during a roll and knockdown. Outcast PM_WeaponLightsaber returns during PM_InRoll, but G_CheckClampUcmd retains attack buttons in PM_CmdForRoll and ClientThink calls WP_SaberUpdate for throws separately. In contrast, PM_AdjustAnglesForKnockdown clears the living player’s buttons. The staged Pit --roll-input fixture initiated a forward roll with run and crouch on the upper floor. A primary press during the roll produced no cut. A fresh primary press after recovery produced a medium strike at 4992 ms. From the same save the roll began at 3408 ms, alternate fire launched the rank-three saber at 3472 ms, and the roll deadline was 4375 ms. A controlled parry knockdown rejected both inputs and a fresh primary press after BOTH_GETUP1 produced a medium strike. No gameplay or physics change was needed for these cases.

In Pit, the held saber intercepts straight rockets, guided rockets and alternate repeater rounds. Each registered one player block and exploded without reflection. From the same saved stance, rocket splash reduced health from 100 to 11 and repeater splash from 100 to 47. The eight direct-fire guard cases also passed. The shot masks follow Outcast's wp_rocket_launcher.cpp and wp_repeater.cpp, and the splash decision follows G_MissileImpact. Q4 handles flight and radius damage.

The alternate DEMP2 projectile also traces the blade, but G_MissileImpact calls DEMP2_AltDetonate before the block statistic. The lateral Pit shot at offset 21 hit y=-1646.7 before the fix and y=-1181.8 on the guard after it. The shot at offset 32 cleared the guard and reached y=-1642.2. Both kept the block count at 10. Both Bryar shot definitions passed the hard-difficulty direct-bolt check. These checks qualify the contact decision only.

Outcast G_MissileImpact tests each incoming bolt regardless of its redirect history. The Pit missile fixture seeds otherwise identical E-11 bolts with 15 and 16 prior redirects. Before the change only the 15 case awarded a block. Both now register one guard contact and leave the player at 100 health. This tests the threshold directly, rather than requiring a naturally occurring 17-contact rally.

Outcast G_ReflectMissile transfers damage ownership and remembers the original shooter in lastEnemy. G_MissileImpact grants shooting accuracy only when the owner still matches that shooter or the shot was never redirected. In the staged Pit --reflect-aim fixture, 14 emitter bolts returned by the player hit the stormtrooper, reducing health from 1000 to 888 with zero accuracy credit for those impacts. The same-projectile case where ownership returns to its original shooter is matched in source only.

The natural mid-lock reload fixture also compares event order across event types, including attack bindings, damage and hilt recovery. On staged gameplay revision afd122d62, the evade branch reproduced 238 ordered events and 889 fighter poses. Kyle survived at 6 HP, caught the hilt at 26480 ms and started the next attack at 26496 ms. The death branch reproduced 215 ordered events and 480 poses. Swapping the first damaging hit and the disarm in a copy of the restored death trace failed at event index 204 even though both events were still present.

### Held and thrown saber gameplay audit (2026-11-29)

The December 7 naming review covers 253 paired JKX definitions. The [function index](jkx-saber-source-inventory.md#saber-naming-review) records 38 renamed functions, 12 already aligned and 203 retained with a reason. The Windows clang-cl Release module, move-table comparison, native saber sweep and combat-policy fixtures passed after each rename batch. A token comparison across all 13 touched C++ files found 311 identifier substitutions and identical remaining tokens, including string literals. The Pit observations below retain their original dates and evidence level.

- **Held moves and player commands** — `Cut` → `AttackMoveForQuad`, `SetMove` → `SetSaberMove`, `SpinningSaberPose` → `SpinningSaberAnim`, `SpecialJumpPose` → `InSpecialJump`, `SpecialAttackClip` → `SaberInSpecialAttack`, `SaberPosePower` → `PowerLevelForSaberAnim`, `AdvancePlayerAttack` → `AdvanceSaberAttack`, `FilterSaberInput` → `AdjustSaberAttackStates`, `chainCount` → `saberAttackChainCount`. The two controller parameters are now `SetSaberMove(newMove)` and `AttackMoveForQuad(quad)`.
- **Contacts, locks and flight** — `BounceForAttack` → `SaberBounceForAttack`, `InBrokenParry` → `SaberInBrokenParry`, `BrokenParryForGuard` → `BrokenParryForParry`, `PlayingLockPose` → `SaberLockAnim`, `LockStrength` → `SaberLockStrength`, `BeginPair` → `BeginSaberLock`, `FinishPair` → `BreakSaberLock`, `HoldPair` → `UpdateSaberLock`, `StartThrow` → `LaunchSaber`, `ReturnThrow` → `ReturnSaber`, `UpdateThrow` → `RunThrownSaber`, `FindReflectionTarget` → `FindEnemyInCone`, `deadline` → `saberLockTime`, `AddBodySample` → `AddSaberDamage`, `SampleRay` → `SaberDamageForTrace`, `CollectPass` → `TraceSaberDamage`, `PrepareDamage` → `PrepareSaberDamage`, `ApplyPass` → `ApplySaberDamage`, `motion` → `baseDiff`, `finalBase` → `baseNew`, `finalTip` → `endNew`, `arc` → `dirInc`, `weight` → `tipDmgMod`.
- **Jedi combat decisions** — `RateEnemy` → `RateNewEnemy`, `AttackFromQuad` → `SaberAttackFromQuad`, `AttackForEnemyPosition` → `AttackForEnemyPos`, `MovingAttack` → `SaberAttackForMovement`, `AttackRequest` → `AttackDecide`, `HasQuickReactions` → `QuickReactions`, `AdjustSaberStyle` → `AdjustSaberAnimLevel`, `ClearWalkToEnemy` → `ClearPathToSpot`, `StrongAttackMomentum` → `CheckForStrongAttackMomentum`, `attackStyle` → `saberAnimLevel`, `healthRating` → `healthAggression`, `weaponRating` → `weaponAggression`, `BlockIncomingSwing` → `SaberBlockGo`, `CombatDecisions` → `Combat`, `UpdateSaberStyle` → `CheckDecreaseSaberAnimLevel`, `JediParryDelay` → `JediReCalcParryTime`.

| Area | Evidence on JKX | Limit |
| --- | --- | --- |
| Attack selection and chains | The source comparison passed for all 118 move rows, 64 quadrant transitions and seven lock entry cuts. The staged Pit player replay advanced all seven directional cuts, restored the overhead strike on frame 5, and chained a return, transition and opposite cut within one tick of each deadline. | Absolute aerial trajectories depend on the converted map's gravity. See “Strong leap and Pit gravity” above. |
| Contact and damage | The native sweep fixture passed. The staged sweep reached both posed targets, missed the near miss and clipped at the floor. The safe-left Tavion exchange records damaging hits in both directions. | Posed collision and hit registration are verified for the sampled encounters. The documented one-tick thoracic aim discrepancy concerns a replay transition. |
| Defense and clashes | In the current player guard replay Kyle retained 100 health on automatic, held and grace-period blocks, and fell to 93 for an unguarded or expired block. The swept guard intercepted at fraction 0.1875 and missed at 1.0. | These outcomes establish guard eligibility and ordering for the tested contacts. |
| Throw and return | All three throw ranks passed launch, steering, return and catch in the staged Pit fixture. A shielded Galak deflected a player throw. The same throw damaged him after shield depletion. | The shield lifecycle, mixed armor/antenna contact and an isolated antenna strike breaking the exposed generator passed in Pit. The normal campaign boss encounter remains unverified. |
| Paired locks, disarm and recovery | The wounded Pit reloads reproduced 238 ordered events through recovery and 215 through death. The loose NPC hilt survived non-owner contact and expired at the same 13600 ms live and restored. | The sampled natural release is a Tavion win. This alone does not qualify every random finisher. |

Recheck the core gates with saber_move_data.py, the native saber sweep executable, saber_move_restore.py --player-only, saber_lock_restore.py --sweep-only and saber_contact_runtime.py --throw-ranks. The wounded-disarm and owner-death commands above exercise save restoration. The Galak campaign encounter, the map-gravity difference and the recorded replay transition remain distinct from these passing Pit checks. See the [later qualification](#held-saber-lock-and-flight-qualification-2026-12-07) for the current antenna fixture results.

The pulse-seven replay on the current wounded Pit checkout passed with the original verification enabled. Each of eight trials had identical pre-input data: 29 thoracic aim samples during the first attack (19824–20272 ms) and 524 full fighter pose records before the directional input. This is a different checkpoint from the historical divergence at 55920 ms. The historical aim command called idPlayer::ApplyTestInput, which samples Tavion's animated thoracic joint and calls SetViewAngles. Ordinary mouse input does not execute this tracking branch. The recorded difference in injected aim cannot establish a difference given identical player inputs. Whether a gameplay joint query outside the harness also used the stale final pose on that historical tick remains unverified.

The map-gravity dependency affects more than saber flight: Q3Convert.cpp emits a 0.750469043 gravity multiplier for alternate repeater rounds, trip mines and alternate flechette grenades. Changing only the Pit world gravity from 1066 to 800 would lower those accelerations from 800 to about 600 units/s². The other confirmed actor dependency is Galak_Mech: the staged JKX declarations have no such actor, while Outcast AI_GalakMech.cpp sets, clears and restores PW_GALAK_SHIELD. Testing the real boss interaction requires that actor state.

### Outcast map gravity and the strong leap

Converted JK2 worlds now use the SP_worldspawn default of 800 at map startup. The converter preserves an explicit source gravity. A fresh Pit run of pit_saber_exchange.py --native-only --from-spawn --engage-tavion --style 3 --player-jump-attack measured a 200-unit/s horizontal and 180-unit/s upward launch, 400 units/s squared of slow-fall acceleration, apex Z 12.27 and landing Z -31.75 without a console gravity override. The measured trajectory uses native Q4 physics.

The converter regenerated the repeater, flechette and trip mine declarations. For each, the complete staged definition differed only in the gravity scale, from 0.750469043 to 1. The primary flechette pellet also takes local gravity on its first bounce. Thermal detonators already used scale 1. The real Galak Mech shield encounter remains open.

The staged lock-disarm replay measured hilt acceleration of 800.8 units/s squared at the fresh Pit default and 1066.9 after overriding world gravity to 1066. The owner used a local 400-unit gravity area during the override trial. Mid-flight reload reproduced all 107 airborne hilt positions and orientations through landing at 12128 ms.

### Galak Mech shield and saber contact

Retail assets0.pk3 contains the boss spawner in maps/doom_shields.bsp, entity 75. Its class is NPC_Galak with spawn flag 1, targetname spawngalak, NPC_targetname galak_mech and NPC_target damage_level. SP_NPC_Galak chooses the Galak_Mech definition by the flag. The unflagged cinematic Galak and its staged mesh are a different actor. The definition in ext_data/npcs.cfg specifies the galak_mech player model and 1000 health.

G_Damage and CheckArmor absorb the entire strike that depletes the 500-point shield. Subsequent saber hits deal one quarter damage rounded up. NPC_BSGM_Default requests a shield-hull clearance trace after a recharge deadline that increases by five seconds per depletion up to sixty seconds. It retries if blocked. At 25 accumulated generator damage a new recharge cannot start. NPC_GM_Pain requires *over* 25 on the exposed generator to cancel a pending recharge. WP_SaberImpact includes Tavion among hilt deflectors; WP_SaberDamageForTrace omits her from blade knockaway. Both include a living Galak Mech only while its shield is active.

The native combat-policy fixture exercises damage, recharge, delayed clearance and generator thresholds. Actor conversion, native hull integration and contact against the rendered boss remain open.

The real mech's model.glm, galak_mech.gla and model_default.skin now convert with the native skeletal-skin command. The model has 43 native joints and 19 mesh surfaces; jk2-npc-animations reports 49/49 authored clips. The armor shaders in shaders/players.shader combine a lightingDiffuse base with a GL_SRC_ALPHA GL_ONE lightingSpecular texture. The converter now writes that texture as a native specular interaction. The exported mesh includes torso_antenna and torso_antenna_base. The retail default skin maps torso_shield_off to clear. This mesh export by itself does not implement the live shield or demonstrate a saber impact.

The staged native mech now owns shield armor and recharge state. In the Pit galak-shield fixture the same player throw dropped the hilt with the shield raised (health 1000). After depletion a five-point saber hit took two health, then the actual throw reduced health from 998 to 902 without dropping. The initial test model sat 24 units below its native hull. The posed idle leg meshes extend to local Z -24.014 and -24.006. Applying the 24-unit Outcast model offset placed both soles at the floor; native floor traces measured tarsal heights of 4.715 and 4.712. The fixture captures the settled stance. Reproduce the asset stage with stage_galak_mech.py and run saber_contact_runtime.py --galak-shield. Normal mission spawning, visual shield presentation and generator damage from actual blade surface hits remain open.

The Pit recharge fixture saves 160 ticks after depletion. The same four-point saber damage probe took one health before recharge and zero after another 180 ticks, both uninterrupted and after reload (health 999, then 999). Reloading the same save and directing 104 raw saber damage to joint SG broke the exposed generator. Both subsequent probes then took one health (973, then 972). This checks persistence and generator response using explicit joint damage. Identifying SG from a moving blade is a separate contact check.

A player throw across the back of the posed Pit mech reached torso_antenna and armor in the same damage pass. The test starts the exposed generator at 24 damage, so a selected antenna strike would break it. Armor won the location comparison as in WP_SaberDamageAdd. After the player and platform cleared the shield hull, the shield recharged and absorbed the follow-up probe (898 health both times). An antenna-only strike through the live weapon remains unverified.

Requalification on Pit at gravity 800 found that the lock fixture requested entry while both fighters were falling from Z -8. At 1680 ms their origins were at -26.39 and the controller rejected the request for lack of ground contact. Spawning them on the measured floor at -31.75 restored the intended initial condition. The overhead Luke/Reborn replay matched every paired frame, input and release through Luke winning at 3024 ms. In the separate Desann mid-drop replay, 45 falling samples and 31 returning steps matched before and after load, including settlement at 1856 ms, pull at 1872 ms and catch at 2384 ms. The clockwise fixture reproduced the disarm at 3136 ms and uncontested recovery at 10352 ms. Its contested branch did not observe an incoming hit before the catch, so that branch remains open.

Holding player attack after a winning hand finisher used to abort the wounded Pit run at 22448 ms. The move controller rejected a new attack during its 500 ms recovery, while the weapon immediately retried Idle/Fire in the same tick. Idle and Fire now wait on the controller. Replaying WOUND_INPUT_7_8_stationary on the staged DLL, the player won at 22400 ms, the release clip ended at 22434 ms and the next windup started at 22944 ms (first simulation tick after 22934). In the later WOUND_INPUT_3_30_stationary trial the last paired tick was at 26160 ms. On that same tick Tavion broke the lock with rank-three Force push, with 3840 ms left before timeout. The player entered BOTH_KNOCKDOWN2, recovered and hit Tavion for 39 damage at 29616 ms. Tavion dealt the lethal 13 damage at 30960 ms. Live and restored runs matched across 1466 ordered lock, pose and damage records. Use --wounded-lock-push to reproduce this outcome. It does not exercise a disarm finisher.

The separate upper-Pit player-lock-disarm fixture reproduced Reborn disarming the player at 9568 ms. At 25 HP the disarm applied and at 26 HP there was no finisher. At rank one, 19 Force prevented the disarm and 20 permitted it. The player caught an unobstructed airborne hilt at 10288 ms and retrieved a resting hilt at 12608 ms in separate branches. Mid-flight load matched all 107 hilt positions and orientations through landing at 11488 ms.

The Galak grazing-throw fixture uses a platform positioned relative to the posed SG joint on the upper Pit floor. It starts both trials with the exposed generator at 24 accumulated damage, below its 25-point threshold. From the grazing position the player launched a rank-one saber with ordinary alternate-fire input. The only sampled surface was torso_antenna. The throw dealt 7 damage (976 to 969 health), then a one-health probe after clearance and the recharge deadline reduced health to 968. From the mixed-contact position the same probe left health unchanged at 887. Both branches passed together in the staged galak-shield run.

The earlier mixed-contact conclusion was wrong. Outcast WP_SaberDamageAdd keeps the first valid damage location separately from the most critical location used for the cap and attack statistics. Galak has no severable surfaces to supersede that first location. The staged Pit mixed throw sampled torso_antenna before torso in one pass. After the correction, a one-point probe after the recharge deadline took health from 887 to 886. The armor-only control stayed at 927 and the antenna-only control went from 969 to 968. The original and restored shield recharge cases both stayed at 999. Reproduce with saber_contact_runtime.py --galak-shield.

Ordinary blade cuts use a different Outcast rule from a forced right-hand lock finisher. G_GetHitLocFromSurfName checks that the impact is within 16 units of the anatomical cap and compares both the impact direction and blade axis with the cap normal. The marker-only converter now exports its joint, local origin, and negative-Y direction for each of the eight authored cut boundaries. The staged converter resolved all 56 markers across Kyle, Luke, Tavion, Desann, Reborn, Jan and the stormtrooper. The existing sight and hit-marker fields compared identically. Run saber_cut_markers.py with --q4 and --retail. This is asset coverage. Selecting an ordinary cut from these poses and detaching the corresponding limb remain open.

The grounded Pit clockwise lock replay passed with the spectator at Z 8.25. Offset three in the controlled RNG sequence produced a disarm at 2576 ms and ended the broken parry at 3776. In the survival branch the Reborn starts the disarm with 500 health and two temporary side walls constrain Luke's strafe until his first hit. Luke dealt 11 damage at 3440, the Reborn caught at 4256, then hit Luke at 6576. The falling-hilt reload reproduced all 114 ordered hilt and damage observations. In the independent no-opponent control a solid shelf above the standing hull caught the released hilt. It settled at 4336 and the five-second fallback recovered it at 9344. Reproduce with saber_lock_restore.py --lock-only reborn --expect-finisher disarm --clockwise-disarm and the Q4 path. These are controlled branch checks.

The optional post-fight follow check still fails on this placement. After the ordinary fight Luke had a leader and no enemy. He was approximately 365 horizontal units from the grounded player, then 392 after 7.2 seconds. His final movement command was zero. The same check at RNG offset one recorded a different outcome: Luke came to within 80 units. The cause of the offset-three follow failure is unverified.

On Pit, Tavion's saber hits now apply the first valid contact's anatomical modifier to the player's remaining health damage after shields. Outcast calls CheckArmor before the final G_Damage location multiplier. In a safe-left medium-style encounter with 25 shield, a five-point hand contact spent two shield and cost one health. A mixed hip contact used the central torso sample for the cap and the first knee sample for health: 38 incoming, 16 shield spent, 17 health lost. Reproduce with pit_saber_exchange.py --native-only --from-spawn --engage-tavion --style 2 --check-shielded-contact and the Q4 path. This check covers incoming player damage. In a separate unshielded exchange Tavion landed two 76-point head hits; the player's nine attack passes produced no Tavion triangle contact, so that run failed its offensive contact gate.

The staged upper-Pit allied-contact check now compares the first sampled body region with Luke's actual health loss on every recorded player strike. All five retail multipliers occurred. A 13-point left-hand contact cost 4 health, a 76-point left-arm contact cost 38, and a 10-point head contact cost 20. The attack counters still use the most critical location and restore across reload. Reproduce with saber_contact_runtime.py --allied-contact and the Q4 path. An arithmetic edge remains in the native damage interface: converting a resolved integer through a nominal damage scale can round down before idActor truncates it (for example 63 / 60 as float times 60). The Pit check covers the amounts actually observed.

The native converter exports the two capped MD5 meshes for each of the eight Outcast humanoid cuts. Each uses the surface hierarchy and active skin of the source actor. The staged Pit mesh refresh verified all 40 pairs across Kyle, Luke, Tavion, Reborn and Desann. For every pair the two halves are disjoint, together reproduce every named surface of the intact mesh after removing the two caps, and preserve its joint block. Cap materials are shared by source shader within each actor. This establishes model coverage for those five rigs; ordinary combat still needs to select the eligible cut and apply it on death.

Ordinary killing swings now test the posed cap origin and normal against the blade axis and sweep direction. The first eligible separation in a damage pass can replace its initial body location. The staged upper-Pit fixture landed twelve fatal player swings on a stationary one-health Reborn with its authored probabilities. One separated its right arm at 2464 ms, dealt 38 health damage, transferred the held hilt, and reported a zero pivot placement error across 73 joints; eleven left the body intact. Reproduce with saber_contact_runtime.py --ordinary-cut and the Q4 path. The fixture isolates weapon contact by disabling target acquisition. Other body regions, cuts on the player, postmortem cuts and nondefault retail dismemberment modes have not been qualified by that run.

Outcast's saber mask includes corpses, and its death handler can sever an eligible limb on a later hit. In the staged upper-Pit ordinary-cut fixture, 11 of 12 trials recorded a hit after the killing blow. Eight separated a limb on a later damage pass, one separated it on the killing blow, and three remained intact. No trial detached twice. In one trial the Reborn died at 2464 ms and lost its left arm after contact at 2528 ms. The fixture checks each trial separately and requires a later-tick separation. The source rule that protects a key carrier's left arm also recognizes the converted security-key definition. That exception still needs a gameplay check.

**Player hit registration against Tavion.** The staged medium-style, medium-difficulty Pit exchange using lateral cuts produced player damage at 15904 ms (2) and 16224 ms (7). The first was a mutual hit. Of 22 attacking passes, three tested Tavion's posed model, two found body contact, and one recorded an interception. Six of twelve candidate rays crossed the render bounds and two hit triangles. Reproduce with `pit_saber_exchange.py --native-only --from-spawn --engage-tavion --style 2 --skill 1 --lateral-cuts` and the Q4 path. This verifies player damage during an ordinary moving encounter. It does not decide whether retail would accept every ray JKX misses.

There are two source differences relevant to near-edge contacts. In `wp_saber.cpp`, Outcast requests Ghoul2 LOD 10. The single-player server passes it to Ghoul2, which clamps to the last available LOD. The installed Tavion GLM in assets0.pk3 has four LODs totaling 2984, 1935, 858, and 485 triangles respectively across all 75 surface records, including inactive surfaces. JKX validates all four but takes its conversion surface offsets from LOD 0. Also, Outcast's two-unit radius test (`G2_RadiusTracePolys`) accepts triangles that survive six shared vertex outcode tests against a ray-aligned prism. Q4's `R_LocalTrace` tests a plane crossing and circular edge distance. A matching radius does not imply matching contacts. Replaying identical endpoints against both posed collision meshes is still needed to attribute a particular missed strike.

The validated GLM reader now exposes the authored mesh level to callers. Its default remains LOD 0 for display exports. The native two-level fixture checks that request 10 selects the final level, invalid input leaves the selected geometry intact, and reselecting level 0 restores the original vertex. The native `--glm` inspection of the installed Tavion model and its 72-bone skeleton reproduced 2984, 1935, 858 and 485 triangles. The running game's saber still uses the display geometry until the trace mesh is exported and consumed.

The native actor-mesh export also writes the selected Outcast saber-trace LOD as a skinned MD5 mesh. The existing Pit refresh staged and checked identical joint blocks and ordered surface/material bindings for five intact meshes. Visible-skin triangle counts (display / trace) were Tavion 2815 / 406, Luke 2529 / 428, Kyle 2761 / 426, Reborn 2689 / 476, and Desann 3135 / 486. These counts exclude inactive surfaces. Reproduce through `stage_pit_duelists.py --refresh-meshes` with those actor stems and the two retail installation arguments. Actor animation, attachment binding, and limb export all read the display LOD before trace export. The paired meshes are ready for same-pose ray comparisons; they are not used by the live contact resolver yet.

The optional Pit exchange flag `--trace-pose` captures the actual player-ray endpoints and target joint matrices, then skins both Tavion meshes offline and applies the six Ghoul2 radius outcode tests. In the easy strong-style lateral exchange, 51 of 74 candidate rays missed in all three checks. All 18 native hits produced candidates on both replayed meshes. Four more rays produced a Ghoul2 candidate on either mesh, and one only on the authored trace mesh. At 14432 ms Tavion was alive (117 health on the preceding tick), the player was in move 10 at base damage 7.5, and native recorded zero victims and no guard. The ray from (3.813, 8.437, 2.998) to (5.153, 8.930, 2.000) passed the retail triangle acceptance test on both meshes. This isolates a live, unguarded divergence in triangle acceptance without assuming an eventual damage amount. The LOD-only difference at 27296 ms was on a corpse. This exchange failed its separate reciprocal-damage requirement because Tavion landed no hit. In another medium-style run all seven player rays missed under all three tests, including two that crossed the render bounds. The shield fixture also now reads Tavion's logged thrown-blade damage rate; that run verified shield loss of 3 and 6 points on two incoming strikes.

**Live radius contacts.** The JKX game module now poses an intact actor's exported saber trace mesh with the current Q4 joint matrices, reuses that snapshot across the blade sweep, and applies the Outcast radius triangle rule and first/last contact distances. The staged easy strong-style Pit fight passed its reciprocal damage check. All 31 player-ray decisions agreed with independent replay of the trace mesh. At 16480 ms the trace mesh alone accepted a candidate and Kyle dealt 5 damage; he later dealt 19, and Tavion landed two 50-point hits. A medium run produced no player ray against Tavion and could not qualify the same path. Point traces and actors without a matching intact mesh still use their existing native model trace.

A controlled upper-Pit Luke run matched all 67 ray decisions and all 26 live entry/exit pairs within 0.02 units. On a second run all 69 decisions agreed, but the strict depth comparison failed on two of 24 pairs. The recorded exits were 841.308899 versus 841.417609 units and 81.007240 versus 80.921335 units. The projected triangle plane can intersect beyond the sweep endpoint under the retail rule. Exact numerical agreement on these cases and their effect on applied damage remain open. Reproduce with `saber_contact_runtime.py --allied-contact --trace-allied-pose` and the Q4 path. The native sweep fixture covers the square-radius corner, outside boundary, plane intersection and parallel fallback.

Replaying the retained Luke log through damage accumulation shows that neither of the two depth differences changed health. At 2528 ms in ALLIED_STRIKE, raw damage was 4275 and the location-weighted minimum was 4270 even after accounting for every ray's possible rounding change. At 3680 ms in ALLIED_REGION_pelvis, the corresponding values were 747 and 739. Both exceed the same nominal location cap of 75 before final rounding and the first-contact multiplier. Luke lost 76 and 19 health respectively. The audit bounds each raw contribution using the difference in interval lengths, the maximum sweep multiplier, and integer ceiling. The 0.02-unit depth check still fails for both exit estimates. This only establishes damage equivalence for these two passes.

Two fresh safe-left player exchanges on the staged pain-timing build failed the reciprocal-damage gate. In easy strong style, only two of 42 attack passes tested Tavion, and all six candidate rays missed both posed meshes. In medium style on medium difficulty, three of 40 passes tested Tavion. All five candidate rays missed both meshes, including three that crossed her render bounds. One pass recorded a blade interception. The replay now also checks its candidate verdicts when the live run reports zero intervals. Suppressing the sole positive interval in a single-ray control from Luke at 2464 ms was correctly rejected. These observations cover rays submitted to the posed query. They do not establish that the preceding world and actor-bounds queries submitted every eligible ray.

With the opt-in pose diagnostic enabled, player attack rays also test the posed trace meshes of live saber wielders omitted by the native bounds query. These checks use the world-clipped segment and never add a victim. In a staged medium-style, medium-difficulty safe-left Pit exchange, none of 724 omitted rays hit Tavion. All 91 submitted rays agreed with independent trace-mesh replay, including two hits unique to the authored trace LOD. All 28 entry/exit pairs passed the 0.02-unit tolerance. Kyle damaged Tavion on eleven passes across four directional cuts, and Tavion damaged Kyle. This excludes a bounds-query miss for those 724 rays, but does not test the animation endpoints against a retail pose or rays stopped before the bounds query.

Resolved saber points now survive the SDK damage-scale interface under both native rounding rules. For example, the nominal 60-point definition reconstructed 63 as 62.999996 before actor truncation, and the nominal 100-point definition reconstructed 15 as 15.000001 before player ceiling. The saber supplies the adjacent representable scale only if the native rounding direction would change the integer. The Release sweep fixture verified both consumers for every whole amount from 0 through 2048 with each of the four nominal values (1, 40, 60, 100). The staged upper-Pit allied check matched Luke's health for quarter weights 1 through 4 and restored strike counts on reload. The safe-left medium Pit check verified two incoming hits against the player's partial shields, spending 11 and 14 shield and taking 30 and 48 health after location weighting. The specific 63- and 15-point rounding boundaries were exercised in the native fixture.

The staged upper-Pit ordinary-cut fixture also checks the converted key-carrier exception in Outcast's dismemberment switch. Twelve unmodified Reborn trials included left- and right-arm separations and five cuts on later corpse hits. Three additional reloads gave the same target the converted officer key definition and set its arm probability to 100 to exercise the guard while preserving the posed geometry and ordinary weapon input. Two geometrically eligible left-arm cuts reached the guard and neither removed the arm. All three carriers died. This checks the left-arm rule; it does not qualify waist cuts or collecting the dropped item.

Outcast's G_Dismember adds launch velocity along the direction from actor origin to the damage point. Hands receive 200 units/s, arms and head 150, and waist and legs 100. JKX supplies those initial velocities and the corresponding retail spin draws to the native Q4 rigid body. The overhead Pit lock at RNG offset 2 ended at 3248 ms. Reborn's right hand launched at 200 units/s with pitch -183 and yaw -352 degrees/s on all three continuations. Loading the detached-hand checkpoint reproduced the position and velocity eight frames later. The old offset 12 produced an ordinary unlock in this build; the fixture can scan overhead-lock offsets as well as clockwise disarms.

The alternate dismemberment settings remain open. Outcast's positive g_dismemberProbabilities scales the random draw before flooring. At zero or below it skips that draw, retains the cap geometry tests, and checks accumulated damage at the selected hit location against a fraction of maximum health before ordinary separation. Forced hand finishers bypass that threshold. JKX currently implements the default probability scale. High dismemberment and realistic-combat settings also require their separate retail branches.

Outcast's G_GetHitLocFromSurfName still evaluates the cap when normal limb rendering is disabled. WP_SaberDamageAdd can select that eligible location for G_Damage. G_DoDismemberment checks visibility separately. JKX previously skipped the location test with dismemberment off. In matched lethal right-arm controls on staged Pit, both settings accepted location 6 at 2464 ms and applied 38 damage (1 to -37). Only the visible control detached the right arm. Damage on subsequent corpse hits may differ because the visible body has already lost that arm. The controls use the same saved stance and raise the arm probability to exercise the selection rule.

Outcast WP_SaberDamageTrace uses the actor-to-previous-hilt trace for close enemy pushback. Its result does not cancel a held damage pass. JKX previously discarded the entire pass on a blocked center-to-current-hilt trace. The trace is now diagnostic only. In staged Pit the covered-wrist floor probe sampled six rays and reported zero victims. The 4-, 17- and 52-unit floor controls retained their 3/3/6 ray counts. In the separate safe-left medium fight Kyle damaged Tavion six times. That fight had no covered-wrist attack, so it cannot attribute a recovered hit to this change. All 52 Tavion ray verdicts matched replay, but two of the 13 depth pairs missed the 0.02-unit tolerance (exit differences 0.060 and 0.540 units).

For the two discrepant Tavion exits in that fight, replaying the depths alone cannot change applied damage. At 14624 ms the location-weighted minimum is 3724 against a cap of 25. At 19744 ms it is 13930 against the same cap. Both ticks have a held saber pose for Tavion. Her final health losses were 7 and 13 after anatomical scaling. The strict depth check still fails both exits. Retail G2_RadiusTracePolys evaluates the triangle plane using its three-vertex determinant and constructs an impact point in single precision. JKX uses a plane relative to the first vertex, and the offline replay uses double precision. The present comparison does not distinguish those numerical differences from pose or skinning differences.

The covered-wrist rule also has a presentation stage. Outcast CG_AddSaberBlade stores bolt zero's origin and negative X direction, traces from the actor origin to that socket against CONTENTS_SOLID, and sets saberLength to 0.1 on obstruction. WP_SaberDamageTrace skips lengths at or below one. The earlier direct sweep probe bypassed this stage. Player and Jedi held blades now use the shared Outcast actor origin and solid mask before submitting the exposed endpoints. The staged upper-Pit probe measured 0.100 exposed units below the floor and 48.000 at all three clear heights, with no blade impact in those four horizontal poses. The moving world and guard checks passed. A separate safe-left medium fight failed reciprocal damage: Kyle had 12 attack passes, none with a covered wrist, and none reached Tavion's posed-body query. Tavion landed seven hits. This fixture does not establish matching moving sockets against retail.

Replaying the retained safe-left medium miss run at all 12 damage timestamps places the nearest point on the player's blade 57.2 to 217.8 horizontal units from Tavion's movement origin (closest at 12256 ms). These are instantaneous projected segment distances, not a swept distance to a limb. The recorded OpenJK2 medium Pit exchanges contain the same overhead attack, BOTH_A2_T__B_. Between authored frames 1 and 10 the two retail swings turned 129.0 and 125.7 degrees in 200 ms. The three JKX swings turned 111.0, 127.0 and 110.1 degrees in 192 ms. These world-space rotations include player facing and blend differences. They rule out a uniformly shortened arc for this sample but cannot isolate a skeletal pose error.

The earlier comparison mixed leg poses. The staged safe-left aimed cut sometimes played BOTH_A2_T__B_ on both channels while the retail running cut kept BOTH_RUN2 on the legs. The ordinary JKX scripted forward input also omits its run button. Use pit_saber_exchange.py --from-spawn --style 2 --skill 1 --running-cut with the instrumented OpenJK2 module for a gait-controlled check. Both engines start left, descend, settle, then run forward and attack without aiming at Tavion. The test checks the full leg and torso clip names (the SDK's short name BOTH_RUN omits its variant). In the matched run both reported BOTH_RUN2 under the same overhead cut. Peak sampled blade elevation was 72.2 degrees in Outcast at relative frame 5.05 and 82.8 degrees in JKX within frame 5. World-space turn between the first samples in frames 1 and 10 was 128.2 vs 109.9 degrees. The retail first sample was already at frame 1.80. Timing uses 50-ms retail server timestamps versus 16-ms JKX ticks. These observations match gait and turn input but do not isolate subframe phase or the hand transform.

At matching fractional frames of the retained running cut, JKX's blade was 2.0 degrees higher at frame 1.80 (-10.8 versus -12.8) and 4.8 degrees higher at frame 6.60 (+2.5 versus -2.3). The test compares the vertical angle of tip minus base, which is independent of world yaw. It uses Outcast's logged fractional frame and checks the JKX position within this 11-frame, 50-Hz cut against the reported integer frame. The largest observed elevations occurred at different phases (JKX 5.00, Outcast 5.05), so the 10.6-degree peak difference is not an equal-phase measurement. There are only two coincident phases in these traces.

Held saber passes now perform Outcast's separate close-enemy shove from the attacker's origin to the previous hilt. A living opposing hull in front of the hilt receives the horizontal component of the distance-scaled velocity through native physics. The source excludes same-team actors, knocked-down targets, locked partners, key carriers, and player victims except when attacked by Desann. The controlled Pit probe selected the nearer of two hulls and calculated (64.184, 0, 0) units/s. In the ordinary safe-left medium Pit exchange Kyle shoved Tavion at 10656, 19488 and 34016 ms. His cut still did two damage at 19488 ms. Kyle landed seven damaging contacts and Tavion landed three across the run. These traces establish the velocity additions. A full 200-ms friction comparison on a grounded NPC and the Desann-to-player exception remain unverified. The player receives the native knockback timer; the NPC receives the velocity addition without a forced animation or movement lock.

The staged safe-left medium Pit fight exercised two grounded hilt shoves. At 36752 ms Kyle added (5.151, 7.659, 0) units/s. Tavion retained that velocity for seven ticks without a movement request, then steered during the remaining five ticks. Her native movement origin advanced from (669.543, -931.9238, -31.75) to (670.462, -930.6239, -31.75) by 36960 ms. The 200-ms request expired between the 36944 and 36960 ms updates. The fight recorded three damaging contacts from Kyle and seven from Tavion. The grounded result covers ordinary NPC movement and retains native Q4 step/slide collision. The Desann-to-player exception still needs a controlled check.

Held cuts honor the Outcast g_dismemberProbabilities scale before flooring the random draw. At zero or below, a cut still needs the marker, angle and proximity tests. Ordinary separation then checks accumulated held-saber health damage at the selected location against maximum health times its retail health fraction. Forced hand finishers use their existing separate path. In staged Pit, with zero probability scale, the same lethal 38-damage contact at HL_BACK_RT passed a 1.5-point threshold and detached the right arm. At a 1500-point threshold the arm stayed attached. At scale 201 the same attack still damaged the target but never qualified a separation. The default, hidden-limb, corpse and key-carrier controls passed in that build. This check covers held-saber damage. Attribution of prior wounds from other weapons, clamped damage and the realistic-combat mode are still open.

The Desann player-shove exception is verified in staged Pit. A controlled trace from Tavion hit the player hull at fraction 0.6875 and rejected the shove. At the same placement Desann qualified a horizontal 61.781 units/s addition. In a separate live exchange his own animated hilt produced shoves at 4944 and 5008 ms. At 5008 ms his blade also dealt 38 damage. In the ordinary safe-left Tavion encounter her two hilt contacts at 25520 and 25584 ms reached the player hull and were rejected. The older wounded-checkpoint replay failed the script checksum, and the fresh fight crossed from 41 health to death without recording a qualifying checkpoint. Those replay attempts are excluded from the Desann evidence.

The held-saber damage branch of g_saberRealisticCombat now follows WP_SaberDamageTrace and WP_SaberApplyDamage. In the staged Pit ordinary-cut fixture, the same medium cut reached the left arm at 2528 ms in all four modes. Default mode passed 76 incoming damage and removed 38 health. Mode 1 passed 100 and removed 50, with the same base rate of 5. Mode 2 raised the attacking rate to 25 while retaining the 0.1 transition and zero ready rate. Mode 3 reported 25 even in ready stance. Strong attacks sampled 7.5 in mode 0 and 10 in mode 1. The full limb, key-carrier and probability controls passed alongside these comparisons. The setting defaults to zero. The shared thrown rate follows the same source override but lacks a matched flight check. Realistic-mode blade interception, reaction/disarm and severing rules remain open.

Rank-three player throws from the same saved Pit pose verified the realistic-combat flight rates against WP_SaberDamageTrace. Modes 0 and 1 used 10 outbound and 0.1 returning. Mode 2 used 25 outbound and 0.1 returning. Mode 3 used 25 both ways. All four hit the tracked trooper on return at 4192 ms. Modes 0–2 dealt 47 health damage through the ordinary non-saber opponent minimum contact rate. Mode 3 accumulated 116 and dealt the capped 100. Clearing the tracked target missed on both legs. Two wall placements exercise opposite sampling phases: a wall return at 3616 ms had a damage pass, then hit the trooper at 3680 ms; at 3584 ms the wall return fell between passes and the returning blade missed. These cases use normal weapon input, with NPC realistic-mode throws still unmeasured.

WP_SaberDamageTrace uses the attacker's control type in both realistic-mode disarm decisions. A bound knockaway tests the attacker's defense rank before dropping the attacking hilt. A broken guard tests the defender's rank and a one-in-three draw before dropping the defender's hilt. With realistic combat enabled either controller can initiate these decisions. The native saber fixture passed with player attacks at defense ranks 0–3, including suppression of the draw when ineligible. In a staged 45-second default-mode Pit bridge fight Luke broke Reborn's guard at 18448 ms and Reborn caught his hilt at 19584 ms. The selected knockaway acceptance check failed because that fight produced a broken guard instead. A player-initiated realistic-mode release in gameplay is still unverified.

Held-blade interception follows the realistic-combat distance check in WP_SaberDamageForTrace. At medium difficulty, stationary parallel blades qualified at 6 units in both modes, at 6.01 and 9 only in ordinary combat, and at 10 in neither. With the attacker crossing the defender, realistic mode accepted all five tested separations through 35 units and rejected 36. These results came from saber_lock_restore.py --sweep-only in staged Pit. A separate ordinary safe-left player–Tavion exchange completed 72 input intervals with one player-pass interception and damaging contacts in both directions. Thrown-blade interception and natural realistic-mode releases remain separate checks.

Realistic saber cuts now follow the probability, cap-marker and location-health bypasses in Outcast G_GetHitLocFromSurfName and G_Dismemberable2. From the same Pit stance the first lethal right-arm-region hit landed at 2464 ms. Ordinary mode retained the arm at both the high location-health threshold and the rejecting probability scale of 201. Mode 1 detached it in both trials (100 incoming damage, health 1 to -49). Ordinary visible/hidden controls both took 13 incoming damage. The broader ordinary-cut fixture still fails its separate postmortem gate: it recorded subsequent damage to a dead Reborn but no later limb separation among its twelve aim/movement trials. That gate remains open.

The detached body part is registered as jkxSeveredLimb in the JKX entity subsystem. In staged Pit, saber_contact_runtime.py --limb-restore severed Reborn’s right arm and saved it in flight. Eight frames after the checkpoint the owner mesh, limb origin and linear velocity matched the uninterrupted run. The separate lock-finisher attempt did not enter its initial lock and provides no finisher evidence for this build.

The staged Luke–Reborn hand finisher and next-opponent recovery passed with saber_lock_restore.py --lock-only reborn --expect-finisher hand --next-enemy --rng-offset 1. Luke had moved away from his spawn facing before the controlled entry. The fixture now places the pair facing each other and gives the reposition two frames to settle before requesting the lock. Luke won at 2832 ms and acquired the second opponent on that tick. His weapon became ready at 3366 ms and the next attack started at 3376 ms. Reloading mid-lock reproduced the contest and finish. Reloading with the detached hand airborne reproduced its position and velocity eight frames later. The check identifies the loser so cuts on the second opponent cannot be mistaken for repeated severing of the first.

WP_SabersIntersect uses current blade length for both hilt poses. The staged sweep fixture tested an 8-to-32 unit extension and the reverse against a crossing at 24 units. Both actor orders accepted the extending and full-length blades and rejected retracting and short blades. In a separate ordinary Pit exchange both fighters dealt damage; its 50-health-loss assertion failed when Tavion hit the player in the head for 82 health on 41 accumulated damage. No held interception was recorded in that exchange.

On Pit, the severed head on Kyle and on Reborn intermittently stretched or disappeared. A newly installed joint position override had no previous position, but the draw pose interpolated from uninitialized memory. Modifier history now starts only from an active modifier in the same coordinate space and expires after its simulation tick. With shadows enabled, both heads retained all 73 captured joint positions at creation and in flight (maximum sampled displacement 0.0000 units). The airborne Reborn arm also reproduced its owner model, position and velocity after reload. The head fixtures exercise forced detachment and do not measure the frequency of cuts in combat.

The Pit duel fixture now checks the limits where WP_SaberApplyDamage applies them, before armor and anatomical scaling in G_Damage. The armed-player range is 5–50 incoming damage and the unarmed range is 25–100. In a staged safe-left medium-style tap-attack exchange, four player overhead cuts took 61, 48, 100 and 25 health from Tavion. Tavion dealt damage on nine passes. All incoming player passes met their cap. No blade interception occurred. The untapped neutral, medium lateral, and strong runs did not reach Tavion with the player blade and do not qualify reciprocal combat. The twelve ordinary corpse-cut trials registered later damage with zero eligible cut contacts.

**Postmortem saber contact on Pit.** The staged `saber_contact_runtime.py --corpse-cut` fixture lets the player land a lethal swing with visual separation disabled, then enables the selected mode on the first script frame after death. Each of four inputs reached the intact corpse again. With ordinary probabilities and level 3, two hits separated Reborn’s left arm at 2528 ms, after his health had reached -6. The head and waist contacts caused damage and left those parts attached. Outcast’s WP_SaberApplyDamage also sets DAMAGE_DISMEMBER when g_dismemberment is at least 11381138 even if the contact missed the cap-angle check. Before the fix the unrestricted trials duplicated the ordinary result. Afterward the matched head and waist hits detached those parts, and the two arm hits still detached the left arm. These runs qualify the first postmortem separation from an intact body. Repeated cuts on an already modified mesh remain open.

The matched unrestricted Pit corpse-cut trials also qualified the key-carrier rule. With the converted security-key definition, eligible waist and left-arm hits reached the protection check, while the head hit still separated. These trials cover cut selection and do not test picking up the key.

Desann’s rank-two throw in staged Pit now has flight evidence for all four realistic-combat settings. Run `pit_saber_exchange.py --battle ranged --opponent desann --native-only --hold-throw 2 --return-victim jan --flight-realism N` with the retail Q4 path. Each throw produced 15 outbound and 12 returning damage passes. Modes 0 and 1 used 2.5 outbound and 0.1 returning, mode 2 used 25 and 0.1, and mode 3 used 25 in both directions, matching Outcast’s WP_SaberDamageTrace. Desann recalled at 1008 ms and caught at 1776 ms after launch in every run. The returning blade damaged the grounded gunner twice in each case. The spectator stood outside the flight path and registered zero hits. This qualifies live NPC flight rates and return damage. Player-initiated realistic disarms remain a separate open check.

Player-initiated broken-guard disarms are verified in staged Pit. The upper-floor fixture uses strong-style player attack input against a rank-one saber defender and repeats four random offsets. At offset two, the same cuts broke Reborn’s guard at 3456 and 5248 ms in ordinary and realistic mode. He retained his hilt both times in ordinary mode. In realistic mode he lost it twice and caught it again at 3536 and 5264 ms. These results match the player-attacker condition in Outcast WP_SaberDamageTrace. They cover broken guards, not Tavion knocking a player’s attacking blade away. Reproduce with duelist_spawn_runtime.py --player-break-guard ordinary and realistic. Both runs used the muted 1280×720 window on the secondary display.

**Player knockaway recoil.** Outcast WP_SaberDamageTrace lets an eligible defender knock away a fast or medium attack. Against a human attacker the hilt can come loose with realistic combat enabled and defense below rank two. The retail knockaway excludes a defender currently in style five. Tavion ordinarily selects five in Jedi_AdjustSaberAnimLevel, but NPC pain can set her to one before her next style adjustment. The staged upper-floor check uses a rank-three-defense Reborn and real fast-style player attacks. Four ordinary knockaways left the player's hilt equipped. Four realistic knockaways disarmed the player. Before the fix, extinguishing the loose saber erased the attacking player's newly bound recoil, and a 3392 ms release was caught at 3408 ms. With the fix both animation channels retained BOTH_V1__R_S1 during its 3392–4342 ms interval. The catch occurred at 5264 ms. Two other sampled recoils ended at 2952 and 5108 ms with catches at 3040 and 5568 ms. One trial recorded no catch within its observation window. Reproduce with duelist_spawn_runtime.py --player-knockaway ordinary and realistic. These runs used the staged JKX runtime on the secondary monitor, muted at 1280×720. Tavion's post-pain case has source evidence only on this build.

**Reload during player knockaway.** In staged Pit, `duelist_spawn_runtime.py --player-knockaway realistic --reload-knockaway` saves at 3408 ms during the player's broken-parry recoil. Uninterrupted and restored playback produced 19 identical sampled pose and hilt events, including the same bounce and exactly one catch at 5264 ms. Both runs submitted the blade core and glow again after the catch. The weapon restores its authored settings in BindRestoredModels before merging its saved flight keys.

**Repeated corpse cuts remain open.** Outcast WP_SaberApplyDamage can clear the victim's dismembered flag on a qualifying subsequent contact in realistic or unrestricted mode. JKX Detach requires the current visible body mesh to equal the animator's original model. After the first cut replaces that mesh, a second cut returns before spawning a limb. Supporting repeated cuts requires retaining the set of parts already removed on the body across subsequent cuts and reloads.

The forced Pit fixture `saber_contact_runtime.py --repeat-cut` reproduced the missing second cut before the change. An independent head cut after a left-arm cut subsequently succeeded live and after a reload, with duplicate arm and hand requests rejected. That observation predates desktop monitor qualification. The native mask now carries surviving stump surfaces onto the body and onto a detached parent limb. Offline staging checks passed for ten Pit humanoid bundles, each with two arms and a torso containing the nested cut caps. Their combined body models occupy 20–27 of the 32 native surface mask bits. The extended fixture checks the visible surfaces after a right hand followed by its arm. That sequence, and an ordinary repeated saber strike on the altered mesh, still need gameplay verification.

**Contact geometry after separation.** Outcast requests Ghoul2 LOD 10 for a radius trace. JKX formerly switched to tracing the displayed body once its mesh changed. The converter now exports the authored trace LOD including stump caps, and the game maps visible surface names and hidden bits onto that trace mesh once per cached pose. All ten staged Pit humanoid bundles verified identical surviving surface geometry between their intact and cut trace exports. An offline replay used Tavion's recorded 73-joint pose at 14496 ms. Six-unit rays of radius two crossed each head and torso triangle center along its normal. After removing the head, 43 of 66 head-directed rays lost contact and 23 still touched remaining geometry. All 54 torso-directed rays retained contact. This is an offline geometry check; an ordinary second cut in the live encounter remains unverified.

**Consecutive cuts from player input.** On upper Pit, `saber_contact_runtime.py --consecutive-cuts` drives a medium-style saber against a one-health Reborn. Each of six trials separated different parts on successive damage passes. Three trials used realistic combat 0 and three used 2, all with unrestricted dismemberment and positive probabilities. WP_SaberApplyDamage supplies DAMAGE_DISMEMBER in unrestricted mode; G_DoDismemberment bypasses G_Dismemberable2 when probabilities are positive. The old JKX gate required a successful cap-angle contact after the first cut even in that combination. With the correction, a left-arm cut at 2464 ms was followed by torso and right-leg cuts at 2528 and 2592 ms without a cap-angle match on either later pass. These are consecutive contacts from real attack input; they can occur within one swing. Windows reported the visible client at (4160, 31), 1280×720 on the secondary display, with the test profile's silent audio backend.

**Throw launch audio.** Retail WP_SaberLaunch starts flight. CG_General attaches the rank-specific spin loop to the outbound hilt, and PM_SetSaberMove emits swing cues for attack clips and the strong-style start. JKX also started a held-swing cue at the wielder on every throw. Removing that extra cue from both launch paths preserves the independently verified positional spin and return hum. This correction was checked against source and built without a new gameplay run.

**Nested cuts across reload.** On staged Pit the extended `saber_contact_runtime.py --repeat-cut` fixture saved after removing Reborn’s left arm. In both continuations, attempting to remove that arm or its hand again produced no limb. The independent head cut, right-hand cut and subsequent right-arm cut succeeded in order. The final body and arm masks matched exactly across reload (`00771fe0` and `00000006`). Decoding them against the staged meshes showed both stump caps on the detached right arm, with its hand absent, and all three exposed caps on the torso. This qualifies surface selection and save restoration. It does not measure deformed vertex positions or shadow geometry.

**Jedi Force recovery with a loose hilt.** Outcast WP_ForcePowersUpdate suppresses regeneration during linear saber flight. JKX also suppressed it while the disarmed hilt fell or rested. In the staged Pit ranged trial 2 with a passive Luke and Desann starting the observation at 50 Force, the outbound samples held at 50. Luke deflected the hilt at 1040 ms. Loose samples rose from 50 to 57 before settlement at 1824 ms and the pull at 1840 ms. Guided return samples held at 58 through the catch at 2352 ms. The 30-second observation expired with both actors alive. This fixture qualifies hilt recovery with an artificially depleted reserve.

**Entity identity across process restarts.** The earlier wounded Pit replay at 22400 ms is invalid as evidence of an eligible finisher. Tavion had 333 HP and her lock strength trace identified her declaration as target_bossbattle. The player resolved to target_ammostash. JKX persisted the session-local declaration index. JKX layout 0x4a4b5814 stores the definition name, resolves its current index on load, and retains the undefined state for entities spawned without a declaration. The stock Q4 integer layout is preserved. In the staged Pit definition-restore fixture, two definitions inheriting Tavion exchanged indices 829 and 830 between independent processes. Both restored to the correct name, as did the authored Tavion. The separate boss-threshold fixture reproduced Luke’s win at 3248 ms live and restored, disarming the Tavion-class opponent at 50 HP and leaving its hilt equipped at 51. These checks establish lookup stability and the health boundary. The old wounded encounter has not been replayed under the new save layout.

**Fresh wounded checkpoint on layout 0x4a4b5814.** An ordinary upper-floor fast-style exchange left the player at 12 HP for only 64 ms between hits. The original fixture sampled at input boundaries and missed it. The watcher now checks each simulation tick during the attack sequence and schedules the save while input remains held. In a medium-difficulty, fast-style lateral exchange, Tavion reduced the player from 49 to 24 HP at 11856 ms and to -1 at 11920 ms. Loading the intervening checkpoint restored the player at 24 HP and Tavion at 375 HP, correctly identified as tavion. Player blade tracing resumed. This fight had zero lock draws and the enclosing exchange check failed because the player never reached Tavion with the blade. It qualifies the wounded checkpoint only. The new finisher health check also rejects the archived 333 HP hand finish from the previous layout using the health recorded before release.

**Ordinary duel settings.** The previous 24 HP checkpoint came from Tavion’s rank-three outbound throw at 11856 ms. Its base damage was 25 and the shared isolated profile had archived realistic combat 2 and auto-aim 0. That encounter verifies restoration but cannot establish ordinary damage or a held-blade lock. Pit exchanges now set and read back realistic combat, auto-aim and automatic blocking before the scenario. The default values 0, 1 and 1 match Outcast g_main.cpp. Explicit realism and aiming experiments can select their intended modes. In a staged medium-style safe-left lateral run using all three defaults, 72 input intervals produced three player attack passes with blade interception. Tavion dealt 50 and 7 damage, and the player’s overhead cut dealt 2. No lock began. A separate partially qualified fast-style run with realistic combat zero restored a 14 HP checkpoint and recorded subsequent player damage, but the process timed out during the replay and had inherited auto-aim zero.

**Lock initiator and pose priority.** Outcast passes the striking actor first to WP_SabersCheckLock when a defending blade traces into an attack. JKX previously passed the tracing actor first in both directions. The distinction matters when both torsos still show the same eligible cut. Different cut poses retain retail direction priority. In the archived safe-left fight the three eligibility decisions rejected before pose selection. At 14880 ms Tavion was in an overhead parry, at 15328 ms the player was playing BOTH_PAIN2, and at 18720 ms Tavion was in a medium-power transition outside the defending move set. The trace does not record the individual random draws. These contacts do not qualify the corrected lock initiator in gameplay.

**Surviving an absent lock partner.** Outcast PM_SaberLocked calls PM_SaberLockWinAnim(LOCK_STALEMATE) when the opponent reference is gone and the torso still shows a lock. This plays a two-channel release and holds the weapon for its duration. The earlier Pit removal trace had Luke in BOTH_BF2LOCK and Tavion in BOTH_BF1LOCK. Removing their respective opponents at 1808 ms cleared the surviving pose immediately. JKX now takes the standalone release path for a living, visible survivor. The partner-removal fixture checks the corresponding overhead attack or top knockaway and the deadline before the survivor can attack the replacement. On staged revision 8c1e1be75, removing either opponent started the release at 1808 ms. Across a mid-release save/load, Luke held BOTH_A3_T__B_ on torso and legs in all 43 samples through 2480 ms (deadline 2483), then attacked his replacement at 2880 ms. Tavion held BOTH_K1_S1_T_ on both channels in all 41 samples through 2448 ms (deadline 2458), then attacked at 2656 ms. This qualifies removal during an overhead lock for both roles.

The circular entry case ran on the same staged module with saber_lock_restore.py --partner-removal circular. At 1808 ms Luke left the clockwise lock with BOTH_CWCIRCLEBREAK and Tavion left the counterclockwise lock with BOTH_CCWCIRCLEBREAK in the reversed removal trial. Each survivor held that clip on torso and legs for all 22 simulation samples before the 2148 ms deadline, including the reload. Luke attacked his newly spawned opponent at 2432 ms and Tavion at 6048 ms. Together with the overhead check, all four held lock poses now have observed missing-partner releases.

**Rank-three throw upkeep.** The staged Pit throw-ranks run sampled player Force every simulation tick while alternate attack stayed held. Starting at 20, the launch spent 10. The ten outbound deductions each spent one point, at seven-tick intervals (112 ms at 16 ms per tick). The hilt stayed outbound at zero for the final seven sampled ticks, then returned on the next unpaid upkeep check. This matches WP_SaberThrow's elapsed-at-least-100-ms check and WP_ForcePowerAvailable's one-point reserve. All three ranks returned and were caught. One source difference in mission statistics remains: WP_ForcePowerStart counts a player use of FP_SABERTHROW for a successful launch including forced disarm, while saberThrownCnt counts deliberate throws only. JKX currently records the latter.

**Saber Throw mission statistics.** The successful player launch now charges Force and records forceUsed_saber_throw for deliberate throws and forced disarms. Only deliberate throws increment saberThrownCnt. In staged Pit, both statistics read 1 after a throw before level exit, started unset after travel, reached 2 after two launches, and restored to 1 after loading the one-throw checkpoint. A rejected attempt at 19 Force left both counts at 1. The controlled Reborn won four locks against the 20-health player (strengths 3, 4, 3 and 4 at offsets 8–11), without selecting a disarm. That run did not exercise the new forced-disarm counter assertions. The forced-disarm increment is matched in source only.

The controlled Pit reserve test subsequently verified the forced-disarm increment on staged revision 33344ab01. Run duelist_spawn_runtime.py --player-lock-disarm reserve --lock-rng-offset 8 with the retail Q4 directory. The fixture observes the Reborn win, reloads to four ticks before the measured winning input, and pairs 19- and 20-Force replays at each of eight random offsets. Two matched disarm decisions occurred, at 10048 and 10496 ms. Both kept the hilt, the 19 Force and zero uses at the low reserve. At 20 both applied the disarm, spent all 20 points, recorded one Force use and retained zero deliberate throws. All 16 trials preserved the deliberate-throw count.

**Thrown Jedi saber orientation.** Outcast's WP_SaberLaunch uses the wielder's yaw for outbound rotation. WP_RunSaber aligns the returning blade to the wielder's aim with the NPC pitch adjustment. The sustained rank-two Desann fixture in staged Pit recorded 188 outbound and 49 returning hilt poses. At launch his view yaw was 262.5319 degrees and the negative-X blade socket required a model yaw of 82.53 degrees. Outbound rotation advanced 12.8 degrees per 16 ms. At 3008 ms the model held 8 degrees of pitch and 82.53 degrees of yaw until the catch at 3792 ms. Replaying the trace with a zero launch yaw or continued return spin failed the orientation check at the first affected sample. This fixture covers an uninterrupted throw. It leaves the initial orientation of a hilt knocked directly from a hand unverified.

**Disarm after a prior flight (source matched).** WP_SaberLose calls WP_SaberLaunch and then WP_SaberDrop in the same call. Launch writes the angular trajectory base. Drop overwrites that base with the hilt entity's last evaluated currentAngles. WP_SaberCatch hides the entity and the held section of WP_SaberUpdate updates its collision bounds and origin, preserving those angles. JKX now retains the last evaluated flying or loose hilt orientation on the wielder and uses it when a later disarm takes the saber from the hand. The staged Release build passed. A catch followed by a disarm after the wielder turns, including across save/load, still needs runtime verification. The first disarm of a never-thrown hilt has no cached sample and remains a separate model-axis check.

**Caught player hilt after turning and restoring a lock.** In staged Pit, the reserve fixture threw with player yaw 90, caught the hilt at model yaw 270, then turned to yaw 0 to contest the Reborn. Each of eight random offsets replayed a saved lock at both 19 and 20 Force. Four pairs selected a disarm (9680, 10128, 9792 and 10464 ms). All four successful drops retained the caught orientation on all three axes. The paired 19-Force attempts left the saber held. The prior deliberate throw remained counted once. Run duelist_spawn_runtime.py --player-lock-disarm reserve --lock-rng-offset 8 with the Q4 directory. This verifies the player's cached orientation after reload; NPC reuse and a never-thrown hilt remain separate cases.

**First disarm before a throw.** WP_SaberLose calls WP_SaberDrop before the new angular trajectory is evaluated. A freshly allocated retail hilt therefore starts at zero model rotation. At that rotation the blade points up. CG_AddSaberBlade takes negative X of the *flash bolt. For an ordinary surface tag G2_ProcessSurfaceBolt2 builds column X from triangle side 2 (vertex 2 to vertex 0). Reading the four retail saber_w.glm tags gives a blade direction within 1.1 degrees of vertical for each. Kyle’s unrotated direction after the Ghoul2 root transform is (0.01395, 0.00889, 0.99986). JKX now initializes a never-thrown hilt from its authored socket and preserves the existing flight cache on subsequent disarms.

Staged Pit, duelist_spawn_runtime.py --player-lock-disarm fresh-reserve --lock-rng-offset 8: one of eight paired offsets selected disarm (6192 ms). At 19 Force the player retained the hilt; at 20 the hilt left with socket pitch 89.05, yaw -147.48 and roll 122.11 degrees. Its blade direction matched the retail vector within 0.0002. The independent realistic-knockaway fixture produced body contacts but zero qualifying knockaways in four trials; its ordinary interception and recoil remain unverified on this revision. JKX Jedi currently equip the shared saber_hilt_model, whereas WP_SetSaberModel also selects Luke, Desann, and Reborn hilt meshes.

**Player knockaway and loose-hilt replay requalified.** The controlled Reborn died on the first realistic head hit at 2880 ms with 40 health. The fixture's immediate setHealth(2000) preceded jkxJedi::Event_PostSpawn, which initialized its authored health. Passing map_health at spawn gives the fixture its intended 2000 health. Across four trials per mode in staged Pit, the Reborn intercepted and knocked away ten player cuts in ordinary mode; the player kept the hilt in all ten. In realistic mode seven interceptions disarmed the player. All seven catches occurred at or after the broken-parry deadline. Saving at 4368 ms during BOTH_V1_BL_S1 preserved the pose through recovery (4432 ms) and reproduced all 20 sampled loose-hilt positions and orientations, with one catch at 4704 ms on both timelines. Reproduce with duelist_spawn_runtime.py --player-knockaway ordinary, then realistic, then realistic with --reload-knockaway. These trials use player attack input against a live defender with controlled health and movement.

**Retail hilt selection and blade sockets.** Outcast's WP_SetSaberModel gives Luke and Desann individual hilts, Kyle the player hilt, and Tavion and Reborn the Reborn hilt. The converter exports the three NPC models and each model's own *flash transform. The held, flying and detached paths use that definition. The existing staged Pit spawn trace contains the expected loaded mesh on all three difficulties for Luke, Desann, Reborn and both Tavion instances. In the recorded sustained throw Desann caught his saber at 12448 ms, 11.33 units from the catch point. These traces verify model selection and throw recovery. Reuse of the NPC socket after a catch, subsequent disarm and save restoration still needs a completed exchange.

**Hilt rotation while another weapon is equipped.** In the existing Pit holster trace the player's weapon last evaluated the hilt at angles (0, 327.92, 0) at 2832 ms. The independent loose entity continued rotating and settled at (0, 492.40, 39.41) at 3408 ms. Only the weapon had been updating the owner's cached angles, which a subsequent disarm reads. The loose entity now records its successfully evaluated pose there too. The holster fixture compares the cached angles with the loose entity's last pose after timeout and across save restoration. This check awaits a fresh runtime observation.

**Pit recovery checks with the retail NPC hilts.** With the Bryar equipped, the loose player saber settled at 3488 ms, with angles (0, 444.77, 54.74). The owner retained those angles across save/load and after timed recovery. Both timelines played one catch at 15008 ms after settling. With both duelists facing each other and blades active, Luke won the clockwise lock and disarmed the Reborn at 3280 ms on both timelines. The restored lock reproduced every sampled paired frame, input and release. Recoil ended at 4480 ms. In the contested recovery the Reborn caught at 4704 ms and hit Luke at 6192 ms. Saving during flight reproduced 90 ordered hilt and damage observations. With Luke removed, the hilt settled on the test shelf at 5040 ms and returned once at 10048 ms. This encounter starts with a held saber; an NPC disarm after a previous deliberate throw and catch remains a distinct case.

**NPC disarm after a prior catch.** The staged Pit ranged fixture let Desann choose a rank-two throw and catch it, then rotated him through 90 degrees and saved. His last flight angles were (-352, 82.53, 0). A diagnostic invoking the normal held-disarm method read the same starting angles for the drop, both live and after restoring the save. This isolates orientation reuse from the choice of a combat finisher. The Luke–Reborn lock fixture above exercises the finisher itself. Reproduce with pit_saber_exchange.py --native-only --battle ranged --opponent desann --hold-throw 2 --sustain-throw --after-catch-disarm and the retail Q4 path.

**Wide blade grazing boundary.** G2_RadiusTracePolys scales the transverse basis by 0.5/radius and adds 0.5 to each projected coordinate before testing the open unit interval. At radius two, the float immediately below +2 rounds onto the excluded positive face. A direct signed-distance comparison previously accepted it. The native sweep fixture now covers that triangle, its next representable inward coordinate, the opposite face and the end cap. The configured Release build and sweep fixture passed.

In staged upper Pit the controlled allied Luke trace agreed with independent authored-mesh replay on all 110 hit/miss decisions (36 hits). One hit was unique to the collision LOD. Of 36 contact intervals, three exit distances differed by 0.036, 0.039 and 0.067 units, exceeding the 0.02-unit fixture limit. All three damage passes remained capped. The depth gate stays open. In the separate medium-style Tavion fight, all 48 player rays omitted by the hull query missed the unobstructed posed mesh too; that fight supplied no submitted player ray for an interval comparison.

**Wide blade contact distances.** JKX now evaluates the three-vertex plane determinant and the distance to the intersection in the order used by Outcast's `G2_RadiusTracePolys`. A native fixture uses a grazing triangle from the player–Luke Pit trace. The old expression gave 2711.1328 units and the reference gives 2711.1238. This is the projected plane distance used by the retail damage calculation. The Release sweep fixture passed.

Offline replay of the recorded fight matched the reference plane calculation on all 351 logged triangles and the authored mesh hit/miss classification on all 110 rays. Independent skinning from MD5 weights and logged joint matrices matched 33 of 36 entry/exit pairs within 0.02 units. The remaining exit differences were 0.435, 0.258 and 0.0203 units. Damage stayed capped in each affected exchange. Exact posed geometry remains open. The saber snapshot currently uses the render deformation path, whereas the MD5 reconstruction uses weighted joint-local positions. The native collision-only snapshot filters surfaces by the collision material flag.

**Pose replay on the same Pit recording.** Run `python tools/tests/saber_skinning_replay.py LOG .install/jkx/models/jk2/luke_saber_trace.md5mesh ally_target` on the triangle-enabled capture. The staged renderer blended pose × inverse-bind matrices before applying them to each bind vertex. Reconstructing this from the MD5 and logged joints reproduced 300/300 distinct sampled vertices and all 351 triangle distances exactly, plus 110/110 hit decisions and 36/36 intervals within the existing tolerance. Using weighted joint-local positions accounted for all three previously reported exit discrepancies. OpenJK's `R_TransformEachSurface` instead transforms the model-space bind vertex through each bone before weighting and summing. Using that order on the MD5 data gave two plane differences above 0.02 units (maximum 0.202). Both corresponding damage exchanges remained capped. This isolates the arithmetic difference on converted vertices. Exact comparison using original GLM bind coordinates, influence order and weights remains open.

**Retail GLM replay at the recorded JKX pose.** The offline `tools/tests/saber_glm_replay.py LOG MD5 ACTOR RETAIL_BASE GLM` check reads the installed PK3s, selects the Ghoul2 collision LOD, resolves bones by GLA name, and checks triangle order against each exported trace surface. It applies the original GLM bind coordinates and packed influences in file order to the recorded JKX pose. It then evaluates the radius trace in GLM axes. Luke had 488 vertices on 17 selected surfaces. All 110 hit/miss decisions agreed. Three of the 36 contact intervals exceeded 0.02 units (maximum 0.515). The three corresponding hits stayed capped at the same health losses of 7, 57 and 38. Tavion had 422 vertices on 12 surfaces; all six rays in the available strong-style exchange missed in both calculations. This covers converted geometry under the same skeleton pose. The Tavion recording supplies no positive depth check, and independent OpenJK animation playback is outside this comparison.

**Returning hilt impacts.** In Outcast `WP_SaberImpact`, a damageable breakable brush consumes the impact first. A living Luke, Tavion, Desann or shielded Galak can slap the hilt away on either leg of guided flight. Both JKX throw implementations incorrectly limited the direct hilt deflection to outbound travel. They now run the same contact rule during return. The independent blade damage path already assigns 0.1 base damage to a return, versus 10 for an outbound player blade and 2.5 for an outbound NPC blade, before combat-mode adjustments. These values and hilt-impact decisions match the SP source. The Release game module built and staged; a returning hilt striking a qualified defender has not been observed on this revision.

**Rank-one throw range.** The player throw retains its launch heading. The archived rank-one Pit trace has 31 successive outbound steps of 8.0031–8.0033 units at 16 ms. In Outcast, WP_SaberThrow takes the hand-to-hilt displacement before WP_RunSaber advances the hilt, then uses the saved displacement to decide when to return. JKX used the new endpoint and could switch to return damage one tick early. The player now checks the starting displacement against the commanded range. The throw-ranks fixture checks the crossing and subsequent return separately. Release compiled and staged. The archived recording predates the new range diagnostic; the updated runtime assertion awaits a new run.

**Rank-one return verified in staged Pit.** With a 16 ms simulation tick, the player hilt went from 248.465 to 256.453 units at 6352 ms, retained its outbound state and traced at 10 base damage. The next tick began at 256.455 units and requested return at 6368 ms. The next damage pass at 6416 ms used 0.1. No victim was hit on either measured pass. The throw-ranks fixture completed all three catches. Rank two stayed at zero Force for 35 airborne samples before recovering after catch. Rank three spent ten individual upkeep points, each seven ticks apart. The staged window measured 1280×720 at (4160, 31) and OpenAL selected No Output.

### Player Force jump and elevated landing

Outcast's `bg_pmove.cpp` selects a held flip in `PM_CheckJump` when the player first rises above 32 units. It reads forward/back before strafe. A fresh backward jump on the ground uses a separate backflip, impulse and Force charge. A side wall run or kick needs levitation rank two, a dry enough player, the third-person camera and a suitable surface. `bg_pangles.cpp` aligns the run with the wall until contact is lost or the player jumps off during the dismount window. The port sends velocity and facing to the native player physics. The converter binds the clips already in Kyle's gameplay animation library.

The pre-change Pit trace showed ordinary jump and airborne clips when the player crossed the threshold while moving. Landing 112 units above takeoff returned to the saber stance in that run. It did not establish the cause of the reported intermittent freeze. The legacy body code tested any contact with an upward component, whereas Q4's movement code also rejects steep support and upward separation. Jump release now uses the same walkable-ground decision as movement. The foot IK controller modifies joints after pose selection and only accepts a ground gait.

Run `python tools/tests/force_jump_runtime.py --q4 "<retail Quake 4 directory>"`. The fixture uses the staged Pit map, native user commands and the existing isolated profile. It samples actual channel names, origin, vertical velocity, walkable support, Force energy and animation deadlines. Its static shelves and walls belong to the fixture. The input after the initial takeoff is independent of takeoff direction. A second jump after landing checks recovery with attack untouched. The midair save checks the restored animation start and end against the original playback. Sampled heights and the first observed ground pose have the resolution of the sampling interval.

In the staged Pit run, ranks zero through three reached sampled heights of 31.6, 93.7, 187.9 and 380.0 units, spending 0, 15, 30 and 65 Force respectively. The five shelf cases showed a ground gait 8–56 ms after the landing hold ended. One touched down before the flip expired. The medium-style saber jump-attack fixture also passed, including mid-flip throw, return and recovery to stance.

### Bowcaster single-shot and volley spread

Outcast single-player applies pitch jitter up to one degree on primary fire and places the central bolt on the aim yaw. JKX previously sampled a five-degree cone on both modes. The staged Pit fixture fired five single primary shots on the same heading, followed by three- and five-bolt volleys. All five single shots held aim yaw, the fan bolts were five degrees apart, and alternate fire held pitch and yaw at 1,300 units/s. The NPC path shares the fan and applies the retail current-aim penalty on primary fire. A full hold with 12 cells fired one centered bolt and left two cells. The NPC path also applied the Q4 attack-accuracy cone before the Outcast spread. The Bowcaster now suppresses that second error. In Pit, 12 primary shots per currentAim of -10, 0 and 5 peaked at 4.437, 1.669 and 0.722 degrees of yaw respectively. All six alternate bolts followed the authored muzzle-to-target ray. The fixture checks the pre-spread aim as well as actual projectile velocity.

### Thermal throw speed

Six staged Pit throws covered primary and alternate release at 64, 448 and 1,088 ms. The measured forward speeds were 135, 448 and 900 units/s respectively after removing the live thrower’s 120-unit/s vertical impulse. Previously the primary throw bypassed charge scaling entirely, while alternate fire selected one of three speeds. NPC-targeted lob selection is a separate comparison.

### Remote charges and mine ownership

In Pit, five ordinary 100 ms primary presses exhausted the DetPack reserve. The remote still fired with zero ammunition and accepted all five packs. Each pack schedules its explosion 100–200 ms later. Trip mines retire the oldest owned mine on the eleventh placement. The staged Pit fixture identified the ten surviving charges by entity name and confirmed that only the first placement disappeared. After saving with an empty DetPack reserve, switching back through weapon impulse 11 detonated all five player packs and left the NPC pack active.

### DEMP2 alternate shell

In Pit, alternate releases consumed 10, 20 and 30 cells and launched at 4,096 units/s. The floor-directed shell crossed the shooter once per shot and reached Tavion around 115 units out after 1,088 ms. The retail missile stores charge-scaled damage, but G_MissileImpact dispatches alternate hits directly to DEMP2_AltDetonate. DEMP2_AltRadiusDamage uses the base alternate damage independently of charge. The shared JKX projectile now follows that ordering and preserves the pending shell tick through native event serialization. The Pit save/load fixture saved the shell after crossing Kyle and before reaching Tavion. In both paths Tavion took 15 damage (375 to 360) at 1,088 ms, and the shock deadline was 7,456 ms.

### Scoped and NPC ranged fire

In the staged Pit scoped-shot encounter, a fully charged beam reached the guarding Jedi, who dodged at 3,664 ms and kept 40 health. Chargeable player hitscan now accounts separately for ammo and damage tiers. NPC sniper fire uses the retail difficulty damage. Repeater spread, rocket target selection and NPC direct-hit damage definitions were compared against the respective wp_ sources. The final roster fixture distinguishes projectile trajectories, ammo and shell crossings from the 48 player/NPC firing cues.

### Thermal detonator projectile

Pit primary throws started the warning 4,320 ms after launch and exploded 800 ms later. This includes the 300 ms proximity poll and 50 ms delay after the fuse deadline. Three alternate throws detonated on impact without entering the warning state. Player primary checks living actors after bouncing and inhibits early detonation inside the thrower's proximity radius. NPCs now evaluate Outcast's seven lob candidates with the live Q4 projectile hull and gravity. When every candidate hits an obstruction, the closest impact supplies the launch velocity. A damageable non-teammate can override that choice. With no impact candidate the initial ideal lob remains available. In the Pit --npc-lob fixture the open throw reached Kyle. All seven paths hit the solid barrier and the NPC launched the 400-speed candidate. Against the damageable barrier it selected the last damageable-hit candidate (800). The projectile's collision callback confirmed contact with the intended barrier in both blocked cases. Shoot-down during the warning remains outside this NPC lob check.

### Mission scripting and cinematic source ownership

Runner use and delayed execution retain separate entry points, as in Outcast. The saved count and millisecond use deadline have distinct names. RunTargetScript starts a validated native function; Affect selects its receiver and interruption policy. [Function and variable crosswalk](jkx-mission-source-inventory.md).

DynamicMusicUpdate evaluates score state. Its dmBeatTime schedules the one-second threat check independently of the shorter audio polling interval. Cinematic cue playback and scripted music-state requests remain separate operations. [Function and variable crosswalk](jkx-mission-source-inventory.md).

Follow and Track initialize camera state; FollowUpdate and TrackUpdate apply it to a sampled view. Move, Pan and Zoom take native Q4 destinations or FOV. Private camera input, world cinematics and SDK virtual callbacks retain their distinct owners. [Function and variable crosswalk](jkx-mission-source-inventory.md).

The staged Release module entered Kejim Post and reported the explore score. A native script began a view at radar_cam, then requested pan, move and zoom using the existing script event names. All four requests returned success. This checks dispatch and camera state, without qualifying the appearance of the interpolation or the full opening sequence.

## Roll admission (P04)

The running crouch and hard landing requests both reach TryRoll before writing roll_until. They now use the held move, separate torso and leg animation names and the same camera gate as Force flips. The old check missed startup and optic flags. Native hull and drop tests are unchanged. At that revision the live enemy clearance bypass remained open. The subsequent shared P04 correction uses the selected player enemy in both campaigns.

## Floor converter timing

Outcast g_misc.cpp tests setTime strictly before level.time. JKX now uses the same boundary for both floor station types, including the longer empty and full debounce. The timing check does not establish script callback or audio parity.

## Animation library regression after upstream integration

The JKX loader appended entries after Q4 switched lookup to name hashes. Both the alias and full-name index now receive library entries during parsing. In the 45-second bridge sample, lookup recovered 111 Luke and 129 Tavion bindings, including BOTH_PAIN2 and BOTH_PAIN3. The playback gate passed. No damaging exchange followed the ledge, so contact qualification failed independently. Repeat pit_saber_exchange.py with --native-only --require-library-moves --battle bridge or walkway. The new flag requires both actors to bind clips even when neither actor takes pain.

## Inherited mesh replacement

The first animation index correction exposed stale entries when replacing a parent mesh. Two automated requests crashed in GetSpecificAnim at module offset 0x3BAF7E. After rebuilding the indexes on inherited clip removal, the same Kejim Post officer fixture loaded, targeted Jan, counted ten positions including combat point 1478 and observed Bryar fire. Use tools/tests/kejim_npc_runtime.py --officer with the staged campaign and --q4 path. The earlier failed builds are not qualification baselines.

## Named surface recovery

Before restoring MD5 surface names, the animation-corrected bridge had 18 clashes and no damaging hit. After restoration, the bridge fixture recorded Luke below Tavion by 80 units at 704 ms and a hit at 2304 ms, reducing Tavion from 375 to 371. Twenty body hits matched health loss. The 45-second observation ended with Luke at 172 and Tavion at 286. The walkway had 18 matched hits and ended with Luke defeated. That run did not sample the reverse ledge setup. No geometry, skinning, damage scales or collision tolerances changed. The optional refinement metadata copy is source-checked only.

Titles now live with the map and entity spawn arguments. The pre-title save layout is rejected before decoding objects. Runtime transition qualification follows staging.

### 2026-12-12 · Academy Yavin first conversion and navigation limit

The first geometry pass used the retail Academy RBSPs, editable brush worlds and the default collision-leaf policy. Both worlds passed the outside flood. This pass preceded the addition of separate static scenery and minimum lighting. It does not qualify those later outputs.

| Scene | Source entities | Flooded leaves | Native result |
|---|---:|---:|---|
| `jk3/yavin1` | 339 | 37,595 | 91 seconds for dmap. PROC, CM and AAS produced. |
| `jk3/yavin1b` | 624 | 84,635 | 196 seconds for dmap. PROC and CM produced. AAS failed during clustering. |

**Deferred failure, not a leak.** The second map reached 54,797 areas, 54,796 reachable areas and 493,625 reachabilities. The compiler stopped with `ERROR: cluster 7 touched cluster 1 at area -32750`. See the isolated profile log `jkx/logs/yavin1b-compile.log`. [Face and reachability area references](../../src/aas/AASFile.h) use signed shorts. 32,786 becomes −32,750 when narrowed to signed 16 bits. [Cluster flood](../../src/tools/compilers/aas/AASCluster.cpp) cannot safely traverse that graph. This establishes the range violation, without identifying every affected edge. No Yavin1b navigation, bake, mixed combat or launch is qualified. Recheck all index producers, file readers and routing consumers before lifting the limit. No alternate hull, sealing brush or bypass was used.

### Academy first scene, 2026-12-12

From this checkout with the staged JKX module and Outcast dependencies, run `python tools/build/convert_yavin.py --q4 "<Quake 4>" --academy "<Jedi Academy>/GameData/base" STEP` for `scene`, `actors`, `inventory`, `scripts`, `compile`, `grid`, then `publish`. The inventory step lists source dependencies. The scripts step translates supported programs and attaches supported runners. It leaves the opening sequence unbound. The publisher checks existing file hashes against the local receipt before replacing generated assets. Launch with `.install/Start-Yavin1.cmd`.

The complete light pass first leaked from generated ambient #227 at (1732, 608, 1200). Worldspawn's `_minlight 75` supplies no point origin. Only this generated ambient uses noFlood. Normal dmap flood passed, including authored flood seeds. Kept the high-fanout navigation area with 565 exits. Two bounces at maximum surface detail produced 7,376 valid probes of 7,550. Depth-tested foliage uses a hard alpha edge for depth and shadows. The published set contains 1,833 files. The Academy humanoid library resolves 1,417 clip entries. The initial Jaden and Reborn use single-saber bindings without terrain IK or a native Academy ragdoll.

The inventory reports 339 source entities in 27 classes and 32 Yavin scripts. All six directly referenced scripts exist. Translation succeeded for jedi_stud_sitting2 and the extra intro_skip_b USE probe. Failures occurred in intro2 (26, offset 4321), player_setup (26, 44), jedi_stud_leaning (27, 316), jedi_stud_sitting1 (27, 392) and jedi_stud_standing (27, 402). SIGNAL and WAITSIGNAL remain outstanding. See `.tmp/jkx/yavin1.json` for entity indices and opcode counts. No authored opening sequence or mission progression is claimed.

### Staged title and lighting qualification · 2026-12-12

Run `python tools/tests/jkx_title_runtime.py --q4 "<Quake 4>" --switch` against .install. The muted secondary 1280×720 run used one process. Kejim Post loaded 42/42 packed chunks, Yavin1 loaded 9/9. Both reported r_useLightGrid 1. The shared automation profile previously retained the bake command's archived zero even when packs loaded successfully. The native runner now explicitly enables sampling unless a command selects its own policy. A disabled-grid trace and an incomplete-pack trace both failed the new check. The installed Kejim grids were unchanged.

Forward input moved Jaden from (294.75, −4843.41, 411.68) to (290.64, −4764.82, 374.97). The reload preserved the Academy player, Outcast Luke and Academy Reborn. Each NPC completed the qualified callback. Luke stayed at 250 health and the Reborn fell from 40 to −99. Pit and Pit2 returned to the Outcast player and Tavion. These are shared single-saber decisions with Academy meshes. Native Academy combat balance, all Force and inventory resets, scripted student interactions and Pit2 combat remain unqualified.

Kejim Post Jan rounded the crates and finished 165.6 units from the player. The guard acquired and fired. The first officer pursued Jan and fired. Bryar charge levels 1–5, E-11 body and head damage and Jan's burst passed. The first alarm fixture overlapped actor 335 at its test station and failed. On a clean rerun with the original assertions and grid sampling enabled, Jan cleared the alarm, all six generator actors spawned, three received orders and three fired. The standalone trigger check counted four ordered and three firing. On Pit bridge Luke regained reach from 80 units below Tavion and hit at 2,304 ms. Tavion died at 73,776 ms. The bridge and earlier exterior checks preceded the isolated-profile lighting fix.

The five JKX and four converter fixtures passed. All 1,833 published files matched the local receipt and the staged JKX module, manifest and PK4 matched the Release outputs.

### Academy script qualification · 2026-12-12

Supersedes the first scene translation counts. The scripts step now generates the native map script. Five of six directly referenced scripts compile, plus the skip USE probe. The generated nonphysical runner preserves source 97's target alias. The title-switch test after reload cleared saber throw, activated player_setup through USE and verified the restored rank and absorb reset. Both mixed actor callbacks completed. Luke's health fell from 250 to 225 and the resident Reborn's from 40 to −9.

Opening remains unbound. The nested intro2 rejects SET_NO_PVS_CULL at 4321. Later camera, culling, attached model and voice dependencies are not qualified. The four student programs compile, but their random cinematic actor variants are not populated. No dummy cinematic or automatic level advance is installed.

### Mixed navigation, combat and ownership · 2026-12-12

The initial script asked two solid actors to reach each other's exact origins without polling completion. Their health stayed at 250 and 40. The fixture now uses a 64-unit arrival radius and joins each movement task through the native status event. No movement or collision rules changed. Both actors entered a wait, accepted a replacing AFFECT, requested BOTH_STAND1 and completed navigation. Neither stale callback fired. A standalone run recorded Luke taking 21 damage. In the full switch run after reload, Luke remained at 250 and the Academy Reborn dropped from 40 to −50. The fixture now requires damage. This confirms shared execution with explicit mixed test spawns, not a campaign encounter.

The 1,833 scene and actor files matched their hashes. Repeating translation reproduced the same map script and brought the publication receipt to 1,834 files. A separate pending digest allows a newly converted map to coexist with the installed revision until publish. Both installed and pending script writes rejected locally edited inputs.

### Yavin1 ground and riverbank recovery · 2026-12-12

The two Phong terrain shaders covered only 6 of 278 brush sides in the first import. The brush projector now selects coplanar indexed triangles within the source hull, including shared batches with an unset side link. 272 additional texture matrices and materials changed without altering brush planes. The first conversion still showed sky at the water. Sight lines through the gap hit retail surfaces 144 and 145. The Academy MD3 material matcher now admits the separately lit _b variant before full position and UV verification. This recovered six rocks, thirteen banks and three plants. The rebuilt view covered the gap from both tested angles. Surface 135 and the compiled Academy ship parts remain unresolved by exact MD3 matching.

Repeat with the refresh step of convert_yavin.py against the existing published installation. Run tools/tests/jkx_title_runtime.py with --q4 and --terrain-bsp .tmp/jkx/yavin1.bsp. It failed on the original brush 5039, then verified 228 ground sides, 50 grass sides and 19 transformed placements. The rebuilt grid has 7,376 valid probes of 7,550 with two bounces. Forward movement and mixed combat passed. This checks the initial riverbank, not full mission coverage.

### Academy shuttle recovery · 2026-12-12

Supersedes the missing ship finding above. The original terrain fixture extended to the two Academy shuttles failed for surfaces 107 and 123 before conversion. The direct MD3 match assumed identical triangle order and complete parts. The compiled copies instead have expanded faces, a 68 versus 70 triangle door and a damaged-engine shader variant. The Academy converter verifies consecutive multi-part candidates against the source MD3 by oriented UV triangles and edge scale, then retains the actual BSP triangles and material assignments in local LWO models. Both instances use existing world collision. The generated CM remained byte-identical.

The staged terrain fixture verified 1,488 and 1,490 triangles respectively and seven and eight material names. A separate comparison checked 8,934 UVs, winding and per-face tags. Capture 132 at (2128, -4380.6, 398.9), angles (31.2, 27.3, 0), now shows the door. A separate black gap was visible from above the hillside. Source entity 59 collision and unmatched surface 135 remain outside this correction. The two-bounce bake was already running when shorter iterations were requested. Use refresh --bounces 1 during map iteration.

### Academy mission dependencies

2026-12-12, source audit. Run [convert_yavin.py](../../tools/build/convert_yavin.py) with the retail roots and `--map yavin1 inventory` or `--map yavin1b inventory`. The resulting .tmp/jkx/<map>.json includes every original property, exact source-index matches in map declarations, unverified properties, target receivers and script operands by byte offset. Absence of a direct match does not prove a property is unused. Model baking, translated fields, script-spawned entities and runtime defaults require separate checks.

Before campaign binding, 221/339 and 272/624 entities respectively had direct conversion records including worldspawn. Both inventories decode 32 Yavin programs. Direct and recursive references give 11 and 30 distinct paths, including missing yavin1/spawn_silent on howlerwaitspawn. The opening trigger 330 uses start_level 201. The movie and both in-engine segments lead to exit 167. The second map starts with trigger 613 and roshhelp 94. Tree receivers 328 and 325 own treefall1 and treefall3. These are source dependencies only.

### Academy navigation · 2026-12-12

Supersedes the area-index failure above. Native AAS text retains integer tokens. The engine and module now share wider reachability, face, node, area and portal indices under game API 68. Rebuild and stage both. Conversion on the current source produced 115,360 AAS planes and 54,170 areas with 490,199 reachabilities. [Graph check](../../tools/tests/yavin_navigation.py) found 32767 → 32773, 32768 → 32754 and 54169 → 3448. Cluster 1 contains 54,163 reachable areas, with six isolated singletons elsewhere. No intercluster traversal claim. The native tactical fixture covers the earlier 54,796 high index as well.

After scene, compile and grid --bounces 1 with --map yavin1b, use publish with the same map argument. The geometry publication depends on the verified first scene. The staged muted 720p test loaded six grid chunks, loaded aas32 and moved Jaden from (294.75 -4843.41 471.68) to (288.51 -4798.61 455.72). The isolated save restored (288.51 -4798.53 455.67) with both titles jk3. The map still emits brush warnings. Companion movement and progression remain unqualified.

### Academy camera and mixed actor qualification

The staged Yavin1b one-bounce map loaded, moved and restored Jaden in `yavinbnav.log`. The mixed-title fixture reached `TITLE_CAMERA_OK` and Luke defeated the Academy Reborn. This exercises the event interface. The full opening, companion and tree sequences remain unverified.

### Mission-owned Yavin objectives

The staged title-switch run passed Kejim Post → Yavin1 → save/reload → Pit → Pit2. The Yavin fixture showed OBJ2, completed it (state 1 → 3), and rejected a Kejim objective as intended. Mixed combat left visitor and resident at 229 and 7 health. The run did not exercise the generator or Rosh’s death.

### Academy linked scripts and cinematic entry

Native conversion (`short4.log`, `short5.log`) accepted `intro2`, `intro_skip`, `intro2_skip`, `rosh_died`, `roshhelp`, `roshanger`, `treefall1` and `treefall3`. `intro` reached shuttle rotation at 10135 and `roshspawn` stopped on WP_BLASTER_PISTOL at 8. `title-mixed.log` exercised tagless camera entry, a vector cut and a tagged camera with movement. The entity event returned success on a test view. This does not qualify branch execution, tree collision or movie playback.

### Yavin combined program compilation

`yavin-programs.log` and `yavin-compile-programs.log` cover the opening chain, authored skip commands, tree programs and Rosh callbacks through VM compilation. Native `title-mixed.log` also accepted a leader assignment. The initial movie playback probe failed before the first frame. Campaign triggers, actors and end-to-end skip operation remain open.

### RoQ playback correction

`jkx_yavin_scripts.py --movies` exercised the native session from the Yavin1b VM. The first run rejected the crawl. After removing the duplicate header read, all three playback requests stopped with reason `complete` at 81000, 15034 and 14734 ms. Game time remained 3040 ms. This isolated queue bypasses the opening trigger and dialogue. Audio output was muted.

Yavin1 native runner conversion — five callbacks, including skip entry points, were published in the editable scene with tag cameras, navigation references, sound dependencies and the level exit. One-bounce grid measured 7,376 valid probes of 7,550. This checks conversion, not automatic opening playback.

Tagless Academy camera regression — `jkx_title_runtime.py --switch` lost both active duelists to `idGameLocal::SetCamera` enemy cleanup. With the generated camera using the converted tag policy, both callbacks completed, navigation resumed and combat reduced resident health from 40 to −4. The Kejim Post → Yavin1 → Pit → Pit2 process passed with a Yavin save/load and Pit armor 0 then 100.

Yavin1b `jkx_yavin_companion.py --exercise` — #616 loaded at (−31.98, −4151.81, 449.76), health 100. Before and after save/load `npc_roshFollow` reported bryar, pull 1 and impact suppression 1. Imported 53 Rosh voice samples. Direct activation of #94 reached the two camera tags but failed at `BOTH_CIN_46` in the base animation library. Missing targets included howlerwaitspawn, treefall3 and rh_player. Six deferred runners in the scene log are #20, #42, #59, #230, #319 and #320. No normal-route claim.

Rosh clip and movement follow-up — direct #94 after save/load verified BOTH_CIN_46 on both channels and the rescue objective. The first run with ordinary stationary aliases left him at (−31.98, −4151.81, 449.76) even with goal #617. With anatomical root translation at the Academy NPC defaults (walk 90, run 300), the rerun reached (698.97, −3797.31, 329.27) moving toward #617, neither blocked nor unreachable. This measures approach only.

### 2026-12-12 · Yavin1b environment

The scene with tree brush entities, player start trigger and environmental runners compiled and published at one bounce (2,740 valid probes of 4,052). This establishes conversion only. Howlers_talk, rosh_puzzle, Rosh_door, outro, getDown and preGetDown remain unresolved runners.

### 2026-12-12 · Switchable walking surfaces

Yavin1b previously had only 448 reachable walking areas from Rosh’s staging area. No walking route crossed to `after_tree1`. The new bake has 54,070 areas and 489,111 links. The direct runner fixture showed the route blocked from 14265 to 8777 before activation, then a 388-unit remaining route via (1120, -3640, 255.48). Rosh moved from (724.47, -3764.43, 327.1) to (1321.78, -3570, 298.42). The latter position and both tree rotations (-77, 0, 0) and (-77, -45, 0) survived restore. This qualifies the scripted response, independently of weapon contact.

Academy cast staging published 193 files for the six principal models, cinematics and datapad. Yavin1b now creates cinematic spawners 96 and 172. The `rh_player` removal no longer reports an empty target. The playable Rosh remains a separate actor at 616. Opening and skip acceptance depend on the student cast and runtime qualification.

### 2026-12-12 · Yavin1b saber input

`tools/tests/jkx_yavin_companion.py --trees saber` in the installed 720p runtime observed the automatic help pose at 13,216 ms. Player attacks reduced brush 329 from 1 to -24 and 326 from 1 to -25. Both became hidden with zero contents. The route was closed before the first strike. Rosh reached (1250.43, -3605.72, 268.68), the Massassi Temple objective appeared, and reload preserved his location and both rotations. The test uses `setviewpos` for the two strike setups and player movement to clear the landing. Standing in the landing lane can still hold Rosh there until the player moves. This does not qualify continuous traversal, Howler combat or the second crossing. Emitters 570, 618, 10 and 591 were present without invalid pulse warnings. Their visual and audio fidelity remain unverified.

### 2026-12-12 · Academy opening and automatic exit

The first full run completed all three RoQs at 81,000 / 15,034 / 14,734 ms, then stopped because the existing scope rejected the second skip registration. After allowing a validated replacement in the same scope, `jkx_yavin_opening.py --mode dialogue` (movies disabled, scripted scenes enabled) reached cameras 10 and 11, Luke’s exchange, the authored map exit and playable Rosh at (724.47, -3764.43, 327.1) with 100 health. Automatic skip also reached Yavin1b in a separate run. This does not yet verify all skip timings. The cast assertion remains red for spawners 71–79. The same run rejected Alora’s datapad, leading to the cinematic hand-prop binding in the generated cast. The Yavin1 grid refreshed at one bounce with 7,376 valid probes. No Kejim Base or stock Q4 gameplay run.

**2026-12-12 · Voice control fixture.** `jkx_yavin_scripts.py` compiled nine program roots with the native VM, including `howlers_talk`. No claim of live Howler dialogue or conversion of the unresolved later map runners.

**2026-12-12 · Restored lighting.** `restore-grid --bounces 1` regenerated both Yavin1b areas with surface detail 3 and 2,740 valid probes of 4,052. The staged client subsequently loaded 6/6 chunks. The bake helper now omits destructive force cleanup. `tools/tests/jkx_campaign_grid.py` simulates an unexpected level change and checks that publication fails.

### 2026-12-12 · Playable title-switch qualification

The Release client ran Kejim Post → Yavin1b → Yavin1b save/restore → Pit → Pit2 with the isolated 720p profile. The mixed test now uses the playable scene. It checks the natural single use of player setup and rejects a replay. Both test actors ignore enemies until their respective scripted callbacks finish to prevent an early kill masking a failed order. The player moved from (294.74, -4843.39, 411.67) to (290.15, -4764.93, 374.8). Luke retained Outcast identity and the Reborn inherited Academy. Both completed the animation and navigation checks, and Reborn health went from 40 to 11. Pit and Pit2 returned to Kyle with weapon bits 5 and armor 0 and 100. This checks map loading and state isolation only for Outcast. Jan’s shuttle route and generator encounter still require live regression runs.

**2026-12-12 · Full playback rerun.** The installed `jkx_yavin_opening.py --mode full` run completed jk0101_sw, ja01 and ja02 in order, passed both skip destination changes, loaded 9/9 then 6/6 lighting chunks, displayed the Rosh rescue objective and reported #616 alive at 100 health. No cinematic prop rejection or unsupported actor setter was logged after regenerating the opt-ins. The fixture still exits nonzero for the nine unavailable student spawns. No independent visual or sound judgment is implied by the log.

**2026-12-12 · Student cast follow-up.** The previous failures for #71–79 are resolved. All twelve variants converted. The full opening ran through the three movies and reached live Rosh on Yavin1b without failed spawns or unresolved student targets. After adding explicit shadow flags, the native material fixture and the automatic skip run passed. All 231 student output hashes matched. Shadow appearance and the remaining skip timings have not been visually qualified. The separate howlerwaitspawn target remains unresolved.

**Yavin timing.** The nine-root native VM test passed with no implicit speech waits in the opening. BOTH_CIN_10 and BOTH_CIN_11 now lead directly into authored 20.75 and 4.9 second waits. Runtime staging follows the scene rebuild.

**Academy face bindings.** Release build and generation of 19 head-channel declarations passed. Facial motion still requires live amplitude and joint evidence.

Yavin captions (2026-12-12). The table fixture checks 62 keys per language, including 682 new translations. The four installed retail tables use the original strings with the repeated German line recovered from academy2. Table coverage does not imply every script runs or every font renders.

Yavin1 prop audit (2026-12-12). Verified converted entity 13 and the two staged weapon meshes, materials and texture sets. The scepter follows Tavion’s scripted gesture. Hand alignment, attack effects and Alora’s existing datapad need visual verification.

Cinematic framing (2026-12-12). The native autofocus fixture passes for the wider center. This is a JKX presentation enhancement. Shot-by-shot focus quality remains a separate visual check.

Yavin1 scenery (2026-12-12). The refreshed scene has 192 fewer opaque collision-only sides across eight materials. All 30,374 exported plane equations matched. Directly unassigned planar records fell from 64 to 18, including sibling fragments. The RBSP fixture, compiled scenery checks and one-bounce bake passed. These counts do not measure screen coverage.

Seated transport framing (2026-12-12). The 15% wider score alone still focused beyond the faces. In a repeat capture at 40 seconds, using the posed eyes resolves both seated faces and keeps the background soft. Pilot and Luke speech also produced changing jaw transforms.

Yavin1 display item (2026-12-12). Replaced the generic hilt with the Academy single_1 mesh and applied FinishSpawningItem placement. The compiled scene fixture checks entity 13 at (3860, -11, -48) and all three prop dependencies. The one-bounce refresh baked 3/3 areas with 7,376 valid probes. On-screen visibility is checked separately.

### 2026-12-12 Yavin cinematic qualification

Staged Release, isolated profile, muted secondary display at 1280x720, movies skipped, scripted cameras enabled. Run tools/tests/jkx_yavin_opening.py with --q4 pointing to the installed game and --mode dialogue --inspect. Repeat with --language hungarian. Use --route intro_skip, --route intro_skip_b and --route intro2_skip separately. Use --mode kejim --inspect for Outcast.

- The last sampled game clocks before the pilot, Rosh and Jaden first speak were 2,016, 10,480 and 26,112 ms respectively (quarter-second sampling). The delay from waiting on the entire 51 s clip is gone. Both dialogue runs resolved all 19 opening lines. Nonzero facial activity included Luke, both seated actors, the pilot and playable Rosh. Kejim produced nine cues and Jan and Kyle facial motion. Sound was muted, so these checks measure scheduling and emitter activity only.
- Each skip ran once through the active callback. Normal playback and each skip reached Yavin1b with Rosh at 100 health. The scene and caption fixtures passed. The temple sequence shows Alora moving with the datapad. The transport two-shot is in focus.
- Open visual checks. Entity 13 is present but mostly hidden under Jaden's arm at 24-25 s. Verify the seating pose against Academy before changing placement. Tavion has the scepter attachment. intro requests BOTH_CIN_12 at offset 10562. The installed _humanoid_yavin1/animevents.cfg assigns the beam to BOTH_CIN_15, which the opening does not request. No substitute event was added. Exact beam timing and hand alignment remain unverified. Eighteen planar conversion diagnostics remain, including sibling fragments. Complete surface coverage and every localized font remain unverified.

Transport seating verified (2026-12-12). The OpenJK Academy single-player close-up shows the single_1 hilt beside the seated actor. The earlier visibility finding is closed. The selected JKX outfit differs, but the hilt now clears the forearm in the matching close-up. The isolated OpenJK run left voice volume at its default despite zero music and effects. Later JKX runs used null audio output.

Transport hatches (2026-12-12). OpenJK SP showed the near door open and the far door closed. Initially the Academy converter discarded both. Restoring brushes alone left both closed. With cinematic simulation and stationary touches, jkx_yavin_opening.py --mode transport measured #81 translated 72.03 units and #80 at rest at both checks. The matching aisle capture confirms the far hatch through the open frame. The test rejects a closed near hatch. Recompiled Yavin1 with one bounce, 3/3 areas and 7,376 valid probes. The check covers the first 40 seconds only.

Transport depth of field (2026-12-12). The pilot close-up retains the cockpit frame in focus with a softer distant cabin. This is a JKX presentation choice. The native depth-of-field test passed. Stock Q4 camera defaults remain unchanged.

## Mode comparison

The [four reference review](jkx-mp-sourcemap.md) separates campaign evidence from multiplayer candidates. Existing gameplay observations remain SP-only.

Academy-only zero-rank mappings live in jk3sp/script/ForceRanks.h. The shared player event retains actor dispatch, range validation and inventory writes. Positive values for those extra powers remain unsupported.

## Shared source identity

Run tools/jkx/shared_assets.py with the Outcast and Academy base directories in that order. The pinned table has 3,208 equal paths and byte streams (138,590,785 bytes). Of these, 1,453 are images and 1,202 are audio inputs. 553 dependent files require separate review. A source match alone cannot authorize sharing decoded audio, derived glow textures, skin bindings or campaign logic.

Generated material names remain local to each title. ExportMaterial now resolves unmodified JPG/TGA dependencies by exact normalized source name and SHA-256, reuses verified shared bytes and excludes previously owned files from rollback. Generated inverse-alpha frames, reflection cubes, video and custom output namespaces retain existing behavior. Release client built. Runtime verification pending.

## Pit2 derivation

tools/build/pit2_map.py reproduces the ten saved entity dictionaries including the player_pit2 definition, shield and boss targets. It inherits all 150 Pit brushes. The editor had discarded four redundant z >= 136 planes on brushes 59, 60, 123 and 124, already bounded higher by their slopes. Generation keeps the original planes. The staged compile and two-bounce bake returned 5,814/5,814 valid probes. Bake-Pit2 and packaging generate only a missing variant. Existing edited maps take precedence.

### Shared image publication

Both staged converter invocations resolved textures/kejim/basepanel02.jpg to textures/jkx/kejim/basepanel02.jpg with SHA-256 62964aff66e3b45b9c26904cdb0e787937d94d9bc7bbaecf2d068ff9f382b0cb. The in-place refresh verified 465 materials, 552 old paths and 315 shared image targets. 15 targets have consumers from both games. Only 64 old paths had retirement evidence, leaving 488 older files in place. Added 19,661,359 bytes and retired 7,593,208 bytes. A repeated dry run reported no changes. The missing legacy tripmine deployed image came from the same world GLM and skin as the carried model. Its original 1,048,620-byte TGA was recovered from the Outcast archive and verified against the world texture.

### Shared opening audio

Both installed titles resolve the retail music/cinematic_1.mp3 source (SHA-256 cf89a61af8b63176a586e2b29f9de39bac678a77b878c269a9f55c5f818c96bb) to identical decoded PCM. Their distinct crawl shaders now use sound/jkx/music/cinematic_1.wav, retiring one duplicate of 14,312,492 bytes. Source and PCM digests gate reuse. Local revalidation passed for both titles, including the Academy movie receipt. Synthetic publication fixtures exercise each order, reruns, changed input and a conflicting destination. The installer recipe and PowerShell syntax were checked without running a new installation or replaying movies.

### Unified module qualification, 2026-12-12

The staged Windows clang-cl Release client and game module used the existing charge-light profile, muted at 1280 by 720 on the secondary display. The five native JKX tests passed. No stock Q4 map was run.

| Fixture | Observed result | Limits |
|---|---|---|
| jkx_title_runtime.py --switch | Kejim Post to Yavin1b, save and restore, then Pit and Pit2. Mixed-title Luke retained 250 health and Academy Reborn went from 40 to -29. Both callbacks, movement, objectives and navigation checks passed. Pit armor was 0 and Pit2 armor was 100. | SP only. This run does not qualify every Force rank, duel or the boss meter visually. |
| kejim_npc_runtime.py | Jan rounded the crates and finished 166.2 units from the player. Shuttle guards spotted and fired. The officer pursued Jan through ten sampled positions and fired. Generator trigger spawned six, four received orders and three fired. | Kejim Base remains conversion-only. |
| jkx_yavin_opening.py --mode dialogue | Yavin1 advanced to Yavin1b, Rosh had 100 health and no failed actors were reported. | Prerendered movies skipped. No full audio or frame review. |
| jkx_shared_images.py | The existing basepanel02 image was reused. Starting with no metalpanel1b target, both Outcast-first and Academy-first runs produced textures/jkx/kejim/metalpanel1b.jpg with SHA-256 46a38d43f609a660e9fae8fb5e837e5301ee63849d7bf3c99d1504b3f38c8da6. | Independent material inputs in the one runtime. Clean complete installations and editor viewport rendering remain unverified. |

The image and crawl migrations together removed a net 2,244,341 bytes of loose payload. This measures the files touched by those two migrations only. It excludes declaration and receipt sizes and the unrelated repair of the missing tripmine texture. Asset identity alone does not qualify derived model, script, animation, sound or effect dependencies for sharing. These remain title-owned unless explicitly qualified. Gameplay checks preceded the final crawl audio publication.

### Classic presentation ownership

jkxClassicHud selects Classic using CampaignTitle and cg_hudStyle. Movement bounds and individual actor overrides no longer select the interface. jkxDatapad owns campaign page selection and mission rows. Stock rendering stays in idPlayer. SP dispatch is source-reviewed. MP overlays remain deferred.

### Academy interface assets

The Academy presentation and hud steps invoke jkxQ3Convert --title jk3 jk3-classic-hud. Two staged passes validated 85 images including 55 common paths. ui/hud.menu supplies 25 signed rectangles including the mirrored frame. The four retail language tables supply 94 entries each. The Outcast release installer remains Outcast-only.

### Academy graphical HUD

DrawHUDJK3 draws signed Academy menu rectangles and four tics per gauge. The two scanline items in retail hud.menu are commented out. Force ranks and equipped saber abilities supply the Force display. Staged Yavin1b showed the mirrored frames, single-saber style, inventory selection and a controlled rank-2 Mind Trick selection. Selection audio is registered and the tests are muted. invnext, invprev and invuse use existing supported items. Stock and MP bypass this draw path.

### Academy Classic datapad

Academy SP uses the map title to select Mission, Weapons and Force. Tab opens and resumes. Horizontal input skips Outcast Inventory and the unused Moves slot. The retained UI draws localized objectives and descriptions over animated Q4 materials. Yavin1b captures verified the rescue objective, available weapons and Force powers. Outcast keeps its own four pages.

### Classic HUD qualification on 12 December 2026

The staged client loaded Yavin1b, Pit2, Kejim Post and Pit in one process. A repeat with jkx_classic_runtime.py captured 13 fresh images across Yavin1b and Pit2, including page wrap and resume. French Weapons displayed accented text. Stock showed the inherited lower panel. Yavin1 transport at 14 s showed no gameplay gauges. These were muted 720p runs. The harness checks map order, image writes and loading errors. Visual appearance needs manual review. jkx_classic_assets.py checked 25 signed rectangles, 85 bindings (55 shared images) and 94 entries in each of English, French, German and Spanish. German and Spanish were checked as data only. No MP HUD qualification.

### Classic objective notifications

Outcast and Academy Q3_Interface.cpp set missionInfo_Updated for objective shows and success. Classic uses the existing pending notice and close event with the retail cg_missionInfoFlashTime default of 10000 ms. Additional updates share the active deadline. Opening the datapad acknowledges the update. Stock retains the Q4 cards. Outcast cg_draw.cpp uses two lines at virtual y 320 and 345 and CG_DrawMessageLit pulses every 600 ms with sound/interface/update. Academy uses one line at y 20 and omits the gameplay lamp call. The retained UI uses its own font and CT_LTRED1 color. Muted Kejim Post and Yavin1b captures showed the two layouts and no remaining notification after closing the datapad. The Outcast sample was converted but audible playback was not evaluated.

### Classic localization and East Asian text

On 12 December 2026 the installed Classic tables passed tools/tests/jkx_classic_assets.py for 15 languages without English fallback. The check resolves 100 Outcast and 94 Academy datapad strings, 12 objective and failure strings and two notifications. The original four languages retain retail text. French and German supply explicit same-spelling tab labels omitted from the original exports. The other eleven languages use concise localized summaries and preserve title-specific Force durations and saber ranks. The Outcast DATAPAD engraving is part of the retail image.

Hungarian and Chinese were checked on both campaigns at 720p. Japanese Weapons and Korean Inventory were inspected on Yavin1b and Kejim Post respectively. This supersedes the earlier Chinese question-mark finding for these screens. Other locales have data coverage, not exhaustive visual or linguistic review.

The JKX package supplies language-specific lowpixel faces for Chinese, Japanese and Korean through normal Q4 font selection. Regenerate after adding characters with python tools/ui/build_classic_fonts.py using fonttools 4.59.2. The script subsets Noto Sans SC, JP and KR from google/fonts at 97b86ff6f36da243cc5de16185f9e82eebec2970 for the project strings, keeps the source license in LICENSES/JKX-Classic-OFL.txt and packages it as fonts/OFL.txt. No network or font generation is needed during ordinary builds.

## Academy character qualification

At 4201a5ca7 the Release run loaded non-default parts on all six Yavin1b player families, rejected an invalid head, saved a Zabrak with tint 100 180 230 and restored that selection after changing the default model. A separate run initialized all six Yavin1 cinematic doubles with matching voices and returned through Pit to Yavin1b in one process. The authored skip reached Yavin1b. Transport inspection found eight captioned lines and mouth animation. No audible voice-quality claim is made from the muted run.

Kejim opening emitted nine cues. The title test exercised mixed actors, Pit and Pit2 (0 and 100 armor). The FFA Raven observer run recorded Luke and Desann spawning and moving for 1,587 simulation frames, with no hits. No MP character configuration was added.

At 60fb3034d the final staged character test passed after native tint conversion. All 95 masked diffuse pairs matched source alpha and RGB at every pixel. The intro_skip route changed the console default from Rodian to Zabrak after spawn. Both Jaden roles retained jedi_rm, head_c1, torso_g1, lower_e1 and jaden_male through Yavin1b. Gameplay reported weapon slot 2, inventory bits 5, Force energy 100 and jump rank 0. The independent character_swap restore reported the same equipment values with the saved Zabrak configuration.

Open checks include death and restart, quicksave-specific inputs, a standalone Academy-only installation, per-pose IK and prop alignment, dialogue outside Yavin, and separate limb meshes for modular bodies. The shared player definition still relies on the existing Bryar and E-11 equipment declarations. No new ragdoll, staff, dual saber, menu or multiplayer appearance support is claimed.

## Academy movement qualification

Revision 366c7e400, Yavin1b, isolated staged runtime. A temporary platform and walls exercise native collision. A late left flip rose 156.3 units, a right cartwheel 66.5 (superseded by the right aerial below), a right wall run 112.1 and a vertical start and dismount 92.9. The right rebound reached 152.1. Speed spent 50 points and the leap a further 20. The running roll entered BOTH_ROLL_F. These are sampled heights, not target constants. All six equipped families jumped, flipped right and returned to ground. A right rebound restored its clip, expiry and energy through save/load before releasing. The vertical entry here used a controlled approach velocity. The follow-up speed change is qualified separately.

The 27-case Pit fixture passed before and after the shared move extraction. Samples vary with input timing and random backflip selection. The title-switch test entered Kejim Post, Yavin1b, Pit and Pit2 with mixed actors and a reload. Yavin1 intro_skip reached Yavin1b. These are regression checks, not proof of frame-identical motion or every companion route.

At ab494778b the real run command replaced the vertical fixture’s scripted velocity. The attack branches in Academy bg_panimate.cpp return LS_JUMPATTACK_ARIAL_RIGHT and LS_JUMPATTACK_CART_LEFT. The old right cartwheel was incorrect. Both replacements appeared on legs and torso in Yavin1b, with sampled rises of 66.8 units. Releasing crouch under a 50-unit ceiling retained BOTH_CROUCH1IDLE until removal, then Jaden stood up. Native tests cover grounded backward attack speeds, duck and roll eligibility, the launch window, rebound thresholds and surface slopes.

FFA Raven’s local observer trial measured 965.8 and 1476.1 units of maximum displacement for two bots in a single life on the earlier staged build. No change to snapshot layout. This is a match smoke, not an impaired-connection prediction comparison.

The extended Yavin1b run at ab494778b entered the vertical run from normal forward input, then dismounted. A shorter wall selected BOTH_FORCEWALLRUNFLIP_ALT (148.1 units sampled rise). Right and left side runs, a left dismount, all four rebound directions, wall removal during a catch, a grounded backflip, a Speed leap without attacking and a leap attack all released the requested clips. The normal right rebound also completed across save/load. Releasing crouch before landing correctly produced BOTH_LAND1. Holding it through touchdown instead produced BOTH_ROLL_F. These probes use a temporary native solid in the map and leave map data untouched.

Still open for qualification are chained walls, exact camera timing, glass and door interactions in live maps, sustained casting and knockdown transitions, and regression coverage for Jan’s shuttle route and impaired MP prediction. Authored saber flags, staff and dual move overrides require the Academy equipment milestone. No MP implementation credit follows from these SP results.

The [Academy movement fixture](../../tools/tests/jkx_academy_movement.py) validated 30 distinct scenarios across the initial and focused follow-up runs. Exact case markers distinguish rebound from rebound_back. The four rank probes sampled 31.6, 92.8, 189.5 and 380.0 units above takeoff with minimum energy 100, 85, 70 and 35. With no_rolls set, running into crouch selected BOTH_CROUCH1WALK instead of a roll. The fixture checks actual clip samples, ground recovery and saved state. It does not evaluate every rendered frame.

P04 trace diagnosis. On Pit and Yavin1b, locked and no-touch test doors both admitted BOTH_ROLL_F at a4146a08c. testMission showed contents 256 on those bounds-only movers and 1 on the static barrier. The original solid and player-clip trace missed the movers. The shared probe now includes their collision models without broadening the actor obstacle mask.

## Shared campaign roll verification

The [campaign roll fixture](../../tools/tests/jkx_campaign_roll.py) passed nine cases each on Pit and Yavin1b with the gameplay code in d0ff3fe93. The isolated session uses temporary obstacles and ordinary movement commands. Both channels went from BOTH_RUN2 to BOTH_ROLL_F for a clear path, glass-marked solid, automatic door and solid with a live Reborn selected. A solid alone, locked door, no-touch door and the solid after removing the opponent produced BOTH_CROUCH1WALK on the legs. A crouched landing changed BOTH_JUMP1 to BOTH_ROLL_F. Both channels recovered to saber stance in all 18 cases.

Native fixtures separately check unsupported ground and impact severity (80 to 40 for accepted landings, otherwise 80). This verifies admission and recovery. Glass destruction, actual damage totals, authored multi-leaf triggers and Academy's staff-specific SoulCal roll remain outside this live evidence.

Yavin1b regression at d0ff3fe93. The first vertical probe sampled the dismount 208 game ms after the preceding sample with a 205 ms input. An additional sample at a requested 80 ms within the same command captured BOTH_FORCEWALLRUNFLIP_START on both channels before BOTH_FORCEWALLRUNFLIP_END. All six focused scenarios passed on rerun, including the vertical run, rebound, crouch clearance, no_rolls, running roll and landing roll.

Academy weapon identity check. The staged title-switch fixture passed Kejim Post, Yavin1b, save/load, Pit and Pit2. With the new identities but no installed pistol or concussion definitions, grants 2 and 13 reported unavailable and kept weapon bits 5. Grants 17 and 18 yielded 4101. Pit and Pit2 both returned to 5 with 0 and 100 armor. This tests isolation and missing assets only.

Shared E-11 firing. Yavin1b and Pit each reported slot 1 and 300 → 299 → 297 blaster rounds. The initial test used an unsupported altattack token. The corrected fixture uses native zoom input for alternate fire.

Yavin1b and Pit both repeated the E-11 ammo check after [Academy cycling](jkx-weapon-source-inventory.md#academy-weapon-cycling). The explosive cycle used real impulses with granted equipment in the isolated profile.

Academy melee selection and channel recovery passed tools/tests/jkx_academy_equipment.py on Yavin1b. The trace covered slot 15 to 2 and a miss with each input. See the weapon inventory for remaining contact checks.

The Academy campaign seeker has separate SP deployment, movement and ammunition. Yavin1b exercised selection, repeat rejection and projectile creation. See [the seeker measurements](jkx-weapon-source-inventory.md#academy-campaign-seeker).

Academy melee and penetration measurements are recorded under [animated contacts](jkx-weapon-source-inventory.md#animated-staff-and-stick-contacts). The native fixture checks all four damage windows. The staged script exercises shared humanoid bindings.

The Yavin1b equipment fixture retained the campaign seeker through a live reload. See [the recorded state](jkx-weapon-source-inventory.md#seeker-navigation-and-restore).

Academy specialist follow-up on Yavin1b confirmed staff and stick health deltas, three concussion penetrations, gas scheduling and seeker pursuit after restore. See [the weapon measurements](jkx-weapon-source-inventory.md#academy-specialist-effects-and-follow-qualification). Secondary knockdowns and visual matching remain open.

[Secondary staff and stick reactions](jkx-weapon-source-inventory.md#secondary-melee-knockdown) now follow Academy contact thresholds. Controlled Yavin1b checks cover ordinary NPC and player recovery. The species-specific AI remains separate.

### Academy campaign Force qualification

The native Release policy fixture and tools/tests/jkx_academy_force.py exercise the Academy SP role. The staged Yavin1b run granted test ranks without changing campaign progression. Ranged Drain removed energy before HP and the grounded rank-one grab dealt 5 per contact until energy ran out. Medium Heal restored 25 to 75 for 100 energy. A wounded Reborn selected powers autonomously. The campaign fire regression exercised selection and firing in Yavin1b and Pit. See the Force and Jedi inventories for partial immunity, decision and presentation cases. This pass did not qualify MP, save restoration or complete story encounters.

Academy Force follow-up. tools/tests/jkx_force_portal.py checks two save points, with the player title overridden to Academy in the two-area portal fixture. Protect and Sight restored at 50 energy with identical deadlines. A held Drain survived reload until explicit release. These checks cover active campaign gameplay, not multiplayer input replay.

### Yavin1b saber selection

The isolated character probe selected single_2 and single_3, set green and purple, disabled the offhand and selected dual_1. Masks went 3 → 1 → 3 and styles 7 → 2 → 7. Both invalid pair and unavailable Yoda were rejected. Reload after switching to single_1 restored dual_1 with blue and orange. This run verified saved intent and the primary hilt only.

### Yavin1b auxiliary blades

Staged Release, muted 720p. The character fixture showed green and purple blades on separate hilts and blue and orange blades at opposite ends of dual_1. The offhand logged 40 units and the second staff socket logged 32 units, including after reload. The check covers standing pose and visible color. It does not qualify separate strikes.

### Academy saber configuration qualification

The staged Yavin1b check restored the two active staff blades, printed the original color pair after reload, and spawned an Academy Reborn with jk3_saber_reborn. The separate Pit probe kept the ordinary primary blade after the Academy equipment command. Five launcher tests and the native combat policy fixture passed. The probe does not establish multiplayer, campaign unlocks or damage from extra blades.

### Yavin1b style playback

Dual S6 → A6 → R6 and staff S7 → A7 → R7 clips played in the staged player fixture. The staff save initially failed because weapon ownership was read before Init. RestoreEquipped now uses the restoring player and the reload verified both colors and active blades. Pit retained its original player path. The pre-damage run recorded zero attack power on both new groups.

Academy Yavin1b dual and staff attack passes now carry both active segments. The staged configuration fixture restored the two-ended staff after changing to single. Multi-hit damage and paired contacts still require separate qualification.

On Yavin1b, holding attack and alt for 250 ms selected BOTH_A6_SABERPROTECT (4000 ms) and BOTH_A7_SOULCAL (3950 ms). Each logged one payment from 100 to 50. The fixture also replayed Pit configuration isolation.

Yavin1b staff against Academy Reborn entered at 39312 ms, reloaded mid-contest and released at 48608 ms. Both actors regained animation control. SP saves pre-dating layout 0x4a4b5817 require a new start. MP serialization is unchanged.

Yavin1b now exercises held attack, dual and staff katas, forward jump attacks, staff configuration reload and a paired lock reload. Both butterfly sides executed across two runs. Pit still rejects Academy hilt selection.

Academy mirrored dual attack. A controlled pair of opponents to either side triggered BOTH_A6_LR, with powered left and right blade samples. No claim of two confirmed body hits. Rage and hilt chain arbitration are native-fixture evidence.

A second Yavin1b approach with the player facing along X missed the dual takeoff when vertical speed was required to be nonpositive. Repeating the same commands with the Academy grounded-only condition launched at 400 ms. Staff kata and butterfly each launched once on that route.

### Academy companion movement - 2026-12-14

Yavin1b saber fixture observed Rosh's help pose on both channels during speech. The previous 12.7-second sample already showed idle. Both tree rotations survived reload and Rosh remained at (1262.05, -3586.33, 273.81) after crossing and restoration. This does not prove a second autonomous crossing. See N03 for the runtime separation of follow distance and alert memory.

Kejim Post regression - 2026-12-14. The initial officer trial acquired Jan, drew and pursued without a shot during the observation window. The repeat after restoring the ordinary ally scan interval recorded pursuit through ten positions and a Bryar shot. This is encounter evidence, not proof of causation. The shuttle escort ended 166.2 units from Kyle. The generator test spawned six actors, assigned four and observed three firing before the final scan change.
