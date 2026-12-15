# Match rules

ClientSpawn also exists in SP. Team membership, scoring and match termination require MP game rules. Q4 owns session lifecycle. Jedi duel rotation, team scoring and respawn policy remain unported.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-parity.md#reproduction) for this subsystem. Name matches require semantic review.

## Academy multiplayer specialization

JK2MP duel rotation cannot represent the one-versus-two admission in G_PowerDuelCount. Siege class admission precedes loadout assignment. SiegeObjectiveCompleted operates on server round state. SP campaign objectives remain independent. Tatooine City advertises FFA and Team FFA, Bespin Courtyard supports both duel variants, Imperial Drop Zone supports CTF and Korriban supplies six objectives.

### Tatooine City conversion

The native converter now resolves the mp/ prefix inside Academy archives, verifies BSP identity and emits DM and Team DM declarations. Academy arena worldspawn carries the title without SP player substitution. Existing pickup coverage yielded 29 items on FFA3. Additional item classes, moving platforms and complete mode filtering still require review.

The first dmap reached the void from entity 114, baked_md3_13 (wall_tanks02) at (2912, -300, -64.000008). The three-point trace ends at (2952, -256, -76). Preserve maps/jk3/ffa3.lin in the conversion profile. No flood suppression or geometry edits were applied.

The emission reader now accepts PNG. The opaque environment backing and its mask retain their order through the native cubemap path. A single depth-writing vertex grate with inverse alpha uses perforated coverage. FFA1 names a nonexistent ylight_blue_red emission image. Only when an explicit emission lookup fails may the converter use the authored editor image, with a warning. A missing editor image still fails conversion.
