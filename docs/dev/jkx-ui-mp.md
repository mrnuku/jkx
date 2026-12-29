# Classic multiplayer interface inventory

[RU0](roadmap/jkx.md#retained-jedi-interface-campaign) source baseline at
`5ec16a5367`. These are reference states and code paths. The most recent
prior loopback evidence is in the [presentation crosswalk](jkx-presentation-source-inventory.md).

## Retail inputs

The installed base archives contain 35 distinct Outcast MP menu paths
under `ui/jk2mp/` and 49 Academy paths under `ui/jamp/` after overrides.
These counts include secondary and in-game pages. Use the actual lists
to establish reachability. Both titles supply their main, Play and
in-game definitions in `assets1.pk3`. Resolve every dependency separately.

| State | JK2MP | JK3MP |
|---|---|---|
| Front and pause lists | `ui/jk2mpmenus.txt`, `ui/jk2mpingame.txt` | `ui/jampmenus.txt`, `ui/jampingame.txt` |
| `main.menu` | Play, Rules, Controls, Setup, Exit and credits action. Play opens `multiplayermenu`. | Play, Profile, Controls, Setup, Exit and credits action. Profile opens `playerMenu`. |
| Music and Escape | `music/mp/duel`, `sound/interface/menuroam.wav` and quit prompt | `music/t2_dpred/ImpBaseB_Action`, `sound/interface/esc.wav` and quit prompt |
| `ingame.menu` | Player, Join, Add Bot, Vote, Call Vote, About, Controls, Setup and Leave | Profile, team and vote actions, settings, About, Leave, plus conditional objectives and voice chat |
| Missing levelshot | `menu/art/unknownmap` | `menu/art/unknownmap_mp` |

Both main menus use `sound/interface/button1.wav` for selections and
`sound/weapons/saber/saberoff.mp3` on Exit. Preserve the difference between
the quit prompt and leaving a match. Keep retail label keys localized.

## JKX front and load

* **Retained.** `tools/jkx/ui/retained_play.py` generates both MP fronts
  inside `multiplayer.rui`. In `src/framework/jkx/CampaignPlay.inl` a reset
  selects `play.page = -2` (main). The Play panel uses `-1`. Returning
  from Join or Host must restore the invoking control there. Test
  `play-create → host-back` and `play-join → arena-back`. The current
  title comes from `si_map` and the page also requires a complete label
  bank. Exercise an old map from the other title. Neither the title switch
  nor Single Player belongs in `PauseArena.inl`. Track
  `presentation.menu-lifecycle`, `presentation.menu-actions`,
  `presentation.menu-focus`, `presentation.menu-sound` and
  `presentation.arena-list`.
* **Simple art and text.** Replace straight menu rules, panel fills, button
  strips, focus highlights, slider tracks and text with retained geometry
  and font runs. Preserve the 640×480 layout scaled by 1.5 in the centered
  960×720 frame. Keep the intricate Outcast emblem, Academy title artwork,
  movie and 3D previews intact. Check `presentation.menu-layout`,
  `presentation.menu-text` and `presentation.menu-preview`.
* **Connection and load.** `connect.rui` owns the connection panel.
  `src/framework/jkx/Loading.inl` publishes the arena title and Siege state.
  `src/framework/ClassicLoading.inl` still paints the level and server
  information. Compare both `cgame/cg_info.c` implementations under
  `.tmp/references/Jedi-Outcast/CODE-mp/` and `references/OpenJK/codemp/`.
  In `CG_DrawInformation`, test the map image, missing image and Academy
  Siege text separately. In `CG_LoadBar` the 416×32 surround starts at
  (112,448). The fill starts at (140,460), height 8, width 40 times the
  stage. Compare stages 0, 4 and 9 with reflected left and moving right
  caps of width 8. Retain the levelshot and detailed surround, redraw
  simple fill and caps, and keep transfer bytes independent of map stage.
  Track `presentation.loading` and `presentation.server-status`.

## In-match boundaries

Compare both retail `cgame/cg_draw.c` paths from `CG_Draw2D` through
`CG_DrawHUD` and `CG_DrawTeamOverlay`, plus `cg_scoreboard.c`.
Inspect JKX under `src/game/jkx/mp/hud/` unless a title owner is named.

| Reference state | Current owner and visual classification | Sourcemap decisions |
|---|---|---|
| Alive, weapon or Force change, low ammo, pickup, zoom | `HudState.cpp`, title HUDs and `ClassicHud.cpp` still paint meters, selectors and target overlays. Convert ticks, bars, numbers and reticle geometry. Preserve textured scopes and item icons. | `presentation.hud-menu-data`, `presentation.crosshair-choice`, `presentation.actor-health-bars` |
| Follow, free spectator, death, scoreboard and return | `Match.inl`, `Team.inl` and `Scoreboard.inl` supply native text, rows and status marks. Keep local selection and chat separate from the viewed actor's meters. | `presentation.spectate`, `presentation.team-overlay`, `network.scoreboard-rows` |
| Team chat, vote, announcement, disconnect | `Chat.inl`, `CenterPrint.inl` and `ClassicHud.cpp` combine retained `arena_popup.rui` and `arena_network.rui` with native text, graph columns and fallback pictures. Retain the disconnect artwork. | `presentation.chat-stack`, `modes.team-vote`, `presentation.direct-chat` |
| Academy Siege, class selection, hacking, radar | `classic_siege.rui` and `arena_hacking.rui` coexist with native target bars, timers and `jk3mp/hud/SiegeRadar.inl`. Retain portraits and textured markers. Publish projected positions as state. | `presentation.siege-class`, `presentation.siege-radar`, `network.siege-teammate-stats` |

World models, projectiles and lights remain renderer consumers. Native
screen-space fallback calls still count as migration work even where a
retained document exists. History anchors include `28ff077877` (JKX
generator ownership), `367889f16d` (loading and camera order) and
`cd55b4853` (scrollbar material blending).
