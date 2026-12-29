# RU0 campaign interface inventory

Source baseline at `5ec16a5367` for [RU0–RU11](roadmap/jkx.md#retained-jedi-interface-campaign).
These are authored reference states and source observations. Compare live
frames at qualification. Retail paths below are relative to the installed
title's PK3 root. Resolve the winning member before reading a menu, skip
comments and follow the active menu lists. Counting files alone includes
inactive pages and MP lists. Keep extracted art outside Git.

## Campaign menus

| State | Outcast SP | Academy SP |
|---|---|---|
| Open `ui/main.menu` | New at (115,115), 130×24. Preserve the Bespin `jk2logo.md3` preview, layered menu art and `music/cairn_bay/impbasee_explore`. | New at (36,212), 130×24. Preserve `gfx/menus/videologo`, side text artwork, background, ring and center window. |
| New game | `newgameMenu` → rank → `uiScript startgame` → Kejim Post | `newgamefirstMenu` → rank → `characterMenu` → `saberMenu` → `uiScript startgame` → Yavin1. Character Back opens `newgameMenu`. The two rank pages differ. |
| Other actions | Load, Controls, Setup, Credits and Quit. Escape opens Quit. | Load, Controls, Setup and Quit. Escape opens Quit. Exclude commented developer commands. |
| Pause | `ui/ingame.menu` routes Save, Load, Controls, Setup and Quit. Escape uses `closeingame`. | Same routes. Neither home switch belongs in this stack. |
| Datapad | Mission, Weapons, Force Powers, Inventory | Mission, Weapons, Force Powers, Moves. Preserve the animated preview. |

Both homes focus `newgamebutton`. Compare focus, accept and exit with
`sound/interface/menuroam.wav`, `sound/interface/button1.wav` and
`sound/weapons/saber/saberoff.mp3`. Preserve the title-specific font slots.
Outcast's small face uses `ocr_a`, Academy's menu definitions include
`aurabesh` and `arialnb`, and both declare `ergoec` and `anewhope`.
Use localized text and retained font metrics for labels. Keep stylized
lettering embedded in intricate art with the original artwork.

The retained `singleplayer.rui` already contains both fronts. See
[`retained_jedi.py`](../../tools/jkx/ui/retained_jedi.py) for the switch
events, scaling and visibility. [CampaignRoutes](../../src/framework/jkx/CampaignRoutes.inl)
currently checks opening `.proc` files before entering a campaign or exposing
the other title. Check cold installs before assuming a missing page.
Keep rank, handicap and crosshair actions separate from front selection.
Preserve the [U7 reference timing](jkx-ui-separation.md#retail-comparison-and-xc-handoff)
and the input and cue behavior reviewed in `13c9c7b581` and `b8b5b7f9e1`.

## Loading states

Compare both SP `cgame/cg_info.cpp` implementations of `CG_DrawInformation`
and `CG_LoadBar` in OpenJK's `codeJK2` and `code` trees against the retail
art and the prior JKX loading work in `25fdea1dcd` and `367889f16d`.

* **Outcast.** A fresh Kejim Post start puts localized `INGAME_ALONGTIME`
  over the levelshot at y=140. Check mission completion separately. The
  JK2_MODE full-restore branch draws the saved picture. The reference
  substitutes the Kejim shot for Bespin Undercity and uses
  `menu/art/unknownmap` for a missing levelshot. Preserve the map message.
* **Academy.** A fresh Yavin1 start centers `SP_INGAME_ALONGTIME` on black
  at y=140. A full restore takes the normal loading branch. Follow
  `CG_DrawLoadingScreen` and `ui/loadscreen.menu` for the framed levelshot,
  weapon and Force rows and scanline layer.
* **Progress.** In 640×480 coordinates the background is 416×32 at x=112.
  Outcast starts at y=448 and Academy at y=443. The 8-high fill begins at
  x=140, y=top+12, and extends 40 units per stage over nine stages. Check
  stages 0, 1 and 9 with the mirrored left cap and moving right cap, each
  eight units wide. Recreate simple bar geometry in the document.

[`PublishClassicLoading`](../../src/framework/jkx/Loading.inl) leaves
Outcast SP's load token empty. [ClassicLoading](../../src/framework/ClassicLoading.inl)
also requires MP art and paints directly. Giving Outcast the Academy
campaign flag alone would select the wrong background and restore logic.

## Display ownership and register links

These are existing `presentation.*` responsibilities in the
[presentation crosswalk](jkx-presentation-source-inventory.md). Preserve their
evidence independently of the rendering migration.

| Consumer | Current ownership and conversion boundary | Responsibility suffixes |
|---|---|---|
| Fronts and pause | Retained campaign pages plus native session routing. Replace simple menu lines, button rectangles, focus strips and text with retained elements. Keep video, models and detailed backplates. | `menu-lifecycle`, `menu-actions`, `menu-focus`, `menu-sound`, `menu-transitions` |
| Load and summary | Native painting. Retain levelshots, save thumbnails and complex icons as document inputs. Bind stage, text, alignment and summary rows. | `loading`, `campaign-summary`, `campaign-result` |
| Status and targeting | [ClassicHud](../../src/game/jkx/hud/ClassicHud.cpp) selects DrawHUDJK2 or DrawHUDJK3. Outcast uses dial geometry. Academy uses `ui/hud.menu` frame and tic definitions. Retain complex faces, selector icons, scope artwork and item previews. Move ticks, fills, warnings, reticle lines, counters, lock indicators, power, boss and vehicle overlays into documents. World traces and 3D previews remain native. | `hud-menu-data`, `hud-model`, `campaign-ammo-warning`, `campaign-active-powers`, `campaign-rocket-lock`, `emplaced-health` |
| Quest and mission overlays | [Notice](../../src/game/jkx/sp/hud/Notice.inl) still draws localized lines directly. Preserve the separate retained objectives, subtitles, briefing, failure, Force, mission and saber pages. Convert remaining datapad, tutorial and notice paint. Keep complex portraits. | `objective-notice`, `datapad`, `menu-paint`, `menu-text` |

For notices, compare a living player with a pending objective, simultaneous
power and objective updates, expiry, death and restore. Outcast shows the
datapad line at y=320 and optional power line at y=345. Academy centers
the objective message. Retain the OpenJK Outcast alignment option separately
from the default small-font measurement and medium-font rendering.
