# Outcast and JKX client presentation

## JK2MP bolt flight

### 2026-12-13 — Model-less projectile flight

The inherited client prediction gate skipped JKX projectiles that own separate render handles. A failed arsenal run logged 473 skips and no submitted bolt layers. Local firing also waited for the launch snapshot. JKX now submits the existing bolt profile on the shooting command, hands it to the authoritative projectile on receipt and continues updating model-less shots. Camera-facing sprite layers use the local view axis in both modes. Profile materials, dimensions, growth and network layout are unchanged.

Staged Pit and Pit MP, muted 1280×720. The arsenal fixture matched 16 launches and seven model-less flight submissions. Captures sampled primary Bryar, both E-11 modes, Bowcaster alternate, both Repeater modes and DEMP2 primary after a 60 ms trigger interval. Full charge is a separate case. With --charge --capture-bolts, the Bryar carried charge five and eleven layers through prediction and handoff. Client and server agreed on release frames and resources. The close two-client fixture observed health dropping from 100 to 89. These checks cover submissions and sampled images. They do not establish continuous frame equivalence.

The December 10 recording shows full alternate fire at 00:07. The same projectile profile remains in use. Q4 builds sprites in the local YZ plane, so using a fixed world axis made their area depend on camera yaw. [Present](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Present@2") now aligns only sprite layers to the viewer. Bowcaster beams and projectile models retain their original orientation.

[FireBryarPistol](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::FireBryarPistol") selects an inherited projectile definition for levels two through five. Q4 replicates the definition to observers. In Pit MP with --charge --capture-bolts --clients 2 both clients submitted five projectiles, including the same full-charge Bryar spawn with eleven layers. Intermediate levels still need separate runtime checks.

Open issues include shots that end between snapshots and precise agreement with server-selected random spread. The local visual prediction expires after 250 ms. No MP-only effect assets were added.


Raven [CG_Missile](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_ents.c#L1773) supplies interpolated trajectory data to the registered flight callback. [Bryar](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_bryarpistol.c#L14) and [E-11](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_blaster.c#L11) use normalized motion to orient the effect.

JKX uses [the existing SP bolt presentation](../../src/game/jkx/weapon/BoltProjectile.cpp) for local and replicated shots. [Local prediction](../../src/game/jkx/mp/BoltPrediction.cpp) supplies the initial transform until a matching snapshot arrives. This timing is a JKX implementation choice. The server owns spread and impacts. Verify projectile pixels separately from the muzzle flash, shot counter and moving light.

## Classic Outcast multiplayer HUD

December 13 qualification. Two-client Pit MP FFA and impaired Duel rendered Classic and Stock, two scoreboard rows and scaled dials. The SP gauge fixture produced eight fresh Pit and Yavin1b captures. See [loopback evidence and open cases](jkx-mp-sourcemap.md#loopback-evidence-december-13-2026).

The Classic scoreboard reads the native ranked and unranked lists, local highlight, ping and minutes. Team grouping uses session teams and carrier labels use native flag state. The tournament bracket and retail awards remain unqualified.

Native Q4 HUD publications feed Classic clocks, score gaps, respawn, chat, vote and frag rows. Source integration is partial. No extra snapshot fields. The Release module linked before live qualification.

Player presentation is partial. JK2MP uses the shared Outcast dials, predicted Force and style, sighted player labels, holdable icons and lock feedback. Release linked with LLVM 23.1.7. Live visibility and input still require qualification.

JK2MP dispatch now bypasses the campaign gate only for Classic presentation. The viewed multiplayer actor supplies replicated Force and style. Campaign message lights, datapad and boss state stay out of multiplayer. LLVM 23 Release module linked. Live overlay qualification pending.

Source audit. The campaign gate excludes JK2MP. Outcast health, armor, ammo ticks, stance images, seven power icons, selector strips, zoom and crosshair assets already exist. Match text, status icons and scoreboard ownership require separate MP paths. Preserve native announcements, font localization and input. Check presentation independently of weapon and Force simulation.

[JK2MP function crosswalk](../../tools/jkx/jk2mp_crosswalk.txt)

## Wall flip audio

Both muted clients logged one matching punch sample start per kick at 100 and 150 ms. The test uses OpenAL null output and checks mixer dispatch only. The four converted retail samples are 44.1 kHz.

## Multiplayer sentry destruction

Academy-independent JK2MP presentation follows EFFECT_EXPLOSION_PAS in cg_event.c. The owner event starts the existing turret explosion and thermal explosion sound at the last authoritative origin even after the deployable disappears. Both muted clients logged one successful effect for spawn 86064. Audibility remains unverified.

## Multiplayer electrobinoculars

The local MP player drives the existing JK2 mask and the retail interface zoomstart and zoomend samples from changes in displayed state. Replay does not advance presentation. CG_CalcFov sets the 0.075 degree per millisecond approach and 100 ms release. The 150 ms pickup fixture observed each entry and exit once after stale-slot rejection. It does not measure the rendered field of view or audible sound.

[Gameplay inventory](jkx-sourcemap.md#subsystems) · [SP evidence](jkx-sp-sourcemap.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| C01 | [`CG_DrawActiveFrame`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1819), [`CG_DrawStats`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1209) | [`idPlayer::DrawHUD`](../../src/game/Player.cpp "idPlayer::DrawHUD"), [`DrawClassicHud`](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::DrawClassicHud"), [`ClassicTicks`](../../src/game/jkx/hud/ClassicHudJK2.cpp "ClassicTicks") | The view dispatches HUD drawing. Health, armor and Force values are sampled from gameplay state. The Classic layout supplies screen coordinates and scaled ticks. |
| C02 | [`CG_ScanForCrosshairEntity`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1684), [`CG_DrawCrosshair`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1318) | [`idPlayer::DrawReticle`](../../src/game/jkx/gamesys/Crosshair.inl "idPlayer::DrawReticle"), [`WorldCoordToScreenCoordFloat`](../../src/game/jkx/gamesys/Crosshair.inl "WorldCoordToScreenCoordFloat") | The trace produces a world point. Projection converts it to screen coordinates. Target classification supplies color independently. |
| C03 | [`CG_DrawDataPadHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L824), [`CG_DrawDataPadWeaponSelect`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L1453), [`CG_DrawDataPadForceSelect`](../../references/OpenJK/codeJK2/cgame/cg_main.cpp#L3634) | [`HandleDatapadInput`](../../src/game/jkx/sp/hud/Datapad.cpp "jkxDatapad::HandleDatapadInput"), [`UpdateMissionPage`](../../src/game/jkx/sp/hud/Datapad.cpp "jkxDatapad::UpdateMissionPage"), [`UpdateDatapadSelection`](../../src/game/jkx/sp/hud/Datapad.cpp "jkxDatapad::UpdateDatapadSelection") | The current and previous commands detect edges. Page and selection indices select content. Mission status lives beyond page dismissal. |
| C04 | [`CG_ToggleLAGoggles`](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp#L145), [`CG_DrawBatteryCharge`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L715) | [`Cmd_UseLightAmpGoggles_f`](../../src/game/gamesys/SysCmds.cpp "Cmd_UseLightAmpGoggles_f"), [`idPlayerView::UpdateGogglesBattery`](../../src/game/jkx/gamesys/LightAmpGoggles.inl "idPlayerView::UpdateGogglesBattery"), [`idPlayerView::PresentGoggles`](../../src/game/jkx/gamesys/LightAmpGoggles.inl "idPlayerView::PresentGoggles") | The command checks ownership. battery_charge is stored in units, goggles_drain_time in ms. A depleted battery stops the view light. HUD drawing is a separate operation. |
| C05 | [`CG_ImpactMark`](../../references/OpenJK/codeJK2/cgame/cg_marks.cpp#L131), [`CG_EntityEvent`](../../references/OpenJK/codeJK2/cgame/cg_event.cpp#L258) | [`idGameLocal::WeaponImpactEffect`](../../src/game/jkx/weapon/WeaponFire.cpp "idGameLocal::WeaponImpactEffect"), [`ProjectWeaponMark`](../../src/game/jkx/weapon/WeaponFire.cpp "ProjectWeaponMark") | Trace position and normal select decal placement. Surface flags and impact effects are evaluated separately. Q4 handles decal lifetime. |

## Limits and verification

The Pit2 top-center meter reuses the vehicle frame as a JKX enhancement. Classic selectors and the datapad have distinct lifetimes. Runtime qualification needs camera transitions, depletion, weapon changes and level changes.

C02. [`CG_WorldCoordToScreenCoordFloat`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1560) receives worldCoord. Both versions use trans for the camera-relative vector. JKX keeps forward for view depth and screen for the output pair. Off-screen values are rejected in JKX. Crosshair.inl shares static material selection with the SDK HUD fallback. The sight trace produces a world point. The render view supplies camera origin, axes and FOV for projection. The request returns early behind the camera. Drawing restores the previous UI viewport. The HUD path keeps cvar registration order.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| CX01 | [`CG_DrawPic`](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp#L64), [`CG_DrawStringExt`](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp#L168) | [`ClassicPic`](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::ClassicPic"), [`ClassicNumber`](../../src/game/jkx/hud/ClassicHudJK2.cpp "ClassicNumber") | Native drawing. Material and rectangle are per draw, while resource values are sampled from the player. Retail text metrics are not a Q4 font contract. |
| CX02 | [`CG_DamageFeedback`](../../references/OpenJK/codeJK2/cgame/cg_playerstate.cpp#L117) | [`idPlayerView::AddShieldHit`](../../src/game/jkx/gamesys/ShieldImpact.inl "idPlayerView::AddShieldHit"), [`idPlayerView::PresentShieldShell`](../../src/game/jkx/gamesys/ShieldImpact.inl "idPlayerView::PresentShieldShell") | Additional JKX feedback. Contact is in world space at hit time, then stored relative to a posed joint. It supplements view damage feedback and does not replace the retail directional decision. |
| CX03 | [`CG_AddTempLight`](../../references/OpenJK/codeJK2/cgame/cg_effects.cpp#L122), [`CG_RunLightStyles`](../../references/OpenJK/codeJK2/cgame/cg_lights.cpp#L57) | [`jkxWeaponPresentation::PresentChargeLight`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::PresentChargeLight"), [`G_UpdateClassicLights`](../../src/game/ClassicLights.cpp "G_UpdateClassicLights"), [`idLight::ReloadMapLight`](../../src/game/Light.cpp "idLight::ReloadMapLight") | Distinct ownership. A held charge updates an actor light. Classic flashes and map light reloads do not implement arbitrary light-style sequences. Lighting unchanged in this pass. |
| CX04 | [`CG_AddFragment`](../../references/OpenJK/codeJK2/cgame/cg_localents.cpp#L195), [`CG_Chunks`](../../references/OpenJK/codeJK2/cgame/cg_effects.cpp#L402) | [`idAF::StartFromCurrentPose`](../../src/game/AF.cpp "idAF::StartFromCurrentPose"), [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Capture") | Partial, for actor remains only. Ragdoll state and detachable surfaces use live native pose data. Debris lifetime is separate from death. |
| CX05 | [`CFxScheduler::RegisterEffect`](../../references/OpenJK/codeJK2/cgame/FxScheduler.cpp#L172), [`CPrimitiveTemplate::ParseFloat`](../../references/OpenJK/codeJK2/cgame/FxTemplate.cpp#L192), [`CParticle::Update`](../../references/OpenJK/codeJK2/cgame/FxPrimitives.cpp#L157), [`FX_AddPrimitive`](../../references/OpenJK/codeJK2/cgame/FxUtil.cpp#L370) | [`rvEffect::Play`](../../src/game/Effect.cpp "rvEffect::Play"), [`rvClientEffect::Init`](../../src/game/client/ClientEffect.cpp "rvClientEffect::Init") | Native effect dispatch. A Q4 effect declaration and active client instance replace the retail scheduler for converted effects. Missing primitive definitions cannot be recovered by dispatch. |
| CX06 | [`SFxHelper::PlaySound`](../../references/OpenJK/codeJK2/cgame/FxSystem.cpp#L105) | [`idSound::Event_Trigger`](../../src/game/Sound.cpp "idSound::Event_Trigger") | Adjacent native service. A triggered world speaker is not equivalent to every effect sound. Channel choice and loop teardown need per-effect review. |
| CX07 | [`CG_DrawInformation`](../../references/OpenJK/codeJK2/cgame/cg_info.cpp#L385), [`CG_Credits_Draw`](../../references/OpenJK/codeJK2/cgame/cg_credits.cpp#L486) | [`DrawClassicHud`](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::DrawClassicHud") | Loading and credits sit outside in-game Classic HUD ownership. No Outcast credits parity established. |
| CX08 | [`CG_Trace`](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L151), [`CG_TransitionSnapshot`](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L119), [`cgi_Milliseconds`](../../references/OpenJK/codeJK2/cgame/cg_syscalls.cpp#L54) | [`idClip::GetTraceClipModels`](../../src/game/physics/Clip.cpp "idClip::GetTraceClipModels"), [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp "idGameLocal::RunFrame") | Native replacement. SP consumes Q4 collision and the current frame time. Snapshot translation and the cgame syscall ABI are outside this SP port. |

## Academy comparison

Outcast [`CG_DrawCrosshair`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1318) and Academy [`CG_DrawCrosshair`](../../references/OpenJK/code/cgame/cg_draw.cpp#L2544). Unresolved for Academy vehicle targeting. Screen projection remains a Q4 operation. Source review only.

### Yavin dependency audit · 2026-12-12

Academy [loading](../../references/OpenJK/code/cgame/cg_info.cpp#L823) uses a first-map title card except on full save restore. Scripted movies jk0101_sw, ja01 and ja02 need Academy media resolution. [Source evidence](jkx-sp-sourcemap.md#academy-mission-dependencies). Runtime pending.

### Academy movie transport

`FormatVideo` qualifies the session definitions with the source title. `convert_yavin.py movies` uses native RoQ validation and the four local Academy tc images. `code/client/cl_cin.cpp` supplies the 9 s delay, 81 s endpoint and 2480 ms fade. Academy’s 411-frame logo and crawl use separate cinematic music. JA01 and JA02 contain 451 and 442 frames with embedded sound at 30 fps. Initial playback failed on the duplicated RoQ header read.

### Movie decoder regression

Both 5045f27ac1 and ba691fc29d added a checked read to `idCinematicLocal::InitFromFile`. After integration the second read replaced the file header with payload. Retain the first checked read and the independent replay seek. Staged Academy session playback passed for the crawl and two movies.

**2026-12-12 · Academy cast.** The six primary doubles use the same `actor_fill_material` binding as playable characters. A dialogue run after regenerating the cast no longer rejected `SET_MORELIGHT` on cinematic Rosh and Jaden. Appearance remains unqualified. The separate student cast requires a decision on lit blended hair.

**2026-12-12 · Opening playback follow-up.** The cast generator enables cinematic hand props for actors with the left tag binding. Full playback reached the map exit without the earlier rejection of Alora’s datapad. The recorded test checks rejected requests and playback completion, not prop orientation, subtitle synchronization or the visual match of camera tracks.

**2026-12-12 · Academy student skins.** Two-sided, single-stage actor materials with diffuse lighting and standard alpha blending use Q4 diffuse coverage at 0.5. This trades soft edges for depth and lighting. Q4 twoSided implies no shadows, so the converted cards specify forceShadows and noSelfShadow. The Yavin student set uses this rule on jedi_hf/hair_03_alpha and jedi_rm/head01_alpha and head02_alpha. Existing foliage and non-actor paths are unchanged.

**2026-12-12 · Speech.** Converted Academy voice samples now opt into the same native voice and occlusion flags as Outcast. Explicit global and attenuated shaders retain their own range. The existing emitter-driven face system remains the animation owner.

Academy speech: convert_yavin.caption_table imports retail text. bind_captions maps sound shader names to native lipSync text keys. jkx_yavin_captions.py checks all 15 tables and optionally the staged cue bindings. New translations await language review.

JKX cinematic autofocus uses a 1.15 screen-space center width for both visibility ranking and final actor selection. Aperture, speaker preference, depth range and interpolation retain their existing rules. The native CinematicDepthOfFieldCoreTest confirms higher off-center weighting at identical depth.

CinematicDof_EntityFocusPoint samples the two animated eye joints on single-mesh JKX actors before falling back to head or gameplay eye height. No actor aim, camera depth range, lens, or shot coordinates changed.

Yavin runtime (2026-12-12). With ui_subtitles 1, English and Hungarian playback each resolved 19 distinct opening captions exactly once. Cue 17 is an uncaptioned pain sound. All 930 localized entries passed the table check. The staged declarations bind 19 references on Yavin1 and 30 on Yavin1b. Thirteen table entries have no binding in this subset. The other languages still need visual and linguistic review. The 40 s seated conversation shows both faces in focus. Audio output was muted.

JKX cinematic framing (2026-12-12). The earlier 15 percent screen-space weighting remains. The native adaptive actor lens now uses 24 percent of focus depth with a 48 to 72 unit sharp range each side. The pilot close-up measured a range of 48 instead of 10 at f/2. Speaker selection and maximum blur remain unchanged.

### Classic presentation ownership

jkxClassicHud selects Classic using CampaignTitle and cg_hudStyle. Movement bounds and individual actor overrides no longer select the interface. jkxDatapad owns campaign page selection and mission rows. Stock rendering stays in idPlayer. SP dispatch is source-reviewed. MP overlays remain deferred.

### Academy interface assets

The Academy presentation and hud steps invoke jkxQ3Convert --title jk3 jk3-classic-hud. Two staged passes validated 85 images including 55 common paths. ui/hud.menu supplies 25 signed rectangles including the mirrored frame. The four retail language tables supply 94 entries each. The Outcast release installer remains Outcast-only.

### Academy graphical HUD

DrawHUDJK3 draws signed Academy menu rectangles and four tics per gauge. The two scanline items in retail hud.menu are commented out. Force ranks and equipped saber abilities supply the Force display. Staged Yavin1b showed the mirrored frames, single-saber style, inventory selection and a controlled rank-2 Mind Trick selection. Selection audio is registered and the tests are muted. invnext, invprev and invuse use existing supported items. Stock and MP bypass this draw path.

### Academy Classic datapad

Academy SP uses the map title to select Mission, Weapons and Force. Tab opens and resumes. Horizontal input skips Outcast Inventory and the unused Moves slot. The retained UI draws localized objectives and descriptions over animated Q4 materials. Yavin1b captures verified the rescue objective, available weapons and Force powers. Outcast keeps its own four pages.

### Deferred Academy Moves page

With Academy saber support, restore the Moves tab for Acrobatics, Fast, Medium, Strong, Dual and Staff. Check learned-style availability, localized instructions, preview model and animation, hilt and blade attachments, and jump, roll and saber sounds. Until then neither mouse nor keyboard selects that page.

### Classic HUD qualification on 12 December 2026

The staged client loaded Yavin1b, Pit2, Kejim Post and Pit in one process. A repeat with jkx_classic_runtime.py captured 13 fresh images across Yavin1b and Pit2, including page wrap and resume. French Weapons displayed accented text. Stock showed the inherited lower panel. Yavin1 transport at 14 s showed no gameplay gauges. These were muted 720p runs. The harness checks map order, image writes and loading errors. Visual appearance needs manual review. jkx_classic_assets.py checked 25 signed rectangles, 85 bindings (55 shared images) and 94 entries in each of English, French, German and Spanish. German and Spanish were checked as data only. No MP HUD qualification.

### Classic objective notifications

Outcast and Academy Q3_Interface.cpp set missionInfo_Updated for objective shows and success. Classic uses the existing pending notice and close event with the retail cg_missionInfoFlashTime default of 10000 ms. Additional updates share the active deadline. Opening the datapad acknowledges the update. Stock retains the Q4 cards. Outcast cg_draw.cpp uses two lines at virtual y 320 and 345 and CG_DrawMessageLit pulses every 600 ms with sound/interface/update. Academy uses one line at y 20 and omits the gameplay lamp call. The retained UI uses its own font and CT_LTRED1 color. Muted Kejim Post and Yavin1b captures showed the two layouts and no remaining notification after closing the datapad. The Outcast sample was converted but audible playback was not evaluated.

### Classic localization and East Asian text

On 12 December 2026 the installed Classic tables passed tools/tests/jkx_classic_assets.py for 15 languages without English fallback. The check resolves 100 Outcast and 94 Academy datapad strings, 12 objective and failure strings and two notifications. The original four languages retain retail text. French and German supply explicit same-spelling tab labels omitted from the original exports. The other eleven languages use concise localized summaries and preserve title-specific Force durations and saber ranks. The Outcast DATAPAD engraving is part of the retail image.

Hungarian and Chinese were checked on both campaigns at 720p. Japanese Weapons and Korean Inventory were inspected on Yavin1b and Kejim Post respectively. This supersedes the earlier Chinese question-mark finding for these screens. Other locales have data coverage, not exhaustive visual or linguistic review.

The JKX package supplies language-specific lowpixel faces for Chinese, Japanese and Korean through normal Q4 font selection. Regenerate after adding characters with python tools/ui/build_classic_fonts.py using fonttools 4.59.2. The script subsets Noto Sans SC, JP and KR from google/fonts at 97b86ff6f36da243cc5de16185f9e82eebec2970 for the project strings, keeps the source license in LICENSES/JKX-Classic-OFL.txt and packages it as fonts/OFL.txt. No network or font generation is needed during ordinary builds.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

Academy modular skin conversion uses one MD5 mesh per family with per-surface slots. Native skin declarations enumerate head, torso and leg combinations. The final wildcard hides every unused slot. Detached body meshes and low-LOD traces need their own surface visibility review.

Live Yavin1b accepted six non-default combinations and rejected an invalid head. Q4 reported nodraw as an unknown material keyword. Hidden slots now use a zero-stage non-shadowing declaration. Visual recheck required after regeneration.

### Academy SP customizable tint

Q3 material planning identifies a lightingDiffuseEntity base with a same-image lightingDiffuse alpha overlay. For modular character materials the native converter separates fixed and tintable RGB contributions. The original image remains available for actor fill. The staged --pixels fixture verified the complete alpha-weighted split of all 95 pairs and exact reconstruction at white in texture space. This does not measure renderer output after compression or lighting.

[Academy movement](jkx-sp-sourcemap.md#academy-movement-qualification) uses the equipped model’s clip names. BodyLegClip requests air and landing clips. The saber controller owns the lateral attack and Speed leap strike. idActor::UpdateAnimationControllers already clears IK outside grounded gait. Mid-roll headroom remains a physics query.

[Academy arsenal baseline](jkx-weapon-source-inventory.md#academy-arsenal-baseline). Academy standard and legacy pistols retain separate projectile and selector identities despite common firing code.

Academy equipment — the native HUD import includes the portable sentry icon. The weapon selector and weapons page now share the Academy pistol entry with its distinct retail title and description. Existing string numbers remain stable. Staged conversion produced 86 images and 98 labels. See the [inventory fixture](jkx-weapon-source-inventory.md#academy-inventory-command-order) for input evidence.

### Academy SP Sight

The eligibility test in jk3sp/force/Policy.h follows cg_players.cpp. Hints bypass range, rank one excludes ordinary items, and the forward cone narrows to 0.99 at 1024/2048/4096 units. PresentSight uses the local view, existing render models and a translucent overlay. Native checks exercise the cone and rank boundaries. Yavin1b loaded the material during Sight. Closed portal visibility and exact silhouette appearance are unverified. HUD and datapad changes are deferred.

### Closed portal qualification

In the two-area saber_return_portal fixture the player uses a JK3 override and a live Academy humanoid stands across the gate. The original viewer-only render copy had no area reference on the near side and vanished with the source. PresentSight now supplies a deferred projection bound covering viewer and target to the native BSP placement walk, without connecting areas or altering the source model. At 1280×720 the lower-body sample measured 0 red pixels closed, 1358 with Sight, 1358 on reload and 0 after deactivation. The script and assertions live in tools/tests/jkx_force_portal.py. Static item and hint visuals remain unmeasured.

### Academy Sight projections

The closed-portal fixture checks the same red opponent, yellow pickup and blue forcevisible prop before and after reload. Ordinary allies use green. See the [Force inventory](jkx-force-source-inventory.md#sight-objects-and-world-hints) for the measured rank behavior. Stations and active explosives have source checks only.

The Reborn boss torso uses lightingSpecular over an opaque skin. Native conversion now binds its highlight as a Q4 specular map. The original alpha blend is approximated by the lighting interaction.

Cinematic scepter geometry is reused by Academy combat. Conversion now exports both original equipment tags and six Academy sound dependencies. The retail particle scripts are not converted by this change.

Academy NPC speech selection uses the same three-second failed-push and deflection deadlines in both SP sources. The profile importer records voice names. Missing voice sets prevent full playback qualification. See [Jedi evidence](jkx-jedi-source-inventory.md#jedi-qualification-on-the-staged-academy-profiles).

### Academy specialist voices

The native combat plan deduplicates NPC snd profiles. The existing voice importer resolves misc MP3 and WAV cues for these profiles and writes voice entity definitions plus native sound shaders. The staged roster check verified 31 Tusken, 29 Noghri, 50 Kothos and 52 Dark Rosh samples. Both twins use the same profile. This checks asset resolution, leaving audible playback and contextual line choices unverified.

See [mobile vehicle ownership and outstanding dependencies](jkx-vehicle-source-inventory.md#state-and-consumers).

Academy SP [mounted primary reserve](jkx-vehicle-source-inventory.md#primary-ammunition-feedback) follows the active single-row branch.

### Campaign vehicle targeting

[DrawReticle](../../src/game/jkx/gamesys/Crosshair.inl) projects Classic mobile mount aim and leaves Stock to the native cursor. See the [five profile switching checks](jkx-vehicle-source-inventory.md#classic-mounted-reticle).

Vehicle audio uses positional Q4 channels. See [occupied mount sounds](jkx-vehicle-source-inventory.md#occupied-mount-sounds) for the import counts, missing turbo asset and muted checks.

Academy mounts distinguish vehicle-following and stationary audio. See [shift and flyby playback](jkx-vehicle-source-inventory.md#shift-and-flyby-playback).

#### Academy animated response speakers

See [Animated response speakers](jkx-mission-source-inventory.md#animated-response-speakers--2026-12-15) for the JK3SP-only presentation path and evidence.

#### Academy selection tutorials

See [Selection tutorials](jkx-mission-source-inventory.md#selection-tutorials--2026-12-15) for the JK3SP-only presentation path and evidence.

#### Academy tier completion screens

See [Tier completion screens](jkx-mission-source-inventory.md#tier-completion-screens--2026-12-15) for the JK3SP-only presentation path and evidence.

## Campaign locomotion

PM_Footsteps and ready saber handling differ between titles. [BodyLegClip](../../src/game/jkx/gamesys/PlayerAnimation.inl "idPlayer::BodyLegClip") keeps Kyle's WALK1 and RUNBACK1. The JK3SP branch now asks the equipped rig for the authored gait by current style. [UpdateAnimState](../../src/game/jkx/gamesys/PlayerAnimation.inl "idPlayer::UpdateAnimState") follows that gait on a ready torso. The saber controller still owns cuts. MP selection is unchanged.

Staged Pit verified Kyle's RUN1 (Bryar), RUN2 (saber), WALK1, CROUCH1WALK and RUNBACK1. Frame counts/rates in retail _humanoid/animation.cfg and the converted MD5 clips matched at 26/40, 26/40, 26/20, 24/20 and 10/20 respectively. No animation retiming. In Yavin1b the previous WALK1 and dual/staff RUN2 changed to WALK2, RUN_DUAL and RUN_STAFF. Observed both channels, WALKBACK_DUAL and RUNBACK2, plus T6 and A7/T7 torso actions over the matching running legs. These checks cover clip selection and travel speed, not visual foot slip or every blend frame.

### Foot motion at loop boundaries

2026-12-15 [PX02 measurements](jkx-player-source-inventory.md#authored-gait-cycles). Peak displacement of either tarsal joint relative to the player origin per 16 ms of steady motion fell from 7.91 to 3.95 units for Kyle's saber run, 6.59 to 1.68 walking, 7.76 to 2.04 running backwards and 7.92 to 3.94 running with the Bryar. OpenJK Outcast measured 3.93, 1.67, 2.00 and 3.92 respectively on the same Kejim line. These peaks measure pose continuity. Some world-space foot drift remains in both games.

### Campaign release and actor scope

2026-12-15. Kejim Post RUN2, WALK1 and RUNBACK1 returned directly to Kyle's strong stance. RUN1 returned to STAND1 with TORSO_WEAPONIDLE2. Yavin1b single run and walk returned to STAND2, dual run to SABERDUAL_STANCE and staff run in both directions to SABERSTAFF_STANCE. The [release check](jkx-player-source-inventory.md#campaign-stopping-decisions) observes selected clips during the blend.

Asset inspection only for other actors. All 28 staged JK2MP bot definitions inherit Kyle's explicit gait bindings through kyle_saber_style_model and share his clip index. The loop correction reaches those bindings. Ordinary Jan, stormtrooper and Luke walk/run aliases reference separate MD5 files outside the matching library entries. Their locomotion and NPC movement orders need independent qualification. The SP player release decision excludes bots and NPCs.

The later [NPC cycle qualification](jkx-npc-source-inventory.md#npc-locomotion-cycles) covers standalone movement aliases. A synthetic forward root requires a closing MD5 key at full stride distance. The native converter handles this separately from player gait interpolation.

### NPC stance blending

2026-12-15. The [forward gait checks](jkx-npc-source-inventory.md#forward-gait-blends) sample actual Q4 CycleAnim and synchronized torso weights through testMission feet. Retail timing is verified for both SP titles on the Kejim lane. Sole placement and agreement during turns remain open.

### Academy campaign paths

Both campaigns enter [projected reticle drawing](../../src/game/jkx/gamesys/Crosshair.inl "idPlayer::DrawReticle"). Academy target classification remains partial. The [goggles command](../../src/game/gamesys/SysCmds.cpp "Cmd_UseLightAmpGoggles_f") checks the inventory item. [Presentation](../../src/game/jkx/gamesys/LightAmpGoggles.inl "idPlayerView::PresentGoggles") frees illumination on battery exhaustion.

[SP bolt presentation](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Present@1") updates layers from the moving projectile and its charge, independently of the muzzle light and impact. This source review establishes shared flight drawing. It does not certify every charge appearance or remote view.

## Academy multiplayer specialization

CG_DrawSiegeTimer uses the match deadline. CG_DrawSiegeDeathTimer uses the local reinforcement deadline. Neither belongs to campaign objective presentation.

## Multiplayer pickup poses

2026-12-16 One-bounce FFA2 refresh published 513 arena files. A staged client at 100 ms logged 16 distinct item poses including all seven weapon types and the three new ammunition types. The joint warning check passed and jump frame 885 matched the server.

After the MP firing changes, two FFA2 clients at 100 ms latency, 10 ms jitter and 1% loss each sampled 16 pickup types without a joint warning. Both completed a saber cut and rendered three pistol projectiles. Each pair of primary shots fired 50 simulation frames apart. The largest observed player baseline was 3171 of 4096 bits. Outcast FFA Raven separately sampled 15 pickup types with three bot pickups. That observer sample had no shots.

Both retail MP versions select a simple icon or a world model in CG_Item. SP does not run the MP item style rebuild. In Q4, CommonRun clears renderEntity when the simple-item setting changes, including during connection. The native spawn-argument parser restores the mesh but has no pickup animator. The [pose owner](../../src/game/jkx/jk2mp/ArenaPickup.cpp "jkxArenaPickup::RestoreItemPose") reuses its animator on restoration and binds it on first entry from sprite mode. This leaves the separate pickup trigger and spin unchanged.

On FFA2 the initial client emitted 25 missing-joint warnings across four weapon meshes. After rebinding there were zero, with pose samples for all four and normal jump and movement completion. This checks model binding only.

The shared native ExportArenaItems table now includes the disruptor, DEMP2, rocket launcher, rockets, thermal, tripmine and detpack ammunition from both MP bg_itemlist tables. Campaign conversion follows its separate entity rules. FFA2 contains six of those seven additions. Native conversion produced 47 pickups instead of 35. Removing the arena pickup blocks from both generated map texts yielded identical content. The new weapons use existing model definitions, and the ammo models come from the installed Academy MD3s. This does not establish equipment or combat parity.

Use tools/build/convert_jk3_arena.py refresh with the original --q4, --academy and --map arguments for a published arena. It requires a matching publication receipt, checks for edits before moving any files, then runs native scene conversion, dmap, AAS and a one-bounce bake. Failed conversion due to existing material metadata restored the previous map. Refresh now parks the corresponding shader, image and sky metadata too.

The FFA Raven observer fixture also passed with ten stationary item types, five rotating types and zero missing-joint warnings.

## Shared Classic match drawing

[DrawMatch](../../src/game/jkx/mp/hud/ClassicHud.cpp "jkxClassicMatchHud::DrawMatch"), [DrawScoreboard](../../src/game/jkx/mp/hud/ClassicHud.cpp "jkxClassicMatchHud::DrawScoreboard") and text rendering now live under mp/hud. Outcast inventory and player indicators remain in jk2mp/hud. The extraction kept the function bodies identical. FFA Raven at 100 ms matched 23 health and Force samples both before and after the move, including a held scoreboard, scale change, Stock switch and Classic restoration. Academy dispatch was still disabled during that comparison.

## Academy multiplayer Classic

Academy MP CG_DrawStats calls CG_DrawHUD. [DrawHUDJK3](../../src/game/jkx/hud/ClassicHudJK3.cpp "jkxClassicHud::DrawHUDJK3") shares the signed ui/hud.menu frame, meter and digit geometry with Academy SP. The viewed multiplayer snapshot supplies predicted Force and saber draw level. Replicated Force ranks determine visibility. CG_DrawSaberStyle groups 1 and 5, 2 and 6 and 7, 3 and 4. SP retains its own cvar and campaign resource reads. Neither Outcast HUD uses this layout.

The first two-client FFA2 pass at 100 ms matched 39 and 21 samples, but both normal and 1.25 scale showed the Outcast tie text over the right meter. Retail disables score bias, uses score_line at relative (-150, 92), appends the frag limit in Duel and suppresses this line for Power Duel. The revised path anchors the localized line to that frame. CG_DrawMiniScoreboard skips FFA. The leader or Duel opponent instead comes from native ranked slots. The Academy red team is slot zero in both match and scoreboard colors.

CG_DrawScoreboard delegates to CG_DrawOldScoreboard during held display and intermission. Shared Classic draws the sorted Q4 rows. Local highlight, spectator grouping, warmup, following, votes, team flags and network feedback have shared paths. These remain partial. Native ping/loss and lag flags differ from the rolling samples and oldest-command check. Team votes, relative flag art, portraits, full weapon and power selectors, tournament awards, and Siege and role panels still require work. A HUD sample alone does not qualify those paths.

FFA2 with two clients at 100 ms matched 45 and 23 health and energy samples after the correction. Both showed the two-player board, changed scale to 1.25, switched to Stock and resumed Classic. The scaled capture showed the score clear of the Force dial. Server and client snapshots were unchanged. The observer tests for roles, timed awards and team indicators are separate.

## Multiplayer holdable selection

Both single-player CG_DrawInventorySelect paths read campaign inventory. In both multiplayer games BG_CycleInven skips unavailable tags in each direction and CG_DrawInvenSelect reads the selected tag and possession mask. Academy adds large bacta, jetpack, dispensers, E-Web and cloak. Outcast Classic currently cycles bacta, binoculars and sentry. Academy MP inherited those indices but drew campaign items, so a valid selection could display the wrong icon.

The native Academy HUD export appends seven missing bg_itemlist icons after existing SP media indices. Seeker, normal bacta, binoculars and sentry already have shared declarations. Media availability alone does not establish pickup, selection or use.

The maintained hud step produced 98 image declarations and 102 localized entries. All eleven MP holdable images matched effective retail archive bytes, including the shared shieldwall and both JPEG dispensers. Native material and RBSP fixtures passed. Actual selection rendering remains unverified.

[CycleInvenJK3MP](../../src/game/jkx/jk3mp/hud/Inventory.inl "CycleInvenJK3MP") orders the currently replicated medpac, binoculars and sentry by retail tags 3, 5 and 6. Previous and next skip absent items. [DrawSelection](../../src/game/jkx/hud/ClassicHudJK3.cpp "DrawSelection") reads the same possession and icon data, uses the 1,400 ms display interval and resolves the localized name. Invuse inserts the selected impulse before the next queued command. The old two-item fixture issued no binocular requests and attempted a medpac after the queued script ended. Automatic selection of the latest pickup, unreplicated equipment and the remaining item types still need work.

At 100 ms two staged selector runs drew bacta, zoom, bacta, zoom with exactly two carried icons. The first capture showed the center icon covering part of the name. Drawing text after the icons restored the label. Server and owner accepted zoom with the saber, cancelled on weapon change and matched both pistol toggles and both 40-degree settles. Baseline size stayed at 3,171 bits.

## Academy multiplayer bolt layers

Academy CG_Missile dispatches a weapon trail separately from impacts. The Bryar alternate trail adds charge layers. Both JKX MP variants share [preview selection](../../src/game/jkx/mp/BoltPrediction.cpp "jkxBoltPrediction::Start") and [flight drawing](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Present@2"). Academy substitutes pistol speed. The preview clamps power to 1 through 5. Confirmed client launch reads bryar_charge from the projectile definition. Separate beam and sprite handles survive a missing render model.

The [FFA2 handoff checks](jkx-force-source-inventory.md#academy-multiplayer-specialization) measured shooter renders. They do not compare all five charge profiles at a remote observer or establish a visible flight frame for a shot already terminal on receipt.

## Outcast multiplayer reconciliation

PlayerView calls [DrawReticle](../../src/game/jkx/gamesys/Crosshair.inl "idPlayer::DrawReticle") for Classic MP. The view projects the traced point, then player state determines tint and whether the name is shown. Spectators and concealed players bypass the ordinary red or green name path. Non-player colors remain a separate check.

Retail cg_view.c forces third person for a living saber wielder before CG_AddViewWeapon. JKX permits [first-person presentation](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentFirstPersonHilt") for the local owner. Retail WP_SaberPositionUpdate and saberBackToOwner choose the loop. CG_EntityEffects updates the sound origin. JKX stops the held hum in flight and [updates the emitter](../../src/game/jkx/weapon/SaberBlade.h "UpdateFlightSound") at the travelling hilt. A return starting beyond 512 units plays the hum early because the JKX switch uses return state alone. These findings are source-only.

## Outcast single-player reconciliation

Source comparison. [Present](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Present@1") uses the live projectile origin and velocity, clears a hidden or stopped bolt and selects the charged profile. ReadLayers accounts for the first two layers before adding further charge units. This path is independent of the current view owner. No new observer images were taken. Native DamageImpulse receives a view-local direction. Shield hit placement alone cannot establish the complete CG_DamageFeedback response.

### Yavin dialogue rebinding · 2026-12-16

The old female voice receipt validated its own files after ICARUS renumbered samples. Yavin1b cue 4 had become Rosh while Jaden 01jak005 moved to cue 7. Scene and script publication now rerun the native voice adapter against current script identities. Unchanged recordings retain their existing ownership. The staged caption fixture checked 13 alternate shader and WAV links across both Yavin maps and 62 references in 15 languages. This checks asset selection independently of audible playback.

### Academy SP style display · 2026-12-16

The Classic HUD now reads the same equipped style as WeaponSaber via SaberStyleJK3. CG_DrawSaberStyle groups dual and staff with medium and Tavion with fast. MP still reads the viewed player's snapshot. Yavin1b Vulkan qualification deliberately set Outcast saberStyle to 3. The starting single saber displayed the yellow medium arc during the first tree encounter. The session also resolved both sound and lip sync to yavin1b_cue_7_fmle. Audio output was muted.

### SP Bryar flight

Jedi-Outcast@85f5846 and Jedi-Academy@d71d53e code/cgame/FX_BryarPistol.cpp 19–54 and 86–121 retain the same decisions at OpenJK@260c59c2. CG_Missile (original cg_ents.cpp 1010–1122 and 1065–1191) dispatches on the firing mode. OpenJK's Academy vehicle path does not control on-foot bolts.

[Launch](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Launch") picks the NPC primary profile by owner. Reflection restarts the 75 ms shortened tail. Alternate shots use the regular shot plus one additive effect per extra charge. The native charged profile includes the first pair of extra layers, then ReadLayers duplicates that pair for charges three through five. Q4 submits persistent sprites and beams instead of replaying the scheduler. At 95d93b942 a launched bolt with zero velocity clears its visuals. Raven falls back to the snapshot trajectory and then up. This review concerns decision order, not pixel or emitted-light equivalence.

The SP correction follows the same fallback in FX_BlasterProjectileThink (original Outcast 16–51 and Academy 16–58, unchanged in OpenJK). Q4 sets the forward axis at launch and reflection. [BoltFlightDirection](../../src/game/jkx/weapon/BoltFlight.h "BoltFlightDirection") uses it when linear velocity vanishes, then uses world up. The Academy EF_USE_ANGLEDELTA override is separate from the ordinary trajectory path. Multiplayer replay is unchanged.

SaberSweepTest exercised all three direction cases. Staged and linked DLL SHA-256 CE99CFC46FEBE6F5FDBEBEE4BB61A5905AC74B2D58D505B149CE2191D2E1EA04 passed 48 player and NPC cases in shared_weapon_runtime on Pit plus the three Yavin1b cinematic Bryar shots. Both used Vulkan, muted isolated 720p. Live fire verifies weapon regression only. No stationary or reflected frame was visually qualified.

## Classic match overlay source review

Raven Outcast 85f5846 and Academy d71d53e supply the original calls. OpenJK 260c59c2 supplies the later Academy comparison. JKX block history (git log -L) traces the separate vote, flag, spectator and connection checks to 362895d1a. The Academy ranking branch has later changes in 827730f22. Player.cpp passes the viewed player, MultiplayerGame.cpp publishes the GUI fields and submits score rows separately. Source review only throughout this appendix.

### Presentation match-summary

Mapped blocks `presentation.match-summary.mp.1`.

**JK2MP** DrawMatch reads oq4_clock before team rows or the two ranked names and local gap. Q4 owns clock and standings. The local gap is suppressed for spectators and tie text depends on the native flags.

**JK3MP** DrawMatch switches from team scores to one opponent or leader only for active living viewers outside Power Duel. Raven omitted the two-place FFA list and skipped the Siege mini-board. JKX still runs its general team branch.

### Presentation match-board

Mapped blocks `presentation.match-board.mp.1`.

**JK2MP, JK3MP** The native scoreboard supplies ordered rows and a review flag instead of intermission re-entering the cgame scoreboard. Up to 15 rows show local tint, spectator substitution, score, ping and minutes. Review replaces the title without tournament awards.

### Presentation disconnect

Mapped blocks `presentation.disconnect.mp.1`.

**JK2MP, JK3MP** Player HUD reads IsLagged even with the statistics switch off. The engine supplies the stall verdict instead of comparing oldest buffered commands to snapshot time and blinking a network icon.

### Presentation lagometer

Mapped blocks `presentation.lagometer.mp.1`.

**JK2MP** The optional readout follows the independent interruption check. Ping and loss replace Raven’s frame and snapshot sample histories.

**JK3MP** The release CG_DrawLagometer at cg_draw.c line 5059 only invokes CG_DrawDisconnect. OpenJK reinstates sample drawing. JKX reads Q4 ping and loss on demand. Graph absence applies to the later implementation. The release had no graph here. JKX adds numerical statistics.

### Presentation spectate

Mapped blocks `presentation.spectate.mp.1`.

**JK2MP, JK3MP** Local spectator state selects the follow name and three input hints before the respawn alternative. The viewed actor supplies combat data independently. Native follow state replaces Raven’s snapshot flags and mode prompts.

### Presentation flags

Mapped blocks `presentation.flags.mp.1`.

**JK2MP, JK3MP** Inside team scores each flag consumes its indexed native state and optional carrier name. Carrier, dropped and home are localized text. Raven’s perspective-dependent flag icons and Academy CTY art are outside this path.

### Presentation vote

Mapped blocks `presentation.vote.mp.1`.

**JK2MP, JK3MP** Positive remaining time and a nonempty caller gate jkx_vote and both bound keys with counts. The native producer owns vote text and timing. This block does not calculate Raven’s clamped seconds or play a vote-change sound.

### Presentation warmup

Mapped blocks `presentation.warmup.mp.1`.

**JK2MP, JK3MP** Warmup status and readiness precede countdown clock and sudden death in one exclusive chain. Q4 supplies the phase and clock. Raven’s opponent-specific warmup and countdown sounds have no direct owner in this draw call.

### Presentation siege

**JK3MP** Academy draws separate team timer and death timer menu items. Native DrawMatch only reads generic game and respawn clocks. No Siege team timer selection or reinforcement deadline binding. The general respawn number cannot establish either.

### Presentation pickup-pose

Mapped blocks `presentation.pickup-pose.mp.1`.

**JK2MP, JK3MP** Raven CG_Item submits the pickup model. JKX binds the converted pose at spawn and when simple-item changes rebuild the render entity. Static models need no joints. A mismatched pose is fatal and the animator supplies the joint buffer on success. This maps pose validity only, independent of bob and spin.

JKX 9dc3a2a03 locates the model repair in ArenaPickup despite its Outcast directory.

### Presentation mp-holdables

Mapped blocks `presentation.mp-holdables.mp.1`, `presentation.mp-holdables.mp.2`, `presentation.mp-holdables.mp.3`, `presentation.mp-holdables.mp.4`.

**JK2MP** Outcast MP inventory commands cycle three slots and the local DrawPlayer paints owned icons. The timed roster and localized label cover a subset of retail holdables.

**JK3MP** The MP command checks living non-spectator ownership, cycles eligible tags, then queues use or sets itemEndTime. DrawSelection reads the same table. Tags 3, 5 and 6 are independent of SP indices. Other selectable Raven items and per-item restrictions remain open.

Academy d71d53e codemp/cgame/cg_draw.c defines CG_DrawInvenSelect at 2416 and calls it at 9907. JKX b6440fce6 pairs its draw branch with the tag table.

### Presentation inventory

Mapped blocks `presentation.inventory.mp.1`, `presentation.inventory.mp.2`.

**JK2MP** DrawPlayer returns for a remote view before comparing item expiry against now and Force expiry. The selected item gets a larger icon and label. The three-slot offset uses fixed indices even when another slot is empty.

**JK3MP** DrawHUDJK3 calls DrawSelection. An item deadline tied for latest beats Force and weapon selection. Only owned supported tags enter the icon list, so this cannot display the complete retail set.

### Presentation active-powers

Mapped blocks `presentation.active-powers.mp.1`.

**JK2MP** Outcast evaluates viewed state before the local selector guard. Four icons stack upward for Speed, Trick, Grip and Lightning. This differs from iterating retail active bits.

**JK3MP** CG_DrawActivePowers filters zoom and spectators and adds Rage recovery. DrawHUDJK3 reads known powers and energy only. No Academy active power strip or Rage recovery indicator.

### Presentation rocket-lock

Mapped blocks `presentation.rocket-lock.mp.1`.

**JK2MP** The equipped rocket launcher supplies positive lock time to DrawPlayer. One to eight ticks grow at screen center instead of tracking projected target bounds.

**JK3MP** Raven passes lock index and time from the snapshot. Academy bypasses Outcast DrawPlayer. No matching target lock sequence on the Academy Classic path.

### Presentation low-ammo

Mapped blocks `presentation.low-ammo.mp.1`.

**JK2MP** Outcast DrawPlayer checks ReserveKey and zero total rounds. Both Raven CG_DrawAmmoWarning bodies are compiled out. The localized empty alert is additional JKX feedback. Historical partial status covers the mod feature only.

Academy has no standalone warning obligation under the same disabled body. Neither title should infer retail low-ammo thresholds from this function.

### Presentation dials

Mapped blocks `presentation.dials.sp.1`, `presentation.dials.sp.2`, `presentation.dials.sp.3`, `presentation.dials.mp.1`, `presentation.dials.mp.2`, `presentation.dials.mp.3`.

**JK2SP** Classic dispatch passes datapad mode to Outcast. Health scales the face and the first known Force binding enables energy ticks. Inventory and spawn state supply the values. Flash and ammo warning cadence remain unqualified.

**JK3SP** Academy draws layout tics and amounts then dispatches DrawAmmo for the weapon or style. A rising round count starts a 200 ms notice. Exact timing across weapon switches is unresolved.

**JK2MP** DrawHUDJK2 reads the viewed MP snapshot and SaberDrawStyle, then delegates secondary indicators to DrawPlayer. The original frame routines fold into a shared drawing pass. Numeric credit excludes matching all flash intervals.

**JK3MP** DrawHUDJK3 uses multiplayer Force knowledge and energy, omits personal score in Power Duel and delegates ammo and style. Converted tics cover the core meters. Retail double-ammo presentation and warning cadence remain unresolved.

The 827730f22 change extends the Academy drawing path to the viewed player. Mapping CG_DrawActiveFrame here covers only the meter call.

### Presentation datapad

Mapped blocks `presentation.datapad.sp.1`, `presentation.datapad.sp.2`, `presentation.datapad.sp.3`.

**JK2SP** Classic passes datapad mode to DrawHUDJK2. Input edges drive page and selection state through the GUI. The fourth Outcast page is available. The binding concerns navigation and populated entries, not identical coordinates.

**JK3SP** Campaign title dispatch selects DrawJK3, while HandleDatapadInput skips the unsupported tab and updates selection separately. Weapon and Force entries use the Academy layout. Moves demonstrations remain blocked.

Page data in 0386afd17 is distinct from input in 54e09ae3c. The Academy HUD symbol is present in OpenJK code/cgame/cg_draw.cpp. Do not assume its call is active in the original build.

### Presentation reticle

Mapped blocks `presentation.reticle.sp.1`, `presentation.reticle.mp.1`.

**JK2SP, JK3SP** After UI, camera and weapon gates, the mount or weapon supplies the nominal shot ray. The native trace and projection precede classification. The projected position survives independent of living target color. Team, mines and protected turrets do not establish all Academy target exceptions.

**JK2MP, JK3MP** Active Classic MP enters the same projection, then inspects viewed target state. A concealed or spectating player contributes neither name nor team tint. Otherwise a teammate is green and other players red. Retail per-viewer concealment and name fade remain partial.

8301f1b74 anchors the shared reticle in the player include.

### Presentation goggles

Mapped blocks `presentation.goggles.sp.1`, `presentation.goggles.sp.2`, `presentation.goggles.sp.3`.

**JK2SP, JK3SP** The console command checks inventory, cameras, vehicle, health and a lit flying saber before changing zoom ownership. The view drains in 50 ms steps and releases empty illumination. Recent charge notification fades in its final second independently of remaining power. Timing of the retail zoom overrides is outside this match.

6521766f1, f18c209da and e0e4ebbb3 distinguish input, consumption and light submission. Raven CG_DrawBatteryCharge supplies the fade rationale.

### Presentation picture

Mapped blocks `presentation.picture.sp.1`, `presentation.picture.sp.2`, `presentation.picture.mp.1`, `presentation.picture.mp.2`.

**JK2SP, JK3SP** ClassicPic resolves the material and scales around a HUD anchor. Selector text is shaped separately by the native UI glyph builder. Screen aspect and ui_hudScale adjust rectangles. The text path substitutes native measurement for fixed retail glyphs.

**JK2MP, JK3MP** MP Classic dispatch shares the picture helper and the match text renderer. Widths are bounded by available space. This is primitive reuse only, without an assertion of identical fonts or an active Academy MP CG_DrawStringExt definition.

a1bcf0104 supplies the rectangle helper and 827730f22 the glyph path. Academy MP exposes the string declaration in cg_local.h.

### Presentation bolt-flight

Mapped blocks `presentation.bolt-flight.mp.1`, `presentation.bolt-flight.mp.2`.

**JK2MP, JK3MP** CG_Missile presentation splits into the live entity and a traced preview. Both submit through the same layered Present overload. The preview ages from launch and clears on expiry or rejection. Charge affects layer creation without replaying impacts. Remote charge fidelity remains partial.

SP links remain unchanged. JKX 0f32588b4 governs the preview lifetime, c4dc5fdc2 the common submission and 4a0a30f50 the charged layer read.

### Presentation impact

Mapped blocks `presentation.impact.sp.1`, `presentation.impact.sp.2`, `presentation.impact.mp.1`.

**JK2SP, JK3SP** Hitscan and projectile impacts filter materials, actor hits and attack definitions before projection onto world or static render geometry. The four-unit projection follows the trace normal. Renderer clipping replaces Raven’s fragment limits. The actor branch deliberately skips this wall mark.

**JK2MP, JK3MP** Both MP callers reach WeaponImpactEffect but CampaignTitle returns TITLE_UNSET for network games. The early return selects the native material effect. The JKX cooling scorch projection is unreachable here. Native effect availability does not prove a separate equivalent decal.

588b468d6 locates the dispatch and ce55996c6 the projection. MP links identify the rejection only. Review eligibility separately before changing either title.

### Presentation hit-feedback

Mapped blocks `presentation.hit-feedback.sp.1`, `presentation.hit-feedback.mp.1`.

**JK2SP, JK3SP** ClientDamageEffects projects normalized damage direction into view space and sends a nonzero hit to the local or followed player view. Native kick parameters and impulse suppression differ from Raven’s health-scaled kick and centered damage sentinel.

**JK2MP, JK3MP** Damage or snapshot feedback passes through the local or followed player check before DamageImpulse. Q4 owns delay and kick scaling. Raven’s directional byte decoding and centered fall indication are not reproduced here.

6c5b0782e locates view selection separately from 22159d559 impulse handling.

### Presentation flight-sound

Mapped blocks `presentation.flight-sound.sp.1`, `presentation.flight-sound.mp.1`, `presentation.flight-sound.mp.2`.

**JK2SP** CG_General selects a loop for the flying blade. JKX player and Jedi updates move an independent emitter and restart only when the sample changes. Throw ranks one through three select spin three through one and returning uses the hum.

**JK3SP** The same emitter follows the lit hilt and switches on return. Academy exempts SABER_STAR on return and handles the Sith sword spin specially. The shared rank selector lacks those distinctions.

**JK2MP** Raven sends a loop from throw and return state. JKX samples the replicated hilt on new frames and updates the positional emitter for a lit flight. Spin and return are reconstructed locally. Exact loop continuity across skipped snapshots remains unverified.

**JK3MP** The server selects configured spin or fallback and a return loop, then cgame positions it. JKX derives the phase from replicated flight and moves an emitter on new frames. The rank path lacks the configured outbound spin choice. Remote transition timing remains unverified.

The old Academy MP CG_General candidate shows the hilt. The loop writes are in d71d53e codemp/game/w_saber.c at 6600–6612 and 8254–8258, retained by OpenJK at 7039–7051 and 8690–8694. JKX cc223e284 reconstructs missing legs and aa06de461 updates the sound.

### Presentation light-styles

**JK2SP, JK3SP, JK2MP, JK3MP** All four CG_RunLightStyles implementations sample time in 50 ms steps. An empty style stays white, one sample is constant and longer patterns wrap by length. Classic flash expiry, charge lights and CG_AddTempLight do not cycle authored world RGB tables. No general player of these sequences identified.

The former G_UpdateClassicLights candidate at dc505dc90 is transient light submission. Keep it separate from style progression.

### Presentation fragments

Mapped blocks `presentation.fragments.sp.1`, `presentation.fragments.sp.2`, `presentation.fragments.mp.1`.

**JK2SP, JK3SP** Saber cuts capture and detach posed geometry. The part schedules removal five to fifteen seconds after rest. This covers actor remains only. CG_AddFragment fades stationary fragments, resumes gravity on lost support and removes nodrop debris. A settling limb does not cover arbitrary CG_Chunks.

**JK2MP, JK3MP** Native listen-server or snapshot death feedback can request ClientGib and client moveables when configured. This is neighboring machinery only. Generic Raven fragment trajectories, surface bounces and terminal fade are unconfirmed for arena pickups and weapons.

Replace the AF pose candidate with the actual narrow SP lifetime at dee84145d and detach at bd78a6502. ClientGib at 22159d559 describes a possible MP route only. No credit for unobserved spawns.

### Presentation effect-player

Mapped blocks `presentation.effect-player.sp.1`, `presentation.effect-player.sp.2`, `presentation.effect-player.sp.3`, `presentation.effect-player.mp.1`.

**JK2SP, JK3SP** A resolved declaration reaches PlayEffect, then client Play records start, endpoint and loop and Think submits it. A missing declaration stops immediately. Native playback replaces scheduling. Neither template float parsing nor arbitrary Raven primitives are supplied by client Play.

**JK2MP, JK3MP** The effect ID trap delegates to the client. Q4 routes declared effects through game submission, broadcast or prediction policy and the client instance. The route can play converted effects. No conclusion about complete ID coverage or matching every primitive.

The former cgame/FxTemplate.cpp CPrimitiveTemplate::ParseFloat candidate concerns authoring ranges upstream of client playback and has no game-side mapping. The previous rvEffect::Play is a placed ambient wrapper. ff03938aa and f77e84035 locate shared submission and startup. The mapped decision is whether the native client can start an effect. JKX still chooses assets.

### Presentation effect-sound

Mapped blocks `presentation.effect-sound.sp.1`, `presentation.effect-sound.mp.1`.

**JK2SP, JK3SP** Raven FX helper forwards a sound request. Q4 allocates a reference emitter only for a definition with sound and passes stop to the render effect. The BSE segment chooses its channel and loop flag. A stopped looping segment releases that channel. Exact retail sound routing remains partial.

**JK2MP, JK3MP** The MP start-sound trap forwards positional audio. Converted effects acquire an emitter during Think and use Stop for termination. The BSE route does not establish parity for explicit per-entity trap channels.

The former idSound::Event_Trigger candidate is a world speaker. Follow 9001fc7b3 and c54fdfc3e into rvSegment::Check (c5cc2b3fe) and rvBSE::UpdateSoundEmitter (75863781b). These engine sites are outside the game index.

### Presentation loading

Mapped blocks `presentation.loading.sp.1`, `presentation.loading.mp.1`.

**JK2SP** Raven falls back to the screen buffer on a missing levelshot or full restore. Native map population feeds the session inventory progress. The retained GUI does not establish Outcast screenshot fallback.

**JK3SP** Raven selects a first-map title on Yavin or demo outside full restore. Native map population publishes inventory progress. This common progress path does not supply the Academy title card.

**JK2MP, JK3MP** Raven combines the levelshot and match metadata. Native spawning publishes an icon and localized text once per inventory icon. Q4 owns connection progress. The metadata path alone cannot reproduce server-specific layout or Siege exceptions.

f11209bea separates empty icon tracking. idSessionLocal::ShowLoadingGui (98b51a899) owns the actual screen outside the game index. The block covers progress publication only.

### Presentation credits

**JK2SP, JK3SP** CG_Credits_Draw advances timed credit cards and scrolling text when credits are running. CG_DrawInformation is the neighboring loading routine. The native menu credits page has no demonstrated campaign card sequence or corresponding completion hook.

### Presentation follow-up checks

These are proposed regression checks. This consolidation used source inspection and compilation only.

- Compare a static wall hit and a living actor hit with decals enabled on both titles. Trace the early material return in `presentation.impact.mp.1` against `presentation.impact.sp.1` and `presentation.impact.sp.2`. Check the actual projected mark separately from impact sparks.
- Compare Academy MP lock acquisition, loss and reacquisition with Outcast `presentation.rocket-lock.mp.1`. Record the target position and lock timer independently. Repeat with zoom and Rage recovery against `presentation.active-powers.mp.1`. The two links currently cover Outcast only.
- Follow a configured hilt through a skipped outbound snapshot and return. Check sample changes, emitter position and release in `presentation.flight-sound.mp.1` and `presentation.flight-sound.mp.2`. Exercise the Academy star and sword exceptions separately in `presentation.flight-sound.sp.1`.
- Stop a looping effect while a second instance plays. Check emitter isolation in `presentation.effect-sound.sp.1` and `presentation.effect-sound.mp.1`. Track ordinary breakable debris independently of the limited actor paths in `presentation.fragments`.
- For missing paths without target blocks, compare an empty, constant and wrapping style at 49 and 50 ms, a Siege reinforcement deadline distinct from respawn, and the final campaign card handoff. Compare map entry with a full restore separately from the icon producer in `presentation.loading.sp.1`.

## Client scene discovery

The SP and MP frame drivers in OpenJK `260c59c2` and Outcast MP `85f5846` prepare a view, submit entities and call `CG_DrawActive`. In Q4 `9453fe45b`, [Draw](../../src/game/Game_local.cpp "idGameLocal::Draw") and [SingleView](../../src/game/PlayerView.cpp "idPlayerView::SingleView") already coordinated scene submission and HUD drawing. Resolverator traced [CalculateRenderView](../../src/game/Player.cpp "idPlayer::CalculateRenderView") to ordinary Think, prediction and scene preparation. Treat `CG_AddPacketEntities` and `CG_DrawActive` as supporting the frame. MP predicted-body and weapon submission, stereo offsets, scoreboard bypasses and the Academy MP frustum remain separate checks. Test models and NPC debug cubes are developer diagnostics.

The camera and actor proposals distinguish first and third person selection, gun-locked camera overrides, sky cameras, per-axis scaling, deferred models and visual mover offsets. The SP mover applies trajectory translation from snapshot time. MP takes explicit times and Academy MP skips spectators. Physics push alone cannot settle visible drift. Compare a moving and turning platform independently. Both Academy sky paths parse sky parameters. Q4 accepts a portal camera, but authored parameter conversion still needs checking. Academy MP skeletal refinement in `CG_G2TraceCollide` belongs with predicted solids.

Both SP games use engine font drawing for proportional text. MP also measures alignment. A material rectangle does not establish those metrics. Academy SP clears its actor health list each frame before player rendering adds candidates. Academy MP gates the automap by settings, life and spectator state. Both MP lagometers sample client time minus snapshot time. [DrawMatch](../../src/game/jkx/mp/hud/ClassicHud.cpp "jkxClassicMatchHud::DrawMatch") reads ping and loss instead. Keep the existing Academy release versus OpenJK graph distinction. Resolverator traced [DamageImpulse](../../src/game/PlayerView.cpp "idPlayerView::DamageImpulse") to client damage feedback. The retail first-person blob fades over a fixed interval while Q4 uses damage definition gates. Compare first and third person after the same hit before crediting timing.

## Client effects discovery

Across the four retail trees `CG_AllocLocalEntity`, `CG_FreeLocalEntity` and `CG_AddLocalEntities` manage temporary visual entities. Q4 already supplies [registration](../../src/game/Game_local.cpp "idGameLocal::RegisterClientEntity") and [release](../../src/game/Game_local.cpp "idGameLocal::UnregisterClientEntity") at `9453fe45b`. Resolverator traced registration to client entity spawn. [RunFrame](../../src/game/Game_local.cpp "idGameLocal::RunFrame") dispatches client Think in SP. [ClientPrediction](../../src/game/Game_network.cpp "idGameLocal::ClientPrediction") gates the MP loop on a new frame. These native dispositions cover slot management and dispatch only. At capacity Raven recycles the oldest entry and Q4 schedules the new instance for removal. A saturation test should track which effect survives. Expiration, particle families and replay duplication still need independent checks.

Both SP fragment paths and Academy MP sample rock or metal impact sounds. The Outcast MP sound branch clears its selector without playing the commented sample. Both MP paths support blood trail logic, but only Outcast MP actively projects a blood or burn mark in the bounce helper. Academy clears the selector. [ClientGib](../../src/game/Player.cpp "idPlayer::ClientGib") requires an enabled gib definition and spawns native moveables. The SP limb path is separate. Verify low-speed settling, one-shot impact feedback and decal expiration independently of initial projection. Breakable effect choice depends on material and size, beyond collision removal.

All four powerup timer scans have inactive sound calls at the indexed revisions. Do not infer an audible wear-off cue. Separate review proposals cover custom voice token resolution, SP brush sound stages, MP tracking and buffered announcements, and MP screen shake with timed music changes. Academy MP also updates looping sounds. The native ability to start an effect cannot establish these choices. These findings are source observations only.

## Client transition discovery

In the two SP trees and Academy MP at OpenJK `260c59c2` and Outcast MP at `85f5846`, `CG_ProcessSnapshots` advances the snapshot window. Pending server commands run before entity transition. The client resets interpolation after discontinuities and checks events. Academy SP skips the entity-zero event check there. Player transition also checks a change of viewpoint, damage event, spawn count, ammo, events and view height. MP adds restart and local sound gates. Keep player-state feedback ordering as a separate proposal. A follow switch followed by damage and a respawn is the useful regression sequence.

Q4 already provided [local frame execution](../../src/game/Game_local.cpp "idGameLocal::RunFrame"), [snapshot reads](../../src/game/Game_network.cpp "idGameLocal::ClientReadSnapshot") and [reliable dispatch](../../src/game/Game_network.cpp "idGameLocal::ClientProcessReliableMessage") at `9453fe45b`. The async client calls the two network entry points. Resolverator traced entity event processing and reliable message dispatch. These native dispositions cover transport and state intake. [JKX player payloads](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReadFromSnapshot") and command semantics require separate comparison. SP has no remote transport. Configstring lookup and indexed command arguments support the client frame. [Printf](../../src/game/Game_local.cpp "idGameLocal::Printf") and [Error](../../src/game/Game_local.cpp "idGameLocal::Error") handle formatted diagnostics. Q4 can downgrade some declaration validation failures to warnings.

Both SP predictors unconditionally interpolate and return before the trigger replay call. MP reaches trigger prediction during replay. Academy's E-Web condition instead selects interpolation. Mounted snapshot interpolation and vehicle clip filtering still depend on Academy MP vehicle state. SP cvar scans only refresh VM mirrors. Outcast MP reacts to overlay and forced-model changes. Academy MP calls registered update functions on a changed modification count. These side effects need independent checks.

All four loading bars use a nine-tick span and end caps. [SpawnMapEntities](../../src/game/Game_local.cpp "idGameLocal::SpawnMapEntities") advances native load checkpoints. Academy SP also draws Force and weapon panels. Outcast SP can display mission statistics through the status screen. Keep that summary separate from credits and multiplayer scores. Further proposals cover MP weapon instance changes, localization keys, Outcast MP voice chat pacing and Academy SP PVS and distance tests for client scenery.

## Client camera and effect discovery

Both SP frame drivers request smoothing on the rising edge of Force Speed at intensity 0.75 for 5,000 ms. Camera updates also interpolate fade color, including after camera control returns. Compare a camera cut during an unfinished fade against ordinary gameplay before assigning equivalence. The scripted [camera vector handler](../../src/game/script/Script_Thread.cpp "idThread::Event_CameraVector") covers interpolation requests separately. Caption lookup accepts a direct reference or tries successive level prefixes. The two campaign client save hooks store Force and inventory selector indices in FPSL and IVSL. Academy also saves looping effect records and filenames for registration after load. Restoring a selected power and resuming its loop without a duplicate are independent checks.

The SP primitive helpers support the responsibility tracked by [effect playback](../../src/game/client/ClientEffect.cpp "rvClientEffect::Play"). Raven reads muzzle point and direction for client attachments, records start and end times, optionally resets shader phase, tests start time, advances rotation by elapsed frame time and submits light parameters. Its FX pool tries a cached slot, scans for free entries and can recycle slot zero. This pool is separate from the local-entity list. Test effect saturation and attachment motion separately. These are source dispositions only.

## Consolidated discovery scope

### Scope presentation-actor-health-bars

**Display health for eligible world entities** · `presentation.actor-health-bars`

Health fraction on a target differs from local dials and reticle alignment.

- **JK2SP** · excluded · Outcast SP lacks the per-frame CG_AddHealthBarEnt list.
- **JK2MP** · excluded · Outcast MP crosshairs lack the entity health bar pass.
- **JK3SP** · applies · CG_DrawHealthBars projects actors collected after CG_ClearHealthBarEnts. `cgame/cg_draw.cpp:CG_ClearHealthBarEnts`
- **JK3MP** · applies · CG_DrawCrosshair calls CG_DrawHealthBar for a target with maxhealth and for vehicles. `cgame/cg_draw.c:CG_DrawHealthBar`

Discovery evidence in [client scene discovery](jkx-presentation-source-inventory.md#client-scene-discovery).

### Scope presentation-ambient-sets

**Update map ambience at the listener** · `presentation.ambient-sets`

Ambient set selection uses CS_AMBIENT_SET independently of forced music states.

- **JK2SP** · applies · cg_view submits CS_AMBIENT_SET at the rendered origin. `cgame/cg_syscalls.cpp:cgi_S_UpdateAmbientSet`
- **JK2MP** · excluded · Outcast MP lacks map ambient-set submission in cg_view.
- **JK3SP** · applies · cgi_S_UpdateAmbientSet receives the current view origin. `cgame/cg_syscalls.cpp:cgi_S_UpdateAmbientSet`
- **JK3MP** · applies · cg_view passes the configured set to S_UpdateAmbientSet. `cgame/cg_syscalls.c:trap_S_UpdateAmbientSet`

Discovery evidence in [client and server service boundaries](jkx-systems-source-inventory.md#client-and-server-service-boundaries).

### Scope presentation-automap

**Gate the live team automap** · `presentation.automap`

CG_DrawAutoMap uses team mode and alive/follow state separately from flag displays.

- **JK2SP** · excluded · Outcast SP has no multiplayer team automap.
- **JK2MP** · excluded · Outcast MP has no wireframe automap pass.
- **JK3SP** · excluded · Academy SP has no multiplayer team automap.
- **JK3MP** · applies · CG_DrawAutoMap rejects dead, spectator, following and non-team views. `cgame/cg_view.c:CG_DrawAutoMap`

Discovery evidence in [client scene discovery](jkx-presentation-source-inventory.md#client-scene-discovery).

### Scope presentation-boba-dust

**Place Boba encounter dust near traced impacts** · `presentation.boba-dust`

Boba_DustFallNear also runs on rocket damage, independently of choosing a bounty tactic.

- **JK2SP** · excluded · Outcast lacks the BobaActive encounter.
- **JK2MP** · excluded · Outcast MP has no campaign Boba deception.
- **JK3SP** · applies · AI_BobaFett requests dust near the enemy and g_combat requests ten traces for rockets. `game/AI_BobaFett.cpp:Boba_DustFallNear`
- **JK3MP** · excluded · Academy MP has no campaign BobaActive deception state.

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

### Scope presentation-break-effects

**Choose break effects by material and size** · `presentation.break-effects`

Glass and metal can emit together before fragment simulation. Brush removal controls collision separately.

- **JK2SP** · applies · g_breakable calls CG_MiscModelExplosion for destruction bounds. `cgame/cg_effects.cpp:CG_MiscModelExplosion`
- **JK2MP** · excluded · Outcast MP has surface explosions without the material-pair dispatcher.
- **JK3SP** · applies · g_breakable sends absolute bounds and material to CG_MiscModelExplosion. `cgame/cg_effects.cpp:CG_MiscModelExplosion`
- **JK3MP** · applies · cg_event decodes bounds, size and chunk type before CG_MiscModelExplosion. `cgame/cg_effects.c:CG_MiscModelExplosion`

Discovery evidence in [client effects discovery](jkx-presentation-source-inventory.md#client-effects-discovery).

### Scope presentation-brush-sound-stage

**Select authored brush audio by mover phase** · `presentation.brush-sound-stage`

Movement stages index a named sound set separately from listener ambience.

- **JK2SP** · applies · CAS_GetBModelSound forwards set and stage to cgi_AS_GetBModelSound. `cgame/cg_ents.cpp:CAS_GetBModelSound`
- **JK2MP** · excluded · Outcast MP has no AS_GetBModelSound service.
- **JK3SP** · applies · CAS_GetBModelSound resolves the requested brush stage. `cgame/cg_ents.cpp:CAS_GetBModelSound`
- **JK3MP** · applies · cg_event passes eventParm and cg_ents requests the middle stage. `cgame/cg_syscalls.c:trap_AS_GetBModelSound`

Discovery evidence in [client effects discovery](jkx-presentation-source-inventory.md#client-effects-discovery).

### Scope presentation-buffered-announcements

**Schedule queued announcer sounds** · `presentation.buffered-announcements`

CG_PlayBufferedSounds drains the sound buffer separately from voice chat and on-screen warmup.

- **JK2SP** · excluded · Outcast SP has no multiplayer announcer queue.
- **JK2MP** · applies · cg_view drains a due nonzero sound through trap_S_StartLocalSound. `cgame/cg_view.c:CG_PlayBufferedSounds`
- **JK3SP** · excluded · Academy SP has no multiplayer announcer queue.
- **JK3MP** · applies · cg_view plays queued local sounds on the soundTime deadline. `cgame/cg_view.c:CG_PlayBufferedSounds`

Discovery evidence in [client effects discovery](jkx-presentation-source-inventory.md#client-effects-discovery).

### Scope presentation-camera-fade

**Continue a scripted fade after camera release** · `presentation.camera-fade` → `mission.fade`

Follow the same mission.fade command through interpolation and completion. Q4 idPlayerView::ScreenFade runs during RenderPlayerView.

- **JK2SP** · applies · cg_view invokes CGCam_UpdateFade even outside the camera path. `cgame/cg_camera.cpp:CGCam_UpdateFade`
- **JK2MP** · excluded · Outcast MP has no campaign CGCam fade.
- **JK3SP** · applies · CGCam_UpdateFade advances scripted RGBA after camera release. `cgame/cg_camera.cpp:CGCam_UpdateFade`
- **JK3MP** · excluded · Academy MP has no campaign CGCam fade.

Discovery evidence in [client camera and effect discovery](jkx-presentation-source-inventory.md#client-camera-and-effect-discovery).

### Scope presentation-campaign-summary

**Show mission statistics during campaign loading** · `presentation.campaign-summary`

CG_MissionCompletion draws secret totals behind a mission status gate independently of generic load progress.

- **JK2SP** · applies · cg_info checks cg_missionstatusscreen before CG_MissionCompletion. `cgame/cg_scoreboard.cpp:CG_MissionCompletion`
- **JK2MP** · excluded · Outcast MP has no campaign mission status load screen.
- **JK3SP** · excluded · Academy disables CG_MissionCompletion under #if 0 and exports statistics separately.
- **JK3MP** · excluded · Academy MP has no campaign mission completion panel.

Discovery evidence in [client transition discovery](jkx-presentation-source-inventory.md#client-transition-discovery).

### Scope presentation-custom-sound

**Resolve character-specific sound names** · `presentation.custom-sound`

CG_CustomSound chooses a model sound or ordinary registration before any scripted speech timing.

- **JK2SP** · applies · CG_CustomSound resolves Outcast actor tokens. `cgame/cg_players.cpp:CG_CustomSound`
- **JK2MP** · applies · CG_CustomSound uses the selected MP client sound set. `cgame/cg_players.c:CG_CustomSound`
- **JK3SP** · applies · CG_CustomSound resolves Academy character sounds. `cgame/cg_players.cpp:CG_CustomSound`
- **JK3MP** · applies · CG_CustomSound handles player and NPC sound references. `cgame/cg_players.c:CG_CustomSound`

Discovery evidence in [client effects discovery](jkx-presentation-source-inventory.md#client-effects-discovery).

### Scope presentation-cvar-reactions

**Refresh client presentation after setting changes** · `presentation.cvar-reactions`

Observe the side effects of modified settings beyond updating the cvar table.

- **JK2SP** · excluded · SP CG_UpdateCvars only refreshes registered values.
- **JK2MP** · applies · CG_UpdateCvars handles teamoverlay and forced model changes. `cgame/cg_main.c:CG_UpdateCvars`
- **JK3SP** · excluded · Academy SP CG_UpdateCvars performs the update loop without callbacks.
- **JK3MP** · applies · CG_UpdateCvars invokes registered callbacks after modification count changes. `cgame/cg_cvar.c:CG_UpdateCvars`

Discovery evidence in [client transition discovery](jkx-presentation-source-inventory.md#client-transition-discovery).

### Scope presentation-deferred-models

**Replace deferred multiplayer client models** · `presentation.deferred-models`

CG_ActualLoadDeferredPlayers can retain a placeholder after client admission. This differs from choosing a skin.

- **JK2SP** · excluded · Outcast SP has no multiplayer deferred client roster.
- **JK2MP** · applies · CG_ActualLoadDeferredPlayers checks remaining memory before replacing placeholders. `cgame/cg_players.c:CG_ActualLoadDeferredPlayers`
- **JK3SP** · excluded · Academy SP has no multiplayer deferred client roster.
- **JK3MP** · applies · CG_ActualLoadDeferredPlayers loads each valid deferred client. `cgame/cg_players.c:CG_ActualLoadDeferredPlayers`

Discovery evidence in [client scene discovery](jkx-presentation-source-inventory.md#client-scene-discovery).

### Scope presentation-flag-messages

**Announce flag events with team and actor names** · `presentation.flag-messages`

CG_GetCTFMessageEvent dispatches transient team notices separately from the possession icon.

- **JK2SP** · excluded · Outcast SP has no multiplayer flag team events.
- **JK2MP** · applies · PrintCTFMessage supplies CTF events for CG_PrintCTFMessage. `game/g_team.c:PrintCTFMessage`
- **JK3SP** · excluded · Academy SP has no multiplayer flag team events.
- **JK3MP** · applies · CG_GetCTFMessageEvent resolves team and client before printing. `game/g_team.c:PrintCTFMessage`

Discovery evidence in [team and flag discovery](jkx-modes-source-inventory.md#team-and-flag-discovery).

### Scope presentation-gun-camera

**Position the locked gun camera** · `presentation.gun-camera`

Offsetting the third-person origin depends on view ownership. jkxEmplaced::AddDriver binds the driver but does not establish this camera policy.

- **JK2SP** · applies · CG_RunEmplacedWeapon backs the view off and conditionally lifts it. `cgame/cg_view.cpp:CG_RunEmplacedWeapon`
- **JK2MP** · excluded · The Outcast MP view has no locked gun pos2/pos3/pos4 positioning.
- **JK3SP** · applies · CG_RunEmplacedWeapon additionally rejects guns with bounceCount. `cgame/cg_view.cpp:CG_RunEmplacedWeapon`
- **JK3MP** · excluded · CG_EmplacedView constrains yaw rather than applying the SP gun origin offset.

Discovery evidence in [client scene discovery](jkx-presentation-source-inventory.md#client-scene-discovery).

### Scope presentation-landing-fx

**Emit surface effects on dry hard landings** · `presentation.landing-fx`

PM_CrashLandEffect checks vertical speed independently of damage and fall animation.

- **JK2SP** · excluded · Outcast SP PM_CrashLand emits fall events without this material pass.
- **JK2MP** · excluded · Outcast MP lacks a separate dry surface effect decision.
- **JK3SP** · applies · PM_CrashLandEffect requires dry contact and absolute prior vertical speed of at least 300. `game/bg_pmove.cpp:PM_CrashLandEffect`
- **JK3MP** · applies · PM_CrashLandEffect chooses material after water and velocity checks. `game/bg_pmove.c:PM_CrashLandEffect`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope presentation-localized-token

**Resolve section-qualified multiplayer strings** · `presentation.localized-token`

The alternating string buffers handle two-part MP keys. Campaign caption retries use a different key search.

- **JK2SP** · excluded · cg_text tries campaign level prefixes and explicit caption references.
- **JK2MP** · applies · CG_GetStripEdString joins section and reference for StripEd. `cgame/cg_main.c:CG_GetStripEdString`
- **JK3SP** · excluded · cg_text uses level-prefixed caption retries.
- **JK3MP** · applies · CG_GetStringEdString joins section and reference for StringEd. `cgame/cg_main.c:CG_GetStringEdString`

Discovery evidence in [client transition discovery](jkx-presentation-source-inventory.md#client-transition-discovery).

### Scope presentation-looped-fx-restore

**Restore active looping effects by name** · `presentation.looped-fx-restore`

FX_Read and FX_Write retain effect registration identity beyond ordinary client effect startup or saved script tasks.

- **JK2SP** · excluded · Outcast SP has no looping FX_Read/FX_Write save chunks.
- **JK2MP** · excluded · Outcast MP has no campaign effect save stream.
- **JK3SP** · applies · FX_Write saves looping names for FX_Read restoration. `cgame/FxScheduler.cpp:FX_Read`, `cgame/FxScheduler.cpp:FX_Write`
- **JK3MP** · excluded · Academy MP has no campaign loop effect save stream.

Discovery evidence in [client camera and effect discovery](jkx-presentation-source-inventory.md#client-camera-and-effect-discovery).

### Scope presentation-model-axis

**Scale each rendered model axis independently** · `presentation.model-axis`

ScaleModelAxis marks scaled axes non-normalized without changing collision or visibility.

- **JK2SP** · applies · cg_ents applies nonzero nonunit modelScale components. `cgame/cg_ents.cpp:ScaleModelAxis`
- **JK2MP** · applies · ScaleModelAxis scales MP render axes without scaling the hull. `cgame/cg_ents.c:ScaleModelAxis`
- **JK3SP** · applies · cg_ents skips zero and unit axis factors. `cgame/cg_ents.cpp:ScaleModelAxis`
- **JK3MP** · applies · ScaleModelAxis flags scaled refEntity axes for rendering. `cgame/cg_ents.c:ScaleModelAxis`

Discovery evidence in [client scene discovery](jkx-presentation-source-inventory.md#client-scene-discovery).

### Scope presentation-mover-view

**Offset rendered origins for platform travel** · `presentation.mover-view`

CG_AdjustPositionForMover applies mover trajectory displacement separately from remote interpolation and physical pushing.

- **JK2SP** · applies · SP samples the mover from snapshot server time to render time. `cgame/cg_ents.cpp:CG_AdjustPositionForMover`
- **JK2MP** · applies · MP evaluates a validated ET_MOVER over the requested time pair. `cgame/cg_ents.c:CG_AdjustPositionForMover`
- **JK3SP** · applies · SP computes trajectory deltas from the snapshot for a mover. `cgame/cg_ents.cpp:CG_AdjustPositionForMover`
- **JK3MP** · applies · MP skips spectator adjustment before sampling mover travel. `cgame/cg_ents.c:CG_AdjustPositionForMover`

Discovery evidence in [client scene discovery](jkx-presentation-source-inventory.md#client-scene-discovery).

### Scope presentation-moving-loops

**Start and clear class-specific movement sounds** · `presentation.moving-loops`

Movement intent and flight velocity select persistent actor sounds independently of footsteps or scripted effect loops.

- **JK2SP** · applies · G_CheckMovingLoopingSounds checks NPC moveDir and live flight. `game/g_active.cpp:G_CheckMovingLoopingSounds`
- **JK2MP** · excluded · Outcast MP lacks the moving NPC class loop selector.
- **JK3SP** · applies · g_active dispatches class loops from movement commands and flight. `game/g_active.cpp:G_CheckMovingLoopingSounds`
- **JK3MP** · applies · G_CheckMovingLoopingSounds tests commands and flying NPC velocity. `game/g_active.c:G_CheckMovingLoopingSounds`

Discovery evidence in [native active motion discovery](jkx-player-source-inventory.md#native-active-motion-discovery).

### Scope presentation-npc-death-effects

**Place mechanical destruction effects by NPC class** · `presentation.npc-death-effects`

DeathFX selects effects and offsets after a death decision, independently of generic debris motion.

- **JK2SP** · applies · DeathFX offsets mouse droid destruction below its origin. `game/g_combat.cpp:DeathFX`
- **JK2MP** · excluded · Outcast MP has no DeathFX mechanical class dispatch.
- **JK3SP** · applies · DeathFX selects destruction effects by NPC_class. `game/g_combat.cpp:DeathFX`
- **JK3MP** · applies · DeathFX uses replicated actor origin and NPC class for destruction. `game/g_combat.c:DeathFX`

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

### Scope presentation-proportional-text

**Align and style proportional text** · `presentation.proportional-text`

Font width and alignment are separate from rectangular material drawing.

- **JK2SP** · applies · CG_DrawProportionalString draws the medium font at unit scale. `cgame/cg_drawtools.cpp:CG_DrawProportionalString`
- **JK2MP** · applies · UI_DrawProportionalString chooses a font and adjusts alignment. `cgame/cg_drawtools.c:UI_DrawProportionalString`
- **JK3SP** · applies · CG_DrawProportionalString submits the medium font directly. `cgame/cg_drawtools.cpp:CG_DrawProportionalString`
- **JK3MP** · applies · CG_DrawProportionalString uses UI_SMALLFONT and center/right alignment. `cgame/cg_drawtools.c:CG_DrawProportionalString`

Discovery evidence in [client scene discovery](jkx-presentation-source-inventory.md#client-scene-discovery).

### Scope presentation-range-fog

**Adjust and release fog range while zooming** · `presentation.range-fog`

cg_view sets horizontal FOV times 64 on zoom and clears the override on exit. This is separate from sky rendering.

- **JK2SP** · excluded · Outcast SP zoom has no range-fog override.
- **JK2MP** · excluded · Outcast MP does not set a zoom-dependent fog range.
- **JK3SP** · applies · cg_rangedFogging tracks when cgi_R_SetRangeFog requires reset. `cgame/cg_syscalls.cpp:cgi_R_SetRangeFog`
- **JK3MP** · excluded · trap_R_SetRangeFog exists but the MP zoom view does not call it.

Discovery evidence in [client and server service boundaries](jkx-systems-source-inventory.md#client-and-server-service-boundaries).

### Scope presentation-remote-weapon-binding

**Refresh multiplayer character weapon attachments** · `presentation.remote-weapon-binding`

CG_CheckPlayerG2Weapons refreshes the predicted character as well as handling weapon state. Remote pose smoothing and pickup models do not own this.

- **JK2SP** · excluded · Outcast SP has no multiplayer predicted weapon instance.
- **JK2MP** · applies · cg_snapshot and cg_ents refresh weapon instances around death and saber flight. `cgame/cg_weapons.c:CG_CheckPlayerG2Weapons`
- **JK3SP** · excluded · Academy SP has no multiplayer snapshot binding.
- **JK3MP** · applies · cg_ents submits predicted equipment and CG_CheckPlayerG2Weapons rejects follow and NPC paths. `cgame/cg_weapons.c:CG_CheckPlayerG2Weapons`

Discovery evidence in [client transition discovery](jkx-presentation-source-inventory.md#client-transition-discovery).

### Scope presentation-screen-effects

**Update view shake and music modulation before rendering** · `presentation.screen-effects`

CG_CalcScreenEffects orders MP shake then music. Scripted camera shake and music policy are separate sources.

- **JK2SP** · excluded · SP uses campaign camera shake outside the MP screen update.
- **JK2MP** · applies · CG_SE_UpdateShake precedes CG_SE_UpdateMusic on refdefViewAngles. `cgame/cg_view.c:CG_CalcScreenEffects`
- **JK3SP** · excluded · SP camera effects use CGCam rather than the MP music modulation pair.
- **JK3MP** · applies · CG_CalcScreenEffects passes refdef.viewangles to shake before music. `cgame/cg_view.c:CG_CalcScreenEffects`

Discovery evidence in [client effects discovery](jkx-presentation-source-inventory.md#client-effects-discovery).

### Scope presentation-selector-restore

**Restore the selected power and inventory slot** · `presentation.selector-restore`

FPSL and IVSL retain selector identity independently of item ownership, objective state and pending tasks.

- **JK2SP** · applies · CG_ReadTheEvilCGHackStuff marks saved selections for use on load. `cgame/cg_main.cpp:CG_ReadTheEvilCGHackStuff`, `cgame/cg_main.cpp:CG_WriteTheEvilCGHackStuff`
- **JK2MP** · excluded · Outcast MP has no campaign selector save chunks.
- **JK3SP** · applies · CG_WriteTheEvilCGHackStuff and its reader preserve both selections. `cgame/cg_main.cpp:CG_ReadTheEvilCGHackStuff`, `cgame/cg_main.cpp:CG_WriteTheEvilCGHackStuff`
- **JK3MP** · excluded · Academy MP has no campaign selector save chunks.

Discovery evidence in [client camera and effect discovery](jkx-presentation-source-inventory.md#client-camera-and-effect-discovery).

### Scope presentation-sky-portal

**Build a separate view from the sky portal configuration** · `presentation.sky-portal`

CG_DrawSkyBoxPortal parses authored view parameters before restoring the main refdef. Ordinary sky material rendering does not resolve them.

- **JK2SP** · excluded · Outcast SP has no CS_SKYBOXORG view pass.
- **JK2MP** · excluded · Outcast MP cg_view lacks the configured sky view.
- **JK3SP** · applies · CG_DrawSkyBoxPortal checks CS_SKYBOXORG before parsing the alternate origin. `cgame/cg_view.cpp:CG_DrawSkyBoxPortal`
- **JK3MP** · applies · cg_view passes the portal string to CG_DrawSkyBoxPortal. `cgame/cg_view.c:CG_DrawSkyBoxPortal`

Discovery evidence in [client scene discovery](jkx-presentation-source-inventory.md#client-scene-discovery).

### Scope presentation-slow-death

**Select encounter slow motion and duration** · `presentation.slow-death`

G_JediInRoom and G_StartMatrixEffect gate presentation independently of lethal damage. Academy also invokes the effect from nonlethal actions.

- **JK2SP** · applies · g_combat chooses the falling or regular Matrix effect. `game/g_combat.cpp:G_JediInRoom`, `game/g_combat.cpp:G_StartMatrixEffect`
- **JK2MP** · excluded · Outcast MP has no campaign Jedi encounter slowdown.
- **JK3SP** · applies · G_StartMatrixEffect accepts spin flags and time scale from combat and saber actions. `game/g_combat.cpp:G_JediInRoom`, `game/g_combat.cpp:G_StartMatrixEffect`
- **JK3MP** · excluded · Academy MP has no campaign G_StartMatrixEffect sequence.

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

### Scope presentation-sound-tracking

**Track and mute networked sounds on moving actors** · `presentation.sound-tracking`

G_Sound and G_MuteSound manage tracker lifetimes. CG_UpdateSoundTrackers follows entity motion independently of choosing effect channels.

- **JK2SP** · excluded · SP G_Sound does not feed the MP EF_SOUNDTRACKER loop.
- **JK2MP** · applies · CG_UpdateSoundTrackers substitutes the local view origin for its tracked client. `cgame/cg_view.c:CG_UpdateSoundTrackers`, `game/g_utils.c:G_Sound`, `game/g_utils.c:G_MuteSound`
- **JK3SP** · excluded · Academy SP has no networked sound tracker scan.
- **JK3MP** · applies · CG_UpdateSoundTrackers validates the entity number and updates loop positions. `cgame/cg_view.c:CG_UpdateSoundTrackers`, `game/g_utils.c:G_Sound`, `game/g_utils.c:G_MuteSound`

Discovery evidence in [client effects discovery](jkx-presentation-source-inventory.md#client-effects-discovery), [world utility discovery](jkx-world-source-inventory.md#world-utility-discovery).

### Scope presentation-speed-smoothing

**Start camera smoothing on Force Speed activation** · `presentation.speed-smoothing`

A rising edge requests five seconds at intensity 0.75. This is separate from speed scaling or camera follow.

- **JK2SP** · applies · cg_view checks wasForceSpeed before CGCam_Smooth. `cgame/cg_camera.cpp:CGCam_Smooth`
- **JK2MP** · excluded · Outcast MP has no campaign CGCam smoothing timer.
- **JK3SP** · applies · cg_view issues CGCam_Smooth once on entry into Speed. `cgame/cg_camera.cpp:CGCam_Smooth`
- **JK3MP** · excluded · Academy MP has no campaign CGCam smoothing timer.

Discovery evidence in [client camera and effect discovery](jkx-presentation-source-inventory.md#client-camera-and-effect-discovery).

### Scope presentation-state-transition

**Reset view interpolation and order player feedback** · `presentation.state-transition`

CG_TransitionPlayerState rebases the old viewpoint before damage, respawn, event and height consumers. Separate ordering from the individual indicators.

- **JK2SP** · applies · SP checks teleport-bit changes before the client switch. `cgame/cg_playerstate.cpp:CG_TransitionPlayerState`
- **JK2MP** · applies · MP rebases on client changes and handles mapRestart before local sounds. `cgame/cg_playerstate.c:CG_TransitionPlayerState`
- **JK3SP** · applies · SP compares the teleport bit and clears stale viewpoint differences. `cgame/cg_playerstate.cpp:CG_TransitionPlayerState`
- **JK3MP** · applies · MP checks spawn count and map restart before gated local sounds. `cgame/cg_playerstate.c:CG_TransitionPlayerState`

Discovery evidence in [client transition discovery](jkx-presentation-source-inventory.md#client-transition-discovery).

### Scope presentation-static-visibility

**Cull client static models before submission** · `presentation.static-visibility`

PVS checks and model extent determine whether to submit geometry independently of ScaleModelAxis.

- **JK2SP** · excluded · Outcast SP has no Academy MiscEnts client list.
- **JK2MP** · excluded · Outcast MP lacks the miscStaticModels view pass.
- **JK3SP** · applies · CG_DrawMiscEnts uses PVS and a radius-adjusted distance limit. `cgame/cg_main.cpp:CG_DrawMiscEnts`
- **JK3MP** · applies · CG_DrawMiscStaticModels uses optional radius culling and R_InPVS. `cgame/cg_draw.c:CG_DrawMiscStaticModels`

Discovery evidence in [client transition discovery](jkx-presentation-source-inventory.md#client-transition-discovery).

### Scope presentation-view-selection

**Choose the active viewpoint and FOV** · `presentation.view-selection`

CG_CalcViewValues selects a source before camera offsets. Q4 idPlayer::CalculateRenderView calls OffsetThirdPersonView independently of angle input.

- **JK2SP** · applies · SP considers a viewed NPC and camera ownership. `cgame/cg_view.cpp:CG_CalcViewValues`
- **JK2MP** · applies · MP uses predicted state and returns early for intermission. `cgame/cg_view.c:CG_CalcViewValues`
- **JK3SP** · applies · SP selects the viewed client or predicted player state. `cgame/cg_view.cpp:CG_CalcViewValues`
- **JK3MP** · applies · MP uses predicted state and gives intermission an early FOV path. `cgame/cg_view.c:CG_CalcViewValues`

Discovery evidence in [client scene discovery](jkx-presentation-source-inventory.md#client-scene-discovery).

### Scope presentation-voice-chat-buffer

**Throttle queued voice chat playback** · `presentation.voice-chat-buffer`

The voice chat queue advances on a one-second deadline independently of the announcer sound buffer.

- **JK2SP** · excluded · Outcast SP has no multiplayer voice chat buffer.
- **JK2MP** · applies · cg_view calls CG_PlayBufferedVoiceChats after announcements. `cgame/cg_servercmds.c:CG_PlayBufferedVoiceChats`
- **JK3SP** · excluded · Academy SP has no multiplayer voice chat buffer.
- **JK3MP** · excluded · Academy MP voice sound lookup lacks the Outcast one-second buffer drain.

Discovery evidence in [client transition discovery](jkx-presentation-source-inventory.md#client-transition-discovery).

## JKX reverse discovery of mission statistics

The Academy tier interface calls [Statistics](../../src/game/jkx/jk3sp/script/Campaign.cpp "Statistics") from selectionView_t::Summary. It reads mission counters and Force uses, suppressing the secret tally when the level contains none. Track this under presentation.tier-statistics independently of Outcast CG_MissionCompletion. The [reverse register](../../tools/jkx/sourcemap.json) separates rendering these totals from maintaining systems.force-use-stats. Neither observation verifies the complete summary sequence.

## JKX reverse scope

### Reverse presentation-actor-wind

**Bend vegetation around passing actors** · `presentation.actor-wind` → `extension`

Each retail build does not provide JKX actor-driven foliage gust submission. This is a visual addition independent of player motion.

- **JK2SP** · excluded · Outcast SP does not provide JKX actor-driven foliage gust submission. This is a visual addition independent of player motion.
- **JK2MP** · excluded · Outcast MP does not provide JKX actor-driven foliage gust submission. This is a visual addition independent of player motion.
- **JK3SP** · excluded · Academy SP does not provide JKX actor-driven foliage gust submission. This is a visual addition independent of player motion.
- **JK3MP** · excluded · Academy MP does not provide JKX actor-driven foliage gust submission. This is a visual addition independent of player motion.

JKX caller evidence in `reverseDiscovery` under `presentation.actor-wind` covers `jk2sp`, `jk3sp`.

### Reverse presentation-blast-wind

**Bend vegetation at blast sites** · `presentation.blast-wind` → `extension`

Each retail build does not supply the JKX vegetation blast impulse. Damage radius remains separate.

- **JK2SP** · excluded · Outcast SP does not supply the JKX vegetation blast impulse. Damage radius remains separate.
- **JK2MP** · excluded · Outcast MP does not supply the JKX vegetation blast impulse. Damage radius remains separate.
- **JK3SP** · excluded · Academy SP does not supply the JKX vegetation blast impulse. Damage radius remains separate.
- **JK3MP** · excluded · Academy MP does not supply the JKX vegetation blast impulse. Damage radius remains separate.

JKX caller evidence in `reverseDiscovery` under `presentation.blast-wind` covers `jk2sp`, `jk3sp`.

### Reverse presentation-boss-frame

**Render the designated boss in the walker frame** · `presentation.boss-frame` → `extension`

Each retail build has no JKX top-center inverted boss frame. Actor bars, duel vitals and vehicle health select different subjects.

- **JK2SP** · excluded · Outcast SP has no JKX top-center inverted boss frame. Actor bars, duel vitals and vehicle health select different subjects.
- **JK2MP** · excluded · Outcast MP has no JKX top-center inverted boss frame. Actor bars, duel vitals and vehicle health select different subjects.
- **JK3SP** · excluded · Academy SP has no JKX top-center inverted boss frame. Actor bars, duel vitals and vehicle health select different subjects.
- **JK3MP** · excluded · Academy MP has no JKX top-center inverted boss frame. Actor bars, duel vitals and vehicle health select different subjects.

JKX caller evidence in `reverseDiscovery` under `presentation.boss-frame` covers `jk2sp`, `jk3sp`.

### Reverse presentation-charge-light

**Illuminate the charging muzzle** · `presentation.charge-light` → `presentation.muzzle-charge`

JKX adds a traced, timed charge light to the existing charge cue. The linked retail sprite consumers do not establish retail wall-bleed prevention or identical light ramps.

- **JK2SP** · applies · Outcast presents charged weapons in view and actor paths. `cgame/cg_weapons.cpp:CG_AddViewWeapon`, `cgame/cg_players.cpp:CG_Player`
- **JK2MP** · applies · Outcast MP resolves the charging weapon sprite. `cgame/cg_weapons.c:CG_AddPlayerWeapon`
- **JK3SP** · applies · Academy renders a Bryar front flash along with charge variants. `cgame/cg_weapons.cpp:CG_AddViewWeapon`, `cgame/cg_players.cpp:CG_Player`
- **JK3MP** · applies · Academy MP uses cached charge materials. `cgame/cg_weapons.c:CG_AddPlayerWeapon`

JKX caller evidence in `reverseDiscovery` under `presentation.charge-light` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

### Reverse presentation-muzzle-charge

**Display charging at the weapon muzzle** · `presentation.muzzle-charge`

The charge cue exists before release, distinct from projectile layers in presentation.bolt-flight and weapon.muzzle shot origin.

- **JK2SP** · applies · Outcast presents charged weapons in view and actor paths. `cgame/cg_weapons.cpp:CG_AddViewWeapon`, `cgame/cg_players.cpp:CG_Player`
- **JK2MP** · applies · Outcast MP resolves the charging weapon sprite. `cgame/cg_weapons.c:CG_AddPlayerWeapon`
- **JK3SP** · applies · Academy renders a Bryar front flash along with charge variants. `cgame/cg_weapons.cpp:CG_AddViewWeapon`, `cgame/cg_players.cpp:CG_Player`
- **JK3MP** · applies · Academy MP uses cached charge materials. `cgame/cg_weapons.c:CG_AddPlayerWeapon`

JKX caller evidence in `reverseDiscovery` under `presentation.muzzle-charge` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

### Reverse presentation-classic-dispatch

**Route the graphical player HUD** · `presentation.classic-dispatch` → `presentation.dials`

The Classic or Stock switch is JKX policy around existing graphical meters, not another retail gauge. MP excludes campaign datapads and bosses.

- **JK2SP** · applies · Outcast SP supplies local campaign meters. `cgame/cg_draw.cpp:CG_DrawHUD`
- **JK2MP** · applies · Outcast MP supplies match gauges. `cgame/cg_draw.c:CG_DrawHUD`
- **JK3SP** · applies · Academy SP supplies its own meter layout. `cgame/cg_draw.cpp:CG_DrawHUD`
- **JK3MP** · applies · Academy MP selects multiplayer meters. `cgame/cg_draw.c:CG_DrawHUD`

JKX caller evidence in `reverseDiscovery` under `presentation.classic-dispatch` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

### Reverse presentation-emplaced-health

**Draw mounted gun health** · `presentation.emplaced-health`

Using gun versus rider health is independent of vehicle throttle, weapon aim and the gun camera.

- **JK2SP** · applies · EF_LOCKED_TO_WEAPON selects the Outcast emplaced display. `cgame/cg_draw.cpp:CG_DrawCustomHealthHud`
- **JK2MP** · excluded · No dedicated mounted health bar in Outcast MP CG_Draw2D.
- **JK3SP** · applies · Academy reads emplaced health separately from walker meters. `cgame/cg_draw.cpp:CG_DrawEmplacedGunHealth`, `cgame/cg_draw.cpp:CG_DrawEmplacedGunHud`
- **JK3MP** · applies · Academy MP uses predicted emplacedIndex for the E-Web display. `cgame/cg_draw.c:CG_Draw2D`, `cgame/cg_draw.c:CG_DrawEWebHealth`

JKX caller evidence in `reverseDiscovery` under `presentation.emplaced-health` covers `jk2sp`, `jk3sp`.

### Reverse presentation-inventory-command

**Cycle usable campaign inventory** · `presentation.inventory-command`

Inventory command acceptance is separate from slot restoration and multiplayer holdables. JKX gates this handler to Academy Classic.

- **JK2SP** · applies · The first press can show the current Outcast slot before advancing. `cgame/cg_main.cpp:CG_NextInventory_f`, `cgame/cg_main.cpp:CG_PrevInventory_f`, `cgame/cg_main.cpp:CG_InventorySelectable`
- **JK2MP** · excluded · CG_NextInventory_f edits a match holdable already under presentation.mp-holdables.
- **JK3SP** · applies · Academy tests carried inventory while cycling campaign items. `cgame/cg_main.cpp:CG_NextInventory_f`, `cgame/cg_main.cpp:CG_PrevInventory_f`, `cgame/cg_main.cpp:CG_InventorySelectable`
- **JK3MP** · excluded · CG_NextInventory_f cycles predicted match holdables under presentation.mp-holdables.

JKX caller evidence in `reverseDiscovery` under `presentation.inventory-command` covers `jk3sp`.

### Reverse presentation-objective-notice

**Flash the objective update indicator** · `presentation.objective-notice`

The message deadline and datapad acknowledgement can change without altering objective state.

- **JK2SP** · applies · Outcast starts missionInfoFlashTime and datapad viewing clears it. `cgame/cg_draw.cpp:CG_Draw2D`, `cgame/cg_draw.cpp:CG_DrawMessageLit`, `cgame/cg_draw.cpp:CG_DrawDataPadHUD`
- **JK2MP** · excluded · Outcast MP lacks a campaign datapad notification timer.
- **JK3SP** · applies · Academy separately starts, draws and clears the mission flash. `cgame/cg_draw.cpp:CG_Draw2D`, `cgame/cg_draw.cpp:CG_DrawMessageLit`, `cgame/cg_draw.cpp:CG_DrawDataPadHUD`
- **JK3MP** · excluded · Siege objective updates do not use the campaign datapad timer.

JKX caller evidence in `reverseDiscovery` under `presentation.objective-notice` covers `jk2sp`, `jk3sp`.

### Reverse presentation-selection-portrait

**Animate the responding speaker portrait** · `presentation.selection-portrait` → `mission.selection`

The response outcome already calls for the speaker model. JKX uses its own portrait world and checks talk and cranium bindings.

- **JK2SP** · excluded · Outcast advances directly between campaign levels without a selectable tier debrief.
- **JK2MP** · excluded · Outcast MP arena selection has no campaign tier state.
- **JK3SP** · applies · The Academy menu item animates the speaking head. `ui/ui_shared.cpp:UI_TalkingHead`
- **JK3MP** · excluded · Academy MP loadouts do not consume SP tier completion data.

JKX caller evidence in `reverseDiscovery` under `presentation.selection-portrait` covers `jk3sp`.

### Reverse presentation-tier-statistics

**Report mission statistics at tier completion** · `presentation.tier-statistics` → `mission.selection`

The statistics outcome already covers kills, secrets, contacts and Force uses. The Outcast loading summary has a separate owner.

- **JK2SP** · excluded · Outcast advances directly between campaign levels without a selectable tier debrief.
- **JK2MP** · excluded · Outcast MP arena selection has no campaign tier state.
- **JK3SP** · applies · Academy publishes mission counters for the tier menu. `game/g_target.cpp:set_mission_stats_cvars`
- **JK3MP** · excluded · Academy MP loadouts do not consume SP tier completion data.

JKX caller evidence in `reverseDiscovery` under `presentation.tier-statistics` covers `jk3sp`.

### Reverse presentation-selector-timing

**Animate selection changes and expiration** · `presentation.selector-timing`

Icon timing differs from input, restored indices and actual weapon changes. Do not infer the Outcast prong animation is active in Academy SP.

- **JK2SP** · applies · Outcast animates selector prongs over 130 ms. `cgame/cg_weapons.cpp:CG_DrawIconBackground`, `cgame/cg_weapons.cpp:CG_DrawWeaponSelect`, `cgame/cg_main.cpp:CG_DrawForceSelect`
- **JK2MP** · applies · Outcast MP compares holdable, weapon and Force selection times. `cgame/cg_weapons.c:CG_DrawIconBackground`, `cgame/cg_weapons.c:CG_DrawWeaponSelect`, `cgame/cg_draw.c:CG_DrawForceSelect`
- **JK3SP** · applies · Academy draws timed selectors but the CG_Draw2D background call is commented out. `cgame/cg_weapons.cpp:CG_DrawWeaponSelect`, `cgame/cg_main.cpp:CG_DrawForceSelect`
- **JK3MP** · applies · Academy MP selects an active strip from its deadlines. `cgame/cg_weapons.c:CG_DrawIconBackground`, `cgame/cg_weapons.c:CG_DrawWeaponSelect`, `cgame/cg_draw.c:CG_DrawForceSelect`

JKX caller evidence in `reverseDiscovery` under `presentation.selector-timing` covers `jk2mp`, `jk2sp`.

### Reverse presentation-shield-impact

**Show shield impacts after absorption** · `presentation.shield-impact`

Separate the visual hit from combat.shields damage distribution. JKX places a short-lived shell at a joint. MP uses a damage-dependent deadline.

- **JK2SP** · applies · Outcast uses PW_BATTLESUIT and personalShieldShader after shield damage. `game/g_combat.cpp:G_Damage`, `cgame/cg_players.cpp:CG_AddRefEntityWithPowerups`
- **JK2MP** · applies · Outcast MP updates client shield direction and duration by amount. `cgame/cg_players.c:CG_PlayerShieldHit`, `cgame/cg_players.c:CG_Player`
- **JK3SP** · applies · Academy uses the armor effect deadline with a personal shield shader. `game/g_combat.cpp:G_Damage`, `cgame/cg_players.cpp:CG_AddRefEntityWithPowerups`
- **JK3MP** · applies · Academy MP accepts entity indices through MAX_GENTITIES and extends damageTime. `cgame/cg_players.c:CG_PlayerShieldHit`, `cgame/cg_players.c:CG_Player`

JKX caller evidence in `reverseDiscovery` under `presentation.shield-impact` covers `jk2sp`, `jk3sp`.

### Reverse presentation-vehicle-gauges

**Show vehicle condition and available resources** · `presentation.vehicle-gauges`

Vehicle health and throttle depend on the occupied mount independently of ordinary player dials. No MP vehicle support follows from the SP renderer.

- **JK2SP** · applies · EF_IN_ATST selects the Outcast walker meter. `cgame/cg_draw.cpp:CG_DrawCustomHealthHud`
- **JK2MP** · excluded · CG_FireATST is not a rider HUD. No equivalent occupied vehicle gauge found.
- **JK3SP** · applies · Legacy walkers and configurable vehicles use distinct layouts. `cgame/cg_draw.cpp:CG_DrawATSTHud`, `cgame/cg_draw.cpp:CG_DrawVehicleHud`, `cgame/cg_draw.cpp:CG_DrawVehicleTurboRecharge`
- **JK3MP** · applies · Academy MP also shows weapon linking on supported vehicles. `cgame/cg_draw.c:CG_DrawVehicleHud`, `cgame/cg_draw.c:CG_DrawVehicleWeaponsLinked`

JKX caller evidence in `reverseDiscovery` under `presentation.vehicle-gauges` covers `jk2sp`, `jk3sp`.

### Reverse presentation-weapon-discharge

**Play discharge audio and muzzle flash** · `presentation.weapon-discharge`

Discharge terminates charge and starts flash timing independently of projectile flight or impact. JKX falls back to primary cues when alternate assets are absent.

- **JK2SP** · applies · Outcast marks flash time on fire and separately draws the effect. `cgame/cg_weapons.cpp:CG_FireWeapon`, `cgame/cg_weapons.cpp:CG_DoMuzzleFlash`
- **JK2MP** · applies · Outcast MP chooses shot sound and weapon flash. `cgame/cg_weapons.c:CG_FireWeapon`, `cgame/cg_weapons.c:CG_AddPlayerWeapon`
- **JK3SP** · applies · Academy applies weapon-specific firing exceptions before flash presentation. `cgame/cg_weapons.cpp:CG_FireWeapon`, `cgame/cg_weapons.cpp:CG_DoMuzzleFlash`
- **JK3MP** · applies · Academy MP uses separate alternate flash sound selection. `cgame/cg_weapons.c:CG_FireWeapon`, `cgame/cg_weapons.c:CG_AddPlayerWeapon`

JKX caller evidence in `reverseDiscovery` under `presentation.weapon-discharge` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

## Retail-first discovery

### Retail first presentation

Follow the client from snapshot events through view selection, rendering and feedback. Keep pure module imports and disabled bodies separate from live effects. Server broadcasts and remote pose decisions require their own caller evidence. Shared callbacks do not establish matching title-specific curves, timing or visual output. `--discover` preserves the full variant and overload lists behind the examples below.

- new `presentation.team-orders` · JK2MP × 12 · `CG_ConfirmOrder_f`, `CG_TaskFollow_f`, `CG_TaskSuicide_f`. Issue role-specific task commands and accept or reject a pending team order using the issuing leader and deadline.
- new `presentation.client-command-dispatch` · JK2MP × 2, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `CG_ConsoleCommand`, `CG_InitConsoleCommands`, `cmdcmp`. Register and resolve client console command names locally before allowing server command handling.
- new `presentation.team-selection` · JK2MP × 2 · `CG_NextTeamMember_f`, `CG_PrevTeamMember_f`. Advance or retreat the selected team member independently of spectating.
- supporting `presentation.match-board` · JK2MP × 4, JK3MP × 2 · `CG_ScoresDown_f`, `CG_ScoresUp_f`, `CG_scrollScoresDown_f`, `CG_scrollScoresUp_f`. Press and release scores and move the visible score range.
- supporting `presentation.view-selection` · JK2MP × 2, JK3MP × 2 · `CG_SizeDown_f`, `CG_SizeUp_f`. Adjust the rendered viewport size requested by the client.
- excluded · JK2MP × 2, JK2SP × 2, JK3MP × 3, JK3SP × 2 · `CG_ClientList_f`, `CG_StartOrbit_f`, `CG_Viewpos_f`, `CG_WriteCam_f`. Client-list diagnostics, developer orbit mode, position readout and camera authoring are outside ordinary HUD and gameplay input.
- new `presentation.target-command` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_TargetCommand_f`. Direct tcmd to the current crosshair player using the client target query.
- new `presentation.voice-taunt` · JK2MP × 5 · `CG_TauntDeathInsult_f`, `CG_TauntKillInsult_f`, `CG_TauntTaunt_f`. Select an authored voice command for a particular praise or insult request.
- new `presentation.direct-chat` · JK2MP × 4, JK3MP × 2 · `CG_TellAttacker_f`, `CG_TellTarget_f`, `CG_VoiceTellAttacker_f`, `CG_VoiceTellTarget_f`. Route a tell or voice tell to the tracked attacker or crosshair target.
- unresolved · JK2MP × 2 · `CG_spLose_f`, `CG_spWin_f`. The Outcast MP spWin and spLose commands manipulate camera orbit and feedback. Confirm an actual arena transition invokes this legacy SP presentation.
- supporting `presentation.lagometer` · JK2MP × 1, JK3MP × 1 · `CG_AddLagometerSnapshotInfo`. Append the received or dropped snapshot to the latency graph history.
- new `presentation.center-print` · JK2MP × 2, JK3MP × 2 · `CG_CenterPrint`, `CG_DrawCenterString`. Store text and duration and fade the centered message independently of chat.
- new `presentation.overlay-order` · JK2MP × 1 · `CG_Draw2D`. Order cinematic, game, scoreboard and spectator overlays including early returns before ordinary HUD drawing.
- new `presentation.hud-model` · JK2MP × 1, JK2SP × 2, JK3MP × 1 · `CG_Draw3DModel`, `CG_DrawHead`. Render a head or item model into its own screen rectangle subject to icon settings.
- supporting `presentation.dials` · JK2MP × 2, JK2SP × 7, JK3MP × 5, JK3SP × 7 · `CG_DrawArmor`, `CG_DrawHUDRightFrame2`, `CG_DrawSimpleSaberStyle`. Draw armor, Force, health, ammo and saber stance in the graphical frames or the selected simple display.
- supporting `presentation.reticle` · JK2MP × 3, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `CG_DrawCrosshairNames`, `CG_WorldCoordToScreenCoord`, `CG_WorldCoordToScreenCoordFloat`. Project and smooth crosshair coordinates and expire the name of a previously scanned client.
- new `presentation.duel-opponent` · JK2MP × 1, JK3MP × 2 · `CG_DrawDuelistHealth`, `CG_DrawEnemyInfo`. Show ranked opponent identity and duel health independently from the full scoreboard.
- excluded · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `CG_DrawFPS`, `CG_DrawSnapshot`. Optional FPS and snapshot counters report diagnostics rather than match rules.
- supporting `presentation.flags` · JK2MP × 1, JK3MP × 1 · `CG_DrawFlagModel`. Display the corresponding flag model at a HUD location.
- unresolved · JK2MP × 3, JK3MP × 1 · `CG_DrawHead`, `DrawAmmo`, `DrawHealthArmor`. No ordinary match HUD invocation was established for these legacy standalone head or meter helpers.
- new `presentation.holocron-icons` · JK2MP × 1, JK3MP × 1 · `CG_DrawHolocronIcons`. Display icons for the carried holocron power bit set.
- new `presentation.powerup-icons` · JK2MP × 1, JK3MP × 1 · `CG_DrawPowerupIcons`. Choose active powerup indicators and remaining times independently from Force effects.
- excluded · JK2MP × 1, JK3MP × 1 · `CG_DrawReward`. Both MP clients guard CG_DrawReward with JK2AWARDS and comment out the ordinary draw call.
- supporting `presentation.match-board` · JK2MP × 1, JK3MP × 1 · `CG_DrawTeamBackground`. Tint team row backgrounds using the selected team.
- new `presentation.team-overlay` · JK2MP × 1, JK3MP × 1 · `CG_DrawTeamOverlay`. List current teammates with locations and status outside the full scoreboard.
- supporting `presentation.vote` · JK2MP × 1, JK3MP × 1 · `CG_DrawTeamVote`. Present the active team vote using team-selected config state.
- excluded · JK2MP × 2, JK3MP × 2 · `CG_DrawTemporaryStats`, `CG_DrawTourneyScoreboard`. The temporary statistics call is commented out and the tourney scoreboard body is empty.
- new `presentation.voice-menu-timeout` · JK2MP × 1, JK3MP × 1 · `CG_DrawTimedMenus`. Close the voice menu and reset console offset after 2500 ms of inactivity.
- new `presentation.zoom-mask` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_DrawZoomMask`. Render scope or binocular overlays by active zoom state and magnification, distinct from goggles inventory ownership.
- supporting `presentation.active-powers` · JK2MP × 1, JK3MP × 1 · `CG_IsDurationPower`. Choose duration-bearing Force effects for the active power indicators.
- supporting `presentation.proportional-text` · JK2MP × 4, JK3MP × 4 · `CG_Text_Height`, `CG_Text_Paint`, `CG_Text_Width`, `MenuFontToHandle`. Resolve font, width and height and render proportional HUD strings.
- supporting `force.selector-cycle` · JK2MP × 1, JK3MP × 1 · `ForcePower_Valid`. MP client excludes levitation and passive saber abilities from the selectable Force list.
- new `presentation.health-color` · JK2MP × 3, JK3MP × 3 · `CG_ColorForGivenHealth`, `CG_ColorForHealth`, `CG_GetColorForHealth`. Convert current health and armor into status color independently of numeric meter values.
- supporting `presentation.proportional-text` · JK2MP × 7, JK2SP × 3, JK3MP × 7, JK3SP × 3 · `CG_DrawBigString`, `CG_DrawSmallString`, `UI_DrawScaledProportionalString`. Layout, measure and draw scaled character strings with optional inline colors.
- supporting `presentation.dials` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_DrawNumField`. Format bounded digit fields and leading positions for numeric HUD values.
- supporting `presentation.picture` · JK2MP × 6, JK2SP × 5, JK3MP × 6, JK3SP × 8 · `CG_DrawPic2`, `CG_DrawSides`, `CG_Scissor`. Draw or clip material rectangles, borders and rotated pictures in client screen coordinates.
- new `presentation.overlay-fade` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_FadeColor`. Compute remaining display alpha from a message start time and lifetime.
- unresolved · JK2MP × 1, JK3MP × 1 · `CG_FillRect2`. CG_FillRect2 has no active call site established in either MP client.
- new `presentation.view-border` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `CG_TileClear`, `CG_TileClearBox`. Tile the uncovered region when the player chooses a viewport smaller than the screen.
- unresolved · JK2MP × 3, JK3MP × 1 · `CG_BigExplode`, `CG_LaunchExplode`, `CG_LaunchGib`. Old explosion and gib launch paths have commented-out call sites. Verify an active spawning event before crediting airborne pieces.
- unresolved · JK2MP × 3, JK3MP × 2 · `CG_Bleed`, `CG_BubbleTrail`, `CG_SurfaceExplosion`. Legacy bleed, submerged trail and surface explosion builders have no verified active event call in MP.
- new `presentation.glass-shards` · JK2MP × 7, JK2SP × 5, JK3MP × 6, JK3SP × 5 · `CG_CalcBiLerp`, `CG_DoGlassQuad`, `Vector2Set`. Subdivide a glass polygon into shards, compute their positions by interpolation and offset movement relative to damage location.
- supporting `presentation.fragments` · JK2MP × 2 · `CG_CreateDebris`, `CG_ThrowChunk`. Spawn transient Outcast MP debris chunks with motion. Material-pair break dispatch is separate.
- new `presentation.explosion-view` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_ExplosionEffects`. Scale blast presentation by viewer distance and intensity before requesting view effects.
- new `presentation.blood-effects` · JK2MP × 1 · `CG_GibPlayer`. Select blood puffs and player gib feedback subject to client violence settings.
- unresolved · JK2MP × 1 · `CG_GlassShatter_Old`. The older glass breakup algorithm has no observed active caller. CG_GlassShatter uses CG_DoGlass.
- new `presentation.explosion-sprite` · JK2MP × 1, JK3MP × 1 · `CG_MakeExplosion`. Initialize the timed surface explosion model or sprite from the impact position and direction.
- new `presentation.score-plum` · JK2MP × 1, JK3MP × 1 · `CG_ScorePlum`. Start a short world-space score indicator and avoid stacking it at the prior position.
- new `presentation.smoke-puff` · JK2MP × 1, JK3MP × 1 · `CG_SmokePuff`. Allocate a moving puff with start time, lifetime, radius and color for local entity rendering.
- excluded · JK2MP × 1, JK2SP × 1, JK3MP × 2, JK3SP × 1 · `CGDEBUG_SaberColor`, `CG_TestLine`. Diagnostic line rendering and saber color conversion support explicit test geometry.
- new `presentation.scene-dispatch` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `CG_AddCEntity`, `CG_ManualEntityRender`, `CG_Think`. Dispatch render processing by entity type and run the associated client think callback when present.
- new `presentation.beam-render` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_Beam`. Render beam endpoints from entity state independently of the server beam damage trace.
- new `presentation.entity-interpolation` · JK2MP × 2, JK2SP × 1, JK3MP × 2, JK3SP × 1 · `CG_CalcEntityLerpPositions`, `CG_CalcEntityLerpPositions@1`, `CG_InterpolateEntityPosition`. Interpolate entity poses across snapshots or evaluate trajectories, including the mover-adjusted position.
- excluded · JK2MP × 2, JK2SP × 3, JK3MP × 1, JK3SP × 2 · `CG_CreateBBRefEnts`, `CG_CubeOutline`, `CG_Line`, `LerpBoneAngleOverrides`. Bounding-box and cube outline diagnostics, empty line or bone override stubs, and disabled preview paths do not define entity simulation.
- new `presentation.general-model` · JK2MP × 1, JK3MP × 1 · `CG_General`. Bind general model and secondary render information before submitting the entity.
- new `presentation.unavailable-pickup` · JK2MP × 1, JK3MP × 1 · `CG_GreyItem`. Desaturate a pickup that cannot benefit the observing Force alignment or state.
- new `presentation.mover-model` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_Mover`. Present the brush or animated mover model at the evaluated pose independently of server trajectory control.
- new `presentation.portal-surface` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_Portal`. Submit a portal surface with the encoded camera axes, independent of sky portal orientation.
- new `presentation.tag-placement` · JK2MP × 2, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `CG_PositionEntityOnTag`, `CG_PositionRotatedEntityOnTag`, `CG_RenderTimeEntBolt`, `G2_BoltToGhoul2Model`. Attach a child to an interpolated tag or Ghoul2 bolt and optionally compose local rotation.
- new `presentation.client-notetrack` · JK2MP × 1, JK3MP × 1 · `CG_ROFF_NotetrackCallback`. The multiplayer client callback parses effect notetracks and entity offsets independently of campaign path advancement.
- supporting `presentation.model-axis` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_SetGhoul2Info`. Pass model scale and Ghoul2 instance to the renderer.
- new `presentation.world-speaker` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_Speaker`. Choose the next automatic speaker playback from wait and random parameters.
- new `presentation.shield-surface` · JK2MP × 3, JK3MP × 3 · `CG_Special`, `FX_AddOrientedLine`, `FX_DrawPortableShield`. Dispatch the active portable shield model and draw its oriented surface using the stored team and dimensions.
- supporting `presentation.flags` · JK2MP × 1 · `CG_TeamBase`. Show the team base model associated with the current flag state.
- unresolved · JK2MP × 1, JK3MP × 1 · `G2_BoltToGhoul2Model`. No MP caller established for G2_BoltToGhoul2Model. Live player bindings use other Ghoul2 callbacks.
- new `presentation.corpse-pose` · JK2MP × 1 · `CG_BodyQueueCopy`. Recreate the body queue pose from the source client rather than moving the live actor.
- new `presentation.entity-events` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_CheckEvents`. Filter repeated and event-only entity events before dispatching client feedback.
- supporting `presentation.flag-messages` · JK2MP × 3, JK3MP × 3 · `CG_GetCTFMessageEvent`, `CG_PrintCTFMessage`, `CG_TeamName`. Select team names and localized messages for flag events.
- new `presentation.entity-events` · JK2MP × 1, JK3MP × 1 · `CG_InClientBitflags`. Check whether the client falls within the replicated event recipient mask.
- new `presentation.pickup-notice` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_ItemPickup`. Record newly collected inventory for client pickup feedback.
- new `presentation.obituary` · JK2MP × 2, JK3MP × 2 · `CG_Obituary`, `CG_PlaceString`. Select death attribution text and format rank feedback for the local killer.
- new `combat.reattach` · JK2MP × 1, JK3MP × 1 · `CG_ReattachLimb`. Restore a severed limb and hide the matching cap surfaces on reattachment.
- supporting `weapon.binoculars` · JK2MP × 1, JK3MP × 1 · `CG_ToggleBinoculars`. Apply a binocular use event only for the corresponding local multiplayer client.
- new `presentation.item-use-cue` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_UseItem`. Decode use-item events into held item effects or sounds for the actor.
- new `presentation.fall-audio` · JK2MP × 1, JK3MP × 1 · `DoFall`. Select landing and death impact sound by fall delta and dead state.
- supporting `presentation.loading` · JK2MP × 3, JK3MP × 3 · `CG_LoadingClient`, `CG_LoadingItem`, `CG_LoadingString`. Report the active client, item or map load step before refreshing the screen.
- supporting `presentation.light-styles` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `CG_ClearLightStyles`, `CG_SetLightstyle`. Reset style slots and parse configured light animation data for the client.
- new `presentation.explosion-sprite` · JK2MP × 2, JK3MP × 2 · `CG_AddExplosion`, `CG_AddSpriteExplosion`. Age model or sprite explosions and submit their fading light.
- new `presentation.transient-fade` · JK2MP × 6, JK2SP × 4, JK3MP × 6, JK3SP × 4 · `CG_AddFadeModel`, `CG_AddFallScaleFade`, `CG_AddScaleFade`. Scale and fade local models or puffs using remaining duration and optional travel.
- new `presentation.effect-line` · JK2MP × 2, JK2SP × 1, JK3MP × 2, JK3SP × 1 · `CG_AddLine`, `CG_AddOLine`. Submit straight or oriented line endpoints and interpolate width or opacity during their lifetime.
- new `presentation.effect-lifetime` · JK2MP × 2, JK2SP × 3, JK3MP × 2, JK3SP × 3 · `CG_AddQuad`, `CG_AddRefEntity`, `CG_AddSprite`, `CG_InitLocalEntities`. Initialize temporary entity storage and submit valid local quads, render entities and sprites until expiry.
- new `presentation.score-plum` · JK2MP × 1, JK3MP × 1 · `CG_AddScorePlum`. Convert signed score to digits and float the indicator above its world origin.
- new `presentation.hud-menu-data` · JK2MP × 3, JK2SP × 3, JK3MP × 4, JK3SP × 3 · `CG_AssetCache`, `CG_LoadHudMenu`, `CG_LoadMenus`, `CG_ParseMenu`. Parse HUD asset blocks and load menu sources into the display context. Separate from meter values.
- unresolved · JK2MP × 3, JK2SP × 2, JK3MP × 3, JK3SP × 2 · `CG_Asset_Parse`, `CG_GetMenuBuffer`, `CG_Load_Menu`. Verify which menu loader is active before assigning the legacy HUD source reader or asset parser.
- supporting `presentation.spectate` · JK2MP × 1, JK3MP × 1 · `CG_BuildSpectatorString`. Form the spectator name string from connected spectator team entries.
- supporting `presentation.reticle` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_CrosshairPlayer`. Return the most recently targeted client only during the one-second reticle interval.
- supporting `presentation.cvar-reactions` · JK2MP × 3, JK3MP × 1 · `CG_Cvar_Get`, `CG_ForceModelChange`, `CG_RegisterCvars`. Register client settings and request client model refresh on forced model changes.
- new `presentation.menu-cinematic` · JK2MP × 4, JK3MP × 4 · `CG_DrawCinematic`, `CG_PlayCinematic`, `CG_RunCinematicFrame`, `CG_StopCinematic`. Open, update, size and stop cinematics requested by UI items. Separate from scripted game cameras.
- supporting `presentation.match-board` · JK2MP × 5, JK3MP × 5 · `CG_FeederCount`, `CG_FeederSelection`, `CG_SetScoreSelection`. Map menu feeder rows to client scores and synchronize highlighted local score selection.
- excluded · JK2MP × 2, JK3MP × 2 · `CG_FeederItemImage`, `CG_OwnerDrawHandleKey`. Feeder image and key hooks return constants without handling input or selecting media.
- new `presentation.client-reset` · JK2MP × 5, JK2SP × 7, JK3MP × 6, JK3SP × 6 · `CG_DestroyAllGhoul2`, `CG_Init_CG`, `CG_Shutdown`. Clear actor, item, animation cache and reference state at client initialization or teardown and link campaign client entities.
- supporting `presentation.hit-feedback` · JK2MP × 1, JK3MP × 1 · `CG_LastAttacker`. Return the last attacker identifier only after an active attacker time has been recorded.
- supporting `presentation.mp-holdables` · JK2MP × 2, JK3MP × 2 · `CG_NextInventory_f`, `CG_PrevInventory_f`. Reject followed-player inventory commands and cycle holdable selection through game data.
- supporting `presentation.proportional-text` · JK2MP × 2, JK3MP × 2, JK3SP × 1 · `CG_MagicFontToReal`, `CG_OwnerDrawWidth`, `CG_Text_PaintWithCursor`. Resolve font handles and owner-draw widths for positioned menu text.
- supporting `presentation.deferred-models` · JK2MP × 1, JK3MP × 1 · `CG_RegisterClients`. Register connected client assets during map load before deferred joins can reuse them.
- supporting `presentation.effect-player` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_RegisterEffects`. Cache effect names for client playback during media registration.
- new `presentation.map-graphics` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_RegisterGraphics`. Register map graphics and configured client models before building scenes.
- new `presentation.map-audio` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `CG_RegisterItemSounds`, `CG_RegisterSounds`. Register item pickup sounds and shared map audio media for client events.
- new `presentation.tag-placement` · JK2MP × 1 · `C_GetBoltPos`. Return the requested Ghoul2 bolt position for attached presentation.
- supporting `systems.client-frame` · JK2MP × 5, JK3MP × 10 · `BG_GetTime`, `C_GetLerpAngles`, `C_Trace`. Supply client time, interpolated pose, trajectories, contents and model trace data to engine callbacks.
- supporting `presentation.impact` · JK2MP × 1, JK3MP × 2 · `C_G2Mark`, `C_ImpactMark`. Pass client mark data to the skeletal or world impact renderer.
- excluded · JK2MP × 2 · `Com_Error`, `Com_Printf`. Engine print and error callbacks only forward formatted diagnostics.
- excluded · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `vmMain`. vmMain dispatches engine entry identifiers to named handlers without a separate presentation rule.
- excluded · JK2MP × 1 · `CG_AddParticleShrapnel`. CG_AddParticleShrapnel returns without spawning a particle.
- new `presentation.particle-area` · JK2MP × 5 · `CG_AddParticleToScene`, `CG_NewParticleArea`, `CG_ParticleSnow`. Use CS_PARTICLES to populate area snow or bubbles, clear the pool on reset and draw via CG_AddParticles.
- supporting `presentation.impact` · JK2MP × 3, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `CG_AllocMark`, `CG_FreeMarkPoly`, `CG_InitMarkPolys`. Manage mark pool initialization and reclaim expired or oldest mark polygons for subsequent impacts.
- unresolved · JK2MP × 4 · `CG_BloodPool`, `CG_ParticleBloodCloud`, `CG_Particle_Bleed`, `ValidBloodPool`. Blood pools, clouds and bleeding have candidate particle builders but no confirmed live producer from the Outcast MP injury events.
- unresolved · JK2MP × 3 · `CG_OilSlickRemove`, `CG_Particle_OilParticle`, `CG_Particle_OilSlick`. Oil spray and slick builders exist. No retail weapon or event confirmed creating or removing a slick.
- unresolved · JK2MP × 7 · `CG_ParticleBulletDebris`, `CG_ParticleImpactSmokePuff`, `CG_ParticleSparks`. Legacy bullet debris, dust, smoke, explosion and spark factories lack a verified active caller outside cg_marks. Area initialization supplies only snow or bubbles.
- unresolved · JK2MP × 2 · `CG_ParticleSnowFlurry`, `CG_SnowLink`. The ordinary precipitation path uses CG_ParticleSnow. A separate snow-flurry trigger or client snow-link update remains unconfirmed.
- new `presentation.team-orders` · JK2MP × 1 · `CG_CheckOrderPending`. Issue a deferred order only in a compatible team mode with a pending request.
- unresolved · JK2MP × 2, JK3MP × 2 · `CG_ClientNumFromName`, `CG_ShowTeamMenu`. No active team menu opening or name-to-client consumer was verified in the client draw path.
- excluded · JK2MP × 3, JK3MP × 3 · `CG_DeferMenuScript`, `CG_OwnerDraw`, `CG_RunMenuScript`. Menu hooks return false, have empty bodies or compile the owner-draw dispatch out under #if 0.
- unresolved · JK2MP × 12, JK3MP × 11 · `CG_DrawMedal`, `CG_GetTeamColor`, `CG_YourTeamHasFlag`. The legacy CG_OwnerDraw body is disabled. Verify a separate registered display callback before counting medal, spectator, status, value or flag consumers.
- new `presentation.display-input` · JK2MP × 4, JK3MP × 4 · `CG_EventHandling`, `CG_HideTeamMenu`, `CG_KeyEvent`, `CG_MouseEvent`. Change menu event ownership and route key or mouse data to active UI.
- new `presentation.team-selection` · JK2MP × 4, JK3MP × 1 · `CG_GetSelectedPlayer`, `CG_SelectNextPlayer`, `CG_SelectPrevPlayer`, `CG_SetSelectedPlayerName`. Validate the selected teammate, advance through sorted team members and publish the selected name.
- new `presentation.chat-stack` · JK2MP × 2 · `CG_InitTeamChat`, `CG_SetPrintString`. Initialize team chat rows and distinguish system text from rotating team lines.
- new `presentation.voice-menu-timeout` · JK2MP × 1, JK3MP × 1 · `CG_ShowResponseHead`. Open the voice response menu, move the console and stamp its close deadline.
- supporting `presentation.proportional-text` · JK2MP × 1, JK3MP × 1 · `CG_Text_Paint_Limit`. Bound text by the available display width.
- new `presentation.lightning-arcs` · JK2MP × 1, JK2SP × 1, JK3MP × 1 · `CG_AddLightningBeam`, `CG_LightningBolt`. Build lightning arcs between actor endpoints separately from accepting a damaging hit.
- new `presentation.pain-twitch` · JK2MP × 1 · `CG_AddPainTwitch`. Apply a short pain rotation to player pose after the pain timestamp.
- unresolved · JK2MP × 1, JK3MP × 1 · `CG_AddRandomLightning`. The alternate random lightning helper lacks a verified MP call. Shock overlay and cast arcs have separate consumers.
- new `presentation.powerup-body` · JK2MP × 3, JK3MP × 3 · `CG_AddRefEntityWithPowerups`, `CG_DrawPlayerSphere`, `CG_PlayerPowerups`. Add enabled powerup shell, light or sprite passes around a living actor separately from HUD icons.
- new `presentation.actor-lerp` · JK2MP × 7, JK2SP × 5, JK3MP × 6, JK3SP × 5 · `CG_ClearLerpFrame`, `CG_PlayerAnimation`, `CG_SetLerpFrameAnimation`. Reset interpolated pose on discontinuity, identify sequences needing frame playback and advance visible player frames.
- supporting `player.network-appearance` · JK2MP × 5, JK3MP × 8 · `CG_ColorFromInt`, `CG_LoadClientInfo`, `CG_RegisterClientModelname`. Decode client skin and color choices, apply surface overrides and register or reuse the requested multiplayer model.
- supporting `presentation.shield-impact` · JK2MP × 2, JK3MP × 2 · `CG_DrawPlayerShield`, `CG_PlayerHitFX`. Draw directional shield damage for a visible player while damageTime remains active, excluding local first-person body.
- new `presentation.footstep-material` · JK2MP × 3, JK3MP × 2, JK3SP × 2 · `CG_FootStep`, `CG_InWalkingAnim`, `_PlayerFootStep`. Identify moving clips and select actor or surface footstep sounds for the animation event.
- supporting `force.cast-glow` · JK2MP × 1, JK2SP × 1, JK3MP × 2, JK3SP × 2 · `CG_ForceGripEffect`, `CG_ForcePushBodyBlur`, `CG_ForcePushRefraction`. Submit grip, push blur and refraction feedback around the affected body rather than physical displacement.
- new `presentation.pose-aim` · JK2MP × 2, JK2SP × 8, JK3SP × 8 · `CG_G2ClientNeckAngles`, `CG_PlayerLegsYawFromMovement`, `CG_UpdateLookAngles`. Distribute actor look and movement yaw over spine, legs and neck, respecting joint clamps and smoothing.
- unresolved · JK2MP × 2, JK3MP × 2 · `CG_GetTagWorldPosition`, `CG_LightVerts`. No active MP caller found for the tag position or polygon lighting helper. Check renderer bindings before assigning custom shading.
- new `presentation.haste-trail` · JK2MP × 1 · `CG_HasteTrail`. Emit throttled movement puffs for accelerated actors instead of changing their movement speed.
- supporting `player.roll` · JK2MP × 2 · `CG_InRoll`, `CG_InRollAnim`. Classify roll animation and current roll state for pose and presentation checks.
- supporting `force.trick` · JK2MP × 1, JK3MP × 1 · `CG_IsMindTricked`. Check the observing client bit in Mind Trick masks and honor active Sight before hiding the actor.
- supporting `presentation.deferred-models` · JK2MP × 3, JK3MP × 3 · `CG_LoadDeferredPlayers`, `CG_ScanForExistingClientInfo`, `CG_SetDeferredClientInfo`. Reuse loaded model information or queue deferred replacement until client media can be loaded.
- supporting `presentation.flags` · JK2MP × 1, JK3MP × 1 · `CG_PlayerFlag`. Place carried flag or carried item geometry behind the carrier relative to body yaw.
- new `presentation.actor-icons` · JK2MP × 1, JK3MP × 2 · `CG_PlayerFloatSprite`, `CG_PlayerSprites`. Select and color floating player status icons independently of the target reticle.
- excluded · JK2MP × 2 · `CG_PlayerFloatSpriteRGBA`, `CG_TrailItem`. The multiplayer colored sprite and trailing item implementations are explicitly disabled by #if 0.
- new `presentation.actor-shadow` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `CG_PlayerShadow`, `_PlayerShadow`. Trace ground beneath a character and place its projected shadow when shadow rendering is active.
- new `presentation.actor-splash` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `CG_PlayerSplash`, `_PlayerSplash`. Detect the liquid boundary between feet and body and place the visible surface ripple.
- new `presentation.walker-yaw` · JK2MP × 1, JK2SP × 1, JK3SP × 1 · `CG_ATSTLegsYaw`, `CG_SwingAnglesATST`. Turn walker legs toward locomotion using AT-ST yaw constraints rather than ordinary humanoid swing.
- supporting `modes.jedi-master` · JK2MP × 1, JK3MP × 1 · `CG_ThereIsAMaster`. Identify the existing Jedi Master in the client entity list before rendering mode feedback.
- excluded · JK2MP × 1, JK3MP × 1 · `CG_CheckAmmo`. The multiplayer CG_CheckAmmo warning calculation is disabled by #if 0.
- excluded · JK2MP × 1, JK3MP × 1 · `CG_CheckChangedPredictableEvents`. The multiplayer CG_PredictPlayerState call to CG_CheckChangedPredictableEvents is commented out. State transition event processing remains active.
- new `presentation.local-announcements` · JK2MP × 1, JK3MP × 1 · `CG_CheckLocalSounds`. Compare prior and current player state to select local match or damage feedback.
- new `presentation.player-events` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_CheckPlayerstateEvents`. Compare predicted, replicated and external player events to replay changed entries without resending the full event ring.
- supporting `presentation.state-transition` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_Respawn`. Reset teleport interpolation and weapon selection on player respawn.
- unresolved · JK2MP × 1, JK3MP × 1 · `pushReward`. The reward queue push is guarded by JK2AWARDS. Its normal HUD draw call is commented out, so visible reward delivery is not established.
- new `presentation.saga-config` · JK2MP × 3 · `CGSagaGetPairedValue`, `CGSagaGetValueGroup`, `CG_InitSagaMode`. Read Outcast Saga level groups and paired objective fields under the GT_SAGA guard. Reachable match configuration remains unverified.
- new `presentation.saga-objective` · JK2MP × 1 · `CG_SagaObjectiveCompleted`. Resolve the completed Outcast Saga objective for the local team separately from the Academy Siege schema.
- new `presentation.saga-round` · JK2MP × 1 · `CG_SagaRoundOver`. Show the Outcast Saga winning team announcement for round completion.
- supporting `presentation.match-board` · JK2MP × 4, JK3MP × 3 · `CG_DrawClientScore`, `CG_DrawOldScoreboard`, `CG_GetTeamCount`, `CG_TeamScoreboard`. Count team rows and draw the legacy scoreboard by client and roster grouping.
- supporting `presentation.voice-chat-buffer` · JK2MP × 8 · `CG_AddBufferedVoiceChat`, `CG_PlayVoiceChat`, `CG_VoiceChatLocal`. Resolve voice lists and select a client voice entry before buffering or local playback.
- new `presentation.chat-stack` · JK2MP × 2, JK3MP × 2 · `CG_AddToTeamChat`, `CG_Chat_f`, `CG_RemoveChatEscapeChar`. Strip escape bytes and insert console, team or chat-box text into its display buffer.
- supporting `presentation.localized-token` · JK2MP × 1, JK3MP × 1 · `CG_CheckSVStringEdRef`, `CG_CheckSVStripEdRef`. Substitute translated references embedded in server messages.
- new `presentation.client-config` · JK2MP × 3, JK2SP × 2, JK3MP × 3, JK3SP × 2 · `CG_ConfigStringModified`, `CG_ParseServerinfo`, `CG_SetConfigValues`. Initialize and refresh presentation data from game and server configstrings before drawing changed state.
- unresolved · JK2MP × 1 · `CG_HeadModelVoiceChats`. A head-specific voice chat parser exists, but no active caller for CG_HeadModelVoiceChats was established in JK2MP cgame.
- new `presentation.network-model-reset` · JK2MP × 1, JK3MP × 4 · `CG_KillCEntityG2`, `CG_KillCEntityInstances`, `CG_KillGhoul2_f`, `CG_RestoreClientGhoul_f`. Release or rebuild Ghoul2 attachments and client model state in response to server instructions.
- new `presentation.client-reset` · JK2MP × 1, JK3MP × 1 · `CG_MapRestart`. Clear or reinitialize transient client state on a map restart without a fresh connection.
- supporting `presentation.match-board` · JK2MP × 1, JK3MP × 1 · `CG_ParseScores`. Decode player score, team scores and associated row fields for scoreboard use.
- new `presentation.team-overlay` · JK2MP × 1, JK3MP × 1 · `CG_ParseTeamInfo`. Decode per-teammate occupancy and status sent to the team overlay.
- supporting `presentation.warmup` · JK2MP × 1, JK3MP × 1 · `CG_ParseWarmup`. Apply warmup time changes to the countdown and ready presentation.
- new `presentation.server-command-dispatch` · JK2MP × 1, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `CG_ServerCommand`, `svcmdcmp`. Resolve client-facing server commands and dispatch individual parsers. Distinct from local console command registration.
- supporting `world.shader-remap` · JK2MP × 1, JK3MP × 2 · `CG_RemapShader_f`, `CG_ShaderStateChanged`. Apply remap directives from a command or changed shader state.
- new `presentation.team-orders` · JK2MP × 1 · `CG_ValidOrder`. Validate a received voice message as a team order before accepting it.
- excluded · JK2MP × 6, JK2SP × 4, JK3MP × 9, JK3SP × 4 · `CG_Error`, `cgi_Printf`, `trap_Print`. Bind the VM import table, marshal floats and format bounded console messages for the host. Truncation checks affect diagnostics.
- excluded · JK2MP × 13, JK2SP × 10, JK3MP × 14, JK3SP × 10 · `cgi_AddCommand`, `trap_Args`, `trap_SetClientTurnExtent`. Command, cvar and input import wrappers expose arguments and client commands chosen by callers.
- excluded · JK2MP × 4, JK2SP × 2, JK3MP × 4 · `cgi_SP_GetStringText`, `trap_Language_UsesSpaces`, `trap_SP_Register`. Localization, string handles and language traits cross an ABI. No token choice or visible text layout occurs in this layer.
- excluded · JK2MP × 9, JK2SP × 8, JK3MP × 10, JK3SP × 9 · `cgi_GetCurrentCmdNumber`, `trap_CG_RegisterSharedMemory`, `trap_RealTime`. Client VM host state accessors forward command, timing, shared memory and snapshot requests. They never compare or advance snapshots.
- excluded · JK2MP × 18, JK2SP × 18, JK3MP × 18, JK3SP × 22 · `cgi_UI_EndParseSession`, `trap_CIN_DrawCinematic`, `trap_UpdateScreen`. UI, cinematic, key and token services relay caller arguments or draw requests, independent of menu and cinematic policy.
- excluded · JK2MP × 6, JK2SP × 8, JK3MP × 7, JK3SP × 8 · `CGSyscall_G2API_CollisionDetect`, `cgi_CM_TransformedBoxTrace`, `trap_CM_TransformedCapsuleTrace`. Collision service forwarding, including model, mark and Ghoul2 queries. No hit acceptance in these wrappers.
- excluded · JK2MP × 4, JK2SP × 4, JK3MP × 7, JK3SP × 4 · `CGSyscall_FS_Read`, `cgi_FS_Write`, `trap_FS_Write`. File traps pass buffers and lengths to the engine. Legacy read and write adapters return constant zero, without selecting content.
- excluded · JK2MP × 19, JK2SP × 1, JK3MP × 22, JK3SP × 1 · `trap_Com_SetOrgAngles`, `trap_FX_PlayEntityEffectID`, `trap_SnapVector`. Client import table forwards transform, ROFF and FX services. Selection of path, time and effect remains with the caller.
- excluded · JK2MP × 22, JK2SP × 1, JK3MP × 54, JK3SP × 1 · `trap_G2API_AbsurdSmoothing`, `trap_G2API_Ghoul2Size`, `trap_G2_SetGhoul2ModelIndexes`. Ghoul2 host access for attachments, IK, surface, ragdoll and animation data. No model-specific pose or hit rule is selected here.
- excluded · JK2MP × 1, JK2SP × 2, JK3MP × 5, JK3SP × 2 · `cgi_Z_Free`, `trap_PrecisionTimer_End`, `trap_TrueMalloc`. Zone allocation, memory accounting and profiling clocks have no independent gameplay output.
- excluded · JK2MP × 28, JK2SP × 20, JK3MP × 41, JK3SP × 22 · `CGSyscall_R_AddPolysToScene`, `trap_R_ClearScene`, `trap_R_inPVS`. Scene, font, decal and shader syscall bridge. The single-poly forwarding adapter does not choose geometry, effect count or visibility.
- excluded · JK2MP × 9, JK2SP × 9, JK3MP × 14, JK3SP × 9 · `cgi_AS_AddPrecacheEntry`, `trap_S_AddLocalSet`, `trap_S_UpdateEntityPosition`. Audio and ambient set import stubs forward caller-selected sounds, channels, set IDs and origins.
- new `presentation.turret-aim` · JK2MP × 2, JK3MP × 2 · `CreepToPosition`, `TurretClientRun`. Interpolate visible turret angles toward the target and update its client Ghoul2 pose.
- supporting `presentation.screen-effects` · JK2MP × 2, JK3MP × 2 · `CGCam_SetMusicMult`, `CG_SE_UpdateMusic`. Clamp the temporary music multiplier and update it during view-effect processing.
- supporting `presentation.screen-effects` · JK2MP × 2, JK3MP × 3 · `CGCam_Shake`, `CG_DoCameraShake`, `CG_SE_UpdateShake`. Accumulate camera shake strength by source distance and apply the remaining perturbation during the view pass.
- supporting `presentation.buffered-announcements` · JK2MP × 1, JK3MP × 1 · `CG_AddBufferedSound`. Insert sound handles into the pending announcement queue.
- unresolved · JK2MP × 1 · `CG_CalcFOVFromX`. Verify a caller of the extra Outcast MP horizontal FOV helper before assigning it. CG_CalcFov remains separate.
- supporting `presentation.view-selection` · JK2MP × 2, JK2SP × 4, JK3MP × 2, JK3SP × 4 · `CG_CalcFOVFromX`, `CG_CalcFov`, `CG_CalcVrect`, `CG_ForceSpeedFOV`. Compute viewport and FOV including zoom or temporary Force Speed override.
- new `presentation.third-person-camera` · JK2MP × 6, JK2SP × 6, JK3MP × 6, JK3SP × 6 · `CG_CalcIdealThirdPersonViewLocation`, `CG_ResetThirdPersonViewDamp`, `CG_UpdateThirdPersonTargetDamp`. Construct the chase target and eye, reset damping on discontinuity and clip camera movement against the scene.
- new `presentation.first-person-offset` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_OffsetFirstPersonView`. Apply motion, damage and landing offsets to first-person eye position.
- new `presentation.step-camera` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_StepOffset`. Decay the vertical stair displacement over STEP_TIME without changing player physics.
- excluded · JK2MP × 6, JK2SP × 13, JK3MP × 6, JK3SP × 12 · `CG_ListModelBones_f`, `CG_TestModelNextSkin_f`, `CG_TestModel_f`. Model viewer and test weapon commands manipulate preview geometry explicitly, outside a played character.
- new `presentation.zoom-command` · JK2MP × 2 · `CG_ZoomDown_f`, `CG_ZoomUp_f`. Start or release view zoom and record interpolation timing.
- unresolved · JK2MP × 1 · `CheckOutOfConstrict`. CheckOutOfConstrict computes an Outcast angle constraint. No active call confirmed in the client view file.
- new `presentation.weapon-media` · JK2MP × 1, JK3MP × 1 · `CG_RegisterWeapon`. Resolve weapon and matching ammo presentation assets and weapon-specific effect callbacks during MP registration.
- new `presentation.powerup-body` · JK2MP × 1, JK3MP × 1 · `CG_AddWeaponWithPowerups`. Render the carried weapon with actor powerup overlays.
- supporting `weapon.muzzle` · JK2MP × 2, JK3MP × 2 · `CG_CalcMuzzlePoint`, `CG_GetClientWeaponMuzzleBoltPoint`. Locate a player muzzle using client pose or the equipped weapon bolt.
- new `presentation.view-weapon-motion` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_CalculateWeaponPosition`. Offset the first-person weapon for movement and view changes without changing launch direction.
- supporting `presentation.remote-weapon-binding` · JK2MP × 3, JK3MP × 4 · `CG_CopyG2WeaponInstance`, `CG_G2WeaponInstance`, `CG_InitG2Weapons`, `CG_ShutDownG2Weapons`. Cache, duplicate or destroy client Ghoul2 weapon models as players change weapons.
- supporting `presentation.weapon-discharge` · JK2MP × 1 · `CG_FireATST`. Play the AT-ST firing cue in the surviving Outcast MP branch. The muzzle bolt test is disabled.
- excluded · JK2MP × 1, JK3MP × 1 · `CG_LightningBolt`. CG_LightningBolt only checks alternate DEMP2 state and zeros a local beam, without submitting it.
- new `presentation.weapon-pose` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_MapTorsoToWeaponFrame`. Map the actor torso frame into view-weapon animation frames.
- new `weapon.slot-eligibility` · JK2MP × 5, JK2SP × 5, JK3MP × 6, JK3SP × 3 · `CG_NextWeapon_f`, `CG_WeaponClean_f`, `CG_Weapon_f`. Filter unavailable slots and honor equipped, followed or mounted restrictions in direct and cycling commands.
- new `presentation.weapon-media` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `CG_RegisterItemVisuals`, `CG_RegisterWeapon`. Register models, icons and weapon media for item and weapon presentation before use.
- unresolved · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_SetGhoul2InfoRef`. No active use of the CG_SetGhoul2InfoRef weapon wrapper found. Entity model binding has a separate path.
- unresolved · JK2MP × 1 · `CG_Tracer`. Outcast MP has a tracer constructor but the active caller for that bullet tracer remains unverified.
- unresolved · JK2MP × 1, JK3MP × 1 · `FX_BlasterAltFireThink`. The SP weapon loader has blaster_alt_func. A matching registration for the MP alternate flight helper was not located.
- supporting `presentation.bolt-flight` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `FX_BlasterAltFireThink`, `FX_BlasterProjectileThink`. Orient the traveling standard or alternate E11 effect to the projectile trajectory.
- supporting `weapon.terminal-fx` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `FX_BlasterWeaponHitPlayer`. Choose the E11 player contact effect independently of missile flight.
- supporting `presentation.bolt-flight` · JK2MP × 2, JK2SP × 1, JK3MP × 2, JK3SP × 1 · `FX_BowcasterAltProjectileThink`, `FX_BowcasterProjectileThink`. Track primary and alternate Bowcaster projectiles from their current trajectory.
- supporting `weapon.terminal-fx` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `FX_BowcasterHitPlayer`. Play Bowcaster player impact effects.
- supporting `weapon.terminal-fx` · JK2MP × 3, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `FX_BryarAltHitPlayer`, `FX_BryarHitPlayer`, `FX_BryarHitWall`. Select pistol contact effects by surface and charged or ordinary shot.
- supporting `presentation.bolt-flight` · JK2MP × 1, JK3MP × 1 · `FX_BryarAltProjectileThink`. Show charged Bryar layers on the alternate projectile while it travels.
- supporting `weapon.terminal-fx` · JK2MP × 2, JK3MP × 2 · `FX_TurretHitPlayer`, `FX_TurretHitWall`. Select turret contact cue for player or world.
- supporting `weapon.mounted-fx` · JK2MP × 1, JK3MP × 1 · `FX_TurretProjectileThink`. Track the traveling turret bolt after it leaves the mount.
- excluded · JK2MP × 1, JK3MP × 1 · `FX_DEMP2_AltBeam`. Both MP FX_DEMP2_AltBeam bodies are empty. No submitted beam is established by these symbols.
- supporting `weapon.terminal-fx` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `FX_DEMP2_HitPlayer`, `FX_DEMP2_HitWall`. Select DEMP2 electrical contact effects separately from shock duration.
- supporting `presentation.bolt-flight` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `FX_DEMP2_AltProjectileThink`, `FX_DEMP2_ProjectileThink`. Orient DEMP2 projectile effects to velocity and use a vertical fallback on zero direction.
- supporting `weapon.terminal-fx` · JK2MP × 4, JK2SP × 1, JK3MP × 4, JK3SP × 1 · `FX_DisruptorAltHit`, `FX_DisruptorAltMiss`, `FX_DisruptorHitPlayer`, `FX_DisruptorHitWall`. Select disruptor hit or alternate miss feedback from the terminal event.
- new `presentation.disruptor-beam` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `FX_DisruptorMainShot`. Draw the main disruptor hitscan trace between muzzle and endpoint.
- supporting `presentation.bolt-flight` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `FX_FlechetteAltProjectileThink`, `FX_FlechetteProjectileThink`. Present the primary or alternate flechette missile during travel.
- supporting `weapon.terminal-fx` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `FX_FlechetteWeaponHitPlayer`. Select flechette actor contact feedback.
- supporting `weapon.terminal-fx` · JK2MP × 3, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `FX_RepeaterAltHitPlayer`, `FX_RepeaterAltHitWall`, `FX_RepeaterHitPlayer`. Resolve repeater impact effects by actor or wall and alternate mode.
- supporting `presentation.bolt-flight` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `FX_RepeaterAltProjectileThink`, `FX_RepeaterProjectileThink`. Show primary or alternate heavy repeater projectile effects during travel.
- supporting `presentation.bolt-flight` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `FX_RocketAltProjectileThink`, `FX_RocketProjectileThink`. Present ordinary or seeking rocket travel effects separately from impact.
- supporting `weapon.terminal-fx` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `FX_RocketHitPlayer`. Play rocket hit feedback at a player contact.
- supporting `weapon.terminal-fx` · JK2SP × 2, JK3SP × 2 · `FX_ATSTMainHitPlayer`, `FX_ATSTMainHitWall`. Select AT-ST main weapon wall or player contact media.
- supporting `weapon.mounted-fx` · JK2SP × 2, JK3SP × 2 · `FX_ATSTSideAltProjectileThink`, `FX_ATSTSideMainProjectileThink`. Track AT-ST side primary or alternate projectile separately from muzzle fire.
- supporting `weapon.terminal-fx` · JK2SP × 1, JK3SP × 2 · `FX_EmplacedHitPlayer`, `FX_EmplacedHitWall`. Resolve the gun impact effect for a player or wall.
- supporting `weapon.mounted-fx` · JK2SP × 1, JK3SP × 1 · `FX_TurretProjectileThink`. Track a moving turret shot from the projectile rather than the gun.
- new `presentation.effect-bezier` · JK2SP × 7, JK3SP × 7 · `CBezier`, `CBezier::Update`, `~CBezier`. CBezier advances two control points and draws connected segments along the beam instead of a straight sprite.
- new `presentation.effect-cylinder` · JK2SP × 8, JK3SP × 8 · `CCylinder`, `SetSize2End`, `~CCylinder`. CCylinder interpolates the second radius independently of beam length and first radius.
- new `presentation.effect-electricity` · JK2SP × 6, JK3SP × 6 · `CElectricity`, `CElectricity::Update`, `~CElectricity`. CElectricity sets beam chaos and animates width and color before drawing the electrical primitive.
- new `presentation.effect-emission` · JK2SP × 12, JK3SP × 12 · `CEmitter`, `SetDensity`, `~CEmitter`. CEmitter tracks prior origin, velocity and angle and emits child effects along movement using density and variance.
- new `presentation.effect-flash` · JK2SP × 5, JK3SP × 5 · `CFlash`, `CFlash::Init`, `~CFlash`. CFlash computes a camera-relative sprite and updates its visibility rather than lighting the world.
- new `presentation.effect-light` · JK2SP × 5, JK3SP × 5 · `CLight`, `CLight::UpdateRGB`, `~CLight`. CLight updates size and RGB with age and submits the light independently of visible particles.
- new `presentation.effect-line` · JK2SP × 5, JK3SP × 5 · `CLine`, `CLine::Draw`, `~CLine`. CLine culls and draws an animated segment with separate endpoints.
- new `presentation.effect-oriented-particle` · JK2SP × 7, JK3SP × 8 · `COrientedParticle`, `SetNormal@1`, `~COrientedParticle`. COrientedParticle offsets and orients a sprite by its normal and applies primitive culling.
- supporting `presentation.effect-player` · JK2SP × 14, JK3SP × 14 · `CParticle`, `SetRot`, `~CParticle`. Particle initialization supplies origin, rotation, shader and model data to culling and draw submission.
- new `presentation.effect-death` · JK2SP × 2, JK3SP × 2 · `CParticle::Die`, `SetDeathFxID`. Emit a child at particle death only under FX_DEATH_RUNS_FX without duplicate kill-on-impact playback.
- new `presentation.effect-curves` · JK2SP × 19, JK3SP × 19 · `CParticle::UpdateAlpha`, `SetRGBParm@1`, `SetSizeStart@2`. Particle updates evaluate color, size and alpha independently from normalized age, flags and supplied endpoint parameters.
- new `presentation.effect-collision` · JK2SP × 9, JK3SP × 9 · `CParticle::UpdateOrigin`, `SetImpactFxID`, `UpdateVelocity`. Integrate particle motion and resolve bounds, elasticity and secondary impact FX in CParticle::UpdateOrigin.
- new `presentation.effect-polygon` · JK2SP × 12, JK3SP × 12 · `CPoly`, `CPoly::Update`, `~CPoly`. CPoly uses its motion timestamp, transformed vertices and rotation matrix to animate and cull the polygon.
- new `presentation.effect-tail` · JK2SP × 10, JK3SP × 10 · `CTail`, `CTail::UpdateLength`, `~CTail`. CTail retains the previous origin and recomputes endpoint and animated length, respecting freeze.
- new `presentation.effect-trail` · JK2SP × 4, JK3SP × 4 · `CTrail`, `CTrail::Draw`, `CTrail::Update`, `~CTrail`. CTrail fades a strip according to remaining lifetime and emits connected vertices.
- supporting `presentation.effect-player` · JK2SP × 6, JK3SP × 6 · `AddFlags`, `SetClient`, `~CEffect`. Effect creation initializes flags and client association consumed by primitive updates.
- excluded · JK2SP × 4, JK3SP × 4 · `Die@1`, `Die@2`, `Die@3`, `Die@4`. Empty virtual death hooks supply no gameplay reaction. CParticle::Die has its own effect decision.
- supporting `presentation.effect-player` · JK2SP × 16, JK3SP × 16 · `AddHandle`, `CFxScheduler::ParseEffect`, `~CPrimitiveTemplate`. CFxScheduler registers templates, copies mutable effect data and resolves media handles before instantiation.
- new `presentation.effect-delay` · JK2SP × 1, JK3SP × 1 · `CFxScheduler::AddScheduledEffects`. AddScheduledEffects checks due times, attachment transforms and portal status before creating a queued effect.
- supporting `presentation.effect-player` · JK2SP × 2, JK3SP × 2 · `CFxScheduler::CreateEffect@1`, `CFxScheduler::CreateEffect@2`. Resolve random primitive offsets, velocities and orientation in the client or transformed effect creation overload.
- supporting `presentation.effect-player` · JK2SP × 7, JK3SP × 7 · `CFxScheduler::PlayEffect@1`, `CFxScheduler::PlayEffect@4`, `CFxScheduler::PlayEffect@7`. Resolve named or numeric play requests, origin, axis and bolt through the scheduler overloads delegated to effect creation.
- excluded · JK2SP × 1, JK3SP × 1 · `ReportPlayEffectError`. ReportPlayEffectError prints diagnostics for invalid playback without an independent effect policy.
- excluded · JK2SP × 13, JK3SP × 13 · `Alloc@1`, `NumScheduledFx`, `~PoolAllocator`. Pool allocation, ownership transfer and high-watermark instrumentation service scheduler storage without choosing an effect.
- supporting `presentation.effect-player` · JK2SP × 11, JK3SP × 11 · `CFxRange`, `GetVal@1`, `Sort`. CFxRange supplies ordered limits, rounded counts and fixed or random samples to primitive creation.
- supporting `presentation.effect-player` · JK2SP × 4, JK3SP × 5 · `SFxHelper::AddFxToScene`, `SFxHelper::GetOriginAxisFromBolt`, `SFxHelper::RegisterShader`. SFxHelper registers media and forwards scene geometry and attachment transforms for effects.
- new `presentation.effect-light` · JK2SP × 1, JK3SP × 1 · `SFxHelper::AddLightToScene`. SFxHelper forwards animated lights to the renderer.
- supporting `systems.client-frame` · JK2SP × 2, JK3SP × 2 · `SFxHelper::AdjustTime`, `SFxHelper::Init`. SFxHelper initializes and updates the effect clock used by active primitives.
- supporting `mission.shake` · JK2SP × 1, JK3SP × 1 · `SFxHelper::CameraShake`. Forward effect camera shake to the client view owner.
- excluded · JK2SP × 4, JK3SP × 4 · `SFxHelper::CloseFile`, `SFxHelper::OpenFile`, `SFxHelper::Print`, `SFxHelper::ReadFile`. Renderer-side effect file and diagnostic service calls do not interpret primitive semantics.
- supporting `presentation.effect-sound` · JK2SP × 1, JK3SP × 2 · `SFxHelper::PlayLocalSound`, `SFxHelper::RegisterSound`. Register and submit the selected sound to client audio services.
- new `presentation.effect-collision` · JK2SP × 1, JK3SP × 2 · `SFxHelper::G2Trace`, `SFxHelper::Trace`. Native and Ghoul2 trace helpers supply collision results to primitive motion.
- supporting `presentation.effect-player` · JK2SP × 7, JK3SP × 7 · `CPrimitiveTemplate::CPrimitiveTemplate`, `CPrimitiveTemplate::ParseGroupFlags`, `CPrimitiveTemplate::operator=`. ParsePrimitive distributes the authored groups and spawn flags over the default primitive template for scheduler creation.
- new `presentation.effect-collision` · JK2SP × 7, JK3SP × 7 · `CPrimitiveTemplate::ParseAcceleration`, `CPrimitiveTemplate::ParseImpactFxStrings`, `CPrimitiveTemplate::ParseVelocity`. Parse authored acceleration, velocity, gravity, hull, elasticity and impact children used during particle motion.
- new `presentation.effect-curves` · JK2SP × 15, JK3SP × 15 · `CPrimitiveTemplate::ParseAlpha`, `CPrimitiveTemplate::ParseRGBFlags`, `CPrimitiveTemplate::ParseSizeStart`. Parse start, end, interpolation flags and transition parameters for color, opacity and particle size.
- supporting `presentation.effect-player` · JK2SP × 8, JK3SP × 8 · `CPrimitiveTemplate::ParseAngle`, `CPrimitiveTemplate::ParseOrigin2`, `CPrimitiveTemplate::ParseRotationDelta`. Configure local endpoints, volume, facing and angular variation used at primitive instantiation.
- new `presentation.effect-delay` · JK2SP × 3, JK3SP × 3 · `CPrimitiveTemplate::ParseCount`, `CPrimitiveTemplate::ParseDelay`, `CPrimitiveTemplate::ParseLife`. Parse spawn count, delay and lifespan ranges used for delayed and repeated creation.
- new `presentation.effect-death` · JK2SP × 1, JK3SP × 1 · `CPrimitiveTemplate::ParseDeathFxStrings`. Register authored death child names for expiry callbacks.
- new `presentation.effect-emission` · JK2SP × 3, JK3SP × 3 · `CPrimitiveTemplate::ParseDensity`, `CPrimitiveTemplate::ParseEmitterFxStrings`, `CPrimitiveTemplate::ParseVariance`. Bind emitter child effect names, spacing and variance to spawned emitters.
- supporting `presentation.effect-player` · JK2SP × 5, JK3SP × 5 · `CPrimitiveTemplate::ParseFloat`, `call@1`, `scanStrings`. Float and vector token scans feed template numeric ranges without selecting a requested effect.
- new `presentation.effect-tail` · JK2SP × 5, JK3SP × 5 · `CPrimitiveTemplate::ParseLength`, `CPrimitiveTemplate::ParseLengthFlags`, `CPrimitiveTemplate::ParseLengthStart`. Parse length endpoints and interpolation controls consumed by tail updates.
- supporting `presentation.effect-player` · JK2SP × 4, JK3SP × 4 · `CPrimitiveTemplate::ParseModels`, `CPrimitiveTemplate::ParsePlayFxStrings`, `CPrimitiveTemplate::ParseShaders`, `ParseFX`. Resolve effect, model and shader dependencies before CFxScheduler builds an instance.
- new `presentation.effect-cylinder` · JK2SP × 5, JK3SP × 5 · `CPrimitiveTemplate::ParseSize2`, `CPrimitiveTemplate::ParseSize2Flags`, `CPrimitiveTemplate::ParseSize2Start`. Parse second-radius interpolation separately from particle size.
- supporting `presentation.effect-sound` · JK2SP × 1, JK3SP × 1 · `CPrimitiveTemplate::ParseSounds`. Register sound handles declared by the sound primitive before playback.
- new `presentation.effect-lifetime` · JK2SP × 6, JK3SP × 6 · `FX_ActiveFx`, `FX_FreeMember`, `FX_Stop`. Allocate, advance or free active effect slots and reset the transient pool on stop.
- new `presentation.effect-bezier` · JK2SP × 1, JK3SP × 1 · `FX_AddBezier`. FX_AddBezier supplies control data to the curved beam updater.
- new `presentation.effect-cylinder` · JK2SP × 1, JK3SP × 1 · `FX_AddCylinder`. FX_AddCylinder builds the two-radius primitive consumed by CCylinder.
- new `presentation.effect-electricity` · JK2SP × 1, JK3SP × 1 · `FX_AddElectricity`. FX_AddElectricity supplies endpoints and chaos to the electrical beam.
- new `presentation.effect-emission` · JK2SP × 1, JK3SP × 1 · `FX_AddEmitter`. FX_AddEmitter initializes child spawning and motion state.
- new `presentation.effect-flash` · JK2SP × 1, JK3SP × 1 · `FX_AddFlash`. FX_AddFlash initializes camera-relative flash presentation.
- new `presentation.effect-light` · JK2SP × 1, JK3SP × 1 · `FX_AddLight`. FX_AddLight supplies world light lifetime and color envelope.
- new `presentation.effect-line` · JK2SP × 4, JK3SP × 3 · `FX_AddLine@1`, `FX_AddLine@2`, `FX_AddLine@3`, `FX_AddLine@4`. Line constructors feed the two-point CLine primitive.
- new `presentation.effect-oriented-particle` · JK2SP × 1, JK3SP × 1 · `FX_AddOrientedParticle`. FX_AddOrientedParticle initializes orientation from a supplied normal.
- supporting `presentation.effect-player` · JK2SP × 4, JK3SP × 3 · `FX_AddParticle`, `FX_AddParticle@2`, `FX_AddSprite@2`. Particle and sprite factories populate point, velocity and material data before activation.
- new `presentation.effect-polygon` · JK2SP × 1, JK3SP × 1 · `FX_AddPoly`. Construct polygon vertices for native scene submission.
- new `presentation.effect-oriented-particle` · JK2SP × 1, JK3SP × 1 · `FX_AddQuad`. FX_AddQuad forwards its normal and radius to FX_AddOrientedParticle.
- new `presentation.effect-tail` · JK2SP × 2, JK3SP × 1 · `FX_AddTail`, `FX_AddTail@1`, `FX_AddTail@2`. Tail constructors supply start, length and motion parameters.
- new `presentation.hud-menu-data` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_LoadHud_f`. Reload the HUD menu after a local request.
- new `presentation.campaign-binocular-toggle` · JK2SP × 1, JK3SP × 1 · `CG_ToggleBinoculars`. Reject player binocular toggling during cameras and resolve previous zoom.
- new `presentation.script-input-lock` · JK2SP × 1, JK3SP × 1 · `Lock_Disable`. Release the local player lock used by scripted input suppression.
- supporting `presentation.credits` · JK2SP × 15, JK3SP × 15 · `CG_Credits_Init`, `IsEmpty`, `operator =`. Parse campaign credit cards and names, sort surnames, measure wrapped strings and advance visible cards while credits run.
- supporting `presentation.datapad` · JK2SP × 1, JK3SP × 1 · `CG_ClearDataPadCvars`. Clear retained datapad cvars when closing a page.
- new `presentation.campaign-ammo-warning` · JK2SP × 1, JK3SP × 1 · `CG_DrawAmmoWarning`. Show the warning for the current campaign ammo threshold if the warning setting permits it.
- new `presentation.zoom-mask` · JK2SP × 1, JK3SP × 1 · `CG_DrawBinocularNumbers`. Compute numeric markings for the binocular display independently of item ownership.
- supporting `presentation.credits` · JK2SP × 1, JK3SP × 1 · `CG_DrawCredits`. Hand off to the credits renderer while credits are active.
- new `presentation.campaign-result` · JK2SP × 1, JK3SP × 1 · `CG_DrawIntermission`. Show the campaign scoreboard on intermission instead of normal HUD drawing.
- new `presentation.pickup-notice` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_DrawPickupItem`. Show the recently acquired item during its pickup notification interval.
- new `presentation.campaign-rocket-lock` · JK2SP × 3, JK3SP × 3 · `CG_DrawRocketLocking`, `CG_RunRocketLocking`, `CG_ScanForRocketLock`. Collect the campaign rocket target and dwell, then draw the acquisition sequence without network lock state.
- new `presentation.talk-indicator` · JK2SP × 1 · `CG_DrawTalk`. Display the dialogue portrait when the current conversational text deadline is active.
- new `presentation.match-clock` · JK2SP × 1, JK3SP × 1 · `CG_DrawTimer`. Display elapsed match time relative to level start.
- supporting `presentation.view-selection` · JK2SP × 1, JK3SP × 1 · `CG_RenderingFromMiscCamera`. Identify the active miscellaneous camera through the campaign view entity before drawing the player HUD.
- new `presentation.target-beam` · JK2SP × 1, JK3SP × 1 · `CG_DrawTargetBeam`. Copy and modify the beam primitive using the target endpoints before playback.
- supporting `presentation.ambient-sets` · JK2SP × 1, JK3SP × 1 · `CG_AddLocalSet`. Add the selected ambient sound set at interpolated entity position.
- new `presentation.transport-shell` · JK2SP × 1, JK3SP × 1 · `CG_AddRefEntWithTransportEffect`. Add the conditional pulsating overlay after submitting the base actor or object.
- excluded · JK2SP × 1, JK3SP × 1 · `CG_CalcEntityLerpPositions@2`. Inactive #else implementation of CG_CalcEntityLerpPositions. The #if 1 implementation supplies the actual pose.
- new `presentation.cloud-layer` · JK2SP × 1, JK3SP × 1 · `CG_Clouds`. Render the campaign cloud entity using its configured shader and origin.
- new `presentation.entity-light` · JK2SP × 1, JK3SP × 1 · `CG_DLightThink`. Update dynamic light intensity from the active entity pattern and frame.
- new `presentation.continuous-effects` · JK2SP × 1, JK3SP × 1 · `CG_EntityEffects`. Submit continuous entity lighting and audio alongside ordinary model drawing.
- new `presentation.campaign-item-pose` · JK2SP × 1, JK3SP × 1 · `CG_Item`. Render campaign pickup transforms and item models. MP simple-item rebuilding is a separate outcome.
- new `presentation.matrix-trail` · JK2SP × 1, JK3SP × 1 · `CG_MatrixEffect`. Derive a time-based action trail from the supplied start timestamp and entity pose.
- supporting `mission.roff` · JK2SP × 1, JK3SP × 1 · `CG_ROFF_NotetrackCallback`. Parse client notetrack commands and offsets for the current ROFF path.
- new `presentation.speaker-origin` · JK2SP × 1, JK3SP × 1 · `CG_SetEntitySoundPosition`. Place spatial audio at interpolated origin or brush center separately from MP sound tracking.
- unresolved · JK2SP × 1, JK3SP × 1 · `CG_IsFemale`. Gender decoding helper found but no direct SP cgame event caller verified.
- unresolved · JK2SP × 1, JK3SP × 1 · `CG_PlaceString`. SP place-string formatting has no established ranked client consumer.
- excluded · JK2SP × 1, JK3SP × 1 · `CG_UseForce`. CG_UseForce has no executable body in either SP source.
- supporting `presentation.inventory-command` · JK2SP × 1, JK3SP × 1 · `UseItem`. Route campaign inventory activation by selected item identity.
- supporting `presentation.datapad` · JK2SP × 2, JK3SP × 2 · `CG_DrawDataPadObjectives`, `MissionInformation_Draw`, `MissionPrint_Line`, `ObjectivePrint_Line`. Wrap and draw the active objective descriptions in the campaign objective page.
- new `presentation.effect-light` · JK2SP × 1, JK3SP × 1 · `CG_AddLocalLight`. Maintain the local light contribution for the effect interval.
- unresolved · JK2SP × 1, JK3SP × 1 · `CG_AddTeleporterEffect`. A teleporter fade renderer is present but no active SP teleport effect creation and dispatch pair was verified.
- supporting `presentation.ambient-sets` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_AS_Register`. Register authored ambient sound sets before client playback.
- supporting `presentation.datapad` · JK2SP × 6, JK3SP × 6 · `CG_DPNextForcePower_f`, `CG_DPPrevInventory_f`, `ForcePowerDataPad_Valid`. Validate known powers and traverse or show inventory and Force entries on datapad pages.
- excluded · JK2SP × 5, JK3MP × 1, JK3SP × 5 · `CG_DebugBoxLines`, `CG_DrawEdge`, `CG_DrawRadius`. AI navigation debugging draws nodes, danger ratings, hulls and edges on request without influencing AI or normal HUD.
- new `presentation.inventory-strip` · JK2SP × 1, JK3SP × 1 · `CG_DrawInventorySelect`. Render the selected campaign inventory icon and neighbors while the selection remains visible.
- supporting `presentation.view-selection` · JK2SP × 1, JK3SP × 2 · `CG_GetCameraAng`, `CG_GetCameraPos`. Return camera origin or angles from the cinematic view when active, otherwise from the current refdef.
- supporting `presentation.loading` · JK2SP × 1, JK3SP × 1 · `CG_LoadingString`. Update loading status before repainting the client screen.
- new `presentation.campaign-model-media` · JK2SP × 4, JK3SP × 4 · `CG_RegisterClientModelname`, `CG_RegisterClientModels`, `CG_RegisterClientRenderInfo`, `CG_RegisterClientSkin`. Register head, body, skin and client render information for single-player campaign characters.
- new `presentation.client-reset` · JK2SP × 1, JK3SP × 1 · `CG_RegisterCvars`. Register SP cvars during client initialization. The update path only refreshes values.
- unresolved · JK2SP × 1 · `CG_RegisterHeadSkin`. Outcast head skin helper lacks an active caller in campaign model registration.
- excluded · JK2SP × 5, JK3SP × 5 · `CG_ResizeG2`, `CG_ResizeG2Bone`, `CG_ResizeG2TempBone`. Ghoul2 storage resize callbacks adapt model, bolt, bone and surface container sizes without choosing animation state.
- new `presentation.inventory-strip` · JK2SP × 1, JK3SP × 1 · `FindInventoryItemTag`. Resolve the campaign inventory tag to the loaded item before drawing its icon.
- supporting `force.selector-cycle` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_NoUseableForce`, `ForcePower_Valid`. Check known and selectable power identities before cycling the current power.
- supporting `presentation.selector-timing` · JK2SP × 2, JK3SP × 2 · `SetForcePowerTime`, `SetInventoryTime`. Shift competing Force, weapon and inventory selector deadlines when opening another selector.
- new `presentation.animation-cues` · JK2SP × 6, JK3MP × 5, JK3SP × 5 · `CGG2_AnimEvents`, `CG_ParseAnimationSndFile`, `ValidAnimFileIndex`. Bind frame events or sound tables by animation set and play cues as the animation crosses authored frames. Separate from movement cadence.
- new `presentation.speech-head-bob` · JK2SP × 1, JK3SP × 1 · `CG_AddHeadBob`. Vary speaking head movement from voice activity while maintaining look angles.
- supporting `player.look` · JK2SP × 1, JK3SP × 1 · `CG_CheckLookTarget`. Validate the look target before deriving head angles.
- new `presentation.actor-shock` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_ForceElectrocution`. Sample candidate skeleton bolts for visible electric arcs over a shocked actor, outside cast targeting.
- new `presentation.actor-face` · JK2SP × 4, JK3MP × 3, JK3SP × 3 · `CG_G2PlayerHeadAnims`, `CG_G2SetHeadAnim`, `CG_G2SetHeadBlink`, `CG_PlayerHeadExtension`. Select talking, blink or death face animation from voice volume and actor condition. Legacy head extensions can switch skins.
- supporting `npc.stealth` · JK2SP × 1, JK3SP × 1 · `CG_GetPlayerLightLevel`. Sample rendered lighting at the actor and publish the light level used by campaign stealth calculations.
- new `presentation.tag-placement` · JK2SP × 1, JK3SP × 1 · `CG_GetTagWorldPosition`. Transform animated model tag into world space before attaching another object.
- new `presentation.campaign-model-media` · JK2SP × 1, JK3SP × 1 · `CG_NewClientinfo`. Read campaign client config information and apply the actor presentation fields without MP userinfo policy.
- excluded · JK2SP × 1, JK3SP × 1 · `CG_PlayerPowerups`. Campaign CG_PlayerPowerups returns with no effect work. The active powerup shader paths are elsewhere.
- supporting `presentation.custom-sound` · JK2SP × 4, JK3MP × 1, JK3SP × 4 · `CG_LoadCISounds`, `CG_RegisterNPCCustomSounds`, `GetCustomSound_VariantCapped`. Resolve model-specific voice and NPC sound variants and play a registered fallback when required.
- excluded · JK2SP × 1, JK3MP × 1 · `CG_RegisterNPCEffects`, `CG_RegisterVehicleAssets`. Registration placeholders do not select media. NPC team switch has no effects and vehicle routine is empty.
- unresolved · JK2SP × 1 · `CG_TrailItem`. The Outcast SP trailing item renderer has no verified campaign caller. A flag carrier cannot be inferred.
- new `presentation.campaign-ammo-warning` · JK2SP × 1, JK3SP × 1 · `CG_CheckAmmo`. Update campaign ammunition warning state and start the warning cue only on a threshold change.
- new `presentation.campaign-result` · JK2SP × 2, JK3SP × 2 · `CG_DrawScoreboard`, `CG_MissionFailed`. Present the campaign scoreboard or mission failed message depending on intermission outcome.
- excluded · JK2SP × 1, JK3SP × 1 · `ScoreBoardReset`. ScoreBoardReset has no executable statements.
- new `presentation.center-print` · JK2SP × 1, JK3MP × 2, JK3SP × 1 · `CG_CenterPrintSE_f`, `CG_CenterPrint_f`. Translate a server-issued center message and set the central string.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_ClientLevelShot_f`. Level-shot mode is requested explicitly for capture, outside ordinary match presentation.
- excluded · JK2SP × 1, JK3SP × 1 · `CG_LCARSText_f`. CG_LCARSText_f only prints a developer notice and its argument.
- new `presentation.server-print` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CG_Print_f`. Forward server-provided printable feedback to the player console.
- new `presentation.scroll-text` · JK2SP × 1, JK3SP × 1 · `CG_ScrollText_f`. Start a scripted scrolling text message from the server argument.
- supporting `mission.captions` · JK2SP × 1, JK3SP × 1 · `CG_CaptionTextStop`. End the current subtitle by clearing its deadline.
- new `presentation.center-print` · JK2SP × 2, JK3SP × 2 · `CG_CenterPrint`, `CG_DrawCenterString`. Set and draw a campaign center message within its lifetime.
- supporting `presentation.proportional-text` · JK2SP × 1, JK3SP × 1 · `CG_DisplayBoxedText`. Measure and break boxed text to fit the target rectangle.
- new `presentation.scroll-text` · JK2SP × 2, JK3SP × 2 · `CG_DrawScrollText`, `CG_ScrollText`. Resolve localized scrolling text, wrap lines and advance their vertical offset with elapsed time.
- supporting `weapon.ricochet-fx` · JK2SP × 1, JK3SP × 1 · `CG_BounceEffect`. Select a visual or sound response to a bouncing projectile.
- unresolved · JK2SP × 1, JK3SP × 1 · `CG_ChangeWeapon`. No verified cgame caller for the SP CG_ChangeWeapon helper. Active numbered and next or previous commands are separate.
- supporting `presentation.datapad` · JK2SP × 3, JK3SP × 2 · `CG_DPNextWeapon_f`, `CG_DPPrevWeapon_f`, `CG_DrawDataPadIconBackground`. Traverse owned weapon entries or draw the datapad selection backdrop.
- new `presentation.stick-sound` · JK2SP × 1, JK3SP × 1 · `CG_MissileStick`. Select attachment audio by missile weapon type independently of movement of its support.
- new `presentation.locked-weapon-voice` · JK2SP × 1, JK3SP × 1 · `CG_PlayerLockedWeaponSpeech`. Debounce the spoken rejection of a weapon change when the script owns the current weapon.
- new `vehicle.walker-weapon-switch` · JK2SP × 1, JK3SP × 1 · `CG_ToggleATSTWeapon`. Alternate the player-controlled walker between main and side weapon.
- supporting `presentation.selector-timing` · JK2SP × 1, JK3SP × 1 · `SetWeaponSelectTime`. Reset overlapping selector display intervals when opening the weapon strip.
- supporting `presentation.siege` · JK3MP × 3 · `CG_SiegeBriefing_f`, `CG_SiegeCompleteCvarUpdate_f`, `CG_SiegeCvarUpdate_f`. Request briefing or objective and completion cvar refresh for Siege.
- supporting `presentation.cvar-reactions` · JK3MP × 4 · `CG_ForceModelChange`, `CG_RegisterCvars`, `CG_SVRunningChange`, `CG_TeamOverlayChange`. Bind client cvars and respond to local server, team overlay and forced model changes.
- new `presentation.chat-stack` · JK3MP × 5 · `BG_IsWhiteSpace`, `CG_ChatBox_ArrayInsert`, `CG_ChatBox_StrInsert`. Wrap and insert incoming chat lines and display the active entries with time ordering.
- new `presentation.vehicle-brackets` · JK3MP × 4 · `CG_BracketEntity`, `CG_CheckTargetVehicle`, `CG_DottedLine`, `CG_DrawBracketedEntities`. Validate target vehicle, project its screen position and draw target brackets or dotted lead line.
- supporting `presentation.reticle` · JK3MP × 2 · `CG_CalcEWebMuzzlePoint`, `CG_CalcVehicleMuzzlePoint`. Resolve an E-Web or vehicle muzzle origin before projecting crosshair from a mounted weapon.
- new `presentation.screen-tint` · JK3MP × 1, JK3SP × 1 · `CG_Draw2DScreenTints`. Blend full-screen status colors from active character or environment effects.
- excluded · JK3MP × 1 · `CG_DrawAmmoWarning`. The Academy MP CG_DrawAmmoWarning body is disabled by #if 0.
- new `presentation.cloak-fuel` · JK3MP × 1 · `CG_DrawCloakFuel`. Display remaining cloak charge as a conditional HUD bar.
- new `presentation.action-timer` · JK3MP × 1 · `CG_DrawGenericTimerBar`. Draw the current timed action fraction using the duration supplied with the local timing event.
- new `presentation.hack-progress` · JK3MP × 1 · `CG_DrawHaqrBar`. Show the hack progress bar using current hacking state near the crosshair.
- supporting `presentation.actor-health-bars` · JK3MP × 1, JK3SP × 3 · `CG_AddHealthBarEnt`, `CG_DrawHealthBar`, `CG_DrawHealthBarRough`, `CG_DrawHealthBars`. Project tracked health into screen space and draw fractional health bars at the selected point.
- new `presentation.jetpack-fuel` · JK3MP × 1 · `CG_DrawJetpackFuel`. Draw remaining jetpack fuel while the corresponding bar is needed.
- new `presentation.radar` · JK3MP × 1 · `CG_DrawRadar`. Project collected client radar entities relative to local view and radar range.
- supporting `presentation.siege` · JK3MP × 4 · `CG_DrawSiegeHUDItem`, `CG_DrawSiegeInfo`, `CG_DrawSiegeMessage`, `CG_DrawSiegeMessageNonMenu`. Draw Siege-specific state, item indicators and objective messages using the menu or fallback path.
- supporting `presentation.vehicle-gauges` · JK3MP × 9, JK3SP × 7 · `CG_DrawTauntaunHud`, `CG_DrawVehicleDamage`, `CG_DrawVehicleTurboRecharge`. Draw mount-specific condition, speed, turbo, shields and alternate ammunition or vehicle damage panels.
- supporting `presentation.view-selection` · JK3MP × 2 · `CG_InATST`, `CG_InFighter`. Identify occupied AT-ST or fighter in Academy view selection.
- unresolved · JK3MP × 1 · `CG_LerpCrosshairPos`. Academy MP crosshair interpolation helper has no verified caller. Do not equate it with projection.
- excluded · JK3MP × 1 · `UI_ParseAnimationFile`. UI_ParseAnimationFile is a direct client linkage adapter to BG_ParseAnimationFile with no independent animation selection.
- new `presentation.vehicle-brackets` · JK3MP × 1 · `CG_AddBracketedEnt`. Enqueue eligible entities up to the per-frame bracket list capacity.
- new `presentation.radar` · JK3MP × 1 · `CG_AddRadarEnt`. Gather eligible radar entities for the HUD radar projection.
- unresolved · JK3MP × 1 · `CG_CreateDistortionTrailPart`. Academy MP distortion trail builder checks render-to-texture but no active spawn path was established.
- new `presentation.disintegration` · JK3MP × 1 · `CG_Disintegration`. Apply timed disintegration state to rendering separately from death and entity removal.
- supporting `presentation.effect-player` · JK3MP × 1 · `CG_FX`. Check the next effect deadline and request the configured effect at the entity pose.
- supporting `presentation.brush-sound-stage` · JK3MP × 2 · `CG_PlayDoorLoopSound`, `CG_PlayDoorSound`. Select looped or one-shot door sounds from the brush-model sound set and phase.
- supporting `presentation.moving-loops` · JK3MP × 4 · `CG_S_AddLoopingSound`, `CG_S_AddRealLoopingSound`, `CG_S_StopLoopingSound`, `CG_S_UpdateLoopingSounds`. Track live looping emitters, including real loops, and stop stale sounds by entity.
- new `presentation.vehicle-fire` · JK3MP × 2 · `CG_CalcVehMuzzle`, `CG_VehMuzzleFireFX`. Resolve the correct vehicle muzzle and submit the fire cue on a weapon event.
- supporting `presentation.impact` · JK3MP × 1 · `CG_G2MarkEvent`. Process the animated target mark event using skeletal coordinates.
- supporting `presentation.siege` · JK3MP × 1 · `CG_GetStringForVoiceSound`. Resolve the localized Siege voice phrase matching a custom sound.
- new `presentation.action-timer` · JK3MP × 1 · `CG_LocalTimingBar`. Set the local progress bar start, duration and display color.
- supporting `presentation.custom-sound` · JK3MP × 1 · `CG_TryPlayCustomSound`. Start an available Academy custom sound on the requested channel.
- supporting `presentation.automap` · JK3MP × 1 · `CG_AutomapInput`. Apply automap input to the client map view.
- supporting `presentation.screen-effects` · JK3MP × 1 · `CG_FX_CameraShake`. Forward camera shake magnitude, distance and lifetime from shared client memory to the view.
- supporting `presentation.localized-token` · JK3MP × 1 · `CG_GetLocationString`. Translate a location configstring when a localized token is supplied.
- excluded · JK3MP × 1 · `CG_IncomingConsoleCommand`. Incoming command inspection is disabled under #if 0, with no active policy in the fallback.
- new `presentation.map-change` · JK3MP × 1 · `CG_MapChange`. Set pending map transition presentation when the server reports a map change.
- supporting `presentation.static-visibility` · JK3MP × 2, JK3SP × 2 · `CG_CreateMiscEnts`, `CG_MiscEnt`, `CG_TransitionPermanent`. Transfer permanent and miscellaneous entities into the render list independently of server snapshots.
- supporting `presentation.siege` · JK3MP × 2 · `CG_ParseSiegeState`, `CG_SiegeCountCvars`. Parse Siege state and update class count cvars read by the Siege menu.
- new `presentation.weather-command` · JK3MP × 1 · `CG_ParseWeatherEffect`. Pass a configured weather command to renderer world effects after removing its protocol prefix.
- new `presentation.client-ragdoll` · JK3MP × 1 · `CG_RagCallback`. Process the engine ragdoll callback in the Academy client.
- new `presentation.display-input` · JK3MP × 1 · `_CG_MouseEvent`. Move the shared menu cursor and forward mouse deltas to the current display context.
- new `presentation.client-notetrack` · JK3MP × 1 · `_CG_ROFF_NotetrackCallback`. Decode the Academy MP shared buffer before forwarding to CG_ROFF_NotetrackCallback.
- supporting `presentation.impact` · JK3MP × 1, JK3SP × 1 · `CG_AddGhoul2Mark`. Bind a transient Ghoul2 mark to animated geometry on impact.
- new `presentation.third-person-alpha` · JK3MP × 1 · `CG_CheckThirdPersonAlpha`. Adjust the local character or vehicle transparency when it obstructs third-person viewing.
- new `presentation.jetpack-model` · JK3MP × 2 · `CG_CleanJetpackGhoul2`, `CG_InitJetpackGhoul2`. Attach jetpack meshes when configured and free Ghoul2 resources when the equipment is removed.
- new `presentation.npc-client-lifetime` · JK3MP × 2 · `CG_CreateNPCClient`, `CG_DestroyNPCClient`. Allocate Academy NPC client data on presentation and free the separate structure on teardown.
- new `presentation.surface-debris` · JK3MP × 2 · `CG_CreateSurfaceDebris`, `CG_CreateSurfaceSmoke`. Spawn debris and smoke when detachable vehicle surfaces are destroyed, independently of component health.
- supporting `saber.blade` · JK3MP × 3, JK3SP × 3 · `CG_AddSaberBladeGo`, `CG_DoSaberLight`, `CG_InitG2SaberData`, `CG_RGBForSaberColor`. Initialize hilt bolt data, color blades and combine light contribution from active blade positions.
- excluded · JK3MP × 5 · `CG_DrawNoForceSphere`, `CG_PlayerFloatSpriteRGBA`, `CG_VehicleHeatEffect`. No runtime activation. Academy MP places these alternate sphere, body, sprite, trail or heat helpers under #if 0.
- new `presentation.animated-prop` · JK3MP × 2 · `CG_G2AnimEntModelLoad`, `CG_G2Animated`. Bind configstring models to animated nonplayer entities and update visible skeletal pose from entity state.
- supporting `saber.damage-fx` · JK3MP × 2, JK3SP × 1 · `CG_G2SaberEffects`, `CG_SaberCompWork`, `CG_SaberDoWeaponHitMarks`. Correlate saber hits with target traces and weapon marks for visual contact without deciding server damage.
- new `presentation.server-bone-pose` · JK3MP × 1 · `CG_G2ServerBoneAngles`. Apply server-specified bone angle overrides to the client model independently of ordinary gait.
- supporting `npc.animation-library` · JK3MP × 1 · `CG_G2SkelForModel`. Resolve the Ghoul2 animation set by GLA path before applying entity events.
- unresolved · JK3MP × 2 · `CG_InRoll`, `CG_InRollAnim`. The Academy MP client roll predicates have no verified direct caller. The shared movement roll check is separate.
- new `presentation.actor-radius` · JK3MP × 1 · `CG_RadiusForCent`. Select an actor culling radius from NPC class and vehicle geometry for scene submission.
- new `presentation.client-ragdoll` · JK3MP × 3 · `CG_RagAnimForPositioning`, `CG_RagDoll`, `CG_Rag_Trace`. Choose a starting animation and trace geometry before enabling client-side Ghoul2 ragdoll simulation.
- excluded · JK3MP × 1 · `CG_TempTestFunction`. CG_TempTestFunction and its invocation require disabled _RAG_BOLT_TESTING.
- new `presentation.vehicle-droid` · JK3MP × 1 · `CG_VehicleAttachDroidUnit`. Position the attached droid using the vehicle mount transform.
- new `presentation.vehicle-fx` · JK3MP × 1, JK3SP × 1 · `CG_BoltedEffects`, `CG_VehicleEffects`. Choose attached vehicle damage or exhaust cues using current vehicle state rather than HUD health.
- new `presentation.vehicle-shield` · JK3MP × 1 · `CG_VehicleShouldDrawShields`. Determine whether vehicle shield feedback is still due and visible before drawing it.
- supporting `presentation.siege` · JK3MP × 10 · `CG_InitSiegeMode`, `CG_SiegeBriefingDisplay`, `CG_SiegeObjectiveCompleted`. Initialize Siege assets and team objective text and update progress, briefing data and timer cvars.
- supporting `network.siege-teammate-stats` · JK3MP × 2 · `CG_ParseSiegeExtendedData`, `CG_ParseSiegeExtendedDataEntry`. Decode extended health and ammo records supplied for Siege teammates.
- supporting `presentation.siege` · JK3MP × 1 · `CG_SiegeRoundOver`. Apply Academy Siege outcome to the round summary and feedback.
- supporting `presentation.siege` · JK3MP × 2 · `CG_GetClassCount`, `CG_GetTeamNonScoreCount`. Count teammates, desired team and Siege class occupancy for class selection.
- new `presentation.corpse-pose` · JK3MP × 1 · `CG_BodyQueueCopy`. Copy skeletal state from the active actor to the body queue for corpse rendering.
- supporting `presentation.custom-sound` · JK3MP × 5 · `CG_HandleNPCSounds`, `CG_RegisterCustomSounds`, `SetCustomSoundForType`. Resolve NPC voice set indexes and register named sound variants on demand.
- supporting `presentation.moving-loops` · JK3MP × 1 · `CG_KillLoopSounds_f`. Stop specified entity loops on server request.
- new `presentation.force-rank-event` · JK3MP × 1 · `CG_NewForceRank_f`. Handle a server Force rank change and its optional team or menu request.
- supporting `presentation.siege` · JK3MP × 3 · `CG_SiegeBriefingDisplay_f`, `CG_SiegeClassSelect_f`, `CG_SiegeProfileMenu_f`. Display Siege briefing or open a requested profile or class selection screen.
- new `presentation.duel-opponent` · JK3MP × 1 · `SetDuelistHealthsFromConfigString`. Read duelist health values from replicated configstrings before drawing the duel panel.
- supporting `systems.entity-parser` · JK3MP × 10 · `CG_AddSpawnVarToken`, `CG_SpawnFloat`, `spawncmp`. Decode client entity key and value pairs into typed spawn fields and locate client spawn callbacks.
- excluded · JK3MP × 2 · `CG_NewString`, `vtos`. Disabled client string copy and debug vector formatting do not apply spawn values.
- supporting `presentation.static-visibility` · JK3MP × 1 · `SP_misc_model_static`. Register static model entities using their authored client transforms.
- supporting `presentation.sky-portal` · JK3MP × 2 · `SP_misc_skyportal`, `SP_misc_skyportal_orient`. Parse portal origin and orientation used to render the secondary sky view.
- new `presentation.weather-command` · JK3MP × 1 · `SP_misc_weather_zone`. Register a weather volume with the world-effect renderer.
- new `presentation.client-world` · JK3MP × 1 · `SP_worldspawn`. Validate worldspawn order and apply client-visible level defaults before subsequent entity spawns.
- supporting `systems.client-frame` · JK3MP × 3 · `CGSyscall_CM_TempModel`, `CGSyscall_CM_Trace`, `CGSyscall_CM_TransformedTrace`. Imported trace dispatch selects capsule versus box proxies and transformed queries. Collision policy and movement remain with the requesting client.
- supporting `presentation.effect-player` · JK3MP × 1 · `CGSyscall_FX_PlayEffectID`. CGSyscall_FX_PlayEffectID routes portal calls separately when isPortal is set.
- excluded · JK3MP × 1, JK3SP × 3 · `cgi_CM_RegisterTerrain`, `cgi_RE_InitRendererTerrain`, `cgi_RMG_Init`, `trap_WE_AddWeatherZone`. Terrain, RMG and weather region imports request engine initialization. No authored weather choice here.
- supporting `presentation.automap` · JK3MP × 2 · `CG_AddRadarAutomapEnts`, `CG_AddRefentForAutoMap`. Add map and radar entities for the separate automap view.
- new `presentation.mounted-camera` · JK3MP × 2 · `CG_CheckPassengerTurretView`, `CG_EmplacedView`. Apply MP passenger turret eye placement or constrain emplaced yaw. Independent from the campaign private gun view.
- supporting `presentation.static-visibility` · JK3MP × 2 · `CG_CullPoint`, `CG_CullPointAndRadius`. Reject point or sphere outside the active view frustum.
- unresolved · JK3MP × 1 · `CG_GetVehicleCamPos`. The vehicle camera origin accessor copies the refdef eye but has no verified consumer. Fighter positioning is independent.
- new `presentation.fighter-camera` · JK3MP × 1 · `CG_OffsetFighterView`. Compute fighter chase offset and provide current camera origin to vehicle presentation.
- new `presentation.action-camera` · JK3MP × 1 · `CG_ThirdPersonActionCam`. Try the Academy third-person action framing before falling back to ordinary chase positioning.
- new `presentation.vehicle-impact` · JK3MP × 1, JK3SP × 1 · `CG_VehicleWeaponImpact`. Choose the mounted projectile impact effect from the originating vehicle weapon data.
- new `presentation.concussion-beam` · JK3MP × 1 · `FX_ConcAltShot`. Draw the Academy concussion alternate trace between its shot endpoints.
- supporting `weapon.terminal-fx` · JK3MP × 2 · `FX_ConcussionHitPlayer`, `FX_ConcussionHitWall`. Select Academy concussion impact cue by hit type.
- supporting `presentation.bolt-flight` · JK3MP × 1 · `FX_ConcussionProjectileThink`. Present Academy concussion projectile travel separately from the instant alternate beam.
- new `presentation.repeater-distortion` · JK3MP × 1 · `CG_DistortionOrb`. Submit an alternate projectile distortion orb only under render-to-texture FX.
- supporting `weapon.terminal-fx` · JK3SP × 3 · `FX_ConcAltMiss`, `FX_ConcHitPlayer`, `FX_ConcHitWall`. Resolve Academy concussion misses, wall and actor impact feedback.
- new `presentation.concussion-beam` · JK3SP × 1 · `FX_ConcAltShot`. Present the alternate concussion trace along the resolved shot segments.
- supporting `presentation.bolt-flight` · JK3SP × 1 · `FX_ConcProjectileThink`. Align the traveling Academy concussion projectile effect.
- new `presentation.kothos-beam` · JK3SP × 1 · `FX_KothosBeam`. The hand-specific Kothos event displays a beam between linked actors separately from healing.
- supporting `presentation.bolt-flight` · JK3SP × 1 · `FX_NoghriShotProjectileThink`. Orient Noghri shot media along the moving projectile.
- supporting `weapon.terminal-fx` · JK3SP × 2 · `FX_NoghriShotWeaponHitPlayer`, `FX_NoghriShotWeaponHitWall`. Select Noghri impact feedback by hit type.
- supporting `presentation.bolt-flight` · JK3SP × 1 · `FX_TuskenShotProjectileThink`. Present the moving Tusken rifle projectile.
- supporting `weapon.terminal-fx` · JK3SP × 2 · `FX_TuskenShotWeaponHitPlayer`, `FX_TuskenShotWeaponHitWall`. Present Tusken rifle wall and character hit cues.
- new `presentation.effect-loop` · JK3SP × 3 · `CFxScheduler::AddLoopedEffects`, `CFxScheduler::ScheduleLoopedEffect`, `CFxScheduler::StopEffect`. Match a repeating effect by identifier and attachment, replay on its deadline and cancel on request, separately from restoring a save.
- supporting `presentation.looped-fx-restore` · JK3SP × 6 · `CFxScheduler::FX_CopeWithAnyLoadedSaveGames`, `FX_CopeWithAnyLoadedSaveGames`, `sg_import`. Save and recover effect identity, bolt and next-play time before restoring the looping scheduler.
- unresolved · JK3SP × 1 · `CPrimitiveTemplate::ParseWindModifier`. ParseWindModifier stores a range in the Academy template. Verify whether an active emitter or motion routine reads that range before assigning wind response.
- new `presentation.campaign-active-powers` · JK3SP × 1 · `CG_DrawActivePowers`. Render Academy campaign power icons from the current actor state independently of MP spectating.
- supporting `presentation.emplaced-health` · JK3SP × 3 · `CG_DrawCustomHealthHud`, `CG_DrawItemHealth`, `CG_DrawPanelTurretHud`. Select Academy custom gun or turret HUD and draw current versus maximum health.
- excluded · JK3SP × 1 · `CG_DrawIconBackground`. The Academy SP CG_Draw2D call to CG_DrawIconBackground is commented out. Active weapon and Force selectors have separate consumers.
- new `presentation.use-hint` · JK3SP × 1 · `CG_UseIcon`. Display a use indicator only when CanUseInfrontOf reports an interactable entity.
- supporting `presentation.effect-player` · JK3SP × 6 · `CG_PlayEffect`, `CG_PlayEffectIDBolted`, `CG_PlayEffectOnEnt`. Forward named, indexed, entity or bolt-bound playback to the active effect scheduler.
- supporting `presentation.loading` · JK3SP × 6 · `CG_DrawLoadForcePowers`, `CG_DrawLoadWeaponsPrintRow`, `CG_GetLoadScreenInfo`. Read saved loadout information and arrange known powers and weapons into loading screen rows.
- unresolved · JK3SP × 1 · `CG_CreateMiscEntFromGent`. Academy miscellaneous entity construction from a game entity has no verified caller. Check permanent entity transitions separately.
- new `presentation.sight-reveal` · JK3SP × 2 · `CG_AddForceSightShell`, `CG_PlayerCanSeeCent`. Select Force-visible actors and add a reveal shell independently of body model registration.
- new `presentation.breath-puff` · JK3SP × 1 · `CG_BreathPuffs`. Gate visible breath by actor and cooldown before creating the short-lived puff.
- supporting `presentation.landing-fx` · JK3SP × 1 · `CG_LandingEffect`. Select surface-dependent landing effect after a qualifying impact.
- excluded · JK3SP × 1 · `CG_LightningBolt`. The legacy Academy lightning bolt helper is inside #if 0. Other arc renderers remain separate.
- excluded · JK3SP × 1 · `CG_DrawDataPadIconBackground`. The Academy SP datapad background stub submits no draw call.

### Retail first callers

These definitions already had candidate assignments. The findings below confirm only the source consumer or explain why it remains uncertain. They preserve the original comparison axes, implementation state and gameplay evidence.

- mapped `presentation.bolt-flight` · JK2SP × 1, JK3SP × 1 · `FX_BlasterProjectileThink`. The SP weapon loader maps blaster_func to this CG_Missile callback. It orients the traveling effect by velocity, with an Academy EF_USE_ANGLEDELTA override.
- mapped `presentation.bolt-flight` · JK2SP × 1, JK3SP × 1 · `FX_BryarAltProjectileThink`. The bryar_alt_func callback emits count minus one powerup layers before the base shot and scales the initial direction during the first 75 ms. This is flight feedback, independent of charging at the muzzle.
- mapped `presentation.bolt-flight` · JK2SP × 1, JK3SP × 1 · `FX_BryarProjectileThink`. The bryar_func callback registered by g_weaponLoad derives the travel axis from the live projectile, with state trajectory and vertical fallbacks before effect submission.
- mapped `presentation.bolt-flight` · JK2SP × 1, JK3SP × 1 · `CG_Missile`. CG_AddCEntity calls CG_Missile. Its alt_fire branch dispatches the alternate versus ordinary missileTrailFunc before missile lighting. No claim about every observer or charge state.
- mapped `presentation.actor-health-bars` · JK3MP × 1 · `CG_DrawHealthBar`. CG_DrawCrosshair consumes the current target or vehicle maximum health and calls CG_DrawHealthBar for projected health feedback. The registered retail relationship is unresolved.
- mapped `presentation.static-visibility` · JK3MP × 1 · `CG_DrawMiscStaticModels`. CG_DrawActive invokes the miscellaneous static-model pass with optional radius tests and R_InPVS filtering before scene submission. The registered retail relationship is unresolved.
- mapped `presentation.brush-sound-stage` · JK3MP × 1 · `trap_AS_GetBModelSound`. TranslateSyscalls binds AS_GetBModelSound. CG_EntityEvent supplies eventParm and CG_PlayDoorLoopSound supplies CG_BMS_MID. Scope is the stage lookup transport, not stage selection by the trap. The registered retail relationship is unresolved.
- mapped `presentation.ambient-sets` · JK3MP × 1 · `trap_S_UpdateAmbientSet`. TranslateSyscalls binds S_UpdateAmbientSet. The cg_view call supplies CS_AMBIENT_SET and cg.refdef.vieworg. The trap forwards the selected set and listener position. The registered retail relationship is unresolved.
