# JKX

**Jedi Outcast and Jedi Academy on id Tech 4**, built on [openQ4](https://github.com/themuffinator/openQ4).

**[Join the JKX Discord][discord]** for development updates, playtesting and modding discussions.

<p align="center">
  <img src="../assets/icons/jkx.svg" alt="JKX" width="320">
</p>

**Watch gameplay** · [Kejim Post — Infiltrating the Imperial outpost][post] · [Pit 2 — Kyle Katarn vs. Tavion][pit2] · [Yavin 4 — Jedi Academy’s opening mission][yavin]

*Once upon a midnight dreary, while I strafed, both weak and weary,*<br>
*Over one more bottomless pit in a galaxy far away…*

JKX is a community game port with a simple goal. Keep the movement, Force powers and lightsaber combat as close to the original games as possible. Bring Quake 4’s dynamic lighting, real-time shadows and physics into the worlds Raven built.

The first stop is **Jedi Outcast single-player**. Follow Jan into the Imperial outpost on Kejim, or take on Tavion in the Pit. Watch the shadows move across the floor as you swing your saber.

## Playable map tracker

**Playable** means we’ve played the map in a development build. Campaign completion and fresh installation are tracked separately.

| Map | Gameplay | Fresh Windows setup |
| --- | --- | --- |
| **[Kejim Post][post]** · `kejim_post` | Playable · infiltration, security codes and the bridge | Included as a standalone mission |
| **Kejim Base** · `kejim_base` | Playable on an earlier build · mission testing continues | Temporarily excluded due to a map leak |
| **Pit** · `pit` | Playable · duel Tavion in the original arena | Included |
| **[Pit 2][pit2]** · `pit2` | Playable · JKX arena variant with revised lighting and a boss meter | Included with editable map |
| **[Yavin 4][yavin]** · `yavin1`, `yavin1b` | Playable · Jaden and Rosh cross the jungle to reach the Jedi Academy | Development build only |

The transition between the Kejim missions still needs a full playthrough on a fresh build. The remaining Outcast missions, starting with Artus Mine, and the rest of the Jedi Academy campaign are still in development. See [campaign coverage](../docs/dev/jkx-sp-sourcemap.md#campaign-coverage) for the full mission list.

## Playing on Windows

You’ll need **Quake 4** and **Jedi Outcast** installed, plus several GB of free space. JKX converts the game data locally from your own copies.

> [!IMPORTANT]
> Use the Windows x64 package. GitHub’s **Download ZIP** contains source code. This build ends at Kejim Post and does not continue into Kejim Base.

1. Extract the Windows x64 package into a writable folder.
2. Run `Setup-JKX.cmd` once. It checks your Steam libraries and asks you to locate either game if needed. Leave it running while it converts the maps and checks the included lighting pack.
3. Run `Start-JKX.cmd` for the menu, or launch a map directly from the package folder.

```bat
Start-JKX.cmd -Map kejim_post
Start-JKX.cmd -Map pit
Start-JKX.cmd -Map pit2
```

[Windows package notes](../tools/release/jkx/README.txt) · [Development roadmap](../docs/dev/roadmap.md#jkx-rebuild-from-the-upstream-baseline)

## Gameplay port progress

The [gameplay sourcemap](../docs/dev/jkx-sourcemap.md) tracks **1,383 responsibilities across 15 subsystems** in Jedi Outcast (JK2) and Jedi Academy (JK3), for single-player (SP) and multiplayer (MP).

The table uses [sourcemap revision `f2656c8`](https://github.com/mrnuku/jkx-sourcemap-db/tree/f2656c83c45a2c8abde256dbe096a482ea0eebe6). **Common** covers all four variants. **SP** and **MP** compare both games in one mode. **JK2** and **JK3** compare both modes of one game. Each column counts only outcomes registered for every variant in its group. An outcome earns its weight only when all those variants fully implement it. A dash means no eligible outcomes.

🟢 ≥60% · 🟡 40–59% · 🟠 20–39% · 🔴 <20%

| Subsystem | Common | SP | MP | JK2 | JK3 | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 🟢 91.9% | 🟢 98.3% | 🟢 93.2% | 🟢 91.9% | 🟢 92.0% | 🟢 98.3% | 🟢 95.1% | 🟢 96.0% | 🟢 93.1% |
| Combat | 🟢 93.3% | 🟢 100.0% | 🟢 94.7% | 🟢 93.3% | 🟢 100.0% | 🟢 100.0% | 🟢 94.7% | 🟢 100.0% | 🟢 100.0% |
| World entities | 🟢 95.2% | 🟢 90.9% | 🟢 95.7% | 🟢 95.2% | 🟢 90.1% | 🟢 95.0% | 🟢 95.7% | 🟢 89.2% | 🟢 94.4% |
| Presentation | 🟢 77.2% | 🟢 82.9% | 🟢 84.6% | 🟢 77.8% | 🟢 78.6% | 🟢 83.3% | 🟢 83.1% | 🟢 83.9% | 🟢 84.8% |
| Game systems | 🟢 85.7% | 🟢 96.3% | 🟢 80.0% | 🟢 85.7% | 🟢 88.2% | 🟢 96.3% | 🟢 86.7% | 🟢 96.3% | 🟢 84.2% |
| NPCs | 🟢 100.0% | 🟢 89.9% | 🟢 100.0% | 🟢 100.0% | 🟢 84.5% | 🟢 91.5% | 🟢 100.0% | 🟢 91.3% | 🟢 82.3% |
| Jedi AI | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 97.8% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 97.8% |
| Saber | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 99.1% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 99.2% |
| Weapons | 🟢 94.2% | 🟢 98.5% | 🟢 95.9% | 🟢 94.2% | 🟢 92.9% | 🟢 98.5% | 🟢 95.9% | 🟢 98.7% | 🟢 95.4% |
| Force | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% |
| Mission scripting | 🟢 100.0% | 🟢 97.6% | 🟢 100.0% | 🟢 100.0% | 🟢 94.9% | 🟢 97.6% | 🟢 100.0% | 🟢 97.8% | 🟢 96.6% |
| Networking | — | 🟢 100.0% | 🟢 100.0% | — | — | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% |
| Game modes | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% |
| Bots | — | — | 🟢 100.0% | — | — | — | 🟢 100.0% | — | 🟢 97.7% |
| Vehicles | — | 🟢 85.7% | — | — | 🟢 78.1% | 🟢 85.7% | 🔴 0.0% | 🟢 90.0% | 🟢 83.3% |
| **Overall** | **89.8%** | **92.9%** | **93.3%** | **89.9%** | **89.1%** | **93.8%** | **92.9%** | **93.2%** | **91.6%** |

The [implementation sharing audit](../docs/dev/jkx-sourcemap.md#implementation-sharing) covers 13,673 mapped targets. Of these, 2,225 are shared across all four variants, 2,686 only by the two campaigns and 2,373 only by the two multiplayer games. See the [map tracker](#playable-map-tracker) for playability.

## Help test JKX

If a jump feels off, a duel ends strangely or Jan gets stuck, [open an issue](https://github.com/mrnuku/jkx/issues) with the map, build or commit, and steps to reproduce it. A short clip or a save from just before it happens helps us compare the same moment in Outcast.

For a closer look at the port, follow the original game functions into JKX through the [saber](../docs/dev/jkx-saber-source-inventory.md), [Force](../docs/dev/jkx-force-source-inventory.md), [Jedi AI](../docs/dev/jkx-jedi-source-inventory.md) and [mission scripting](../docs/dev/jkx-mission-source-inventory.md) reports.

## Credits and licensing

JKX is an unofficial fan project. Thanks to Raven Software and LucasArts for the Jedi Knight games, id Software for id Tech, the [OpenJK](https://github.com/JACoders/OpenJK) contributors for preserving the original game code, and themuffinator and the [openQ4 team](../README.md) for the engine and SDK foundation.

The engine and SDK-derived game code have different [licensing terms](../LICENSING.md). Retail game assets remain the property of their respective owners.

[post]: https://www.youtube.com/watch?v=skhJiA0QPHI
[pit2]: https://www.youtube.com/watch?v=n213Hskxt5c
[yavin]: https://www.youtube.com/watch?v=aAePzgshhW0
[discord]: https://discord.gg/XymwAeknS
