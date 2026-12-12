# Match rules

ClientSpawn also exists in SP. Team membership, scoring and match termination require MP game rules. Q4 owns session lifecycle. Jedi duel rotation, team scoring and respawn policy remain unported.

<!-- variants -->
## Four-way source candidates

Exact leaf names from cited retail definitions and subsystem entry points. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK |
|---|---|---|---|---|---|
| `AddScore` | [g_combat.cpp L97](../../references/OpenJK/codeJK2/game/g_combat.cpp#L97) | [g_combat.c L540](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L540) | [g_combat.cpp L111](../../references/OpenJK/code/game/g_combat.cpp#L111) | [g_combat.c L456](../../references/OpenJK/codemp/game/g_combat.c#L456) | - |
| `CheckExitRules` | - | [g_main.c L1478](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1478) | - | [g_main.c L1915](../../references/OpenJK/codemp/game/g_main.c#L1915) | - |
| `ClientSpawn` | [g_client.cpp L1519](../../references/OpenJK/codeJK2/game/g_client.cpp#L1519) | [g_client.c L1536](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1536) | [g_client.cpp L2119](../../references/OpenJK/code/game/g_client.cpp#L2119) | [g_client.c L3090](../../references/OpenJK/codemp/game/g_client.c#L3090) | - |
| `Team_CheckItems` | - | - | - | - | - |
