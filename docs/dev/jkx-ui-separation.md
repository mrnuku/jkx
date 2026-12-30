# U0 UI ownership baseline

The comparison pins openQ4 v0.16.0 (`a7de59782`) and JKX `127276944`. These are source and packaging observations. They provide no new retail implementation or gameplay credit.

## Separation checks

**U1** (`28ff07787`). Run `python tools/jkx/ui/generate.py` to update JKX or add `--check` to detect drift. All 14 menus and 17 HUD documents match the intake, including control order, bindings, timelines and touch variants. The legacy wristcomm override is a direct copy. The JKX hub preserves the shipped layout. The stock hub and Awakening use the full upstream notice and safe-frame passes. Use the JKX entry point even where an inherited header names the upstream builder.

**U2** (`5a16d31fa`). Run `python tools/tests/jkx_ui_origins.py --profile .tmp/jkx/test-profiles/charge-light --q4 "D:/games/steam/steamapps/common/Quake 4"` with the staged Windows dedicated server idle. The fixture starts two hidden processes in sequence and loads no map. With `fs_debug 2`, `touchFile` reports the opened path, length and stamp and the cache probe's length and stamp. Both matched the PK4 CRC and size calculation for JKX settings, subtitles and connection, and for the inherited title from pak0. A same-size loose connection page took priority with its own timestamp. The fixture uses exclusive creation and removes its own copy.

**U3** (`fa44df3c6`). Stock UI scripts, documents and language tables match v0.16.0. The independent light-grid shader remains untouched. Verified the 48 existing localized budget and light-counter strings in the mod across 12 languages. Both generator orders passed cross-write checks. All three upstream builders passed `--check`. The unmodified upstream subtitle writer emits CRLF for a tracked LF source. Its normalized check passes. Restored the exact tag bytes after the write experiment. Use check mode for routine upstream validation.

The LLVM Release stage passed `python tools/jkx/ui_baseline.py --phase separated --stage .install` (60 path checks) and all 208 retained model-scene assertions with the JKX documents and two upstream Awakening settings pages. The staged game module matched the linked module. U6 split the gate by package. Player-facing checks remain for U7.

**U4** moves the session-specific decisions to `src/framework/jkx/`. The session owns one `menuState_t` and keeps the SDK interface and the order of native events. Classic handlers return whether they consumed a request. Unhandled requests continue through the existing Q4 path. Input release runs before modal dispatch, while text input runs after higher-priority consumers. The host prepares a launch before native checks and queues it only after those checks. Demo folder scanning is limited to JKX. The title shown in a notice comes from the current page before the map, including a selected server in the other title.

The Release client and dedicated builds passed, as did the combat policy and Raven text fixtures, 90 retained model-scene assertions and all 60 staged path checks. The new session fixture exercises style selection, title changes, cleared page state, disconnect fallback, capture reset and save metadata reset. These checks do not exercise a live password retry or actual OS focus return. U6 included the extracted handlers in its harness. U7 covers those interactions in game.

## U5 retained capabilities

The generic widgets accept optional document features. Keep the following changes independently reviewable for openQ4. Submit each with its isolated fixtures if upstream wants it.

| Candidate | Stock default and opt-in | Focused evidence |
|---|---|---|
| Dynamic slider limits | Authored maximum unless a maximum expression is present. Painting and gestures now agree. | Value schema and runtime cover tick rounding, stale proposals, capture cancellation and unaffected siblings. |
| Scroll controls | Proportional grip and viewport paging. Enable end buttons, fixed grips and row snapping independently. | Scrollbar interaction covers a clipped last page, dragging and reversal. |
| Paint-stepped motion | Ordinary tracks sample time once. Only opted-in tracks advance per painted frame. Preparing a layout cannot advance one. | Behavior covers same-clock samples, pause and restore. Presentation runtime checks resource ownership. |
| Silent movies | Static images keep the normal image path. RoQ sources acquire host leases. | Simultaneous documents, replacement and close release only their own leases. |
| Model customization | Stock render window by default. Tint and rotation are generic inputs. A named preview accepts one root and an optional bounded integer selection. | Model fixtures reject malformed providers, attachments and out-of-range campaign choices before publishing the state. |
| Pointer events | Right-click and first-click timing only operate on documents with matching events. | Classic model fixtures exercise navigation and secondary clicks. |

