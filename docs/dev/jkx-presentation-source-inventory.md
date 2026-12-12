# Outcast and JKX client presentation

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| C01 | [`CG_DrawActiveFrame`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1819), [`CG_DrawStats`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1209) | [`idPlayer::DrawHUD`](../../src/game/Player.cpp#L5705), [`DrawClassicHud`](../../src/game/jkx/gamesys/ClassicHud.inl#L213), [`ClassicTicks`](../../src/game/jkx/gamesys/ClassicHud.inl#L38) | The view dispatches HUD drawing. Health, armor and Force values are sampled from gameplay state. The Classic layout supplies screen coordinates and scaled ticks. |
| C02 | [`CG_ScanForCrosshairEntity`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1684), [`CG_DrawCrosshair`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1318) | [`idPlayer::DrawReticle`](../../src/game/jkx/gamesys/Crosshair.inl#L43), [`WorldCoordToScreenCoordFloat`](../../src/game/jkx/gamesys/Crosshair.inl#L17) | The trace produces a world point. Projection converts it to screen coordinates. Target classification supplies color independently. |
| C03 | [`CG_DrawDataPadHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L824), [`CG_DrawDataPadWeaponSelect`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L1453), [`CG_DrawDataPadForceSelect`](../../references/OpenJK/codeJK2/cgame/cg_main.cpp#L3634) | [`HandleDatapadInput`](../../src/game/jkx/gamesys/ClassicDatapad.inl#L148), [`UpdateMissionPage`](../../src/game/jkx/gamesys/ClassicDatapad.inl#L2), [`UpdateDatapadSelection`](../../src/game/jkx/gamesys/ClassicDatapad.inl#L35) | The current and previous commands detect edges. Page and selection indices select content. Mission status lives beyond page dismissal. |
| C04 | [`CG_ToggleLAGoggles`](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp#L145), [`CG_DrawBatteryCharge`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L715) | [`Cmd_UseLightAmpGoggles_f`](../../src/game/gamesys/SysCmds.cpp#L1250), [`idPlayerView::UpdateGogglesBattery`](../../src/game/jkx/gamesys/LightAmpGoggles.inl#L2), [`idPlayerView::PresentGoggles`](../../src/game/jkx/gamesys/LightAmpGoggles.inl#L35) | The command checks ownership. battery_charge is stored in units, goggles_drain_time in ms. A depleted battery stops the view light. HUD drawing is a separate operation. |
| C05 | [`CG_ImpactMark`](../../references/OpenJK/codeJK2/cgame/cg_marks.cpp#L131), [`CG_EntityEvent`](../../references/OpenJK/codeJK2/cgame/cg_event.cpp#L258) | [`idGameLocal::WeaponImpactEffect`](../../src/game/jkx/weapon/WeaponFire.cpp#L496), [`ProjectWeaponMark`](../../src/game/jkx/weapon/WeaponFire.cpp#L455) | Trace position and normal select decal placement. Surface flags and impact effects are evaluated separately. Q4 handles decal lifetime. |

## Limits and verification

The Pit2 top-center meter reuses the vehicle frame as a JKX enhancement. Classic selectors and the datapad have distinct lifetimes. Runtime qualification needs camera transitions, depletion, weapon changes and level changes.

C02. [`CG_WorldCoordToScreenCoordFloat`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1560) receives worldCoord. Both versions use trans for the camera-relative vector. JKX keeps forward for view depth and screen for the output pair. Off-screen values are rejected in JKX. Crosshair.inl shares static material selection with the SDK HUD fallback. The sight trace produces a world point. The render view supplies camera origin, axes and FOV for projection. The request returns early behind the camera. Drawing restores the previous UI viewport. The HUD path keeps cvar registration order.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| CX01 | [`CG_DrawPic`](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp#L64), [`CG_DrawStringExt`](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp#L168) | [`ClassicPic`](../../src/game/jkx/gamesys/ClassicHud.inl#L5), [`ClassicNumber`](../../src/game/jkx/gamesys/ClassicHud.inl#L22) | Native drawing. Material and rectangle are per draw, while resource values are sampled from the player. Retail text metrics are not a Q4 font contract. |
| CX02 | [`CG_DamageFeedback`](../../references/OpenJK/codeJK2/cgame/cg_playerstate.cpp#L117) | [`idPlayerView::AddShieldHit`](../../src/game/jkx/gamesys/ShieldImpact.inl#L3), [`idPlayerView::PresentShieldShell`](../../src/game/jkx/gamesys/ShieldImpact.inl#L37) | Additional JKX feedback. Contact is in world space at hit time, then stored relative to a posed joint. It supplements view damage feedback and does not replace the retail directional decision. |
| CX03 | [`CG_AddTempLight`](../../references/OpenJK/codeJK2/cgame/cg_effects.cpp#L122), [`CG_RunLightStyles`](../../references/OpenJK/codeJK2/cgame/cg_lights.cpp#L57) | [`jkxWeaponPresentation::PresentChargeLight`](../../src/game/jkx/weapon/WeaponPresentation.cpp#L55), [`G_UpdateClassicLights`](../../src/game/ClassicLights.cpp#L788), [`idLight::ReloadMapLight`](../../src/game/Light.cpp#L231) | Distinct ownership. A held charge updates an actor light. Classic flashes and map light reloads do not implement arbitrary light-style sequences. Lighting unchanged in this pass. |
| CX04 | [`CG_AddFragment`](../../references/OpenJK/codeJK2/cgame/cg_localents.cpp#L195), [`CG_Chunks`](../../references/OpenJK/codeJK2/cgame/cg_effects.cpp#L402) | [`idAF::StartFromCurrentPose`](../../src/game/AF.cpp#L1118), [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp#L211) | Partial, for actor remains only. Ragdoll state and detachable surfaces use live native pose data. Debris lifetime is separate from death. |
| CX05 | [`CFxScheduler::RegisterEffect`](../../references/OpenJK/codeJK2/cgame/FxScheduler.cpp#L172), [`CPrimitiveTemplate::ParseFloat`](../../references/OpenJK/codeJK2/cgame/FxTemplate.cpp#L192), [`CParticle::Update`](../../references/OpenJK/codeJK2/cgame/FxPrimitives.cpp#L157), [`FX_AddPrimitive`](../../references/OpenJK/codeJK2/cgame/FxUtil.cpp#L370) | [`rvEffect::Play`](../../src/game/Effect.cpp#L153), [`rvClientEffect::Init`](../../src/game/client/ClientEffect.cpp#L39) | Native effect dispatch. A Q4 effect declaration and active client instance replace the retail scheduler for converted effects. Missing primitive definitions cannot be recovered by dispatch. |
| CX06 | [`SFxHelper::PlaySound`](../../references/OpenJK/codeJK2/cgame/FxSystem.cpp#L105) | [`idSound::Event_Trigger`](../../src/game/Sound.cpp#L142) | Adjacent native service. A triggered world speaker is not equivalent to every effect sound. Channel choice and loop teardown need per-effect review. |
| CX07 | [`CG_DrawInformation`](../../references/OpenJK/codeJK2/cgame/cg_info.cpp#L385), [`CG_Credits_Draw`](../../references/OpenJK/codeJK2/cgame/cg_credits.cpp#L486) | [`DrawClassicHud`](../../src/game/jkx/gamesys/ClassicHud.inl#L213) | Loading and credits sit outside in-game Classic HUD ownership. No Outcast credits parity established. |
| CX08 | [`CG_Trace`](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L151), [`CG_TransitionSnapshot`](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L119), [`cgi_Milliseconds`](../../references/OpenJK/codeJK2/cgame/cg_syscalls.cpp#L54) | [`idClip::GetTraceClipModels`](../../src/game/physics/Clip.cpp#L1575), [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp#L5286) | Native replacement. SP consumes Q4 collision and the current frame time. Snapshot translation and the cgame syscall ABI are outside this SP port. |

## Academy comparison

Outcast [`CG_DrawCrosshair`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1318) and Academy [`CG_DrawCrosshair`](../../references/OpenJK/code/cgame/cg_draw.cpp#L2544). Unresolved for Academy vehicle targeting. Screen projection remains a Q4 operation. Source review only.

### Yavin dependency audit · 2026-12-12

Academy [loading](../../references/OpenJK/code/cgame/cg_info.cpp#L823) uses a first-map title card except on full save restore. Scripted movies jk0101_sw, ja01 and ja02 need Academy media resolution. [Source evidence](jkx-sp-parity.md#academy-mission-dependencies). Runtime pending.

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
