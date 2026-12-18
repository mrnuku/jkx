# Four-variant implementation sharing

Source review on 2026-12-18 at `d365e7c18`. The [dashboard](jkx-sourcemap.md#implementation-sharing) counts each decision target separately. The candidate queue groups ranges by current clangd identity and location. A mapping can point to just one branch of a larger function. Review notes in [the register](../../tools/jkx/sourcemap.json) identify the caller or gate and the related Git revisions. The same receipt can support several decisions with different scopes.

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