Keep `src/ui/jkx/` local to JKX. The preview adapter accepts two identifiers and never dispatches document text as a command. The two regenerated hilt documents differ from intake only by their selectors. The engine allowlists match v0.16.0 exactly (265 commands and 164 value commands). JKX adds 43 and four respectively with no overlap, plus its own budget and pickup policies. The U6 gate checks the extended sets only for JKX content.

## U6 package verification

The Release stage refreshed both direct-run and installed copies. Run `python tools/tests/jkx_ui_pack.py --build-dir builddir --stage .install --rebuild` after staging. Clean, stale and unchanged rebuilds reproduced the same 210-member archive. Each of the 32 JKX and 161 stock UI files matched its source. Negative samples rejected a case collision, a stock title override, unapproved art and duplicate entity declarations. Both Windows installer input lists passed inspection. No installer was distributed.

Both model-scene suites and the package, Windows stage and incremental staging tests passed. The retained gate passed 2,347 checks plus 128 server card, 180 loading hold and 203 prompt glyph checks. The 60 baseline path checks passed. Two staged dedicated probes confirmed JKX settings, subtitles and connection pages, stock title fallback and a distinct loose connection stamp. The linked and staged game DLLs matched.

Classic controls and saber setup passed. The broader converted-art fixture stopped at the missing Outcast flag declarations `mpi_rflag_ys` and `mpi_bflag_ys` in the loose HUD material bank. The source images are staged. Check the native arena-text export and canonical asset paths before claiming full retail coverage. U7 owns interactive checks.

The Release client and dedicated builds passed. The staged game DLL matched the linked module. Checked all 31 generated documents, 60 package paths, 216 model scene checks, 192 scrollbar checks, 224 value schema checks and 38,593 value runtime checks. Behavior and presentation runtime passed. Seven affected translation units had no clangd errors. These checks cover source and fixtures. U7 owns visual and input checks in game.

## U7 live qualification

