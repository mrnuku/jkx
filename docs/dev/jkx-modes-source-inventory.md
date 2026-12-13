# Match rules

ClientSpawn also exists in SP. Team membership, scoring and match termination require MP game rules. Q4 owns session lifecycle. Jedi duel rotation, team scoring and respawn policy remain unported.

<!-- variants -->
## Decision ownership

See [ownership rules and totals](jkx-parity.md#decision-ownership). Follow each responsibility to its source and evidence. A dash indicates exclusion.

| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [modes.duel-rotation](jkx-parity.md#modesduel-rotation) | — | Missing | — | Missing |
| [modes.exit](jkx-parity.md#modesexit) | — | Unresolved | — | Unresolved |
| [modes.holocron](jkx-parity.md#modesholocron) | — | Missing | — | Unresolved |
| [modes.jedi-master](jkx-parity.md#modesjedi-master) | — | Missing | — | Unresolved |
| [modes.respawn](jkx-parity.md#modesrespawn) | — | JKX | — | Unresolved |
| [modes.scoring](jkx-parity.md#modesscoring) | — | Missing | — | Unresolved |
| [modes.session](jkx-parity.md#modessession) | — | Unresolved | — | Unresolved |

### Academy ownership planning

Unlisted applicable plans remain undecided. Forecasts add no coverage.

## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `AddScore` | [g_combat.cpp L97](../../references/OpenJK/codeJK2/game/g_combat.cpp#L97) | [g_combat.c L540](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L540) | [g_combat.cpp L111](../../references/OpenJK/code/game/g_combat.cpp#L111) | [g_combat.c L456](../../references/OpenJK/codemp/game/g_combat.c#L456) | - | different tokens |
| `CheckExitRules` | - | [g_main.c L1478](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1478) | - | [g_main.c L1915](../../references/OpenJK/codemp/game/g_main.c#L1915) | - | different tokens |
| `ClientSpawn` | [g_client.cpp L1519](../../references/OpenJK/codeJK2/game/g_client.cpp#L1519) | [g_client.c L1536](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1536) | [g_client.cpp L2119](../../references/OpenJK/code/game/g_client.cpp#L2119) | [g_client.c L3090](../../references/OpenJK/codemp/game/g_client.c#L3090) | - | different tokens |
| `G_InitSessionData` | [g_session.cpp L191](../../references/OpenJK/codeJK2/game/g_session.cpp#L191) | [g_session.c L94](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L94) | [g_session.cpp L207](../../references/OpenJK/code/game/g_session.cpp#L207) | [g_session.c L153](../../references/OpenJK/codemp/game/g_session.c#L153) | - | different tokens |
| `G_InitWorldSession` | [g_session.cpp L208](../../references/OpenJK/codeJK2/game/g_session.cpp#L208) | [g_session.c L173](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L173) | [g_session.cpp L224](../../references/OpenJK/code/game/g_session.cpp#L224) | [g_session.c L255](../../references/OpenJK/codemp/game/g_session.c#L255) | - | different tokens |
| `G_ReadSessionData` | [g_session.cpp L112](../../references/OpenJK/codeJK2/game/g_session.cpp#L112) | [g_session.c L52](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L52) | [g_session.cpp L115](../../references/OpenJK/code/game/g_session.cpp#L115) | [g_session.c L97](../../references/OpenJK/codemp/game/g_session.c#L97) | - | different tokens |
| `G_WriteClientSessionData` | [g_session.cpp L46](../../references/OpenJK/codeJK2/game/g_session.cpp#L46) | [g_session.c L23](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L23) | [g_session.cpp L45](../../references/OpenJK/code/game/g_session.cpp#L45) | [g_session.c L46](../../references/OpenJK/codemp/game/g_session.c#L46) | - | different tokens |
| `G_WriteSessionData` | [g_session.cpp L217](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) | [g_session.c L194](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L194) | [g_session.cpp L233](../../references/OpenJK/code/game/g_session.cpp#L233) | [g_session.c L276](../../references/OpenJK/codemp/game/g_session.c#L276) | - | different tokens |
| `Team_CheckItems` | - | - | - | - | - | unresolved |
