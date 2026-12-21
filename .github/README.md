# JKX

**Jedi Outcast and Jedi Academy on id Tech 4**, built on [openQ4](https://github.com/themuffinator/openQ4).

**[Join the JKX Discord][discord]** for development updates, playtesting and modding discussions.

[![Watch the Pit 2 duel on YouTube. Kyle Katarn faces Tavion in the glow of their blue and red lightsabers.](../assets/docs/jkx/pit2.jpg)][pit2]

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

Only fully implemented outcomes earn credit. **Common** measures completion across all four variants. **SP** and **MP** compare both games in that mode. Each column includes only outcomes registered for every variant in its group and awards their weight only when all of them implement the outcome. A dash means no eligible outcomes.

🟢 ≥60% · 🟡 40–59% · 🟠 20–39% · 🔴 <20%

| Subsystem | Common | SP | MP | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 🟢 78.5% | 🟢 93.1% | 🟢 74.7% | 🟢 93.1% | 🟢 89.5% | 🟢 88.0% | 🟢 74.0% |
| Combat | 🟢 86.7% | 🟢 95.2% | 🟢 89.5% | 🟢 95.2% | 🟢 89.5% | 🟢 95.8% | 🟢 86.4% |
| World entities | 🔴 3.2% | 🔴 7.4% | 🔴 4.3% | 🟠 23.4% | 🔴 7.1% | 🔴 8.6% | 🔴 6.5% |
| Presentation | 🔴 3.7% | 🔴 9.2% | 🔴 3.6% | 🔴 11.0% | 🔴 6.4% | 🔴 9.6% | 🔴 3.8% |
| Game systems | 🟠 39.3% | 🟢 63.0% | 🟠 36.7% | 🟢 66.7% | 🟡 40.0% | 🟢 63.0% | 🟠 28.9% |
| NPCs | 🔴 0.0% | 🟠 20.8% | 🔴 0.0% | 🟠 30.7% | 🟠 33.3% | 🟠 20.7% | 🔴 0.0% |
| Jedi AI | 🔴 0.0% | 🟡 41.3% | 🔴 0.0% | 🟢 89.1% | 🔴 0.0% | 🟠 36.8% | 🔴 0.0% |
| Saber | 🔴 10.8% | 🟠 39.6% | 🔴 8.8% | 🟢 68.2% | 🟡 43.9% | 🟠 25.2% | 🔴 6.8% |
| Weapons | 🟠 28.8% | 🟡 40.9% | 🟠 30.1% | 🟡 44.8% | 🟡 46.6% | 🟡 43.6% | 🟠 27.6% |
| Force | 🔴 5.0% | 🟠 29.0% | 🔴 7.1% | 🟠 34.8% | 🟠 21.2% | 🟡 43.7% | 🟠 23.1% |
| Mission scripting | 🔴 0.0% | 🟠 34.0% | 🔴 0.0% | 🟠 39.4% | 🔴 0.0% | 🟠 36.7% | 🔴 0.0% |
| Networking | — | 🔴 0.0% | 🟠 26.3% | 🔴 0.0% | 🟡 42.1% | 🔴 0.0% | 🔴 18.5% |
| Game modes | 🔴 0.0% | 🔴 0.0% | 🔴 7.7% | 🔴 0.0% | 🔴 7.0% | 🔴 0.0% | 🔴 12.5% |
| Bots | — | — | 🟠 21.1% | — | 🟠 27.5% | — | 🔴 18.6% |
| Vehicles | — | 🟠 28.6% | — | 🟠 28.6% | 🔴 0.0% | 🟠 32.5% | 🔴 0.0% |
| **Overall** | **20.8%** | **30.4%** | **19.1%** | **40.6%** | **28.8%** | **29.9%** | **12.9%** |

The [implementation sharing audit](../docs/dev/jkx-sourcemap.md#implementation-sharing) separately tracks 723 decisions shared across all four variants, 881 shared only by the two campaigns and 585 shared only by the two multiplayer games. See the [map tracker](#playable-map-tracker) for playability.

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
