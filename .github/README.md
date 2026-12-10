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
| **[Kejim Post][post]** · `kejim_post` | Playable · infiltration, security codes and the bridge | Included, blocked by Kejim Base |
| **Kejim Base** · `kejim_base` | Playable on an earlier build · mission testing continues | Blocked by a map leak |
| **Pit** · `pit` | Playable · duel Tavion in the original arena | Included, blocked by Kejim Base |
| **[Pit 2][pit2]** · `pit2` | Playable · JKX arena variant with revised lighting and a boss meter | [Separate development build](../tools/build/bake_pit2.py) |

The transition between the Kejim missions still needs a full playthrough on a fresh build. The remaining Outcast missions, starting with Artus Mine, and the Jedi Academy campaign are not yet playable. See [campaign coverage](../docs/dev/jkx-sp-parity.md#campaign-coverage) for the full mission list.

## Playing on Windows

You’ll need **Quake 4** and **Jedi Outcast** installed, plus several GB of free space. JKX converts the game data locally from your own copies.

> [!IMPORTANT]
> Fresh setup currently stops while compiling Kejim Base. The steps below apply to a packaged Windows build once that blocker is resolved. GitHub’s **Download ZIP** contains source code.

1. Extract the Windows x64 package into a writable folder.
2. Run `Setup-JKX.cmd` once. It checks your Steam libraries and asks you to locate either game if needed. Leave it running while it converts the maps and bakes the lighting.
3. Run `Start-JKX.cmd` for the menu, or launch a map directly from the package folder.

```bat
Start-JKX.cmd -Map kejim_post
Start-JKX.cmd -Map kejim_base
Start-JKX.cmd -Map pit
```

[Windows package notes](../tools/release/jkx/README.txt) · [Development roadmap](../docs/dev/roadmap.md#jkx-rebuild-from-the-upstream-baseline)

## Help test JKX

If a jump feels off, a duel ends strangely or Jan gets stuck, [open an issue](https://github.com/mrnuku/jkx/issues) with the map, build or commit, and steps to reproduce it. A short clip or a save from just before it happens helps us compare the same moment in Outcast.

For a closer look at the port, follow the original game functions into JKX through the [saber](../docs/dev/jkx-saber-source-inventory.md), [Force](../docs/dev/jkx-force-source-inventory.md), [Jedi AI](../docs/dev/jkx-jedi-source-inventory.md) and [mission scripting](../docs/dev/jkx-mission-source-inventory.md) reports.

## Credits and licensing

JKX is an unofficial fan project. Thanks to Raven Software and LucasArts for the Jedi Knight games, id Software for id Tech, the [OpenJK](https://github.com/JACoders/OpenJK) contributors for preserving the original game code, and themuffinator and the [openQ4 team](../README.md) for the engine and SDK foundation.

The engine and SDK-derived game code have different [licensing terms](../LICENSING.md). Retail game assets remain the property of their respective owners.

[post]: https://www.youtube.com/watch?v=skhJiA0QPHI
[pit2]: https://www.youtube.com/watch?v=n213Hskxt5c
