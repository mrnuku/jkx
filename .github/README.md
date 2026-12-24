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

The table uses [sourcemap revision `e8ec70f`](https://github.com/mrnuku/jkx-sourcemap/tree/e8ec70fa9e87629ba4b9c93291fe2e2b2c92739d). **Common** measures completion across all four variants. **SP** and **MP** compare both games in that mode. Each column includes only outcomes registered for every variant in its group and awards their weight only when all of them fully implement the outcome. A dash means no eligible outcomes.

🟢 ≥60% · 🟡 40–59% · 🟠 20–39% · 🔴 <20%

| Subsystem | Common | SP | MP | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 🟢 78.5% | 🟢 93.1% | 🟢 74.7% | 🟢 93.1% | 🟢 91.4% | 🟢 89.3% | 🟢 75.5% |
| Combat | 🟢 86.7% | 🟢 95.2% | 🟢 89.5% | 🟢 95.2% | 🟢 89.5% | 🟢 95.8% | 🟢 95.5% |
| World entities | 🟢 85.5% | 🟢 89.3% | 🟢 87.1% | 🟢 95.0% | 🟢 92.9% | 🟢 87.1% | 🟢 82.2% |
| Presentation | 🔴 16.8% | 🟠 25.7% | 🔴 19.5% | 🟠 29.5% | 🟠 22.8% | 🟠 25.8% | 🟠 21.6% |
| Game systems | 🟢 78.6% | 🟢 96.3% | 🟢 73.3% | 🟢 96.3% | 🟢 80.0% | 🟢 96.3% | 🟢 73.7% |
| NPCs | 🟢 66.7% | 🟢 75.7% | 🟢 66.7% | 🟢 78.0% | 🟢 100.0% | 🟢 70.7% | 🟠 27.6% |
| Jedi AI | 🔴 0.0% | 🟢 63.0% | 🟢 100.0% | 🟢 93.5% | 🟢 100.0% | 🟢 61.4% | 🟠 34.8% |
| Saber | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 100.0% | 🟢 99.2% |
| Weapons | 🟢 80.8% | 🟢 95.5% | 🟢 83.6% | 🟢 97.0% | 🟢 91.8% | 🟢 94.9% | 🟢 82.8% |
| Force | 🟢 83.3% | 🟢 100.0% | 🟢 86.9% | 🟢 100.0% | 🟢 97.0% | 🟢 100.0% | 🟢 88.0% |
| Mission scripting | 🟢 66.7% | 🟢 73.8% | 🟢 75.0% | 🟢 75.7% | 🟢 75.0% | 🟢 74.9% | 🟢 61.0% |
| Networking | — | 🟢 100.0% | 🟢 94.7% | 🟢 100.0% | 🟢 94.7% | 🟢 100.0% | 🟢 85.2% |
| Game modes | 🔴 0.0% | 🟡 50.0% | 🟢 75.0% | 🟡 50.0% | 🟢 83.7% | 🟡 50.0% | 🟢 81.5% |
| Bots | — | — | 🟢 100.0% | — | 🟢 100.0% | — | 🟢 97.7% |
| Vehicles | — | 🟢 85.7% | — | 🟢 85.7% | 🔴 0.0% | 🟡 57.5% | 🟡 44.4% |
| **Overall** | **64.2%** | **73.7%** | **67.3%** | **77.3%** | **71.7%** | **72.6%** | **59.3%** |

The [implementation sharing audit](../docs/dev/jkx-sourcemap.md#implementation-sharing) covers 9,958 mapped targets. Of these, 1,661 are shared across all four variants, 2,298 only by the two campaigns and 1,841 only by the two multiplayer games. See the [map tracker](#playable-map-tracker) for playability.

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
