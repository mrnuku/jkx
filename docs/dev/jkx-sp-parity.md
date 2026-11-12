# Jedi Outcast single-player parity evidence

The reference is the installed Jedi Outcast PK3 stack and the original source
release mirror at `85f58467344d3ccbc6e2501a9af573ff4488a898`. OpenJK2 source at
`260c59c2907187af555a676fe0cc798893bf7757` supplies the readable reference
paths below. The Kejim campaign remains open in the roadmap.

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

Kejim Post's `check_bigdoor.ibi` holds Jan's trigger for 750 ms after she
reaches `shoot_bigdoor` and faces `aim_at_door`. Retail `ext_data/npcs.cfg`
assigns Jan rank `lt`, which enables E-11 alternate fire in `NPC_spawn.cpp`.
JKX starts Jan in that mode and uses the retail difficulty-based spacing
for the scripted burst. The explicit trigger takes priority over the combat
fire restriction, and releasing it cancels pending shots.
An isolated hard-difficulty Post diagnostic placed Jan at the authored marker
and logged four shots 208, 192 and 208 ms apart during the trigger window.
Jan's approach and the full encounter were outside that diagnostic.
