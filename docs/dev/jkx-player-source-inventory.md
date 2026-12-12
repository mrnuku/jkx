# Outcast and JKX player movement and pose

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| P01 | [`ClientThink_real`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1983) | [`idPlayer::Think`](../../src/game/Player.cpp#L13938), [`idPlayer::Move`](../../src/game/Player.cpp#L13156) | The player consumes usercmd each frame. JKX applies restrictions to moveInput while preserving usercmd for weapon and gesture decisions. Q4 owns physics integration. |
| P02 | [`PM_WalkMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1854), [`PM_AirMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) | [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796), [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750) | Native equivalent. Forward and right are command axes. Physics velocity is in world units per second. Ground contacts determine movement mode. |
| P03 | [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) | [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79), [`UpdateAcrobatics`](../../src/game/jkx/gamesys/ForceJump.inl#L141) | Held ascent uses rank, energy and velocity. Camera and weapon eligibility gate acrobatics. Jump pose expiry is an absolute game time in ms. |
| P04 | [`PM_TryRoll`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) | [`TryRoll`](../../src/game/jkx/gamesys/Roll.inl#L1) | Running crouch and landing share a 192-unit hull sweep and a 256-unit drop check. roll_direction indexes local clips. roll_until is a deadline. See the eligibility difference below. |
| P05 | [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514), [`PM_GetLandingAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | [`idPlayer::CrashLand`](../../src/game/Player.cpp#L10652), [`LandFromJump`](../../src/game/jkx/gamesys/ForceJump.inl#L34) | Q4 resolves support and fall damage. The landing clip follows the air direction and the interrupted pose. |
| P06 | [`PM_Footsteps`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) | [`idPlayer::BobCycle`](../../src/game/Player.cpp#L10864), [`idPlayer::BodyLegClip`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L32), [`PlayerFootstepAlert`](../../src/game/jkx/ai/AlertEvents.cpp#L46) | Stride, leg clip and the AI hearing event have separate consumers. An animation change alone does not demonstrate audible cadence. |

## Limits and verification

Baseline Move gated rolls on ordinary zoom but did not check all three optics flags or the saber startup move. Retail also bypasses the clearance trace for a live player enemy. JKX has no direct equivalent of that selected enemy for free player movement. Keep native clearance until that relationship is defined. Test both start paths, diagonal input and ledges.

P04 correction. Both entry paths now reject a new roll during a cut, startup, special torso animation, spinning legs or an active optic. The seven starts, all cuts, ready, recovery and independent vetoes are covered by SaberSweepTest. This tests the decision, not live clip timing.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| PX01 | [`PM_SaberInAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606) | [`idDeclModelDef::LoadAnimationLibrary`](../../src/game/anim/Anim_Blend.cpp#L3065), [`idDeclModelDef::Parse`](../../src/game/anim/Anim_Blend.cpp#L3130), [`idDeclModelDef::RebuildAnimHashes`](../../src/game/anim/Anim_Blend.cpp#L2539) | Native dependency for animation-driven decisions. The default_imperial_model inherits base_security_officer_model, then replaces its mesh. Removing parent library clips invalidates both name-to-index chains. Rebuild once after the removals, before parsing overrides or querying clips. The officer fixture exercises this load. Neither clip numbers in the source files nor saved actor fields change. |

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| PX02 | [`G_ParseAnimationFile`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L348), [`PM_SetAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2716) | [`idMD5Anim::ConvertTimeToFrame`](../../src/game/anim/Anim.cpp#L1246), [`idAnim::LoadLibraryAnim`](../../src/game/anim/Anim_Blend.cpp#L174) | Native animation equivalent. The lazy loader supplies sourceLoopFrames. Infinite cycles with a nonnegative loop count repeat the tail, with zero meaning the whole clip. Source frame counts and playback time in milliseconds are different quantities. |
| PX03 | [`BG_G2SetBoneAngles`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L45) | [`idIK_Walk::Evaluate`](../../src/game/IK.cpp#L567), [`idIK_Walk::ClearJointMods`](../../src/game/IK.cpp#L812) | JKX enhancement. Native walk IK owns grounded leg adjustments. Clearing joint modifications must follow animation ownership changes. This is separate from view angles and collision bounds. |
| PX04 | [`G_RunMover`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L557) | [`idPhysics_Monster::SetPushed`](../../src/game/physics/Physics_Monster.cpp#L1050) | A dormant monster skips physics evaluation. The translated hull must not integrate the same push again on wake. This Q4 safeguard is independent of route selection. |

## Academy comparison

Outcast [`PM_JumpForDir`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543) and Academy [`PM_JumpForDir`](../../references/OpenJK/code/game/bg_pmove.cpp#L1007). Common for directional jump selection. Forward/back precedes strafe. Charged acrobatics require a separate comparison. Source review only.

UsesJediMovementBounds selects the common single-player hull and view conventions. Title checks use resolved mission identity for world services, actor and weapon identity for held and launched saber paths. Existing score, presentation library, security and specialized droid content remains Outcast-only. This does not qualify Academy acrobatics.

### Shared directional jump selection · 2026-12-12

Both SP versions of `PM_JumpForDir` test forward, back, right and left in that order. Both use 420/590/840 charged strength and 96/192/384 nominal height in their respective wp_saber tables. [DirectionalJumpClip](../../src/game/jkx/gamesys/Jump.h) is shared by the player and Jedi takeoff selector. AI rank still owns flip eligibility. This is a source comparison. The title diagnostic now emits mission, effective actor and model independently. Outcast-only droid and turret spawns check their resolved identity, including a mouse created by its spawner.

### Yavin dependency audit · 2026-12-12

Academy [startgame](../../references/OpenJK/code/ui/ui_main.cpp#L1066) loads yavin1. Both maps have the same player start, with separate setup runners. A spawn test alone cannot establish campaign progression. [Source evidence](jkx-sp-parity.md#academy-mission-dependencies). Runtime pending.

<!-- variants -->
## Four-way source candidates

Exact leaf names from cited retail definitions and subsystem entry points. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK |
|---|---|---|---|---|---|
| `BG_G2SetBoneAngles` | [bg_pangles.cpp L45](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L45) | - | [bg_pangles.cpp L370](../../references/OpenJK/code/game/bg_pangles.cpp#L370) | - | - |
| `ClientThink_real` | [g_active.cpp L1983](../../references/OpenJK/codeJK2/game/g_active.cpp#L1983) | [g_active.c L993](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L993) | [g_active.cpp L4755](../../references/OpenJK/code/game/g_active.cpp#L4755) | [g_active.c L1867](../../references/OpenJK/codemp/game/g_active.c#L1867) | - |
| `G_ParseAnimationFile` | [NPC_stats.cpp L348](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L348) | - | [NPC_stats.cpp L879](../../references/OpenJK/code/game/NPC_stats.cpp#L879) | - | - |
| `G_RunMover` | [g_mover.cpp L557](../../references/OpenJK/codeJK2/game/g_mover.cpp#L557) | [g_mover.c L394](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L394) | [g_mover.cpp L565](../../references/OpenJK/code/game/g_mover.cpp#L565) | [g_mover.c L509](../../references/OpenJK/codemp/game/g_mover.c#L509) | - |
| `PM_AirMove` | [bg_pmove.cpp L1735](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) | [bg_pmove.c L1480](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1480) | [bg_pmove.cpp L2867](../../references/OpenJK/code/game/bg_pmove.cpp#L2867) | [bg_pmove.c L3037](../../references/OpenJK/codemp/game/bg_pmove.c#L3037) | - |
| `PM_CheckJump` | [bg_pmove.cpp L600](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) | [bg_pmove.c L630](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L630) | [bg_pmove.cpp L1062](../../references/OpenJK/code/game/bg_pmove.cpp#L1062) | [bg_pmove.c L1757](../../references/OpenJK/codemp/game/bg_pmove.c#L1757) | - |
| `PM_CrashLand` | [bg_pmove.cpp L2514](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514) | [bg_pmove.c L1896](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1896) | [bg_pmove.cpp L3967](../../references/OpenJK/code/game/bg_pmove.cpp#L3967) | [bg_pmove.c L3701](../../references/OpenJK/codemp/game/bg_pmove.c#L3701) | - |
| `PM_Footsteps` | [bg_pmove.cpp L4862](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) | [bg_pmove.c L2530](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2530) | [bg_pmove.cpp L7931](../../references/OpenJK/code/game/bg_pmove.cpp#L7931) | [bg_pmove.c L5179](../../references/OpenJK/codemp/game/bg_pmove.c#L5179) | - |
| `PM_GetLandingAnim` | [bg_pmove.cpp L2293](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | - | [bg_pmove.cpp L3588](../../references/OpenJK/code/game/bg_pmove.cpp#L3588) | - | - |
| `PM_JumpForDir` | [bg_pmove.cpp L543](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543) | [bg_pmove.c L479](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L479) | [bg_pmove.cpp L1007](../../references/OpenJK/code/game/bg_pmove.cpp#L1007) | [bg_pmove.c L1277](../../references/OpenJK/codemp/game/bg_pmove.c#L1277) | - |
| `PM_SaberInAttack` | [bg_panimate.cpp L606](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606) | - | [bg_panimate.cpp L1298](../../references/OpenJK/code/game/bg_panimate.cpp#L1298) | - | - |
| `PM_SetAnim` | [bg_panimate.cpp L2716](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2716) | [bg_panimate.c L960](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L960) | [bg_panimate.cpp L5055](../../references/OpenJK/code/game/bg_panimate.cpp#L5055) | [bg_panimate.c L2992](../../references/OpenJK/codemp/game/bg_panimate.c#L2992) | - |
| `PM_TryRoll` | [bg_pmove.cpp L2370](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) | [bg_pmove.c L1820](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1820) | [bg_pmove.cpp L3782](../../references/OpenJK/code/game/bg_pmove.cpp#L3782) | [bg_pmove.c L3567](../../references/OpenJK/codemp/game/bg_pmove.c#L3567) | - |
| `PM_WalkMove` | [bg_pmove.cpp L1854](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1854) | [bg_pmove.c L1555](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1555) | [bg_pmove.cpp L3058](../../references/OpenJK/code/game/bg_pmove.cpp#L3058) | [bg_pmove.c L3274](../../references/OpenJK/codemp/game/bg_pmove.c#L3274) | - |
| `Pmove` | [bg_pmove.cpp L8716](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8716) | [bg_pmove.c L4493](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L4493) | [bg_pmove.cpp L14723](../../references/OpenJK/code/game/bg_pmove.cpp#L14723) | [bg_pmove.c L11172](../../references/OpenJK/codemp/game/bg_pmove.c#L11172) | - |