The staged Release runtime ran muted Vulkan at 1280×720 on the secondary monitor with isolated profiles. See [multiplayer results](jkx-presentation-source-inventory.md#u7-match-and-menu-qualification) and [campaign results](jkx-presentation-source-inventory.md#u7-retained-datapad). English Pit and Yavin1b reruns covered Stock (`classiccheck1798454576250720900`), Classic at 1.4 scale (`classiccheck1798454617781505300`) and Classic pages including Academy Moves (`classiccheck1798454647870325000`). Hungarian checks covered both styles. The native arena text and separate Force label exports supplied missing loose artwork declarations and labels without rebuilding maps.

After the scrollbar fix, all five staging, package and model scene tests passed, as did generation, the separated baseline, converted artwork and the retained gate. The final staged and linked JKX modules matched SHA-256 `409e8b6d7b1c3ed561c969790fb770d55b3504738bee14fb5e2b3d08e4dcaf4e`. Earlier gameplay runs preceded the last menu regeneration. Upstream isolation used package and fixture checks only.

### Retail comparison and XC handoff

* The two retail SP `ui/main.menu` New buttons start at (115,115) and (36,212), both 130×24. The generated Classic pages preserve the retail rank rows and scale coordinates by 1.5. Academy’s first-game ring and rank transitions use 20 and 15 steps at 25 ms, with 10 preview steps at 15 ms. This compares authored timing with the generator, without measuring frame pacing.
* Outcast SP keeps the steady low-armor tic. Academy SP uses the 400 ms low-armor clock. The MP variants use 100 and 400 ms respectively. Compare each retail `cgame/cg_draw` armor branch with `ClassicHudJK2.cpp` and `src/game/jkx/hud/Meter.h`. HUD origins are (0,400)/(560,400) for Outcast and (0,368)/(640,368) for Academy.
* XC should compare Academy’s shrinking first-game ring (`menu_rotate_ring_b.tga`, CRC 00450d83) against the current reused `main_ring.tga` (a9affebb), and check Outcast’s missing `music/cairn_bay/impbasee_explore` menu cue. Both retail SP menus open quit confirmation on Escape. Embedded campaigns intentionally return to the host via `jkHide`. Preserve that distinction when reviewing cancellation.

## Entry points and state at intake

- `ui_retained` selects the retained engine interface. The JKX Classic choice is a separate `cg_hudStyle` decision. Retain both the legacy path with retained UI off and the Stock path with retained UI on. A JKX document can include a Stock layer even when its file comes from the mod. Never select a title solely from the document path.
- Warm clangd 23.1.7 traced both `Session_CampaignOptions` calls to `idSessionLocal::HandleRetainedSettingsPageRequest` (initial state and row changes). `Session_menu.cpp` and `Session_local.h` mix general navigation, retained focus, JKX title, loadout and modal state. Preserve the settings hub, back stack and title selection when moving JKX actions. XL442 (`0faad196c`) changed both the Video 2 layout and its consumer.
- `AsyncClient.cpp/.h` and `Session_menu.cpp` share connection state. Classic JKX with retained UI and a recognized title opens `connect.rui` through `ConnectionMenu`. The open-package download path sets transfer mode and supplies progress separately. Preserve cancel and the updater fallback. Warm references to `FindRetainedGui` also include System, Audio, Game and Controls.
- `Session.cpp`, `SessionLoading.h` and `ClassicLoading.inl` combine shared map-load events with SP save preview and Academy opening decisions, arena rule selection and Siege indicators (`367889f16`). `SessionBrowser.h` and `Session_demo.cpp` mix server filtering and recording enumeration with JKX subdirectory policy. `MenuCapture.h` separates press ownership from release forwarding during Force and voice editing.
- `UserInterfaceRetained.cpp` owns touch lookup, virtual file reads and content stamps alongside mixed action validation and JKX preference ranges. `RetainedUI.cpp/.h` mixes pickup preference mapping and game preview commands with reusable movie and material support (`fa52caf04`). `RenderWindow.cpp` applies configured rotation and tint. Keep generic optional features isolated from the title-specific contracts.
- Legacy `pak0/guis/wristcomm.gui` is a separate JKX change (`4b96283e0`). Six objective rectangles widened from 308 to 384. Preserve the JKX layout as a mod override before restoring the original. `RetainedHud.cpp` resolves the two retained objective replacements independently.

## Academy Classic front end

Edit the shared sky, projector, panel outlines and entry motion in
`tools/jkx/ui/academy.py`. The sky fills the viewport. The 960 × 720 canvas
keeps the original controls aligned with the live model previews. Keep complex
art and the movie inside their masks. With reduced motion enabled, each page
must open at its final layout.

The disconnected MP title activates Play before it opens the profile.
`jkRosterShow` assigns focus once the roster is visible. Keep visibility
bindings on the individual second-hilt controls. A transparent full-screen
parent can intercept clicks on the saber type even when keyboard navigation
still works.

After regeneration, run `tools/tests/jkx_ui_bands.py` and
`tools/tests/jkx_ui_focus.py`. In the staged client, check SP difficulty,
character and saber selection in both directions. Open Profile directly
from the MP title, enter customization and click Dual and Staff. Check the
second hilt appears only for Dual. Return to Play and verify Back from Join
and Create restores focus to the corresponding command.

## Existing mod HUD

The JKX registry in `build_remastered_hud.py` and `content/jkx/meson.build` supply 16 documents in `jkx.pk4`. Paths below are relative to `guis/hud/`. Keep the original virtual names and assets.

| Documents | Runtime owner |
|---|---|
| classic_controls, classic_cursor, mission_failed | Shared Controls and MenuCursor panels |
| arena_network, arena_popup, force_allocation, player_setup | MP ClassicHud, ArenaPopup, ForceMenu and PlayerSetup |
| classic_briefing, classic_objectives, classic_siege | Academy MP SiegeMenu |
| saber_setup, saber_campaign | Academy MP and SP SaberMenuHud respectively |
| mission_loadout, mission_select | Academy SP Campaign |
| remastered_objectives, remastered_objectives_strogg | RetainedHud mapping with JKX empty-image suppression and datapad fields |

## Intake checks

`python tools/jkx/ui_baseline.py --phase intake --stage .install` passed 60 path checks. This covers the 22 changed or added base paths including wristcomm, absence of their mod overrides, and 16 existing mod documents. PK4 member spelling, count and bytes matched the checkout. The check reads archives directly and does not prove runtime search precedence. Use `overrides` after copying the affected pak0 documents and `separated` after stock restoration. Review changes in generated content independently before updating expectations.

`build_remastered_hud.py --check` and `build_subtitles.py --check` passed. `build_retained_screens.py --check` reported stale settings and settings_awakening. The checked-in settings page lacks the notice and safe-frame states inserted by the full pipeline. Reconcile this before accepting regeneration. `tools/tests/ui_retained_gate.py` stops at the ungated connection document. Keep the upstream gate and cover the JKX-only route explicitly, including the native model-scene and input consumers. No live visual or input qualification was performed at intake.

## U0 retained documents under `content/baseoq4`

The diff from `v0.16.0` contains 20 modified documents and one addition. Paths below are relative to the indicated package under `content/baseoq4`. Producers live in `tools/ui`. Except for subtitles, `build_retained_screens.py` composes the pages. Session denotes `src/framework/Session_menu.cpp`. Touch selection runs through `UI_RetainedTouchPath` in `src/ui/UserInterfaceRetained.cpp`.

| Document | Producer and inputs | Runtime consumer | Current package | Ownership and migration |
|---|---|---|---|---|
| `guis/hud/subtitles.rui` | `build_subtitles.document`, tint0–3 | `gamesys/Subtitles.inl` | pak0 | Shared tint capability. Restore stock document and supply tinted JKX variant. |
| `guis/menu/connect.rui` | `retained_msgbox.connection_document`, title art and transfer data | `AsyncClient.cpp` and Session connection overlay | pak0 | JKX addition. Move to JKX only, retain abort dispatch. No stock counterpart. |
| `guis/menu/createserver.rui` | `retained_create_server.create_server_document`, arena and Solo state | Session Create Server | pak0 | Mixed. Separate Classic host and Solo flows, retain stock host. |
| `guis/menu/joingame.rui` | `retained_join_game.join_game_document`, JK server filters and art | Session Join Game | pak0 | Mixed. Separate Classic browser and favorites, retain stock browser. |
| `guis/menu/loadgame.rui` | `retained_saves.load_game_document(campaign=True)` with `retained_jedi.load_browser` | Session load browser | pak0 | Mixed. Invoke campaign builder only in JKX. |
| `guis/menu/mp_welcome.rui` | `retained_mp_menus.welcome_document`, `mp.crosshair_count` | `MultiplayerGame.cpp` and Session welcome | pak0 | Shared dynamic range. Keep stock count in base and bind JKX catalog separately. |
| `guis/menu/msgbox.rui` | `retained_msgbox.message_box_document`, notice, retry and secret | Session message and password prompts | pak0 | Mixed. Separate JKX notices and retry prompts, preserve stock dialogs. |
| `guis/menu/multiplayer.rui` | `retained_mp_page.multiplayer_document` with `retained_play.classic_play` | Session multiplayer page | pak0 | Mixed. Move Classic Play, Rules and Quit together. |
| `guis/menu/settings.rui` | `retained_settings_page.settings_page_document`, `retained_jedi.setup_pages` | Session settings hub | pak0 | Mixed. Keep Classic Setup and child routing in JKX. |
| `guis/menu/settings/controls.rui` | `retained_controls.controls_document`, `retained_jedi.campaign_bindings` | Session binding capture | pak0 | Mixed. Separate title bindings and descriptions. |
| `guis/menu/settings/game.rui` | `retained_game.game_document`, `game.crosshairCount` | Session Game settings | pak0 | Shared dynamic range. Retain stock maximum, supply catalog binding in JKX. |
| `guis/menu/settings/system.rui` | `retained_system.system_document`, `retained_jedi.video_warning`, enhancement budget | Session System settings | pak0 | Mixed. Split JKX video warning, More and enhancement controls. |
| `guis/menu/singleplayer.rui` | `campaign_document(False)`, `retained_jedi.new_game` | Session single-player page | pak0 | Mixed. Separate JKX new game and character setup. |
| `guis/menu/touch/game.rui` | `retained_game.game_document(touch=True)`, catalog maximum | Session Game + touch lookup | pak0 | Inherited. Regenerate stock touch layout, retain dynamic range in JKX touch variant. |
| `guis/menu/touch/system.rui` | `retained_system.system_document(touch=True)`, warnings and budget | Session System + touch lookup | pak0 | Inherited. Regenerate stock touch layout, isolate JKX controls at touch dimensions. |
| `guis/menu/settings/controls_awakening.rui` | `retained_awakening.awaken_settings` over desktop controls | Session Awakening controls | pak3 | Awakening only. Derive from stock controls without Classic bindings. |
| `guis/menu/settings/game_awakening.rui` | `retained_awakening.awaken_settings` over desktop Game | Session Awakening Game | pak3 | Awakening only. Derive from stock Game without catalog override. |
| `guis/menu/settings/system_awakening.rui` | `retained_awakening.awaken_settings` over desktop System | Session Awakening System | pak3 | Awakening only. Regenerate without JKX video and budget states. |
| `guis/menu/settings_awakening.rui` | `retained_awakening.awaken_settings` over settings hub | Session Awakening settings | pak3 | Awakening only. Regenerate without Classic Setup. |
| `guis/menu/touch/game_awakening.rui` | `retained_touch.touch_awakening_page` over touch Game | Session Awakening Game + touch lookup | pak3 | Awakening only. Use clean touch input, preserve family suffix. |
| `guis/menu/touch/system_awakening.rui` | `retained_touch.touch_awakening_page` over touch System | Session Awakening System + touch lookup | pak3 | Awakening only. Use clean touch input, preserve family suffix. |

History anchors include `a7959c8c8` for subtitle tint, `5af20502f` for crosshair catalogs, `79f779903` for inherited controls, `b1e7f5321` for video warnings and `5eac0facd` / `b91e5422b` for connection and transfer pages. Check stock regeneration against the tag and verify JKX desktop and touch lookup independently. Keep all six Awakening outputs in pak3.

## U0 generator inventory

Compared `v0.16.0` with `127276944` under `tools/ui/` (9 added, 16 modified). Classes describe the delta. Menu and HUD names below omit `.rui`. The current shared builders write into `content/baseoq4/pak0/guis/` unless noted. JKX overrides belong in `content/jkx/guis/`, generated from `tools/jkx/ui/`. Keep upstream inputs read-only.

| Script | Producer inputs | Consumer | Class | Separation |
|---|---|---|---|---|
| A `build_classic_fonts.py` | Pinned Noto CJK faces, JKX language tables, fontTools | JKX Chinese, Japanese and Korean lowpixel.ttf | JKX | Move offline subsetting and rebase root paths. Keep font downloads out of UI builds. |
| M `build_remastered_hud.py` | HUD builders, JKX_DOCUMENTS registry | Stock HUD and 16 JKX HUD documents | Mixed | Move JKX imports, output loop and registry to a separate entry point. Reuse HUD primitives. |
| M `build_retained_screens.py` | Retained page modules, shared FULL style, notices, family transforms | Menu outputs including singleplayer, loadgame and connect | Mixed | Separate campaign injection and connect registration. Review shared-style mutation guard independently. |
| M `build_subtitles.py` | Subtitle line slots and four tint states | HUD subtitles | Mixed | Derive tinted lines for JKX. Review newline normalization and missing-target checks independently. |
| A `jkx_controls.py` | HUD primitives, JK layouts, focus and art state | JKX classic_controls, classic_cursor, mission_failed, classic_siege, classic_briefing, classic_objectives | JKX | Move builders together and retain their state names. |
| A `jkx_mission_select.py` | Shared image and text slots, briefing and allocation state | JKX mission_select and mission_loadout | JKX | Move both pages and their shared slot builder. |
| A `jkx_network.py` | Lag and connection image states | JKX arena_network | JKX | Move HUD builder. |
| A `jkx_player_setup.py` | Player layers, popup materials, Force controls | JKX player_setup, arena_popup and force_allocation | JKX | Move three arena builders and shared art selection. |
| A `jkx_saber_campaign.py` | Campaign saber art and state slots | JKX saber_campaign | JKX | Move SP builder. |
| A `jkx_saber_setup.py` | Arena saber layout and material states | JKX saber_setup | JKX | Move MP builder. |
| M `remastered_hud_objectives.py` | Marine and Strogg objectives, notices, datapad fields | Both remastered_objectives variants in stock and JKX HUD | Mixed | Extend the two upstream documents only for JKX. Separate Classic page insertion from missing-image suppression. |
| M `retained_awakening.py` | Frame substitution and load_game_document without campaign injection | Awakening family in pak3 | Mixed | Stop feeding modified pages to Awakening. Review preservation of display during art replacement separately. |
| M `retained_controls.py` | Desktop bindings root and retained_jedi.campaign_bindings | Menu controls | Mixed | Attach JK bindings and detail only to JKX desktop output. Leave touch unchanged. |
| M `retained_create_server.py` | Create draft, bot slots, limits, map rotation and host controls | Menu createserver | Mixed | Extract Classic host, Solo, bot and limit flows. Review generic field feedback separately. |
| M `retained_game.py` | CROSSHAIRS fallback and game.crosshairCount state | Menu game and derived settings | Independently reusable | Keep runtime maximum binding separate from JK title-dependent count selection. |
| A `retained_jedi.py` | JK art, setup states, settings and campaign actions | Singleplayer, load browser, controls, settings, system and MP profile builders | JKX | Move shared JK composers and resolve their imports from the JKX entry point only. |
| M `retained_join_game.py` | Join browser rows, list state, server info, lookups and JK art | Menu joingame | Mixed | Separate Classic browser, actions, dialogs and scrollbar skin from native list controls. |
| M `retained_mp_menus.py` | mp.crosshair_count, optional numeric row feedback | MP welcome and host settings controls | Independently reusable | Isolate state-driven range and feedback hooks from JK-specific consumers. |
| M `retained_mp_page.py` | Stock multiplayer scene and return actions, retained_play | Menu multiplayer | Mixed | Compose Classic layer only for JKX. Preserve stock navigation. |
| M `retained_msgbox.py` | JK notices, retry and connection states, connectAbort | Menu msgbox and added connect | Mixed | Keep connection document exclusively in JKX. Extract notice and retry layers from the shared dialog. |
| A `retained_play.py` | retained_jedi profile and logo helpers, play actions and returns | Classic MP title and profile in multiplayer | JKX | Move with retained_jedi and its JKX multiplayer composer. |
| M `retained_saves.py` | Save slots, chosen row, optional retained_jedi.load_browser | Menu loadgame | Mixed | Compose JK load layer on the desktop campaign copy only. |
| M `retained_settings_page.py` | Stock settings nodes, jk.setup and setup_pages | Menu settings | Mixed | Wrap the JKX settings copy and preserve stock nodes. |
| M `retained_system.py` | Video warning, jk.setup, jk.more, JKX enhancement availability and budget | Menu system plus derived settings | Mixed | Separate Classic warning, tab return and upscaler budget row with its labels and predicates. |
| M `retained_tooltips.py` | Tooltip keys, JK host and Solo field IDs, Classic descText | Tooltip pass before family and touch generation | Mixed | Restrict JK remaps, budget tooltip and binding exceptions to JKX pages. |

History anchors include `1fc71ce47` (datapad), `20583a745` (fonts), `ada45cfee` (enhancement budget), `a7959c8c8` (subtitle changes), `7b941b4d5` (MP title) and `5eac0facd` (connection screens). The current connect producer registers the JKX document in the stock package. Move its writer and gate together. These are source observations only.

## U0 retained runtime

Compared `v0.16.0` (`a7de59782`) with `127276944` and the working tree. All 14 changed files are under `src/ui/retained/`. Ownership describes the changed code. Generic features with only a JKX caller today are marked independently reusable if they contain no game-specific contract.

| File | Runtime dependency and consumer | Ownership | Evidence and rationale |
|---|---|---|---|
| Document.cpp | Canonical parser → model scenes, controls, timelines and image decorators | mixed | `d396814cb` and `fa52caf04` add JK saber preview fields alongside generic model inputs. Slider caps, control detail, movies, scrolling and stepped tracks also enter here. |
| Document.h | Shared schema → State, Interaction, Motion, ModelScene and Runtime | mixed | `d396814cb` and `fa52caf04` introduce game-specific preview selectors. Other additions are optional, including dynamic limits, scroll flags and movie detection. |
| Interaction.cpp | SetReadbacks and Pointer → slider gestures and scroll commands | independently reusable | `5af20502f` cancels stale proposals and capture on a changed slider limit. `ff9d92b27` adds optional line buttons. Neither names a game. |
| ModelScene.cpp | ResolveModelScene and ValidModelScene → RetainedUI model renderer | mixed | `af3b353d5`, `d396814cb`, `fa52caf04` combine generic tint and rotation validation with blade index, one-part and exclusive loadout rules. |
| ModelScene.h | Resolved scene → RenderWindow and RetainedUI | mixed | Same preview series. Rotation and tint are general. RetainedUI maps campaignBlade and arenaLoadout to jkCreationPreview and jkArenaPreview. |
| Motion.cpp | Runtime::Layout → Advance, Play, Resume, Capture and Restore | independently reusable | `a683a0521` adds opt-in paint-stepped timelines for Classic Academy transitions. It preserves the remaining step wait on pause and restore and uses the existing snapshot field. |
| Motion.h | Runtime → Motion::Advance and private Playing state | independently reusable | `a683a0521` adds a default-false paint argument and per-track progress. No game dependency. |
| Runtime.cpp | Canonical image and state bindings → host movie leases, layout → Motion | independently reusable | `a27d7a855` supports RoQ images such as Academy’s video logo and releases leases on replacement, hiding or teardown. `a683a0521` distinguishes layout paint from ordinary clock sampling. |
| Runtime.h | Host interface → RetainedUI::RenderMovie and ReleaseMovie | independently reusable | `a27d7a855` adds optional silent movie hooks with safe unsupported defaults. RetainedUI supplies renderer cinematic decoding. Existing model hooks are reformatted. |
| ScrollGeometry.cpp | ScrollbarView → MeasureScroll and ScrollRowOffset | independently reusable | `cbdbfde7d` and `3e46ae743` support fixed grips, centered row dragging and complete-row paging including reversal from a clipped final page. Proportional scrolling remains the default. |
| ScrollGeometry.h | ScrollMetrics and ScrollRowOffset → ScrollbarView | independently reusable | `cbdbfde7d` and `3e46ae743` expose optional fixed sizing and row arithmetic without title or RmlUi dependencies. |
| ScrollbarView.cpp | RmlUi viewport measurements and pointer hits → Interaction and ScrollGeometry | independently reusable | `ff9d92b27`, `cbdbfde7d`, `3e46ae743` implement end buttons and measured visible-row pitch. retained_jedi.py opts into buttons and retained_join_game.py also enables row stepping and fixed grips. |
| State.cpp | Session_menu.cpp publishes game.crosshairCount → retained_game.py slider → ControlReadback | independently reusable | `5af20502f` tracks maximumValue expression dependencies and rejects nonfinite limits before clamping to authored steps. Used by the shared game settings page. |
| ValueControlView.cpp | Accepted ControlReadback → slider thumb paint | independently reusable | `5af20502f` scales against the live limit and handles a collapsed range without division by zero. No game or catalog lookup. |

The four mixed files contain the only JKX-specific schema additions. None of the 14 files is wholly JKX. The strongest independent safeguards are stale drag cancellation, finite stepped limits, collapsed slider ranges and clipped-page reversal. They accompany new options. History shows no separate fix here for an unchanged v0.16.0 document. Keep the shared crosshair slider changes together if its generated page still references `maximumValue`.
