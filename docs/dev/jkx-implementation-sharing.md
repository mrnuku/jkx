# Implementation sharing

Source review on 2026-12-18 at `d365e7c18`. The [dashboard](jkx-sourcemap.md#implementation-sharing) counts each decision target separately. The candidate queue groups ranges by current clangd identity and location. A mapping can point to just one branch of a larger function. Review notes in [the register](../../tools/jkx/sourcemap/) identify the caller or gate and the related Git revisions. The same receipt can support several decisions with different scopes.

This pass follows mapped decisions through the active dispatch. Common execution can take different parameter values. When a branch substitutes a different rule, the scope follows the decision named in the mapping. An inactive review identifies a mapped path with no executable decision for the indicated variants. It leaves the original outcome and its evidence intact. This is source evidence only.

## Simulation and lifecycle

- `player.support`, `player.slide` and `player.touchdown` share physics entry points. Campaign support samples the floor while MP averages contacts. Campaign landing severity returns before the native MP delta test. The step solver still serves all four. See `45a5adec1` and [player support](jkx-player-source-inventory.md#player-support).
- `systems.frame` dispatches the same active list and services events. Only the MP freeze path can shift the event queue. A reference to the shift block from SP records the boundary and receives an inactive sharing review.
- `combat.shields` shares a bypass gate. Campaigns call SplitShieldDamage, Academy MP calls CheckArmorMP and Outcast MP keeps native absorption. A mode-level mapping of the gate does not imply shared damage arithmetic.
- `player.ground-ik` uses the enabled campaign rigs and the inherited Outcast MP body. Academy MP disables the terrain legs in its player definition. In `player.stride`, Academy SP handles water and material events while the other three variants delegate to the base actor.
- Spawn selection returns the campaign start before multiplayer selection. Spectators share a fallback. Academy ranked starts and team filtering use their own eligibility branches.

## Ranged weapons

- The player trigger and projectile handoff share execution. The Academy campaign pistol identity, MP charge accounting and alternate rocket guidance each have a narrower owner. Compare `d4e6f4705`, `ac18a329b` and `75dedcc61`.
- Stun baton eligibility spans both campaigns and Outcast MP. Academy MP uses melee in that slot. See `53e84cda1` and `e4998693f`.
- Detpack player rebound is multiplayer-specific. Beam and proximity mine checks share the armed-state gate, with a different Academy MP trigger deadline in `e5ec60178`. A shared launch path does not establish a separate damage or proximity callback.

## Saber combat

- Shared blade sampling and contact submission do not establish identical victim resolution. Compare `7d05a5d0b5f` for moving sweep samples and `3b394cc226d` for the MP guard return before SP break and carry decisions.
- The lock loop consumes different pressure inputs by mode (`a0d4a97874f`). Neutral attacks can also differ within MP, where Outcast draws from command time and Academy opens overhead (`eaec891ee83`).
- The direct GuardBolt path through TrySaberGuard requires a campaign player. The MP mapping for this target is inactive. DeflectBolt also has an independent volume check (`654019771da`).
- PresentAdditionalBlades requires Academy equipment in either mode, plus a usable extra blade or hilt socket (`b7a44998d85`). The ordinary blade presentation path serves both games.

## Presentation and client services

- Actor presentation can clean up cast effects in MP without ever receiving the campaign cast deadlines. Sight uses the Academy local rank. See `6df3a4798`.
- WeaponImpactEffect returns the native effect in MP before the campaign scorch projection (`ce55996c6`). That leaves the specific MP projection target inactive while native impact feedback remains available.
- The reticle shares projection and the unmounted shot trace. Team tint, spectators and the Academy skeletal trace comparison have narrower scopes (`3f2461df4`).
- Converted declarations are reviewed through their consumers. The disruptor and repeater exporters supply both titles, even when the source name refers to JK2 (`b33fa3028`, `6b7e988b7`). This does not imply equivalent firing rules.

## Campaign scripting

The SP overlap review uses live clangd ranges at `bcf6d40f1` on 2026-12-18. Each stage checks both campaign callers against Git history. Scope describes the mapped decision within the applicable variants. No runtime credit changes.

- The script interpreter, event dispatch and task machinery can serve both titles even where a particular generated request comes from one campaign. Yavin-specific progression, ceremony and alignment remain Academy decisions.
- The security camera removes itself outside Outcast. The camera implementation alone cannot qualify Academy use. The ROFF asset path likewise depends on the clips actually emitted by conversion.
- The [mission inventory](jkx-mission-source-inventory.md) retains the separate gameplay findings. The register records the relevant gate and revision for each endpoint.

## Campaign actors

- Both campaigns enter native driver removal for the legacy walker. The configured animal boarding and pilot cleanup decisions belong to Academy (`8cf49b7ee`, `4a7388cde`).
- Leader loss, specialist patrol and weapon selection narrow inside shared NPC execution. The squad refresh in `db44a174f` subtracts a dead member's rank during validation. Its Outcast officer-loss mapping covers that adjustment only.
- Native thinker rotation and contact dispatch supply shared execution. They do not prove route revalidation or specialist combat parity.

## Campaign duels

- Both titles enter Jedi combat. Academy delegates aggression, style and parry timing before the corresponding Outcast decisions (`7df69b1fc01`, `78cf7d8526d`, `1882bb22a3c`).
- The attack commit serves all four variants. The Academy campaign kata cost and boss Kyle grab remain specialized (`654019771da`, `f7ec2cda2b2`).
- The SP mapping to `CheckBodyParry` is inactive. The call in `ResolveContacts` requires multiplayer (`94fc24a2b7d`). This finding concerns that call alone.

## Campaign simulation

- Both jump paths can commit a wall pose and tangent facing. Academy checks `CheckJumpJK3` first. The separate slow-fall comparison has Academy scope. The shared write does not establish a multiplayer gravity cutoff.
- The player heal tick handles reserve exhaustion in both campaigns. Academy selects its own award amount. Speed activation shares a deadline path with an Academy-only cancellation branch.
- The wound reaction in `PlayerPain` rejects MP. By contrast, the blade trace and damage application reach the same cut-plane and location accumulation helpers after opponent filtering in both modes.

## Campaign services

- Both campaigns restore thread waits, pending runner selection and cinematic skip ownership. Restoring a pending runner relies on the saved event queue. Travel discards mismatched campaign state.
- Floor station spawn removes the entity outside Outcast. In contrast, the converted fuel pulse callback runs for both campaigns. Only Academy has a separate scheduler comparison here.
- The blaster direction fallback requires SP even though the same projectile class also handles multiplayer. Redirected bolt trail restart, shock overlay emission and positional hilt sound have wider callers.
- Shared loading, particle collision and retained input services can run across all variants. The retained save operation rejects multiplayer and cinematics.

## Multiplayer simulation

The MP overlap review follows live clangd ranges at `7b8015bef` on 2026-12-18. Each entry records its mapped decision within applicable variants, including shared execution with different retail outcomes. Existing gameplay scores and runtime evidence are retained.

- Both players enter `SpawnToPoint` and replay commands in `ClientPredictionThink`. Academy legalizes its loadout and initializes its sabers. Outcast applies bot ranks on its own arena path. The ordinary armor grant is shared, with a separate Academy Duel override.
- `BeginMove` shares jump drain and movement suppression. The Outcast regeneration clock starts from the current tick. Academy delegates to its own interval and regeneration helpers. Both still call the same Heal table, whose costs and awards differ from Academy retail.
- Both titles execute portable sentry cleanup, server admission and the native prediction loop. Shared support does not establish a retail corpse queue, password advertisement policy or a complete inactivity match.

## Multiplayer weapons

- The held MP blade pass picks a first body hit in both titles. Academy takes its own damage branch. The separate per-victim comparison concerns Academy accounting.
- After interception the MP resolver skips the campaign guard-break roll. The shared skip is active in both titles. The mapped Academy knockaway transition itself is inactive.
- Both players check binocular readiness. Only Outcast rejects a drawn saber here (`e09a8af62`). The toggle comparison follows the MP flight and prediction gates inside the broader activation helper.
- Projectile explosion, muzzle placement and projectile preparation also have campaign callers. That wider execution does not extend MP balance rules to SP.

## Multiplayer bots and modes

- Both bot controllers scan, prioritize commands and limit turns. Outcast uses its simple throw branch. Academy selects stance and guard in `SaberCombatHandlingJK3` and extends bot userinfo with hilts, colors and Force choices (`1a8d7ea07`, `1b686ad6b`).
- The match loop checks ordinary limits and ties in both titles. Power Duel termination and the casual Duel score adjustment are Academy decisions (`3e60a72df`, `b4001b700`).
- Native flag handling admits either title under the flag game type. Only the Academy converter advertises CTF here. Shared runtime handling does not establish a playable Outcast CTF map or the Academy pickup bonus in Outcast.

## Multiplayer presentation

- The MP client pickup event drives both arena notification paths. Campaign arsenal feedback has separate writes. The retained auto-switch preference is available across modes.
- BSE segment timing also serves SP explosions. The narrower smoke-puff comparison tracks MP thermal sprites, even though campaigns use the same particle facilities.
- The demo library can enumerate campaign captures alongside multiplayer recordings. The MP review follows network entries through selection and playback. It grants no additional SP responsibility.

## Match and bot boundaries

The remaining reviews start at `64a3652d1` on 2026-12-18 and cover individual titles, individual variants and three-variant overlaps. Scope follows the active decision within the applicable variants. Git line history and clangd callers are checked against the runtime gates and native conversion paths.

- Ordinary Duel queue maintenance and promotion serve both titles. Casual live vacancy filling, tournament adjustments and Power Duel require Academy. See `476d572b6` and `4928651d1`.
- Both FFA command loops reach hazard escape. For CTF, `UsesArenaCommands` admits only Academy, so Outcast reaches native objective selection through `UpdateGoal`. This is a source comparison of the dispatch path, without a new Outcast CTF map test.
- The Academy team spawn selector serves Siege and Academy CTF. Siege target use, delayed brush death and replication remain specific to the converted Academy mode.

## NPC boundaries

- Both campaigns apply scripted movement speed in `AnimMove` and `RVMasterMove` (`654019771`). The native AAS hull check also has callers in both campaigns. Its mapped route-size requirement covers Academy actors.
- A shared rifle clearance query supplies several infantry paths. Only Academy consumes the result for formation kneeling (`e4998693f`).
- The Outcast probe, interrogator, sentry and Gonk spawn paths exclude Academy. Shared flight or navigation facilities alone cannot establish Academy dispatch.

## Combat and equipment boundaries

- Academy hilt slot resolution admits both campaign equipment and multiplayer loadouts. Campaign restoration remains SP only (`62ee35f4154`).
- MP contact processing continues before either `CanDropHeldSaber` call. The mapped MP disarm velocity helper is inactive even though campaign contacts reach the same function (`b0e0bdd2b83`).
- Shared per-victim contact storage has wider callers than the accumulation comparison. The register keeps the applicable variants of each responsibility separate from the broader helper (`7d05a5d0b5f`).

## Player and campaign boundaries

- The actor frame-command and footstep path reaches all four variants. Academy character conversion supplies events through Jaden inheritance, while the Kyle rig feeds Outcast campaign and bot models.
- Both MP players enter model setup. `SetupGameModelJK3MP` returns immediately for Outcast, before userinfo-based Academy model replacement. Campaign character selection and cinematic substitution follow a different owner.
- Slow fall uses a campaign flag or an MP wall clock. The 500 ms cutoff belongs to MP. The three-variant comparison excludes Outcast SP without implying the shared gravity code cannot run there.
- Both campaigns initialize the script program and support camera vectors. Kejim grants the crystal runner switch. Academy supplies the navigation insertion, character selection and mission selection requests.
- Legacy walkers use `DriveATST` and `FireATST`. Configured Academy mounts instead process seat input, rider attachment, hover and weapon recharge through the nonlegacy path.

## World and presentation boundaries

- In Classic MP the Outcast draw path returns before pickup lookup. Academy evaluates the deadline and icon gate, but the reviewed arena items supply no icon and the battery pickup is campaign-only. The MP fade itself remains inactive.
- A single door can reach native team synchronization without propagating state to another leaf. Kejim Base supplies linked leaves. Academy conversion defers team doors and rejects the authored lock flag, leaving the mapped Academy MP unlock and multi-leaf decisions inactive.
- The retained rendering loop supports both modes. A particular text binding may still have only one producer. For example, the weapon selector text binding here is Outcast campaign data (`38bdc6872`).

The [variant breakdown](jkx-sourcemap.md#sharing-by-variant) counts active mapped decisions per participant. A three-variant decision can supply a same-mode counterpart to two participants and other sharing to the third. The same target can therefore appear in more than one row.

## Force consolidation on 2026-12-19

At 1bbf96d8c the Force row counted two four-way targets, both pointing at the same selector cycle. The [Force campaign](jkx-force-source-inventory.md#force-batch-qualification) through a66989632 has eight four-way targets across four distinct functions. The new shared decisions are the Lightning bounds and cone test, the owned-projectile exception and Force binding lookup. Each appears on both an SP and an MP mapping. The count measures mappings and should not be read as eight distinct gameplay rules.

| Scope in Force row | Before | After |
|---|---:|---:|
| All four | 2 | 8 |
| Both SP only | 39 | 41 |
| Both MP only | 32 | 41 |

[Campaign spending](jkx-force-source-inventory.md#campaign-reserve) preserves the energy sampled by each ability. [MP regeneration](jkx-force-source-inventory.md#multiplayer-recovery) shares the amount and saturation policy, with separate clocks. [MP hand state and Grip](jkx-force-source-inventory.md#multiplayer-policy) moved to the active common owner. A retained Outcast rule reached by Academy can still be a gameplay discrepancy. Sharing alone does not raise an outcome score.

## Register storage

Use `sourcemap_blocks.render_links` for schema 5 block writes. It keeps active mappings readable, each descriptor on one line and each historical review on its own line. The writer verifies that the entire parsed document matches the intended register before replacing the file. Keep previous descriptors, dependency impacts and sharing evidence. Compact formatting preserves a single register for joins across subsystems.

The [register directory](../../tools/jkx/sourcemap/) groups responsibilities by subsystem. World uses four files by the first letter after `world.` in each ID (a–f, g–m, n–s and t–z). Each file keeps whole responsibilities with their block history. The index retains global source pins, discovery evidence and the ordered IDs used to join those files. Edit a responsibility in its subsystem file. For additions or removals, update the index order too. Use `sourcemap_store.load()` to read the complete register. Writers validate subsystem names and membership and skip unchanged files. The browser continues to export a single local JSON snapshot.
