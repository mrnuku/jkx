# Outcast and JKX game lifecycle and timers

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| S01 | [`G_RunFrame`](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255), [`G_RunThink`](../../references/OpenJK/codeJK2/game/g_main.cpp#L958) | [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp#L5256), [`idPlayer::Think`](../../src/game/Player.cpp#L14205) | level.time and gameLocal.time are simulation milliseconds. Q4 processes active entities and events. Global frame order matters for simultaneous blade contacts. |
| S02 | [`G_Spawn`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L730), [`G_FreeEntity`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L819) | [`idGameLocal::SpawnEntityDef`](../../src/game/Game_local.cpp#L7705), [`idGameLocal::UnregisterEntity`](../../src/game/Game_local.cpp#L7539) | Entity indices can be reused. Retain the spawn identity across a deferred action and validate it before using the target. |
| S03 | [`TIMER_Set`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L340), [`TIMER_Done`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L376) | [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49), [`jkxFloorStation::Event_Stop`](../../src/game/jkx/entity/FloorStation.cpp#L44) | A named timer deadline can be represented by an absolute spawn argument or a posted event. Repeated use cancels the pending sound stop without extending the transfer deadline. |
| S04 | [`WriteLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L991), [`ReadLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp#L1392), [`idGameLocal::InitFromSaveGame`](../../src/game/Game_local.cpp#L3285) | Q4 serializes objects and restores references. Script progress, active cameras and pending orders are part of the game state. Retail save bytes are outside the format contract. |
| S05 | [`G_WriteSessionData`](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) | [`idPlayer::SavePersistantInfo`](../../src/game/Player.cpp#L4378), [`idPlayer::RestorePersistantInfo`](../../src/game/Player.cpp#L4435) | Map travel uses a persistent dictionary. Per-level transient selections must be cleared independently of inventory. |

## Limits and verification

Native file, allocator and network services remain Q4 responsibilities. A successful map spawn does not verify restored pending events, campaign travel or a mid-lock reload. Test those paths separately.
