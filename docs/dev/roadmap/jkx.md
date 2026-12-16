# JKX-R05 gameplay parity and Academy integration

This is the acceptance detail for [JKX-R05](../roadmap.md#jkx-rebuild-from-the-upstream-baseline). The 60% milestone is a decision point for the remaining port. It makes no release or campaign completion claim.

## Upstream integration — 2026-12-16

Advanced `upstream/openq4` from `9453fe45b` to `846507f84` and merged into JKX from `0fc0987e4`. The combined renderer API is 43 and game API is 69. Keep the staged modules together. The Windows clang-cl Release build, BSP and archive material fixtures, desktop and Android console input fixtures and module contract checks passed. The staged client, dedicated server, OpenGL renderer, JKX game DLL and package matched the build by SHA-256.

The isolated Kejim Post smoke reached gameplay at (1692, -1692, -3.8) with 49 view lights and shut down cleanly. The optional `jkxStatus` command was unavailable. Shadow mapping remained off, so this run leaves the Yavin shadow crash unqualified.

## Phase 1 — Establish coverage

Begin with JK2MP bots on FFA Raven. Trace spawn, waypoint selection, navigation, pickups, opponent selection, combat and respawn through a live match. Record which decisions come from bot AI and which run through the same command path as human players. Continue with match rules, team objectives and multiplayer loadouts. Carry gaps into the inventory even when they require Academy content to exercise.

The [Imperial Labs qualification](../jkx-mp-sourcemap.md#imperial-labs-ffa-trials-2026-12-13) records six FFA runs. Outstanding work includes recovery after repeated item goals, sustained equipment use, reaction and aim differences, and remote presentation.

In parallel with this sequence, establish the dashboard baseline. Use the [four-reference inventory](../jkx-sourcemap.md#subsystems), its fourteen subsystem crosswalks, the [JK2MP semantic review](../../../tools/jkx/jk2mp_crosswalk.txt) and the [SP](../jkx-sp-sourcemap.md) and [MP](../jkx-mp-sourcemap.md) evidence. Include vehicles, customization and loadouts explicitly even where no dedicated report exists. Give each responsibility one primary owner and link secondary consumers.

## Dashboard implementation plan

The [generated dashboard](../jkx-sourcemap.md) now covers the fourteen source areas. The first [register](../../../tools/jkx/sourcemap.json) pass spans all fourteen, including Academy objectives, dials and datapad pages. The audit preserves numbered Outcast SP row IDs and MP semantic links separately from scored outcomes. Review adjacent or partial mappings before assigning credit. Registration of the remaining responsibilities and approval of the four denominators are still open.

Run the [reproduction commands](../jkx-sourcemap.md#reproduction) after updating a crosswalk. Run `python tools/tests/jkx_sourcemap_dashboard.py` for the scoring checks. The local `--audit` export lists assignments, including unmapped functions. Treat file-level subsystem labels as review suggestions. A Force decision in a saber file can have a different primary owner.

The second register pass covers 81 responsibilities, including MP holdables, saber specials, infantry and Jedi decisions, cinematic scheduling and the Yavin tree sequence. Use `outcomeEvidence` to link a later result to just the affected outcome. For example, the later Speed test establishes walking speed after natural expiry while the earlier test still supplies activation and cancellation evidence. Neither establishes sustained running acceleration.

The third pass brings the register to 210 responsibilities. It expands squad and droid behavior, mission tasks, movement, saber contact and flight, and distinguishes the [ordinary leap](../../../tools/jkx/sourcemap.json) from Academy's hilt and style choices. The MP detpack entry now includes the later zero-ammo selection test. Historical runs remain dated evidence. Review the unresolved Academy candidates and remaining unassigned definitions before approving scope.

The fourth pass reaches 330 responsibilities. The [Outcast crosswalk coverage table](../jkx-sourcemap.md#outcast-crosswalk-coverage) tracks assignments for each numbered SP report and the MP semantic crosswalk. All 497 distinct paired SP definitions and 175 mapped MP definitions have assignments. The network, match rules and bot reports also supply unnumbered findings on replay, respawn, scoring and route choices. Use the audit export to review unassigned definitions outside the structured pairings. Keep Academy name matches unresolved until their callers and decisions have been compared.

For each new entry, give the parent a stable ID and every variant the same outcome keys. Record retail definitions as `relative/path:symbol` and the implementation as `src/path:Class::Method`. Append `@line` only for ambiguous definitions. List explicitly reviewed symbols in `reviewed`. A candidate link alone earns no review credit. Use `recorded` for historical gameplay, `passed` for a verified baseline, and `failed` or `stale` when evidence no longer holds.

After reviewing every assignment and exclusion, copy the variant's audit scope hash into `approvedScope`. For the next comparison retain the old hash and exact implemented weight in `previous` under that variant as `scope` and `implemented`. A changed denominator requires a fresh review. The dashboard suppresses the delta across different scopes.

1. **Define the input.** Maintain a versioned responsibility register under `tools/jkx/` keyed by stable behavior ID and variant. Record subsystem, parent weight, applicability and reason, retail revision and pairing references, JKX owner, ownership classification, required outcomes, implementation status, remaining branches, fixture and gameplay evidence with revision. Preserve historical IDs across file moves.
2. **Pilot the mapping.** Start with bot navigation, Force jump and saber contact. Include a shared decision, a title override and a native Q4 service. Map many functions to one outcome or one function to multiple outcomes as appropriate. Reconcile overlapping scopes in the JK2MP report. Its 141 counterparts among 360 selected definitions measure source relationships only.
3. **Establish scope.** Extend the inventory tooling to associate every indexed retail gameplay definition with a responsibility or a reviewed exclusion. Track inactive code, duplicate definitions and unknown ownership separately. Review all four variants before freezing weights and scope. Publish counts and gaps while a baseline is incomplete. Withhold percentages for incomplete variants.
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

## Phase 2 — Academy port order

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

Use the end of step 6 as the first playable Jaden review. Resolve blocking dependencies earlier when needed, including scripts required to reach a test encounter. Keep full subsystem qualification in its owning row. For each change, compare fixed inputs and decisions, then exercise the result in the existing staged runtime. Recheck affected Outcast paths on Kejim Post, Pit, Pit2 or FFA Raven and Academy paths on Yavin or suitable Academy content.

Step 1 evidence is in [Academy character qualification](../jkx-sp-sourcemap.md#academy-character-qualification). Six configurable families, shared skeleton checks, save restore and the opening transition passed. Death, restart and independent content staging still need qualification.

## Phase 3 — 60% architecture review

Require all of the following before declaring the milestone reached.

- All four source inventories are reproducible. Every indexed definition has a responsibility or documented disposition. List unresolved semantics and their owners.
- Every major applicable system has a working path. A stub, registration or asset conversion alone cannot satisfy this gate.
- Each of JK2SP, JK2MP, JK3SP and JK3MP independently reaches at least 60% implementation by unrounded weight. A stronger variant cannot offset another.
- Record representative playable SP progression and MP sessions for both titles, including player control, combat and a transition or respawn. Report verification coverage and failed or stale checks separately.
- Publish remaining outcomes by subsystem, impact and dependency. Review duplicated decisions, shared SDK changes, specialization boundaries, performance and regressions. Use the evidence to prioritize targeted refactors, missing behavior and qualification toward 100% in the existing roadmap.
