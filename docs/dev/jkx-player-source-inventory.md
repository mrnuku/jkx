# Outcast and JKX player movement and pose

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| P01 | [`ClientThink_real`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1983) | [`idPlayer::Think`](../../src/game/Player.cpp#L14097), [`idPlayer::Move`](../../src/game/Player.cpp#L13315) | The player consumes usercmd each frame. JKX applies restrictions to moveInput while preserving usercmd for weapon and gesture decisions. Q4 owns physics integration. |
| P02 | [`PM_WalkMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1854), [`PM_AirMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) | [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796), [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750) | Native equivalent. Forward and right are command axes. Physics velocity is in world units per second. Ground contacts determine movement mode. |
| P03 | [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) | [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79), [`UpdateAcrobatics`](../../src/game/jkx/gamesys/ForceJump.inl#L141) | Held ascent uses rank, energy and velocity. Camera and weapon eligibility gate acrobatics. Jump pose expiry is an absolute game time in ms. |
| P04 | [`PM_TryRoll`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) | [`TryRoll`](../../src/game/jkx/gamesys/Roll.inl#L1) | Running crouch and landing share a 192-unit hull sweep and a 256-unit drop check. roll_direction indexes local clips. roll_until is a deadline. See the eligibility difference below. |
| P05 | [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514), [`PM_GetLandingAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | [`idPlayer::CrashLand`](../../src/game/Player.cpp#L10811), [`LandFromJump`](../../src/game/jkx/gamesys/ForceJump.inl#L34) | Q4 resolves support and fall damage. The landing clip follows the air direction and the interrupted pose. |
| P06 | [`PM_Footsteps`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) | [`idPlayer::BobCycle`](../../src/game/Player.cpp#L11023), [`idPlayer::BodyLegClip`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L32), [`PlayerFootstepAlert`](../../src/game/jkx/ai/AlertEvents.cpp#L46) | Stride, leg clip and the AI hearing event have separate consumers. An animation change alone does not demonstrate audible cadence. |

## Limits and verification

Baseline Move gated rolls on ordinary zoom but did not check all three optics flags or the saber startup move. Retail also bypasses the clearance trace for a live player enemy. JKX has no direct equivalent of that selected enemy for free player movement. Keep native clearance until that relationship is defined. Test both start paths, diagonal input and ledges.

P04 correction. Both entry paths now reject a new roll during a cut, startup, special torso animation, spinning legs or an active optic. The seven starts, all cuts, ready, recovery and independent vetoes are covered by SaberSweepTest. This tests the decision, not live clip timing.
