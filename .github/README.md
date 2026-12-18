# JKX

**Jedi Outcast and Jedi Academy on id Tech 4**, built on [openQ4](https://github.com/themuffinator/openQ4).

[![Watch the Pit 2 duel on YouTube. Kyle Katarn faces Tavion in the glow of their blue and red lightsabers.](../assets/docs/jkx/pit2.jpg)][pit2]

**Watch gameplay** · [Kejim Post — Infiltrating the Imperial outpost][post] · [Pit 2 — Kyle Katarn vs. Tavion][pit2]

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

The transition between the Kejim missions still needs a full playthrough on a fresh build. The remaining Outcast missions, starting with Artus Mine, and the Jedi Academy campaign are not yet playable. See [campaign coverage](../docs/dev/jkx-sp-sourcemap.md#campaign-coverage) for the full mission list.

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

Only fully implemented outcomes count toward these weighted percentages. See the [map tracker](#playable-map-tracker) for playability. A dash means no outcomes are registered.

🟢 ≥60% · 🟡 40–59% · 🟠 20–39% · 🔴 <20%

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|
| Player | 🟡 48.3% | 🟠 38.9% | 🟠 33.5% | 🟠 26.5% |
| Combat | 🟠 26.2% | 🔴 2.6% | 🔴 10.4% | 🔴 6.8% |
| World entities | 🟠 23.4% | 🔴 7.1% | 🔴 8.6% | 🔴 6.5% |
| Presentation | 🔴 8.7% | 🔴 4.4% | 🔴 6.5% | 🔴 2.1% |
| Game systems | 🟡 46.3% | 🟠 36.7% | 🟠 38.9% | 🟠 28.9% |
| NPCs | 🟠 28.0% | 🟠 33.3% | 🔴 18.6% | 🔴 0.0% |
| Jedi AI | 🟢 89.1% | 🔴 0.0% | 🟠 36.8% | 🔴 0.0% |
| Saber | 🟢 65.6% | 🟡 42.6% | 🟠 24.4% | 🔴 5.2% |
| Weapons | 🟡 44.8% | 🟡 46.6% | 🟡 43.6% | 🟠 27.6% |
| Force | 🟠 34.8% | 🟠 21.2% | 🟡 40.2% | 🔴 17.6% |
| Mission scripting | 🟠 32.9% | 🔴 0.0% | 🟠 30.5% | 🔴 0.0% |
| Networking | 🔴 0.0% | 🟡 42.1% | 🔴 0.0% | 🔴 18.5% |
| Game modes | 🔴 0.0% | 🔴 7.0% | 🔴 0.0% | 🔴 10.9% |
| Bots | — | 🟠 22.5% | — | 🔴 14.0% |
| Vehicles | 🟠 28.6% | 🔴 0.0% | 🟠 32.5% | 🔴 0.0% |
| **Overall** | **33.6%** | **20.8%** | **22.2%** | **7.8%** |

## Help test JKX

If a jump feels off, a duel ends strangely or Jan gets stuck, [open an issue](https://github.com/mrnuku/jkx/issues) with the map, build or commit, and steps to reproduce it. A short clip or a save from just before it happens helps us compare the same moment in Outcast.

For a closer look at the port, follow the original game functions into JKX through the [saber](../docs/dev/jkx-saber-source-inventory.md), [Force](../docs/dev/jkx-force-source-inventory.md), [Jedi AI](../docs/dev/jkx-jedi-source-inventory.md) and [mission scripting](../docs/dev/jkx-mission-source-inventory.md) reports.

## Credits and licensing

JKX is an unofficial fan project. Thanks to Raven Software and LucasArts for the Jedi Knight games, id Software for id Tech, the [OpenJK](https://github.com/JACoders/OpenJK) contributors for preserving the original game code, and themuffinator and the [openQ4 team](../README.md) for the engine and SDK foundation.

The engine and SDK-derived game code have different [licensing terms](../LICENSING.md). Retail game assets remain the property of their respective owners.

[post]: https://www.youtube.com/watch?v=skhJiA0QPHI
[pit2]: https://www.youtube.com/watch?v=n213Hskxt5c
