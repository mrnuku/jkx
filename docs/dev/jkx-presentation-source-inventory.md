# Outcast and JKX client presentation

## L5 fragment lifetime

Both Launch and ThrowJK2MP reach StartFlight and Think. All four variants
therefore evaluate FragmentAlpha. Arena fragments wait for rest before
fading, while campaign fragments fade in flight. JK2MP exits PresentDebris
before the material lookup. The other three variants select the material
profile. The two campaign model paths request the separate model count.
The brush branch of CampaignChunkBase also runs on the JK3MP server.
See [brush dispatch](jkx-world-source-inventory.md#l5-brush-dispatch).

## L3 Outcast ownership

The Classic dispatcher selects Outcast campaign and arena dial drawing independently
of Academy. [DrawHUDJK2](../../src/game/jkx/jk2/hud/ClassicHudJK2.cpp "jkxClassicHud::DrawHUDJK2")
uses the viewed actor for meters and the local selector for timing and icons.
The multiplayer extension (`8fb24a07e`, `247c9d031`) uses arena ordering and Force
ranks. The campaign keeps seven powers, menu checks and the separate
[pickup strip](../../src/game/jkx/jk2sp/hud/Strip.inl "jkxClassicHud::DrawStripJK2SP")
at the campaign pickup phase (`367889f16`). Shared number, tick and selector
utilities stay with their existing consumers. Preserve the individual SP-only
reviews inside the mixed dispatcher.

The small [MetalSteps](../../src/game/jkx/gamesys/Footstep.h "MetalSteps")
predicate stays beside surface overrides (`398d1d755`). Outcast MP boot steps,
Kyle landing cues and first-person run or ladder strides consume the result.
Academy selects its own ground cues. Computing the flag in shared stride code
does not extend its scope. Moving that predicate alone would split the surface
policy across headers. Kyle rig export and the Classic menu exporter remain
native converter operations (`2af942cd4`, `f7d937d11`, `ba2bb07a0`).

## Q6 reverse decision review

For `presentation.selector-timing`, `8a845d31c` changed the four
[`DrawClassicSelector`](../../src/game/jkx/jk2/hud/ClassicHudJK2.cpp "DrawClassicSelector")
prong materials to `textures/jk2/gfx/hud/`. JK2SP and JK2MP share
the 130 ms travel and the inventory, Force and weapon prong choices.
`DrawHUDJK2` skips this selector on the datapad and restricts MP selector
drawing to the local player. SP draws Force and inventory icons separately.
The artwork change leaves those gates and the Academy HUD untouched.

For `presentation.actor-shock`, `51804b07f` keeps
[`PresentActorShock`](../../src/game/jkx/ai/ActorShock.h "PresentActorShock@1")
shared across all four variants. SP supplies `shockedUntil` through
`idActor::Present`. MP supplies the visible victim's deadline through
`PresentShock` once per frame. JKX still chooses the overlay and crackle,
with `snd_shocked` taking precedence over the victim title's
`effects/energy_crackle.wav`. Native actor rendering applies changed
state. The mixed ownership and separate arc gates remain intact.

## Q6 title effect graphs

Seven retail destruction sources yield ten graphs per installed title.
The four grate choices keep their model slots and order. The effect
name follows `effects/<title>/chunks/<leaf>` and resolves the matching
title bank. Academy's two breath graphs use `effects/jk3/misc/`.
The time envelopes, acceleration axes, wave tables and sample order
remain under the existing native writers. Loose scenes and MP retain
their own effect roots and arena particle rules. See the [SP consumers](jkx-world-source-inventory.md#q6-title-effect-banks).

## Q6 contact and crawl audio

[Contact and dropped-hilt playback](jkx-saber-source-inventory.md#q6-contact-and-crawl-audio)
uses the actor's retail bank. The Outcast Force crystal uses its
`player/enlightenment.wav` recording. A generated crystal receipt
lists required model, icon and sample references independently
of rollback ownership.

For `presentation.credits`, the two crawl shaders keep global playback
and resolve their own `music/cinematic_1.mp3` through the media pack.
The previous credit music change in `66d6dbe20` retains both Academy
ending choices. The RoQ size limit and inspector moved to
`Q3ImageExport.inl` without changing the duration decision. The
source review covers the binding changes only. Playback remains a
live qualification item.

## Q6 retail sound banks

Academy keeps the 29 explicit hilt and combat shader IDs required by
multiplayer since `931536c9d`. Native saber export now binds each
declaration to the resolved PK3 recording. Only skeletal models need
follow-up jobs. The definition-only catalog lookup does not write audio.
For instance, `sound/jk3/sab_audio_3` binds to `sound/jk3/null.wav`,
even though several other retail files contain identical silence.

Both games retain the interface cue names for announcements while
using their own speaker and talk samples. Targeting, beam impacts,
Outcast Force and Mine Monster banks, and Academy boot and boss effects
use the same retail lookup. Beam sparks now follow the standard unsigned
8-bit PCM expansion. The grouped scuttle cue retains the individual
five sounds and attenuation. No gameplay or networking decisions changed.

## Q6 arsenal and equipment audio

The native Outcast exporters resolve weapon, pickup, station, security,
droid and shuttle-guard samples through the retail media owner.
Keep declarations for grouping, attenuation and looping. The hall
explosion cues from `2409e25f2` still use two attenuation ranges
for the same rocket sample. Thermal bounce and flechette ricochet
retain the original choices. All muzzle, projectile, impact and
sprite definitions keep their authored timings.

See [weapon and equipment consumers](jkx-weapon-source-inventory.md#q6-arsenal-and-equipment-audio),
[mechanical profiles](jkx-npc-source-inventory.md#q6-arsenal-and-equipment-audio)
and [death drops](jkx-combat-source-inventory.md#q6-arsenal-and-equipment-audio).
These are conversion and binding checks only. The gameplay and
implementation-sharing scores are unchanged.

## Q6 Academy audio

Academy mission selection now binds the retail weapons, mission and
summary recordings to the existing selection fields. The optional
menu cue remains optional. The paired detpack and mine slots retain
one sample. Menu visibility, focus and action ordering from
`fab705f9d` are unchanged. Only the sample member changes.

Howler, duelist and droid declarations keep the playback names,
looping flags and distance settings. The native exporter resolves
the authored path, including the R2 bank used by R5's second motor.
The three direct scepter consumers and the recharge declaration
use the retail weapon directory. See the [Jedi](jkx-jedi-source-inventory.md#q6-academy-audio)
and [NPC](jkx-npc-source-inventory.md#q6-academy-audio) checks.
The conversion checks do not establish audible gameplay parity.

The block review also followed the existing Help call into
`Paragraph` with its default spacing and inset from `209adb8d1`.
The skeletal export, source lookup, namespace and emitter decisions
retain their signatures in their extracted converter files. The
inline death-drop and blade-color helpers from `2ecc29637` and
`e07935edb` still use actor title and equipment slot respectively.
These dependency updates carry no new gameplay credit.

## Q6 gameplay sound bindings

The PK3 sound index owns 40 direct Outcast gameplay samples and five
player saber shader inputs previously published under flat aliases.
Their retail-relative WAVs match the old Outcast PCM by SHA-256. The
five spin and hit samples already used their retail paths. The combined
installer now checks all 50 dependencies against the title media volume
before accepting the scene requirements. Loose exports still decode.

The actor or projectile selects its title's media independently of the
map. Both games supply the same 37 nonvoice inputs in the new group.
The eight Kyle pain, jump and exertion inputs differ between games.
The existing Jaden pain branch still uses the configured character keys.
The lock and special-move paths that requested Kyle still request Kyle.
This leaves character-specific voice selection there for separate review.

| Consumer | Decision retained across the applicable variants |
|---|---|
| Saber swing, switch, hum and fall | Keep hilt and class precedence, team, style, random bank and loop flags. The Academy shared bounce shader still has a separate owner. |
| Catch, hilt recovery, lock release, pain and specials | Keep the contact test, deadlines, voice priority, initiator, winner and movement request. Only the sound binding changes. |
| Force lightning, shock, sentry, mover and baton | Keep channel ownership, spawn overrides, deployment, looping and impact eligibility. |
| Missile reflection and ricochet | Select the title bank after accepting the collision or saber reflection. Preserve response direction, damage, effect and the three-way sample draw. |
| Arena NPCs and point shooters | Academy MP melee declarations bind four Academy punch shaders. Keep the existing campaign exclusion, equipment gate and MP dispatch. |

These are source and package checks. The review does not change gameplay
scores or certify live voice, combat or mixed-title playback.

## Q6 retail voice and scene audio

The retail speaker directory and numbered basename identify a recording.
The shader still owns the playback policy. JK2SP resolves the NPC, Jedi
and Shadow directories from the character definition. JK3SP voice banks
and deflection jobs use the same path as animation events. In
`jkx::TauntSoundJK3` the profile has already selected the bank, so the
numbered search compares the retail basename and retries slot one.
An unnumbered taunt still cannot satisfy that search. Neither the draw
nor the actor's channel changes. Academy's alternate dialogue binds
the corresponding female recording and retains the original subtitle.

Both SP and MP scene exports preserve trigger, speaker, local ambient,
intro and loop identities. A default cue now explicitly references its
sample without adding attenuation or global playback flags. The SP
intro/loop distinction and MP dynamic score selection still precede
sample binding. Missing subwaves retain their slots. Installer exports
verify the title volume. Loose exports compare existing PCM before
reuse and leave pre-existing samples out of rollback.

Other exporters still use exclusive file creation by default. Their
dependency on the sound writer acquired a comparison parameter, with
no change to their choices. The Kejim Base security definition also
reflects the earlier key model migration in `50fb3ed55`. The control
panel still uses the dedicated MD3 export and the key now comes from
the item binding. Neither changes starting weapons.

Recheck numbered taunts, mover sounds, dialogue and music playback in
the grouped runtime qualification. Package closure alone cannot verify
channel priority or audible results.

## Q6 movement and effect samples

JK2 animation events and victory banks retain their fixed variant and
probability keys. Both titles keep the original rig frame ordering and
duplicate handling. The motion, footstep and splash shaders now point
to the winning retail member, with the WAV extension for decoded
samples. Use the same rule for glass, debris, emplacements, runner
effects and trigger sounds. In particular, keep the panel turret shot
and muzzle sound separate, and retain all three spray alternatives
and their long attenuation range.

The installer verifies the media owner before binding each wave.
Loose campaign commands report only newly staged files for promotion.
An earlier command's output must match the decoded bytes and never
enters the later command's rollback list. The unsigned PCM8 branch
in `WriteRetailWave` can reuse verified expansion since `9ea6c458f`.
Native PCM16 retains the original chunks.

The associated effect review also traces `c52f4026d`. The stage
reader accepts four sprite or model choices and three sound choices.
BSE validates alternative materials and selects one per sprite only
when there are multiple choices. The sound path change leaves that
draw and trail eligibility intact.

Check audible contact timing, spray attenuation and multi-source
turret fire during grouped gameplay qualification.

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
| C01 | [`CG_DrawActiveFrame`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1819), [`CG_DrawStats`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1209) | [`idPlayer::DrawHUD`](../../src/game/Player.cpp "idPlayer::DrawHUD"), [`DrawClassicHud`](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::DrawClassicHud"), [`ClassicTicks`](../../src/game/jkx/jk2/hud/ClassicHudJK2.cpp "ClassicTicks") | The view dispatches HUD drawing. Health, armor and Force values are sampled from gameplay state. The Classic layout supplies screen coordinates and scaled ticks. |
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
| CX01 | [`CG_DrawPic`](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp#L64), [`CG_DrawStringExt`](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp#L168) | [`ClassicPic`](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::ClassicPic"), [`ClassicNumber`](../../src/game/jkx/jk2/hud/ClassicHudJK2.cpp "ClassicNumber") | Native drawing. Material and rectangle are per draw, while resource values are sampled from the player. Retail text metrics are not a Q4 font contract. |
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

The fourth page is absent by design in 54e09ae3c. Raven d71d53e code/ui/ui_main.cpp and OpenJK 260c59c2 find datapadMovesMenu and bind the selected move animation. jkxDatapad::UpdateDatapadSelection redirects page 2 to Mission and blanks its tab, navigation skips it, and DrawJK3 has no preview. Existing three-page evidence remains valid. [Original qualification](jkx-sp-sourcemap.md#academy-classic-datapad)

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

[CycleInvenJK3MP](../../src/game/jkx/jk3mp/hud/Inventory.inl "jkxClassicHud::CycleInvenJK3MP") orders the currently replicated medpac, binoculars and sentry by retail tags 3, 5 and 6. Previous and next skip absent items. [DrawSelection](../../src/game/jkx/hud/ClassicHudJK3.cpp "DrawSelection") reads the same possession and icon data, uses the 1,400 ms display interval and resolves the localized name. Invuse inserts the selected impulse before the next queued command. The old two-item fixture issued no binocular requests and attempted a medpac after the queued script ended. Automatic selection of the latest pickup, unreplicated equipment and the remaining item types still need work.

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

The Academy tier interface calls [Statistics](../../src/game/jkx/jk3sp/script/Campaign.cpp "Statistics") from selectionView_t::Summary. It reads mission counters and Force uses, suppressing the secret tally when the level contains none. Track this under presentation.tier-statistics independently of Outcast CG_MissionCompletion. The [reverse register](../../tools/jkx/sourcemap-db/) separates rendering these totals from maintaining systems.force-use-stats. Neither observation verifies the complete summary sequence.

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

[W8 campaign secrets](jkx-world-source-inventory.md#w8-campaign-secrets) connects the Academy summary to the player inventory and the authored world total. The line stays hidden for a zero total. Both campaigns center the secret notice at quarter height. This change covers the secret counter only.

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

## Retail-first scope review

### Scope presentation-action-camera

**Frame special attacks in third person** · `presentation.action-camera`

CalculateRenderView selects a camera. Special-move framing can still reject the action angle.

- **JK2SP** · applies · SP uses saber-move camera overrides on the local player. The MP blade trail trace is a different framing method. `cgame/cg_view.cpp:CG_OffsetThirdPersonView`
- **JK2MP** · excluded · CG_OffsetThirdPersonView follows view angles, death yaw and orbit settings without an attack framing branch.
- **JK3SP** · applies · SP uses saber-move camera overrides on the local player. The MP blade trail trace is a different framing method. `game/g_active.cpp:G_CheckClampUcmd`, `cgame/cg_view.cpp:CG_OffsetThirdPersonView`
- **JK3MP** · applies · CG_ThirdPersonActionCam - Try the Academy third-person action framing before falling back to ordinary chase positioning. `cgame/cg_view.c:CG_ThirdPersonActionCam`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-action-timer

**Display a timed local action bar** · `presentation.action-timer`

DrawMatch has match deadlines. Local action intervals expire independently.

- **JK2SP** · excluded · CG_Draw2D has no generic local action countdown. Academy MP consumes CG_LocalTimingBar state separately from health and resource drawing.
- **JK2MP** · excluded · CG_Draw2D has no generic local action countdown. Academy MP consumes CG_LocalTimingBar state separately from health and resource drawing.
- **JK3SP** · excluded · CG_Draw2D has no generic local action countdown. Academy MP consumes CG_LocalTimingBar state separately from health and resource drawing.
- **JK3MP** · applies · CG_DrawGenericTimerBar - Draw the current timed action fraction using the duration supplied with the local timing event. `cgame/cg_draw.c:CG_DrawGenericTimerBar`, `cgame/cg_event.c:CG_LocalTimingBar`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-actor-face

**Select speech and blink facial poses** · `presentation.actor-face`

UpdateAnimation drives channels. A facial request differs from skeletal binding.

- **JK2SP** · applies · CG_G2PlayerHeadAnims - Select talking, blink or death face animation from voice volume and actor condition. Legacy head extensions can switch skins. `cgame/cg_players.cpp:CG_G2PlayerHeadAnims`, `cgame/cg_players.cpp:CG_G2SetHeadAnim`, `cgame/cg_players.cpp:CG_G2SetHeadBlink`, `cgame/cg_players.cpp:CG_PlayerHeadExtension`
- **JK2MP** · excluded · CG_Player poses the body through Ghoul2 but has no facial talk or blink channel update.
- **JK3SP** · applies · CG_G2PlayerHeadAnims - Select talking, blink or death face animation from voice volume and actor condition. Legacy head extensions can switch skins. `cgame/cg_players.cpp:CG_G2PlayerHeadAnims`, `cgame/cg_players.cpp:CG_G2SetHeadAnim`, `cgame/cg_players.cpp:CG_G2SetHeadBlink`
- **JK3MP** · applies · CG_G2PlayerHeadAnims - Select talking, blink or death face animation from voice volume and actor condition. Legacy head extensions can switch skins. `cgame/cg_players.c:CG_G2PlayerHeadAnims`, `cgame/cg_players.c:CG_G2SetHeadAnim`, `cgame/cg_players.c:CG_G2SetHeadBlink`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-actor-icons

**Place player status sprites** · `presentation.actor-icons`

Classic reticle classification is independent of overhead team and talk sprites.

- **JK2SP** · excluded · CG_Player emits status effects directly. The floating MP connection, voice and team sprite dispatch is outside campaign play.
- **JK2MP** · applies · CG_PlayerFloatSprite - Select and color floating player status icons independently of the target reticle. `cgame/cg_players.c:CG_PlayerFloatSprite`
- **JK3SP** · excluded · CG_Player emits status effects directly. The floating MP connection, voice and team sprite dispatch is outside campaign play.
- **JK3MP** · applies · CG_PlayerFloatSprite - Select and color floating player status icons independently of the target reticle. `cgame/cg_players.c:CG_PlayerFloatSprite`, `cgame/cg_players.c:CG_PlayerSprites`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-actor-lerp

**Seed and advance actor animation interpolation** · `presentation.actor-lerp`

UpdateAnimation consumes clips. Resetting lerp state and advancing frames differ from network pose selection.

- **JK2SP** · applies · CG_PlayerAnimation - Reset interpolated pose on discontinuity, identify sequences needing frame playback and advance visible player frames. `cgame/cg_players.cpp:CG_ClearLerpFrame`, `cgame/cg_players.cpp:CG_PlayerAnimation`, `cgame/cg_players.cpp:CG_ResetPlayerEntity`, `cgame/cg_players.cpp:CG_RunLerpFrame`, `cgame/cg_players.cpp:CG_SetLerpFrameAnimation`
- **JK2MP** · applies · CG_PlayerAnimation - Reset interpolated pose on discontinuity, identify sequences needing frame playback and advance visible player frames. `cgame/cg_players.c:CG_ClearLerpFrame`, `cgame/cg_players.c:CG_FirstAnimFrame`, `cgame/cg_players.c:CG_NeedAnimSequence`, `cgame/cg_players.c:CG_PlayerAnimation`, `cgame/cg_players.c:CG_ResetPlayerEntity`, `cgame/cg_players.c:CG_RunLerpFrame`, `cgame/cg_players.c:CG_SetLerpFrameAnimation`
- **JK3SP** · applies · CG_PlayerAnimation - Reset interpolated pose on discontinuity, identify sequences needing frame playback and advance visible player frames. `cgame/cg_players.cpp:CG_ClearLerpFrame`, `cgame/cg_players.cpp:CG_PlayerAnimation`, `cgame/cg_players.cpp:CG_ResetPlayerEntity`, `cgame/cg_players.cpp:CG_RunLerpFrame`, `cgame/cg_players.cpp:CG_SetLerpFrameAnimation`
- **JK3MP** · applies · CG_PlayerAnimation - Reset interpolated pose on discontinuity, identify sequences needing frame playback and advance visible player frames. `cgame/cg_players.c:CG_ClearLerpFrame`, `cgame/cg_players.c:CG_FirstAnimFrame`, `cgame/cg_players.c:CG_PlayerAnimation`, `cgame/cg_players.c:CG_ResetPlayerEntity`, `cgame/cg_players.c:CG_RunLerpFrame`, `cgame/cg_players.c:CG_SetLerpFrameAnimation`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-actor-radius

**Choose the render radius for an entity** · `presentation.actor-radius`

idEntity::Present submits bounds. Radius selection precedes culling.

- **JK2SP** · applies · Player and prop rendering copy the published entity radius onto the render model. `cgame/cg_players.cpp:CG_Player`
- **JK2MP** · applies · Player rendering overrides the copied radius for walker scale. General models read g2radius. `cgame/cg_players.c:CG_Player`, `cgame/cg_ents.c:CG_General`
- **JK3SP** · applies · Player and prop rendering copy the published entity radius onto the render model. `cgame/cg_players.cpp:CG_Player`
- **JK3MP** · applies · CG_RadiusForCent - Select an actor culling radius from NPC class and vehicle geometry for scene submission. `cgame/cg_players.c:CG_RadiusForCent`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-actor-shadow

**Choose actor shadow projection** · `presentation.actor-shadow`

Present submits entity geometry. Shadow eligibility differs from visibility of the model.

- **JK2SP** · applies · CG_PlayerShadow - Trace ground beneath a character and place its projected shadow when shadow rendering is active. `cgame/cg_players.cpp:CG_PlayerShadow`, `cgame/cg_players.cpp:_PlayerShadow`
- **JK2MP** · applies · CG_PlayerShadow - Trace ground beneath a character and place its projected shadow when shadow rendering is active. `cgame/cg_players.c:CG_PlayerShadow`
- **JK3SP** · applies · CG_PlayerShadow - Trace ground beneath a character and place its projected shadow when shadow rendering is active. `cgame/cg_players.cpp:CG_PlayerShadow`, `cgame/cg_players.cpp:_PlayerShadow`
- **JK3MP** · applies · CG_PlayerShadow - Trace ground beneath a character and place its projected shadow when shadow rendering is active. `cgame/cg_players.c:CG_PlayerShadow`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-actor-shock

**Attach electric arcs to the victim** · `presentation.actor-shock`

Force presentation on a struck model differs from tracing lightning or casting hand glow.

- **JK2SP** · applies · CG_ForceElectrocution - Sample candidate skeleton bolts for visible electric arcs over a shocked actor, outside cast targeting. `cgame/cg_players.cpp:CG_ForceElectrocution`
- **JK2MP** · applies · CG_Player reads emplacedOwner as the victim shock deadline and selects an electric body overlay with occasional crackle. Compare this variant with PresentActorShock (9df065ccc) separately from bolt-to-bolt arcs. `cgame/cg_players.c:CG_Player`
- **JK3SP** · applies · CG_ForceElectrocution - Sample candidate skeleton bolts for visible electric arcs over a shocked actor, outside cast targeting. `cgame/cg_players.cpp:CG_ForceElectrocution`
- **JK3MP** · applies · CG_ForceElectrocution - Sample candidate skeleton bolts for visible electric arcs over a shocked actor, outside cast targeting. `cgame/cg_players.c:CG_ForceElectrocution`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-actor-splash

**Place a wake at the water surface** · `presentation.actor-splash`

Actor water contact drives a wake independently of footstep sounds and dry landing effects.

- **JK2SP** · applies · CG_PlayerSplash - Detect the liquid boundary between feet and body and place the visible surface ripple. `cgame/cg_players.cpp:CG_PlayerSplash`, `cgame/cg_players.cpp:_PlayerSplash`
- **JK2MP** · applies · CG_PlayerSplash - Detect the liquid boundary between feet and body and place the visible surface ripple. `cgame/cg_players.c:CG_PlayerSplash`
- **JK3SP** · applies · CG_PlayerSplash - Detect the liquid boundary between feet and body and place the visible surface ripple. `cgame/cg_players.cpp:CG_PlayerSplash`, `cgame/cg_players.cpp:_PlayerSplash`
- **JK3MP** · applies · CG_PlayerSplash - Detect the liquid boundary between feet and body and place the visible surface ripple. `cgame/cg_players.c:CG_PlayerSplash`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-animated-prop

**Initialize and update animated map props** · `presentation.animated-prop`

UpdateAnimation is shared. Prop frame ranges differ from actor actions.

- **JK2SP** · applies · Map models use entity frames, wrap flags and root-bone playback on the SP game entity. `cgame/cg_ents.cpp:CG_General`
- **JK2MP** · excluded · CG_General handles Ghoul2 body fragments with frozen dismember animations. The packet dispatcher lacks the Academy animated prop event path.
- **JK3SP** · applies · Map models use entity frames, wrap flags and root-bone playback on the SP game entity. `cgame/cg_ents.cpp:CG_General`
- **JK3MP** · applies · CG_G2AnimEntModelLoad - Bind configstring models to animated nonplayer entities and update visible skeletal pose from entity state. `cgame/cg_players.c:CG_G2AnimEntModelLoad`, `cgame/cg_players.c:CG_G2Animated`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-animation-cues

**Resolve frame-triggered animation cues** · `presentation.animation-cues`

Q4 frame commands deliver sounds. Clip event selection precedes surface-specific footsteps.

- **JK2SP** · applies · CGG2_AnimSounds - Resolve frame-triggered animation cues. `cgame/cg_players.cpp:CGG2_AnimSounds`, `cgame/cg_players.cpp:CG_ClearAnimSndCache`, `cgame/cg_players.cpp:CG_ParseAnimationSndFile`, `cgame/cg_players.cpp:CG_PlayerAnimSounds`, `cgame/cg_players.cpp:ParseAnimationSndBlock`, `cgame/cg_players.cpp:ValidAnimFileIndex`
- **JK2MP** · applies · Animation advancement triggers footstep cues at selected frames rather than loading Academy animation events. `cgame/cg_players.c:CG_RunLerpFrame`, `cgame/cg_players.c:CG_FootStep`
- **JK3SP** · applies · CGG2_AnimEvents - Resolve frame-triggered animation cues. `cgame/cg_players.cpp:CGG2_AnimEvents`, `cgame/cg_players.cpp:CG_ClearAnimEvtCache`, `cgame/cg_players.cpp:CG_PlayerAnimEventDo`, `cgame/cg_players.cpp:CG_PlayerAnimEvents`, `cgame/cg_players.cpp:ValidAnimFileIndex`
- **JK3MP** · applies · CG_G2EvIndexForModel - Resolve frame-triggered animation cues. `cgame/cg_players.c:CG_CacheG2AnimInfo`, `cgame/cg_players.c:CG_G2EvIndexForModel`, `cgame/cg_players.c:CG_PlayerAnimEventDo`, `cgame/cg_players.c:CG_PlayerAnimEvents`, `cgame/cg_players.c:CG_TriggerAnimSounds`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-arena-list

**Filter selectable arenas by game type** · `presentation.arena-list`

Q4 match menus select maps independently of server discovery and bot selection.

- **JK2SP** · excluded · campaign level selection does not filter multiplayer arenas.
- **JK2MP** · applies · UI_LoadArenas - Load arena metadata and filter, select or preview maps by supported game type. `ui/ui_gameinfo.c:UI_LoadArenas`, `ui/ui_gameinfo.c:UI_LoadArenasFromFile`, `ui/ui_gameinfo.c:UI_ParseInfos`, `ui/ui_main.c:MapList_Parse`, `ui/ui_main.c:UI_DrawAllMapsSelection`, `ui/ui_main.c:UI_DrawMapPreview`, `ui/ui_main.c:UI_DrawMapTimeToBeat`, `ui/ui_main.c:UI_DrawNetMapPreview`, `ui/ui_main.c:UI_DrawTier`, `ui/ui_main.c:UI_DrawTierMap`, `ui/ui_main.c:UI_DrawTierMapName`, `ui/ui_main.c:UI_EnglishMapName`, `ui/ui_main.c:UI_MapCountByGameType`, `ui/ui_main.c:UI_ParseGameInfo`, `ui/ui_main.c:UI_SelectedMap`, `ui/ui_main.c:UI_SetNextMap`
- **JK3SP** · excluded · campaign level selection does not filter multiplayer arenas.
- **JK3MP** · applies · UI_LoadArenas - Load arena metadata and filter, select or preview maps by supported game type. `ui/ui_gameinfo.c:UI_LoadArenas`, `ui/ui_gameinfo.c:UI_LoadArenasFromFile`, `ui/ui_gameinfo.c:UI_ParseInfos`, `ui/ui_main.c:MapList_Parse`, `ui/ui_main.c:UI_DrawAllMapsSelection`, `ui/ui_main.c:UI_DrawMapPreview`, `ui/ui_main.c:UI_DrawNetMapPreview`, `ui/ui_main.c:UI_DrawTier`, `ui/ui_main.c:UI_DrawTierMap`, `ui/ui_main.c:UI_DrawTierMapName`, `ui/ui_main.c:UI_EnglishMapName`, `ui/ui_main.c:UI_MapCountByGameType`, `ui/ui_main.c:UI_ParseGameInfo`, `ui/ui_main.c:UI_SelectedMap`, `ui/ui_main.c:UI_SetNextMap`

Discovery evidence in [menu compilation and tier scope](jkx-systems-source-inventory.md#menu-compilation-and-tier-scope), [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-attack-camera

**Adjust camera distance and orbit for leg moves** · `presentation.attack-camera`

CalculateRenderView handles view ownership. Clip-driven pullback differs from MP special camera fallback.

- **JK2SP** · applies · Back attacks change third-person distance during command clamping without the later general leg-animation circle helper. `game/g_active.cpp:G_CheckClampUcmd`
- **JK2MP** · excluded · CG_OffsetThirdPersonView uses the configured angle and range without leg-animation orbit adjustments.
- **JK3SP** · applies · G_CamCircleForLegsAnim - G_CheckClampUcmd adjusts camera orbit or pullback according to active leg animation. `game/g_active.cpp:G_CamCircleForLegsAnim`, `game/g_active.cpp:G_CamPullBackForLegsAnim`
- **JK3MP** · excluded · CG_ThirdPersonActionCam targets a recent saber trail. It does not consume leg duration for the SP circle and range overrides.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope presentation-auto-switch

**Configure pickup auto-switch preference** · `presentation.auto-switch`

Menu preference persists independently of weapon switch acceptance.

- **JK2SP** · applies · The SP pickup event consults cg_autoswitch 0, 1 or 2 for prior ownership and weapon changes. This anchors the preference consumer, independent of the MP menu key handler. `cgame/cg_event.cpp:CG_ItemPickup`
- **JK2MP** · applies · UI_AutoSwitch_HandleKey - Cycle the weapon auto-switch preference and present its current value. `ui/ui_main.c:UI_AutoSwitch_HandleKey`, `ui/ui_main.c:UI_DrawAutoSwitch`
- **JK3SP** · applies · The SP pickup event consults cg_autoswitch 0, 1 or 2 for prior ownership and weapon changes. This anchors the preference consumer, independent of the MP menu key handler. `cgame/cg_event.cpp:CG_ItemPickup`
- **JK3MP** · applies · UI_AutoSwitch_HandleKey - Cycle the weapon auto-switch preference and present its current value. `ui/ui_main.c:UI_AutoSwitch_HandleKey`, `ui/ui_main.c:UI_DrawAutoSwitch`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-beam-render

**Submit an entity beam from its endpoints** · `presentation.beam-render`

Present supplies render state. Persistent beam entities differ from transient effects and weapon traces.

- **JK2SP** · applies · CG_Beam - Render beam endpoints from entity state independently of the server beam damage trace. `cgame/cg_ents.cpp:CG_Beam`
- **JK2MP** · applies · CG_Beam - Render beam endpoints from entity state independently of the server beam damage trace. `cgame/cg_ents.c:CG_Beam`
- **JK3SP** · applies · CG_Beam - Render beam endpoints from entity state independently of the server beam damage trace. `cgame/cg_ents.cpp:CG_Beam`
- **JK3MP** · applies · CG_Beam - Render beam endpoints from entity state independently of the server beam damage trace. `cgame/cg_ents.c:CG_Beam`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-blood-effects

**Gate gibs on the blood setting** · `presentation.blood-effects`

Death event presentation differs from JKX damage or limb severance.

- **JK2SP** · excluded · SP dismemberment and disruption effects are driven by hit and damage state. Neither dispatches MP EV_GIB_PLAYER through a blood setting.
- **JK2MP** · applies · CG_GibPlayer - Select blood puffs and player gib feedback subject to client violence settings. `cgame/cg_effects.c:CG_GibPlayer`
- **JK3SP** · excluded · SP dismemberment and disruption effects are driven by hit and damage state. Neither dispatches MP EV_GIB_PLAYER through a blood setting.
- **JK3MP** · excluded · CG_BloodTrail gates fragment trails separately. The Academy event switch omits the Outcast gib-player spawn.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-bolt-surface-removal

**Retire an attached model surface** · `presentation.bolt-surface-removal`

Surface lifetime belongs to model presentation, apart from damage registration and bolt placement.

- **JK2SP** · applies · G_SetBoltSurfaceRemoval - Attachment removal updates model surface visibility separately from the damage decision. `game/g_utils.cpp:G_SetBoltSurfaceRemoval`, `game/g_utils.cpp:removeBoltSurface`
- **JK2MP** · excluded · CG_General and CG_ReattachLimb change limb visibility directly without scheduling a BoltRemoval thinker.
- **JK3SP** · applies · G_SetBoltSurfaceRemoval - Attachment removal updates model surface visibility separately from the damage decision. `game/g_utils.cpp:G_SetBoltSurfaceRemoval`, `game/g_utils.cpp:removeBoltSurface`
- **JK3MP** · excluded · NPC_SetSurfaceOnOff and G_Dismember change equipment and limb visibility directly without a timed BoltRemoval helper entity.

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope presentation-bot-list

**Resolve selectable bots by name or number** · `presentation.bot-list`

Menu roster indexing differs from rvBotManager allocating a client.

- **JK2SP** · excluded · campaign NPCs do not occupy bot roster slots.
- **JK2MP** · applies · UI_GetBotInfoByName - Resolve bot names and roster entries for the selected slot and difficulty before adding participants. `ui/ui_gameinfo.c:UI_GetBotInfoByName`, `ui/ui_gameinfo.c:UI_GetBotInfoByNumber`, `ui/ui_gameinfo.c:UI_GetBotNameByNumber`, `ui/ui_gameinfo.c:UI_GetNumBots`, `ui/ui_gameinfo.c:UI_LoadBots`, `ui/ui_gameinfo.c:UI_LoadBotsFromFile`, `ui/ui_main.c:UI_AIFromName`, `ui/ui_main.c:UI_BotName_HandleKey`, `ui/ui_main.c:UI_BotSkill_HandleKey`, `ui/ui_main.c:UI_DrawBotName`, `ui/ui_main.c:UI_DrawBotSkill`
- **JK3SP** · excluded · campaign NPCs do not occupy bot roster slots.
- **JK3MP** · applies · UI_GetBotInfoByName - Resolve bot names and roster entries for the selected slot and difficulty before adding participants. `ui/ui_gameinfo.c:UI_GetBotInfoByName`, `ui/ui_gameinfo.c:UI_GetBotInfoByNumber`, `ui/ui_gameinfo.c:UI_GetBotNameByNumber`, `ui/ui_gameinfo.c:UI_GetNumBots`, `ui/ui_gameinfo.c:UI_LoadBots`, `ui/ui_gameinfo.c:UI_LoadBotsFromFile`, `ui/ui_main.c:UI_AIFromName`, `ui/ui_main.c:UI_BotName_HandleKey`, `ui/ui_main.c:UI_BotSkill_HandleKey`, `ui/ui_main.c:UI_DrawBotName`, `ui/ui_main.c:UI_DrawBotSkill`, `ui/ui_main.c:UI_SetBotButton`, `ui/ui_main.c:UpdateBotButtons`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-breath-puff

**Emit visible breath under actor conditions** · `presentation.breath-puff`

Actor-local timed breath differs from general smoke emission in BSE.

- **JK2SP** · excluded · Player weather effects lack the Academy SP head-bolt breath timer and the corresponding cold-air and underwater emissions.
- **JK2MP** · excluded · Player weather effects lack the Academy SP head-bolt breath timer and the corresponding cold-air and underwater emissions.
- **JK3SP** · applies · CG_BreathPuffs - Gate visible breath by actor and cooldown before creating the short-lived puff. `cgame/cg_players.cpp:CG_BreathPuffs`
- **JK3MP** · excluded · Player weather effects lack the Academy SP head-bolt breath timer and the corresponding cold-air and underwater emissions.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-camera-shake

**Broadcast local camera shake** · `presentation.camera-shake`

Server routing of intensity and duration precedes client screen effects and differs from mission.shake.

- **JK2SP** · applies · SP scales shake against the local camera and updates that view directly rather than broadcasting a client event. `cgame/cg_effects.cpp:CG_ExplosionEffects`, `cgame/cg_camera.cpp:CGCam_Shake`
- **JK2MP** · applies · G_ScreenShake - Emit shake intensity and duration for affected views independently of damage. `game/g_utils.c:G_ScreenShake`
- **JK3SP** · applies · SP scales shake against the local camera and updates that view directly rather than broadcasting a client event. `cgame/cg_effects.cpp:CG_ExplosionEffects`, `cgame/cg_camera.cpp:CGCam_Shake`
- **JK3MP** · applies · G_ScreenShake - Emit shake intensity and duration for affected views independently of damage. `game/g_utils.c:G_ScreenShake`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope presentation-campaign-active-powers

**Draw campaign power activity** · `presentation.campaign-active-powers`

DrawHUDJK3 owns SP state. MP active-powers reads a separately followed player.

- **JK2SP** · excluded · CG_Draw2D has power selection and resource feedback but no list of active buffs and Rage recovery.
- **JK2MP** · excluded · MP viewed-player activity belongs to active-powers.
- **JK3SP** · applies · CG_DrawActivePowers - Render Academy campaign power icons from the current actor state independently of MP spectating. `cgame/cg_draw.cpp:CG_DrawActivePowers`
- **JK3MP** · excluded · MP viewed-player activity belongs to active-powers.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-campaign-ammo-warning

**Trigger campaign ammunition warnings** · `presentation.campaign-ammo-warning`

Player-state threshold checks precede Classic drawing. MP low-ammo has separate visibility rules.

- **JK2SP** · applies · CG_DrawAmmoWarning - Show the warning for the current campaign ammo threshold if the warning setting permits it. `cgame/cg_draw.cpp:CG_DrawAmmoWarning`, `cgame/cg_playerstate.cpp:CG_CheckAmmo`
- **JK2MP** · excluded · network warning eligibility belongs to low-ammo.
- **JK3SP** · applies · CG_DrawAmmoWarning - Show the warning for the current campaign ammo threshold if the warning setting permits it. `cgame/cg_draw.cpp:CG_DrawAmmoWarning`, `cgame/cg_playerstate.cpp:CG_CheckAmmo`
- **JK3MP** · excluded · network warning eligibility belongs to low-ammo.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-campaign-binocular-toggle

**Arbitrate campaign binocular toggling** · `presentation.campaign-binocular-toggle`

Camera and existing zoom gate the SP command independently of MP inventory ownership.

- **JK2SP** · applies · CG_ToggleBinoculars - Reject player binocular toggling during cameras and resolve previous zoom. `cgame/cg_consolecmds.cpp:CG_ToggleBinoculars`
- **JK2MP** · excluded · holdable activation belongs to weapon.binoculars.
- **JK3SP** · applies · CG_ToggleBinoculars - Reject player binocular toggling during cameras and resolve previous zoom. `cgame/cg_consolecmds.cpp:CG_ToggleBinoculars`
- **JK3MP** · excluded · holdable activation belongs to weapon.binoculars.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-campaign-item-pose

**Orient world pickups in campaign play** · `presentation.campaign-item-pose`

World pickup motion differs from restoring a network weapon pose in pickup-pose.

- **JK2SP** · applies · CG_Item - Render campaign pickup transforms and item models. MP simple-item rebuilding is a separate outcome. `cgame/cg_ents.cpp:CG_Item`
- **JK2MP** · excluded · network item transforms belong to pickup-pose.
- **JK3SP** · applies · CG_Item - Render campaign pickup transforms and item models. MP simple-item rebuilding is a separate outcome. `cgame/cg_ents.cpp:CG_Item`
- **JK3MP** · excluded · network item transforms belong to pickup-pose.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-campaign-model-media

**Register campaign character render media** · `presentation.campaign-model-media`

Model and skin assignment precedes animator binding and differs from MP deferred loading.

- **JK2SP** · applies · CG_RegisterClientModelname - Register head, body, skin and client render information for single-player campaign characters. `cgame/cg_main.cpp:CG_RegisterClientModelname`, `cgame/cg_main.cpp:CG_RegisterClientModels`, `cgame/cg_main.cpp:CG_RegisterClientRenderInfo`, `cgame/cg_main.cpp:CG_RegisterClientSkin`, `cgame/cg_players.cpp:CG_NewClientinfo`
- **JK2MP** · excluded · replicated client model loading follows userinfo.
- **JK3SP** · applies · CG_RegisterClientModelname - Register head, body, skin and client render information for single-player campaign characters. `cgame/cg_main.cpp:CG_RegisterClientModelname`, `cgame/cg_main.cpp:CG_RegisterClientModels`, `cgame/cg_main.cpp:CG_RegisterClientRenderInfo`, `cgame/cg_main.cpp:CG_RegisterClientSkin`, `cgame/cg_players.cpp:CG_NewClientinfo`
- **JK3MP** · excluded · replicated client model loading follows userinfo.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-campaign-result

**Select mission failure and intermission screens** · `presentation.campaign-result`

Campaign result dispatch differs from loading statistics or a ranked DrawScoreboard.

- **JK2SP** · applies · CG_DrawIntermission - Show the campaign scoreboard on intermission instead of normal HUD drawing. `cgame/cg_draw.cpp:CG_DrawIntermission`, `cgame/cg_scoreboard.cpp:CG_DrawScoreboard`, `cgame/cg_scoreboard.cpp:CG_MissionFailed`
- **JK2MP** · excluded · network intermission belongs to match-board.
- **JK3SP** · applies · CG_DrawIntermission - Show the campaign scoreboard on intermission instead of normal HUD drawing. `cgame/cg_draw.cpp:CG_DrawIntermission`, `cgame/cg_scoreboard.cpp:CG_DrawScoreboard`, `cgame/cg_scoreboard.cpp:CG_MissionFailed`
- **JK3MP** · excluded · network intermission belongs to match-board.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-campaign-rocket-lock

**Scan and display campaign rocket locks** · `presentation.campaign-rocket-lock`

SP target acquisition and retention precede the ring display. MP reads replicated lock state.

- **JK2SP** · applies · CG_RunRocketLocking - Collect the campaign rocket target and dwell, then draw the acquisition sequence without network lock state. `cgame/cg_draw.cpp:CG_DrawRocketLocking`, `cgame/cg_draw.cpp:CG_RunRocketLocking`, `cgame/cg_draw.cpp:CG_ScanForRocketLock`
- **JK2MP** · excluded · replicated lock timing belongs to rocket-lock.
- **JK3SP** · applies · CG_RunRocketLocking - Collect the campaign rocket target and dwell, then draw the acquisition sequence without network lock state. `cgame/cg_draw.cpp:CG_DrawRocketLocking`, `cgame/cg_draw.cpp:CG_RunRocketLocking`, `cgame/cg_draw.cpp:CG_ScanForRocketLock`
- **JK3MP** · excluded · replicated lock timing belongs to rocket-lock.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-center-print

**Time centered messages** · `presentation.center-print`

Position and expiration differ from DrawMatch chat history or console printing.

- **JK2SP** · applies · CG_CenterPrint - Set and draw a campaign center message within its lifetime. `cgame/cg_servercmds.cpp:CG_CenterPrint_f`, `cgame/cg_text.cpp:CG_CenterPrint`, `cgame/cg_text.cpp:CG_DrawCenterString`
- **JK2MP** · applies · CG_CenterPrint - Store text and duration and fade the centered message independently of chat. `cgame/cg_draw.c:CG_CenterPrint`, `cgame/cg_draw.c:CG_DrawCenterString`
- **JK3SP** · applies · CG_CenterPrint - Set and draw a campaign center message within its lifetime. `cgame/cg_servercmds.cpp:CG_CenterPrint_f`, `cgame/cg_text.cpp:CG_CenterPrint`, `cgame/cg_text.cpp:CG_DrawCenterString`
- **JK3MP** · applies · CG_CenterPrint - Store text and duration and fade the centered message independently of chat. `cgame/cg_draw.c:CG_CenterPrint`, `cgame/cg_draw.c:CG_DrawCenterString`, `cgame/cg_servercmds.c:CG_CenterPrintSE_f`, `cgame/cg_servercmds.c:CG_CenterPrint_f`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-character-choice

**Build character and skin choices** · `presentation.character-choice`

Menu filtering and appearance settings precede character validation and remote model application.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared OpenJK UI_Init builds the species list even in JK2_MODE and registers a character cvar action. Count the compiled menu adapter only. Outcast's fixed Kyle campaign does not imply Academy customization. `ui/ui_main.cpp:UI_BuildPlayerModel_List`, `ui/ui_main.cpp:UI_UpdateCharacterCvars`
- **JK2MP** · applies · UI_BuildQ3Model_List - Build eligible model and skin choices and synchronize appearance, effect color and voice-related settings. `ui/ui_main.c:UI_BuildQ3Model_List`, `ui/ui_main.c:UI_DrawEffects`, `ui/ui_main.c:UI_DrawSkinColor`, `ui/ui_main.c:UI_Effects_HandleKey`, `ui/ui_main.c:UI_HeadCountByColor`, `ui/ui_main.c:UI_HeadCountByTeam`, `ui/ui_main.c:UI_SelectedHead`, `ui/ui_main.c:UI_SelectedTeamHead`, `ui/ui_main.c:UI_hasSkinForBase`
- **JK3SP** · applies · IsImageFile - Build eligible model and skin choices and synchronize appearance, effect color and voice-related settings. `ui/ui_main.cpp:IsImageFile`, `ui/ui_main.cpp:UI_BuildPlayerModel_List`, `ui/ui_main.cpp:UI_DrawEffects`, `ui/ui_main.cpp:UI_GetCharacterCvars`, `ui/ui_main.cpp:UI_ParseColorData`, `ui/ui_main.cpp:UI_ResetCharacterListBoxes`, `ui/ui_main.cpp:UI_SetSexandSoundForModel`, `ui/ui_main.cpp:UI_UpdateCharacter`, `ui/ui_main.cpp:UI_UpdateCharacterCvars`, `ui/ui_main.cpp:UI_UpdateCharacterSkin`
- **JK3MP** · applies · UI_BuildPlayerModel_List - Build eligible model and skin choices and synchronize appearance, effect color and voice-related settings. `ui/ui_main.c:UI_BuildPlayerModel_List`, `ui/ui_main.c:UI_BuildQ3Model_List`, `ui/ui_main.c:UI_DrawSkinColor`, `ui/ui_main.c:UI_GetCharacterCvars`, `ui/ui_main.c:UI_HeadCountByColor`, `ui/ui_main.c:UI_ParseColorData`, `ui/ui_main.c:UI_ResetCharacterListBoxes`, `ui/ui_main.c:UI_SelectedTeamHead`, `ui/ui_main.c:UI_UpdateCharacter`, `ui/ui_main.c:UI_UpdateCharacterCvars`, `ui/ui_main.c:UI_UpdateCharacterSkin`, `ui/ui_main.c:UI_hasSkinForBase`, `ui/ui_main.c:bIsImageFile`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-chat-stack

**Maintain team and system chat lines** · `presentation.chat-stack`

DrawMatch consumes messages. Rotation and escaping differ from voice buffering.

- **JK2SP** · excluded · campaign messages have no team chat stack.
- **JK2MP** · applies · CG_InitTeamChat - Initialize team chat rows and distinguish system text from rotating team lines. `cgame/cg_newDraw.c:CG_InitTeamChat`, `cgame/cg_newDraw.c:CG_SetPrintString`, `cgame/cg_servercmds.c:CG_AddToTeamChat`, `cgame/cg_servercmds.c:CG_RemoveChatEscapeChar`
- **JK3SP** · excluded · campaign messages have no team chat stack.
- **JK3MP** · applies · CG_ChatBox_AddString - Wrap and insert incoming chat lines and display the active entries with time ordering. `cgame/cg_draw.c:BG_IsWhiteSpace`, `cgame/cg_draw.c:CG_ChatBox_AddString`, `cgame/cg_draw.c:CG_ChatBox_ArrayInsert`, `cgame/cg_draw.c:CG_ChatBox_DrawStrings`, `cgame/cg_draw.c:CG_ChatBox_StrInsert`, `cgame/cg_servercmds.c:CG_Chat_f`, `cgame/cg_servercmds.c:CG_RemoveChatEscapeChar`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-client-command-dispatch

**Resolve local console commands** · `presentation.client-command-dispatch`

Q4 command routing differs from decoding commands received from a server.

- **JK2SP** · applies · CG_ConsoleCommand - Register and resolve client console command names locally before allowing server command handling. `cgame/cg_consolecmds.cpp:CG_ConsoleCommand`, `cgame/cg_consolecmds.cpp:CG_InitConsoleCommands`, `cgame/cg_consolecmds.cpp:cmdcmp`
- **JK2MP** · applies · CG_ConsoleCommand - Register and resolve client console command names locally before allowing server command handling. `cgame/cg_consolecmds.c:CG_ConsoleCommand`, `cgame/cg_consolecmds.c:CG_InitConsoleCommands`
- **JK3SP** · applies · CG_ConsoleCommand - Register and resolve client console command names locally before allowing server command handling. `cgame/cg_consolecmds.cpp:CG_ConsoleCommand`, `cgame/cg_consolecmds.cpp:CG_InitConsoleCommands`, `cgame/cg_consolecmds.cpp:cmdcmp`
- **JK3MP** · applies · CG_ConsoleCommand - Register and resolve client console command names locally before allowing server command handling. `cgame/cg_consolecmds.c:CG_ConsoleCommand`, `cgame/cg_consolecmds.c:CG_InitConsoleCommands`, `cgame/cg_consolecmds.c:cmdcmp`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-client-config

**Apply client configuration updates** · `presentation.client-config`

Client settings and server info affect presentation independently of Q4 snapshot interpolation.

- **JK2SP** · applies · CG_ConfigStringModified - Initialize and refresh presentation data from game and server configstrings before drawing changed state. `cgame/cg_servercmds.cpp:CG_ConfigStringModified`, `cgame/cg_servercmds.cpp:CG_ParseServerinfo`
- **JK2MP** · applies · CG_ConfigStringModified - Initialize and refresh presentation data from game and server configstrings before drawing changed state. `cgame/cg_servercmds.c:CG_ConfigStringModified`, `cgame/cg_servercmds.c:CG_ParseServerinfo`, `cgame/cg_servercmds.c:CG_SetConfigValues`
- **JK3SP** · applies · CG_ConfigStringModified - Initialize and refresh presentation data from game and server configstrings before drawing changed state. `cgame/cg_servercmds.cpp:CG_ConfigStringModified`, `cgame/cg_servercmds.cpp:CG_ParseServerinfo`
- **JK3MP** · applies · CG_ConfigStringModified - Initialize and refresh presentation data from game and server configstrings before drawing changed state. `cgame/cg_servercmds.c:CG_ConfigStringModified`, `cgame/cg_servercmds.c:CG_ParseServerinfo`, `cgame/cg_servercmds.c:CG_SetConfigValues`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-client-notetrack

**Dispatch client track markers** · `presentation.client-notetrack`

ROFF marker events differ from SP path-task completion and skeletal sound cues.

- **JK2SP** · applies · SP ROFF playback forwards embedded notes to the client callback. `cgame/cg_ents.cpp:CG_ROFF_NotetrackCallback`
- **JK2MP** · applies · CG_ROFF_NotetrackCallback - The multiplayer client callback parses effect notetracks and entity offsets independently of campaign path advancement. `cgame/cg_ents.c:CG_ROFF_NotetrackCallback`
- **JK3SP** · applies · SP ROFF playback forwards embedded notes to the client callback. `cgame/cg_ents.cpp:CG_ROFF_NotetrackCallback`
- **JK3MP** · applies · CG_ROFF_NotetrackCallback - The multiplayer client callback parses effect notetracks and entity offsets independently of campaign path advancement. `cgame/cg_ents.c:CG_ROFF_NotetrackCallback`, `cgame/cg_main.c:_CG_ROFF_NotetrackCallback`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-client-ragdoll

**Position client ragdolls from physics feedback** · `presentation.client-ragdoll`

Q4 articulated physics supplies contacts. Client callback handling differs from corpse pose copying.

- **JK2SP** · excluded · SP uses death poses and limb handling in CG_Player without the Academy postmortem Ghoul2 simulation.
- **JK2MP** · excluded · CG_Player freezes corpse frames through bone animation overrides and does not apply the Academy ragdoll callbacks.
- **JK3SP** · applies · CG_Player passes the shared game entity to G_RagDoll for eligible corpses under g_broadsword. `cgame/cg_players.cpp:CG_Player`, `game/g_main.cpp:G_RagDoll`
- **JK3MP** · applies · CG_RagDoll - Choose a starting animation and trace geometry before enabling client-side Ghoul2 ragdoll simulation. `cgame/cg_main.c:CG_RagCallback`, `cgame/cg_players.c:CG_RagAnimForPositioning`, `cgame/cg_players.c:CG_RagDoll`, `cgame/cg_players.c:CG_Rag_Trace`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-client-reset

**Initialize and reset client presentation** · `presentation.client-reset`

Restart invalidation of view and media state differs from server entity lifetime.

- **JK2SP** · applies · CG_GameStateReceived - Clear actor, item, animation cache and reference state at client initialization or teardown and link campaign client entities. `cgame/cg_main.cpp:CG_GameStateReceived`, `cgame/cg_main.cpp:CG_Init`, `cgame/cg_main.cpp:CG_Init_CG`, `cgame/cg_main.cpp:CG_Init_CGents`, `cgame/cg_main.cpp:CG_LinkCentsToGents`, `cgame/cg_main.cpp:CG_PreInit`, `cgame/cg_main.cpp:CG_RegisterCvars`, `cgame/cg_main.cpp:CG_Shutdown`
- **JK2MP** · applies · CG_Init resets client render state and prepares map media. Server entity lifetime is separate. `cgame/cg_main.c:CG_Init`, `cgame/cg_main.c:CG_InitItems`, `cgame/cg_main.c:CG_Init_CG`, `cgame/cg_main.c:CG_Init_CGents`, `cgame/cg_main.c:CG_Shutdown`, `cgame/cg_servercmds.c:CG_MapRestart`
- **JK3SP** · applies · CG_GameStateReceived - Clear actor, item, animation cache and reference state at client initialization or teardown and link campaign client entities. `cgame/cg_main.cpp:CG_GameStateReceived`, `cgame/cg_main.cpp:CG_Init`, `cgame/cg_main.cpp:CG_Init_CG`, `cgame/cg_main.cpp:CG_LinkCentsToGents`, `cgame/cg_main.cpp:CG_PreInit`, `cgame/cg_main.cpp:CG_RegisterCvars`, `cgame/cg_main.cpp:CG_Shutdown`
- **JK3MP** · applies · CG_Init resets client render state and prepares map media. Server entity lifetime is separate. `cgame/cg_main.c:CG_DestroyAllGhoul2`, `cgame/cg_main.c:CG_Init`, `cgame/cg_main.c:CG_InitItems`, `cgame/cg_main.c:CG_Init_CG`, `cgame/cg_main.c:CG_Init_CGents`, `cgame/cg_main.c:CG_Shutdown`, `cgame/cg_servercmds.c:CG_MapRestart`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-client-world

**Apply client worldspawn defaults** · `presentation.client-world`

Client-side level settings precede visual entity dispatch, separate from server map population.

- **JK2SP** · excluded · SP_worldspawn runs in game. Clients use configstrings in CG_ParseServerinfo and CG_RegisterEffects rather than parsing separate fogstart and radarrange defaults.
- **JK2MP** · excluded · CG_Init consumes game state and serverinfo without an Academy client worldspawn parse for radar and fog.
- **JK3SP** · excluded · SP_worldspawn runs in game. Clients use configstrings in CG_ParseServerinfo and CG_RegisterEffects rather than parsing separate fogstart and radarrange defaults.
- **JK3MP** · applies · SP_worldspawn - Validate worldspawn order and apply client-visible level defaults before subsequent entity spawns. `cgame/cg_spawn.c:SP_worldspawn`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-cloak-fuel

**Draw cloak energy** · `presentation.cloak-fuel`

Cloak reserve is distinct from Classic Force meters and the item selector.

- **JK2SP** · excluded · Actor cloaking and visibility are distinct from the Academy MP cloakFuel meter. No such resource reaches these CG_Draw2D paths.
- **JK2MP** · excluded · Actor cloaking and visibility are distinct from the Academy MP cloakFuel meter. No such resource reaches these CG_Draw2D paths.
- **JK3SP** · excluded · Actor cloaking and visibility are distinct from the Academy MP cloakFuel meter. No such resource reaches these CG_Draw2D paths.
- **JK3MP** · applies · CG_DrawCloakFuel - Display remaining cloak charge as a conditional HUD bar. `cgame/cg_draw.c:CG_DrawCloakFuel`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-cloud-layer

**Submit world cloud layers** · `presentation.cloud-layer`

Persistent cloud rendering differs from sky-portal camera choice and range fog.

- **JK2SP** · applies · CG_Clouds - Render the campaign cloud entity using its configured shader and origin. `cgame/cg_ents.cpp:CG_Clouds`
- **JK2MP** · excluded · Neither packet-entity switch submits the SP cloud-layer entity. Map sky rendering is separate.
- **JK3SP** · applies · CG_Clouds - Render the campaign cloud entity using its configured shader and origin. `cgame/cg_ents.cpp:CG_Clouds`
- **JK3MP** · excluded · Neither packet-entity switch submits the SP cloud-layer entity. Map sky rendering is separate.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-concussion-beam

**Render the alternate concussion shot** · `presentation.concussion-beam`

WeaponPresentation handles firing feedback. The secondary beam follows its own endpoints and asset.

- **JK2SP** · excluded · Outcast lacks the Academy concussion alternate shot.
- **JK2MP** · excluded · Outcast lacks the Academy concussion alternate shot.
- **JK3SP** · applies · FX_ConcAltShot - Present the alternate concussion trace along the resolved shot segments. `cgame/FX_Concussion.cpp:FX_ConcAltShot`
- **JK3MP** · applies · FX_ConcAltShot - Draw the Academy concussion alternate trace between its shot endpoints. `cgame/fx_bryarpistol.c:FX_ConcAltShot`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-connection-progress

**Report connection and transfer progress** · `presentation.connection-progress`

Q4 connection screens consume transfer data before gameplay loading presentation.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. SCR_DrawScreenField routes connecting states to the shared screen. Only a legacy transition guard is disabled. JK2_MODE uses a save thumbnail or fallback background, not MP download counters. `ui/ui_connect.cpp:UI_DrawConnect`, `ui/ui_connect.cpp:UI_DrawThumbNail`
- **JK2MP** · applies · UI_DisplayDownloadInfo - Report loading, transfer size and remaining time and accept connection screen input. `ui/ui_main.c:UI_DisplayDownloadInfo`, `ui/ui_main.c:UI_DrawConnectScreen`, `ui/ui_main.c:UI_PrintTime`, `ui/ui_main.c:UI_ReadableSize`
- **JK3SP** · applies · UI_DrawConnect draws a menu background. The early local-host gate is under #if 0 and the thumbnail is JK2_MODE only. `ui/ui_connect.cpp:UI_DrawConnect`, `ui/ui_connect.cpp:UI_KeyConnect`, `ui/ui_connect.cpp:UI_UpdateConnectionMessageString`, `ui/ui_connect.cpp:UI_UpdateConnectionString`
- **JK3MP** · applies · UI_DisplayDownloadInfo - Report loading, transfer size and remaining time and accept connection screen input. `ui/ui_main.c:UI_DisplayDownloadInfo`, `ui/ui_main.c:UI_DrawConnectScreen`, `ui/ui_main.c:UI_PrintTime`, `ui/ui_main.c:UI_ReadableSize`

Discovery evidence in [menu compilation and tier scope](jkx-systems-source-inventory.md#menu-compilation-and-tier-scope).

### Scope presentation-continuous-effects

**Refresh continuous entity effects** · `presentation.continuous-effects`

Repeated effects at presentation time differ from one-shot event dispatch and sound tracking.

- **JK2SP** · applies · CG_EntityEffects - Submit continuous entity lighting and audio alongside ordinary model drawing. `cgame/cg_ents.cpp:CG_EntityEffects`
- **JK2MP** · applies · CG_EntityEffects - refresh continuous lighting or loop audio. `cgame/cg_ents.c:CG_EntityEffects`
- **JK3SP** · applies · CG_EntityEffects - Submit continuous entity lighting and audio alongside ordinary model drawing. `cgame/cg_ents.cpp:CG_EntityEffects`
- **JK3MP** · applies · CG_EntityEffects - refresh continuous lighting or loop audio. `cgame/cg_ents.c:CG_EntityEffects`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-corpse-pose

**Preserve a multiplayer corpse pose** · `presentation.corpse-pose`

A snapshot of the live pose seeds the corpse independently of later AF motion.

- **JK2SP** · excluded · SP retains the actual dead actor and poses it from its game entity. There is no network body queue copy.
- **JK2MP** · applies · CG_BodyQueueCopy - Recreate the body queue pose from the source client rather than moving the live actor. `cgame/cg_event.c:CG_BodyQueueCopy`
- **JK3SP** · excluded · SP retains the actual dead actor and poses it from its game entity. There is no network body queue copy.
- **JK3MP** · applies · CG_BodyQueueCopy - Copy skeletal state from the active actor to the body queue for corpse rendering. `cgame/cg_servercmds.c:CG_BodyQueueCopy`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-crosshair-choice

**Select the crosshair graphic** · `presentation.crosshair-choice`

Choosing a setting differs from Classic world projection and target classification.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. UI_OwnerDrawHandleKey wraps the current index and updates cg_drawCrosshair. UI_OwnerDraw paints the selected shader in the JK2_MODE build too. `ui/ui_main.cpp:UI_Crosshair_HandleKey`, `ui/ui_main.cpp:UI_DrawCrosshair`
- **JK2MP** · applies · UI_Crosshair_HandleKey - Cycle and preview the user-selected reticle. `ui/ui_main.c:UI_Crosshair_HandleKey`, `ui/ui_main.c:UI_DrawCrosshair`
- **JK3SP** · applies · UI_Crosshair_HandleKey - Cycle and preview the user-selected reticle. `ui/ui_main.cpp:UI_Crosshair_HandleKey`, `ui/ui_main.cpp:UI_DrawCrosshair`
- **JK3MP** · applies · UI_Crosshair_HandleKey - Cycle and preview the user-selected reticle. `ui/ui_main.c:UI_Crosshair_HandleKey`, `ui/ui_main.c:UI_DrawCrosshair`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-demo-list

**Enumerate and select recorded demos** · `presentation.demo-list`

Q4 demo playback consumes a recording independently of menu enumeration and filtering.

- **JK2SP** · excluded · The SP feeder selection branch for FEEDER_DEMOS is commented out. ReadSaveDirectory selects saved games and the MP demo catalog action is not part of this menu path.
- **JK2MP** · applies · UI_StartDemoLoop - Enumerate recordings and select the demo playback context. `ui/ui_atoms.c:UI_StartDemoLoop`, `ui/ui_main.c:UI_LoadDemos`
- **JK3SP** · excluded · The SP feeder selection branch for FEEDER_DEMOS is commented out. ReadSaveDirectory selects saved games and the MP demo catalog action is not part of this menu path.
- **JK3MP** · applies · InitLoadDemoContext - Enumerate recordings and select the demo playback context. `ui/ui_main.c:InitLoadDemoContext`, `ui/ui_main.c:UI_LoadDemos`, `ui/ui_main.c:UI_LoadDemosInDirectory`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-direct-chat

**Address chat to attacker or target** · `presentation.direct-chat`

Recipient choice precedes DrawMatch message display or voice playback.

- **JK2SP** · excluded · campaign actors are not chat recipients.
- **JK2MP** · applies · CG_TellAttacker_f - Route a tell or voice tell to the tracked attacker or crosshair target. `cgame/cg_consolecmds.c:CG_TellAttacker_f`, `cgame/cg_consolecmds.c:CG_TellTarget_f`, `cgame/cg_consolecmds.c:CG_VoiceTellAttacker_f`, `cgame/cg_consolecmds.c:CG_VoiceTellTarget_f`
- **JK3SP** · excluded · campaign actors are not chat recipients.
- **JK3MP** · applies · CG_TellAttacker_f - Route a tell or voice tell to the tracked attacker or crosshair target. `cgame/cg_consolecmds.c:CG_TellAttacker_f`, `cgame/cg_consolecmds.c:CG_TellTarget_f`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-disintegration

**Stage model disintegration** · `presentation.disintegration`

Render transitions differ from resolving lethal damage and releasing an entity.

- **JK2SP** · applies · Disruption events set timed powerup state for the render passes that dissolve the model. `cgame/cg_event.cpp:CG_EntityEvent`, `cgame/cg_players.cpp:CG_AddRefEntityWithPowerups`
- **JK2MP** · applies · Player and general model rendering handle disruption flags inline before submission. `cgame/cg_players.c:CG_Player`, `cgame/cg_ents.c:CG_General`
- **JK3SP** · applies · Disruption events set timed powerup state for the render passes that dissolve the model. `cgame/cg_event.cpp:CG_EntityEvent`, `cgame/cg_players.cpp:CG_AddRefEntityWithPowerups`
- **JK3MP** · applies · CG_Disintegration - Apply timed disintegration state to rendering separately from death and entity removal. `cgame/cg_ents.c:CG_Disintegration`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-display-input

**Route match display input** · `presentation.display-input`

Cgame team menu capture precedes native GUI widget focus and ordinary gameplay input.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared SP UI captures key and mouse events through its menu input callbacks instead of a separate MP cgame event handler. `ui/ui_main.cpp:_UI_KeyEvent`, `ui/ui_main.cpp:_UI_MouseEvent`
- **JK2MP** · applies · CG_EventHandling - Change menu event ownership and route key or mouse data to active UI. `cgame/cg_newDraw.c:CG_EventHandling`, `cgame/cg_newDraw.c:CG_HideTeamMenu`, `cgame/cg_newDraw.c:CG_KeyEvent`, `cgame/cg_newDraw.c:CG_MouseEvent`
- **JK3SP** · applies · Academy menu key and pointer events reach the active menu through UI callbacks rather than an MP cgame event mode. `ui/ui_main.cpp:_UI_KeyEvent`, `ui/ui_main.cpp:_UI_MouseEvent`
- **JK3MP** · applies · _CG_MouseEvent - Move the shared menu cursor and forward mouse deltas to the current display context. `cgame/cg_main.c:_CG_MouseEvent`, `cgame/cg_newDraw.c:CG_EventHandling`, `cgame/cg_newDraw.c:CG_HideTeamMenu`, `cgame/cg_newDraw.c:CG_KeyEvent`, `cgame/cg_newDraw.c:CG_MouseEvent`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-disruptor-beam

**Draw the primary disruptor beam** · `presentation.disruptor-beam`

The main shot path differs from scoped input, muzzle charge and bolt flight.

- **JK2SP** · applies · FX_DisruptorMainShot - Draw the main disruptor hitscan trace between muzzle and endpoint. `cgame/FX_Disruptor.cpp:FX_DisruptorMainShot`
- **JK2MP** · applies · FX_DisruptorMainShot - Draw the main disruptor hitscan trace between muzzle and endpoint. `cgame/fx_disruptor.c:FX_DisruptorMainShot`
- **JK3SP** · applies · FX_DisruptorMainShot - Draw the main disruptor hitscan trace between muzzle and endpoint. `cgame/FX_Disruptor.cpp:FX_DisruptorMainShot`
- **JK3MP** · applies · FX_DisruptorMainShot - Draw the main disruptor hitscan trace between muzzle and endpoint. `cgame/fx_disruptor.c:FX_DisruptorMainShot`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-duel-opponent

**Show the current duel opponent** · `presentation.duel-opponent`

DrawMatch displays duel information independently of ordered scoreboard rows.

- **JK2SP** · excluded · the campaign has no ranked duel opponent.
- **JK2MP** · applies · CG_DrawEnemyInfo - Show ranked opponent identity and duel health independently from the full scoreboard. `cgame/cg_draw.c:CG_DrawEnemyInfo`
- **JK3SP** · excluded · the campaign has no ranked duel opponent.
- **JK3MP** · applies · CG_DrawDuelistHealth - Show ranked opponent identity and duel health independently from the full scoreboard. `cgame/cg_draw.c:CG_DrawDuelistHealth`, `cgame/cg_draw.c:CG_DrawEnemyInfo`, `cgame/cg_servercmds.c:SetDuelistHealthsFromConfigString`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-bezier

**Update a curved effect segment** · `presentation.effect-bezier`

BSE primitives need separate comparison for moving Bezier controls and segment drawing.

- **JK2SP** · applies · CBezier::Draw - CBezier advances two control points and draws connected segments along the beam instead of a straight sprite. `cgame/FxPrimitives.cpp:CBezier::Draw`, `cgame/FxPrimitives.cpp:CBezier::DrawSegment`, `cgame/FxPrimitives.cpp:CBezier::Update`, `cgame/FxPrimitives.h:CBezier`, `cgame/FxPrimitives.h:SetControlPoints`, `cgame/FxPrimitives.h:SetControlVel`, `cgame/FxPrimitives.h:~CBezier`, `cgame/FxUtil.cpp:FX_AddBezier`
- **JK2MP** · applies · Disruptor miss submits smoke control points to FX_AddBezier for client CBezier::Draw. `cgame/fx_disruptor.c:FX_DisruptorAltMiss`
- **JK3SP** · applies · CBezier::Draw - CBezier advances two control points and draws connected segments along the beam instead of a straight sprite. `cgame/FxPrimitives.cpp:CBezier::Draw`, `cgame/FxPrimitives.cpp:CBezier::DrawSegment`, `cgame/FxPrimitives.cpp:CBezier::Update`, `cgame/FxPrimitives.h:CBezier`, `cgame/FxPrimitives.h:SetControlPoints`, `cgame/FxPrimitives.h:SetControlVel`, `cgame/FxPrimitives.h:~CBezier`, `cgame/FxUtil.cpp:FX_AddBezier`
- **JK3MP** · applies · Disruptor miss submits smoke control points to FX_AddBezier for client CBezier::Draw. `cgame/fx_disruptor.c:FX_DisruptorAltMiss`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-collision

**Resolve particle impacts and rebound** · `presentation.effect-collision`

BSE particle motion and secondary impact emission differ from gameplay projectile collision.

- **JK2SP** · applies · CParticle::UpdateOrigin - Integrate particle motion and resolve bounds, elasticity and secondary impact FX in CParticle::UpdateOrigin. `cgame/FxPrimitives.cpp:CParticle::UpdateOrigin`, `cgame/FxPrimitives.h:SetAccel`, `cgame/FxPrimitives.h:SetElasticity`, `cgame/FxPrimitives.h:SetGravity`, `cgame/FxPrimitives.h:SetImpactFxID`, `cgame/FxPrimitives.h:SetMax`, `cgame/FxPrimitives.h:SetMin`, `cgame/FxPrimitives.h:SetVel`, `cgame/FxPrimitives.h:UpdateVelocity`, `cgame/FxSystem.cpp:SFxHelper::Trace`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAcceleration`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseElasticity`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseGravity`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseImpactFxStrings`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseMax`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseMin`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseVelocity`
- **JK2MP** · applies · Glass shards supply bounce and delayed motion to FX_AddPoly. Client CParticle::UpdateOrigin owns collision checks. `cgame/cg_effects.c:CG_DoGlassQuad`
- **JK3SP** · applies · CParticle::UpdateOrigin - Integrate particle motion and resolve bounds, elasticity and secondary impact FX in CParticle::UpdateOrigin. `cgame/FxPrimitives.cpp:CParticle::UpdateOrigin`, `cgame/FxPrimitives.h:SetAccel`, `cgame/FxPrimitives.h:SetElasticity`, `cgame/FxPrimitives.h:SetGravity`, `cgame/FxPrimitives.h:SetImpactFxID`, `cgame/FxPrimitives.h:SetMax`, `cgame/FxPrimitives.h:SetMin`, `cgame/FxPrimitives.h:SetVel`, `cgame/FxPrimitives.h:UpdateVelocity`, `cgame/FxSystem.cpp:SFxHelper::G2Trace`, `cgame/FxSystem.cpp:SFxHelper::Trace`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAcceleration`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseElasticity`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseGravity`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseImpactFxStrings`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseMax`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseMin`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseVelocity`
- **JK3MP** · applies · Glass shards supply bounce and delayed motion to FX_AddPoly. Client CParticle::UpdateOrigin owns collision checks. `cgame/cg_effects.c:CG_DoGlassQuad`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-curves

**Evaluate particle color and size envelopes** · `presentation.effect-curves`

BSE envelopes vary over particle age separately from screen message fading.

- **JK2SP** · applies · CParticle::UpdateAlpha - Particle updates evaluate color, size and alpha independently from normalized age, flags and supplied endpoint parameters. `cgame/FxPrimitives.cpp:CParticle::UpdateAlpha`, `cgame/FxPrimitives.cpp:CParticle::UpdateRGB`, `cgame/FxPrimitives.cpp:CParticle::UpdateSize`, `cgame/FxPrimitives.cpp:ClampVec`, `cgame/FxPrimitives.h:SetAlphaEnd`, `cgame/FxPrimitives.h:SetAlphaParm`, `cgame/FxPrimitives.h:SetAlphaStart`, `cgame/FxPrimitives.h:SetRGBEnd@1`, `cgame/FxPrimitives.h:SetRGBEnd@2`, `cgame/FxPrimitives.h:SetRGBParm@1`, `cgame/FxPrimitives.h:SetRGBParm@2`, `cgame/FxPrimitives.h:SetRGBStart@1`, `cgame/FxPrimitives.h:SetRGBStart@2`, `cgame/FxPrimitives.h:SetSizeEnd@1`, `cgame/FxPrimitives.h:SetSizeEnd@2`, `cgame/FxPrimitives.h:SetSizeParm@1`, `cgame/FxPrimitives.h:SetSizeParm@2`, `cgame/FxPrimitives.h:SetSizeStart@1`, `cgame/FxPrimitives.h:SetSizeStart@2`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlpha`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlphaEnd`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlphaFlags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlphaParm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlphaStart`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGB`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGBEnd`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGBFlags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGBParm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGBStart`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSizeEnd`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSizeFlags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSizeParm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSizeStart`
- **JK2MP** · applies · Beam smoke and glass feed size, RGB and alpha endpoints to client particle interpolation. `cgame/cg_effects.c:CG_DoGlassQuad`
- **JK3SP** · applies · CParticle::UpdateAlpha - Particle updates evaluate color, size and alpha independently from normalized age, flags and supplied endpoint parameters. `cgame/FxPrimitives.cpp:CParticle::UpdateAlpha`, `cgame/FxPrimitives.cpp:CParticle::UpdateRGB`, `cgame/FxPrimitives.cpp:CParticle::UpdateSize`, `cgame/FxPrimitives.cpp:ClampVec`, `cgame/FxPrimitives.h:SetAlphaEnd`, `cgame/FxPrimitives.h:SetAlphaParm`, `cgame/FxPrimitives.h:SetAlphaStart`, `cgame/FxPrimitives.h:SetRGBEnd@1`, `cgame/FxPrimitives.h:SetRGBEnd@2`, `cgame/FxPrimitives.h:SetRGBParm@1`, `cgame/FxPrimitives.h:SetRGBParm@2`, `cgame/FxPrimitives.h:SetRGBStart@1`, `cgame/FxPrimitives.h:SetRGBStart@2`, `cgame/FxPrimitives.h:SetSizeEnd@1`, `cgame/FxPrimitives.h:SetSizeEnd@2`, `cgame/FxPrimitives.h:SetSizeParm@1`, `cgame/FxPrimitives.h:SetSizeParm@2`, `cgame/FxPrimitives.h:SetSizeStart@1`, `cgame/FxPrimitives.h:SetSizeStart@2`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlpha`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlphaEnd`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlphaFlags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlphaParm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseAlphaStart`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGB`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGBEnd`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGBFlags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGBParm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseRGBStart`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSizeEnd`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSizeFlags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSizeParm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSizeStart`
- **JK3MP** · applies · Beam smoke and glass feed size, RGB and alpha endpoints to client particle interpolation. `cgame/cg_effects.c:CG_DoGlassQuad`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-cylinder

**Draw a cylinder with varying end widths** · `presentation.effect-cylinder`

Independent end radius interpolation differs from constant-width line primitives in effect playback.

- **JK2SP** · applies · CCylinder::Draw - CCylinder interpolates the second radius independently of beam length and first radius. `cgame/FxPrimitives.cpp:CCylinder::Draw`, `cgame/FxPrimitives.cpp:CCylinder::Update`, `cgame/FxPrimitives.cpp:CCylinder::UpdateSize2`, `cgame/FxPrimitives.h:CCylinder`, `cgame/FxPrimitives.h:SetSize2End`, `cgame/FxPrimitives.h:SetSize2Parm`, `cgame/FxPrimitives.h:SetSize2Start`, `cgame/FxPrimitives.h:~CCylinder`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2End`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2Flags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2Parm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2Start`, `cgame/FxUtil.cpp:FX_AddCylinder`
- **JK2MP** · applies · The scheduled FX pass reaches CFxScheduler::CreateEffect and FX_AddCylinder. CCylinder interpolates the second radius before drawing. `cgame/cg_view.c:CG_DrawActiveFrame`
- **JK3SP** · applies · CCylinder::Draw - CCylinder interpolates the second radius independently of beam length and first radius. `cgame/FxPrimitives.cpp:CCylinder::Draw`, `cgame/FxPrimitives.cpp:CCylinder::Update`, `cgame/FxPrimitives.cpp:CCylinder::UpdateSize2`, `cgame/FxPrimitives.h:CCylinder`, `cgame/FxPrimitives.h:SetSize2End`, `cgame/FxPrimitives.h:SetSize2Parm`, `cgame/FxPrimitives.h:SetSize2Start`, `cgame/FxPrimitives.h:~CCylinder`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2End`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2Flags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2Parm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseSize2Start`, `cgame/FxUtil.cpp:FX_AddCylinder`
- **JK3MP** · applies · The scheduled FX pass reaches CFxScheduler::CreateEffect and FX_AddCylinder. CCylinder interpolates the second radius before drawing. `cgame/cg_view.c:CG_DrawActiveFrame`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-death

**Emit child effects on expiration** · `presentation.effect-death`

Effect retirement must distinguish natural death from impact-triggered termination.

- **JK2SP** · applies · CParticle::Die - Emit a child at particle death only under FX_DEATH_RUNS_FX without duplicate kill-on-impact playback. `cgame/FxPrimitives.cpp:CParticle::Die`, `cgame/FxPrimitives.h:SetDeathFxID`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseDeathFxStrings`
- **JK2MP** · applies · The client FX pass retires particles. CParticle::Die runs FX_DEATH_RUNS_FX except for kill-on-impact. `cgame/cg_view.c:CG_DrawActiveFrame`
- **JK3SP** · applies · CParticle::Die - Emit a child at particle death only under FX_DEATH_RUNS_FX without duplicate kill-on-impact playback. `cgame/FxPrimitives.cpp:CParticle::Die`, `cgame/FxPrimitives.h:SetDeathFxID`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseDeathFxStrings`
- **JK3MP** · applies · The client FX pass retires particles. CParticle::Die runs FX_DEATH_RUNS_FX except for kill-on-impact. `cgame/cg_view.c:CG_DrawActiveFrame`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-delay

**Schedule delayed effect instances** · `presentation.effect-delay`

BSE scheduling and count selection follow initial effect registration and precede primitive updates.

- **JK2SP** · applies · CFxScheduler::AddScheduledEffects - AddScheduledEffects checks due times, attachment transforms and portal status before creating a queued effect. `cgame/FxScheduler.cpp:CFxScheduler::AddScheduledEffects`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseCount`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseDelay`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLife`
- **JK2MP** · applies · The frame invokes trap_FX_AddScheduledEffects and the client scheduler services delayed effects. `cgame/cg_view.c:CG_DrawActiveFrame`
- **JK3SP** · applies · CFxScheduler::AddScheduledEffects - AddScheduledEffects checks due times, attachment transforms and portal status before creating a queued effect. `cgame/FxScheduler.cpp:CFxScheduler::AddScheduledEffects`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseCount`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseDelay`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLife`
- **JK3MP** · applies · Client scheduler receives separate portal and ordinary frame passes for due effects. `cgame/cg_view.c:CG_DrawActiveFrame`, `cgame/cg_view.c:CG_DrawSkyBoxPortal`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-electricity

**Vary electrical effect segments** · `presentation.effect-electricity`

Primitive chaos and endpoint variation differ from choosing the actor hit by Force lightning.

- **JK2SP** · applies · CElectricity::Draw - CElectricity sets beam chaos and animates width and color before drawing the electrical primitive. `cgame/FxPrimitives.cpp:CElectricity::Draw`, `cgame/FxPrimitives.cpp:CElectricity::Initialize`, `cgame/FxPrimitives.cpp:CElectricity::Update`, `cgame/FxPrimitives.h:CElectricity`, `cgame/FxPrimitives.h:SetChaos`, `cgame/FxPrimitives.h:~CElectricity`, `cgame/FxUtil.cpp:FX_AddElectricity`
- **JK2MP** · applies · The scheduled pass reaches FX_AddElectricity through CFxScheduler::CreateEffect and draws client CElectricity. `cgame/cg_view.c:CG_DrawActiveFrame`
- **JK3SP** · applies · CElectricity::Draw - CElectricity sets beam chaos and animates width and color before drawing the electrical primitive. `cgame/FxPrimitives.cpp:CElectricity::Draw`, `cgame/FxPrimitives.cpp:CElectricity::Initialize`, `cgame/FxPrimitives.cpp:CElectricity::Update`, `cgame/FxPrimitives.h:CElectricity`, `cgame/FxPrimitives.h:SetChaos`, `cgame/FxPrimitives.h:~CElectricity`, `cgame/FxUtil.cpp:FX_AddElectricity`
- **JK3MP** · applies · Electrocution chooses bolt endpoints and submits timed electricity through FX_AddElectricity. `cgame/cg_players.c:CG_ForceElectrocution`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-emission

**Emit particles along a moving trajectory** · `presentation.effect-emission`

Emitter density and motion history govern child creation after BSE effect startup.

- **JK2SP** · applies · CEmitter::Draw - CEmitter tracks prior origin, velocity and angle and emits child effects along movement using density and variance. `cgame/FxPrimitives.cpp:CEmitter::Draw`, `cgame/FxPrimitives.cpp:CEmitter::Update`, `cgame/FxPrimitives.cpp:CEmitter::UpdateAngles`, `cgame/FxPrimitives.h:CEmitter`, `cgame/FxPrimitives.h:SetAngleDelta`, `cgame/FxPrimitives.h:SetAngles`, `cgame/FxPrimitives.h:SetDensity`, `cgame/FxPrimitives.h:SetEmitterFxID`, `cgame/FxPrimitives.h:SetLastOrg`, `cgame/FxPrimitives.h:SetLastVel`, `cgame/FxPrimitives.h:SetVariance`, `cgame/FxPrimitives.h:~CEmitter`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseDensity`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseEmitterFxStrings`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseVariance`, `cgame/FxUtil.cpp:FX_AddEmitter`
- **JK2MP** · applies · The scheduled pass emits FX_AddEmitter primitives. Client CEmitter::Draw drives further emission. `cgame/cg_view.c:CG_DrawActiveFrame`
- **JK3SP** · applies · CEmitter::Draw - CEmitter tracks prior origin, velocity and angle and emits child effects along movement using density and variance. `cgame/FxPrimitives.cpp:CEmitter::Draw`, `cgame/FxPrimitives.cpp:CEmitter::Update`, `cgame/FxPrimitives.cpp:CEmitter::UpdateAngles`, `cgame/FxPrimitives.h:CEmitter`, `cgame/FxPrimitives.h:SetAngleDelta`, `cgame/FxPrimitives.h:SetAngles`, `cgame/FxPrimitives.h:SetDensity`, `cgame/FxPrimitives.h:SetEmitterFxID`, `cgame/FxPrimitives.h:SetLastOrg`, `cgame/FxPrimitives.h:SetLastVel`, `cgame/FxPrimitives.h:SetVariance`, `cgame/FxPrimitives.h:~CEmitter`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseDensity`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseEmitterFxStrings`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseVariance`, `cgame/FxUtil.cpp:FX_AddEmitter`
- **JK3MP** · applies · The scheduled pass emits FX_AddEmitter primitives. Client CEmitter::Draw drives further emission. `cgame/cg_view.c:CG_DrawActiveFrame`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-flash

**Scale a flash by visibility** · `presentation.effect-flash`

A primitive flash uses view-dependent intensity apart from camera damage feedback.

- **JK2SP** · applies · CFlash::Draw - CFlash computes a camera-relative sprite and updates its visibility rather than lighting the world. `cgame/FxPrimitives.cpp:CFlash::Draw`, `cgame/FxPrimitives.cpp:CFlash::Init`, `cgame/FxPrimitives.cpp:CFlash::Update`, `cgame/FxPrimitives.h:CFlash`, `cgame/FxPrimitives.h:~CFlash`, `cgame/FxUtil.cpp:FX_AddFlash`
- **JK2MP** · applies · Scheduled flash primitives reach client CFlash::Draw via CFxScheduler::CreateEffect and FX_AddFlash. `cgame/cg_view.c:CG_DrawActiveFrame`
- **JK3SP** · applies · CFlash::Draw - CFlash computes a camera-relative sprite and updates its visibility rather than lighting the world. `cgame/FxPrimitives.cpp:CFlash::Draw`, `cgame/FxPrimitives.cpp:CFlash::Init`, `cgame/FxPrimitives.cpp:CFlash::Update`, `cgame/FxPrimitives.h:CFlash`, `cgame/FxPrimitives.h:~CFlash`, `cgame/FxUtil.cpp:FX_AddFlash`
- **JK3MP** · applies · Scheduled flash primitives reach client CFlash::Draw via CFxScheduler::CreateEffect and FX_AddFlash. `cgame/cg_view.c:CG_DrawActiveFrame`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-lifetime

**Allocate and retire transient effect slots** · `presentation.effect-lifetime`

Pool exhaustion, cleanup and recycling differ from requesting a converted effect.

- **JK2SP** · applies · FX_ActiveFx - Allocate, advance or free active effect slots and reset the transient pool on stop. `cgame/FxUtil.cpp:FX_ActiveFx`, `cgame/FxUtil.cpp:FX_Add`, `cgame/FxUtil.cpp:FX_Free`, `cgame/FxUtil.cpp:FX_FreeMember`, `cgame/FxUtil.cpp:FX_Init`, `cgame/FxUtil.cpp:FX_Stop`, `cgame/cg_localents.cpp:CG_AddQuad`, `cgame/cg_localents.cpp:CG_AddSprite`, `cgame/cg_localents.cpp:CG_InitLocalEntities`
- **JK2MP** · applies · CG_AddRefEntity - Initialize temporary entity storage and submit valid local quads, render entities and sprites until expiry. `cgame/cg_localents.c:CG_AddRefEntity`, `cgame/cg_localents.c:CG_InitLocalEntities`
- **JK3SP** · applies · FX_ActiveFx - Allocate, advance or free active effect slots and reset the transient pool on stop. `cgame/FxUtil.cpp:FX_ActiveFx`, `cgame/FxUtil.cpp:FX_Add`, `cgame/FxUtil.cpp:FX_Free`, `cgame/FxUtil.cpp:FX_FreeMember`, `cgame/FxUtil.cpp:FX_Init`, `cgame/FxUtil.cpp:FX_Stop`, `cgame/cg_localents.cpp:CG_AddQuad`, `cgame/cg_localents.cpp:CG_AddSprite`, `cgame/cg_localents.cpp:CG_InitLocalEntities`
- **JK3MP** · applies · CG_AddRefEntity - Initialize temporary entity storage and submit valid local quads, render entities and sprites until expiry. `cgame/cg_localents.c:CG_AddRefEntity`, `cgame/cg_localents.c:CG_InitLocalEntities`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-light

**Animate transient effect lights** · `presentation.effect-light`

Effect light radius and color change over time independently of world light styles.

- **JK2SP** · applies · CLight::Update - CLight updates size and RGB with age and submits the light independently of visible particles. `cgame/FxPrimitives.cpp:CLight::Update`, `cgame/FxPrimitives.cpp:CLight::UpdateRGB`, `cgame/FxPrimitives.cpp:CLight::UpdateSize`, `cgame/FxPrimitives.h:CLight`, `cgame/FxPrimitives.h:~CLight`, `cgame/FxSystem.cpp:SFxHelper::AddLightToScene`, `cgame/FxUtil.cpp:FX_AddLight`, `cgame/cg_localents.cpp:CG_AddLocalLight`
- **JK2MP** · applies · Client FX_AddLight reaches CLight size and color updates. Local explosions also vary light intensity with elapsed life. `cgame/cg_view.c:CG_DrawActiveFrame`, `cgame/cg_localents.c:CG_AddExplosion`
- **JK3SP** · applies · CLight::Update - CLight updates size and RGB with age and submits the light independently of visible particles. `cgame/FxPrimitives.cpp:CLight::Update`, `cgame/FxPrimitives.cpp:CLight::UpdateRGB`, `cgame/FxPrimitives.cpp:CLight::UpdateSize`, `cgame/FxPrimitives.h:CLight`, `cgame/FxPrimitives.h:~CLight`, `cgame/FxSystem.cpp:SFxHelper::AddLightToScene`, `cgame/FxUtil.cpp:FX_AddLight`, `cgame/cg_localents.cpp:CG_AddLocalLight`
- **JK3MP** · applies · Client FX_AddLight reaches CLight size and color updates. Local explosions also vary light intensity with elapsed life. `cgame/cg_view.c:CG_DrawActiveFrame`, `cgame/cg_localents.c:CG_AddExplosion`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-line

**Size and orient finite effect lines** · `presentation.effect-line`

Line width and endpoint rules differ from persistent entity beams submitted by Present.

- **JK2SP** · applies · CLine::Cull - CLine culls and draws an animated segment with separate endpoints. `cgame/FxPrimitives.cpp:CLine::Cull`, `cgame/FxPrimitives.cpp:CLine::Draw`, `cgame/FxPrimitives.cpp:CLine::Update`, `cgame/FxPrimitives.h:CLine`, `cgame/FxPrimitives.h:~CLine`, `cgame/FxUtil.cpp:FX_AddLine@1`, `cgame/FxUtil.cpp:FX_AddLine@2`, `cgame/FxUtil.cpp:FX_AddLine@3`, `cgame/FxUtil.cpp:FX_AddLine@4`, `cgame/cg_localents.cpp:CG_AddLine`
- **JK2MP** · applies · CG_AddLine - Submit straight or oriented line endpoints and interpolate width or opacity during their lifetime. `cgame/cg_localents.c:CG_AddLine`, `cgame/cg_localents.c:CG_AddOLine`
- **JK3SP** · applies · CLine::Cull - CLine culls and draws an animated segment with separate endpoints. `cgame/FxPrimitives.cpp:CLine::Cull`, `cgame/FxPrimitives.cpp:CLine::Draw`, `cgame/FxPrimitives.cpp:CLine::Update`, `cgame/FxPrimitives.h:CLine`, `cgame/FxPrimitives.h:~CLine`, `cgame/FxUtil.cpp:FX_AddLine@1`, `cgame/FxUtil.cpp:FX_AddLine@2`, `cgame/FxUtil.cpp:FX_AddLine@3`, `cgame/cg_localents.cpp:CG_AddLine`
- **JK3MP** · applies · CG_AddLine - Submit straight or oriented line endpoints and interpolate width or opacity during their lifetime. `cgame/cg_localents.c:CG_AddLine`, `cgame/cg_localents.c:CG_AddOLine`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-loop

**Repeat and cancel scheduled effects** · `presentation.effect-loop`

Live loop renewal and termination precede any looped-fx-restore save operation.

- **JK2SP** · excluded · Outcast schedulers play delayed primitives and retire one-shot records without the Academy bolted replay list or its repeat deadline.
- **JK2MP** · excluded · Outcast schedulers play delayed primitives and retire one-shot records without the Academy bolted replay list or its repeat deadline.
- **JK3SP** · applies · CFxScheduler::AddLoopedEffects - Match a repeating effect by identifier and attachment, replay on its deadline and cancel on request, separately from restoring a save. `cgame/FxScheduler.cpp:CFxScheduler::AddLoopedEffects`, `cgame/FxScheduler.cpp:CFxScheduler::ScheduleLoopedEffect`, `cgame/FxScheduler.cpp:CFxScheduler::StopEffect`
- **JK3MP** · applies · Blade effects pass loop time -1 to FX_PlayBoltedEffectID. Nonportal scheduled FX service AddLoopedEffects. `cgame/cg_view.c:CG_DrawActiveFrame`, `cgame/cg_players.c:CG_AddSaberBlade`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-oriented-particle

**Orient particles to authored normals** · `presentation.effect-oriented-particle`

Directional sprites require a distinct basis from ordinary camera-facing BSE particles.

- **JK2SP** · applies · COrientedParticle::Cull - COrientedParticle offsets and orients a sprite by its normal and applies primitive culling. `cgame/FxPrimitives.cpp:COrientedParticle::Cull`, `cgame/FxPrimitives.cpp:COrientedParticle::Draw`, `cgame/FxPrimitives.cpp:COrientedParticle::Update`, `cgame/FxPrimitives.h:COrientedParticle`, `cgame/FxPrimitives.h:SetNormal@1`, `cgame/FxPrimitives.h:SetNormal@2`, `cgame/FxPrimitives.h:~COrientedParticle`, `cgame/FxUtil.cpp:FX_AddOrientedParticle`, `cgame/FxUtil.cpp:FX_AddQuad`
- **JK2MP** · applies · Scheduled FX_AddOrientedParticle creates client COrientedParticle with separate facing, cull and draw decisions. `cgame/cg_view.c:CG_DrawActiveFrame`
- **JK3SP** · applies · COrientedParticle::Cull - COrientedParticle offsets and orients a sprite by its normal and applies primitive culling. `cgame/FxPrimitives.cpp:COrientedParticle::Cull`, `cgame/FxPrimitives.cpp:COrientedParticle::Draw`, `cgame/FxPrimitives.cpp:COrientedParticle::Update`, `cgame/FxPrimitives.h:COrientedParticle`, `cgame/FxPrimitives.h:SetNormal@1`, `cgame/FxPrimitives.h:SetNormal@2`, `cgame/FxPrimitives.h:SetNormalOffset`, `cgame/FxPrimitives.h:~COrientedParticle`, `cgame/FxUtil.cpp:FX_AddOrientedParticle`, `cgame/FxUtil.cpp:FX_AddQuad`
- **JK3MP** · applies · Scheduled FX_AddOrientedParticle creates client COrientedParticle with separate facing, cull and draw decisions. `cgame/cg_view.c:CG_DrawActiveFrame`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-polygon

**Rotate transient polygon effects** · `presentation.effect-polygon`

Polygon rotation and timed motion differ from spawning glass fragments or projecting decals.

- **JK2SP** · applies · CPoly::CalcRotateMatrix - CPoly uses its motion timestamp, transformed vertices and rotation matrix to animate and cull the polygon. `cgame/FxPrimitives.cpp:CPoly::CalcRotateMatrix`, `cgame/FxPrimitives.cpp:CPoly::Cull`, `cgame/FxPrimitives.cpp:CPoly::Draw`, `cgame/FxPrimitives.cpp:CPoly::PolyInit`, `cgame/FxPrimitives.cpp:CPoly::Rotate`, `cgame/FxPrimitives.cpp:CPoly::Update`, `cgame/FxPrimitives.h:CPoly`, `cgame/FxPrimitives.h:GetMotionTimeStamp`, `cgame/FxPrimitives.h:SetMotionTimeStamp`, `cgame/FxPrimitives.h:SetNumVerts`, `cgame/FxPrimitives.h:SetOldTime`, `cgame/FxPrimitives.h:~CPoly`, `cgame/FxUtil.cpp:FX_AddPoly`
- **JK2MP** · applies · Glass breakage supplies rotating textured vertices to FX_AddPoly. Client CPoly handles draw and cull. `cgame/cg_effects.c:CG_DoGlassQuad`
- **JK3SP** · applies · CPoly::CalcRotateMatrix - CPoly uses its motion timestamp, transformed vertices and rotation matrix to animate and cull the polygon. `cgame/FxPrimitives.cpp:CPoly::CalcRotateMatrix`, `cgame/FxPrimitives.cpp:CPoly::Cull`, `cgame/FxPrimitives.cpp:CPoly::Draw`, `cgame/FxPrimitives.cpp:CPoly::PolyInit`, `cgame/FxPrimitives.cpp:CPoly::Rotate`, `cgame/FxPrimitives.cpp:CPoly::Update`, `cgame/FxPrimitives.h:CPoly`, `cgame/FxPrimitives.h:GetMotionTimeStamp`, `cgame/FxPrimitives.h:SetMotionTimeStamp`, `cgame/FxPrimitives.h:SetNumVerts`, `cgame/FxPrimitives.h:SetOldTime`, `cgame/FxPrimitives.h:~CPoly`, `cgame/FxUtil.cpp:FX_AddPoly`
- **JK3MP** · applies · Glass breakage supplies rotating textured vertices to FX_AddPoly. Client CPoly handles draw and cull. `cgame/cg_effects.c:CG_DoGlassQuad`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-tail

**Compute a moving tail endpoint** · `presentation.effect-tail`

Prior origin and animated length determine the moving endpoint independently of ordinary line interpolation.

- **JK2SP** · applies · CTail::CalcNewEndpoint - CTail retains the previous origin and recomputes endpoint and animated length, respecting freeze. `cgame/FxPrimitives.cpp:CTail::CalcNewEndpoint`, `cgame/FxPrimitives.cpp:CTail::Cull`, `cgame/FxPrimitives.cpp:CTail::Draw`, `cgame/FxPrimitives.cpp:CTail::Update`, `cgame/FxPrimitives.cpp:CTail::UpdateLength`, `cgame/FxPrimitives.h:CTail`, `cgame/FxPrimitives.h:SetLengthEnd`, `cgame/FxPrimitives.h:SetLengthParm`, `cgame/FxPrimitives.h:SetLengthStart`, `cgame/FxPrimitives.h:~CTail`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLength`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLengthEnd`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLengthFlags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLengthParm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLengthStart`, `cgame/FxUtil.cpp:FX_AddTail@1`, `cgame/FxUtil.cpp:FX_AddTail@2`
- **JK2MP** · applies · Scheduled FX_AddTail reaches client CTail::CalcNewEndpoint as the trail advances. `cgame/cg_view.c:CG_DrawActiveFrame`
- **JK3SP** · applies · CTail::CalcNewEndpoint - CTail retains the previous origin and recomputes endpoint and animated length, respecting freeze. `cgame/FxPrimitives.cpp:CTail::CalcNewEndpoint`, `cgame/FxPrimitives.cpp:CTail::Cull`, `cgame/FxPrimitives.cpp:CTail::Draw`, `cgame/FxPrimitives.cpp:CTail::Update`, `cgame/FxPrimitives.cpp:CTail::UpdateLength`, `cgame/FxPrimitives.h:CTail`, `cgame/FxPrimitives.h:SetLengthEnd`, `cgame/FxPrimitives.h:SetLengthParm`, `cgame/FxPrimitives.h:SetLengthStart`, `cgame/FxPrimitives.h:~CTail`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLength`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLengthEnd`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLengthFlags`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLengthParm`, `cgame/FxTemplate.cpp:CPrimitiveTemplate::ParseLengthStart`, `cgame/FxUtil.cpp:FX_AddTail`
- **JK3MP** · applies · Scheduled FX_AddTail reaches client CTail::CalcNewEndpoint as the trail advances. `cgame/cg_view.c:CG_DrawActiveFrame`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-effect-trail

**Submit a fading trail strip** · `presentation.effect-trail`

A strip spans sample points independently of velocity-derived tails or gameplay saber sweeps.

- **JK2SP** · applies · CTrail::Draw - CTrail fades a strip according to remaining lifetime and emits connected vertices. `cgame/FxPrimitives.cpp:CTrail::Draw`, `cgame/FxPrimitives.cpp:CTrail::Update`, `cgame/FxPrimitives.h:CTrail`, `cgame/FxPrimitives.h:~CTrail`
- **JK2MP** · applies · Blade sample positions feed FX_AddPrimitive for fading strips rendered by client CTrail. `cgame/cg_players.c:CG_AddSaberBlade`
- **JK3SP** · applies · CTrail::Draw - CTrail fades a strip according to remaining lifetime and emits connected vertices. `cgame/FxPrimitives.cpp:CTrail::Draw`, `cgame/FxPrimitives.cpp:CTrail::Update`, `cgame/FxPrimitives.h:CTrail`, `cgame/FxPrimitives.h:~CTrail`
- **JK3MP** · applies · Blade sample positions feed FX_AddPrimitive for fading strips rendered by client CTrail. `cgame/cg_players.c:CG_AddSaberBlade`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-entity-events

**Filter repeated entity events** · `presentation.entity-events`

Event-only entities and duplicate checks precede presentation. Player event ring replay is distinct.

- **JK2SP** · applies · CG_CheckEvents - Filter repeated and event-only entity events before dispatching client feedback. `cgame/cg_event.cpp:CG_CheckEvents`
- **JK2MP** · applies · CG_InClientBitflags - Check whether the client falls within the replicated event recipient mask. `cgame/cg_event.c:CG_CheckEvents`, `cgame/cg_event.c:CG_InClientBitflags`
- **JK3SP** · applies · CG_CheckEvents - Filter repeated and event-only entity events before dispatching client feedback. `cgame/cg_event.cpp:CG_CheckEvents`
- **JK3MP** · applies · CG_InClientBitflags - Check whether the client falls within the replicated event recipient mask. `cgame/cg_event.c:CG_CheckEvents`, `cgame/cg_event.c:CG_InClientBitflags`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-entity-interpolation

**Interpolate entity poses** · `presentation.entity-interpolation`

Render interpolation between snapshots differs from native Q4 prediction and platform compensation.

- **JK2SP** · applies · CG_CalcEntityLerpPositions@1 - Interpolate entity poses across snapshots or evaluate trajectories, including the mover-adjusted position. `cgame/cg_ents.cpp:CG_CalcEntityLerpPositions@1`
- **JK2MP** · applies · CG_CalcEntityLerpPositions - Interpolate entity poses across snapshots or evaluate trajectories, including the mover-adjusted position. `cgame/cg_ents.c:CG_CalcEntityLerpPositions`, `cgame/cg_ents.c:CG_InterpolateEntityPosition`
- **JK3SP** · applies · CG_CalcEntityLerpPositions@1 - Interpolate entity poses across snapshots or evaluate trajectories, including the mover-adjusted position. `cgame/cg_ents.cpp:CG_CalcEntityLerpPositions@1`
- **JK3MP** · applies · CG_CalcEntityLerpPositions - Interpolate entity poses across snapshots or evaluate trajectories, including the mover-adjusted position. `cgame/cg_ents.c:CG_CalcEntityLerpPositions`, `cgame/cg_ents.c:CG_InterpolateEntityPosition`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-entity-light

**Cycle authored light fades** · `presentation.entity-light`

CG_DLightThink uses per-entity fade and wait phases distinct from global CG_RunLightStyles patterns.

- **JK2SP** · applies · CG_DLightThink updates a light by fade percentage, waits and pulser state. `cgame/cg_ents.cpp:CG_DLightThink`
- **JK2MP** · excluded · CG_RunLightStyles advances global RGB styles under presentation.light-styles. There is no separate per-entity CG_DLightThink fade callback.
- **JK3SP** · applies · CG_DLightThink updates a light by fade percentage, waits and pulser state. `cgame/cg_ents.cpp:CG_DLightThink`
- **JK3MP** · excluded · CG_RunLightStyles advances global RGB styles under presentation.light-styles. There is no separate per-entity CG_DLightThink fade callback.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-explosion-sprite

**Spawn timed explosion sprites** · `presentation.explosion-sprite`

BSE effect start is a separate step from orienting and timing the sprite.

- **JK2SP** · excluded · SP CG_ExplosionEffects drives shake and model explosions use authored FX. There is no MP local sprite explosion constructor and lifespan record.
- **JK2MP** · applies · CG_MakeExplosion - Initialize the timed surface explosion model or sprite from the impact position and direction. `cgame/cg_effects.c:CG_MakeExplosion`, `cgame/cg_localents.c:CG_AddExplosion`, `cgame/cg_localents.c:CG_AddSpriteExplosion`
- **JK3SP** · excluded · SP CG_ExplosionEffects drives shake and model explosions use authored FX. There is no MP local sprite explosion constructor and lifespan record.
- **JK3MP** · applies · CG_MakeExplosion - Initialize the timed surface explosion model or sprite from the impact position and direction. `cgame/cg_effects.c:CG_MakeExplosion`, `cgame/cg_localents.c:CG_AddExplosion`, `cgame/cg_localents.c:CG_AddSpriteExplosion`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-explosion-view

**Scale blast feedback by distance** · `presentation.explosion-view`

View distance controls intensity before shake. Damage and knockback stay independent.

- **JK2SP** · applies · CG_ExplosionEffects - Scale blast presentation by viewer distance and intensity before requesting view effects. `cgame/cg_effects.cpp:CG_ExplosionEffects`
- **JK2MP** · applies · CG_ExplosionEffects - Scale blast presentation by viewer distance and intensity before requesting view effects. `cgame/cg_effects.c:CG_ExplosionEffects`
- **JK3SP** · applies · CG_ExplosionEffects - Scale blast presentation by viewer distance and intensity before requesting view effects. `cgame/cg_effects.cpp:CG_ExplosionEffects`
- **JK3MP** · applies · CG_ExplosionEffects - Scale blast presentation by viewer distance and intensity before requesting view effects. `cgame/cg_effects.c:CG_ExplosionEffects`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-fall-audio

**Select landing impact audio** · `presentation.fall-audio`

Fall delta and death state choose sound before StartSound. Dry landing particles are separate.

- **JK2SP** · applies · The short, medium and far fall cases choose the landing sample or custom voice and update local landing feedback. `cgame/cg_event.cpp:CG_EntityEvent`
- **JK2MP** · applies · DoFall - Select landing and death impact sound by fall delta and dead state. `cgame/cg_event.c:DoFall`
- **JK3SP** · applies · The short, medium and far fall cases choose the landing sample or custom voice and update local landing feedback. `cgame/cg_event.cpp:CG_EntityEvent`
- **JK3MP** · applies · DoFall - Select landing and death impact sound by fall delta and dead state. `cgame/cg_event.c:DoFall`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-fighter-camera

**Position the fighter chase camera** · `presentation.fighter-camera`

Vehicle flight changes camera offset independently of the ordinary CalculateRenderView chase path.

- **JK2SP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK2MP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK3SP** · applies · The SP mount path reads vehicle cameraOverride, range, vertical and pitch offsets for the local chase view. A separate MP fighter offset routine is not used. `game/g_active.cpp:ClientThink_real`, `cgame/cg_view.cpp:CG_OffsetThirdPersonView`
- **JK3MP** · applies · CG_OffsetFighterView - Compute fighter chase offset and provide current camera origin to vehicle presentation. `cgame/cg_view.c:CG_OffsetFighterView`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-first-person-offset

**Offset the first-person eye** · `presentation.first-person-offset`

View bob and impact offsets move the eye independently of weapon motion or third-person framing.

- **JK2SP** · applies · CG_OffsetFirstPersonView - Apply motion, damage and landing offsets to first-person eye position. `cgame/cg_view.cpp:CG_OffsetFirstPersonView`
- **JK2MP** · applies · CG_OffsetFirstPersonView - Apply motion, damage and landing offsets to first-person eye position. `cgame/cg_view.c:CG_OffsetFirstPersonView`
- **JK3SP** · applies · CG_OffsetFirstPersonView - Apply motion, damage and landing offsets to first-person eye position. `cgame/cg_view.cpp:CG_OffsetFirstPersonView`
- **JK3MP** · applies · CG_OffsetFirstPersonView - Apply motion, damage and landing offsets to first-person eye position. `cgame/cg_view.c:CG_OffsetFirstPersonView`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-footstep-material

**Choose footfall sounds by surface** · `presentation.footstep-material`

The actor or ground chooses the sound between animation cue and StartSound. Cadence belongs to player.stride.

- **JK2SP** · applies · SP emits a normal or metal footstep event from ground flags. Client event dispatch selects a sample from the matching bank. `cgame/cg_event.cpp:CG_EntityEvent`
- **JK2MP** · applies · CG_FootStep - Identify moving clips and select actor or surface footstep sounds for the animation event. `cgame/cg_players.c:CG_FootStep`, `cgame/cg_players.c:CG_FootstepForSurface`, `cgame/cg_players.c:CG_InWalkingAnim`
- **JK3SP** · applies · CG_PlayerFootsteps - Identify moving clips and select actor or surface footstep sounds for the animation event. `cgame/cg_players.cpp:CG_PlayerFootsteps`, `cgame/cg_players.cpp:_PlayerFootStep`
- **JK3MP** · applies · CG_PlayerFootsteps - Identify moving clips and select actor or surface footstep sounds for the animation event. `cgame/cg_players.c:CG_PlayerFootsteps`, `cgame/cg_players.c:_PlayerFootStep`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-force-presets

**Filter Force presets and mastery** · `presentation.force-presets`

Menu policy reflects side and server limits before validating equipment in play.

- **JK2SP** · excluded · campaign Force configuration does not negotiate server mastery limits.
- **JK2MP** · applies · UI_DrawForceMastery - Load selectable Force configurations and align mastery, side and restrictions with server settings. `ui/ui_main.c:UI_DrawForceMastery`, `ui/ui_main.c:UI_DrawForceSide`, `ui/ui_main.c:UI_LoadForceConfig_List`, `ui/ui_main.c:UpdateForceStatus`
- **JK3SP** · excluded · campaign Force configuration does not negotiate server mastery limits.
- **JK3MP** · applies · UI_AllForceDisabled - Load selectable Force configurations and align mastery, side and restrictions with server settings. `ui/ui_main.c:UI_AllForceDisabled`, `ui/ui_main.c:UI_DrawForceMastery`, `ui/ui_main.c:UI_DrawForceSide`, `ui/ui_main.c:UI_DrawJediNonJedi`, `ui/ui_main.c:UI_LoadForceConfig_List`, `ui/ui_main.c:UI_SetForceDisabled`, `ui/ui_main.c:UI_TrueJediEnabled`, `ui/ui_main.c:UpdateForceStatus`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-force-rank-event

**Respond to a Force rank change** · `presentation.force-rank-event`

Server notification can open the team or configuration menu independently of Force allocation.

- **JK2SP** · excluded · rank configuration here requires a multiplayer server request.
- **JK2MP** · applies · The newForceRank command validates arguments and updates ui_rankChange inside the server command switch. `cgame/cg_servercmds.c:CG_ServerCommand`
- **JK3SP** · excluded · rank configuration here requires a multiplayer server request.
- **JK3MP** · applies · CG_NewForceRank_f - Handle a server Force rank change and its optional team or menu request. `cgame/cg_servercmds.c:CG_NewForceRank_f`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-general-model

**Bind general entity models** · `presentation.general-model`

Present requires primary and secondary models. The general path differs from animated props.

- **JK2SP** · applies · CG_General - submit general entities outside the dedicated player path. `cgame/cg_ents.cpp:CG_General`
- **JK2MP** · applies · CG_General - Bind general model and secondary render information before submitting the entity. `cgame/cg_ents.c:CG_General`
- **JK3SP** · applies · CG_General - submit general entities outside the dedicated player path. `cgame/cg_ents.cpp:CG_General`
- **JK3MP** · applies · CG_General - Bind general model and secondary render information before submitting the entity. `cgame/cg_ents.c:CG_General`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-glass-shards

**Subdivide breakable glass into shards** · `presentation.glass-shards`

Shard layout and damage-relative delay precede transient fragment motion.

- **JK2SP** · applies · CG_CalcBiLerp - Subdivide a glass polygon into shards, compute their positions by interpolation and offset movement relative to damage location. `cgame/cg_effects.cpp:CG_CalcBiLerp`, `cgame/cg_effects.cpp:CG_CalcHeightWidth`, `cgame/cg_effects.cpp:CG_DoGlass`, `cgame/cg_effects.cpp:CG_DoGlassQuad`, `cgame/cg_effects.cpp:CG_InitGlass`
- **JK2MP** · applies · CG_GlassShatter - Subdivide a glass polygon into shards, compute their positions by interpolation and offset movement relative to damage location. `cgame/cg_effects.c:CG_CalcBiLerp`, `cgame/cg_effects.c:CG_CalcHeightWidth`, `cgame/cg_effects.c:CG_DoGlass`, `cgame/cg_effects.c:CG_DoGlassQuad`, `cgame/cg_effects.c:CG_GlassShatter`, `cgame/cg_effects.c:CG_InitGlass`, `cgame/cg_effects.c:Vector2Set`
- **JK3SP** · applies · CG_CalcBiLerp - Subdivide a glass polygon into shards, compute their positions by interpolation and offset movement relative to damage location. `cgame/cg_effects.cpp:CG_CalcBiLerp`, `cgame/cg_effects.cpp:CG_CalcHeightWidth`, `cgame/cg_effects.cpp:CG_DoGlass`, `cgame/cg_effects.cpp:CG_DoGlassQuad`, `cgame/cg_effects.cpp:CG_InitGlass`
- **JK3MP** · applies · CG_GlassShatter - Subdivide a glass polygon into shards, compute their positions by interpolation and offset movement relative to damage location. `cgame/cg_effects.c:CG_CalcBiLerp`, `cgame/cg_effects.c:CG_CalcHeightWidth`, `cgame/cg_effects.c:CG_DoGlass`, `cgame/cg_effects.c:CG_DoGlassQuad`, `cgame/cg_effects.c:CG_GlassShatter`, `cgame/cg_effects.c:CG_InitGlass`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-hack-progress

**Display hacking progress** · `presentation.hack-progress`

Hacking state drives crosshair progress separately from action deadlines and Classic reticle projection.

- **JK2SP** · excluded · CG_DrawCrosshair does not have the Siege hacking timer input or the progress overlay used by Academy MP.
- **JK2MP** · excluded · CG_DrawCrosshair does not have the Siege hacking timer input or the progress overlay used by Academy MP.
- **JK3SP** · excluded · CG_DrawCrosshair does not have the Siege hacking timer input or the progress overlay used by Academy MP.
- **JK3MP** · applies · CG_DrawHaqrBar - Show the hack progress bar using current hacking state near the crosshair. `cgame/cg_draw.c:CG_DrawHaqrBar`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-haste-trail

**Emit a trail behind fast actors** · `presentation.haste-trail`

Puff timing is independent of player speed changes or motion blur.

- **JK2SP** · excluded · CG_Player and its powerup pass do not emit the MP Haste puffs or the Academy afterimage trail.
- **JK2MP** · applies · CG_HasteTrail - Emit throttled movement puffs for accelerated actors instead of changing their movement speed. `cgame/cg_players.c:CG_HasteTrail`
- **JK3SP** · applies · The active Speed and cg_speedTrail branch adds a body trail instead of the MP Haste puff. `cgame/cg_players.cpp:CG_AddRefEntityWithPowerups`
- **JK3MP** · applies · PW_SPEED with cg_speedTrail retains previous poses and clears them for translucent actors. This is separate from the removed Haste puff. `cgame/cg_players.c:CG_Player`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-health-color

**Choose a status color from effective health** · `presentation.health-color`

Armor contributes to the color mapping independently of Classic numeric meter values.

- **JK2SP** · excluded · Campaign HUD draws health and armor separately with HUD palette colors rather than combining armor and health into an effective-health gradient.
- **JK2MP** · applies · CG_ColorForHealth - Convert current health and armor into status color independently of numeric meter values. `cgame/cg_drawtools.c:CG_ColorForGivenHealth`, `cgame/cg_drawtools.c:CG_ColorForHealth`, `cgame/cg_drawtools.c:CG_GetColorForHealth`
- **JK3SP** · excluded · Campaign HUD draws health and armor separately with HUD palette colors rather than combining armor and health into an effective-health gradient.
- **JK3MP** · applies · CG_ColorForHealth - Convert current health and armor into status color independently of numeric meter values. `cgame/cg_drawtools.c:CG_ColorForGivenHealth`, `cgame/cg_drawtools.c:CG_ColorForHealth`, `cgame/cg_drawtools.c:CG_GetColorForHealth`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-hilt-choice

**Rebuild hilt and style choices** · `presentation.hilt-choice`

UI hilt restrictions precede equipment binding. Runtime saber legality remains separate.

- **JK2SP** · excluded · Outcast lacks the Academy dual or staff hilt selector.
- **JK2MP** · excluded · Outcast lacks the Academy dual or staff hilt selector.
- **JK3SP** · applies · UI_GetSaberCvars - Refresh allowed hilts and fighting styles when the configured saber type or equipment changes. `ui/ui_main.cpp:UI_GetSaberCvars`, `ui/ui_main.cpp:UI_ResetSaberCvars`, `ui/ui_main.cpp:UI_UpdateFightingStyle`, `ui/ui_main.cpp:UI_UpdateFightingStyleChoices`, `ui/ui_main.cpp:UI_UpdateSaberCvars`, `ui/ui_main.cpp:UI_UpdateSaberHilt`, `ui/ui_main.cpp:UI_UpdateSaberType`
- **JK3MP** · applies · UI_GetSaberCvars - Refresh allowed hilts and fighting styles when the configured saber type or equipment changes. `ui/ui_main.c:UI_GetSaberCvars`, `ui/ui_main.c:UI_HasSetSaberOnly`, `ui/ui_main.c:UI_SetSaberBoxesandHilts`, `ui/ui_main.c:UI_UpdateSaberCvars`, `ui/ui_main.c:UI_UpdateSaberHilt`, `ui/ui_main.c:UI_UpdateSaberType`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-holocron-icons

**Show carried holocron powers** · `presentation.holocron-icons`

The carried bit set differs from active powers and holdable selection.

- **JK2SP** · excluded · campaign powers are not GT_HOLOCRON possession bits.
- **JK2MP** · applies · CG_DrawHolocronIcons - Display icons for the carried holocron power bit set. `cgame/cg_draw.c:CG_DrawHolocronIcons`
- **JK3SP** · excluded · campaign powers are not GT_HOLOCRON possession bits.
- **JK3MP** · applies · CG_DrawHolocronIcons - Display icons for the carried holocron power bit set. `cgame/cg_draw.c:CG_DrawHolocronIcons`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-hud-menu-data

**Load HUD menu definitions** · `presentation.hud-menu-data`

Display assets and menus precede DrawHUDJK2 and DrawHUDJK3 graphical meter evaluation.

- **JK2SP** · applies · CG_LoadHud_f - Reload the HUD menu after a local request. `cgame/cg_consolecmds.cpp:CG_LoadHud_f`, `cgame/cg_main.cpp:CG_LoadHudMenu`, `cgame/cg_main.cpp:CG_LoadMenus`, `cgame/cg_main.cpp:CG_ParseMenu`
- **JK2MP** · applies · CG_AssetCache - Parse HUD asset blocks and load menu sources into the display context. Separate from meter values. `cgame/cg_main.c:CG_AssetCache`, `cgame/cg_main.c:CG_LoadHudMenu`, `cgame/cg_main.c:CG_ParseMenu`
- **JK3SP** · applies · CG_LoadHud_f - Reload the HUD menu after a local request. `cgame/cg_consolecmds.cpp:CG_LoadHud_f`, `cgame/cg_main.cpp:CG_LoadHudMenu`, `cgame/cg_main.cpp:CG_LoadMenus`, `cgame/cg_main.cpp:CG_ParseMenu`
- **JK3MP** · applies · CG_LoadHud_f - Reload the HUD menu after a local request. `cgame/cg_consolecmds.c:CG_LoadHud_f`, `cgame/cg_main.c:CG_AssetCache`, `cgame/cg_main.c:CG_LoadHudMenu`, `cgame/cg_main.c:CG_LoadMenus`, `cgame/cg_main.c:CG_ParseMenu`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-hud-model

**Draw a model in a HUD rectangle** · `presentation.hud-model`

Separate view and icon gates exceed ClassicPic material placement and menu character previews.

- **JK2SP** · applies · CG_Draw3DModel - Render a head or item model into its own screen rectangle subject to icon settings. `cgame/cg_draw.cpp:CG_Draw3DModel`, `cgame/cg_draw.cpp:CG_DrawHead`
- **JK2MP** · applies · CG_Draw3DModel - Render a head or item model into its own screen rectangle subject to icon settings. `cgame/cg_draw.c:CG_Draw3DModel`
- **JK3SP** · excluded · CG_DrawActive renders the world then CG_Draw2D uses HUD assets. Item_Model_Paint renders menu models in rectangles separately from the removed in-game model pass.
- **JK3MP** · applies · CG_Draw3DModel - Render a head or item model into its own screen rectangle subject to icon settings. `cgame/cg_draw.c:CG_Draw3DModel`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-inventory-strip

**Lay out the campaign inventory strip** · `presentation.inventory-strip`

Visible neighbors differ from changing inventory selection and its expiration timer.

- **JK2SP** · applies · CG_DrawInventorySelect - Render the selected campaign inventory icon and neighbors while the selection remains visible. `cgame/cg_main.cpp:CG_DrawInventorySelect`, `cgame/cg_main.cpp:FindInventoryItemTag`
- **JK2MP** · excluded · network selectors read MP holdables.
- **JK3SP** · applies · CG_DrawInventorySelect - Render the selected campaign inventory icon and neighbors while the selection remains visible. `cgame/cg_main.cpp:CG_DrawInventorySelect`, `cgame/cg_main.cpp:FindInventoryItemTag`
- **JK3MP** · excluded · network selectors read MP holdables.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-item-use-cue

**Present holdable activation** · `presentation.item-use-cue`

Use events choose sound and effect independently of accepted inventory debits.

- **JK2SP** · applies · CG_UseItem - Decode use-item events into held item effects or sounds for the actor. `cgame/cg_event.cpp:CG_UseItem`
- **JK2MP** · applies · CG_UseItem - Decode use-item events into held item effects or sounds for the actor. `cgame/cg_event.c:CG_UseItem`
- **JK3SP** · applies · CG_UseItem - Decode use-item events into held item effects or sounds for the actor. `cgame/cg_event.cpp:CG_UseItem`
- **JK3MP** · applies · CG_UseItem - Decode use-item events into held item effects or sounds for the actor. `cgame/cg_event.c:CG_UseItem`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-jetpack-fuel

**Draw remaining jetpack fuel** · `presentation.jetpack-fuel`

Classic health and Force meters cannot determine a separate flight reserve.

- **JK2SP** · excluded · Outcast has no controllable jetpack fuel resource for CG_Draw2D.
- **JK2MP** · excluded · Outcast has no controllable jetpack fuel resource for CG_Draw2D.
- **JK3SP** · excluded · Boba and rocket troopers manage flight timers as NPCs. Player HUD drawing does not track their fuel.
- **JK3MP** · applies · CG_DrawJetpackFuel - Draw remaining jetpack fuel while the corresponding bar is needed. `cgame/cg_draw.c:CG_DrawJetpackFuel`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-jetpack-model

**Attach and release jetpack models** · `presentation.jetpack-model`

Client equipment lifetime differs from activation, fuel use and remote weapon binding.

- **JK2SP** · excluded · No jetpack equipment slot is attached or released in the Outcast player Ghoul2 path.
- **JK2MP** · excluded · No jetpack equipment slot is attached or released in the Outcast player Ghoul2 path.
- **JK3SP** · excluded · Q3_SetBobaJetPack drives exhaust and sound at existing bolts on Boba. It does not install a separate player pack model.
- **JK3MP** · applies · CG_CleanJetpackGhoul2 - Attach jetpack meshes when configured and free Ghoul2 resources when the equipment is removed. `cgame/cg_players.c:CG_CleanJetpackGhoul2`, `cgame/cg_players.c:CG_InitJetpackGhoul2`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-kothos-beam

**Show linked Kothos energy transfer** · `presentation.kothos-beam`

Beam endpoints follow the chosen hand independently of applying healing.

- **JK2SP** · excluded · the Kothos healing link is an Academy campaign encounter.
- **JK2MP** · excluded · the Kothos healing link is an Academy campaign encounter.
- **JK3SP** · applies · FX_KothosBeam - The hand-specific Kothos event displays a beam between linked actors separately from healing. `cgame/FX_Disruptor.cpp:FX_KothosBeam`
- **JK3MP** · excluded · the Kothos healing link is an Academy campaign encounter.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-lightning-arcs

**Connect lightning arc endpoints** · `presentation.lightning-arcs`

A visible beam between anchors differs from actor shock or autonomous electrical primitive jitter.

- **JK2SP** · applies · CG_LightningBolt - Build lightning arcs between actor endpoints separately from accepting a damaging hit. `cgame/cg_players.cpp:CG_LightningBolt`
- **JK2MP** · applies · CG_AddLightningBeam - Build lightning arcs between actor endpoints separately from accepting a damaging hit. `cgame/cg_players.c:CG_AddLightningBeam`
- **JK3SP** · excluded · CG_LightningBolt calls in Academy SP cg_weapons are commented out.
- **JK3MP** · applies · CG_AddLightningBeam - Build lightning arcs between actor endpoints separately from accepting a damaging hit. `cgame/cg_players.c:CG_AddLightningBeam`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-local-announcements

**Select local state-change sounds** · `presentation.local-announcements`

Transition comparisons trigger feedback before buffered announcer playback.

- **JK2SP** · excluded · SP routes pain and pickup audio through CG_EntityEvent without comparing network team, lead or time-limit transitions.
- **JK2MP** · applies · CG_CheckLocalSounds - Compare prior and current player state to select local match or damage feedback. `cgame/cg_playerstate.c:CG_CheckLocalSounds`
- **JK3SP** · excluded · SP routes pain and pickup audio through CG_EntityEvent without comparing network team, lead or time-limit transitions.
- **JK3MP** · applies · CG_CheckLocalSounds - Compare prior and current player state to select local match or damage feedback. `cgame/cg_playerstate.c:CG_CheckLocalSounds`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-locked-weapon-voice

**Throttle weapon-lock refusal speech** · `presentation.locked-weapon-voice`

A scripted weapon restriction gates repeat speech independently of command rejection.

- **JK2SP** · applies · CG_PlayerLockedWeaponSpeech - Debounce the spoken rejection of a weapon change when the script owns the current weapon. `cgame/cg_weapons.cpp:CG_PlayerLockedWeaponSpeech`
- **JK2MP** · excluded · the campaign script owns the weapon lock.
- **JK3SP** · applies · CG_PlayerLockedWeaponSpeech - Debounce the spoken rejection of a weapon change when the script owns the current weapon. `cgame/cg_weapons.cpp:CG_PlayerLockedWeaponSpeech`
- **JK3MP** · excluded · the campaign script owns the weapon lock.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-map-audio

**Precache world and item sounds** · `presentation.map-audio`

Media collection for StartSound differs from choosing actor-specific voice variants.

- **JK2SP** · applies · CG_RegisterItemSounds - Register item pickup sounds and shared map audio media for client events. `cgame/cg_main.cpp:CG_RegisterItemSounds`, `cgame/cg_main.cpp:CG_RegisterSounds`
- **JK2MP** · applies · CG_RegisterItemSounds - Register item pickup sounds and shared map audio media for client events. `cgame/cg_main.c:CG_RegisterItemSounds`, `cgame/cg_main.c:CG_RegisterSounds`
- **JK3SP** · applies · CG_RegisterItemSounds - Register item pickup sounds and shared map audio media for client events. `cgame/cg_main.cpp:CG_RegisterItemSounds`, `cgame/cg_main.cpp:CG_RegisterSounds`
- **JK3MP** · applies · CG_RegisterItemSounds - Register item pickup sounds and shared map audio media for client events. `cgame/cg_main.c:CG_RegisterItemSounds`, `cgame/cg_main.c:CG_RegisterSounds`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-map-change

**Signal a pending network map change** · `presentation.map-change`

A server transition message affects the client before loading screens or lifecycle resets.

- **JK2SP** · excluded · SP map changes use campaign transitions and local loading, without a network map-change announcement.
- **JK2MP** · excluded · CG_ServerCommand processes map_restart by resetting the current map. It does not notify the client of an upcoming map change.
- **JK3SP** · excluded · SP map changes use campaign transitions and local loading, without a network map-change announcement.
- **JK3MP** · applies · CG_MapChange - Set pending map transition presentation when the server reports a map change. `cgame/cg_main.c:CG_MapChange`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-map-graphics

**Prepare scene graphics for a level** · `presentation.map-graphics`

Map resources feed Present independently of item callbacks and character skin selection.

- **JK2SP** · applies · CG_RegisterGraphics - Register map graphics and configured client models before building scenes. `cgame/cg_main.cpp:CG_RegisterGraphics`
- **JK2MP** · applies · CG_RegisterGraphics - Register map graphics and configured client models before building scenes. `cgame/cg_main.c:CG_RegisterGraphics`
- **JK3SP** · applies · CG_RegisterGraphics - Register map graphics and configured client models before building scenes. `cgame/cg_main.cpp:CG_RegisterGraphics`
- **JK3MP** · applies · CG_RegisterGraphics - Register map graphics and configured client models before building scenes. `cgame/cg_main.c:CG_RegisterGraphics`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-match-clock

**Display elapsed campaign time** · `presentation.match-clock`

Classic campaign HUD timing differs from ranked multiplayer standings and match-summary.

- **JK2SP** · applies · CG_DrawTimer - Display elapsed match time relative to level start. `cgame/cg_draw.cpp:CG_DrawTimer`
- **JK2MP** · excluded · MP standings and time belong to match-summary.
- **JK3SP** · applies · CG_DrawTimer - Display elapsed match time relative to level start. `cgame/cg_draw.cpp:CG_DrawTimer`
- **JK3MP** · excluded · MP standings and time belong to match-summary.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-match-setup

**Choose local match setup options** · `presentation.match-setup`

Q4 setup dialogs expose mode limits independently of the eligible arena list.

- **JK2SP** · excluded · mission selection lacks local multiplayer match limits.
- **JK2MP** · applies · GameType_Parse - Update mode-dependent options and limits while assembling a local match. `ui/ui_main.c:GameType_Parse`, `ui/ui_main.c:UI_DrawGameType`, `ui/ui_main.c:UI_DrawHandicap`, `ui/ui_main.c:UI_DrawJoinGameType`, `ui/ui_main.c:UI_DrawNetGameType`, `ui/ui_main.c:UI_DrawSkill`, `ui/ui_main.c:UI_DrawTierGameType`, `ui/ui_main.c:UI_GameType_HandleKey`, `ui/ui_main.c:UI_Handicap_HandleKey`, `ui/ui_main.c:UI_JoinGameType_HandleKey`, `ui/ui_main.c:UI_NetGameType_HandleKey`, `ui/ui_main.c:UI_SetCapFragLimits`, `ui/ui_main.c:UI_Skill_HandleKey`, `ui/ui_main.c:UI_StartSkirmish`
- **JK3SP** · excluded · mission selection lacks local multiplayer match limits.
- **JK3MP** · applies · GameType_Parse - Update mode-dependent options and limits while assembling a local match. `ui/ui_main.c:GameType_Parse`, `ui/ui_main.c:UI_CheckServerName`, `ui/ui_main.c:UI_ClampMaxPlayers`, `ui/ui_main.c:UI_DrawGameType`, `ui/ui_main.c:UI_DrawHandicap`, `ui/ui_main.c:UI_DrawJoinGameType`, `ui/ui_main.c:UI_DrawNetGameType`, `ui/ui_main.c:UI_DrawSkill`, `ui/ui_main.c:UI_DrawTierGameType`, `ui/ui_main.c:UI_GameType_HandleKey`, `ui/ui_main.c:UI_GetGameTypeName`, `ui/ui_main.c:UI_Handicap_HandleKey`, `ui/ui_main.c:UI_JoinGameType_HandleKey`, `ui/ui_main.c:UI_NetGameType_HandleKey`, `ui/ui_main.c:UI_SetCapFragLimits`, `ui/ui_main.c:UI_Skill_HandleKey`, `ui/ui_main.c:UI_StartSkirmish`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-matrix-trail

**Stage a timed combat camera orbit** · `presentation.matrix-trail`

A timed sequence of model poses differs from changing simulation speed.

- **JK2SP** · applies · CG_MatrixEffect - Derive a time-based action trail from the supplied start timestamp and entity pose. `cgame/cg_ents.cpp:CG_MatrixEffect`
- **JK2MP** · excluded · CG_Player retains two Speed trail poses. Neither MP view runs the SP matrix thinker changing time and camera overrides.
- **JK3SP** · applies · CG_MatrixEffect - Derive a time-based action trail from the supplied start timestamp and entity pose. `cgame/cg_ents.cpp:CG_MatrixEffect`
- **JK3MP** · excluded · CG_Player retains two Speed trail poses. Neither MP view runs the SP matrix thinker changing time and camera overrides.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-menu-actions

**Dispatch menu scripts and keys** · `presentation.menu-actions`

Q4 UI input reaches distinct command handlers. Selection rules remain with their consumers.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared display callbacks dispatch item keys and action scripts. JK2_MODE changes available actions, not the handler contract. `ui/ui_main.cpp:UI_RunMenuScript`, `ui/ui_shared.cpp:Item_Action`, `ui/ui_shared.cpp:Item_HandleKey`
- **JK2MP** · applies · UI_ConsoleCommand - Dispatch console and script actions and owner-drawn key input. Branch-level loadout and campaign consumers need separate comparisons. `ui/ui_atoms.c:UI_ConsoleCommand`, `ui/ui_main.c:UI_DeferMenuScript`, `ui/ui_main.c:UI_OwnerDrawHandleKey`, `ui/ui_main.c:UI_RunMenuScript`, `ui/ui_shared.c:Display_HandleKey`, `ui/ui_shared.c:ItemParse_action`, `ui/ui_shared.c:Item_Action`, `ui/ui_shared.c:Item_HandleKey`, `ui/ui_shared.c:Item_RunScript`, `ui/ui_shared.c:Menu_HandleKey`
- **JK3SP** · applies · UI_ConsoleCommand - Dispatch console and script actions and owner-drawn key input. Branch-level loadout and campaign consumers need separate comparisons. `ui/ui_atoms.cpp:UI_ConsoleCommand`, `ui/ui_main.cpp:UI_DeferMenuScript`, `ui/ui_main.cpp:UI_OwnerDrawHandleKey`, `ui/ui_main.cpp:UI_RunMenuScript`, `ui/ui_shared.cpp:ItemParse_accept`, `ui/ui_shared.cpp:ItemParse_action`, `ui/ui_shared.cpp:ItemParse_selectionNext`, `ui/ui_shared.cpp:ItemParse_selectionPrev`, `ui/ui_shared.cpp:Item_Action`, `ui/ui_shared.cpp:Item_ActivateByName`, `ui/ui_shared.cpp:Item_HandleAccept`, `ui/ui_shared.cpp:Item_HandleKey`, `ui/ui_shared.cpp:Item_HandleSelectionNext`, `ui/ui_shared.cpp:Item_HandleSelectionPrev`, `ui/ui_shared.cpp:Item_RunScript`, `ui/ui_shared.cpp:Item_Text_HandleKey`, `ui/ui_shared.cpp:MenuParse_onAccept`, `ui/ui_shared.cpp:Menu_HandleKey`, `ui/ui_shared.cpp:Script_Activate`
- **JK3MP** · applies · UI_ConsoleCommand - Dispatch console and script actions and owner-drawn key input. Branch-level loadout and campaign consumers need separate comparisons. `ui/ui_atoms.c:UI_ConsoleCommand`, `ui/ui_main.c:UI_DeferMenuScript`, `ui/ui_main.c:UI_OwnerDrawHandleKey`, `ui/ui_main.c:UI_RunMenuScript`, `ui/ui_shared.c:Display_HandleKey`, `ui/ui_shared.c:ItemParse_action`, `ui/ui_shared.c:Item_Action`, `ui/ui_shared.c:Item_HandleAccept`, `ui/ui_shared.c:Item_HandleKey`, `ui/ui_shared.c:Item_RunScript`, `ui/ui_shared.c:MenuParse_onAccept`, `ui/ui_shared.c:Menu_HandleKey`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend), [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-bind

**Capture and update input bindings** · `presentation.menu-bind`

A control remap changes stored bindings independently of regular idWindow event handling.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Bind control key capture updates the binding table and applies the resulting assignments through shared controls code. `ui/ui_shared.cpp:Item_Bind_HandleKey`, `ui/ui_shared.cpp:Controls_SetConfig`
- **JK2MP** · applies · BindingFromName - Resolve existing keys, capture replacement input and apply or reset control bindings. `ui/ui_shared.c:BindingFromName`, `ui/ui_shared.c:BindingIDFromName`, `ui/ui_shared.c:Controls_GetConfig`, `ui/ui_shared.c:Controls_GetKeyAssignment`, `ui/ui_shared.c:Controls_SetConfig`, `ui/ui_shared.c:Controls_SetDefaults`, `ui/ui_shared.c:Display_KeyBindPending`, `ui/ui_shared.c:Item_Bind_HandleKey`, `ui/ui_shared.c:Item_Bind_Paint`
- **JK3SP** · applies · BindingFromName - Resolve existing keys, capture replacement input and apply or reset control bindings. `ui/ui_shared.cpp:BindingFromName`, `ui/ui_shared.cpp:BindingIDFromName`, `ui/ui_shared.cpp:Controls_GetConfig`, `ui/ui_shared.cpp:Controls_GetKeyAssignment`, `ui/ui_shared.cpp:Controls_SetConfig`, `ui/ui_shared.cpp:Controls_SetDefaults`, `ui/ui_shared.cpp:Display_KeyBindPending`, `ui/ui_shared.cpp:Item_Bind_HandleKey`, `ui/ui_shared.cpp:Item_Bind_Paint`, `ui/ui_shared.cpp:Item_Bind_Ungrey`
- **JK3MP** · applies · BindingFromName - Resolve existing keys, capture replacement input and apply or reset control bindings. `ui/ui_shared.c:BindingFromName`, `ui/ui_shared.c:BindingIDFromName`, `ui/ui_shared.c:Controls_GetConfig`, `ui/ui_shared.c:Controls_GetKeyAssignment`, `ui/ui_shared.c:Controls_SetConfig`, `ui/ui_shared.c:Controls_SetDefaults`, `ui/ui_shared.c:Display_KeyBindPending`, `ui/ui_shared.c:Item_Bind_HandleKey`, `ui/ui_shared.c:Item_Bind_Paint`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-cinematic

**Play movies inside menu rectangles** · `presentation.menu-cinematic`

GUI playback owns sizing and stopping independently of campaign cameras.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The SP menu parser accepts a cinematic name and closing an active movie window stops the handle. Menu rectangle playback remains separate from the full-screen client command. `ui/ui_shared.cpp:MenuParse_cinematic`, `ui/ui_shared.cpp:Window_CloseCinematic`, `ui/ui_main.cpp:UI_StopCinematic`
- **JK2MP** · applies · CG_DrawCinematic - Open, update, size and stop cinematics requested by UI items. Separate from scripted game cameras. `cgame/cg_main.c:CG_DrawCinematic`, `cgame/cg_main.c:CG_PlayCinematic`, `cgame/cg_main.c:CG_RunCinematicFrame`, `cgame/cg_main.c:CG_StopCinematic`, `ui/ui_main.c:UI_DrawCinematic`, `ui/ui_main.c:UI_DrawClanCinematic`, `ui/ui_main.c:UI_DrawMapCinematic`, `ui/ui_main.c:UI_DrawNetMapCinematic`, `ui/ui_main.c:UI_DrawPreviewCinematic`, `ui/ui_main.c:UI_LoadMovies`, `ui/ui_main.c:UI_PlayCinematic`, `ui/ui_main.c:UI_RunCinematicFrame`, `ui/ui_main.c:UI_StopCinematic`, `ui/ui_shared.c:Display_CloseCinematics`, `ui/ui_shared.c:ItemParse_cinematic`, `ui/ui_shared.c:MenuParse_cinematic`, `ui/ui_shared.c:Menu_CloseCinematics`, `ui/ui_shared.c:Window_CloseCinematic`
- **JK3SP** · applies · UI_StopCinematic - Register and advance selected movie and preview playback and stop the previous handle. `ui/ui_main.cpp:UI_StopCinematic`, `ui/ui_shared.cpp:Display_CloseCinematics`, `ui/ui_shared.cpp:ItemParse_cinematic`, `ui/ui_shared.cpp:MenuParse_cinematic`, `ui/ui_shared.cpp:Menu_CloseCinematics`, `ui/ui_shared.cpp:Window_CloseCinematic`
- **JK3MP** · applies · CG_DrawCinematic - Open, update, size and stop cinematics requested by UI items. Separate from scripted game cameras. `cgame/cg_main.c:CG_DrawCinematic`, `cgame/cg_main.c:CG_PlayCinematic`, `cgame/cg_main.c:CG_RunCinematicFrame`, `cgame/cg_main.c:CG_StopCinematic`, `ui/ui_main.c:UI_DrawCinematic`, `ui/ui_main.c:UI_DrawClanCinematic`, `ui/ui_main.c:UI_DrawMapCinematic`, `ui/ui_main.c:UI_DrawNetMapCinematic`, `ui/ui_main.c:UI_DrawPreviewCinematic`, `ui/ui_main.c:UI_LoadMovies`, `ui/ui_main.c:UI_PlayCinematic`, `ui/ui_main.c:UI_RunCinematicFrame`, `ui/ui_main.c:UI_StopCinematic`, `ui/ui_shared.c:Display_CloseCinematics`, `ui/ui_shared.c:ItemParse_cinematic`, `ui/ui_shared.c:MenuParse_cinematic`, `ui/ui_shared.c:Menu_CloseCinematics`, `ui/ui_shared.c:Window_CloseCinematic`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation), [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend), [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-conditions

**Gate widget activation and visibility** · `presentation.menu-conditions`

Cvar predicates control selection before Q4 widget painting.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared menu predicates test cvar values before enabling or showing configured controls. `ui/ui_shared.cpp:Item_EnableShowViaCvar`, `ui/ui_shared.cpp:ItemParse_cvarTest`
- **JK2MP** · applies · IsVisible - Interpret cvar tests and visibility flags when deciding whether a control can be shown or selected. `ui/ui_shared.c:IsVisible`, `ui/ui_shared.c:ItemParse_cvarTest`, `ui/ui_shared.c:ItemParse_disableCvar`, `ui/ui_shared.c:ItemParse_enableCvar`, `ui/ui_shared.c:ItemParse_hideCvar`, `ui/ui_shared.c:ItemParse_showCvar`, `ui/ui_shared.c:ItemParse_visible`, `ui/ui_shared.c:Item_EnableShowViaCvar`, `ui/ui_shared.c:MenuParse_visible`
- **JK3SP** · applies · IsVisible - Interpret cvar tests and visibility flags when deciding whether a control can be shown or selected. `ui/ui_shared.cpp:IsVisible`, `ui/ui_shared.cpp:ItemParse_cvarTest`, `ui/ui_shared.cpp:ItemParse_cvarsubstring`, `ui/ui_shared.cpp:ItemParse_disableCvar`, `ui/ui_shared.cpp:ItemParse_enableCvar`, `ui/ui_shared.cpp:ItemParse_hideCvar`, `ui/ui_shared.cpp:ItemParse_showCvar`, `ui/ui_shared.cpp:ItemParse_visible`, `ui/ui_shared.cpp:Item_EnableShowViaCvar`, `ui/ui_shared.cpp:MenuParse_visible`
- **JK3MP** · applies · IsVisible - Interpret cvar tests and visibility flags when deciding whether a control can be shown or selected. `ui/ui_shared.c:IsVisible`, `ui/ui_shared.c:ItemParse_cvarTest`, `ui/ui_shared.c:ItemParse_disableCvar`, `ui/ui_shared.c:ItemParse_enableCvar`, `ui/ui_shared.c:ItemParse_hideCvar`, `ui/ui_shared.c:ItemParse_showCvar`, `ui/ui_shared.c:ItemParse_visible`, `ui/ui_shared.c:Item_EnableShowViaCvar`, `ui/ui_shared.c:MenuParse_visible`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-edit

**Limit and commit editable menu fields** · `presentation.menu-edit`

Text constraints and focus loss differ from display-only text metrics.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The shared text field key handler edits cvar-backed input while painting uses the visible field limits. `ui/ui_shared.cpp:Item_TextField_HandleKey`, `ui/ui_shared.cpp:Item_TextField_Paint`
- **JK2MP** · applies · ItemParse_maxChars - Constrain editable field input, visible length and commit when leaving edit mode. `ui/ui_shared.c:ItemParse_maxChars`, `ui/ui_shared.c:ItemParse_maxPaintChars`, `ui/ui_shared.c:Item_TextField_HandleKey`, `ui/ui_shared.c:Item_TextField_Paint`
- **JK3SP** · applies · ItemParse_maxChars - Constrain editable field input, visible length and commit when leaving edit mode. `ui/ui_shared.cpp:ItemParse_maxChars`, `ui/ui_shared.cpp:ItemParse_maxPaintChars`, `ui/ui_shared.cpp:Item_TextField_HandleKey`, `ui/ui_shared.cpp:Item_TextField_Paint`
- **JK3MP** · applies · ItemParse_maxChars - Constrain editable field input, visible length and commit when leaving edit mode. `ui/ui_shared.c:ItemParse_maxChars`, `ui/ui_shared.c:ItemParse_maxPaintChars`, `ui/ui_shared.c:Item_TextField_HandleKey`, `ui/ui_shared.c:Item_TextField_Paint`, `ui/ui_shared.c:Item_TextField_Paste`, `ui/ui_shared.c:Leaving_EditField`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-focus

**Transfer menu focus and pointer capture** · `presentation.menu-focus`

idWindow event dispatch precedes cursor capture, focus transitions and release.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Pointer traversal and item focus updates apply to the JK2_MODE menu tree, including enter and leave callbacks. `ui/ui_shared.cpp:Item_SetFocus`, `ui/ui_shared.cpp:Display_MouseMove`
- **JK2MP** · applies · UI_DrawKeyBindStatus - Route keys and cursor input to the active UI and display binding capture status. `ui/ui_main.c:UI_DrawKeyBindStatus`, `ui/ui_main.c:_UI_KeyEvent`, `ui/ui_main.c:_UI_MouseEvent`, `ui/ui_shared.c:Display_CaptureItem`, `ui/ui_shared.c:Display_CursorType`, `ui/ui_shared.c:Display_MouseMove`, `ui/ui_shared.c:ItemParse_leaveFocus`, `ui/ui_shared.c:ItemParse_mouseEnter`, `ui/ui_shared.c:ItemParse_mouseEnterText`, `ui/ui_shared.c:ItemParse_mouseExit`, `ui/ui_shared.c:ItemParse_mouseExitText`, `ui/ui_shared.c:ItemParse_onFocus`, `ui/ui_shared.c:Item_CorrectedTextRect`, `ui/ui_shared.c:Item_MouseEnter`, `ui/ui_shared.c:Item_MouseLeave`, `ui/ui_shared.c:Item_SetFocus`, `ui/ui_shared.c:Item_SetMouseOver`, `ui/ui_shared.c:Item_StartCapture`, `ui/ui_shared.c:Menu_ClearFocus`, `ui/ui_shared.c:Menu_GetFocused`, `ui/ui_shared.c:Menu_GetFocusedItem`, `ui/ui_shared.c:Menu_HandleMouseMove`, `ui/ui_shared.c:Menu_HitTest`, `ui/ui_shared.c:Menu_OverActiveItem`, `ui/ui_shared.c:Menu_SetNextCursorItem`, `ui/ui_shared.c:Menu_SetPrevCursorItem`, `ui/ui_shared.c:Rect_ContainsPoint`, `ui/ui_shared.c:Script_SetFocus`
- **JK3SP** · applies · UI_DrawKeyBindStatus - Route keys and cursor input to the active UI and display binding capture status. `ui/ui_main.cpp:UI_DrawKeyBindStatus`, `ui/ui_main.cpp:_UI_KeyEvent`, `ui/ui_main.cpp:_UI_MouseEvent`, `ui/ui_shared.cpp:Display_MouseMove`, `ui/ui_shared.cpp:ItemParse_leaveFocus`, `ui/ui_shared.cpp:ItemParse_mouseEnter`, `ui/ui_shared.cpp:ItemParse_mouseEnterText`, `ui/ui_shared.cpp:ItemParse_mouseExit`, `ui/ui_shared.cpp:ItemParse_mouseExitText`, `ui/ui_shared.cpp:ItemParse_onFocus`, `ui/ui_shared.cpp:Item_MouseEnter`, `ui/ui_shared.cpp:Item_MouseLeave`, `ui/ui_shared.cpp:Item_SetFocus`, `ui/ui_shared.cpp:Item_SetMouseOver`, `ui/ui_shared.cpp:Item_StartCapture`, `ui/ui_shared.cpp:Menu_ClearFocus`, `ui/ui_shared.cpp:Menu_GetFocused`, `ui/ui_shared.cpp:Menu_HandleMouseMove`, `ui/ui_shared.cpp:Menu_OverActiveItem`, `ui/ui_shared.cpp:Menu_SetNextCursorItem`, `ui/ui_shared.cpp:Menu_SetPrevCursorItem`, `ui/ui_shared.cpp:Rect_ContainsPoint`, `ui/ui_shared.cpp:Script_SetFocus`, `ui/ui_shared.cpp:UI_Cursor_Show`
- **JK3MP** · applies · UI_DrawKeyBindStatus - Route keys and cursor input to the active UI and display binding capture status. `ui/ui_main.c:UI_DrawKeyBindStatus`, `ui/ui_main.c:UI_KeyEvent`, `ui/ui_main.c:UI_MouseEvent`, `ui/ui_shared.c:Display_CaptureItem`, `ui/ui_shared.c:Display_CursorType`, `ui/ui_shared.c:Display_MouseMove`, `ui/ui_shared.c:ItemParse_leaveFocus`, `ui/ui_shared.c:ItemParse_mouseEnter`, `ui/ui_shared.c:ItemParse_mouseEnterText`, `ui/ui_shared.c:ItemParse_mouseExit`, `ui/ui_shared.c:ItemParse_mouseExitText`, `ui/ui_shared.c:ItemParse_onFocus`, `ui/ui_shared.c:Item_MouseEnter`, `ui/ui_shared.c:Item_MouseLeave`, `ui/ui_shared.c:Item_SetFocus`, `ui/ui_shared.c:Item_SetMouseOver`, `ui/ui_shared.c:Item_StartCapture`, `ui/ui_shared.c:Menu_ClearFocus`, `ui/ui_shared.c:Menu_GetFocused`, `ui/ui_shared.c:Menu_GetFocusedItem`, `ui/ui_shared.c:Menu_HandleMouseMove`, `ui/ui_shared.c:Menu_HitTest`, `ui/ui_shared.c:Menu_OverActiveItem`, `ui/ui_shared.c:Menu_SetNextCursorItem`, `ui/ui_shared.c:Menu_SetPrevCursorItem`, `ui/ui_shared.c:Rect_ContainsPoint`, `ui/ui_shared.c:Script_SetFocus`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend), [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-groups

**Apply named menu item and group changes** · `presentation.menu-groups`

Group lookup and mutation differ from conditional visibility and static layout.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Named show and hide commands match item names or groups before updating visibility and active cinematics. `ui/ui_shared.cpp:Menu_ItemsMatchingGroup`, `ui/ui_shared.cpp:Menu_ShowItemByName`
- **JK2MP** · applies · ItemParse_group - Resolve named item and group changes to enabled state, colors, text, backgrounds and placement. `ui/ui_shared.c:ItemParse_group`, `ui/ui_shared.c:ItemParse_name`, `ui/ui_shared.c:Menu_GetMatchingItemByNumber`, `ui/ui_shared.c:Menu_ItemsMatchingGroup`, `ui/ui_shared.c:Menu_ShowItemByName`, `ui/ui_shared.c:Script_Hide`, `ui/ui_shared.c:Script_SetAsset`, `ui/ui_shared.c:Script_SetBackground`, `ui/ui_shared.c:Script_SetColor`, `ui/ui_shared.c:Script_SetItemColor`, `ui/ui_shared.c:Script_SetItemRect`, `ui/ui_shared.c:Script_SetTeamColor`, `ui/ui_shared.c:Script_Show`
- **JK3SP** · applies · ItemParse_group - Resolve named item and group changes to enabled state, colors, text, backgrounds and placement. `ui/ui_shared.cpp:ItemParse_group`, `ui/ui_shared.cpp:ItemParse_name`, `ui/ui_shared.cpp:Menu_GetMatchingItemByNumber`, `ui/ui_shared.cpp:Menu_ItemDisable`, `ui/ui_shared.cpp:Menu_ItemsMatchingGroup`, `ui/ui_shared.cpp:Menu_SetItemBackground`, `ui/ui_shared.cpp:Menu_SetItemText`, `ui/ui_shared.cpp:Menu_ShowItemByName`, `ui/ui_shared.cpp:Script_Hide`, `ui/ui_shared.cpp:Script_SetAsset`, `ui/ui_shared.cpp:Script_SetBackground`, `ui/ui_shared.cpp:Script_SetColor`, `ui/ui_shared.cpp:Script_SetItemBackground`, `ui/ui_shared.cpp:Script_SetItemColor`, `ui/ui_shared.cpp:Script_SetItemFlag`, `ui/ui_shared.cpp:Script_SetItemRect`, `ui/ui_shared.cpp:Script_SetItemText`, `ui/ui_shared.cpp:Script_Show`, `ui/ui_shared.cpp:UI_SetItemColor`, `ui/ui_shared.cpp:UI_SetItemVisible`
- **JK3MP** · applies · ItemParse_group - Resolve named item and group changes to enabled state, colors, text, backgrounds and placement. `ui/ui_shared.c:ItemParse_group`, `ui/ui_shared.c:ItemParse_name`, `ui/ui_shared.c:Menu_GetMatchingItemByNumber`, `ui/ui_shared.c:Menu_ItemDisable`, `ui/ui_shared.c:Menu_ItemsMatchingGroup`, `ui/ui_shared.c:Menu_SetItemBackground`, `ui/ui_shared.c:Menu_SetItemText`, `ui/ui_shared.c:Menu_ShowGroup`, `ui/ui_shared.c:Menu_ShowItemByName`, `ui/ui_shared.c:Script_Disable`, `ui/ui_shared.c:Script_Hide`, `ui/ui_shared.c:Script_SetAsset`, `ui/ui_shared.c:Script_SetBackground`, `ui/ui_shared.c:Script_SetColor`, `ui/ui_shared.c:Script_SetItemBackground`, `ui/ui_shared.c:Script_SetItemColor`, `ui/ui_shared.c:Script_SetItemColorCvar`, `ui/ui_shared.c:Script_SetItemRect`, `ui/ui_shared.c:Script_SetItemRectCvar`, `ui/ui_shared.c:Script_SetItemText`, `ui/ui_shared.c:Script_SetTeamColor`, `ui/ui_shared.c:Script_Show`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-layout

**Position typed menu controls** · `presentation.menu-layout`

Q4 window geometry is the comparison point for parent-relative rectangles and initialization.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The shared parser and position update translate item rectangles relative to their containing menu. `ui/ui_shared.cpp:Item_SetScreenCoords`, `ui/ui_shared.cpp:Item_UpdatePosition`
- **JK2MP** · applies · ItemParse_rect - Build item rectangles relative to their containing menu and normalize typed fields before placement. `ui/ui_shared.c:ItemParse_rect`, `ui/ui_shared.c:ItemParse_type`, `ui/ui_shared.c:Item_Init`, `ui/ui_shared.c:Item_InitControls`, `ui/ui_shared.c:Item_Parse`, `ui/ui_shared.c:Item_SetScreenCoords`, `ui/ui_shared.c:Item_UpdatePosition`, `ui/ui_shared.c:Item_ValidateTypeData`, `ui/ui_shared.c:MenuParse_itemDef`, `ui/ui_shared.c:MenuParse_name`, `ui/ui_shared.c:MenuParse_rect`, `ui/ui_shared.c:Menu_Parse`, `ui/ui_shared.c:Menu_PostParse`, `ui/ui_shared.c:Menu_UpdatePosition`, `ui/ui_shared.c:Rect_ToWindowCoords`, `ui/ui_shared.c:ToWindowCoords`
- **JK3SP** · applies · ItemParse_rect - Build item rectangles relative to their containing menu and normalize typed fields before placement. `ui/ui_shared.cpp:ItemParse_rect`, `ui/ui_shared.cpp:ItemParse_type`, `ui/ui_shared.cpp:ItemParse_xoffset`, `ui/ui_shared.cpp:Item_Init`, `ui/ui_shared.cpp:Item_InitControls`, `ui/ui_shared.cpp:Item_Parse`, `ui/ui_shared.cpp:Item_SetScreenCoords`, `ui/ui_shared.cpp:Item_UpdatePosition`, `ui/ui_shared.cpp:Item_ValidateTypeData`, `ui/ui_shared.cpp:MenuParse_itemDef`, `ui/ui_shared.cpp:MenuParse_name`, `ui/ui_shared.cpp:MenuParse_rect`, `ui/ui_shared.cpp:Menu_Parse`, `ui/ui_shared.cpp:Menu_PostParse`, `ui/ui_shared.cpp:Menu_UpdatePosition`, `ui/ui_shared.cpp:ToWindowCoords`
- **JK3MP** · applies · ItemParse_rect - Build item rectangles relative to their containing menu and normalize typed fields before placement. `ui/ui_shared.c:ItemParse_rect`, `ui/ui_shared.c:ItemParse_rectcvar`, `ui/ui_shared.c:ItemParse_type`, `ui/ui_shared.c:ItemParse_xoffset`, `ui/ui_shared.c:Item_Init`, `ui/ui_shared.c:Item_InitControls`, `ui/ui_shared.c:Item_Parse`, `ui/ui_shared.c:Item_SetScreenCoords`, `ui/ui_shared.c:Item_UpdatePosition`, `ui/ui_shared.c:Item_ValidateTypeData`, `ui/ui_shared.c:MenuParse_itemDef`, `ui/ui_shared.c:MenuParse_name`, `ui/ui_shared.c:MenuParse_rect`, `ui/ui_shared.c:Menu_Parse`, `ui/ui_shared.c:Menu_PostParse`, `ui/ui_shared.c:Menu_UpdatePosition`, `ui/ui_shared.c:Rect_ToWindowCoords`, `ui/ui_shared.c:ToWindowCoords`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-lifecycle

**Open and close menu contexts** · `presentation.menu-lifecycle`

Returning to play restores UI state separately from cgame client teardown.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The SP client opens mainMenu via UI_SetActiveMenu. Shared menu loading and closing are compiled for the JK2_MODE executable. `ui/ui_atoms.cpp:UI_SetActiveMenu`, `ui/ui_main.cpp:UI_LoadMenus`, `ui/ui_shared.cpp:Menus_CloseAll`
- **JK2MP** · applies · Menus_FindByName - Resolve named menu activation, fullscreen and popup state, outside clicks and close callbacks. `ui/ui_main.c:Load_Menu`, `ui/ui_main.c:UI_Load`, `ui/ui_main.c:UI_LoadMenus`, `ui/ui_main.c:UI_LoadNonIngame`, `ui/ui_main.c:UI_ParseMenu`, `ui/ui_main.c:UI_Pause`, `ui/ui_main.c:_UI_Init`, `ui/ui_main.c:_UI_IsFullscreen`, `ui/ui_main.c:_UI_Refresh`, `ui/ui_main.c:_UI_SetActiveMenu`, `ui/ui_shared.c:Display_VisibleMenuCount`, `ui/ui_shared.c:MenuParse_fullscreen`, `ui/ui_shared.c:MenuParse_onClose`, `ui/ui_shared.c:MenuParse_onESC`, `ui/ui_shared.c:MenuParse_onOpen`, `ui/ui_shared.c:MenuParse_outOfBounds`, `ui/ui_shared.c:MenuParse_popup`, `ui/ui_shared.c:Menu_Count`, `ui/ui_shared.c:Menu_FindItemByName`, `ui/ui_shared.c:Menu_Init`, `ui/ui_shared.c:Menu_New`, `ui/ui_shared.c:Menu_Reset`, `ui/ui_shared.c:Menu_RunCloseScript`, `ui/ui_shared.c:Menus_Activate`, `ui/ui_shared.c:Menus_ActivateByName`, `ui/ui_shared.c:Menus_AnyFullScreenVisible`, `ui/ui_shared.c:Menus_CloseAll`, `ui/ui_shared.c:Menus_CloseByName`, `ui/ui_shared.c:Menus_FindByName`, `ui/ui_shared.c:Menus_HandleOOBClick`, `ui/ui_shared.c:Menus_OpenByName`, `ui/ui_shared.c:Menus_ShowByName`, `ui/ui_shared.c:Script_Close`, `ui/ui_shared.c:Script_Open`
- **JK3SP** · applies · GI_Init - Choose active menus and restore menu context on entry, refresh or return to play. `ui/gameinfo.cpp:GI_Init`, `ui/ui_atoms.cpp:UI_ForceMenuOff`, `ui/ui_atoms.cpp:UI_Init`, `ui/ui_atoms.cpp:UI_LoadMenu_f`, `ui/ui_atoms.cpp:UI_SaveMenu_f`, `ui/ui_atoms.cpp:UI_SetActiveMenu`, `ui/ui_main.cpp:Load_Menu`, `ui/ui_main.cpp:Menus_SaveGoToMenu`, `ui/ui_main.cpp:UI_InGameMenu`, `ui/ui_main.cpp:UI_Load`, `ui/ui_main.cpp:UI_LoadMenus`, `ui/ui_main.cpp:UI_MainMenu`, `ui/ui_main.cpp:UI_ParseMenu`, `ui/ui_main.cpp:_UI_Init`, `ui/ui_main.cpp:_UI_IsFullscreen`, `ui/ui_main.cpp:_UI_Refresh`, `ui/ui_shared.cpp:Display_VisibleMenuCount`, `ui/ui_shared.cpp:MenuParse_fullscreen`, `ui/ui_shared.cpp:MenuParse_ignoreescape`, `ui/ui_shared.cpp:MenuParse_onClose`, `ui/ui_shared.cpp:MenuParse_onESC`, `ui/ui_shared.cpp:MenuParse_onOpen`, `ui/ui_shared.cpp:MenuParse_outOfBounds`, `ui/ui_shared.cpp:MenuParse_popup`, `ui/ui_shared.cpp:Menu_Count`, `ui/ui_shared.cpp:Menu_FindItemByName`, `ui/ui_shared.cpp:Menu_Init`, `ui/ui_shared.cpp:Menu_New`, `ui/ui_shared.cpp:Menu_Reset`, `ui/ui_shared.cpp:Menu_RunCloseScript`, `ui/ui_shared.cpp:Menus_Activate`, `ui/ui_shared.cpp:Menus_ActivateByName`, `ui/ui_shared.cpp:Menus_AnyFullScreenVisible`, `ui/ui_shared.cpp:Menus_CloseAll`, `ui/ui_shared.cpp:Menus_CloseByName`, `ui/ui_shared.cpp:Menus_FindByName`, `ui/ui_shared.cpp:Menus_HandleOOBClick`, `ui/ui_shared.cpp:Menus_HideItems`, `ui/ui_shared.cpp:Menus_OpenByName`, `ui/ui_shared.cpp:Menus_ShowItems`, `ui/ui_shared.cpp:Script_Close`, `ui/ui_shared.cpp:Script_Open`, `ui/ui_shared.cpp:Script_OpenGoToMenu`, `ui/ui_shared.cpp:Script_ShowMenu`
- **JK3MP** · applies · Menu_FindItemByName - Resolve named menu activation, fullscreen and popup state, outside clicks and close callbacks. `ui/ui_atoms.c:UI_OpenMenu_f`, `ui/ui_main.c:Load_Menu`, `ui/ui_main.c:UI_InSoloMenu`, `ui/ui_main.c:UI_Init`, `ui/ui_main.c:UI_Load`, `ui/ui_main.c:UI_LoadMenus`, `ui/ui_main.c:UI_LoadNonIngame`, `ui/ui_main.c:UI_ParseMenu`, `ui/ui_main.c:UI_Pause`, `ui/ui_main.c:UI_Refresh`, `ui/ui_main.c:UI_SetActiveMenu`, `ui/ui_shared.c:Display_VisibleMenuCount`, `ui/ui_shared.c:MenuParse_fullscreen`, `ui/ui_shared.c:MenuParse_onClose`, `ui/ui_shared.c:MenuParse_onESC`, `ui/ui_shared.c:MenuParse_onOpen`, `ui/ui_shared.c:MenuParse_outOfBounds`, `ui/ui_shared.c:MenuParse_popup`, `ui/ui_shared.c:Menu_Count`, `ui/ui_shared.c:Menu_FindItemByName`, `ui/ui_shared.c:Menu_Init`, `ui/ui_shared.c:Menu_New`, `ui/ui_shared.c:Menu_Reset`, `ui/ui_shared.c:Menu_RunCloseScript`, `ui/ui_shared.c:Menus_Activate`, `ui/ui_shared.c:Menus_ActivateByName`, `ui/ui_shared.c:Menus_AnyFullScreenVisible`, `ui/ui_shared.c:Menus_CloseAll`, `ui/ui_shared.c:Menus_CloseByName`, `ui/ui_shared.c:Menus_FindByName`, `ui/ui_shared.c:Menus_HandleOOBClick`, `ui/ui_shared.c:Menus_OpenByName`, `ui/ui_shared.c:Menus_ShowByName`, `ui/ui_shared.c:Script_Close`, `ui/ui_shared.c:Script_Open`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend), [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-list

**Bind list rows to feed data** · `presentation.menu-list`

Index selection and list callbacks differ from choosing the server or map data set.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The shared list control asks feeder callbacks for rows and forwards selection. Save entries provide an Outcast consumer. `ui/ui_main.cpp:UI_FeederCount`, `ui/ui_main.cpp:UI_FeederSelection`, `ui/ui_shared.cpp:Item_ListBox_Paint`
- **JK2MP** · applies · UI_FeederCount - Map list item indices to count, text, image and selection callbacks. `ui/ui_main.c:UI_FeederCount`, `ui/ui_main.c:UI_FeederItemImage`, `ui/ui_main.c:UI_FeederItemText`, `ui/ui_main.c:UI_FeederSelection`, `ui/ui_main.c:UI_GetIndexFromSelection`, `ui/ui_shared.c:ItemParse_columns`, `ui/ui_shared.c:ItemParse_doubleClick`, `ui/ui_shared.c:ItemParse_elementheight`, `ui/ui_shared.c:ItemParse_elementtype`, `ui/ui_shared.c:ItemParse_elementwidth`, `ui/ui_shared.c:ItemParse_feeder`, `ui/ui_shared.c:ItemParse_horizontalscroll`, `ui/ui_shared.c:ItemParse_notselectable`, `ui/ui_shared.c:Item_ListBox_HandleKey`, `ui/ui_shared.c:Item_ListBox_MaxScroll`, `ui/ui_shared.c:Item_ListBox_MouseEnter`, `ui/ui_shared.c:Item_ListBox_OverLB`, `ui/ui_shared.c:Item_ListBox_Paint`, `ui/ui_shared.c:Item_ListBox_ThumbDrawPosition`, `ui/ui_shared.c:Item_ListBox_ThumbPosition`, `ui/ui_shared.c:Menu_ScrollFeeder`, `ui/ui_shared.c:Menu_SetFeederSelection`, `ui/ui_shared.c:Scroll_ListBox_AutoFunc`, `ui/ui_shared.c:Scroll_ListBox_ThumbFunc`
- **JK3SP** · applies · UI_FeederCount - Map list item indices to count, text, image and selection callbacks. `ui/ui_main.cpp:UI_FeederCount`, `ui/ui_main.cpp:UI_FeederItemImage`, `ui/ui_main.cpp:UI_FeederItemText`, `ui/ui_main.cpp:UI_FeederSelection`, `ui/ui_shared.cpp:GetCurrentFeederIndex`, `ui/ui_shared.cpp:ItemParse_columns`, `ui/ui_shared.cpp:ItemParse_doubleClick`, `ui/ui_shared.cpp:ItemParse_elementheight`, `ui/ui_shared.cpp:ItemParse_elementtype`, `ui/ui_shared.cpp:ItemParse_elementwidth`, `ui/ui_shared.cpp:ItemParse_feeder`, `ui/ui_shared.cpp:ItemParse_horizontalscroll`, `ui/ui_shared.cpp:ItemParse_notselectable`, `ui/ui_shared.cpp:ItemParse_scrollhidden`, `ui/ui_shared.cpp:Item_ListBox_HandleKey`, `ui/ui_shared.cpp:Item_ListBox_MaxScroll`, `ui/ui_shared.cpp:Item_ListBox_MouseEnter`, `ui/ui_shared.cpp:Item_ListBox_OverLB`, `ui/ui_shared.cpp:Item_ListBox_Paint`, `ui/ui_shared.cpp:Item_ListBox_ThumbDrawPosition`, `ui/ui_shared.cpp:Item_ListBox_ThumbPosition`, `ui/ui_shared.cpp:Script_DecrementFeeder`, `ui/ui_shared.cpp:Script_IncrementFeeder`, `ui/ui_shared.cpp:Scroll_ListBox_AutoFunc`, `ui/ui_shared.cpp:Scroll_ListBox_ThumbFunc`
- **JK3MP** · applies · UI_FeederCount - Map list item indices to count, text, image and selection callbacks. `ui/ui_main.c:UI_FeederCount`, `ui/ui_main.c:UI_FeederItemImage`, `ui/ui_main.c:UI_FeederItemText`, `ui/ui_main.c:UI_FeederSelection`, `ui/ui_main.c:UI_GetIndexFromSelection`, `ui/ui_shared.c:ItemParse_columns`, `ui/ui_shared.c:ItemParse_doubleClick`, `ui/ui_shared.c:ItemParse_elementheight`, `ui/ui_shared.c:ItemParse_elementtype`, `ui/ui_shared.c:ItemParse_elementwidth`, `ui/ui_shared.c:ItemParse_feeder`, `ui/ui_shared.c:ItemParse_horizontalscroll`, `ui/ui_shared.c:ItemParse_notselectable`, `ui/ui_shared.c:ItemParse_scrollhidden`, `ui/ui_shared.c:Item_ListBox_HandleKey`, `ui/ui_shared.c:Item_ListBox_MaxScroll`, `ui/ui_shared.c:Item_ListBox_MouseEnter`, `ui/ui_shared.c:Item_ListBox_OverLB`, `ui/ui_shared.c:Item_ListBox_Paint`, `ui/ui_shared.c:Item_ListBox_ThumbDrawPosition`, `ui/ui_shared.c:Item_ListBox_ThumbPosition`, `ui/ui_shared.c:Menu_ScrollFeeder`, `ui/ui_shared.c:Menu_SetFeederSelection`, `ui/ui_shared.c:Scroll_ListBox_AutoFunc`, `ui/ui_shared.c:Scroll_ListBox_ThumbFunc`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend), [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-model-choice

**Commit scripted model selection** · `presentation.menu-model-choice`

Scripted writes to appearance settings differ from building an eligible skin list.

- **JK2SP** · excluded · SP character setup and campaign render media do not choose an MP team member's independent head and model through Script_SetPlayerHead. Outcast uses Kyle and Academy uses a species and part selector.
- **JK2MP** · applies · Script_SetPlayerModel and Script_SetPlayerHead write team_model and team_headmodel. `ui/ui_shared.c:Script_SetPlayerHead`, `ui/ui_shared.c:Script_SetPlayerModel`
- **JK3SP** · excluded · SP character setup and campaign render media do not choose an MP team member's independent head and model through Script_SetPlayerHead. Outcast uses Kyle and Academy uses a species and part selector.
- **JK3MP** · applies · Script_SetPlayerModel writes model directly through the display context. `ui/ui_shared.c:Script_SetPlayerModel`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-option

**Cycle discrete menu options** · `presentation.menu-option`

Enumerated and inverted cvar choices differ from continuous Q4 slider updates.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared item dispatch cycles discrete cvar choices or toggles yes and no according to the item type. `ui/ui_shared.cpp:Item_Multi_HandleKey`, `ui/ui_shared.cpp:Item_YesNo_HandleKey`
- **JK2MP** · applies · ItemParse_cvar - Cycle enumerated and boolean cvar options, including inverse yes or no controls. `ui/ui_shared.c:ItemParse_cvar`, `ui/ui_shared.c:ItemParse_cvarFloatList`, `ui/ui_shared.c:ItemParse_cvarStrList`, `ui/ui_shared.c:Item_Multi_CountSettings`, `ui/ui_shared.c:Item_Multi_FindCvarByValue`, `ui/ui_shared.c:Item_Multi_HandleKey`, `ui/ui_shared.c:Item_Multi_Paint`, `ui/ui_shared.c:Item_Multi_Setting`, `ui/ui_shared.c:Item_YesNo_HandleKey`, `ui/ui_shared.c:Item_YesNo_Paint`
- **JK3SP** · applies · ItemParse_cvar - Cycle enumerated and boolean cvar options, including inverse yes or no controls. `ui/ui_shared.cpp:ItemParse_cvar`, `ui/ui_shared.cpp:ItemParse_cvarFloatList`, `ui/ui_shared.cpp:ItemParse_cvarStrList`, `ui/ui_shared.cpp:ItemParse_invertyesno`, `ui/ui_shared.cpp:Item_Multi_CountSettings`, `ui/ui_shared.cpp:Item_Multi_FindCvarByValue`, `ui/ui_shared.cpp:Item_Multi_HandleKey`, `ui/ui_shared.cpp:Item_Multi_Paint`, `ui/ui_shared.cpp:Item_Multi_Setting`, `ui/ui_shared.cpp:Item_YesNo_HandleKey`, `ui/ui_shared.cpp:Item_YesNo_Paint`
- **JK3MP** · applies · ItemParse_cvar - Cycle enumerated and boolean cvar options, including inverse yes or no controls. `ui/ui_shared.c:ItemParse_cvar`, `ui/ui_shared.c:ItemParse_cvarFloatList`, `ui/ui_shared.c:ItemParse_cvarStrList`, `ui/ui_shared.c:ItemParse_invertyesno`, `ui/ui_shared.c:Item_Multi_CountSettings`, `ui/ui_shared.c:Item_Multi_FindCvarByValue`, `ui/ui_shared.c:Item_Multi_HandleKey`, `ui/ui_shared.c:Item_Multi_Paint`, `ui/ui_shared.c:Item_Multi_Setting`, `ui/ui_shared.c:Item_YesNo_HandleKey`, `ui/ui_shared.c:Item_YesNo_Paint`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-override

**Resolve owner-drawn menu content** · `presentation.menu-override`

Callback-specific visibility and width precede drawing, independently of widget layout.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Owner-drawn controls call the registered SP draw function, including the crosshair preview. The visibility helper alone does not establish that dispatch. `ui/ui_main.cpp:UI_OwnerDraw`, `ui/ui_shared.cpp:Item_OwnerDraw_Paint`
- **JK2MP** · applies · UI_OwnerDraw - Select visible owner-drawn fields and compute their dimensions before painting. `ui/ui_main.c:UI_OwnerDraw`, `ui/ui_main.c:UI_OwnerDrawVisible`, `ui/ui_main.c:UI_OwnerDrawWidth`, `ui/ui_shared.c:ItemParse_ownerdraw`, `ui/ui_shared.c:ItemParse_ownerdrawFlag`, `ui/ui_shared.c:Item_OwnerDraw_HandleKey`, `ui/ui_shared.c:Item_OwnerDraw_Paint`, `ui/ui_shared.c:MenuParse_ownerdraw`, `ui/ui_shared.c:MenuParse_ownerdrawFlag`
- **JK3SP** · applies · UI_OwnerDraw - Select visible owner-drawn fields and compute their dimensions before painting. `ui/ui_main.cpp:UI_OwnerDraw`, `ui/ui_main.cpp:UI_OwnerDrawVisible`, `ui/ui_main.cpp:UI_OwnerDrawWidth`, `ui/ui_shared.cpp:ItemParse_ownerdraw`, `ui/ui_shared.cpp:ItemParse_ownerdrawFlag`, `ui/ui_shared.cpp:Item_OwnerDraw_HandleKey`, `ui/ui_shared.cpp:Item_OwnerDraw_Paint`, `ui/ui_shared.cpp:MenuParse_ownerdraw`, `ui/ui_shared.cpp:MenuParse_ownerdrawFlag`
- **JK3MP** · applies · UI_OwnerDraw - Select visible owner-drawn fields and compute their dimensions before painting. `ui/ui_main.c:UI_OwnerDraw`, `ui/ui_main.c:UI_OwnerDrawVisible`, `ui/ui_main.c:UI_OwnerDrawWidth`, `ui/ui_shared.c:ItemParse_ownerdraw`, `ui/ui_shared.c:ItemParse_ownerdrawFlag`, `ui/ui_shared.c:Item_OwnerDraw_HandleKey`, `ui/ui_shared.c:Item_OwnerDraw_Paint`, `ui/ui_shared.c:MenuParse_ownerdraw`, `ui/ui_shared.c:MenuParse_ownerdrawFlag`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend), [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-paint

**Paint layered menu visuals** · `presentation.menu-paint`

Backgrounds, ranges and borders use multiple draw calls beyond a single ClassicPic rectangle.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared window and item rendering order draws backgrounds and borders before type-specific content in JK2_MODE. `ui/ui_shared.cpp:Window_Paint`, `ui/ui_shared.cpp:Item_Paint`
- **JK2MP** · applies · Menu_Paint - Interpret background, border, decoration, color and style attributes when compositing visible windows and items. `ui/ui_main.c:UI_DrawCenteredPic`, `ui/ui_shared.c:GradientBar_Paint`, `ui/ui_shared.c:ItemParse_addColorRange`, `ui/ui_shared.c:ItemParse_asset_shader`, `ui/ui_shared.c:ItemParse_backcolor`, `ui/ui_shared.c:ItemParse_background`, `ui/ui_shared.c:ItemParse_border`, `ui/ui_shared.c:ItemParse_bordercolor`, `ui/ui_shared.c:ItemParse_bordersize`, `ui/ui_shared.c:ItemParse_decoration`, `ui/ui_shared.c:ItemParse_flag`, `ui/ui_shared.c:ItemParse_forecolor`, `ui/ui_shared.c:ItemParse_outlinecolor`, `ui/ui_shared.c:ItemParse_special`, `ui/ui_shared.c:ItemParse_style`, `ui/ui_shared.c:Item_Image_Paint`, `ui/ui_shared.c:Item_Paint`, `ui/ui_shared.c:MenuParse_backcolor`, `ui/ui_shared.c:MenuParse_background`, `ui/ui_shared.c:MenuParse_border`, `ui/ui_shared.c:MenuParse_borderSize`, `ui/ui_shared.c:MenuParse_bordercolor`, `ui/ui_shared.c:MenuParse_disablecolor`, `ui/ui_shared.c:MenuParse_focuscolor`, `ui/ui_shared.c:MenuParse_forecolor`, `ui/ui_shared.c:MenuParse_outlinecolor`, `ui/ui_shared.c:MenuParse_style`, `ui/ui_shared.c:Menu_Paint`, `ui/ui_shared.c:Menu_PaintAll`, `ui/ui_shared.c:Window_Init`, `ui/ui_shared.c:Window_Paint`
- **JK3SP** · applies · GradientBar_Paint - Interpret background, border, decoration, color and style attributes when compositing visible windows and items. `ui/ui_shared.cpp:GradientBar_Paint`, `ui/ui_shared.cpp:ItemParse_addColorRange`, `ui/ui_shared.cpp:ItemParse_asset_shader`, `ui/ui_shared.cpp:ItemParse_backcolor`, `ui/ui_shared.cpp:ItemParse_background`, `ui/ui_shared.cpp:ItemParse_border`, `ui/ui_shared.cpp:ItemParse_bordercolor`, `ui/ui_shared.cpp:ItemParse_bordersize`, `ui/ui_shared.cpp:ItemParse_decoration`, `ui/ui_shared.cpp:ItemParse_flag`, `ui/ui_shared.cpp:ItemParse_forecolor`, `ui/ui_shared.cpp:ItemParse_outlinecolor`, `ui/ui_shared.cpp:ItemParse_special`, `ui/ui_shared.cpp:ItemParse_style`, `ui/ui_shared.cpp:Item_Paint`, `ui/ui_shared.cpp:MenuParse_backcolor`, `ui/ui_shared.cpp:MenuParse_background`, `ui/ui_shared.cpp:MenuParse_border`, `ui/ui_shared.cpp:MenuParse_borderSize`, `ui/ui_shared.cpp:MenuParse_bordercolor`, `ui/ui_shared.cpp:MenuParse_disablecolor`, `ui/ui_shared.cpp:MenuParse_focuscolor`, `ui/ui_shared.cpp:MenuParse_forecolor`, `ui/ui_shared.cpp:MenuParse_outlinecolor`, `ui/ui_shared.cpp:MenuParse_style`, `ui/ui_shared.cpp:Menu_Paint`, `ui/ui_shared.cpp:Menu_PaintAll`, `ui/ui_shared.cpp:Window_Init`, `ui/ui_shared.cpp:Window_Paint`
- **JK3MP** · applies · Menu_Paint - Interpret background, border, decoration, color and style attributes when compositing visible windows and items. `ui/ui_main.c:UI_DrawCenteredPic`, `ui/ui_main.c:UI_RegisterShaderNoMip`, `ui/ui_shared.c:GradientBar_Paint`, `ui/ui_shared.c:ItemParse_addColorRange`, `ui/ui_shared.c:ItemParse_asset_shader`, `ui/ui_shared.c:ItemParse_backcolor`, `ui/ui_shared.c:ItemParse_background`, `ui/ui_shared.c:ItemParse_border`, `ui/ui_shared.c:ItemParse_bordercolor`, `ui/ui_shared.c:ItemParse_bordersize`, `ui/ui_shared.c:ItemParse_decoration`, `ui/ui_shared.c:ItemParse_flag`, `ui/ui_shared.c:ItemParse_forecolor`, `ui/ui_shared.c:ItemParse_outlinecolor`, `ui/ui_shared.c:ItemParse_special`, `ui/ui_shared.c:ItemParse_style`, `ui/ui_shared.c:Item_Image_Paint`, `ui/ui_shared.c:Item_Paint`, `ui/ui_shared.c:MenuParse_backcolor`, `ui/ui_shared.c:MenuParse_background`, `ui/ui_shared.c:MenuParse_border`, `ui/ui_shared.c:MenuParse_borderSize`, `ui/ui_shared.c:MenuParse_bordercolor`, `ui/ui_shared.c:MenuParse_disablecolor`, `ui/ui_shared.c:MenuParse_focuscolor`, `ui/ui_shared.c:MenuParse_forecolor`, `ui/ui_shared.c:MenuParse_outlinecolor`, `ui/ui_shared.c:MenuParse_style`, `ui/ui_shared.c:Menu_Paint`, `ui/ui_shared.c:Menu_PaintAll`, `ui/ui_shared.c:Window_Init`, `ui/ui_shared.c:Window_Paint`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend), [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-preview

**Frame and animate a menu model** · `presentation.menu-preview`

Preview pose and skin differ from HUD icons and the equipped gameplay model.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared menu parsing accepts a model and the model control paints a framed preview. This concerns model display, not Academy saber customization. `ui/ui_shared.cpp:Item_Model_Paint`, `ui/ui_shared.cpp:ItemParse_asset_model`
- **JK2MP** · applies · ItemParse_asset_model - Resolve model, preview bounds, skin and animation before drawing a menu actor or saber. Gameplay equipment ownership remains separate. `ui/ui_shared.c:ItemParse_asset_model`, `ui/ui_shared.c:ItemParse_model_angle`, `ui/ui_shared.c:ItemParse_model_fovx`, `ui/ui_shared.c:ItemParse_model_fovy`, `ui/ui_shared.c:ItemParse_model_origin`, `ui/ui_shared.c:ItemParse_model_rotation`, `ui/ui_shared.c:Item_Model_Paint`
- **JK3SP** · applies · UI_G2SetAnim - Apply animation definitions to the UI model rather than the live player. `ui/ui_main.cpp:UI_G2SetAnim`, `ui/ui_main.cpp:UI_ParseAnimFileSet`, `ui/ui_main.cpp:UI_ParseAnimationFile`, `ui/ui_shared.cpp:ItemParse_asset_model`, `ui/ui_shared.cpp:ItemParse_asset_model_go`, `ui/ui_shared.cpp:ItemParse_isCharacter`, `ui/ui_shared.cpp:ItemParse_isSaber`, `ui/ui_shared.cpp:ItemParse_isSaber2`, `ui/ui_shared.cpp:ItemParse_model_angle`, `ui/ui_shared.cpp:ItemParse_model_fovx`, `ui/ui_shared.cpp:ItemParse_model_fovy`, `ui/ui_shared.cpp:ItemParse_model_g2anim`, `ui/ui_shared.cpp:ItemParse_model_g2anim_go`, `ui/ui_shared.cpp:ItemParse_model_g2maxs`, `ui/ui_shared.cpp:ItemParse_model_g2mins`, `ui/ui_shared.cpp:ItemParse_model_g2skin`, `ui/ui_shared.cpp:ItemParse_model_g2skin_go`, `ui/ui_shared.cpp:ItemParse_model_origin`, `ui/ui_shared.cpp:ItemParse_model_rotation`, `ui/ui_shared.cpp:Item_Model_Paint`, `ui/ui_shared.cpp:UI_ScaleModelAxis`
- **JK3MP** · applies · UI_ParseAnimationFile - Apply animation definitions to the UI model rather than the live player. `ui/ui_main.c:UI_ParseAnimationFile`, `ui/ui_shared.c:ItemParse_asset_model`, `ui/ui_shared.c:ItemParse_asset_model_go`, `ui/ui_shared.c:ItemParse_isCharacter`, `ui/ui_shared.c:ItemParse_isSaber`, `ui/ui_shared.c:ItemParse_isSaber2`, `ui/ui_shared.c:ItemParse_model_angle`, `ui/ui_shared.c:ItemParse_model_fovx`, `ui/ui_shared.c:ItemParse_model_fovy`, `ui/ui_shared.c:ItemParse_model_g2anim`, `ui/ui_shared.c:ItemParse_model_g2anim_go`, `ui/ui_shared.c:ItemParse_model_g2maxs`, `ui/ui_shared.c:ItemParse_model_g2mins`, `ui/ui_shared.c:ItemParse_model_g2scale`, `ui/ui_shared.c:ItemParse_model_g2skin`, `ui/ui_shared.c:ItemParse_model_g2skin_go`, `ui/ui_shared.c:ItemParse_model_origin`, `ui/ui_shared.c:ItemParse_model_rotation`, `ui/ui_shared.c:Item_Model_Paint`, `ui/ui_shared.c:UI_ScaleModelAxis`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend), [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-script-delay

**Resume delayed menu scripts** · `presentation.menu-script-delay`

Timing of deferred GUI actions differs from immediate command dispatch and ICARUS tasks.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The registered delay action suspends the item and defer retains a script for subsequent execution. Their shared command table is compiled for Outcast. `ui/ui_shared.cpp:Script_Delay`, `ui/ui_shared.cpp:Script_Defer`, `ui/ui_shared.cpp:Script_RunDeferred`
- **JK2MP** · applies · Script_Defer - Delay script continuation or resume a deferred action instead of completing it immediately. `ui/ui_shared.c:Script_Defer`, `ui/ui_shared.c:Script_RunDeferred`
- **JK3SP** · applies · Script_Defer - Delay script continuation or resume a deferred action instead of completing it immediately. `ui/ui_shared.cpp:Script_Defer`, `ui/ui_shared.cpp:Script_Delay`, `ui/ui_shared.cpp:Script_RunDeferred`
- **JK3MP** · applies · Script_Defer - Delay script continuation or resume a deferred action instead of completing it immediately. `ui/ui_shared.c:Script_Defer`, `ui/ui_shared.c:Script_RunDeferred`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-script-state

**Apply menu command and cvar writes** · `presentation.menu-script-state`

Applying authored values to the console differs from registering controls or testing visibility.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The item script dispatcher routes exec and setcvar to command and variable callbacks. `ui/ui_shared.cpp:Script_Exec`, `ui/ui_shared.cpp:Script_SetCvar`
- **JK2MP** · applies · Script_Exec - Execute authored commands and propagate menu values to the console variable owner. `ui/ui_shared.c:Script_Exec`, `ui/ui_shared.c:Script_SetCvar`, `ui/ui_shared.c:Script_SetCvarToCvar`
- **JK3SP** · applies · Script_Exec - Execute authored commands and propagate menu values to the console variable owner. `ui/ui_shared.cpp:Script_Exec`, `ui/ui_shared.cpp:Script_SetCvar`
- **JK3MP** · applies · Script_Exec - Execute authored commands and propagate menu values to the console variable owner. `ui/ui_shared.c:Script_Exec`, `ui/ui_shared.c:Script_SetCvar`, `ui/ui_shared.c:Script_SetCvarToCvar`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-slider

**Map slider input to a bounded value** · `presentation.menu-slider`

Q4 GUI drag and key increments require comparison separately from option cycling.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The shared slider maps keys and pointer position to its cvar range and derives the thumb location from that value. `ui/ui_shared.cpp:Item_Slider_HandleKey`, `ui/ui_shared.cpp:Item_Slider_ThumbPosition`
- **JK2MP** · applies · ItemParse_cvarFloat - Translate slider dragging and key steps into bounded cvar changes with a matching thumb position. `ui/ui_shared.c:ItemParse_cvarFloat`, `ui/ui_shared.c:Item_Slider_HandleKey`, `ui/ui_shared.c:Item_Slider_OverSlider`, `ui/ui_shared.c:Item_Slider_Paint`, `ui/ui_shared.c:Item_Slider_ThumbPosition`, `ui/ui_shared.c:Scroll_Slider_ThumbFunc`
- **JK3SP** · applies · ItemParse_cvarFloat - Translate slider dragging and key steps into bounded cvar changes with a matching thumb position. `ui/ui_shared.cpp:ItemParse_cvarFloat`, `ui/ui_shared.cpp:Item_Slider_HandleKey`, `ui/ui_shared.cpp:Item_Slider_OverSlider`, `ui/ui_shared.cpp:Item_Slider_Paint`, `ui/ui_shared.cpp:Item_Slider_ThumbPosition`, `ui/ui_shared.cpp:Scroll_Slider_ThumbFunc`
- **JK3MP** · applies · ItemParse_cvarFloat - Translate slider dragging and key steps into bounded cvar changes with a matching thumb position. `ui/ui_shared.c:ItemParse_cvarFloat`, `ui/ui_shared.c:Item_Slider_HandleKey`, `ui/ui_shared.c:Item_Slider_OverSlider`, `ui/ui_shared.c:Item_Slider_Paint`, `ui/ui_shared.c:Item_Slider_ThumbPosition`, `ui/ui_shared.c:Scroll_Slider_ThumbFunc`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-sound

**Control menu speech and loops** · `presentation.menu-sound`

Menu-specific audio ownership differs from world entity emitters and mission dialogue.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared menu scripts expose sound and voice commands and parse the looping track on menu activation. `ui/ui_shared.cpp:Script_Play`, `ui/ui_shared.cpp:Script_PlayVoice`, `ui/ui_shared.cpp:MenuParse_soundLoop`
- **JK2MP** · applies · ItemParse_focusSound - Start and stop authored menu speech, focus sounds and looping audio from menu events. `ui/ui_shared.c:ItemParse_focusSound`, `ui/ui_shared.c:MenuParse_soundLoop`, `ui/ui_shared.c:Script_Play`, `ui/ui_shared.c:Script_playLooped`
- **JK3SP** · applies · ItemParse_focusSound - Start and stop authored menu speech, focus sounds and looping audio from menu events. `ui/ui_shared.cpp:ItemParse_focusSound`, `ui/ui_shared.cpp:MenuParse_soundLoop`, `ui/ui_shared.cpp:Script_Play`, `ui/ui_shared.cpp:Script_PlayVoice`, `ui/ui_shared.cpp:Script_StopVoice`
- **JK3MP** · applies · ItemParse_focusSound - Start and stop authored menu speech, focus sounds and looping audio from menu events. `ui/ui_shared.c:ItemParse_focusSound`, `ui/ui_shared.c:MenuParse_soundLoop`, `ui/ui_shared.c:Script_Play`, `ui/ui_shared.c:Script_playLooped`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-text

**Measure and clip menu labels** · `presentation.menu-text`

Localized field fitting and cursor placement exceed the scope of aligning proportional HUD strings.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Text painting consumes measured labels. JK2_MODE includes the JK2 string-table lookup for SP labels. `ui/ui_shared.cpp:Item_Text_Paint`, `ui/ui_main.cpp:Text_Width`
- **JK2MP** · applies · UI_DrawTextBox - Resolve localized strings, font metrics and cursor or clipping behavior for labels and numeric displays. `ui/ui_atoms.c:UI_DrawTextBox`, `ui/ui_main.c:MenuFontToHandle`, `ui/ui_main.c:Text_Height`, `ui/ui_main.c:Text_Paint`, `ui/ui_main.c:Text_PaintCenter`, `ui/ui_main.c:Text_PaintWithCursor`, `ui/ui_main.c:Text_Paint_Limit`, `ui/ui_main.c:Text_Width`, `ui/ui_main.c:UI_DrawGenericNum`, `ui/ui_main.c:UI_GetStripEdString`, `ui/ui_shared.c:ItemParse_align`, `ui/ui_shared.c:ItemParse_autowrapped`, `ui/ui_shared.c:ItemParse_descText`, `ui/ui_shared.c:ItemParse_font`, `ui/ui_shared.c:ItemParse_text`, `ui/ui_shared.c:ItemParse_text2`, `ui/ui_shared.c:ItemParse_text2alignx`, `ui/ui_shared.c:ItemParse_text2aligny`, `ui/ui_shared.c:ItemParse_textalign`, `ui/ui_shared.c:ItemParse_textalignx`, `ui/ui_shared.c:ItemParse_textaligny`, `ui/ui_shared.c:ItemParse_textscale`, `ui/ui_shared.c:ItemParse_textstyle`, `ui/ui_shared.c:ItemParse_wrapped`, `ui/ui_shared.c:Item_SetTextExtents`, `ui/ui_shared.c:Item_TextColor`, `ui/ui_shared.c:Item_Text_AutoWrapped_Paint`, `ui/ui_shared.c:Item_Text_Paint`, `ui/ui_shared.c:Item_Text_Wrapped_Paint`, `ui/ui_shared.c:MenuParse_descAlignment`, `ui/ui_shared.c:MenuParse_descColor`, `ui/ui_shared.c:MenuParse_descScale`, `ui/ui_shared.c:MenuParse_descX`, `ui/ui_shared.c:MenuParse_descY`, `ui/ui_shared.c:MenuParse_font`
- **JK3SP** · applies · Text_Height - Resolve localized strings, font metrics and cursor or clipping behavior for labels and numeric displays. `ui/ui_main.cpp:Text_Height`, `ui/ui_main.cpp:Text_Paint`, `ui/ui_main.cpp:Text_PaintWithCursor`, `ui/ui_main.cpp:Text_Width`, `ui/ui_shared.cpp:HasStringLanguageChanged`, `ui/ui_shared.cpp:ItemParse_align`, `ui/ui_shared.cpp:ItemParse_autowrapped`, `ui/ui_shared.cpp:ItemParse_descText`, `ui/ui_shared.cpp:ItemParse_font`, `ui/ui_shared.cpp:ItemParse_text`, `ui/ui_shared.cpp:ItemParse_text2`, `ui/ui_shared.cpp:ItemParse_text2alignx`, `ui/ui_shared.cpp:ItemParse_text2aligny`, `ui/ui_shared.cpp:ItemParse_textalign`, `ui/ui_shared.cpp:ItemParse_textalignx`, `ui/ui_shared.cpp:ItemParse_textaligny`, `ui/ui_shared.cpp:ItemParse_textscale`, `ui/ui_shared.cpp:ItemParse_textstyle`, `ui/ui_shared.cpp:ItemParse_wrapped`, `ui/ui_shared.cpp:Item_SetTextExtents`, `ui/ui_shared.cpp:Item_TextColor`, `ui/ui_shared.cpp:Item_Text_AutoWrapped_Paint`, `ui/ui_shared.cpp:Item_Text_Paint`, `ui/ui_shared.cpp:Item_Text_Wrapped_Paint`, `ui/ui_shared.cpp:MenuParse_descAlignment`, `ui/ui_shared.cpp:MenuParse_descColor`, `ui/ui_shared.cpp:MenuParse_descScale`, `ui/ui_shared.cpp:MenuParse_descTextStyle`, `ui/ui_shared.cpp:MenuParse_descX`, `ui/ui_shared.cpp:MenuParse_descY`, `ui/ui_shared.cpp:MenuParse_font`, `ui/ui_shared.cpp:UI_MenuFontToReal`
- **JK3MP** · applies · MenuFontToHandle - Resolve localized strings, font metrics and cursor or clipping behavior for labels and numeric displays. `ui/ui_main.c:MenuFontToHandle`, `ui/ui_main.c:Text_Height`, `ui/ui_main.c:Text_Paint`, `ui/ui_main.c:Text_PaintCenter`, `ui/ui_main.c:Text_PaintWithCursor`, `ui/ui_main.c:Text_Paint_Limit`, `ui/ui_main.c:Text_Width`, `ui/ui_main.c:UI_DrawGenericNum`, `ui/ui_main.c:UI_GetStringEdString`, `ui/ui_shared.c:ItemParse_align`, `ui/ui_shared.c:ItemParse_autowrapped`, `ui/ui_shared.c:ItemParse_descText`, `ui/ui_shared.c:ItemParse_font`, `ui/ui_shared.c:ItemParse_text`, `ui/ui_shared.c:ItemParse_text2`, `ui/ui_shared.c:ItemParse_text2alignx`, `ui/ui_shared.c:ItemParse_text2aligny`, `ui/ui_shared.c:ItemParse_textalign`, `ui/ui_shared.c:ItemParse_textalignx`, `ui/ui_shared.c:ItemParse_textaligny`, `ui/ui_shared.c:ItemParse_textscale`, `ui/ui_shared.c:ItemParse_textstyle`, `ui/ui_shared.c:ItemParse_wrapped`, `ui/ui_shared.c:Item_SetTextExtents`, `ui/ui_shared.c:Item_TextColor`, `ui/ui_shared.c:Item_Text_AutoWrapped_Paint`, `ui/ui_shared.c:Item_Text_Paint`, `ui/ui_shared.c:Item_Text_Wrapped_Paint`, `ui/ui_shared.c:MenuParse_descAlignment`, `ui/ui_shared.c:MenuParse_descColor`, `ui/ui_shared.c:MenuParse_descScale`, `ui/ui_shared.c:MenuParse_descX`, `ui/ui_shared.c:MenuParse_descY`, `ui/ui_shared.c:MenuParse_font`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend), [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-text-scroll

**Scroll wrapped text in a menu** · `presentation.menu-text-scroll`

Widget line counts constrain input independently of timed mission scroll text.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared text-scroll controls build lines and clamp input-driven scrolling before painting the visible range. `ui/ui_shared.cpp:Item_TextScroll_BuildLines`, `ui/ui_shared.cpp:Item_TextScroll_HandleKey`, `ui/ui_shared.cpp:Item_TextScroll_Paint`
- **JK2MP** · applies · ItemParse_lineHeight - Build visible text lines and bound scroll input by the rendered line count. `ui/ui_shared.c:ItemParse_lineHeight`, `ui/ui_shared.c:ItemParse_maxLineChars`, `ui/ui_shared.c:Item_TextScroll_BuildLines`, `ui/ui_shared.c:Item_TextScroll_HandleKey`, `ui/ui_shared.c:Item_TextScroll_MaxScroll`, `ui/ui_shared.c:Item_TextScroll_MouseEnter`, `ui/ui_shared.c:Item_TextScroll_OverLB`, `ui/ui_shared.c:Item_TextScroll_Paint`, `ui/ui_shared.c:Item_TextScroll_ThumbDrawPosition`, `ui/ui_shared.c:Item_TextScroll_ThumbPosition`, `ui/ui_shared.c:Scroll_TextScroll_AutoFunc`, `ui/ui_shared.c:Scroll_TextScroll_ThumbFunc`
- **JK3SP** · applies · ItemParse_lineHeight - Build visible text lines and bound scroll input by the rendered line count. `ui/ui_shared.cpp:ItemParse_lineHeight`, `ui/ui_shared.cpp:Item_TextScroll_BuildLines`, `ui/ui_shared.cpp:Item_TextScroll_HandleKey`, `ui/ui_shared.cpp:Item_TextScroll_MaxScroll`, `ui/ui_shared.cpp:Item_TextScroll_MouseEnter`, `ui/ui_shared.cpp:Item_TextScroll_OverLB`, `ui/ui_shared.cpp:Item_TextScroll_Paint`, `ui/ui_shared.cpp:Item_TextScroll_ThumbDrawPosition`, `ui/ui_shared.cpp:Item_TextScroll_ThumbPosition`, `ui/ui_shared.cpp:Scroll_TextScroll_AutoFunc`, `ui/ui_shared.cpp:Scroll_TextScroll_ThumbFunc`
- **JK3MP** · applies · ItemParse_lineHeight - Build visible text lines and bound scroll input by the rendered line count. `ui/ui_shared.c:ItemParse_lineHeight`, `ui/ui_shared.c:ItemParse_maxLineChars`, `ui/ui_shared.c:Item_TextScroll_BuildLines`, `ui/ui_shared.c:Item_TextScroll_HandleKey`, `ui/ui_shared.c:Item_TextScroll_MaxScroll`, `ui/ui_shared.c:Item_TextScroll_MouseEnter`, `ui/ui_shared.c:Item_TextScroll_OverLB`, `ui/ui_shared.c:Item_TextScroll_Paint`, `ui/ui_shared.c:Item_TextScroll_ThumbDrawPosition`, `ui/ui_shared.c:Item_TextScroll_ThumbPosition`, `ui/ui_shared.c:Scroll_TextScroll_AutoFunc`, `ui/ui_shared.c:Scroll_TextScroll_ThumbFunc`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-menu-transitions

**Animate menu item transitions** · `presentation.menu-transitions`

Window timing and orbit or fade changes are independent of transient gameplay notices.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The shared menu dispatcher schedules rectangle, orbit and fade changes. This does not rely on the optional _TRANS3 path. `ui/ui_shared.cpp:Menu_TransitionItemByName`, `ui/ui_shared.cpp:Menu_OrbitItemByName`, `ui/ui_shared.cpp:Fade`
- **JK2MP** · applies · Fade - Apply timed appearance, fade, orbit and rectangle transitions during menu painting. `ui/ui_shared.c:Fade`, `ui/ui_shared.c:ItemParse_Appearance_slot`, `ui/ui_shared.c:LerpColor`, `ui/ui_shared.c:MenuParse_appearanceIncrement`, `ui/ui_shared.c:MenuParse_fadeAmount`, `ui/ui_shared.c:MenuParse_fadeClamp`, `ui/ui_shared.c:MenuParse_fadeCycle`, `ui/ui_shared.c:Menu_FadeItemByName`, `ui/ui_shared.c:Menu_OrbitItemByName`, `ui/ui_shared.c:Menu_TransitionItemByName`, `ui/ui_shared.c:Script_FadeIn`, `ui/ui_shared.c:Script_FadeOut`, `ui/ui_shared.c:Script_Orbit`, `ui/ui_shared.c:Script_Transition`
- **JK3SP** · applies · Fade - Apply timed appearance, fade, orbit and rectangle transitions during menu painting. `ui/ui_shared.cpp:Fade`, `ui/ui_shared.cpp:ItemParse_Appearance_slot`, `ui/ui_shared.cpp:LerpColor`, `ui/ui_shared.cpp:MenuParse_appearanceIncrement`, `ui/ui_shared.cpp:MenuParse_fadeAmount`, `ui/ui_shared.cpp:MenuParse_fadeClamp`, `ui/ui_shared.cpp:MenuParse_fadeCycle`, `ui/ui_shared.cpp:Menu_FadeItemByName`, `ui/ui_shared.cpp:Menu_OrbitItemByName`, `ui/ui_shared.cpp:Menu_Transition3ItemByName`, `ui/ui_shared.cpp:Menu_TransitionItemByName`, `ui/ui_shared.cpp:Script_FadeIn`, `ui/ui_shared.cpp:Script_FadeOut`, `ui/ui_shared.cpp:Script_Orbit`, `ui/ui_shared.cpp:Script_Transition`, `ui/ui_shared.cpp:Script_Transition2`, `ui/ui_shared.cpp:Script_Transition3`
- **JK3MP** · applies · Fade - Apply timed appearance, fade, orbit and rectangle transitions during menu painting. `ui/ui_shared.c:Fade`, `ui/ui_shared.c:ItemParse_Appearance_slot`, `ui/ui_shared.c:LerpColor`, `ui/ui_shared.c:MenuParse_appearanceIncrement`, `ui/ui_shared.c:MenuParse_fadeAmount`, `ui/ui_shared.c:MenuParse_fadeClamp`, `ui/ui_shared.c:MenuParse_fadeCycle`, `ui/ui_shared.c:Menu_FadeItemByName`, `ui/ui_shared.c:Menu_OrbitItemByName`, `ui/ui_shared.c:Menu_Transition3ItemByName`, `ui/ui_shared.c:Menu_TransitionItemByName`, `ui/ui_shared.c:Script_FadeIn`, `ui/ui_shared.c:Script_FadeOut`, `ui/ui_shared.c:Script_Orbit`, `ui/ui_shared.c:Script_Scale`, `ui/ui_shared.c:Script_Transition`, `ui/ui_shared.c:Script_Transition2`, `ui/ui_shared.c:Script_Transition3`

Discovery evidence in [retail first widgets](jkx-systems-source-inventory.md#retail-first-widgets).

### Scope presentation-mod-selection

**Enumerate installed mods** · `presentation.mod-selection`

Q4 game directory discovery differs from selectable map metadata and match setup.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. UI_RunMenuScript invokes the shared mod-directory listing action under JK2_MODE. This is separate from MP server filtering. `ui/ui_main.cpp:UI_LoadMods`
- **JK2MP** · applies · UI_LoadMods - Expose installed mod choices in the game menu. `ui/ui_main.c:UI_LoadMods`
- **JK3SP** · applies · UI_LoadMods - Expose installed mod choices in the game menu. `ui/ui_main.cpp:UI_LoadMods`
- **JK3MP** · applies · UI_FilterDir - Expose installed mod choices in the game menu. `ui/ui_main.c:UI_FilterDir`, `ui/ui_main.c:UI_LoadMods`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-mounted-camera

**Constrain turret and mounted views** · `presentation.mounted-camera`

Passenger and emplaced viewpoints differ from campaign gun-camera ownership.

- **JK2SP** · applies · Locked-weapon angle handling and the mounted view use the shared game entity instead of the MP passenger turret record. `game/bg_pangles.cpp:PM_UpdateViewAngles`, `cgame/cg_view.cpp:CG_RunEmplacedWeapon`
- **JK2MP** · applies · The emplaced weapon path clamps pitch to 40 for the crosshair and muzzle, without the Academy vehicle passenger view override. `cgame/cg_draw.c:CG_ScanForCrosshairEntity`
- **JK3SP** · applies · Locked-weapon angle handling and the mounted view use the shared game entity instead of the MP passenger turret record. `game/bg_pangles.cpp:PM_UpdateViewAngles`, `cgame/cg_view.cpp:CG_RunEmplacedWeapon`
- **JK3MP** · applies · CG_CheckPassengerTurretView - Apply MP passenger turret eye placement or constrain emplaced yaw. Independent from the campaign private gun view. `cgame/cg_view.c:CG_CheckPassengerTurretView`, `cgame/cg_view.c:CG_EmplacedView`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-mover-model

**Render a moving model at its evaluated pose** · `presentation.mover-model`

idEntity::Present submits the visual model independently of movement or rider compensation.

- **JK2SP** · applies · CG_Mover - Present the brush or animated mover model at the evaluated pose independently of server trajectory control. `cgame/cg_ents.cpp:CG_Mover`
- **JK2MP** · applies · CG_Mover - Present the brush or animated mover model at the evaluated pose independently of server trajectory control. `cgame/cg_ents.c:CG_Mover`
- **JK3SP** · applies · CG_Mover - Present the brush or animated mover model at the evaluated pose independently of server trajectory control. `cgame/cg_ents.cpp:CG_Mover`
- **JK3MP** · applies · CG_Mover - Present the brush or animated mover model at the evaluated pose independently of server trajectory control. `cgame/cg_ents.c:CG_Mover`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-network-model-reset

**Discard and rebuild replicated model instances** · `presentation.network-model-reset`

Network reset commands invalidate more than a weapon binding or deferred client skin.

- **JK2SP** · excluded · campaign actors do not receive remote client instance reset commands.
- **JK2MP** · applies · CG_KillCEntityInstances - Release or rebuild Ghoul2 attachments and client model state in response to server instructions. `cgame/cg_servercmds.c:CG_KillCEntityInstances`
- **JK3SP** · excluded · campaign actors do not receive remote client instance reset commands.
- **JK3MP** · applies · CG_KillCEntityG2 - Release or rebuild Ghoul2 attachments and client model state in response to server instructions. `cgame/cg_servercmds.c:CG_KillCEntityG2`, `cgame/cg_servercmds.c:CG_KillCEntityInstances`, `cgame/cg_servercmds.c:CG_KillGhoul2_f`, `cgame/cg_servercmds.c:CG_RestoreClientGhoul_f`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-npc-client-lifetime

**Manage NPC client presentation records** · `presentation.npc-client-lifetime`

Separate NPC registration lifetime differs from native server actor creation.

- **JK2SP** · applies · SP reads each NPC clientInfo directly from the game entity rather than allocating separate snapshot records. `cgame/cg_players.cpp:CG_Player`
- **JK2MP** · excluded · CG_Player looks up client slots for active MP players. The Academy ET_NPC clientInfo allocation path is absent.
- **JK3SP** · applies · SP reads each NPC clientInfo directly from the game entity rather than allocating separate snapshot records. `cgame/cg_players.cpp:CG_Player`
- **JK3MP** · applies · CG_CreateNPCClient - Allocate Academy NPC client data on presentation and free the separate structure on teardown. `cgame/cg_players.c:CG_CreateNPCClient`, `cgame/cg_players.c:CG_DestroyNPCClient`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-obituary

**Format multiplayer death and rank notices** · `presentation.obituary`

Kill text follows attribution independently of damage, frag awards and scoreboard order.

- **JK2SP** · excluded · campaign death has no ranked multiplayer killer feedback.
- **JK2MP** · applies · CG_Obituary - Select death attribution text and format rank feedback for the local killer. `cgame/cg_event.c:CG_Obituary`, `cgame/cg_event.c:CG_PlaceString`
- **JK3SP** · excluded · campaign death has no ranked multiplayer killer feedback.
- **JK3MP** · applies · CG_Obituary - Select death attribution text and format rank feedback for the local killer. `cgame/cg_event.c:CG_Obituary`, `cgame/cg_event.c:CG_PlaceString`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-overlay-fade

**Fade expiring overlay messages** · `presentation.overlay-fade`

Fade fraction controls message alpha independently of the DrawMatch event producer.

- **JK2SP** · applies · CG_FadeColor - Compute remaining display alpha from a message start time and lifetime. `cgame/cg_drawtools.cpp:CG_FadeColor`
- **JK2MP** · applies · CG_FadeColor - Compute remaining display alpha from a message start time and lifetime. `cgame/cg_drawtools.c:CG_FadeColor`
- **JK3SP** · applies · CG_FadeColor - Compute remaining display alpha from a message start time and lifetime. `cgame/cg_drawtools.cpp:CG_FadeColor`
- **JK3MP** · applies · CG_FadeColor - Compute remaining display alpha from a message start time and lifetime. `cgame/cg_drawtools.c:CG_FadeColor`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-overlay-order

**Order HUD and scoreboard layers** · `presentation.overlay-order`

Classic dispatch and DrawMatch can suppress lower-priority views before drawing individual widgets.

- **JK2SP** · applies · CG_Draw2D - gate drawing before individual overlays. `cgame/cg_draw.cpp:CG_Draw2D`
- **JK2MP** · applies · CG_Draw2D - Order cinematic, game, scoreboard and spectator overlays including early returns before ordinary HUD drawing. `cgame/cg_draw.c:CG_Draw2D`
- **JK3SP** · applies · CG_Draw2D - gate drawing before individual overlays. `cgame/cg_draw.cpp:CG_Draw2D`
- **JK3MP** · applies · CG_Draw2D - gate drawing before individual overlays. `cgame/cg_draw.c:CG_Draw2D`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-pain-twitch

**Apply transient torso recoil after pain** · `presentation.pain-twitch`

A pose rotation in UpdateAnimation differs from health feedback on the receiving camera.

- **JK2SP** · excluded · EV_PAIN toggles painDirection and updates painTime for sound debounce. The SP pose path does not consume them for a timed torso twitch.
- **JK2MP** · applies · CG_AddPainTwitch - Apply a short pain rotation to player pose after the pain timestamp. `cgame/cg_players.c:CG_AddPainTwitch`
- **JK3SP** · excluded · EV_PAIN toggles painDirection and updates painTime for sound debounce. The SP pose path does not consume them for a timed torso twitch.
- **JK3MP** · excluded · P_SetTwitchInfo updates painDirection and painTime. The MP Ghoul2 angles path lacks the active Outcast torso offset consumer.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-particle-area

**Populate snow and bubble areas** · `presentation.particle-area`

Configstring area initialization differs from acquiring individual BSE particles.

- **JK2SP** · excluded · Campaign weather is forwarded from CS_WORLD_FX to renderer commands without cgame snow or bubble particle pools.
- **JK2MP** · applies · CG_AddParticleToScene - Use CS_PARTICLES to populate area snow or bubbles, clear the pool on reset and draw via CG_AddParticles. `cgame/cg_marks.c:CG_AddParticleToScene`, `cgame/cg_marks.c:CG_ClearParticles`, `cgame/cg_marks.c:CG_NewParticleArea`, `cgame/cg_marks.c:CG_ParticleBubble`, `cgame/cg_marks.c:CG_ParticleSnow`
- **JK3SP** · excluded · Campaign weather is forwarded from CS_WORLD_FX to renderer commands without cgame snow or bubble particle pools.
- **JK3MP** · excluded · SP_misc_weather_zone registers renderer-owned weather bounds instead of the Outcast particle area population loop.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-pickup-notice

**Display newly acquired items** · `presentation.pickup-notice`

Feedback follows collection independently of pickup eligibility and respawn.

- **JK2SP** · applies · CG_DrawPickupItem - Show the recently acquired item during its pickup notification interval. `cgame/cg_draw.cpp:CG_DrawPickupItem`, `cgame/cg_event.cpp:CG_ItemPickup`
- **JK2MP** · applies · CG_ItemPickup - Record newly collected inventory for client pickup feedback. `cgame/cg_event.c:CG_ItemPickup`
- **JK3SP** · applies · CG_DrawPickupItem - Show the recently acquired item during its pickup notification interval. `cgame/cg_draw.cpp:CG_DrawPickupItem`, `cgame/cg_event.cpp:CG_ItemPickup`
- **JK3MP** · applies · CG_DrawPickupItem - Show the recently acquired item during its pickup notification interval. `cgame/cg_draw.c:CG_DrawPickupItem`, `cgame/cg_event.c:CG_ItemPickup`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-player-events

**Replay changed player feedback events** · `presentation.player-events`

Client comparison of old and new event rings differs from network transport and transition order.

- **JK2SP** · applies · CG_CheckPlayerstateEvents - Compare predicted, replicated and external player events to replay changed entries without resending the full event ring. `cgame/cg_playerstate.cpp:CG_CheckPlayerstateEvents`
- **JK2MP** · applies · CG_CheckPlayerstateEvents - Compare predicted, replicated and external player events to replay changed entries without resending the full event ring. `cgame/cg_playerstate.c:CG_CheckPlayerstateEvents`
- **JK3SP** · applies · CG_CheckPlayerstateEvents - Compare predicted, replicated and external player events to replay changed entries without resending the full event ring. `cgame/cg_playerstate.cpp:CG_CheckPlayerstateEvents`
- **JK3MP** · applies · CG_CheckPlayerstateEvents - Compare predicted, replicated and external player events to replay changed entries without resending the full event ring. `cgame/cg_playerstate.c:CG_CheckPlayerstateEvents`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-portal-surface

**Render an oriented portal surface** · `presentation.portal-surface`

Surface camera axes are distinct from a sky portal view or static visibility.

- **JK2SP** · applies · CG_Portal - Submit a portal surface with the encoded camera axes, independent of sky portal orientation. `cgame/cg_ents.cpp:CG_Portal`
- **JK2MP** · applies · CG_Portal - Submit a portal surface with the encoded camera axes, independent of sky portal orientation. `cgame/cg_ents.c:CG_Portal`
- **JK3SP** · applies · CG_Portal - Submit a portal surface with the encoded camera axes, independent of sky portal orientation. `cgame/cg_ents.cpp:CG_Portal`
- **JK3MP** · applies · CG_Portal - Submit a portal surface with the encoded camera axes, independent of sky portal orientation. `cgame/cg_ents.c:CG_Portal`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-pose-aim

**Distribute aim over actor joints** · `presentation.pose-aim`

Animator joint limits and smoothing apply after player.look chooses a target.

- **JK2SP** · applies · CG_G2PlayerAngles - Distribute actor look and movement yaw over spine, legs and neck, respecting joint clamps and smoothing. `cgame/cg_players.cpp:CG_G2ClientNeckAngles`, `cgame/cg_players.cpp:CG_G2ClientSpineAngles`, `cgame/cg_players.cpp:CG_G2PlayerAngles`, `cgame/cg_players.cpp:CG_PlayerAngles`, `cgame/cg_players.cpp:CG_PlayerLegsYawFromMovement`, `cgame/cg_players.cpp:CG_SwingAngles`, `cgame/cg_players.cpp:CG_UpdateAngleClamp`, `cgame/cg_players.cpp:CG_UpdateLookAngles`
- **JK2MP** · applies · CG_G2ClientSpineAngles - Distribute actor look and movement yaw over spine, legs and neck, respecting joint clamps and smoothing. `cgame/cg_players.c:CG_G2ClientSpineAngles`, `cgame/cg_players.c:CG_SwingAngles`
- **JK3SP** · applies · CG_G2PlayerAngles - Distribute actor look and movement yaw over spine, legs and neck, respecting joint clamps and smoothing. `cgame/cg_players.cpp:CG_G2ClientNeckAngles`, `cgame/cg_players.cpp:CG_G2ClientSpineAngles`, `cgame/cg_players.cpp:CG_G2PlayerAngles`, `cgame/cg_players.cpp:CG_PlayerAngles`, `cgame/cg_players.cpp:CG_PlayerLegsYawFromMovement`, `cgame/cg_players.cpp:CG_SwingAngles`, `cgame/cg_players.cpp:CG_UpdateAngleClamp`, `cgame/cg_players.cpp:CG_UpdateLookAngles`
- **JK3MP** · applies · CG_G2PlayerAngles - adjust the visible pose after checking ragdoll overrides. `cgame/cg_players.c:CG_G2PlayerAngles`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-postgame-record

**Store and compare tournament records** · `presentation.postgame-record`

Persistent UI best scores outlive the DrawScoreboard match review.

- **JK2SP** · excluded · campaign progression does not save tournament wins.
- **JK2MP** · applies · UpdateTournamentInfo - Assemble the Outcast postgame result and score details at intermission. Compare with the UI postgame consumer before assigning ownership. `game/g_arenas.c:UpdateTournamentInfo`, `ui/ui_atoms.c:UI_CalcPostGameStats`, `ui/ui_atoms.c:UI_ClearScores`, `ui/ui_atoms.c:UI_LoadBestScores`, `ui/ui_atoms.c:UI_SetBestScores`, `ui/ui_main.c:UI_ShowPostGame`
- **JK3SP** · excluded · campaign progression does not save tournament wins.
- **JK3MP** · excluded · UI_SetActiveMenu retains the postgame menu case without the Outcast game record comparison and best-score file update.

Discovery evidence in [menu compilation and tier scope](jkx-systems-source-inventory.md#menu-compilation-and-tier-scope), [retail first services](jkx-systems-source-inventory.md#retail-first-services).

### Scope presentation-powerup-body

**Layer powerup effects on rendered models** · `presentation.powerup-body`

Conditioned model passes differ from shield-hit feedback and HUD countdowns.

- **JK2SP** · applies · CG_Player layers timed disruption and other body effects from powerup state. `cgame/cg_players.cpp:CG_AddRefEntityWithPowerups`
- **JK2MP** · applies · CG_AddRefEntityWithPowerups - Add enabled powerup shell, light or sprite passes around a living actor separately from HUD icons. `cgame/cg_players.c:CG_AddRefEntityWithPowerups`, `cgame/cg_players.c:CG_DrawPlayerSphere`, `cgame/cg_players.c:CG_PlayerPowerups`, `cgame/cg_weapons.c:CG_AddWeaponWithPowerups`
- **JK3SP** · applies · CG_Player layers timed disruption and other body effects from powerup state. `cgame/cg_players.cpp:CG_AddRefEntityWithPowerups`
- **JK3MP** · applies · CG_AddRefEntityWithPowerups - Add enabled powerup shell, light or sprite passes around a living actor separately from HUD icons. `cgame/cg_players.c:CG_AddRefEntityWithPowerups`, `cgame/cg_players.c:CG_DrawPlayerSphere`, `cgame/cg_players.c:CG_PlayerPowerups`, `cgame/cg_weapons.c:CG_AddWeaponWithPowerups`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-powerup-icons

**Show powerup icons and duration** · `presentation.powerup-icons`

Powerup expiry differs from Force activity and the holdable selector.

- **JK2SP** · excluded · Campaign HUD power selection and CG_PowerupTimerSounds do not draw a sorted MP list of timed powerup icons.
- **JK2MP** · applies · CG_DrawPowerupIcons - Choose active powerup indicators and remaining times independently from Force effects. `cgame/cg_draw.c:CG_DrawPowerupIcons`
- **JK3SP** · excluded · Campaign HUD power selection and CG_PowerupTimerSounds do not draw a sorted MP list of timed powerup icons.
- **JK3MP** · applies · CG_DrawPowerupIcons - Choose active powerup indicators and remaining times independently from Force effects. `cgame/cg_draw.c:CG_DrawPowerupIcons`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-quick-chat

**Send the selected quick chat order** · `presentation.quick-chat`

Tactical category and recipient choice precede chat delivery and rendering.

- **JK2SP** · excluded · campaign actors cannot receive quick chat.
- **JK2MP** · excluded · CG_TaskOffense_f and voice orders are console actions. UI_OwnerDrawHandleKey lacks the Academy attack quick-chat menu selection.
- **JK3SP** · excluded · campaign actors cannot receive quick chat.
- **JK3MP** · applies · UI_Chat_Attack_HandleKey - Dispatch the highlighted tactical chat category and command to the selected recipient. `ui/ui_main.c:UI_Chat_Attack_HandleKey`, `ui/ui_main.c:UI_Chat_Defend_HandleKey`, `ui/ui_main.c:UI_Chat_Main_HandleKey`, `ui/ui_main.c:UI_Chat_Reply_HandleKey`, `ui/ui_main.c:UI_Chat_Request_HandleKey`, `ui/ui_main.c:UI_Chat_Spot_HandleKey`, `ui/ui_main.c:UI_Chat_Tactical_HandleKey`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-radar

**Project nearby contacts on radar** · `presentation.radar`

Relative range and view rotation differ from team automap visibility.

- **JK2SP** · excluded · CG_Draw2D lacks Academy MP contact projection and the radar entity list. Force Sight and targeting use different views.
- **JK2MP** · excluded · CG_Draw2D lacks Academy MP contact projection and the radar entity list. Force Sight and targeting use different views.
- **JK3SP** · excluded · CG_Draw2D lacks Academy MP contact projection and the radar entity list. Force Sight and targeting use different views.
- **JK3MP** · applies · CG_DrawRadar - Project collected client radar entities relative to local view and radar range. `cgame/cg_draw.c:CG_DrawRadar`, `cgame/cg_ents.c:CG_AddRadarEnt`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-repeater-distortion

**Gate alternate repeater distortion** · `presentation.repeater-distortion`

Refraction eligibility affects the projectile visual independently of bolt motion or damage.

- **JK2SP** · excluded · FX_RepeaterAltProjectileThink schedules repeater/alt_projectile along the velocity without testing or rendering a distortion orb.
- **JK2MP** · excluded · FX_RepeaterAltProjectileThink sends the registered projectile effect through the FX trap without a distortion gate.
- **JK3SP** · excluded · FX_RepeaterAltProjectileThink schedules repeater/alt_projectile along the velocity without testing or rendering a distortion orb.
- **JK3MP** · applies · CG_DistortionOrb - Submit an alternate projectile distortion orb only under render-to-texture FX. `cgame/fx_heavyrepeater.c:CG_DistortionOrb`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-saga-config

**Parse Saga level and team data** · `presentation.saga-config`

Outcast Saga message data differs from Academy Siege. GT_SAGA activation remains unqualified.

- **JK2SP** · excluded · GT_SAGA uses Outcast MP team data. Academy Siege has separate events.
- **JK2MP** · applies · CGSagaGetPairedValue - Read Outcast Saga level groups and paired objective fields under the GT_SAGA guard. Reachable match configuration remains unverified. `cgame/cg_saga.c:CGSagaGetPairedValue`, `cgame/cg_saga.c:CGSagaGetValueGroup`, `cgame/cg_saga.c:CG_InitSagaMode`
- **JK3SP** · excluded · GT_SAGA uses Outcast MP team data. Academy Siege has separate events.
- **JK3MP** · excluded · GT_SAGA uses Outcast MP team data. Academy Siege has separate events.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-saga-objective

**Announce Saga objective completion** · `presentation.saga-objective`

Objective number and recipient faction select a message independently of the round result.

- **JK2SP** · excluded · GT_SAGA uses Outcast MP team data. Academy Siege has separate events.
- **JK2MP** · applies · CG_SagaObjectiveCompleted - Resolve the completed Outcast Saga objective for the local team separately from the Academy Siege schema. `cgame/cg_saga.c:CG_SagaObjectiveCompleted`
- **JK3SP** · excluded · GT_SAGA uses Outcast MP team data. Academy Siege has separate events.
- **JK3MP** · excluded · GT_SAGA uses Outcast MP team data. Academy Siege has separate events.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-saga-round

**Announce a Saga round result** · `presentation.saga-round`

Win and loss messages follow a round event independently of objective updates.

- **JK2SP** · excluded · GT_SAGA uses Outcast MP team data. Academy Siege has separate events.
- **JK2MP** · applies · CG_SagaRoundOver - Show the Outcast Saga winning team announcement for round completion. `cgame/cg_saga.c:CG_SagaRoundOver`
- **JK3SP** · excluded · GT_SAGA uses Outcast MP team data. Academy Siege has separate events.
- **JK3MP** · excluded · GT_SAGA uses Outcast MP team data. Academy Siege has separate events.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-save-list

**Name and select campaign saves** · `presentation.save-list`

UI ordering and selected slot lifetime differ from Q4 save serialization.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. Shared SP menu actions enumerate saves, update load selection and choose the next available save name for the active title. `ui/ui_main.cpp:ReadSaveDirectory`, `ui/ui_main.cpp:UI_HandleLoadSelection`, `ui/ui_main.cpp:CreateNextSaveName`
- **JK2MP** · excluded · multiplayer menu dates refer to server refresh, not campaign save slots.
- **JK3SP** · applies · ReadSaveDirectory and UI_SortSaveGames manage campaign slots and selection. `ui/ui_main.cpp:CreateNextSaveName`, `ui/ui_main.cpp:ReadSaveDirectory`, `ui/ui_main.cpp:UI_AdjustSaveGameListBox`, `ui/ui_main.cpp:UI_HandleLoadSelection`, `ui/ui_main.cpp:UI_SortSaveGames`
- **JK3MP** · excluded · multiplayer menu dates refer to server refresh, not campaign save slots.

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-scene-dispatch

**Dispatch scene entities by type** · `presentation.scene-dispatch`

Raven chooses visual callbacks before submission. Q4 virtual Present dispatch is the native comparison.

- **JK2SP** · applies · CG_AddCEntity - Dispatch render processing by entity type and run the associated client think callback when present. `cgame/cg_ents.cpp:CG_AddCEntity`, `cgame/cg_ents.cpp:CG_Think`
- **JK2MP** · applies · CG_ManualEntityRender - Dispatch render processing by entity type and run the associated client think callback when present. `cgame/cg_ents.c:CG_AddCEntity`, `cgame/cg_ents.c:CG_ManualEntityRender`
- **JK3SP** · applies · CG_AddCEntity - Dispatch render processing by entity type and run the associated client think callback when present. `cgame/cg_ents.cpp:CG_AddCEntity`, `cgame/cg_ents.cpp:CG_Think`
- **JK3MP** · applies · CG_ManualEntityRender - Dispatch render processing by entity type and run the associated client think callback when present. `cgame/cg_ents.c:CG_AddCEntity`, `cgame/cg_ents.c:CG_ManualEntityRender`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-score-plum

**Show nonoverlapping score popups** · `presentation.score-plum`

World-space award positioning differs from tallying points or updating DrawMatch.

- **JK2SP** · excluded · campaign events do not award multiplayer score plums.
- **JK2MP** · applies · CG_ScorePlum - Start a short world-space score indicator and avoid stacking it at the prior position. `cgame/cg_effects.c:CG_ScorePlum`, `cgame/cg_localents.c:CG_AddScorePlum`, `game/g_combat.c:ScorePlum`
- **JK3SP** · excluded · campaign events do not award multiplayer score plums.
- **JK3MP** · applies · CG_ScorePlum - Start a short world-space score indicator and avoid stacking it at the prior position. `cgame/cg_effects.c:CG_ScorePlum`, `cgame/cg_localents.c:CG_AddScorePlum`, `game/g_combat.c:ScorePlum`

Discovery evidence in [retail first equipment](jkx-combat-source-inventory.md#retail-first-equipment), [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-screen-tint

**Combine status screen tints** · `presentation.screen-tint`

Player view blending differs from temporal camera shake and model overlays.

- **JK2SP** · excluded · CG_Draw2D draws optics and normal status graphics without the active power and recovery screen tint accumulator.
- **JK2MP** · applies · MP keeps Rage, recovery, Absorb, Protect and Ysalamiri tint timers inline in the HUD draw path. `cgame/cg_draw.c:CG_Draw2D`
- **JK3SP** · applies · CG_Draw2DScreenTints - Blend full-screen status colors from active character or environment effects. `cgame/cg_draw.cpp:CG_Draw2DScreenTints`
- **JK3MP** · applies · CG_Draw2DScreenTints - Blend full-screen status colors from active character or environment effects. `cgame/cg_draw.c:CG_Draw2DScreenTints`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-screenshot-format

**Select screenshot encoding** · `presentation.screenshot-format`

Menu choice maps to the native capture setting independently of browsing saved games.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. UI_RegisterCvars includes the ui_screenshotType update callback in the shared SP client. It translates the format token to a selection index. `ui/ui_main.cpp:UI_UpdateScreenshot`, `ui/ui_main.cpp:UI_GetScreenshotFormatForString`
- **JK2MP** · excluded · Menu_HandleKey can request a screenshot but does not select an encoder or translate the screenshot format cvar.
- **JK3SP** · applies · UI_GetScreenshotFormatForString - Translate the selected screenshot format between option label and capture setting. `ui/ui_main.cpp:UI_GetScreenshotFormatForString`, `ui/ui_main.cpp:UI_GetScreenshotFormatString`, `ui/ui_main.cpp:UI_UpdateScreenshot`
- **JK3MP** · applies · UI_GetScreenshotFormatForString - Translate the selected screenshot format between option label and capture setting. `ui/ui_cvar.c:UI_GetScreenshotFormatForString`, `ui/ui_cvar.c:UI_GetScreenshotFormatString`, `ui/ui_cvar.c:UI_UpdateScreenshot`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-script-input-lock

**Release scripted input lock** · `presentation.script-input-lock`

A client command clears suppression independently of completing an ICARUS actor task.

- **JK2SP** · applies · Lock_Disable - Release the local player lock used by scripted input suppression. `cgame/cg_consolecmds.cpp:Lock_Disable`
- **JK2MP** · excluded · the lock_disable command releases campaign controls.
- **JK3SP** · applies · Lock_Disable - Release the local player lock used by scripted input suppression. `cgame/cg_consolecmds.cpp:Lock_Disable`
- **JK3MP** · excluded · the lock_disable command releases campaign controls.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-scroll-text

**Present timed scrolling campaign text** · `presentation.scroll-text`

Timed server text differs from voice-driven captions or a menu scroll field.

- **JK2SP** · applies · CG_DrawScrollText - Resolve localized scrolling text, wrap lines and advance their vertical offset with elapsed time. `cgame/cg_servercmds.cpp:CG_ScrollText_f`, `cgame/cg_text.cpp:CG_DrawScrollText`, `cgame/cg_text.cpp:CG_ScrollText`
- **JK2MP** · excluded · MP server commands support printing and chat. They do not schedule the campaign scroll text command. UI scroll controls are separate.
- **JK3SP** · applies · CG_DrawScrollText - Resolve localized scrolling text, wrap lines and advance their vertical offset with elapsed time. `cgame/cg_servercmds.cpp:CG_ScrollText_f`, `cgame/cg_text.cpp:CG_DrawScrollText`, `cgame/cg_text.cpp:CG_ScrollText`
- **JK3MP** · excluded · MP server commands support printing and chat. They do not schedule the campaign scroll text command. UI scroll controls are separate.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-server-bone-pose

**Apply replicated bone angles** · `presentation.server-bone-pose`

Server-directed overrides supplement the base animator pose independently of local aim.

- **JK2SP** · excluded · SP shares game Ghoul2 models with the client. Pose changes do not use the replicated boneIndex and CS_G2BONES override array.
- **JK2MP** · excluded · CG_G2PlayerAngles and TurretClientRun calculate poses locally without decoding four indexed server bone angle overrides.
- **JK3SP** · excluded · SP shares game Ghoul2 models with the client. Pose changes do not use the replicated boneIndex and CS_G2BONES override array.
- **JK3MP** · applies · CG_G2ServerBoneAngles - Apply server-specified bone angle overrides to the client model independently of ordinary gait. `cgame/cg_players.c:CG_G2ServerBoneAngles`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-server-command-dispatch

**Route received server commands** · `presentation.server-command-dispatch`

Server messages select parsers independently of the Q4 local command registry.

- **JK2SP** · applies · CG_ServerCommand - Resolve client-facing server commands and dispatch individual parsers. Distinct from local console command registration. `cgame/cg_servercmds.cpp:CG_ServerCommand`, `cgame/cg_servercmds.cpp:svcmdcmp`
- **JK2MP** · applies · CG_ServerCommand - Resolve client-facing server commands and dispatch individual parsers. Distinct from local console command registration. `cgame/cg_servercmds.c:CG_ServerCommand`
- **JK3SP** · applies · CG_ServerCommand - Resolve client-facing server commands and dispatch individual parsers. Distinct from local console command registration. `cgame/cg_servercmds.cpp:CG_ServerCommand`, `cgame/cg_servercmds.cpp:svcmdcmp`
- **JK3MP** · applies · CG_ServerCommand - Resolve client-facing server commands and dispatch individual parsers. Distinct from local console command registration. `cgame/cg_servercmds.c:CG_ServerCommand`, `cgame/cg_servercmds.c:svcmdcmp`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-server-filter

**Sort and filter available servers** · `presentation.server-filter`

The Q4 browser is the comparison point for visible rows independently of ping refresh.

- **JK2SP** · excluded · campaign selection has no network server listing.
- **JK2MP** · applies · UI_BinaryServerInsertion - Build the displayed server subset from the selected source, filter, validity checks and sort order. `ui/ui_main.c:UI_BinaryServerInsertion`, `ui/ui_main.c:UI_BuildServerDisplayList`, `ui/ui_main.c:UI_DrawNetFilter`, `ui/ui_main.c:UI_DrawNetSource`, `ui/ui_main.c:UI_InsertServerIntoDisplayList`, `ui/ui_main.c:UI_NetFilter_HandleKey`, `ui/ui_main.c:UI_NetSource_HandleKey`, `ui/ui_main.c:UI_RemoveServerFromDisplayList`, `ui/ui_main.c:UI_ServersQsortCompare`, `ui/ui_main.c:UI_ServersSort`
- **JK3SP** · excluded · campaign selection has no network server listing.
- **JK3MP** · applies · GetNetSourceString - Build the displayed server subset from the selected source, filter, validity checks and sort order. `ui/ui_main.c:GetNetSourceString`, `ui/ui_main.c:UI_BinaryServerInsertion`, `ui/ui_main.c:UI_BuildServerDisplayList`, `ui/ui_main.c:UI_DrawNetFilter`, `ui/ui_main.c:UI_DrawNetSource`, `ui/ui_main.c:UI_FilterDescription`, `ui/ui_main.c:UI_InsertServerIntoDisplayList`, `ui/ui_main.c:UI_NetFilter_HandleKey`, `ui/ui_main.c:UI_NetSource_HandleKey`, `ui/ui_main.c:UI_RemoveServerFromDisplayList`, `ui/ui_main.c:UI_ServerInfoIsValid`, `ui/ui_main.c:UI_ServersQsortCompare`, `ui/ui_main.c:UI_ServersSort`, `ui/ui_main.c:UI_SourceForLAN`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-server-join

**Submit a connection request for a selected server** · `presentation.server-join`

Outcast dispatches connect inline. Academy also checks passwords. The Q4 browser owns address selection before any actual connection.

- **JK2SP** · excluded · campaign selection does not join a remote server.
- **JK2MP** · applies · UI_RunMenuScript dispatches JoinServer and FoundPlayerJoinServer by appending connect with the selected address. `ui/ui_main.c:UI_RunMenuScript`
- **JK3SP** · excluded · campaign selection does not join a remote server.
- **JK3MP** · applies · UI_CheckPassword - Collect server details and authorize the menu connection request. `ui/ui_main.c:UI_CheckPassword`, `ui/ui_main.c:UI_JoinServer`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-server-print

**Print server feedback to the console** · `presentation.server-print`

Native console output differs from chat rotation or center-print fading.

- **JK2SP** · applies · CG_Print_f - Forward server-provided printable feedback to the player console. `cgame/cg_servercmds.cpp:CG_Print_f`
- **JK2MP** · applies · The print command resolves the message then calls CG_Printf inline. `cgame/cg_servercmds.c:CG_ServerCommand`
- **JK3SP** · applies · CG_Print_f - Forward server-provided printable feedback to the player console. `cgame/cg_servercmds.cpp:CG_Print_f`
- **JK3MP** · applies · CG_Print_f - Forward server-provided printable feedback to the player console. `cgame/cg_servercmds.c:CG_Print_f`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-server-refresh

**Schedule server list refreshes** · `presentation.server-refresh`

Q4 discovery and ping deadlines differ from sorting rows. The last refresh timestamp belongs here.

- **JK2SP** · excluded · campaign menu has no match discovery refresh deadlines.
- **JK2MP** · applies · UI_DoServerRefresh - Schedule refresh and pending ping processing until completion or cancellation. `ui/ui_main.c:UI_DoServerRefresh`, `ui/ui_main.c:UI_DrawServerRefreshDate`, `ui/ui_main.c:UI_StartServerRefresh`, `ui/ui_main.c:UI_StopServerRefresh`, `ui/ui_main.c:UI_UpdatePendingPings`
- **JK3SP** · excluded · campaign menu has no match discovery refresh deadlines.
- **JK3MP** · applies · UI_StartServerRefresh formats the last refresh date and initiates ping processing. `ui/ui_main.c:GetMonthAbbrevString`, `ui/ui_main.c:UI_DoServerRefresh`, `ui/ui_main.c:UI_DrawServerRefreshDate`, `ui/ui_main.c:UI_StartServerRefresh`, `ui/ui_main.c:UI_StopServerRefresh`, `ui/ui_main.c:UI_UpdatePendingPings`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-server-status

**Display server details and player search** · `presentation.server-status`

The browser detail query and response differ from refreshing the available server list.

- **JK2SP** · excluded · campaign loading receives no remote match status.
- **JK2MP** · applies · UI_BuildFindPlayerList - Fetch and present server status, player search results and server messages. `ui/ui_main.c:UI_BuildFindPlayerList`, `ui/ui_main.c:UI_BuildServerStatus`, `ui/ui_main.c:UI_DrawServerMOTD`, `ui/ui_main.c:UI_GetServerStatusInfo`, `ui/ui_main.c:UI_SortServerStatusInfo`
- **JK3SP** · excluded · campaign loading receives no remote match status.
- **JK3MP** · applies · UI_BuildFindPlayerList - Fetch and present server status, player search results and server messages. `ui/ui_main.c:UI_BuildFindPlayerList`, `ui/ui_main.c:UI_BuildServerStatus`, `ui/ui_main.c:UI_DrawServerMOTD`, `ui/ui_main.c:UI_GetServerStatusInfo`, `ui/ui_main.c:UI_SortServerStatusInfo`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-shader-cvar

**Resolve cvar-indirected menu shaders** · `presentation.shader-cvar`

The star prefix can substitute a shader name before native Q4 material lookup.

- **JK2SP** · excluded · The shared SP cl_ui import assigns re.RegisterShaderNoMip directly. It does not interpret a leading star as a cvar before shader registration.
- **JK2MP** · excluded · The UI shader trap directly passes its name to UI_R_REGISTERSHADERNOMIP without dereferencing a menu cvar.
- **JK3SP** · excluded · The shared SP cl_ui import assigns re.RegisterShaderNoMip directly. It does not interpret a leading star as a cvar before shader registration.
- **JK3MP** · applies · trap_R_RegisterShaderNoMip - Resolve cvar-indirected menu shaders. `ui/ui_syscalls.c:trap_R_RegisterShaderNoMip`

Discovery evidence in [retail first bridges](jkx-systems-source-inventory.md#retail-first-bridges).

### Scope presentation-shield-surface

**Draw the portable shield surface** · `presentation.shield-surface`

Visible team color and dimensions differ from shield deployment eligibility and collision.

- **JK2SP** · excluded · SP has no HI_SHIELD placement and CG_Special portable barrier dispatch. Personal armor and shield stations draw separately.
- **JK2MP** · applies · CG_Special - Dispatch the active portable shield model and draw its oriented surface using the stored team and dimensions. `cgame/cg_ents.c:CG_Special`, `cgame/cg_ents.c:FX_AddOrientedLine`, `cgame/cg_ents.c:FX_DrawPortableShield`
- **JK3SP** · excluded · SP has no HI_SHIELD placement and CG_Special portable barrier dispatch. Personal armor and shield stations draw separately.
- **JK3MP** · applies · CG_Special - Dispatch the active portable shield model and draw its oriented surface using the stored team and dimensions. `cgame/cg_ents.c:CG_Special`, `cgame/cg_ents.c:FX_AddOrientedLine`, `cgame/cg_ents.c:FX_DrawPortableShield`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-siege-class

**Refresh Siege class and objective choices** · `presentation.siege-class`

Class preview and team selection precede validation, distinct from Classic round timers.

- **JK2SP** · excluded · the team and class contract requires GT_SIEGE in Academy MP.
- **JK2MP** · excluded · the team and class contract requires GT_SIEGE in Academy MP.
- **JK3SP** · excluded · the team and class contract requires GT_SIEGE in Academy MP.
- **JK3MP** · applies · UI_OpenSiegeMenu_f - Resolve class and team choices and refresh displayed equipment or objective indicators on selection. `ui/ui_atoms.c:UI_OpenSiegeMenu_f`, `ui/ui_main.c:UI_FindCurrentSiegeTeamClass`, `ui/ui_main.c:UI_SetSiegeObjectiveGraphicPos`, `ui/ui_main.c:UI_SetSiegeTeams`, `ui/ui_main.c:UI_SiegeClassCnt`, `ui/ui_main.c:UI_SiegeClassNum`, `ui/ui_main.c:UI_SiegeInit`, `ui/ui_main.c:UI_SiegeSetCvarsForClass`, `ui/ui_main.c:UI_UpdateCvarsForClass`, `ui/ui_main.c:UI_UpdateSiegeObjectiveGraphics`, `ui/ui_main.c:UI_UpdateSiegeStatusIcons`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-siege-portrait

**Resolve Siege portrait resources** · `presentation.siege-portrait`

Class portrait asset selection is independent of valid class choice or display geometry.

- **JK2SP** · excluded · the team and class contract requires GT_SIEGE in Academy MP.
- **JK2MP** · excluded · the team and class contract requires GT_SIEGE in Academy MP.
- **JK3SP** · excluded · the team and class contract requires GT_SIEGE in Academy MP.
- **JK3MP** · applies · BG_GetUIPortrait - Resolve class portrait resources for the Siege interface. `game/bg_saga.c:BG_GetUIPortrait`, `game/bg_saga.c:BG_GetUIPortraitFile`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope presentation-siege-radar

**Toggle authored Siege radar markers** · `presentation.siege-radar`

An activated entity determines marker availability before client radar projection.

- **JK2SP** · excluded · the team and class contract requires GT_SIEGE in Academy MP.
- **JK2MP** · excluded · the team and class contract requires GT_SIEGE in Academy MP.
- **JK3SP** · excluded · the team and class contract requires GT_SIEGE in Academy MP.
- **JK3MP** · applies · SP_info_siege_radaricon - Expose or withdraw an authored objective radar marker on activation. `game/g_saga.c:SP_info_siege_radaricon`, `game/g_saga.c:SiegeIconUse`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope presentation-sight-reveal

**Reveal actors through Force Sight** · `presentation.sight-reveal`

Shell selection differs from activating Seeing to counter Mind Trick.

- **JK2SP** · excluded · The Outcast campaign uses targeting hints and goggles without the FP_SEE actor reveal pass.
- **JK2MP** · applies · MP tests local FP_SEE for other players, including the aura shell depth rule and Mind Trick visibility. `cgame/cg_players.c:CG_Player`
- **JK3SP** · applies · CG_AddForceSightShell - Select Force-visible actors and add a reveal shell independently of body model registration. `cgame/cg_players.cpp:CG_AddForceSightShell`, `cgame/cg_players.cpp:CG_PlayerCanSeeCent`
- **JK3MP** · applies · MP tests local FP_SEE for other players, including the aura shell depth rule and Mind Trick visibility. `cgame/cg_players.c:CG_Player`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-smoke-puff

**Initialize moving smoke puffs** · `presentation.smoke-puff`

A puff receives velocity and lifetime before transient fade or pool retirement.

- **JK2SP** · excluded · The local LE_PUFF producer CG_ForcePushBlur emits Force distortion instead of initializing the MP smoke puff lifetime and velocity.
- **JK2MP** · applies · CG_SmokePuff - Allocate a moving puff with start time, lifetime, radius and color for local entity rendering. `cgame/cg_effects.c:CG_SmokePuff`
- **JK3SP** · excluded · The local LE_PUFF producer CG_ForcePushBlur emits Force distortion instead of initializing the MP smoke puff lifetime and velocity.
- **JK3MP** · applies · CG_SmokePuff - Allocate a moving puff with start time, lifetime, radius and color for local entity rendering. `cgame/cg_effects.c:CG_SmokePuff`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-speaker-origin

**Locate sound emitters on brush models** · `presentation.speaker-origin`

A brush midpoint changes the emitter location before playback independently of MP sound tracking or saber travel.

- **JK2SP** · applies · CG_SetEntitySoundPosition - Place spatial audio at interpolated origin or brush center separately from MP sound tracking. `cgame/cg_ents.cpp:CG_SetEntitySoundPosition`
- **JK2MP** · applies · CG_SetEntitySoundPosition - offset brush audio by the inline model midpoint. `cgame/cg_ents.c:CG_SetEntitySoundPosition`
- **JK3SP** · applies · CG_SetEntitySoundPosition - Place spatial audio at interpolated origin or brush center separately from MP sound tracking. `cgame/cg_ents.cpp:CG_SetEntitySoundPosition`
- **JK3MP** · applies · CG_SetEntitySoundPosition - offset brush audio by the inline model midpoint. `cgame/cg_ents.c:CG_SetEntitySoundPosition`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-speech-event

**Suppress or forward speech events** · `presentation.speech-event`

Campaign skipping and network event routing precede emitter playback and script task completion.

- **JK2SP** · applies · G_SpeechEvent updates the emitter and selects custom voice sounds directly without the Academy skip guard. `game/g_utils.cpp:G_SpeechEvent`
- **JK2MP** · excluded · Player taunts enter the event stream directly from movement. The campaign and Academy MP NPC speech gate has no NPC voice queue in Outcast MP.
- **JK3SP** · applies · G_SpeechEvent tests cinematic skipping before speech events. `game/g_utils.cpp:G_SpeechEvent`
- **JK3MP** · applies · G_SpeechEvent forwards the speech event in multiplayer. `game/g_utils.c:G_SpeechEvent`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope presentation-speech-head-bob

**Move the speaking head while looking** · `presentation.speech-head-bob`

Voice-driven head motion is independent of selecting blink or lip poses on the animator.

- **JK2SP** · applies · CG_AddHeadBob - Vary speaking head movement from voice activity while maintaining look angles. `cgame/cg_players.cpp:CG_AddHeadBob`
- **JK2MP** · excluded · MP buffers voice chats for playback. The Outcast player angles path has no speech-driven look or nod update.
- **JK3SP** · applies · CG_AddHeadBob - Vary speaking head movement from voice activity while maintaining look angles. `cgame/cg_players.cpp:CG_AddHeadBob`
- **JK3MP** · excluded · CG_G2PlayerHeadAnims selects FACE_TALK from voice volume but does not add a spoken head bob offset to look angles.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-step-camera

**Smooth the camera after a stair step** · `presentation.step-camera`

CalculateRenderView uses native view offsets. Step decay differs from hull traversal.

- **JK2SP** · applies · CG_StepOffset - Decay the vertical stair displacement over STEP_TIME without changing player physics. `cgame/cg_view.cpp:CG_StepOffset`
- **JK2MP** · applies · CG_StepOffset - Decay the vertical stair displacement over STEP_TIME without changing player physics. `cgame/cg_view.c:CG_StepOffset`
- **JK3SP** · applies · CG_StepOffset - Decay the vertical stair displacement over STEP_TIME without changing player physics. `cgame/cg_view.cpp:CG_StepOffset`
- **JK3MP** · applies · CG_StepOffset - Decay the vertical stair displacement over STEP_TIME without changing player physics. `cgame/cg_view.c:CG_StepOffset`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-stick-sound

**Choose missile attachment sound** · `presentation.stick-sound`

Weapon-specific audio starts on attachment independently of later support motion.

- **JK2SP** · applies · CG_MissileStick - Select attachment audio by missile weapon type independently of movement of its support. `cgame/cg_weapons.cpp:CG_MissileStick`
- **JK2MP** · excluded · The MP EV_MISSILE_STICK case only issues DEBUGNAME and breaks without selecting an attachment sound.
- **JK3SP** · applies · CG_MissileStick - Select attachment audio by missile weapon type independently of movement of its support. `cgame/cg_weapons.cpp:CG_MissileStick`
- **JK3MP** · excluded · The MP EV_MISSILE_STICK case only issues DEBUGNAME and breaks without selecting an attachment sound.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-surface-debris

**Emit smoke and debris on component loss** · `presentation.surface-debris`

Detachment initiates cosmetic fragments after gameplay component damage.

- **JK2SP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK2MP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK3SP** · excluded · G_FlyVehicleDestroySurface hides parts and records removed surfaces. The client does not compare the MP surface masks to emit smoke and debris on changes.
- **JK3MP** · applies · CG_CreateSurfaceDebris - Spawn debris and smoke when detachable vehicle surfaces are destroyed, independently of component health. `cgame/cg_players.c:CG_CreateSurfaceDebris`, `cgame/cg_players.c:CG_CreateSurfaceSmoke`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-tag-placement

**Compose an attachment transform** · `presentation.tag-placement`

Joint or tag rotation determines pose independently of deciding which weapon to bind.

- **JK2SP** · applies · CG_PositionEntityOnTag - Attach a child to an interpolated tag or Ghoul2 bolt and optionally compose local rotation. `cgame/cg_ents.cpp:CG_PositionEntityOnTag`, `cgame/cg_ents.cpp:CG_PositionRotatedEntityOnTag`, `cgame/cg_ents.cpp:G2_BoltToGhoul2Model`, `cgame/cg_players.cpp:CG_GetTagWorldPosition`
- **JK2MP** · applies · CG_PositionEntityOnTag - Attach a child to an interpolated tag or Ghoul2 bolt and optionally compose local rotation. `cgame/cg_ents.c:CG_PositionEntityOnTag`, `cgame/cg_ents.c:CG_PositionRotatedEntityOnTag`, `cgame/cg_main.c:C_GetBoltPos`
- **JK3SP** · applies · CG_PositionEntityOnTag - Attach a child to an interpolated tag or Ghoul2 bolt and optionally compose local rotation. `cgame/cg_ents.cpp:CG_PositionEntityOnTag`, `cgame/cg_ents.cpp:CG_PositionRotatedEntityOnTag`, `cgame/cg_ents.cpp:G2_BoltToGhoul2Model`, `cgame/cg_players.cpp:CG_GetTagWorldPosition`
- **JK3MP** · applies · CG_PositionEntityOnTag - Attach a child to an interpolated tag or Ghoul2 bolt and optionally compose local rotation. `cgame/cg_ents.c:CG_PositionEntityOnTag`, `cgame/cg_ents.c:CG_PositionRotatedEntityOnTag`, `cgame/cg_ents.c:CG_RenderTimeEntBolt`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-talk-indicator

**Time the campaign speaker portrait** · `presentation.talk-indicator`

Actor portrait eligibility differs from caption text or local inventory selection.

- **JK2SP** · applies · CG_DrawTalk - Display the dialogue portrait when the current conversational text deadline is active. `cgame/cg_draw.cpp:CG_DrawTalk`
- **JK2MP** · excluded · MP response heads belong to voice commands. The MP draw loop does not advance the SP speaker portrait deadline.
- **JK3SP** · excluded · Academy campaign CG_Draw2D omits the Outcast timed speaking portrait while caption text is handled independently.
- **JK3MP** · excluded · MP response heads belong to voice commands. The MP draw loop does not advance the SP speaker portrait deadline.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-target-beam

**Override authored beam effect endpoints** · `presentation.target-beam`

An event customizes a beam and its impact independently of the underlying line primitive.

- **JK2SP** · applies · CG_DrawTargetBeam - Copy and modify the beam primitive using the target endpoints before playback. `cgame/cg_effects.cpp:CG_DrawTargetBeam`
- **JK2MP** · excluded · CG_Beam passes entity positions to an RT_BEAM refEntity without overriding primitives on a copied beam FX template and playing its impact effect.
- **JK3SP** · applies · CG_DrawTargetBeam - Copy and modify the beam primitive using the target endpoints before playback. `cgame/cg_effects.cpp:CG_DrawTargetBeam`
- **JK3MP** · excluded · CG_Beam passes entity positions to an RT_BEAM refEntity without overriding primitives on a copied beam FX template and playing its impact effect.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-target-command

**Send a command to the crosshair target** · `presentation.target-command`

A target query supplies a command recipient independently of chat or reticle coloring.

- **JK2SP** · applies · CG_TargetCommand_f - Direct tcmd to the current crosshair player using the client target query. `cgame/cg_consolecmds.cpp:CG_TargetCommand_f`
- **JK2MP** · applies · CG_TargetCommand_f - Direct tcmd to the current crosshair player using the client target query. `cgame/cg_consolecmds.c:CG_TargetCommand_f`
- **JK3SP** · applies · CG_TargetCommand_f - Direct tcmd to the current crosshair player using the client target query. `cgame/cg_consolecmds.cpp:CG_TargetCommand_f`
- **JK3MP** · applies · CG_TargetCommand_f - Direct tcmd to the current crosshair player using the client target query. `cgame/cg_consolecmds.c:CG_TargetCommand_f`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-team-orders

**Issue and acknowledge timed team tasks** · `presentation.team-orders`

The order deadline and response differ from choosing the selected teammate.

- **JK2SP** · excluded · campaign orders do not carry network captain acknowledgements.
- **JK2MP** · applies · CG_ConfirmOrder_f - Issue role-specific task commands and accept or reject a pending team order using the issuing leader and deadline. `cgame/cg_consolecmds.c:CG_ConfirmOrder_f`, `cgame/cg_consolecmds.c:CG_DenyOrder_f`, `cgame/cg_consolecmds.c:CG_NextOrder_f`, `cgame/cg_consolecmds.c:CG_TaskCamp_f`, `cgame/cg_consolecmds.c:CG_TaskDefense_f`, `cgame/cg_consolecmds.c:CG_TaskEscort_f`, `cgame/cg_consolecmds.c:CG_TaskFollow_f`, `cgame/cg_consolecmds.c:CG_TaskOffense_f`, `cgame/cg_consolecmds.c:CG_TaskOwnFlag_f`, `cgame/cg_consolecmds.c:CG_TaskPatrol_f`, `cgame/cg_consolecmds.c:CG_TaskRetrieve_f`, `cgame/cg_consolecmds.c:CG_TaskSuicide_f`, `cgame/cg_newDraw.c:CG_CheckOrderPending`, `cgame/cg_servercmds.c:CG_ValidOrder`
- **JK3SP** · excluded · campaign orders do not carry network captain acknowledgements.
- **JK3MP** · excluded · Cmd_TeamTask_f accepts direct changes. The Academy console table omits the Outcast pending order cycle and timed confirmation.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-team-overlay

**Show teammate locations and status** · `presentation.team-overlay`

A compact roster uses status data beyond DrawScoreboard ranking rows.

- **JK2SP** · excluded · campaign companions do not supply a network team roster.
- **JK2MP** · applies · CG_DrawTeamOverlay - List current teammates with locations and status outside the full scoreboard. `cgame/cg_draw.c:CG_DrawTeamOverlay`, `cgame/cg_servercmds.c:CG_ParseTeamInfo`
- **JK3SP** · excluded · campaign companions do not supply a network team roster.
- **JK3MP** · applies · CG_DrawTeamOverlay - List current teammates with locations and status outside the full scoreboard. `cgame/cg_draw.c:CG_DrawTeamOverlay`, `cgame/cg_servercmds.c:CG_ParseTeamInfo`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-team-selection

**Select team members and display team identities** · `presentation.team-selection`

Teammate selection publishes the recipient. Clan and opponent labels consume team identity separately from spectator camera and team assignment.

- **JK2SP** · excluded · campaign actors lack multiplayer team chat addresses.
- **JK2MP** · applies · CG_NextTeamMember_f - Advance or retreat the selected team member independently of spectating. `cgame/cg_consolecmds.c:CG_NextTeamMember_f`, `cgame/cg_consolecmds.c:CG_PrevTeamMember_f`, `cgame/cg_newDraw.c:CG_GetSelectedPlayer`, `cgame/cg_newDraw.c:CG_SelectNextPlayer`, `cgame/cg_newDraw.c:CG_SelectPrevPlayer`, `cgame/cg_newDraw.c:CG_SetSelectedPlayerName`, `ui/ui_main.c:UI_BuildPlayerList`, `ui/ui_main.c:UI_ClanName_HandleKey`, `ui/ui_main.c:UI_DrawClanLogo`, `ui/ui_main.c:UI_DrawClanName`, `ui/ui_main.c:UI_DrawOpponentLogo`, `ui/ui_main.c:UI_DrawOpponentLogoMetal`, `ui/ui_main.c:UI_DrawOpponentLogoName`, `ui/ui_main.c:UI_DrawOpponentName`, `ui/ui_main.c:UI_DrawPlayerLogo`, `ui/ui_main.c:UI_DrawPlayerLogoMetal`, `ui/ui_main.c:UI_DrawPlayerLogoName`, `ui/ui_main.c:UI_DrawRedBlue`, `ui/ui_main.c:UI_DrawSelectedPlayer`, `ui/ui_main.c:UI_DrawTeamMember`, `ui/ui_main.c:UI_DrawTeamName`, `ui/ui_main.c:UI_NextOpponent`, `ui/ui_main.c:UI_OpponentName_HandleKey`, `ui/ui_main.c:UI_PriorOpponent`, `ui/ui_main.c:UI_RedBlue_HandleKey`, `ui/ui_main.c:UI_SelectedPlayer_HandleKey`, `ui/ui_main.c:UI_TeamIndexFromName`, `ui/ui_main.c:UI_TeamMember_HandleKey`, `ui/ui_main.c:UI_TeamName_HandleKey`
- **JK3SP** · excluded · campaign actors lack multiplayer team chat addresses.
- **JK3MP** · applies · CG_GetSelectedPlayer - Validate the selected teammate, advance through sorted team members and publish the selected name. `cgame/cg_newDraw.c:CG_GetSelectedPlayer`, `ui/ui_main.c:UI_BuildPlayerList`, `ui/ui_main.c:UI_DrawClanLogo`, `ui/ui_main.c:UI_DrawClanName`, `ui/ui_main.c:UI_DrawOpponentLogo`, `ui/ui_main.c:UI_DrawOpponentLogoMetal`, `ui/ui_main.c:UI_DrawOpponentLogoName`, `ui/ui_main.c:UI_DrawOpponentName`, `ui/ui_main.c:UI_DrawPlayerLogo`, `ui/ui_main.c:UI_DrawPlayerLogoMetal`, `ui/ui_main.c:UI_DrawPlayerLogoName`, `ui/ui_main.c:UI_DrawRedBlue`, `ui/ui_main.c:UI_DrawSelectedPlayer`, `ui/ui_main.c:UI_DrawTeamMember`, `ui/ui_main.c:UI_DrawTeamName`, `ui/ui_main.c:UI_NextOpponent`, `ui/ui_main.c:UI_OpponentName_HandleKey`, `ui/ui_main.c:UI_PriorOpponent`, `ui/ui_main.c:UI_RedBlue_HandleKey`, `ui/ui_main.c:UI_SelectedPlayer_HandleKey`, `ui/ui_main.c:UI_TeamIndexFromName`, `ui/ui_main.c:UI_TeamMember_HandleKey`, `ui/ui_main.c:UI_TeamName`, `ui/ui_main.c:UI_TeamName_HandleKey`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation), [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-third-person-alpha

**Fade a model obstructing the chase view** · `presentation.third-person-alpha`

A per-frame opacity decision supplements camera clipping and idEntity::Present.

- **JK2SP** · applies · The local character uses third-person alpha overrides or cg_thirdPersonAlpha directly rather than tracing vehicle camera obstruction. `cgame/cg_players.cpp:CG_Player`
- **JK2MP** · excluded · CG_Player uses trickAlpha for Mind Trick and suppresses Speed trails. This is unrelated to camera obstruction.
- **JK3SP** · applies · The local character uses third-person alpha overrides or cg_thirdPersonAlpha directly rather than tracing vehicle camera obstruction. `cgame/cg_players.cpp:CG_Player`
- **JK3MP** · applies · CG_CheckThirdPersonAlpha - Adjust the local character or vehicle transparency when it obstructs third-person viewing. `cgame/cg_players.c:CG_CheckThirdPersonAlpha`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-third-person-camera

**Clip and damp the third-person camera** · `presentation.third-person-camera`

Chase eye and target movement follow viewpoint selection in CalculateRenderView.

- **JK2SP** · applies · CG_OffsetThirdPersonView - Construct the chase target and eye, reset damping on discontinuity and clip camera movement against the scene. `cgame/cg_view.cpp:CG_CalcIdealThirdPersonViewLocation`, `cgame/cg_view.cpp:CG_CalcIdealThirdPersonViewTarget`, `cgame/cg_view.cpp:CG_OffsetThirdPersonView`, `cgame/cg_view.cpp:CG_ResetThirdPersonViewDamp`, `cgame/cg_view.cpp:CG_UpdateThirdPersonCameraDamp`, `cgame/cg_view.cpp:CG_UpdateThirdPersonTargetDamp`
- **JK2MP** · applies · CG_OffsetThirdPersonView - Construct the chase target and eye, reset damping on discontinuity and clip camera movement against the scene. `cgame/cg_view.c:CG_CalcIdealThirdPersonViewLocation`, `cgame/cg_view.c:CG_CalcIdealThirdPersonViewTarget`, `cgame/cg_view.c:CG_OffsetThirdPersonView`, `cgame/cg_view.c:CG_ResetThirdPersonViewDamp`, `cgame/cg_view.c:CG_UpdateThirdPersonCameraDamp`, `cgame/cg_view.c:CG_UpdateThirdPersonTargetDamp`
- **JK3SP** · applies · CG_OffsetThirdPersonView - Construct the chase target and eye, reset damping on discontinuity and clip camera movement against the scene. `cgame/cg_view.cpp:CG_CalcIdealThirdPersonViewLocation`, `cgame/cg_view.cpp:CG_CalcIdealThirdPersonViewTarget`, `cgame/cg_view.cpp:CG_OffsetThirdPersonView`, `cgame/cg_view.cpp:CG_ResetThirdPersonViewDamp`, `cgame/cg_view.cpp:CG_UpdateThirdPersonCameraDamp`, `cgame/cg_view.cpp:CG_UpdateThirdPersonTargetDamp`
- **JK3MP** · applies · CG_OffsetThirdPersonView - Construct the chase target and eye, reset damping on discontinuity and clip camera movement against the scene. `cgame/cg_view.c:CG_CalcIdealThirdPersonViewLocation`, `cgame/cg_view.c:CG_CalcIdealThirdPersonViewTarget`, `cgame/cg_view.c:CG_OffsetThirdPersonView`, `cgame/cg_view.c:CG_ResetThirdPersonViewDamp`, `cgame/cg_view.c:CG_UpdateThirdPersonCameraDamp`, `cgame/cg_view.c:CG_UpdateThirdPersonTargetDamp`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-transient-fade

**Animate transient models and puffs** · `presentation.transient-fade`

Local entity travel, scale and fade differ from primitive envelopes in BSE.

- **JK2SP** · applies · CG_AddFadeModel - Scale and fade local models or puffs using remaining duration and optional travel. `cgame/cg_localents.cpp:CG_AddFadeModel`, `cgame/cg_localents.cpp:CG_AddFadeRGB`, `cgame/cg_localents.cpp:CG_AddFadeScaleModel`, `cgame/cg_localents.cpp:CG_AddPuff`
- **JK2MP** · applies · CG_AddFadeRGB - Scale and fade local models or puffs using remaining duration and optional travel. `cgame/cg_localents.c:CG_AddFadeRGB`, `cgame/cg_localents.c:CG_AddFadeScaleModel`, `cgame/cg_localents.c:CG_AddFallScaleFade`, `cgame/cg_localents.c:CG_AddMoveScaleFade`, `cgame/cg_localents.c:CG_AddPuff`, `cgame/cg_localents.c:CG_AddScaleFade`
- **JK3SP** · applies · CG_AddFadeModel - Scale and fade local models or puffs using remaining duration and optional travel. `cgame/cg_localents.cpp:CG_AddFadeModel`, `cgame/cg_localents.cpp:CG_AddFadeRGB`, `cgame/cg_localents.cpp:CG_AddFadeScaleModel`, `cgame/cg_localents.cpp:CG_AddPuff`
- **JK3MP** · applies · CG_AddFadeRGB - Scale and fade local models or puffs using remaining duration and optional travel. `cgame/cg_localents.c:CG_AddFadeRGB`, `cgame/cg_localents.c:CG_AddFadeScaleModel`, `cgame/cg_localents.c:CG_AddFallScaleFade`, `cgame/cg_localents.c:CG_AddMoveScaleFade`, `cgame/cg_localents.c:CG_AddPuff`, `cgame/cg_localents.c:CG_AddScaleFade`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-transport-shell

**Pulse an unlit returning player saber** · `presentation.transport-shell`

A conditional overlay follows base submission independently of powerup icons or actual transport.

- **JK2SP** · applies · CG_AddRefEntWithTransportEffect - Add the conditional pulsating overlay after submitting the base actor or object. `cgame/cg_ents.cpp:CG_AddRefEntWithTransportEffect`
- **JK2MP** · applies · The owner marks its returning saber with bolt3 equal to 999 during manual rendering. CG_General tints the hilt and submits pulsing yellow sprites. `cgame/cg_players.c:CG_Player`, `cgame/cg_ents.c:CG_General`
- **JK3SP** · applies · CG_AddRefEntWithTransportEffect - Add the conditional pulsating overlay after submitting the base actor or object. `cgame/cg_ents.cpp:CG_AddRefEntWithTransportEffect`
- **JK3MP** · applies · The owner marks its returning saber with bolt3 equal to 999 during manual rendering. CG_General tints the hilt and submits pulsing yellow sprites. `cgame/cg_players.c:CG_Player`, `cgame/cg_ents.c:CG_General`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-turret-aim

**Smooth turret orientation on the client** · `presentation.turret-aim`

Visible turret bone motion differs from authoritative firing and mounted camera constraints.

- **JK2SP** · excluded · SP turret_aim advances the turret on the game entity. CG_General consumes its pose rather than smoothing target angles in a separate MP client thinker.
- **JK2MP** · applies · CreepToPosition - Interpolate visible turret angles toward the target and update its client Ghoul2 pose. `cgame/cg_turret.c:CreepToPosition`, `cgame/cg_turret.c:TurretClientRun`
- **JK3SP** · excluded · SP turret_aim advances the turret on the game entity. CG_General consumes its pose rather than smoothing target angles in a separate MP client thinker.
- **JK3MP** · applies · CreepToPosition - Interpolate visible turret angles toward the target and update its client Ghoul2 pose. `cgame/cg_turret.c:CreepToPosition`, `cgame/cg_turret.c:TurretClientRun`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-ui-settings

**Apply staged UI settings** · `presentation.ui-settings`

Native Q4 cvar synchronization and reset differ from reacting to changes in the game client.

- **JK2SP** · applies · OpenJK builds code/ui under JK2_MODE. The shared SP script dispatch stages and applies video settings and exposes reset-default commands. JK2_MODE selects its own HUD file. `ui/ui_main.cpp:UI_GetVideoSetup`, `ui/ui_main.cpp:UI_UpdateVideoSetup`, `ui/ui_main.cpp:UI_ResetDefaults`
- **JK2MP** · applies · UI_DrawGLInfo - Synchronize staged UI variables with engine settings and defaults. Native Q4 settings remain a comparison target. `ui/ui_main.c:UI_DrawGLInfo`, `ui/ui_main.c:UI_GetVideoSetup`, `ui/ui_main.c:UI_RegisterCvars`, `ui/ui_main.c:UI_Update`, `ui/ui_main.c:UI_UpdateCvars`, `ui/ui_main.c:UI_UpdateVideoSetup`
- **JK3SP** · applies · UI_CheckVid1Data - Synchronize staged UI variables with engine settings and defaults. Native Q4 settings remain a comparison target. `ui/ui_main.cpp:UI_CheckVid1Data`, `ui/ui_main.cpp:UI_DrawGLInfo`, `ui/ui_main.cpp:UI_GetVideoSetup`, `ui/ui_main.cpp:UI_RegisterCvars`, `ui/ui_main.cpp:UI_ResetDefaults`, `ui/ui_main.cpp:UI_Update`, `ui/ui_main.cpp:UI_UpdateCvars`, `ui/ui_main.cpp:UI_UpdateVideoSetup`
- **JK3MP** · applies · UI_RegisterCvars - Synchronize staged UI variables with engine settings and defaults. Native Q4 settings remain a comparison target. `ui/ui_cvar.c:UI_RegisterCvars`, `ui/ui_cvar.c:UI_UpdateCvars`, `ui/ui_main.c:UI_DrawGLInfo`, `ui/ui_main.c:UI_GetVideoSetup`, `ui/ui_main.c:UI_Update`, `ui/ui_main.c:UI_UpdateVideoSetup`

Discovery evidence in [retail first frontend](jkx-systems-source-inventory.md#retail-first-frontend).

### Scope presentation-unavailable-pickup

**Desaturate unusable pickups** · `presentation.unavailable-pickup`

Player eligibility affects model tint independently of pickup grant or model pose.

- **JK2SP** · excluded · CG_Item rejects hidden pickups and draws icon or model effects without the MP inventory eligibility desaturation pass.
- **JK2MP** · applies · CG_GreyItem - Desaturate a pickup that cannot benefit the observing Force alignment or state. `cgame/cg_ents.c:CG_GreyItem`
- **JK3SP** · excluded · CG_Item rejects hidden pickups and draws icon or model effects without the MP inventory eligibility desaturation pass.
- **JK3MP** · applies · CG_GreyItem - Desaturate a pickup that cannot benefit the observing Force alignment or state. `cgame/cg_ents.c:CG_GreyItem`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-use-hint

**Indicate an available interaction** · `presentation.use-hint`

Use eligibility drives an icon separately from reticle classification or activation.

- **JK2SP** · excluded · The Outcast HUD draws targeting and lock feedback without the Academy SP interaction availability icon.
- **JK2MP** · excluded · The MP crosshair and status paths do not consume the SP local player interaction availability flag for a use prompt.
- **JK3SP** · applies · CG_UseIcon - Display a use indicator only when CanUseInfrontOf reports an interactable entity. `cgame/cg_draw.cpp:CG_UseIcon`
- **JK3MP** · excluded · The MP crosshair and status paths do not consume the SP local player interaction availability flag for a use prompt.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-vehicle-brackets

**Mark vehicle targets and lead points** · `presentation.vehicle-brackets`

Vehicle eligibility and motion control bracket projection independently of gauges or radar.

- **JK2SP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK2MP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK3SP** · excluded · The SP crosshair and rocket lock are separate. CG_Draw2D does not project the MP bracket entity list or lead markers.
- **JK3MP** · applies · CG_CheckTargetVehicle - Validate target vehicle, project its screen position and draw target brackets or dotted lead line. `cgame/cg_draw.c:CG_BracketEntity`, `cgame/cg_draw.c:CG_CheckTargetVehicle`, `cgame/cg_draw.c:CG_DottedLine`, `cgame/cg_draw.c:CG_DrawBracketedEntities`, `cgame/cg_ents.c:CG_AddBracketedEnt`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-vehicle-droid

**Place a droid on its vehicle** · `presentation.vehicle-droid`

A vehicle-specific mount determines the droid pose beyond generic joint composition.

- **JK2SP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK2MP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK3SP** · applies · The game binds *droidunit and moves the attached droid from the vehicle bolt in AttachRiders. `game/g_client.cpp:G_SetG2PlayerModelInfo`, `game/g_vehicles.cpp:AttachRiders`
- **JK3MP** · applies · CG_VehicleAttachDroidUnit - Position the attached droid using the vehicle mount transform. `cgame/cg_players.c:CG_VehicleAttachDroidUnit`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-vehicle-fire

**Select a vehicle muzzle effect** · `presentation.vehicle-fire`

Vehicle weapon indices choose the firing joint independently of player WeaponPresentation.

- **JK2SP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK2MP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK3SP** · applies · Firing selects ready muzzle tags. Client vehicle rendering resolves the configured muzzle weapon to its effect. `game/g_weapon.cpp:FireVehicleWeapon`, `cgame/cg_players.cpp:CG_Player`
- **JK3MP** · applies · CG_VehMuzzleFireFX - Resolve the correct vehicle muzzle and submit the fire cue on a weapon event. `cgame/cg_event.c:CG_CalcVehMuzzle`, `cgame/cg_event.c:CG_VehMuzzleFireFX`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-vehicle-fx

**Attach exhaust and vehicle damage cues** · `presentation.vehicle-fx`

Vehicle state selects continuous emissions apart from health meters and detached debris.

- **JK2SP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK2MP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK3SP** · applies · CG_BoltedEffects - Choose attached vehicle damage or exhaust cues using current vehicle state rather than HUD health. `cgame/cg_players.cpp:CG_BoltedEffects`
- **JK3MP** · applies · CG_VehicleEffects - Choose attached vehicle damage or exhaust cues using current vehicle state rather than HUD health. `cgame/cg_players.c:CG_VehicleEffects`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-vehicle-impact

**Resolve vehicle weapon impact visuals** · `presentation.vehicle-impact`

The originating mounted weapon selects effect media independently of impact damage.

- **JK2SP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK2MP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK3SP** · applies · CG_VehicleWeaponImpact - Choose the mounted projectile impact effect from the originating vehicle weapon data. `cgame/cg_weapons.cpp:CG_VehicleWeaponImpact`
- **JK3MP** · applies · CG_VehicleWeaponImpact - Choose the mounted projectile impact effect from the originating vehicle weapon data. `cgame/cg_weapons.c:CG_VehicleWeaponImpact`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-vehicle-shield

**Gate vehicle shield overlays** · `presentation.vehicle-shield`

Vehicle visibility and hit age differ from absorbing damage or showing a player shield impact.

- **JK2SP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK2MP** · excluded · the Outcast walker path lacks Academy vehicleInfo weapon and component data.
- **JK3SP** · excluded · G_VehUpdateShields exposes shield amount through activeForcePass. The cgame damage blend is player feedback rather than a vehicle damageTime overlay.
- **JK3MP** · applies · CG_VehicleShouldDrawShields - Determine whether vehicle shield feedback is still due and visible before drawing it. `cgame/cg_players.c:CG_VehicleShouldDrawShields`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-view-border

**Fill the unused viewport border** · `presentation.view-border`

Native viewport sizing differs from choosing FOV or drawing a single HUD image.

- **JK2SP** · applies · CG_TileClear - Tile the uncovered region when the player chooses a viewport smaller than the screen. `cgame/cg_drawtools.cpp:CG_TileClear`, `cgame/cg_drawtools.cpp:CG_TileClearBox`
- **JK2MP** · applies · CG_TileClear - Tile the uncovered region when the player chooses a viewport smaller than the screen. `cgame/cg_drawtools.c:CG_TileClear`, `cgame/cg_drawtools.c:CG_TileClearBox`
- **JK3SP** · applies · CG_TileClear - Tile the uncovered region when the player chooses a viewport smaller than the screen. `cgame/cg_drawtools.cpp:CG_TileClear`, `cgame/cg_drawtools.cpp:CG_TileClearBox`
- **JK3MP** · applies · CG_TileClear - Tile the uncovered region when the player chooses a viewport smaller than the screen. `cgame/cg_drawtools.c:CG_TileClear`, `cgame/cg_drawtools.c:CG_TileClearBox`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-view-weapon-motion

**Offset the first-person weapon model** · `presentation.view-weapon-motion`

Weapon bob differs from CalculateRenderView eye displacement and projectile launch origin.

- **JK2SP** · applies · CG_CalculateWeaponPosition - Offset the first-person weapon for movement and view changes without changing launch direction. `cgame/cg_weapons.cpp:CG_CalculateWeaponPosition`
- **JK2MP** · applies · CG_CalculateWeaponPosition - Offset the first-person weapon for movement and view changes without changing launch direction. `cgame/cg_weapons.c:CG_CalculateWeaponPosition`
- **JK3SP** · applies · CG_CalculateWeaponPosition - Offset the first-person weapon for movement and view changes without changing launch direction. `cgame/cg_weapons.cpp:CG_CalculateWeaponPosition`
- **JK3MP** · applies · CG_CalculateWeaponPosition - Offset the first-person weapon for movement and view changes without changing launch direction. `cgame/cg_weapons.c:CG_CalculateWeaponPosition`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-voice-menu-timeout

**Expire the voice response menu** · `presentation.voice-menu-timeout`

An inactivity deadline restores console offset independently of voice queue throttling.

- **JK2SP** · excluded · campaign dialogue has no player voice response menu.
- **JK2MP** · applies · CG_DrawTimedMenus - Close the voice menu and reset console offset after 2500 ms of inactivity. `cgame/cg_draw.c:CG_DrawTimedMenus`, `cgame/cg_newDraw.c:CG_ShowResponseHead`
- **JK3SP** · excluded · campaign dialogue has no player voice response menu.
- **JK3MP** · applies · CG_DrawTimedMenus - Close the voice menu and reset console offset after 2500 ms of inactivity. `cgame/cg_draw.c:CG_DrawTimedMenus`, `cgame/cg_newDraw.c:CG_ShowResponseHead`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-voice-taunt

**Choose praise and insult voice commands** · `presentation.voice-taunt`

Request-specific phrase selection precedes addressing the recipient or playing buffered audio.

- **JK2SP** · excluded · campaign NPC taunts do not route player chat commands.
- **JK2MP** · applies · CG_TauntDeathInsult_f - Select an authored voice command for a particular praise or insult request. `cgame/cg_consolecmds.c:CG_TauntDeathInsult_f`, `cgame/cg_consolecmds.c:CG_TauntGauntlet_f`, `cgame/cg_consolecmds.c:CG_TauntKillInsult_f`, `cgame/cg_consolecmds.c:CG_TauntPraise_f`, `cgame/cg_consolecmds.c:CG_TauntTaunt_f`
- **JK3SP** · excluded · campaign NPC taunts do not route player chat commands.
- **JK3MP** · excluded · Cmd_VoiceCommand_f transmits an explicit Siege voice sound and G_SetTauntAnim selects gestures. Neither selects contextual praise or death insults.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-walker-yaw

**Turn walker legs toward locomotion** · `presentation.walker-yaw`

AT-ST stance limits differ from ordinary spine aim and vehicle movement physics.

- **JK2SP** · applies · CG_ATSTLegsYaw - Turn walker legs toward locomotion using AT-ST yaw constraints rather than ordinary humanoid swing. `cgame/cg_players.cpp:CG_ATSTLegsYaw`
- **JK2MP** · applies · CG_SwingAnglesATST - Turn walker legs toward locomotion using AT-ST yaw constraints rather than ordinary humanoid swing. `cgame/cg_players.c:CG_SwingAnglesATST`
- **JK3SP** · applies · CG_ATSTLegsYaw - Turn walker legs toward locomotion using AT-ST yaw constraints rather than ordinary humanoid swing. `cgame/cg_players.cpp:CG_ATSTLegsYaw`
- **JK3MP** · excluded · CG_G2PlayerAngles does not consume the Outcast AT-ST player override. Academy walkers use vehicle orientation instead.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-weapon-media

**Bind weapon visuals and effect callbacks** · `presentation.weapon-media`

Media setup precedes WeaponPresentation charge and discharge. Map graphics cover broader resources.

- **JK2SP** · applies · CG_RegisterWeapon resolves weapon models and client effect dependencies. `cgame/cg_weapons.cpp:CG_RegisterItemVisuals`, `cgame/cg_weapons.cpp:CG_RegisterWeapon`
- **JK2MP** · applies · CG_RegisterWeapon - Resolve weapon and matching ammo presentation assets and weapon-specific effect callbacks during MP registration. `cgame/cg_weaponinit.c:CG_RegisterWeapon`, `cgame/cg_weapons.c:CG_RegisterItemVisuals`
- **JK3SP** · applies · CG_RegisterWeapon resolves weapon models and client effect dependencies. `cgame/cg_weapons.cpp:CG_RegisterItemVisuals`, `cgame/cg_weapons.cpp:CG_RegisterWeapon`
- **JK3MP** · applies · CG_RegisterWeapon - Resolve weapon and matching ammo presentation assets and weapon-specific effect callbacks during MP registration. `cgame/cg_weaponinit.c:CG_RegisterWeapon`, `cgame/cg_weapons.c:CG_RegisterItemVisuals`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-weapon-pose

**Translate torso frames into weapon poses** · `presentation.weapon-pose`

View-model animation differs from advancing the body pose or positioning the weapon.

- **JK2SP** · applies · CG_MapTorsoToWeaponFrame - Map the actor torso frame into view-weapon animation frames. `cgame/cg_weapons.cpp:CG_MapTorsoToWeaponFrame`
- **JK2MP** · applies · CG_MapTorsoToWeaponFrame - Map the actor torso frame into view-weapon animation frames. `cgame/cg_weapons.c:CG_MapTorsoToWeaponFrame`
- **JK3SP** · applies · CG_MapTorsoToWeaponFrame - Map the actor torso frame into view-weapon animation frames. `cgame/cg_weapons.cpp:CG_MapTorsoToWeaponFrame`
- **JK3MP** · applies · CG_MapTorsoToWeaponFrame - Map the actor torso frame into view-weapon animation frames. `cgame/cg_weapons.c:CG_MapTorsoToWeaponFrame`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-weather-command

**Forward authored weather commands** · `presentation.weather-command`

Client parsing supplies renderer world effects independently of local particle area setup.

- **JK2SP** · applies · Initial registration and later CS_WORLD_FX updates feed authored commands to the SP renderer. `cgame/cg_servercmds.cpp:CG_ConfigStringModified`
- **JK2MP** · excluded · CG_SnowLink operates on client weather particles without forwarding global world effect commands to the renderer.
- **JK3SP** · applies · Initial registration and later CS_WORLD_FX updates feed authored commands to the SP renderer. `cgame/cg_servercmds.cpp:CG_ConfigStringModified`
- **JK3MP** · applies · CG_ParseWeatherEffect - Pass a configured weather command to renderer world effects after removing its protocol prefix. `cgame/cg_main.c:CG_ParseWeatherEffect`, `cgame/cg_spawn.c:SP_misc_weather_zone`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-world-sound

**Emit sound at a fixed world point** · `presentation.world-sound`

A supplied position differs from following an actor emitter through StartSound.

- **JK2SP** · applies · G_SoundAtSpot - World-space sounds use the supplied origin independently of moving actor emitters. `game/g_utils.cpp:G_SoundAtSpot`
- **JK2MP** · applies · G_SoundAtLoc - World-space sounds use the supplied origin independently of moving actor emitters. `game/g_utils.c:G_SoundAtLoc`
- **JK3SP** · applies · G_SoundAtSpot - World-space sounds use the supplied origin independently of moving actor emitters. `game/g_utils.cpp:G_SoundAtSpot`
- **JK3MP** · applies · G_SoundAtLoc - World-space sounds use the supplied origin independently of moving actor emitters. `game/g_utils.c:G_SoundAtLoc`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope presentation-world-speaker

**Randomize speaker retrigger times** · `presentation.world-speaker`

Autonomous wait and variance differ from explicit mission loop commands and sound positioning.

- **JK2SP** · applies · CG_Speaker - Choose the next automatic speaker playback from wait and random parameters. `cgame/cg_ents.cpp:CG_Speaker`
- **JK2MP** · applies · CG_Speaker - Choose the next automatic speaker playback from wait and random parameters. `cgame/cg_ents.c:CG_Speaker`
- **JK3SP** · applies · CG_Speaker - Choose the next automatic speaker playback from wait and random parameters. `cgame/cg_ents.cpp:CG_Speaker`
- **JK3MP** · applies · CG_Speaker - Choose the next automatic speaker playback from wait and random parameters. `cgame/cg_ents.c:CG_Speaker`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-zoom-command

**Record manual zoom transitions** · `presentation.zoom-command`

Zoom time changes precede view interpolation. Handler registration in Outcast MP remains unresolved.

- **JK2SP** · excluded · CG_ZoomDown_f and CG_ZoomUp_f are commented out. Binocular toggles and field of view interpolation belong to the separate optics and view decisions.
- **JK2MP** · applies · CG_ZoomDown_f and CG_ZoomUp_f record time. Active registration remains unverified. `cgame/cg_view.c:CG_ZoomDown_f`, `cgame/cg_view.c:CG_ZoomUp_f`
- **JK3SP** · excluded · The header declarations provide no active press and release handlers. Binocular toggles and field of view interpolation belong to the separate optics and view decisions.
- **JK3MP** · excluded · The header declarations provide no active press and release handlers. Binocular toggles and field of view interpolation belong to the separate optics and view decisions.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope presentation-zoom-mask

**Draw active scopes and binocular masks** · `presentation.zoom-mask`

Magnification changes visible overlays independently of accepting a zoom request or adjusting fog.

- **JK2SP** · applies · CG_DrawZoomMask - Render scope or binocular overlays by active zoom state and magnification, distinct from goggles inventory ownership. `cgame/cg_draw.cpp:CG_DrawBinocularNumbers`, `cgame/cg_draw.cpp:CG_DrawZoomMask`
- **JK2MP** · applies · CG_DrawZoomMask - Render scope or binocular overlays by active zoom state and magnification, distinct from goggles inventory ownership. `cgame/cg_draw.c:CG_DrawZoomMask`
- **JK3SP** · applies · CG_DrawZoomMask - Render scope or binocular overlays by active zoom state and magnification, distinct from goggles inventory ownership. `cgame/cg_draw.cpp:CG_DrawBinocularNumbers`, `cgame/cg_draw.cpp:CG_DrawZoomMask`
- **JK3MP** · applies · CG_DrawZoomMask - Render scope or binocular overlays by active zoom state and magnification, distinct from goggles inventory ownership. `cgame/cg_draw.c:CG_DrawZoomMask`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation presentation-action-camera

[Frame special attacks in third person](#scope-presentation-action-camera)

- **JK3MP** · missing. CalculateRenderView chooses the ordinary third-person offset. Its chase branch does not try a saber-special action viewpoint first.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · missing. CalculateRenderView uses configured chase angle, distance and height for ordinary third person. Saber attacks do not override the local camera here.

### Implementation presentation-action-timer

[Display a timed local action bar](#scope-presentation-action-timer)

- **JK3MP** · missing. DrawHUDJK3 and DrawMatch display meters and match deadlines without the local event-driven generic action timer.

### Implementation presentation-actor-face

[Select speech and blink facial poses](#scope-presentation-actor-face)

- **JK2SP, JK3SP** · `presentation.actor-face.sp.owner1` · AI Think and the player blink tick now share [actor facial playback](#actor-facial-playback). The legacy skin extension is independent of the skeletal path.
- **JK3MP** · `presentation.actor-face.mp.player` · The original roster binding in 571fe5c9d supplied skin and body joints only. 573eed001 and 74b4fc1b0 add native head channels and speech and expression decisions on player bodies. Replicated NPC identity remains missing.

### Implementation presentation-actor-icons

[Place player status sprites](#scope-presentation-actor-icons)

- **JK2MP, JK3MP** · missing. Network isLagged is read into the player and drives local HUD feedback. idActor::Present draws shock and glow and the player model, and DrawMatch renders team rows. Neither places a talk or connection sprite over the remote head.

### Implementation presentation-actor-lerp

[Seed and advance actor animation interpolation](#scope-presentation-actor-lerp)

- **JK2SP, JK3SP** · partial · `presentation.actor-lerp.sp.owner1` · `src/game/anim/Anim_Blend.cpp:idAnimator::CreateFrame`. UpdateAnimation samples and blends active channels on the native animator. Raven discontinuity resets and first-frame conditions remain unverified.
- **JK2MP, JK3MP** · partial · `presentation.actor-lerp.mp.owner2` · `src/game/anim/Anim_Blend.cpp:idAnimator::CreateFrame`. UpdateAnimation samples and blends active channels on the native animator. Raven discontinuity resets and first-frame conditions remain unverified.

### Implementation presentation-actor-radius

[Choose the render radius for an entity](#scope-presentation-actor-radius)

- **JK3MP** · missing. SetupGameModelMP selects player rigs and the animator supplies frame bounds. No Academy NPC class or vehicle g2radius enters the player snapshot or the HUD bracket decision.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · partial · `presentation.actor-radius.sp.owner1` · `src/game/Entity.cpp:idAnimatedEntity::UpdateAnimation`. idAnimatedEntity::UpdateAnimation asks the animator for changed-frame bounds. This supplies native model extents rather than reproducing the retail entity radius, scale and fallback choices.
- **JK2MP** · partial · `presentation.actor-radius.mp.owner1` · `src/game/Entity.cpp:idAnimatedEntity::UpdateAnimation`. idAnimatedEntity::UpdateAnimation asks the animator for changed-frame bounds. This supplies native model extents rather than reproducing the retail entity radius, scale and fallback choices.

### Implementation presentation-actor-shadow

[Choose actor shadow projection](#scope-presentation-actor-shadow)

- **JK2SP, JK3SP** · partial · `presentation.actor-shadow.sp.owner1` · `src/game/Player.cpp:idPlayer::DrawShadow`. Think and MP prediction select player and head shadow suppression by view and settings. Native light shadows replace Raven ground projection.
- **JK2MP, JK3MP** · partial · `presentation.actor-shadow.mp.owner2` · `src/game/Player.cpp:idPlayer::DrawShadow`. Think and MP prediction select player and head shadow suppression by view and settings. Native light shadows replace Raven ground projection.

### Implementation presentation-actor-shock

[Attach electric arcs to the victim](#scope-presentation-actor-shock)

- **JK2SP, JK3SP** · partial · `presentation.actor-shock.sp.owner1` · `src/game/jkx/ai/ActorShock.h:PresentActorShock@1`. idActor::Present consumes shockedUntil through the shared helper and randomizes electric overlays and crackle. Bolt-sampled arcs remain unconfirmed.
- **JK3MP** · partial · `presentation.actor-shock.mp.owner2` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::PresentShock`. Present deduplicates electrification per frame, uses predicted life and deadline and applies an overlay. This does not establish Raven skeleton bolt arcs.

Additional variants reviewed against `2909bd671`

- **JK2MP** · partial · `presentation.actor-shock.mp.owner1` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::PresentShock`. PresentShock consumes the replicated deadline once per frame. PresentActorShock flickers two electric shaders and crackle and publishes the end time. The retail final 500 ms brightness ramp still needs verification (9df065ccc).

### Implementation presentation-actor-splash

[Place a wake at the water surface](#scope-presentation-actor-splash)

- **JK2SP, JK3SP** · partial · `presentation.actor-splash.sp.owner1` · `src/game/Player.cpp:idPlayer::UpdateLiquid`. Crossing into or out of liquid requests fx_splash at the surface. Continuous wading ripples and the cue definition still need comparison.
- **JK2MP, JK3MP** · partial · `presentation.actor-splash.mp.owner2` · `src/game/Player.cpp:idPlayer::UpdateLiquid`. Think compares water-level transitions server-side and requests broadcast fx_splash near body mid-height on entry or exit (22159d559). Availability depends on liquid declarations. Continuous surface wake placement differs.

### Implementation presentation-animated-prop

[Initialize and update animated map props](#scope-presentation-animated-prop)

- **JK3MP** · missing. ReadAcademyScenery admits frame-count metadata but Misc.cpp rejects frame selection unless CampaignTitle is GAME_JK3. Multiplayer cannot advance these props through that path.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.animated-prop.sp.owner1` · `src/game/jkx/sp/script/PropertyEvents.inl:idEntity::Event_SetBrushFrame`. Converted staticFrameModel props expose shader_frames to jkxSetBrushFrame. Event_SetBrushFrame applies start, end and shader index but cannot infer Ghoul2 root animation from a rigid prop.
- **JK3SP** · partial · `presentation.animated-prop.sp.owner1` · `src/game/jkx/sp/script/PropertyEvents.inl:idEntity::Event_SetBrushFrame`. ReadAcademyScenery emits supported externally animated models with model_frames. The script event selects the MD3 frame and schedules 50 ms advances, without covering arbitrary Ghoul2 props.

### Implementation presentation-animation-cues

[Resolve frame-triggered animation cues](#scope-presentation-animation-cues)

- **JK2SP, JK3SP** · partial · `presentation.animation-cues.sp.owner1` · `src/game/anim/Anim_Blend.cpp:idAnimator::ServiceAnims`. UpdateAnimation runs frame commands between two simulation times. Which imported animation events survive per rig needs review.
- **JK3MP** · partial · `presentation.animation-cues.mp.owner2` · `src/game/anim/Anim_Blend.cpp:idAnimator::ServiceAnims`. UpdateAnimation runs frame commands between two simulation times. Which imported animation events survive per rig needs review.

Additional variants reviewed against `2909bd671`

- **JK2MP** · partial · `presentation.animation-cues.mp.owner1` · `src/game/anim/Anim_Blend.cpp:idAnimator::ServiceAnims`. idAnimatedEntity::UpdateAnimation calls ServiceAnims across previous and current frame times for visible or triggered models. Rig-specific footstep frame coverage remains unverified.

### Implementation presentation-arena-list

[Filter selectable arenas by game type](#scope-presentation-arena-list)

- **JK2MP, JK3MP** · partial · `presentation.arena-list.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::RetainedVoteChoices`. The vote draft filters available map declarations with mapDatabase.Supports. Local arena preview eligibility remains separate.

### Implementation presentation-attack-camera

[Adjust camera distance and orbit for leg moves](#scope-presentation-attack-camera)

- **JK3SP** · missing. CalculateRenderView uses fixed chase distance and angle controls. Academy leg-clip orbit and pullback are absent from this path.

Additional variants reviewed against `2909bd671`

- **JK2SP** · missing. The local third-person branch of CalculateRenderView ignores back-attack animation progress when selecting range. The existing death camera pullback has a separate trigger.

### Implementation presentation-auto-switch

[Configure pickup auto-switch preference](#scope-presentation-auto-switch)

- **JK2MP** · partial · `presentation.auto-switch.mp.native`. The retained settings/game.rui action set.ui_autoSwitch reaches DispatchApplicationActions, validating and writing mode 0, 1 or 2 (fce16a706). This configures native choices, without proving that MP arena grants apply them or that Raven labels agree.
- **JK3MP** · partial · `presentation.auto-switch.mp.native`. The retained settings/game.rui action set.ui_autoSwitch reaches DispatchApplicationActions, validating and writing mode 0, 1 or 2 (fce16a706). This configures native choices, without proving that MP arena grants apply them or that Raven labels agree.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · partial · `presentation.auto-switch.sp.owner1` · `src/game/Player.cpp:idPlayer::AutoSwitchOnPickup`. idInventory::Give consults AutoSwitchOnPickup before replacing the ideal weapon. SP treats any positive ui_autoSwitch as enabled rather than preserving the three retail policies. The preference control itself lives in UserInterfaceRetained.cpp.

### Implementation presentation-beam-render

[Submit an entity beam from its endpoints](#scope-presentation-beam-render)

- **JK2SP, JK3SP** · partial · `presentation.beam-render.sp.owner1` · `src/game/jkx/weapon/DeployedCharge.cpp:jkxDeployedCharge::Present`. TraceLaserTrap updates beamEnd. Present emits an active deployment beam with endpoint shader parameters and removes stale handles. This is a concrete entity beam producer, not general acceptance of all map beam classes.
- **JK2MP, JK3MP** · partial · `presentation.beam-render.mp.owner2` · `src/game/jkx/weapon/DeployedCharge.cpp:jkxDeployedCharge::Present`. TraceLaserTrap updates beamEnd. Present emits an active deployment beam with endpoint shader parameters and removes stale handles. This is a concrete entity beam producer, not general acceptance of all map beam classes.

### Implementation presentation-blood-effects

[Gate gibs on the blood setting](#scope-presentation-blood-effects)

- **JK2MP** · missing. ReadFromSnapshot calls ClientGib for overkill. ClientGib checks a per-entity gib key and freeze mode. That is not the blood preference gate and player_outcast_mp supplies no such selection.

### Implementation presentation-bolt-surface-removal

[Retire an attached model surface](#scope-presentation-bolt-surface-removal)

- **JK3SP** · inactive. In Academy d71d53e8 and OpenJK, G_SetBoltSurfaceRemoval appears only in its declaration and definition. It alone assigns thinkF_removeBoltSurface and its deadline. The dispatcher has no producer. JKX permanent walker damage masks and limb suppression are separate decisions.
- **JK2SP** · inactive. Outcast 85f5846 code/game/g_missile.cpp:1299 and OpenJK codeJK2/game/g_missile.cpp:1338 comment out the sole G_SetBoltSurfaceRemoval invocation. Only that helper creates BoltRemoval and assigns thinkF_removeBoltSurface. THINKCASE cannot schedule it. JKX severed-limb masks have no such temporary generated-bolt lifetime.

### Implementation presentation-bot-list

[Resolve selectable bots by name or number](#scope-presentation-bot-list)

- **JK2MP, JK3MP** · missing. Session_menu.cpp publishes count and createBotSkill for hosting. PublishRetainedPlayers enumerates connected clients and rvBotManager picks names at spawn. Neither menu offers retail roster selection by name or number.

### Implementation presentation-breath-puff

[Emit visible breath under actor conditions](#scope-presentation-breath-puff)

- **JK3SP** · partial · `presentation.breath-puff.sp.owner1` · `src/game/Player.cpp:idPlayer::SetLiquidBubbles`. UpdateLiquid enters and leaves head-deep water and requests a looping effect on a head joint with a body fallback. This covers submerged bubbles if the liquid declaration supplies them, not timed cold breath or the retail head-front tag.

### Implementation presentation-camera-shake

[Broadcast local camera shake](#scope-presentation-camera-shake)

- **JK2MP, JK3MP** · missing. StartCameraShake is local to the charging weapon or a campaign script. ClientProcessReliableMessage handles damage and sounds without a matching radius-based camera shake request. Sound shake is a separate path.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · partial · `presentation.camera-shake.sp.owner1` · `src/game/PlayerView.cpp:idPlayerView::CalculateShake`. CalculateShake scales randomized view angles from audible shake amplitude at the player. ApplyCameraShake also serves scripted events. Retail explosion distance attenuation and durations are not independently reproduced.

### Implementation presentation-campaign-active-powers

[Draw campaign power activity](#scope-presentation-campaign-active-powers)

- **JK3SP** · missing. DrawHUDJK3 draws Force reserves and a transient power selector. The sustained campaign active-power icon list is absent.

### Implementation presentation-campaign-ammo-warning

[Trigger campaign ammunition warnings](#scope-presentation-campaign-ammo-warning)

Both campaigns now use the local player’s selection and imported low threshold in [CheckAmmoSP](../../src/game/Player.cpp "idPlayer::CheckAmmoSP"). The equipped weapon and cg_drawAmmoWarning gate [DrawAmmoWarning](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::DrawAmmoWarning") independently. Both arena clients skip campaign checks. The [A0 feedback review](jkx-weapon-source-inventory.md#a0-ammunition-feedback) covers the separate Classic icon rule and the native sound export. Both Vulkan movement-media passes generated a 20,780-byte noammo.wav and a title-qualified shader in the staged runtime. Release compilation includes the threshold and display assertions. Listening, HUD placement and mid-switch behavior remain unverified.

Earlier source findings

- **JK2SP** · missing. DrawHUDJK2 changes number color when empty. The standalone campaign warning text and cg_drawAmmoWarning gate are absent.
- **JK3SP** · missing. Classic meters show current ammunition but do not evaluate the SP lowAmmoWarning text gate or its warning setting.

### Implementation presentation-campaign-binocular-toggle

[Arbitrate campaign binocular toggling](#scope-presentation-campaign-binocular-toggle)

- **JK2SP, JK3SP** · implemented · `presentation.campaign-binocular-toggle.sp.owner1` · `src/game/gamesys/SysCmds.cpp:Cmd_AdjustOptics_f`. Registered use_electrobinoculars rejects cinematic, active camera and vehicle states, clears competing optics and initializes FOV on toggle.

### Implementation presentation-campaign-item-pose

[Orient world pickups in campaign play](#scope-presentation-campaign-item-pose)

- **JK2SP, JK3SP** · partial · `presentation.campaign-item-pose.sp.owner1` · `src/game/Item.cpp:idItem::GetPhysicsToVisualTransform`. Item presentation offsets and rotates spinning models by native time. Check per-definition spin flags and authored weapon orientation.

### Implementation presentation-campaign-model-media

[Register campaign character render media](#scope-presentation-campaign-model-media)

- **JK2SP** · partial · `presentation.campaign-model-media.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2KylePresentation`. player_kyle inherits kyle_presentation plus player_humanoid. The exporter binds animation channels and a hand tag, and player initialization consumes the model and head data. Runtime registration of arbitrary client skins is distinct.
- **JK3SP** · partial · `presentation.campaign-model-media.sp.owner2` · `src/game/jkx/jk3sp/Character.cpp:characterSelection_t::Apply`. Campaign Jaden initialization writes model, selected skin and voice definitions. It does not cover every independently loaded NPC render record.

### Implementation presentation-campaign-result

[Select mission failure and intermission screens](#scope-presentation-campaign-result)

- **JK2SP, JK3SP** · partial · `presentation.campaign-result.sp.owner1` · `src/game/jkx/sp/script/Objectives.inl:idPlayer::SetObjective`. Translated mission failure resolves a localized reason and calls FailObjective. It marks failure, publishes objective UI state and sets a session command. The retail intermission scoreboard priority is not reproduced by that branch.

### Implementation presentation-campaign-rocket-lock

[Scan and display campaign rocket locks](#scope-presentation-campaign-rocket-lock)

- **JK2SP, JK3SP** · partial · `presentation.campaign-rocket-lock.sp.owner1` · `src/game/jkx/weapon/WeaponRocket.cpp:jkxWeaponRocket::UpdateLock`. Non-network Think traces the candidate, preserves brief target loss and accumulates dwell. The MP indicator does not establish an SP acquisition display.

### Implementation presentation-center-print

[Time centered messages](#scope-presentation-center-print)

- **JK2SP, JK3SP** · missing. Q3Icarus FormatPrint emits sys.println to the console and DrawSubtitles takes sound cues. Neither schedules a non-dialogue cp message at quarter-screen with a hold and fade.
- **JK2MP, JK3MP** · partial · `presentation.center-print.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::ReceiveCenterPrint`. ClientProcessReliableMessage decodes localized center-print parameters and posts a GUI notice. Check Classic fading and duration.

### Implementation presentation-character-choice

[Build character and skin choices](#scope-presentation-character-choice)

- **JK2MP, JK3MP** · partial · `presentation.character-choice.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::RetainedModelChoiceCached`. The retained appearance tab rebuilds allowable model rows for team and slot. The JKX roster, skin tint and voice bindings need separate review.
- **JK3SP** · missing. Campaign character settings resolve through console commands and cvars. The Academy character creation list and color controls are deferred.

Additional variants reviewed against `2909bd671`

- **JK2SP** · missing. The SP front end uses the Q4 menu and Kyle definitions. Academy character cvars are title-specific. Neither path builds the shared OpenJK JK2_MODE species and skin chooser.

### Implementation presentation-chat-stack

[Maintain team and system chat lines](#scope-presentation-chat-stack)

- **JK2MP, JK3MP** · partial · `presentation.chat-stack.mp.owner1` · `src/game/jkx/mp/hud/ClassicHud.cpp:jkxClassicMatchHud::DrawMatch`. DrawHUD displays four live chat rows from oq4_chat fields. Team versus system filtering and line wrapping need comparison.

### Implementation presentation-client-command-dispatch

[Resolve local console commands](#scope-presentation-client-command-dispatch)

- **JK2SP, JK3SP** · partial · `presentation.client-command-dispatch.sp.owner1` · `src/game/gamesys/SysCmds.cpp:idGameLocal::InitConsoleCommands`. Game initialization installs gameplay commands in the native console. Raven registration and server fallback order need a command audit.
- **JK2MP, JK3MP** · partial · `presentation.client-command-dispatch.mp.owner2` · `src/game/gamesys/SysCmds.cpp:idGameLocal::InitConsoleCommands`. Game initialization installs gameplay commands in the native console. Raven registration and server fallback order need a command audit.

### Implementation presentation-client-config

[Apply client configuration updates](#scope-presentation-client-config)

- **JK2SP, JK3SP** · partial · `presentation.client-config.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::SetUserInfo`. The offline Session.cpp frame sends CVAR_USERINFO changes to SetUserInfo, which replaces the dictionary and calls UserInfoChanged for an existing player. This does not cover the retail cs media, light-style and world FX range.
- **JK2MP, JK3MP** · partial · `presentation.client-config.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::SetServerInfo`. Client server-info changes update native match settings with restart-sensitive rules. Per-configstring presentation invalidation remains untraced.

### Implementation presentation-client-notetrack

[Dispatch client track markers](#scope-presentation-client-notetrack)

- **JK2MP, JK3MP** · missing. idWorldspawn::Spawn returns for MP JK titles before campaign script execution. The converter emits ROFF waits to owner.jkxRoffStatus for campaign tasks, with no MP track marker delivery via ClientProcessReliableMessage.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · missing. WriteIcarusBody schedules jkxStartRoff and polls task status. idMover::Event_StartRoff and UpdateRoff retain movement and a completion token without delivering embedded client note callbacks.

### Implementation presentation-client-ragdoll

[Position client ragdolls from physics feedback](#scope-presentation-client-ragdoll)

- **JK3MP** · partial · `presentation.client-ragdoll.mp.owner1` · `src/game/Actor.cpp:idActor::StartRagdoll`. Player snapshot death can start an articulated figure using the current pose. Callback-specific positioning and trace policy remain open.

Additional variants reviewed against `2909bd671`

- **JK3SP** · partial · `presentation.client-ragdoll.sp.owner1` · `src/game/Actor.cpp:idActor::StartRagdoll`. AI death enters StartRagdoll when a figure is loaded. It disables the standing clip and starts from the animated pose, using exact reference pose support where available. Raven corpse placement filters remain distinct (4497931fc).

### Implementation presentation-client-reset

[Initialize and reset client presentation](#scope-presentation-client-reset)

- **JK2SP, JK3SP** · partial · `presentation.client-reset.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::InitFromNewMap`. Map startup resets map-local client state and begins precaching. Verify separate animation and HUD lifetime on campaign transitions.
- **JK2MP, JK3MP** · partial · `presentation.client-reset.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::LocalMapRestart`. MapRestart repopulates client map entities and resets instance state. Per-model cache cleanup on reconnect remains unverified.

### Implementation presentation-client-world

[Apply client worldspawn defaults](#scope-presentation-client-world)

- **JK3MP** · missing. SP_worldspawn in Academy cgame reads fogstart and radarrange. Q3Map emits separate fog volumes and idWorldspawn::Spawn returns early on a JK multiplayer map without passing those client overrides.

### Implementation presentation-cloak-fuel

[Draw cloak energy](#scope-presentation-cloak-fuel)

- **JK3MP** · missing. DrawHUDJK3 and DrawMatch have no conditional cloak reserve bar. Cloak state and availability must be established separately.

### Implementation presentation-cloud-layer

[Submit world cloud layers](#scope-presentation-cloud-layer)

- **JK2SP, JK3SP** · missing. Raven fx_cloudlayer creates ET_CLOUD with radius and edge curvature. PrepareCampaignRunners and ReadAcademyScenery omit this entity class. Sky material conversion does not preserve that actor's origin or layer parameters.

### Implementation presentation-concussion-beam

[Render the alternate concussion shot](#scope-presentation-concussion-beam)

- **JK3SP** · partial · `presentation.concussion-beam.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::HitScan`. jkxWeaponConcussion::ProcessTrigger reaches concussion_alt_hitscan. It inherits the disruptor tracer with segmented penetration in blaster.def, so the endpoint can be drawn but the shot lacks a dedicated concussion visual.
- **JK3MP** · missing. jkxWeaponConcussion::ProcessTrigger returns unless JK3SP. The player_academy_mp weapon list does not supply an equivalent alternate concussion presentation request.

### Implementation presentation-connection-progress

[Report connection and transfer progress](#scope-presentation-connection-progress)

- **JK3SP** · partial. `presentation.connection-progress.sp.boundary`. ExecuteMapChange selects a loading GUI and PacifierUpdate publishes smoothed monotonic map_loading progress from bytes and asset counts. The active UI_DrawConnect background branch sits outside #if 0. Q4 uses map-specific GUI imagery instead of Raven connection strings or JK2 screenshot fallback.
- **JK2MP** · partial · `presentation.connection-progress.mp.native`. AsyncClient.cpp forwards transfer progress to idSessionLocal::DownloadProgressBox in Session_menu.cpp (c5cc2b3fe). That engine path is a concrete adapter for downloads, separate from retail map screenshots, connect pages and their cancellation keys.
- **JK3MP** · partial · `presentation.connection-progress.mp.native`. AsyncClient.cpp forwards transfer progress to idSessionLocal::DownloadProgressBox in Session_menu.cpp (c5cc2b3fe). That engine path is a concrete adapter for downloads, separate from retail map screenshots, connect pages and their cancellation keys.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.connection-progress.sp.boundary`. ExecuteMapChange selects a loading GUI and PacifierUpdate publishes smoothed monotonic map_loading progress from bytes and asset counts. The active UI_DrawConnect background branch sits outside #if 0. Q4 uses map-specific GUI imagery instead of Raven connection strings or JK2 screenshot fallback.

### Implementation presentation-continuous-effects

[Refresh continuous entity effects](#scope-presentation-continuous-effects)

- **JK2SP, JK3SP** · partial · `presentation.continuous-effects.sp.owner1` · `src/game/client/ClientEffect.cpp:rvClientEffect::Think`. The native update follows an attached effect, suppresses hidden masters, starts pending effects and refreshes the render definition. Looping emitter position is also updated by idEntity::UpdateSound. Retail packed lights remain a distinct path.
- **JK2MP, JK3MP** · partial · `presentation.continuous-effects.mp.owner2` · `src/game/client/ClientEffect.cpp:rvClientEffect::Think`. The native update follows an attached effect, suppresses hidden masters, starts pending effects and refreshes the render definition. Looping emitter position is also updated by idEntity::UpdateSound. Retail packed lights remain a distinct path.

### Implementation presentation-corpse-pose

[Preserve a multiplayer corpse pose](#scope-presentation-corpse-pose)

- **JK2MP, JK3MP** · partial · `presentation.corpse-pose.mp.owner1` · `src/game/Player.cpp:idPlayer::UpdateDeathSkin`. ReadFromSnapshot transitions the dying player to native corpse handling and suppresses stale deaths. Sink and removal use that player's death skin. A separate pose copy surviving the player's respawn is not established.

### Implementation presentation-crosshair-choice

[Select the crosshair graphic](#scope-presentation-crosshair-choice)

- **JK2MP, JK3MP** · partial · `presentation.crosshair-choice.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::HandleRetainedMenuCommand`. PublishRetainedSettings lists crosshair materials. The crosshair command validates the index, uses zero for weapon defaults and updates g_crosshairCustomFile for the selected art. Classic rendering may substitute title art.
- **JK3SP** · partial · `presentation.crosshair-choice.sp.native`. HandleRetainedGameRequest selects a material from the stock dictionary. MainMenuPublishCrosshair updates crossImage and g_crosshairCustomFile (5db388656). This handles menu selection and preview, without proof of a matching Classic reticle or Raven indices.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.crosshair-choice.sp.native`. HandleRetainedGameRequest selects a material from the stock dictionary. MainMenuPublishCrosshair updates crossImage and g_crosshairCustomFile (5db388656). This handles menu selection and preview, without proof of a matching Classic reticle or Raven indices.

### Implementation presentation-demo-list

[Enumerate and select recorded demos](#scope-presentation-demo-list)

- **JK2MP** · partial · `presentation.demo-list.mp.native`. The Session_menu.cpp demo selection dispatches idSessionLocal::PlayDemoLibraryEntry in Session_demo.cpp (c5cc2b3fe). This is an engine playback owner, independent of Raven demo directory filtering and automatic loop selection.
- **JK3MP** · partial · `presentation.demo-list.mp.native`. The Session_menu.cpp demo selection dispatches idSessionLocal::PlayDemoLibraryEntry in Session_demo.cpp (c5cc2b3fe). This is an engine playback owner, independent of Raven demo directory filtering and automatic loop selection.

### Implementation presentation-direct-chat

[Address chat to attacker or target](#scope-presentation-direct-chat)

- **JK2MP, JK3MP** · missing. ServerProcessReliableMessage routes CHAT and TCHAT through ProcessChatMessage with all, spectator and team audiences. No attacker or crosshair recipient is transmitted by these commands.

### Implementation presentation-disintegration

[Stage model disintegration](#scope-presentation-disintegration)

- **JK3MP** · missing. PrepareHitscan marks full charge hide_killed and HitScan immediately hides a slain entity. The snapshot death skin handles generic corpse removal without a directional disintegration progression.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK2MP, JK3SP** · missing. PrepareHitscan sets hide_killed for full charge. HitScan marks the victim disintegrated and hides it immediately on death instead of staging timed disruption render passes.

### Implementation presentation-display-input

[Route match display input](#scope-presentation-display-input)

- **JK2MP, JK3MP** · partial · `presentation.display-input.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::StartMenu`. idGameLocal::StartMenu hands match UI ownership to the MP menu. Key and pointer handling still depend on the active GUI.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.display-input.sp.native`. Session_menu.cpp MenuEvent routes input to active menus including guiActive->HandleEvent. This is native event delivery, without the retail display-capture and owner-draw mapping.
- **JK3SP** · partial · `presentation.display-input.sp.native`. Session_menu.cpp MenuEvent routes input to active menus including guiActive->HandleEvent. This is native event delivery, without the retail display-capture and owner-draw mapping.

### Implementation presentation-disruptor-beam

[Draw the primary disruptor beam](#scope-presentation-disruptor-beam)

- **JK2SP** · partial · `presentation.disruptor-beam.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::HitScan`. rvWeapon::Hitscan resolves the tracer between muzzle and collision point. Converter output selects the disruptor beam. Verify each local and remote shot path.
- **JK2MP, JK3MP** · partial · `presentation.disruptor-beam.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::HitScan`. The weapon_disruptor definition resolves disruptor_hitscan with tracerchance 1. HitScan passes muzzle and collision endpoints to fx_tracer, also used in client replay. Verify exact beam lifetime and layers separately.
- **JK3SP** · partial · `presentation.disruptor-beam.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::HitScan`. The weapon_disruptor definition resolves disruptor_hitscan with tracerchance 1. HitScan passes muzzle and collision endpoints to fx_tracer, also used in client replay. Verify exact beam lifetime and layers separately.

### Implementation presentation-duel-opponent

[Show the current duel opponent](#scope-presentation-duel-opponent)

- **JK2MP** · partial · `presentation.duel-opponent.mp.owner1` · `src/game/jkx/mp/hud/ClassicHud.cpp:jkxClassicMatchHud::DrawMatch`. DrawHUD supplies the two ranked names and scores. No separately framed opponent vitality comparison yet.
- **JK3MP** · partial · `presentation.duel-opponent.mp.owner1` · `src/game/jkx/mp/hud/ClassicHud.cpp:jkxClassicMatchHud::DrawMatch`. The live Academy duel view selects the other ranked row outside Power Duel. Opponent health presentation is unconfirmed.

### Implementation presentation-effect-bezier

[Update a curved effect segment](#scope-presentation-effect-bezier)

- **JK3SP** · missing. FX_Disruptor.cpp registers a four-second smoke trail using two control points in both campaigns. ExportJK2PlayerDisruptor emits straight lines. rvElectricityParticle::RenderLineSegment subdivides jittered forks without those curve inputs, so the authored trail is lost.
- **JK2SP** · missing. FX_Disruptor.cpp registers a four-second smoke trail using two control points in both campaigns. ExportJK2PlayerDisruptor emits straight lines. rvElectricityParticle::RenderLineSegment subdivides jittered forks without those curve inputs, so the authored trail is lost.

Additional variants reviewed against `2909bd671`

- **JK2MP, JK3MP** · missing. The shared disruptor attack binds a straight end-origin tracer and a shrinking impact sprite in ExportJK2PlayerDisruptor. Alternate misses do not create the retail four-point smoke curve.

### Implementation presentation-effect-collision

[Resolve particle impacts and rebound](#scope-presentation-effect-collision)

- **JK2SP** · partial · `presentation.effect-collision.sp.native`. Thermal detonation binds q4base pak001.pk4 medium.fx (d0ca926db). The chunks segment requests 0.4 bounce. BSE_SegmentRuntime invokes rvParticle::RunPhysics with bse_physics and the particle physics flag. This is native collision support, without general retail impact mapping.
- **JK3SP** · partial · `presentation.effect-collision.sp.native`. Thermal detonation binds q4base pak001.pk4 medium.fx (d0ca926db). The chunks segment requests 0.4 bounce. BSE_SegmentRuntime invokes rvParticle::RunPhysics with bse_physics and the particle physics flag. This is native collision support, without general retail impact mapping.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. CG_DoGlassQuad requires pane break geometry and shard timing. ReadMultiplayerArena bypasses campaign runners and the additional Academy scenery allowlist omits func_glass. Thermal BSE bounce is unrelated to glass shard stick and delay.
- **JK2MP** · missing. CG_DoGlassQuad requires pane break geometry and shard timing. ReadMultiplayerArena bypasses campaign runners and the additional Academy scenery allowlist omits func_glass. Thermal BSE bounce is unrelated to glass shard stick and delay.

### Implementation presentation-effect-curves

[Evaluate particle color and size envelopes](#scope-presentation-effect-curves)

- **JK2SP** · partial · `presentation.effect-curves.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PostHallExplosions`. Native conversion writes time-varying sprite size and fade for Kejim hall blasts. General RGB interpolation and waveform flags remain open.
- **JK3SP** · partial · `presentation.effect-curves.sp.owner2` · `src/tools/q3converter/Q3Academy.cpp:Particle`. Q3Academy Environment routes fire, mist, splash and attached effects through Particle. It emits start and end size and fade, wave tables and conditional tint envelopes (6c8e892d9). Arbitrary retail curve flags are not retained.

Additional variants reviewed against `2909bd671`

- **JK2MP, JK3MP** · partial · `presentation.effect-curves.mp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PlayerDisruptor`. The disruptor impact declaration shrinks a 12-unit sprite to 3 while fading to zero over 0.3 seconds. WeaponFire impact dispatch retains the converted effect. The retail miss waveform and arbitrary RGB curves remain separate.

### Implementation presentation-effect-cylinder

[Draw a cylinder with varying end widths](#scope-presentation-effect-cylinder)

- **JK3SP** · missing. All four cg_weapons paths play thermal/shockwave, whose shipped EFX contains Cylinder. PublishThermalDefinition (d0ca926db) selects Q4 explosions/surface/medium instead. Its flat oriented ring_mark has one size envelope and no independently varying end radius or cylinder trace.
- **JK2SP** · missing. All four cg_weapons paths play thermal/shockwave, whose shipped EFX contains Cylinder. PublishThermalDefinition (d0ca926db) selects Q4 explosions/surface/medium instead. Its flat oriented ring_mark has one size envelope and no independently varying end radius or cylinder trace.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. All four cg_weapons paths play thermal/shockwave, whose shipped EFX contains Cylinder. PublishThermalDefinition (d0ca926db) selects Q4 explosions/surface/medium instead. Its flat oriented ring_mark has one size envelope and no independently varying end radius or cylinder trace.
- **JK2MP** · missing. All four cg_weapons paths play thermal/shockwave, whose shipped EFX contains Cylinder. PublishThermalDefinition (d0ca926db) selects Q4 explosions/surface/medium instead. Its flat oriented ring_mark has one size envelope and no independently varying end radius or cylinder trace.

### Implementation presentation-effect-death

[Emit child effects on expiration](#scope-presentation-effect-death)

- **JK3SP** · missing. Retail AI_ImperialProbe plays probehead or chunks/probehead with a deathFx child. JKX emits fx_probe_death directly on Outcast SP death and rejects other probe spawns. No converted timeout segment invokes the child through rvParticle::CheckTimeoutEffect.
- **JK2SP** · missing. Retail AI_ImperialProbe plays probehead or chunks/probehead with a deathFx child. JKX emits fx_probe_death directly on Outcast SP death and rejects other probe spawns. No converted timeout segment invokes the child through rvParticle::CheckTimeoutEffect.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. Retail AI_ImperialProbe plays probehead or chunks/probehead with a deathFx child. JKX emits fx_probe_death directly on Outcast SP death and rejects other probe spawns. No converted timeout segment invokes the child through rvParticle::CheckTimeoutEffect.
- **JK2MP** · missing. Raven 85f5846 registers SP_fx_runner for arbitrary fxFile. EV_PLAY_EFFECT_ID reaches the FX scheduler. assets0.pk3 supplies probehead.efx with a 4–6 s emitter, r5d2headland on impact and r5headsmall_chunks on death. FX_Add clears FX_KILL_ON_IMPACT at expiry before FX_FreeMember calls CParticle::Die. JK2MP arena conversion omits this runner and timeout child, leaving BSE CheckTimeoutEffect unbound. This establishes map-author capability only, with no shipped MP placement identified.

### Implementation presentation-effect-delay

[Schedule delayed effect instances](#scope-presentation-effect-delay)

- **JK2SP** · partial · `presentation.effect-delay.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PostHallExplosions`. Hall explosion export assigns spawner start ranges and counts to blast and smoke segments. No general Raven scheduler comparison.
- **JK3SP** · partial · `presentation.effect-delay.sp.owner2` · `src/tools/q3converter/Q3Academy.cpp:Particle`. Environment passes authored delays to spawner start for pulses. Attached effects use emitter intervals instead. Portal queues, delayed bolts and their cancellation are not covered by this subset.

Additional variants reviewed against `2909bd671`

- **JK2MP** · partial · `presentation.effect-delay.mp.native`. Both multiplayer players bind weapon_thermal. PublishThermalDefinition supplies medium.fx (d0ca926db), whose smoke segment starts at 0.6 s. rvSegment::InitTime and Check gate that spawn by segment time. Native scheduling exists, without proof of retail portal scheduling.
- **JK3MP** · partial · `presentation.effect-delay.mp.native`. Both multiplayer players bind weapon_thermal. PublishThermalDefinition supplies medium.fx (d0ca926db), whose smoke segment starts at 0.6 s. rvSegment::InitTime and Check gate that spawn by segment time. Native scheduling exists, without proof of retail portal scheduling.

### Implementation presentation-effect-electricity

[Vary electrical effect segments](#scope-presentation-effect-electricity)

- **JK2SP, JK3SP** · partial · `presentation.effect-electricity.sp.owner1` · `src/game/jkx/weapon/ForcePresentation.h:PresentForceArc`. PresentPlayerArc and Jedi casting supply endpoints to force_arc.fx, whose BSE electricity declaration sets four forks, jitter and width. Native RenderBranch supplies variation. Full general primitive flags remain unverified.

Additional variants reviewed against `2909bd671`

- **JK2MP, JK3MP** · partial · `presentation.effect-electricity.mp.owner1` · `src/game/jkx/weapon/ForcePresentation.h:PresentForceArc`. jkxMultiplayerPlayer::Present uses the predicted lightning deadline and rank to call PresentPlayerArc. PresentForceArc submits traced endpoints to force_arc.fx with four forks and timed jitter. This does not cover every scheduled electricity primitive or victim bolt (1d370b52f).

### Implementation presentation-effect-emission

[Emit particles along a moving trajectory](#scope-presentation-effect-emission)

- **JK3SP** · partial. `presentation.effect-emission.sp.boundary`. PublishThermalDefinition maps detonation to Q4 explosions/surface/medium. Its moving chunks request chunks_trail. UpdateGenericParticles calls EmitSmokeParticles to sample parent position and velocity and spawn trail children. Sampling uses time intervals with a step cap instead of Raven distance density and variance.
- **JK2SP** · partial. `presentation.effect-emission.sp.boundary`. PublishThermalDefinition maps detonation to Q4 explosions/surface/medium. Its moving chunks request chunks_trail. UpdateGenericParticles calls EmitSmokeParticles to sample parent position and velocity and spawn trail children. Sampling uses time intervals with a step cap instead of Raven distance density and variance.

Additional variants reviewed against `2909bd671`

- **JK3MP** · partial. `presentation.effect-emission.mp.boundary`. PublishThermalDefinition maps detonation to Q4 explosions/surface/medium. Its moving chunks request chunks_trail. UpdateGenericParticles calls EmitSmokeParticles to sample parent position and velocity and spawn trail children. Sampling uses time intervals with a step cap instead of Raven distance density and variance.
- **JK2MP** · partial. `presentation.effect-emission.mp.boundary`. PublishThermalDefinition maps detonation to Q4 explosions/surface/medium. Its moving chunks request chunks_trail. UpdateGenericParticles calls EmitSmokeParticles to sample parent position and velocity and spawn trail children. Sampling uses time intervals with a step cap instead of Raven distance density and variance.

### Implementation presentation-effect-flash

[Scale a flash by visibility](#scope-presentation-effect-flash)

- **JK3SP** · missing. Both shipped demp2/altDetonate definitions contain Flash. jkxBoltProjectile schedules pulse damage, but the converted particle set has no viewer-to-flash visibility scaling. Q4 medium.fx flash3 is a material sprite and cannot decide line-of-sight attenuation.
- **JK2SP** · missing. Both shipped demp2/altDetonate definitions contain Flash. jkxBoltProjectile schedules pulse damage, but the converted particle set has no viewer-to-flash visibility scaling. Q4 medium.fx flash3 is a material sprite and cannot decide line-of-sight attenuation.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. Both shipped demp2/altDetonate definitions contain Flash. jkxBoltProjectile schedules pulse damage, but the converted particle set has no viewer-to-flash visibility scaling. Q4 medium.fx flash3 is a material sprite and cannot decide line-of-sight attenuation.
- **JK2MP** · missing. Both shipped demp2/altDetonate definitions contain Flash. jkxBoltProjectile schedules pulse damage, but the converted particle set has no viewer-to-flash visibility scaling. Q4 medium.fx flash3 is a material sprite and cannot decide line-of-sight attenuation.

### Implementation presentation-effect-lifetime

[Allocate and retire transient effect slots](#scope-presentation-effect-lifetime)

- **JK2SP, JK3SP** · partial · `presentation.effect-lifetime.sp.owner1` · `src/game/client/ClientEffect.cpp:rvClientEffect::Think`. PlayEffect creates a native client effect and Think handles hidden bindings and render handle lifetime. Pool overflow and recycle order are unverified.
- **JK2MP, JK3MP** · partial · `presentation.effect-lifetime.mp.owner2` · `src/game/client/ClientEffect.cpp:rvClientEffect::Think`. PlayEffect creates a native client effect and Think handles hidden bindings and render handle lifetime. Pool overflow and recycle order are unverified.

### Implementation presentation-effect-light

[Animate transient effect lights](#scope-presentation-effect-light)

- **JK2SP** · partial · `presentation.effect-light.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PostHallTrail`. The converted Kejim trail requests a short BSE light with randomized initial radius and white tint. InitLight handles its lifetime, but this declaration does not animate an end color or radius.
- **JK3SP** · partial · `presentation.effect-light.sp.owner2` · `src/tools/q3converter/Q3VehicleEffects.inl:VehicleFlash`. The Academy vehicle effect importer emits a transient BSE light with authored lifetime and linear radius and tint changes (7f37e1eb9). Tint is fixed to white fading to black, limiting arbitrary RGB.

Additional variants reviewed against `2909bd671`

- **JK2MP, JK3MP** · partial · `presentation.effect-light.mp.owner1` · `src/game/Projectile.cpp:idProjectile::Think`. jkxBoltProjectile::Think calls idProjectile::Think. The native MP light tracks the presented origin and interpolates color for timed fades. The generic scheduler light radius curves and explosion timing remain unverified.

### Implementation presentation-effect-line

[Size and orient finite effect lines](#scope-presentation-effect-line)

- **JK2SP** · partial · `presentation.effect-line.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PlayerDisruptor`. Player disruptor conversion emits a timed beam line used by the HitScan tracer. Oriented lines and arbitrary width curves remain open.
- **JK2MP, JK3MP** · partial · `presentation.effect-line.mp.owner2` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PlayerDisruptor`. The shared disruptor_hitscan used by weapon_disruptor supplies a finite BSE line to HitScan with explicit size, tint and endpoint. This covers a weapon line, not all retail primitive culling and width envelopes.
- **JK3SP** · partial · `presentation.effect-line.sp.owner3` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PlayerDisruptor`. The shared disruptor_hitscan used by weapon_disruptor supplies a finite BSE line to HitScan with explicit size, tint and endpoint. This covers a weapon line, not all retail primitive culling and width envelopes.

### Implementation presentation-effect-loop

[Repeat and cancel scheduled effects](#scope-presentation-effect-loop)

- **JK3SP** · partial · `presentation.effect-loop.sp.owner1` · `src/game/Effect.cpp:rvEffect::Event_FuelPulse`. ReadAcademyEffect emits visual pulses. Event_Activate toggles the emitter and cancels pending EV_FuelPulse, while RetireFuelPulses prevents rescheduling. This is entity-owned rather than a global effect and bolt key registry.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. WeaponSaber::PresentBlade updates the current blade and trail but does not bind or cancel a repeating bladeEffect by hilt and bolt. Lightning pulse scheduling is separate.

### Implementation presentation-effect-oriented-particle

[Orient particles to authored normals](#scope-presentation-effect-oriented-particle)

- **JK2SP** · partial. `presentation.effect-oriented-particle.sp.boundary`. Raven bryar/wall_impact2 uses OrientedParticle. The native thermal detonation via PlayDetonateEffect instead provides a verified oriented consumer in medium.fx ring_mark. rvOrientedParticle::Render builds a non-billboard quad from evaluated rotation and size, without the Raven normal input or a matching Bryar wall binding.
- **JK3SP** · missing. Environment accepts OrientedParticle but forwards the same arguments as Particle. Particle emits sprite for either source, reserving line for Tail. The authored normal does not select rvOrientedParticle::Render.

Additional variants reviewed against `2909bd671`

- **JK3MP** · partial. `presentation.effect-oriented-particle.mp.boundary`. Raven bryar/wall_impact2 uses OrientedParticle. The native thermal detonation via PlayDetonateEffect instead provides a verified oriented consumer in medium.fx ring_mark. rvOrientedParticle::Render builds a non-billboard quad from evaluated rotation and size, without the Raven normal input or a matching Bryar wall binding.
- **JK2MP** · partial. `presentation.effect-oriented-particle.mp.boundary`. Raven bryar/wall_impact2 uses OrientedParticle. The native thermal detonation via PlayDetonateEffect instead provides a verified oriented consumer in medium.fx ring_mark. rvOrientedParticle::Render builds a non-billboard quad from evaluated rotation and size, without the Raven normal input or a matching Bryar wall binding.

### Implementation presentation-effect-polygon

[Rotate transient polygon effects](#scope-presentation-effect-polygon)

- **JK3SP** · missing. CG_DoGlassQuad submits UVs and independent glass vertices to FX_AddPoly. The converted crystal break path uses two sprite spawners and no authored vertex or angular motion inputs. The arena converter also omits breakable pane shard dispatch.
- **JK2SP** · missing. CG_DoGlassQuad submits UVs and independent glass vertices to FX_AddPoly. The converted crystal break path uses two sprite spawners and no authored vertex or angular motion inputs. The arena converter also omits breakable pane shard dispatch.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. CG_DoGlassQuad submits UVs and independent glass vertices to FX_AddPoly. The converted crystal break path uses two sprite spawners and no authored vertex or angular motion inputs. The arena converter also omits breakable pane shard dispatch.
- **JK2MP** · missing. CG_DoGlassQuad submits UVs and independent glass vertices to FX_AddPoly. The converted crystal break path uses two sprite spawners and no authored vertex or angular motion inputs. The arena converter also omits breakable pane shard dispatch.

### Implementation presentation-effect-tail

[Compute a moving tail endpoint](#scope-presentation-effect-tail)

- **JK2SP** · missing. The retail blaster/deflect and bryar/wall_impact2 effects use Tail. Q3Academy.cpp only enables Tail for the listed attached campaign effects such as boba/jetsp. The JK2 and network effects have no moving endpoint derived from last position, length and pause state.
- **JK3SP** · partial · `presentation.effect-tail.sp.owner1` · `src/tools/q3converter/Q3Academy.cpp:Particle`. Environment recognizes Tail for attached jets and flames and emits BSE lines with linear length envelopes (a9399f8d4). This translates lengths but does not restore retail last-position endpoint history.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. The retail blaster/deflect and bryar/wall_impact2 effects use Tail. Q3Academy.cpp only enables Tail for the listed attached campaign effects such as boba/jetsp. The JK2 and network effects have no moving endpoint derived from last position, length and pause state.
- **JK2MP** · missing. The retail blaster/deflect and bryar/wall_impact2 effects use Tail. Q3Academy.cpp only enables Tail for the listed attached campaign effects such as boba/jetsp. The JK2 and network effects have no moving endpoint derived from last position, length and pause state.

### Implementation presentation-effect-trail

[Submit a fading trail strip](#scope-presentation-effect-trail)

- **JK2SP, JK3SP** · partial · `presentation.effect-trail.sp.owner1` · `src/game/jkx/weapon/SaberPresentation.cpp:jkxSaberPresentation::PresentTrail`. Saber playback samples base and tip at 16 ms, cuts discontinuities and builds a tapered fading strip over 20 ms. This covers the blade use case only, not a generic trail for arbitrary effects.

Additional variants reviewed against `2909bd671`

- **JK2MP, JK3MP** · partial · `presentation.effect-trail.mp.owner1` · `src/game/jkx/weapon/SaberPresentation.cpp:jkxSaberPresentation::PresentTrail`. WeaponSaber::PresentBlade and flight presentation pass blade endpoints and attack activity to Present. PresentTrail builds fading strips across continuous samples. Other scheduled trail primitives remain unverified.

### Implementation presentation-entity-events

[Filter repeated entity events](#scope-presentation-entity-events)

- **JK2SP, JK3SP** · partial · `presentation.entity-events.sp.owner1` · `src/game/anim/Anim_Blend.cpp:idAnimator::ServiceAnims`. idAnimatedEntity::UpdateAnimation submits the previous-to-current time interval. Each active blend dispatches crossed frame commands. This replaces a subset of one-shot entity feedback without implementing general event-number deduplication.
- **JK2MP, JK3MP** · partial · `presentation.entity-events.mp.owner2` · `src/game/Game_network.cpp:idGameLocal::ClientProcessEntityNetworkEventQueue`. ClientPrediction and ClientReadSnapshot dequeue events and check entity lifetime before ClientReceiveEvent. Compare repeat suppression separately.

### Implementation presentation-entity-interpolation

[Interpolate entity poses](#scope-presentation-entity-interpolation)

- **JK2SP, JK3SP** · partial · `presentation.entity-interpolation.sp.owner1` · `src/game/Entity.cpp:idEntity::SamplePresentationPose`. SamplePresentationEntityPoses interpolates eligible native entity and animator state. Snapshot discontinuities and special movers still need comparison.
- **JK2MP, JK3MP** · partial · `presentation.entity-interpolation.mp.owner2` · `src/game/Entity.cpp:idEntity::SamplePresentationPose`. SamplePresentationEntityPoses interpolates eligible native entity and animator state. Snapshot discontinuities and special movers still need comparison.

### Implementation presentation-entity-light

[Cycle authored light fades](#scope-presentation-entity-light)

- **JK2SP, JK3SP** · missing. Q3Lights reads light entities. The SP entity importers do not create the separate misc_dlight pulser. Native idLight fade events lack the retail direction changes and independent waits without an authored controller.

### Implementation presentation-explosion-sprite

[Spawn timed explosion sprites](#scope-presentation-explosion-sprite)

- **JK2MP, JK3MP** · partial · `presentation.explosion-sprite.mp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PlayerRepeater`. The shared weapon_repeater alternate projectile binds fx_impact to repeater_concussion. The generated BSE spawner expands a shock sprite from 28 to 84 units and fades over 350 ms. Other explosion profiles differ.

### Implementation presentation-explosion-view

[Scale blast feedback by distance](#scope-presentation-explosion-view)

- **JK2SP** · partial · `presentation.explosion-view.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PostHallTrail`. The converted hall trail adds 50 ms of attenuated shake over 200 units. BSE SEG_SHAKE forwards origin attenuation to StartViewEffect. This concrete blast path does not cover every weapon explosion.
- **JK2MP, JK3MP** · missing. MP thermals invoke PlayDetonateEffect (6610c63fc). The bound medium.fx requests a 0.7 s shake attenuated over 200–600 units. rvSegment::Check forwards scale to idGameLocal::StartViewEffect, which gates SetShakeParms to SP even in Q4 9453fe45b. MP VRBlastPulse cannot shake the screen. An MP thermal has authored attenuation but the player view never receives the shake. VR controller feedback is separate. This supersedes the earlier missing-declaration blocker.
- **JK3SP** · partial · `presentation.explosion-view.sp.owner2` · `src/tools/q3converter/Q3VehicleEffects.inl:VehicleFlash`. The vehicle death effect converts CameraShake life, radius and bounce to attenuated BSE shake. SEG_SHAKE passes the resulting scale to StartViewEffect. The importer averages endpoint ranges and is vehicle-specific.

### Implementation presentation-fall-audio

[Select landing impact audio](#scope-presentation-fall-audio)

- **JK2MP, JK3MP** · partial · `presentation.fall-audio.mp.owner1` · `src/game/Player.cpp:idPlayer::CrashLand`. Player landing resolves hard and soft sound cues after fall evaluation. Death-event thresholds and remote playback remain unverified.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · partial · `presentation.fall-audio.sp.owner1` · `src/game/Player.cpp:idPlayer::CrashLand`. CrashLand derives severity from tracked drop and jump allowance, applies rolling and title-specific water reductions, then chooses soft or hard landing audio at 10 and 50. The separate medium custom voice event is unverified (b4e92551a).

### Implementation presentation-fighter-camera

[Position the fighter chase camera](#scope-presentation-fighter-camera)

- **JK3MP** · missing. Only ground vehicle profiles and Tauntauns enter jkxMount. There is no fighter driver slot or fighter orientation source for the specialized camera. Spawn additionally rejects MP.

Additional variants reviewed against `2909bd671`

- **JK3SP** · missing. Only ground vehicle profiles and Tauntauns enter jkxMount. There is no fighter driver slot or fighter orientation source for the specialized camera. Spawn additionally rejects MP.

### Implementation presentation-first-person-offset

[Offset the first-person eye](#scope-presentation-first-person-offset)

- **JK2SP, JK3SP** · partial · `presentation.first-person-offset.sp.owner1` · `src/game/Player.cpp:idPlayer::BobCycle`. Move updates view bob, stair displacement and timed landing response consumed by the eye camera. Damage kicks are a separate view path.
- **JK2MP, JK3MP** · partial · `presentation.first-person-offset.mp.owner2` · `src/game/Player.cpp:idPlayer::BobCycle`. Move updates view bob, stair displacement and timed landing response consumed by the eye camera. Damage kicks are a separate view path.

### Implementation presentation-footstep-material

[Choose footfall sounds by surface](#scope-presentation-footstep-material)

- **JK2MP, JK3MP** · partial · `presentation.footstep-material.mp.owner1` · `src/game/Actor.cpp:idActor::FootStep`. Event_Footstep falls through from idPlayer in MP. Native water and material shader selection works by actor keys, with roster bindings unverified.
- **JK3SP** · partial · `presentation.footstep-material.sp.owner2` · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::FootStep`. Event_Footstep selects Academy step or run audio by current clip and water height. Dry surfaces default to stone rather than full material coverage. See 4d59dcc09.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.footstep-material.sp.owner1` · `src/game/Actor.cpp:idActor::FootStep`. Outcast idPlayer::FootStep delegates to idActor::FootStep. Ground contact, water and material shader keys determine audio. The imported material coverage and metal bank still need verification.

### Implementation presentation-force-presets

[Filter Force presets and mastery](#scope-presentation-force-presets)

- **JK2MP** · missing. PublishRetainedSettings chooses models and crosshairs, and the vote presets select match rules. Neither enumerates JK2 Force builds by alignment and mastery.
- **JK3MP** · missing. ForceLoadout reads forcepowers and rank settings, but the JKX Classic inventory and match screens do not offer Raven preset browsing or mastery controls.

### Implementation presentation-force-rank-event

[Respond to a Force rank change](#scope-presentation-force-rank-event)

- **JK3MP** · missing. The Academy server rank cvar constrains gameplay. No Classic menu-opening or team response for CG_NewForceRank_f was found in the HUD dispatch.

Additional variants reviewed against `2909bd671`

- **JK2MP** · missing. The multiplayer HUD and loadout command paths do not set ui_rankChange and open the Force response menu from a newForceRank notification. A rank limit alone cannot trigger that event.

### Implementation presentation-general-model

[Bind general entity models](#scope-presentation-general-model)

- **JK2SP, JK3SP** · partial · `presentation.general-model.sp.owner1` · `src/game/Entity.cpp:idEntity::Present`. Think and prediction submit changed render models through the native render world. Secondary models and entity-specific flags remain distinct.
- **JK2MP, JK3MP** · partial · `presentation.general-model.mp.owner2` · `src/game/Entity.cpp:idEntity::Present`. Think and prediction submit changed render models through the native render world. Secondary models and entity-specific flags remain distinct.

### Implementation presentation-glass-shards

[Subdivide breakable glass into shards](#scope-presentation-glass-shards)

- **JK2SP** · missing. PrepareCampaignRunners recognizes supported single-brush func_glass. Q3Map emits breakable_glass and fx_break. Misc.cpp plays a single effect at the break center without subdividing the source pane into delayed shards.
- **JK2MP** · missing. The MP arena import bypasses PrepareCampaignRunners and its glass handling. Native item and spawn conversion does not construct an authored glass pane or shard event for the client.
- **JK3SP, JK3MP** · missing. ReadAcademyScenery dispatches func_breakable and movers but omits func_glass. Generic break effects have no pane corner geometry to drive retail shard subdivision.

### Implementation presentation-hack-progress

[Display hacking progress](#scope-presentation-hack-progress)

- **JK3MP** · missing. DrawHUDJK3 and DrawMatch contain no hacking interval or crosshair progress widget.

### Implementation presentation-haste-trail

[Emit a trail behind fast actors](#scope-presentation-haste-trail)

- **JK2MP** · inactive. 85f5846 CG_PlayerPowerups tests PW_HASTE, but Pickup_Powerup indexes only the four IT_POWERUP tags (light and dark Enlightenment, Boon, Ysalamiri). No server write grants Haste. w_force writes PW_SPEED and PW_SPEEDBURST instead. JKX ForceSpeed (7d6d8b9c1) is separate. OpenJK has no JK2MP tree and comments out the Academy trail.

Additional variants reviewed against `2909bd671`

- **JK3SP** · missing. idActor::Present draws shock and Force glows without retaining displaced body poses during Speed. Blade history belongs to saber rendering.
- **JK3MP** · missing. jkxMultiplayerPlayer::Present updates shock and lightning around idPlayer::Present. Neither path retains the two previous poses or clears them on a Speed change.

### Implementation presentation-health-color

[Choose a status color from effective health](#scope-presentation-health-color)

- **JK2MP, JK3MP** · missing. Classic MP meters draw channel-specific artwork. Neither title derives the displayed tint from a combined health and armor color function.

### Implementation presentation-hilt-choice

[Rebuild hilt and style choices](#scope-presentation-hilt-choice)

- **JK3SP** · missing. jkxCampaign records saber_menu on exit but Draw and HandleInput select missions, Force and weapons without hilt or fighting-style rows. Console equipment changes bypass this menu.
- **JK3MP** · missing. SaberLoadout reads hilt userinfo. DrawHUDJK3 shows a resolved style and supplies no hilt editor with dependent choices.

### Implementation presentation-holocron-icons

[Show carried holocron powers](#scope-presentation-holocron-icons)

- **JK3MP** · missing. Multiplayer game type dispatch has no Holocron rules or held-power ownership mask. Classic selection uses learned and active Force powers, so a held-holocron icon set cannot be derived.
- **JK2MP** · missing. Multiplayer game type dispatch has no Holocron rules or held-power ownership mask. Classic selection uses learned and active Force powers, so a held-holocron icon set cannot be derived.

### Implementation presentation-hud-menu-data

[Load HUD menu definitions](#scope-presentation-hud-menu-data)

- **JK2SP** · partial · `presentation.hud-menu-data.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportClassicHud`. Native export provides Outcast Classic artwork used by DrawHUDJK2. Dynamic HUD menu parsing and reload are separate.
- **JK2MP** · partial · `presentation.hud-menu-data.mp.owner2` · `src/tools/q3converter/Q3Convert.cpp:ExportClassicHud`. Native export provides Outcast Classic artwork used by DrawHUDJK2. Dynamic HUD menu parsing and reload are separate.
- **JK3SP** · partial · `presentation.hud-menu-data.sp.owner3` · `src/tools/q3converter/Q3Convert.cpp:ExportAcademyHud`. Native export selects Academy HUD assets for DrawHUDJK3. Loading the fixed Classic layout does not provide generic retail menu reloading.
- **JK3MP** · partial · `presentation.hud-menu-data.mp.owner4` · `src/tools/q3converter/Q3Convert.cpp:ExportAcademyHud`. Native export selects Academy HUD assets for DrawHUDJK3. Loading the fixed Classic layout does not provide generic retail menu reloading.

### Implementation presentation-hud-model

[Draw a model in a HUD rectangle](#scope-presentation-hud-model)

- **JK2SP, JK2MP, JK3MP** · missing. Classic HUD draw dispatch uses ClassicPic and text for meters, inventory and player status. It never frames an independent 3D icon scene. Retained appearance previews are separate.

### Implementation presentation-inventory-strip

[Lay out the campaign inventory strip](#scope-presentation-inventory-strip)

- **JK2SP** · missing. DrawHUDJK2 runs DrawClassicSelector for weapon and Force changes. The SP path never adds the inventory neighbors or selected item label.
- **JK3SP** · partial · `presentation.inventory-strip.sp.owner1` · `src/game/jkx/hud/ClassicHudJK3.cpp:DrawSelection`. DrawHUDJK3 prioritizes the latest selector deadline, filters owned campaign items and centers the current icon. All retail item tags need comparison.

### Implementation presentation-item-use-cue

[Present holdable activation](#scope-presentation-item-use-cue)

- **JK2SP, JK3SP** · partial · `presentation.item-use-cue.sp.owner1` · `src/game/gamesys/SysCmds.cpp:Cmd_UseBacta_f`. Successful use_bacta removes the consumed item and plays one of four health sounds on the item channel. Other item cues remain separate.
- **JK2MP, JK3MP** · partial · `presentation.item-use-cue.mp.owner2` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::UseMedPack`. ApplyImpulseCommand invokes medpac use and broadcasts snd_medpac on accepted healing. Other holdable cues remain separate.

### Implementation presentation-jetpack-fuel

[Draw remaining jetpack fuel](#scope-presentation-jetpack-fuel)

- **JK3MP** · missing. The Academy Classic meter pass draws health, armor, Force and ammunition without a player jetpack fuel bar.

### Implementation presentation-jetpack-model

[Attach and release jetpack models](#scope-presentation-jetpack-model)

- **JK3MP** · missing. The converter lists i_icon_jetpack.tga, but academyHoldables in jk3mp/hud/Inventory.inl omits a usable pack. SetupGameModelMP has no synchronized pack attachment, fuel or equipped state.

### Implementation presentation-kothos-beam

[Show linked Kothos energy transfer](#scope-presentation-kothos-beam)

- **JK3SP** · missing. Kothos HEAL faces the partner and starts the two-handed pose, then updates health. The branch omits the hand-to-partner beam request.

### Implementation presentation-lightning-arcs

[Connect lightning arc endpoints](#scope-presentation-lightning-arcs)

- **JK2SP** · inactive. Raven 85f5846 cg_weapons.cpp:1118 and OpenJK 260c59c2:1172 call CG_LightningBolt after storing the muzzle. Both implementations return for non-firing actors, then return unconditionally for firing actors because the DEMP2 condition is commented out. The trace and beam code is also commented out. This anchor never draws an arc.
- **JK3MP** · inactive. Raven d71d53e codemp/cgame/cg_players.c:6631 and OpenJK 260c59c2:6791 contain the sole CG_AddLightningBeam call inside CG_AddRandomLightning. Neither tree references that wrapper beyond its definition. Its 50 ms Bezier submission therefore has no active trigger. Force casting is a separate route.
- **JK2MP** · inactive. The full 85f5846 tree has one CG_AddLightningBeam call in CG_AddRandomLightning at CODE-mp/cgame/cg_players.c:4103. Its wrapper has no caller or callback registration. The VM map lists linked symbols only. The separate cg_weapons CG_LightningBolt stub does not call either function. OpenJK codemp is Academy MP and cannot establish an Outcast trigger.

### Implementation presentation-local-announcements

[Select local state-change sounds](#scope-presentation-local-announcements)

- **JK2MP, JK3MP** · partial · `presentation.local-announcements.mp.owner1` · `src/game/Player.cpp:idPlayer::ReadFromSnapshot`. Health transitions invoke ClientDamageEffects or snd_death and skip stale feedback after snapshot gaps (22159d559). Team and personal score cues require separate comparison.

### Implementation presentation-locked-weapon-voice

[Throttle weapon-lock refusal speech](#scope-presentation-locked-weapon-voice)

- **JK2SP, JK3SP** · missing. NextWeapon, PrevWeapon and SelectWeapon return immediately on lock_player_weapons. They neither request a refusal voice nor update its debounce time.

### Implementation presentation-map-audio

[Precache world and item sounds](#scope-presentation-map-audio)

- **JK2SP, JK3SP** · partial · `presentation.map-audio.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::CacheDictionaryMedia`. Definition precaching resolves sound keys via FindSound. Completeness of per-item audio and title-specific channels is unverified.
- **JK2MP, JK3MP** · partial · `presentation.map-audio.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::CacheDictionaryMedia`. Definition precaching resolves sound keys via FindSound. Completeness of per-item audio and title-specific channels is unverified.

### Implementation presentation-map-change

[Signal a pending network map change](#scope-presentation-map-change)

- **JK3MP** · missing. AsyncClient starts ExecuteMapChange after receiving server state. The map-loading GUI is selected after teardown, so the pending map notice inside the previous live frame cannot be displayed. A local restart takes a different path.

### Implementation presentation-map-graphics

[Prepare scene graphics for a level](#scope-presentation-map-graphics)

- **JK2SP, JK3SP** · partial · `presentation.map-graphics.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::CacheDictionaryMedia`. Map precaching resolves model and animation dependencies and remembers repeated requests. Per-level visual registration coverage is unverified.
- **JK2MP, JK3MP** · partial · `presentation.map-graphics.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::CacheDictionaryMedia`. Map precaching resolves model and animation dependencies and remembers repeated requests. Per-level visual registration coverage is unverified.

### Implementation presentation-match-clock

[Display elapsed campaign time](#scope-presentation-match-clock)

- **JK2SP, JK3SP** · missing. Both Classic campaign paths draw resource meters without an elapsed-level-time readout. The MP oq4_clock belongs to DrawMatch.

### Implementation presentation-match-setup

[Choose local match setup options](#scope-presentation-match-setup)

- **JK2MP, JK3MP** · partial · `presentation.match-setup.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::RetainedDraftFieldShown`. Vote and admin drafts select limit fields by game-type flags. Initial local match setup options still require comparison.

### Implementation presentation-matrix-trail

[Stage a timed combat camera orbit](#scope-presentation-matrix-trail)

- **JK2SP, JK3SP** · missing. CG_MatrixEffect manages timed chase angle, range and timescale overrides from a combat thinker. JKX slowMoFall affects jump state and Force time scale is independent. CalculateRenderView has no corresponding timed combat orbit or reset.

### Implementation presentation-menu-actions

[Dispatch menu scripts and keys](#scope-presentation-menu-actions)

- **JK2MP, JK3MP** · partial · `presentation.menu-actions.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::HandleRetainedMenuCommand`. Game GUI dispatch validates team and welcome slot requests, then routes actions. It covers a subset of Raven menu scripting.
- **JK3SP** · partial · `presentation.menu-actions.sp.owner2` · `src/game/jkx/jk3sp/script/Campaign.cpp:jkxCampaign::HandleInput`. Player input dispatches selection actions by mission page and accept or back. It does not interpret arbitrary item script chains.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-actions.sp.native`. MenuEvent routes the returned GUI command to DispatchCommand and HandleMainMenuCommands. This is an engine action adapter, without Raven Item_RunScript syntax or complete keyboard mapping.

### Implementation presentation-menu-bind

[Capture and update input bindings](#scope-presentation-menu-bind)

- **JK2MP** · partial · `presentation.menu-bind.mp.native`. Session_menu.cpp HandleRetainedControlsRequest arms a focused binding row or requests defaults. RetainedControlsKey then calls idKeyInput::UnbindBinding and BindForMenu and refreshes binding names. Native conflict and default policy need an engine-index review.
- **JK3SP** · partial · `presentation.menu-bind.sp.native`. Session_menu.cpp HandleRetainedControlsRequest arms a focused binding row or requests defaults. RetainedControlsKey then calls idKeyInput::UnbindBinding and BindForMenu and refreshes binding names. Native conflict and default policy need an engine-index review.
- **JK3MP** · partial · `presentation.menu-bind.mp.native`. Session_menu.cpp HandleRetainedControlsRequest arms a focused binding row or requests defaults. RetainedControlsKey then calls idKeyInput::UnbindBinding and BindForMenu and refreshes binding names. Native conflict and default policy need an engine-index review.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-bind.sp.native`. Session_menu.cpp HandleRetainedControlsRequest arms a focused binding row or requests defaults. RetainedControlsKey then calls idKeyInput::UnbindBinding and BindForMenu and refreshes binding names. Native conflict and default policy need an engine-index review.

### Implementation presentation-menu-cinematic

[Play movies inside menu rectangles](#scope-presentation-menu-cinematic)

- **JK3MP** · missing. EngineHost::LoadMaterial in RetainedUI.cpp accepts direct images, additive images and leased model scenes. It explicitly requires a separate draw operation for movies. The retained menu document has no cinematic item to play and stop a window movie.
- **JK3SP** · missing. EngineHost::LoadMaterial in RetainedUI.cpp accepts direct images, additive images and leased model scenes. It explicitly requires a separate draw operation for movies. The retained menu document has no cinematic item to play and stop a window movie.
- **JK2MP** · missing. EngineHost::LoadMaterial in RetainedUI.cpp accepts direct images, additive images and leased model scenes. It explicitly requires a separate draw operation for movies. The retained menu document has no cinematic item to play and stop a window movie.

Additional variants reviewed against `2909bd671`

- **JK2SP** · missing. EngineHost::LoadMaterial in RetainedUI.cpp accepts direct images, additive images and leased model scenes. It explicitly requires a separate draw operation for movies. The retained menu document has no cinematic item to play and stop a window movie.

### Implementation presentation-menu-conditions

[Gate widget activation and visibility](#scope-presentation-menu-conditions)

- **JK2MP, JK3MP** · partial · `presentation.menu-conditions.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::PublishRetainedSettings`. PublishRetainedMenu invokes settings publication. Model rows are gated on available retained choices and active tab. Generic retail cvar include and substring expression evaluation is outside this decision.
- **JK3SP** · partial. `presentation.menu-conditions.sp.boundary`. Runtime::RunEvent reads declared cvars through the host before evaluating state. ApplyControlBindings publishes enabled values to Interaction. loadgame.rui gates load_go on the selected row. This is a typed state predicate rather than Raven cvarTest lists.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.menu-conditions.sp.boundary`. Runtime::RunEvent reads declared cvars through the host before evaluating state. ApplyControlBindings publishes enabled values to Interaction. loadgame.rui gates load_go on the selected row. This is a typed state predicate rather than Raven cvarTest lists.

### Implementation presentation-menu-edit

[Limit and commit editable menu fields](#scope-presentation-menu-edit)

- **JK2MP, JK3MP** · partial · `presentation.menu-edit.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::DisableMenu`. Stock menu close conditionally commits gui_ui_name and gui_ui_clan. Retained controls write directly and skip this copy. PublishRetainedSettings bounds displayed text. General edit limits and IME behavior remain engine-side.
- **JK3SP** · partial · `presentation.menu-edit.sp.native`. Retained text fields use byte-bounded edit buffers, validated input and selection replacement (e79fa3e73). Raven separates visible-character limits from the actual field capacity, a distinction not proven by this adapter.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-edit.sp.native`. Retained text fields use byte-bounded edit buffers, validated input and selection replacement (e79fa3e73). Raven separates visible-character limits from the actual field capacity, a distinction not proven by this adapter.

### Implementation presentation-menu-focus

[Transfer menu focus and pointer capture](#scope-presentation-menu-focus)

- **JK2MP** · partial · `presentation.menu-focus.mp.native`. Runtime.cpp sends fresh bounds to Interaction::SetBounds. ResolvePendingFocus then chooses focus and CancelGesture releases input capture (e79fa3e73). Retail leave-focus callbacks require additional binding evidence.
- **JK3MP** · partial · `presentation.menu-focus.mp.native`. Runtime.cpp sends fresh bounds to Interaction::SetBounds. ResolvePendingFocus then chooses focus and CancelGesture releases input capture (e79fa3e73). Retail leave-focus callbacks require additional binding evidence.
- **JK3SP** · partial · `presentation.menu-focus.sp.owner1` · `src/game/jkx/jk3sp/script/Campaign.cpp:UpdatePointer`. HandleInput updates the campaign cursor and hit-tests the active page. General key binding and drag capture are separate.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-focus.sp.native`. Runtime.cpp sends fresh bounds to Interaction::SetBounds. ResolvePendingFocus then chooses focus and CancelGesture releases input capture (e79fa3e73). Retail leave-focus callbacks require additional binding evidence.

### Implementation presentation-menu-groups

[Apply named menu item and group changes](#scope-presentation-menu-groups)

- **JK3MP** · partial. `presentation.menu-groups.mp.boundary`. ApplyMotion publishes display changes on named parent elements. For example the retained save and multiplayer dialogs hide or expose descendants as a unit. The Rml hierarchy does not reproduce Raven loose group-name matching or per-member show scripts.
- **JK3SP** · partial. `presentation.menu-groups.sp.boundary`. ApplyMotion publishes display changes on named parent elements. For example the retained save and multiplayer dialogs hide or expose descendants as a unit. The Rml hierarchy does not reproduce Raven loose group-name matching or per-member show scripts.
- **JK2MP** · partial. `presentation.menu-groups.mp.boundary`. ApplyMotion publishes display changes on named parent elements. For example the retained save and multiplayer dialogs hide or expose descendants as a unit. The Rml hierarchy does not reproduce Raven loose group-name matching or per-member show scripts.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.menu-groups.sp.boundary`. ApplyMotion publishes display changes on named parent elements. For example the retained save and multiplayer dialogs hide or expose descendants as a unit. The Rml hierarchy does not reproduce Raven loose group-name matching or per-member show scripts.

### Implementation presentation-menu-layout

[Position typed menu controls](#scope-presentation-menu-layout)

- **JK2MP** · partial · `presentation.menu-layout.mp.native`. UpdateInteraction derives projected rectangles from Rml elements and supplies fresh layout to SetBounds before focus resolution. The engine adapter does not directly interpret Raven rectcvar and offset fields.
- **JK3MP** · partial · `presentation.menu-layout.mp.native`. UpdateInteraction derives projected rectangles from Rml elements and supplies fresh layout to SetBounds before focus resolution. The engine adapter does not directly interpret Raven rectcvar and offset fields.
- **JK3SP** · partial · `presentation.menu-layout.sp.owner1` · `src/game/jkx/jk3sp/script/Campaign.cpp:MenuQuad`. Campaign::Draw routes selected menu graphics through a scaled 640 by 480 rectangle transform. Generic typed item parsing remains separate.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-layout.sp.native`. UpdateInteraction derives projected rectangles from Rml elements and supplies fresh layout to SetBounds before focus resolution. The engine adapter does not directly interpret Raven rectcvar and offset fields.

### Implementation presentation-menu-lifecycle

[Open and close menu contexts](#scope-presentation-menu-lifecycle)

- **JK2MP, JK3MP** · partial · `presentation.menu-lifecycle.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::StartMenu`. idGameLocal::StartMenu delegates to the multiplayer current and next menu state. Native dismissal and reopening differ from the Raven menu stack.
- **JK3SP** · partial · `presentation.menu-lifecycle.sp.owner2` · `src/game/jkx/jk3sp/script/Campaign.cpp:jkxCampaign::Open`. Campaign entry restores pending tier and selection data into a page. Arbitrary UI menu activation remains outside this flow.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-lifecycle.sp.native`. idGameLocal::StartMenu returns NULL for SP, so idSessionLocal opens and exits the actual main-menu context. Raven menu-set loading and exact stack cleanup are separate.

### Implementation presentation-menu-list

[Bind list rows to feed data](#scope-presentation-menu-list)

- **JK2MP, JK3MP** · partial · `presentation.menu-list.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::RetainedModelChoiceCached`. Appearance menu list rows carry display names, values and selected cvar index. Other Raven feeder types need separate mapping.
- **JK3SP** · partial · `presentation.menu-list.sp.owner2` · `src/game/jkx/jk3sp/script/Campaign.cpp:jkxCampaign::HandleInput`. Mission selection consumes row and pointer changes per page. General menu feeder image and text callbacks remain separate.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-list.sp.native`. The load page populates visible rows from the save directory and handles selected row requests. This is a concrete native list feeder, without general retail feeder ID dispatch.

### Implementation presentation-menu-model-choice

[Commit scripted model selection](#scope-presentation-menu-model-choice)

- **JK2MP, JK3MP** · partial · `presentation.menu-model-choice.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::HandleRetainedMenuCommand`. Appearance commands validate a cached slot and row before writing its model cvar. Verify separate Outcast head settings and userinfo activation.

### Implementation presentation-menu-option

[Cycle discrete menu options](#scope-presentation-menu-option)

- **JK2MP** · partial · `presentation.menu-option.mp.native`. Interaction::Input directs horizontal keys to ChoiceKey. Eligible options wrap modulo their count and a missing current value selects first or last (e79fa3e73). This is an engine control owner. Inverted yes/no mapping requires a separate binding check.
- **JK3SP** · partial · `presentation.menu-option.sp.native`. Interaction::Input directs horizontal keys to ChoiceKey. Eligible options wrap modulo their count and a missing current value selects first or last (e79fa3e73). This is an engine control owner. Inverted yes/no mapping requires a separate binding check.
- **JK3MP** · partial · `presentation.menu-option.mp.native`. Interaction::Input directs horizontal keys to ChoiceKey. Eligible options wrap modulo their count and a missing current value selects first or last (e79fa3e73). This is an engine control owner. Inverted yes/no mapping requires a separate binding check.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-option.sp.native`. Interaction::Input directs horizontal keys to ChoiceKey. Eligible options wrap modulo their count and a missing current value selects first or last (e79fa3e73). This is an engine control owner. Inverted yes/no mapping requires a separate binding check.

### Implementation presentation-menu-override

[Resolve owner-drawn menu content](#scope-presentation-menu-override)

- **JK2MP, JK3MP** · partial · `presentation.menu-override.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::PublishRetainedMenu`. The active match card delegates player, summary and team panels to specialized publishers. This resolves changing content but leaves generic owner-drawn width and paint callbacks to the engine.
- **JK3SP** · partial · `presentation.menu-override.sp.owner2` · `src/game/jkx/jk3sp/script/Campaign.cpp:jkxCampaign::Draw`. Campaign pages dispatch mission, Force and weapon panels from state with named layout data. No arbitrary retail owner identifier or generic width callback is interpreted.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.menu-override.sp.boundary`. PublishRetainedLoadSave sends load.shot from the selected slot or a generic image to the retained load browser. This covers the UI_ALLMAPS_SELECTION saved thumbnail case only, without the wider Raven owner-draw table.

### Implementation presentation-menu-paint

[Paint layered menu visuals](#scope-presentation-menu-paint)

- **JK3MP** · partial. `presentation.menu-paint.mp.boundary`. idUserInterfaceRetained::Redraw enters Runtime::Frame, which lays out the retained page and renders the Rml context including visible model elements. Native document ordering and clipping replace the individual Raven window and item painter.
- **JK2MP** · partial. `presentation.menu-paint.mp.boundary`. idUserInterfaceRetained::Redraw enters Runtime::Frame, which lays out the retained page and renders the Rml context including visible model elements. Native document ordering and clipping replace the individual Raven window and item painter.
- **JK3SP** · partial · `presentation.menu-paint.sp.owner1` · `src/game/jkx/jk3sp/script/Campaign.cpp:jkxCampaign::Draw`. PlayerView supplies the campaign page. It draws background and layered material artwork through selectionView_t. Generic menu paint flags remain open.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.menu-paint.sp.boundary`. idUserInterfaceRetained::Redraw enters Runtime::Frame, which lays out the retained page and renders the Rml context including visible model elements. Native document ordering and clipping replace the individual Raven window and item painter.

### Implementation presentation-menu-preview

[Frame and animate a menu model](#scope-presentation-menu-preview)

- **JK2MP, JK3MP** · partial · `presentation.menu-preview.mp.owner1` · `src/game/MultiplayerGame.cpp:ApplyMPMenuModelPreview`. ResolveAndApplyMPMenuModelSelection publishes model, head and skin fields. Verify native preview framing and JKX hilt rendering separately.
- **JK3SP** · partial · `presentation.menu-preview.sp.owner2` · `src/game/jkx/jk3sp/script/Campaign.cpp:Portrait`. Mission and summary pages frame an animated speaker from a converted model in a private render world. This is a limited preview path, not a character editor. See 6f39875b5.

Additional variants reviewed against `2909bd671`

- **JK2SP** · missing. Runtime::Frame calls RenderModelScene only for a visible authored model node. The shipped front-end setup model belongs to multiplayer.rui. The Outcast campaign load browser publishes a static load.shot image, with no SP model preview placement or framing.

### Implementation presentation-menu-script-delay

[Resume delayed menu scripts](#scope-presentation-menu-script-delay)

- **JK3MP** · partial. `presentation.menu-script-delay.mp.boundary`. RunCompletions drains finished timelines and evaluates their completion programs with modal validation. loadgame.rui uses deleteModalShown and mp_escape.rui uses disconnectModalShown. This delays authored follow-up actions without retaining the Raven script cursor or defer conditions.
- **JK3SP** · partial. `presentation.menu-script-delay.sp.boundary`. RunCompletions drains finished timelines and evaluates their completion programs with modal validation. loadgame.rui uses deleteModalShown and mp_escape.rui uses disconnectModalShown. This delays authored follow-up actions without retaining the Raven script cursor or defer conditions.
- **JK2MP** · partial. `presentation.menu-script-delay.mp.boundary`. RunCompletions drains finished timelines and evaluates their completion programs with modal validation. loadgame.rui uses deleteModalShown and mp_escape.rui uses disconnectModalShown. This delays authored follow-up actions without retaining the Raven script cursor or defer conditions.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.menu-script-delay.sp.boundary`. RunCompletions drains finished timelines and evaluates their completion programs with modal validation. loadgame.rui uses deleteModalShown and mp_escape.rui uses disconnectModalShown. This delays authored follow-up actions without retaining the Raven script cursor or defer conditions.

### Implementation presentation-menu-script-state

[Apply menu command and cvar writes](#scope-presentation-menu-script-state)

- **JK2MP, JK3MP** · partial · `presentation.menu-script-state.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::HandleRetainedMenuCommand`. The retained command dispatcher applies validated appearance, color and crosshair choices through cvars and routes buy and vote actions. It does not interpret arbitrary retail command scripts.
- **JK3SP** · partial · `presentation.menu-script-state.sp.native`. DispatchApplicationActions validates typed player-setting proposals, writes corresponding cvars and checks readback. DispatchCommand routes GUI commands through named handlers, without arbitrary Raven script execution.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-script-state.sp.native`. DispatchApplicationActions validates typed player-setting proposals, writes corresponding cvars and checks readback. DispatchCommand routes GUI commands through named handlers, without arbitrary Raven script execution.

### Implementation presentation-menu-slider

[Map slider input to a bounded value](#scope-presentation-menu-slider)

- **JK2MP** · partial · `presentation.menu-slider.mp.native`. Input routes directional keys to SliderKey. Home and End select bounds and arrow and page inputs propose the next tick (e79fa3e73). Raven thumb and page step timing have not been compared.
- **JK3SP** · partial · `presentation.menu-slider.sp.native`. Input routes directional keys to SliderKey. Home and End select bounds and arrow and page inputs propose the next tick (e79fa3e73). Raven thumb and page step timing have not been compared.
- **JK3MP** · partial · `presentation.menu-slider.mp.native`. Input routes directional keys to SliderKey. Home and End select bounds and arrow and page inputs propose the next tick (e79fa3e73). Raven thumb and page step timing have not been compared.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.menu-slider.sp.native`. Input routes directional keys to SliderKey. Home and End select bounds and arrow and page inputs propose the next tick (e79fa3e73). Raven thumb and page step timing have not been compared.

### Implementation presentation-menu-sound

[Control menu speech and loops](#scope-presentation-menu-sound)

- **JK2MP** · partial · `presentation.menu-sound.mp.native`. Retained input drains PlayCues after dispatch. An activation takes priority over a focus change and the current sound world plays the selected shader. This covers focus sound only, without authored menu loops or Raven voice suppression.
- **JK3MP** · partial · `presentation.menu-sound.mp.native`. Retained input drains PlayCues after dispatch. An activation takes priority over a focus change and the current sound world plays the selected shader. This covers focus sound only, without authored menu loops or Raven voice suppression.
- **JK3SP** · partial · `presentation.menu-sound.sp.owner1` · `src/game/jkx/jk3sp/script/Campaign.cpp:jkxCampaign::HandleInput`. Accepting a mission plays the selected voice on the radio channel. Rejection, focus and looping menu cues remain separate.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.menu-sound.sp.boundary`. PlayCues selects activation ahead of hover and calls PlayShaderDirectly on the playing sound world. This covers menu interaction cues, without Raven scripted voice suppression or per-menu looping soundtrack selection.

### Implementation presentation-menu-text

[Measure and clip menu labels](#scope-presentation-menu-text)

- **JK3MP** · partial. `presentation.menu-text.mp.boundary`. ApplyMotion translates bound text and computes dp and relative typography using the viewport text ratio. Runtime::Frame renders via Rml layout and clipped geometry. This is the native font path rather than Raven width, glyph and cursor rules.
- **JK2MP** · partial. `presentation.menu-text.mp.boundary`. ApplyMotion translates bound text and computes dp and relative typography using the viewport text ratio. Runtime::Frame renders via Rml layout and clipped geometry. This is the native font path rather than Raven width, glyph and cursor rules.
- **JK3SP** · partial · `presentation.menu-text.sp.owner1` · `src/game/jkx/jk3sp/script/Campaign.cpp:jkxCampaign::Draw`. The Academy selection view uses translated strings, glyph metrics and authored menu text regions. Edit-cursor clipping remains unverified.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.menu-text.sp.boundary`. ApplyMotion translates bound text and computes dp and relative typography using the viewport text ratio. Runtime::Frame renders via Rml layout and clipped geometry. This is the native font path rather than Raven width, glyph and cursor rules.

### Implementation presentation-menu-text-scroll

[Scroll wrapped text in a menu](#scope-presentation-menu-text-scroll)

- **JK3MP** · partial. `presentation.menu-text-scroll.mp.boundary`. Runtime::PointerWheel handles scrollbar line pulses or advances the closest permitted scroll container. MenuAction applies queued scroll commands. Retained save and MP lists use native viewports. No exact Raven line-breaking and line-index pagination is established.
- **JK3SP** · partial. `presentation.menu-text-scroll.sp.boundary`. Runtime::PointerWheel handles scrollbar line pulses or advances the closest permitted scroll container. MenuAction applies queued scroll commands. Retained save and MP lists use native viewports. No exact Raven line-breaking and line-index pagination is established.
- **JK2MP** · partial. `presentation.menu-text-scroll.mp.boundary`. Runtime::PointerWheel handles scrollbar line pulses or advances the closest permitted scroll container. MenuAction applies queued scroll commands. Retained save and MP lists use native viewports. No exact Raven line-breaking and line-index pagination is established.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.menu-text-scroll.sp.boundary`. Runtime::PointerWheel handles scrollbar line pulses or advances the closest permitted scroll container. MenuAction applies queued scroll commands. Retained save and MP lists use native viewports. No exact Raven line-breaking and line-index pagination is established.

### Implementation presentation-menu-transitions

[Animate menu item transitions](#scope-presentation-menu-transitions)

- **JK3MP** · partial. `presentation.menu-transitions.mp.boundary`. Runtime::RunEvent samples motion at event time and ApplyMotion pushes changed properties to Rml. The retained load and MP modal timelines animate opacity. No Raven named-item orbit or frame-step interpolation equivalence is established.
- **JK3SP** · partial. `presentation.menu-transitions.sp.boundary`. Runtime::RunEvent samples motion at event time and ApplyMotion pushes changed properties to Rml. The retained load and MP modal timelines animate opacity. No Raven named-item orbit or frame-step interpolation equivalence is established.
- **JK2MP** · partial. `presentation.menu-transitions.mp.boundary`. Runtime::RunEvent samples motion at event time and ApplyMotion pushes changed properties to Rml. The retained load and MP modal timelines animate opacity. No Raven named-item orbit or frame-step interpolation equivalence is established.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial. `presentation.menu-transitions.sp.boundary`. Runtime::RunEvent samples motion at event time and ApplyMotion pushes changed properties to Rml. The retained load and MP modal timelines animate opacity. No Raven named-item orbit or frame-step interpolation equivalence is established.

### Implementation presentation-mod-selection

[Enumerate installed mods](#scope-presentation-mod-selection)

- **JK2MP** · partial · `presentation.mod-selection.mp.native`. The retained home mods page enumerates ListMods, selects fs_game and publishes the selected mod metadata. Native directory filtering and metadata differ from Raven UI_LoadMods.
- **JK3SP** · partial · `presentation.mod-selection.sp.native`. The retained home mods page enumerates ListMods, selects fs_game and publishes the selected mod metadata. Native directory filtering and metadata differ from Raven UI_LoadMods.
- **JK3MP** · partial · `presentation.mod-selection.mp.native`. The retained home mods page enumerates ListMods, selects fs_game and publishes the selected mod metadata. Native directory filtering and metadata differ from Raven UI_LoadMods.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.mod-selection.sp.native`. The retained home mods page enumerates ListMods, selects fs_game and publishes the selected mod metadata. Native directory filtering and metadata differ from Raven UI_LoadMods.

### Implementation presentation-mounted-camera

[Constrain turret and mounted views](#scope-presentation-mounted-camera)

- **JK3MP** · missing. jkxEmplaced::Spawn (7c0f2a830) removes MP guns before control transfer. Neither the mounted muzzle nor the restricted aim origin enters the MP camera path.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.mounted-camera.sp.owner1` · `src/game/Player.cpp:idPlayer::UpdateViewAngles`. UpdateViewAngles limits jkxEmplaced turn rate and pitch to minus 35 through 30 degrees. AddDriver seeds the initial aim. Full retail constraint and camera alignment remain unverified.
- **JK2MP** · missing. jkxEmplaced::Spawn (7c0f2a830) removes MP guns before control transfer. Neither the mounted muzzle nor the restricted aim origin enters the MP camera path.
- **JK3SP** · missing. jkxEmplaced::Spawn removes itself outside GAME_JK2, so the turret clamp in UpdateViewAngles cannot serve Academy stationary guns. Ground mount aiming is independent.

### Implementation presentation-mover-model

[Render a moving model at its evaluated pose](#scope-presentation-mover-model)

- **JK2SP, JK3SP** · partial · `presentation.mover-model.sp.owner1` · `src/game/Entity.cpp:idEntity::Present`. Mover updates flow through native entity presentation. Rendering consumes world transforms independently of the server trajectory. Secondary models remain open.
- **JK2MP, JK3MP** · partial · `presentation.mover-model.mp.owner2` · `src/game/Entity.cpp:idEntity::Present`. Mover updates flow through native entity presentation. Rendering consumes world transforms independently of the server trajectory. Secondary models remain open.

### Implementation presentation-network-model-reset

[Discard and rebuild replicated model instances](#scope-presentation-network-model-reset)

- **JK2MP** · partial · `presentation.network-model-reset.mp.owner1` · `src/game/Player.cpp:idPlayer::ClientUnstale`. ClientStale frees the render definition, removes head and powerup effects and hides the player. On snapshot re-entry the player restores placement, effects and weapon. UpdateModelSetup delegates to an Academy-only branch, so full Outcast model recreation is unverified.
- **JK3MP** · partial · `src/game/jkx/mp/Character.inl:jkxMultiplayerPlayer::SetupGameModelMP`. Snapshot re-entry calls ClientUnstale and UpdateModelSetup. Academy resolves a team or roster model, checks compatible joint parents and names and replaces a changed body and sounds. Explicit server removal and nonplayer reset remain unverified. Bound through `presentation.network-model-reset.mp.candidate`.
  - Mixed structure, different call tree. Raven d71d53e dispatches kg2, rcg and ircg inline. OpenJK extracts CG_KillGhoul2_f and CG_RestoreClientGhoul_f. Q4 snapshot staleness hides the player and frees the model definition. ClientUnstale restarts effects and calls UpdateModelSetup, with roster, skin and joint validation in SetupGameModelMP (571fe5c9d). These are lifecycle analogues only. There is no matching indexed kill, global bolt reset, corpse copy or reliable limb and ragdoll reset in this chain.
  - `CG_KillCEntityG2 → idEntity::ClientStale, idPlayer::ClientStale / CG_KillCEntityInstances → no equivalent identified / CG_KillGhoul2_f → no equivalent identified / CG_RestoreClientGhoul_f → idPlayer::ClientUnstale, UpdateModelSetup, SetupGameModelMP`

### Implementation presentation-npc-client-lifetime

[Manage NPC client presentation records](#scope-presentation-npc-client-lifetime)

- **JK3MP** · missing. ReadAcademyScenery admits Siege objectives and relays but omits NPC_monster_rancor. The roster bot uses a player slot. No separate replicated NPC client record is created or retired.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · partial · `presentation.npc-client-lifetime.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Spawn`. jkxNPC::Spawn initializes legs and torso from the actor model before AI or cinematic commands. The native actor owns its presentation state for its lifetime. Verify each model and sound dependency separately.

### Implementation presentation-obituary

[Format multiplayer death and rank notices](#scope-presentation-obituary)

- **JK2MP, JK3MP** · partial · `presentation.obituary.mp.owner1` · `src/game/jkx/mp/hud/ClassicHud.cpp:jkxClassicMatchHud::DrawMatch`. DrawHUD renders live attacker and victim feed rows from native match state. Weapon-specific text and local killer placement differ.

### Implementation presentation-overlay-fade

[Fade expiring overlay messages](#scope-presentation-overlay-fade)

- **JK2SP** · partial · `presentation.overlay-fade.sp.owner1` · `src/game/jkx/jk2/hud/ClassicHudJK2.cpp:jkxClassicHud::DrawHUDJK2`. Classic campaign pickup opacity falls during the last 200 ms. Other centered or timed notices have separate laws.
- **JK2MP** · missing. Classic DrawMatch tests oq4_feed and oq4_chat live flags and draws with fixed gold, cyan or white. Those rows disappear at expiry without applying the retail end-of-life alpha curve.
- **JK3SP** · partial · `presentation.overlay-fade.sp.owner2` · `src/game/jkx/hud/ClassicHudJK3.cpp:jkxClassicHud::DrawHUDJK3`. DrawClassicHud uses separate pickup and battery expiration ramps. MP pickup publication and generalized message fading remain unverified.
- **JK3MP** · partial · `presentation.overlay-fade.mp.owner3` · `src/game/jkx/hud/ClassicHudJK3.cpp:jkxClassicHud::DrawHUDJK3`. DrawClassicHud uses separate pickup and battery expiration ramps. MP pickup publication and generalized message fading remain unverified.

### Implementation presentation-overlay-order

[Order HUD and scoreboard layers](#scope-presentation-overlay-order)

- **JK2SP, JK3SP** · partial · `presentation.overlay-order.sp.owner1` · `src/game/Player.cpp:idPlayer::DrawHUD`. Native cinematic and mounted gates precede Classic drawing. MP also dispatches DrawMatch. Full scoreboard and spectator precedence requires comparison.
- **JK2MP, JK3MP** · partial · `presentation.overlay-order.mp.owner2` · `src/game/Player.cpp:idPlayer::DrawHUD`. Native cinematic and mounted gates precede Classic drawing. MP also dispatches DrawMatch. Full scoreboard and spectator precedence requires comparison.

### Implementation presentation-pain-twitch

[Apply transient torso recoil after pain](#scope-presentation-pain-twitch)

- **JK2MP** · missing. ReadFromSnapshot invokes ClientDamageEffects after health loss. The separate AdjustBodyAngles MP pass controls hip, chest and neck from locomotion and view and does not apply the timed torso pain impulse.

### Implementation presentation-particle-area

[Populate snow and bubble areas](#scope-presentation-particle-area)

- **JK2MP** · missing. ReadMultiplayerArena and ExportArenaItems emit the supported arena dependencies without CS_PARTICLES area definitions. UpdateLiquid triggers head bubbles on actors, not authored snow and bubble volumes.

### Implementation presentation-pickup-notice

[Display newly acquired items](#scope-presentation-pickup-notice)

- **JK2SP** · partial · `presentation.pickup-notice.sp.owner1` · `src/game/jkx/jk2/hud/ClassicHudJK2.cpp:jkxClassicHud::DrawHUDJK2`. Arsenal pickup populates itemicon and pickup_until. Classic draws and fades the item independently of grant eligibility.
- **JK2MP** · partial · `presentation.pickup-notice.mp.jk2` · `src/game/Item.cpp:idItem::Event_Pickup`. Raven CG_ItemPickup records the item, pickup time and blend time. JKX adds a three-second pickup_until deadline to Q4 item feedback (f7d937d11). DrawHUDJK2 returns after DrawPlayer before the icon draw.
- **JK3SP** · partial · `presentation.pickup-notice.sp.owner2` · `src/game/jkx/hud/ClassicHudJK3.cpp:jkxClassicHud::DrawHUDJK3`. SP ArsenalPickup supplies a timed icon. Classic reads the HUD state and fades the final 200 ms.
- **JK3MP** · partial · `presentation.pickup-notice.mp.jk3` · `src/game/Item.cpp:idItem::Event_Pickup`. Raven CG_ItemPickup records the item, pickup time and blend time. JKX adds a three-second pickup_until deadline to Q4 item feedback (f7d937d11). DrawHUDJK3 reads the timer, but ExportArenaItems and arena_pickup supply no inv_icon for the fade. The server grant alone does not determine client timing.

After a successful GiveToPlayer, idItem::Pickup sends EVENT_PICKUP through SendPickupMsg. ClientReceiveEvent dispatches Event_Pickup for a valid client number. Only the local recipient sets lastPickupTime and calls GiveItem with HUD updates enabled. The event is unreliable and scoped to the PVS. Source evidence only. This supersedes the earlier inference from the arena grant alone.

### Implementation presentation-player-events

[Replay changed player feedback events](#scope-presentation-player-events)

- **JK2SP** · partial · `presentation.player-events.sp.owner1` · `src/game/Actor.cpp:idActor::FootStep`. Player frame-command dispatch forwards Outcast steps to idActor, which chooses wading or ground material sounds. These are direct local cues and do not replay arbitrary player-state or external event histories.
- **JK2MP, JK3MP** · partial · `presentation.player-events.mp.owner2` · `src/game/Player.cpp:idPlayer::ReadFromSnapshot`. Client snapshot application compares old and new health and suppresses stale death and damage cues using feedbackHitch. This covers changed-state events, not a replay of every external or predictable event.
- **JK3SP** · partial · `presentation.player-events.sp.owner3` · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::FootStep`. Academy frame commands suppress duplicate full-body steps at last_step_time and choose gait and water feedback. This covers a player-event family without replaying arbitrary external event histories.

### Implementation presentation-portal-surface

[Render an oriented portal surface](#scope-presentation-portal-surface)

- **JK2SP, JK3SP** · partial · `presentation.portal-surface.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:BindWorldMirror`. The world-material conversion validates coplanarity and one untargeted misc_portal_surface within 64 units before selecting a native mirror. A target explicitly fails validation, so remote camera axes do not transfer.
- **JK2MP, JK3MP** · partial · `presentation.portal-surface.mp.owner2` · `src/tools/q3converter/Q3Convert.cpp:BindWorldMirror`. The world-material conversion validates coplanarity and one untargeted misc_portal_surface within 64 units before selecting a native mirror. A target explicitly fails validation, so remote camera axes do not transfer.

### Implementation presentation-pose-aim

[Distribute aim over actor joints](#scope-presentation-pose-aim)

- **JK2SP, JK3SP** · partial · `presentation.pose-aim.sp.owner1` · `src/game/Player.cpp:idPlayer::AdjustBodyAngles`. On both SP titles the player_body branch turns the root from grounded velocity, samples Motion on split clips and distributes corrected aim across lumbar and thoracic joints (be116263f). Independent NPC look targets remain separate.
- **JK2MP, JK3MP** · partial · `presentation.pose-aim.mp.owner2` · `src/game/Player.cpp:idPlayer::AdjustBodyAngles`. UsesJediMovementBounds excludes MP. Prediction uses the native command-direction hip yaw and pitch or lean poses with rig-dependent chest and neck joints. This is not the SP lumbar correction.

### Implementation presentation-postgame-record

[Store and compare tournament records](#scope-presentation-postgame-record)

- **JK2MP** · missing. PublishArenaCampaignDecidedResult returns unless IsArenaCampaignMatch is true. Ordinary JK2MP tournament results therefore do not reach ArenaCampaign persistent storage, and the JK2 per-map best score flow is absent.

### Implementation presentation-powerup-body

[Layer powerup effects on rendered models](#scope-presentation-powerup-body)

- **JK2MP, JK3MP** · partial · `presentation.powerup-body.mp.owner1` · `src/game/Player.cpp:idPlayer::StartPowerUpEffect`. Powerup activation attaches CTF flag models and effects using the player joint. Remaining shell and weapon overlay types need comparison.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · partial · `presentation.powerup-body.sp.owner1` · `src/game/jkx/ai/ActorShock.h:PresentActorShock@1`. idActor::Present calls PresentActorShock and PresentForceGlow to apply timed actor overlays and localized glow. Disruption and the remaining retail powerup shell combinations need separate handling.

### Implementation presentation-powerup-icons

[Show powerup icons and duration](#scope-presentation-powerup-icons)

- **JK2MP, JK3MP** · missing. UpdateHudPowerUps publishes native GUI end times. DrawHUDJK2 and DrawHUDJK3 and their Classic match paths do not consume them as timed powerup icons. Active Force and holdable widgets are separate.

### Implementation presentation-quick-chat

[Send the selected quick chat order](#scope-presentation-quick-chat)

- **JK3MP** · partial · `presentation.quick-chat.mp.native`. Player.cpp includes QuickChat.inl, updates once per new frame and draws the local wheel while following. In Q4 9453fe45b idPlayer::UpdateQuickChat sends a selected phrase via sayTeam or say on release. The retained-only adapter lacks the retail six numbered category menus.

### Implementation presentation-radar

[Project nearby contacts on radar](#scope-presentation-radar)

- **JK3MP** · missing. DrawHUDJK3 and DrawMatch contain no contact collection and range-relative radar projection.

### Implementation presentation-repeater-distortion

[Gate alternate repeater distortion](#scope-presentation-repeater-distortion)

- **JK3MP** · missing. The converted repeater_alt_projectile uses repeater_alt_bolt layers and a concussion impact. No camera-distance refraction orb is selected on that projectile presentation path.

### Implementation presentation-saga-config

[Parse Saga level and team data](#scope-presentation-saga-config)

- **JK2MP** · missing. The JK2MP rules dispatch has no Saga mode or team-group importer. SiegeJK3MP reads Academy map metadata only, leaving Saga level configstrings without an owner.

### Implementation presentation-saga-objective

[Announce Saga objective completion](#scope-presentation-saga-objective)

- **JK2MP** · missing. No Saga objective completion event is produced by JK2MP rules. The objective and relay dispatch in ReadAcademyScenery belongs to Academy Siege only and cannot publish Outcast team messages.

### Implementation presentation-saga-round

[Announce a Saga round result](#scope-presentation-saga-round)

- **JK2MP** · missing. Q4 match completion reports native team scores. No JK2MP Saga round winner, loser text or per-team outcome state is produced. Academy Siege executes separately.

### Implementation presentation-save-list

[Name and select campaign saves](#scope-presentation-save-list)

- **JK3SP** · partial · `presentation.save-list.sp.native`. Session_menu.cpp BuildRetainedSaveList and PublishRetainedSaveSelection populate the chooser, while HandleSaveGameMenuCommand handles the action. This concrete native adapter lies beyond the game save serialization owner. Raven save naming policy needs a separate comparison.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.save-list.sp.native`. Session_menu.cpp BuildRetainedSaveList and PublishRetainedSaveSelection populate the chooser, while HandleSaveGameMenuCommand handles the action. This concrete native adapter lies beyond the game save serialization owner. Raven save naming policy needs a separate comparison.

### Implementation presentation-scene-dispatch

[Dispatch scene entities by type](#scope-presentation-scene-dispatch)

- **JK2SP, JK3SP** · partial · `presentation.scene-dispatch.sp.owner1` · `src/game/Entity.cpp:idEntity::Present`. Native Think and prediction dispatch presentation through entity types and render handles. Compare special client-only callbacks individually.
- **JK2MP, JK3MP** · partial · `presentation.scene-dispatch.mp.owner2` · `src/game/Entity.cpp:idEntity::Present`. Native Think and prediction dispatch presentation through entity types and render handles. Compare special client-only callbacks individually.

### Implementation presentation-score-plum

[Show nonoverlapping score popups](#scope-presentation-score-plum)

- **JK2MP** · partial · `presentation.score-plum.mp.native`. Both MP titles inherit rvScorePlums (66f9ab2a8, present at 9453fe45b). ServerSend sends scoring deltas to the scorer, ClientReceive feeds Add and SingleView calls Draw before the HUD. Stacking uses current risen heights and four nudge passes rather than the retail position history.
- **JK3MP** · partial · `presentation.score-plum.mp.native`. Both MP titles inherit rvScorePlums (66f9ab2a8, present at 9453fe45b). ServerSend sends scoring deltas to the scorer, ClientReceive feeds Add and SingleView calls Draw before the HUD. Stacking uses current risen heights and four nudge passes rather than the retail position history.

### Implementation presentation-screen-tint

[Combine status screen tints](#scope-presentation-screen-tint)

- **JK3SP** · partial · `presentation.screen-tint.sp.owner1` · `src/game/PlayerView.cpp:idPlayerView::LiquidOverlay`. RenderPlayerView checks eye contents and draws the native liquid wash and tint. The player view does not combine it with the Academy Rage, Absorb and Protect screen envelopes. Sight markers are separate.
- **JK3MP** · partial · `presentation.screen-tint.mp.owner2` · `src/game/PlayerView.cpp:idPlayerView::LiquidOverlay`. RenderPlayerView checks eye contents and draws the native liquid wash and tint. The player view does not combine it with the Academy Rage, Absorb and Protect screen envelopes. Sight markers are separate.

Additional variants reviewed against `2909bd671`

- **JK2MP** · partial · `presentation.screen-tint.mp.owner1` · `src/game/PlayerView.cpp:idPlayerView::LiquidOverlay`. RenderPlayerView reaches LiquidOverlay for the native water tint. The MP view lacks combined Rage, recovery, Absorb, Protect and Ysalamiri tint envelopes.

### Implementation presentation-screenshot-format

[Select screenshot encoding](#scope-presentation-screenshot-format)

- **JK3SP** · partial · `presentation.screenshot-format.sp.native`. The game.rui set.r_screenshotFormat action reaches typed cvar validation. R_ScreenShot_f uses R_ScreenshotExtension for automatic names, selecting TGA, PNG or JPG (18d17e9ba). This differs from retail format strings and explicit filenames can override it.
- **JK3MP** · partial · `presentation.screenshot-format.mp.native`. The game.rui set.r_screenshotFormat action reaches typed cvar validation. R_ScreenShot_f uses R_ScreenshotExtension for automatic names, selecting TGA, PNG or JPG (18d17e9ba). This differs from retail format strings and explicit filenames can override it.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.screenshot-format.sp.native`. The game.rui set.r_screenshotFormat action reaches typed cvar validation. R_ScreenShot_f uses R_ScreenshotExtension for automatic names, selecting TGA, PNG or JPG (18d17e9ba). This differs from retail format strings and explicit filenames can override it.

### Implementation presentation-script-input-lock

[Release scripted input lock](#scope-presentation-script-input-lock)

- **JK2SP, JK3SP** · partial · `presentation.script-input-lock.sp.owner1` · `src/game/jkx/script/PlayerDispatch.inl:idPlayer::Event_SetActor`. SET_PLAYER_LOCKED with zero clears script_player_locked. SP movement, Force and animation gates read the same state (cb9f684d8). The standalone lock_disable console route is separate.

### Implementation presentation-scroll-text

[Present timed scrolling campaign text](#scope-presentation-scroll-text)

- **JK2SP, JK3SP** · missing. WriteIcarusBody handles printed text and voice waits. DrawSubtitles queries playback timing and the campaign HUD handles objectives, but no st message starts an independently timed scrolling text block.

### Implementation presentation-server-bone-pose

[Apply replicated bone angles](#scope-presentation-server-bone-pose)

- **JK3MP** · missing. Player snapshots supply view, equipment and animation state. AdjustBodyAngles computes local pose corrections rather than consuming replicated named joint angles. No equivalent command is transmitted on this actor path.

### Implementation presentation-server-command-dispatch

[Route received server commands](#scope-presentation-server-command-dispatch)

- **JK2SP, JK3SP** · partial · `presentation.server-command-dispatch.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:WriteIcarusBody`. The SP adapter emits direct calls for supported cues, camera actions, messages and waits. The retail command table also accepts cp, st, cs and clientLevelShot, which are not covered by this subset.
- **JK2MP, JK3MP** · partial · `presentation.server-command-dispatch.mp.owner2` · `src/game/Game_network.cpp:idGameLocal::ClientProcessReliableMessage`. Reliable server delivery dispatches typed messages including center notices and entity events. Raven textual command coverage remains incomplete.

### Implementation presentation-server-filter

[Sort and filter available servers](#scope-presentation-server-filter)

- **JK2MP, JK3MP** · partial · `presentation.server-filter.mp.owner1` · `src/game/Game_local.cpp:idGameLocal::BuildModList`. HandleMainMenuCommands builds the selectable mod filter from scanned servers. Other source, validity and sorting predicates remain engine-side.

### Implementation presentation-server-join

[Submit a connection request for a selected server](#scope-presentation-server-join)

- **JK2MP** · partial · `presentation.server-join.mp.native`. Session_menu.cpp HandleRetainedJoinGameRequest requires a selected row and retainedJoinAddress, sets ui_spectate and submits connect. This native engine adapter handles ordinary joins. Password and found-player join behavior need separate checks.
- **JK3MP** · partial · `presentation.server-join.mp.native`. Session_menu.cpp HandleRetainedJoinGameRequest requires a selected row and retainedJoinAddress, sets ui_spectate and submits connect. This native engine adapter handles ordinary joins. Password and found-player join behavior need separate checks.

### Implementation presentation-server-print

[Print server feedback to the console](#scope-presentation-server-print)

- **JK2SP, JK3SP** · partial · `presentation.server-print.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:FormatPrint`. WriteIcarusBody sends supported text through sys.println. idThread::Event_PrintLn forwards it to gameLocal.Printf. This reaches the console for translated script prints, not unrestricted retail server chat and print commands.
- **JK3MP** · implemented · `presentation.server-print.mp.owner2` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::PrintMessage`. ClientProcessReliableMessage receives GAME_RELIABLE_MESSAGE_PRINT and forwards bounded text through AddChatLine to PrintChatLine and gameLocal.Printf.

Additional variants reviewed against `2909bd671`

- **JK2MP** · implemented · `presentation.server-print.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::PrintMessage`. ClientProcessReliableMessage receives GAME_RELIABLE_MESSAGE_PRINT and forwards bounded text through AddChatLine to PrintChatLine and gameLocal.Printf.

### Implementation presentation-server-refresh

[Schedule server list refreshes](#scope-presentation-server-refresh)

- **JK2MP** · partial · `presentation.server-refresh.mp.native`. HandleRetainedJoinGameRequest dispatches joinNewList and joinRefresh to Session_ScanServers. PublishRetainedJoinGame uses GetLoadProgress to update the page. This is an engine refresh adapter, independent of a connected match timer (74778baeb).
- **JK3MP** · partial · `presentation.server-refresh.mp.native`. HandleRetainedJoinGameRequest dispatches joinNewList and joinRefresh to Session_ScanServers. PublishRetainedJoinGame uses GetLoadProgress to update the page. This is an engine refresh adapter, independent of a connected match timer (74778baeb).

### Implementation presentation-server-status

[Display server details and player search](#scope-presentation-server-status)

- **JK2MP** · partial · `presentation.server-status.mp.native`. PublishRetainedJoinDetail displays the selected server. HandleRetainedJoinGameRequest drives idServerScan::SetPlayerSearch (74778baeb). Native search and detail support exist, with no established Raven MOTD and status polling parity.
- **JK3MP** · partial · `presentation.server-status.mp.native`. PublishRetainedJoinDetail displays the selected server. HandleRetainedJoinGameRequest drives idServerScan::SetPlayerSearch (74778baeb). Native search and detail support exist, with no established Raven MOTD and status polling parity.

### Implementation presentation-shader-cvar

[Resolve cvar-indirected menu shaders](#scope-presentation-shader-cvar)

- **JK3MP** · missing. Renderer::LoadTexture forwards the source directly to EngineHost::LoadMaterial. Only material, repeat, model and additive prefixes are handled before FindMaterial. There is no star-prefixed cvar expansion with a fallback to the original name.

### Implementation presentation-shield-surface

[Draw the portable shield surface](#scope-presentation-shield-surface)

- **JK2MP** · partial · `presentation.shield-surface.mp.owner1` · `src/game/jkx/jk2mp/PortableShield.cpp:jkxPortableShield::BuildField`. ApplyImpulseCommand deploys the shield. CreateShield and ReadFromSnapshot build the oriented field from traced bounds using an Outcast material. Team tint needs comparison. See 174c3f398.
- **JK3MP** · partial · `presentation.shield-surface.mp.owner2` · `src/game/jkx/jk2mp/PortableShield.cpp:jkxPortableShield::BuildField`. PickupArenaItem grants item_shield, ApplyImpulseCommand accepts impulse 53 and CreateShield or ReadFromSnapshot builds the native field using jk2mp/portable_shield. The Academy Classic selector omits this item and the retail line effect differs.

### Implementation presentation-siege-class

[Refresh Siege class and objective choices](#scope-presentation-siege-class)

- **JK3MP** · missing. The Academy Classic HUD draws gameplay meters without a Siege class preview or team-to-class selection flow. Team spawn filtering does not supply these screens.

### Implementation presentation-siege-portrait

[Resolve Siege portrait resources](#scope-presentation-siege-portrait)

- **JK3MP** · missing. ReadAcademyScenery and SiegeSpawnRole handle team starts and objectives. The JK3MP Classic path has no Siege class preview or selected-class portrait request. Campaign dialogue heads use independent actor data.

### Implementation presentation-siege-radar

[Toggle authored Siege radar markers](#scope-presentation-siege-radar)

- **JK3MP** · missing. ReadAcademyScenery accepts info_siege_objective and target_relay for Siege (09d498f34). The allowlist drops info_siege_radaricon before an activatable marker can be emitted.

### Implementation presentation-sight-reveal

[Reveal actors through Force Sight](#scope-presentation-sight-reveal)

- **JK3SP** · implemented · `presentation.sight-reveal.sp.owner1` · `src/game/jkx/weapon/ForcePresentation.h:PresentSight`. idActor::Present reaches the local campaign viewer through PresentForceGlow. It filters visible candidates by rank, distance and hint, then submits a shader projection spanning portal areas. See 52cc70a0f.

Additional variants reviewed against `2909bd671`

- **JK2MP** · missing. MP seeingUntil is only restored for JK3MP. The campaign PresentSight rank lookup does not activate the Outcast MP aura, reveal or Mind Trick counter.
- **JK3MP** · partial · `presentation.sight-reveal.mp.owner1` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::UpdateMindTrickEnts`. ForceSeeingJK3MP starts seeingUntil. UpdateMindTrickEnts drops concealment for an active viewer. PresentSight uses campaign rank state and does not provide the MP depth-tested aura pass.

### Implementation presentation-smoke-puff

[Initialize moving smoke puffs](#scope-presentation-smoke-puff)

- **JK2MP** · partial · `presentation.smoke-puff.mp.native`. MP thermals use medium.fx via PlayDetonateEffect (6610c63fc). The installed q4base pak001.pk4 smoke spawner requests two-second sprites, velocity 0–20 along the local axis and size 120–180. Native puffs exist. Retail CG_SmokePuff callers include other triggers such as blood trails.
- **JK3MP** · partial · `presentation.smoke-puff.mp.native`. MP thermals use medium.fx via PlayDetonateEffect (6610c63fc). The installed q4base pak001.pk4 smoke spawner requests two-second sprites, velocity 0–20 along the local axis and size 120–180. Native puffs exist. Retail CG_SmokePuff callers include other triggers such as blood trails.

### Implementation presentation-speaker-origin

[Locate sound emitters on brush models](#scope-presentation-speaker-origin)

- **JK2SP, JK3SP** · implemented · `presentation.speaker-origin.sp.owner1` · `src/game/Entity.cpp:idEntity::UpdateSound`. StartSoundShader and UpdateVisuals update the native emitter with the physics transform. The default transform uses the clip center and honors actor overrides.
- **JK2MP, JK3MP** · implemented · `presentation.speaker-origin.mp.owner2` · `src/game/Entity.cpp:idEntity::UpdateSound`. StartSoundShader and UpdateVisuals update the native emitter with the physics transform. The default transform uses the clip center and honors actor overrides.

### Implementation presentation-speech-event

[Suppress or forward speech events](#scope-presentation-speech-event)

- **JK2SP** · partial · `presentation.speech-event.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::PlayCombatVoice`. Suspicion and push reactions resolve profile cues on SND_CHANNEL_VOICE. JKX checks cinematic state and team debounce before emission. Event range coverage remains open.
- **JK3SP** · partial · `presentation.speech-event.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::PlayCombatVoice`. AI reactions suppress chatter during cameras and reserve team time only after playback. This gate is broader than G_SpeechEvent skipping cinematics.
- **JK3MP** · missing. SetupGameModelMP consumes player and bot slots, not NPC class speech events. The Siege creature spawner is omitted and jkxNPC::UpdateFace rejects MP, so neither the class cue nor a speaking NPC enters the client path.

### Implementation presentation-speech-head-bob

[Move the speaking head while looking](#scope-presentation-speech-head-bob)

- **JK2SP, JK3SP** · missing. jkxNPC::UpdateFace samples voice amplitude for FACE_TALK animation. idAI focus computes eyes and head from the focus point without applying an independent speech-driven angle offset.

### Implementation presentation-step-camera

[Smooth the camera after a stair step](#scope-presentation-step-camera)

- **JK2SP, JK3SP** · implemented · `presentation.step-camera.sp.owner1` · `src/game/Player.cpp:idPlayer::BobCycle`. Move accumulates native step displacement and decays its contribution to viewBob over STEPUP_TIME. This does not claim matching stair collision or identical constants.
- **JK2MP, JK3MP** · implemented · `presentation.step-camera.mp.owner2` · `src/game/Player.cpp:idPlayer::BobCycle`. Move accumulates native step displacement and decays its contribution to viewBob over STEPUP_TIME. This does not claim matching stair collision or identical constants.

### Implementation presentation-stick-sound

[Choose missile attachment sound](#scope-presentation-stick-sound)

- **JK2SP, JK3SP** · missing. The converter binds the stick cue to snd_bounce. DeployedCharge::Collide takes the direct Stick branch and schedules arming without playing that key. The sound alert for AI does not play an attachment cue.

### Implementation presentation-surface-debris

[Emit smoke and debris on component loss](#scope-presentation-surface-debris)

- **JK3MP** · missing. jkxMount::Spawn rejects multiplayer. Detached vehicle component and debris state (62ddccb1a) never reaches a replicated surface-loss event.

### Implementation presentation-tag-placement

[Compose an attachment transform](#scope-presentation-tag-placement)

- **JK2SP, JK3SP** · partial · `presentation.tag-placement.sp.owner1` · `src/game/Entity.cpp:idEntity::GetMasterPosition`. Bound physics evaluates the master animator joint in world space. Tag interpolation and child-local rotation across all converted rigs still require review.
- **JK2MP, JK3MP** · partial · `presentation.tag-placement.mp.owner2` · `src/game/Entity.cpp:idEntity::GetMasterPosition`. Bound physics evaluates the master animator joint in world space. Tag interpolation and child-local rotation across all converted rigs still require review.

### Implementation presentation-talk-indicator

[Time the campaign speaker portrait](#scope-presentation-talk-indicator)

- **JK2SP** · inactive. CG_DrawTalk needs gameNextTextTime strictly later than cg.time. In 85f5846 both future writes at cg_text.cpp:132 and :180 sit inside block comments. OpenJK omits those writes. Both retain only the reset to cg.time in cg_draw.cpp. JKX Portrait is reached from Academy menu pages guarded by GAME_JK3, outside the dormant Outcast HUD condition.

### Implementation presentation-target-beam

[Override authored beam effect endpoints](#scope-presentation-target-beam)

- **JK2SP** · partial · `presentation.target-beam.sp.owner1` · `src/game/jkx/entity/FixedBeam.cpp:jkxFixedBeam::Think`. The fixed_beam converter records a target alias or position. Think traces to the active endpoint, updates SetBeamTarget and can override the native electrical effect endpoint. Only supported beam profiles are imported.
- **JK3SP** · missing. Academy uses ReadAcademyScenery instead of PrepareCampaignRunners. The former accepts fx_runner but omits fx_target_beam, and jkxFixedBeam::Event_Toggle is explicitly Outcast-only.

### Implementation presentation-target-command

[Send a command to the crosshair target](#scope-presentation-target-command)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. Crosshair tracing feeds local feedback. SP campaign input and MP ServerProcessReliableMessage do not submit a tcmd payload pairing a traced client number with a command.

### Implementation presentation-team-orders

[Issue and acknowledge timed team tasks](#scope-presentation-team-orders)

- **JK2MP** · missing. ProcessVoiceChat routes a phrase into ProcessChatMessage. The recipient receives text or audio without an order identity, acceptance deadline or refusal response.

### Implementation presentation-team-overlay

[Show teammate locations and status](#scope-presentation-team-overlay)

- **JK2MP, JK3MP** · partial · `presentation.team-overlay.mp.owner1` · `src/game/jkx/mp/hud/ClassicHud.cpp:jkxClassicMatchHud::DrawMatch`. DrawHUD displays up to five native teammate rows with name, health and armor. Raven location data and row eligibility need comparison.

### Implementation presentation-team-selection

[Select team members and display team identities](#scope-presentation-team-selection)

- **JK2MP, JK3MP** · partial · `presentation.team-selection.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::PublishRetainedPlayers`. PublishRetainedMenu groups players by team and tracks the selected client by identity for stats and team scores. This differs from a persistent order recipient, clan or opponent selection.

### Implementation presentation-third-person-alpha

[Fade a model obstructing the chase view](#scope-presentation-third-person-alpha)

- **JK3MP** · missing. OffsetThirdPersonView traces the chase path and DrawShadow controls view suppression. The visible player model receives no camera-obstruction alpha ramp. Vehicle visibility cannot be checked without an MP mount.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · missing. OffsetThirdPersonView traces the chase path. The local model rendering path does not apply the SP third-person alpha setting or per-shot override to the body.

### Implementation presentation-third-person-camera

[Clip and damp the third-person camera](#scope-presentation-third-person-camera)

- **JK2SP, JK3SP** · partial · `presentation.third-person-camera.sp.owner1` · `src/game/Player.cpp:idPlayer::OffsetThirdPersonView`. CalculateRenderView chooses chase offsets and uses hull traces to clip the eye behind the focus point. Raven target damping and reset rules remain open.
- **JK2MP, JK3MP** · partial · `presentation.third-person-camera.mp.owner2` · `src/game/Player.cpp:idPlayer::OffsetThirdPersonView`. CalculateRenderView chooses chase offsets and uses hull traces to clip the eye behind the focus point. Raven target damping and reset rules remain open.

### Implementation presentation-transient-fade

[Animate transient models and puffs](#scope-presentation-transient-fade)

- **JK2SP, JK3SP** · partial · `presentation.transient-fade.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PlayerRepeater`. Repeater alternate impact requests a BSE shock sprite with a finite size and fade envelope consumed by the client effect update. Moving model fragments and specialized puff trajectories remain separate.
- **JK2MP, JK3MP** · partial · `presentation.transient-fade.mp.owner2` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PlayerRepeater`. Repeater alternate impact requests a BSE shock sprite with a finite size and fade envelope consumed by the client effect update. Moving model fragments and specialized puff trajectories remain separate.

### Implementation presentation-transport-shell

[Pulse an unlit returning player saber](#scope-presentation-transport-shell)

- **JK2SP, JK3SP** · missing. Despite the helper name, RF_PULSATE highlights a living player's unlit returning saber. SaberFlightModel copies the hilt entity and updates its transform. PresentFlyingHilt submits it without the second yellow pulse pass.

Additional variants reviewed against `2909bd671`

- **JK2MP, JK3MP** · missing. WeaponSaber renders the flight model and blade but does not apply the yellow pulse and hilt sprites for the returning saber. Ordinary blade glow is independent.

### Implementation presentation-turret-aim

[Smooth turret orientation on the client](#scope-presentation-turret-aim)

- **JK2MP, JK3MP** · partial · `presentation.turret-aim.mp.owner1` · `src/game/jkx/ai/PortableSentry.cpp:jkxPortableSentry::ReadFromSnapshot`. The portable sentry reads server yaw and pitch and calls ApplyAim for hinge and barrel joints. This is direct pose application, not the retail client creep toward target angles or the full map turret roster.

### Implementation presentation-ui-settings

[Apply staged UI settings](#scope-presentation-ui-settings)

- **JK2MP** · partial · `presentation.ui-settings.mp.native`. DispatchApplicationActions calls UI_SettingsDispatch. Apply uses the owner transaction and restartRenderer refuses a dirty transaction or a missing pending restart. This is native staged settings handling, with no claim for every retail display option or reset.
- **JK3SP** · partial · `presentation.ui-settings.sp.native`. DispatchApplicationActions calls UI_SettingsDispatch. Apply uses the owner transaction and restartRenderer refuses a dirty transaction or a missing pending restart. This is native staged settings handling, with no claim for every retail display option or reset.
- **JK3MP** · partial · `presentation.ui-settings.mp.native`. DispatchApplicationActions calls UI_SettingsDispatch. Apply uses the owner transaction and restartRenderer refuses a dirty transaction or a missing pending restart. This is native staged settings handling, with no claim for every retail display option or reset.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `presentation.ui-settings.sp.native`. DispatchApplicationActions calls UI_SettingsDispatch. Apply uses the owner transaction and restartRenderer refuses a dirty transaction or a missing pending restart. This is native staged settings handling, with no claim for every retail display option or reset.

### Implementation presentation-unavailable-pickup

[Desaturate unusable pickups](#scope-presentation-unavailable-pickup)

- **JK2MP, JK3MP** · missing. jkxArenaPickup rotates its model and selects a pose. InhibitArenaPickup and PickupArenaItem reject disallowed grants but neither feeds a per-viewer greyscale choice into that draw path.

### Implementation presentation-use-hint

[Indicate an available interaction](#scope-presentation-use-hint)

- **JK3SP** · partial · `presentation.use-hint.sp.owner1` · `src/game/Player.cpp:idPlayer::UpdateFocus`. A visible player_use_brush can win a flush world collision check. SetFocus issues showCrossUsable to the cursor. Exact Academy icon gates remain open.

### Implementation presentation-vehicle-brackets

[Mark vehicle targets and lead points](#scope-presentation-vehicle-brackets)

- **JK3MP** · missing. jkxMount::Spawn rejects multiplayer. The HUD has no mounted target trajectory or vehicle aim source for brackets and lead dots.

### Implementation presentation-vehicle-droid

[Place a droid on its vehicle](#scope-presentation-vehicle-droid)

- **JK3MP** · missing. The supported ground mounts only attach the driver. jkxMount has neither a fighter droidunit joint consumer nor a separate droid occupant. Spawn also rejects MP.

Additional variants reviewed against `2909bd671`

- **JK3SP** · missing. The supported ground mounts only attach the driver. jkxMount has neither a fighter droidunit joint consumer nor a separate droid occupant. Spawn also rejects MP.

### Implementation presentation-vehicle-fire

[Select a vehicle muzzle effect](#scope-presentation-vehicle-fire)

- **JK3MP** · missing. jkxMount::Spawn rejects multiplayer. LaunchShot has no replicated vehicle muzzle and weapon-bank selection.

Additional variants reviewed against `2909bd671`

- **JK3SP** · missing. jkxMount::LaunchShot resolves the selected muzzle tag, checks clearance and launches a projectile. It does not choose and emit the mounted weapon muzzle effect. VehicleFlash handles turbo and destruction separately.

### Implementation presentation-vehicle-fx

[Attach exhaust and vehicle damage cues](#scope-presentation-vehicle-fx)

- **JK3SP** · partial · `presentation.vehicle-fx.sp.owner1` · `src/game/jkx/vehicle/Mount.cpp:jkxMount::UpdateExhaust`. Mount Think evaluates engine state, updates a render model at the exhaust bolts and retires it when inactive. Damage and smoke variants remain unverified.
- **JK3MP** · missing. jkxMount::Spawn rejects multiplayer. UpdateExhaust and damage loops cannot receive vehicle speed or damage state over the player snapshots.

### Implementation presentation-vehicle-impact

[Resolve vehicle weapon impact visuals](#scope-presentation-vehicle-impact)

- **JK3SP** · missing. VehicleShot emits damage, splash, velocity and hull data but inherits emplaced_projectile with empty material impact effects. LaunchShot therefore supplies no weapon-specific impact selection to PlayDetonateEffect.
- **JK3MP** · missing. jkxMount::Spawn rejects multiplayer. On-foot impact events do not identify a vehicle weapon or its impact binding.

### Implementation presentation-vehicle-shield

[Gate vehicle shield overlays](#scope-presentation-vehicle-shield)

- **JK3MP** · missing. jkxMount::Spawn rejects multiplayer. The player shield overlay has no per-vehicle shield timer or vehicle surface.

### Implementation presentation-view-border

[Fill the unused viewport border](#scope-presentation-view-border)

- **JK3MP** · missing. Raven CG_DrawActive calls CG_TileClear for exposed viewport edges. Q4 r_screenFraction crops and rescales the world target and PopSceneResolutionScale uncrops it before overlays. No reduced in-window gameplay viewport or border tiling pass is offered.
- **JK3SP** · missing. Raven CG_DrawActive calls CG_TileClear for exposed viewport edges. Q4 r_screenFraction crops and rescales the world target and PopSceneResolutionScale uncrops it before overlays. No reduced in-window gameplay viewport or border tiling pass is offered.
- **JK2MP** · missing. Raven CG_DrawActive calls CG_TileClear for exposed viewport edges. Q4 r_screenFraction crops and rescales the world target and PopSceneResolutionScale uncrops it before overlays. No reduced in-window gameplay viewport or border tiling pass is offered.
- **JK2SP** · missing. Raven CG_DrawActive calls CG_TileClear for exposed viewport edges. Q4 r_screenFraction crops and rescales the world target and PopSceneResolutionScale uncrops it before overlays. No reduced in-window gameplay viewport or border tiling pass is offered.

### Implementation presentation-view-weapon-motion

[Offset the first-person weapon model](#scope-presentation-view-weapon-motion)

- **JK2SP, JK3SP** · partial · `presentation.view-weapon-motion.sp.owner1` · `src/game/Player.cpp:idPlayer::CalculateViewWeaponPos`. CalculateViewModelTransform applies native weapon motion from turning, acceleration and landing. Verify per-weapon overrides and remote clients.
- **JK2MP, JK3MP** · partial · `presentation.view-weapon-motion.mp.owner2` · `src/game/Player.cpp:idPlayer::CalculateViewWeaponPos`. CalculateViewModelTransform applies native weapon motion from turning, acceleration and landing. Verify per-weapon overrides and remote clients.

### Implementation presentation-voice-menu-timeout

[Expire the voice response menu](#scope-presentation-voice-menu-timeout)

- **JK2MP, JK3MP** · missing. UpdateQuickChat sends on release and ProcessVoiceChat throttles the sender. These paths do not open a timed voice-response menu or restore a console offset on timeout.

### Implementation presentation-voice-taunt

[Choose praise and insult voice commands](#scope-presentation-voice-taunt)

- **JK2MP** · missing. VoiceChat sends an explicit phrase index subject to a throttle. ProcessVoiceChat plays the selected declaration without contextual praise, killer or last-victim insult selection.

### Implementation presentation-walker-yaw

[Turn walker legs toward locomotion](#scope-presentation-walker-yaw)

- **JK2SP, JK3SP** · missing. DriveATST steers the entire vehicle and selects locomotion. The player_body yaw correction excludes mounted movement, leaving no independent walker leg swing toward travel.
- **JK2MP** · missing. Retail cg_players selects an AT-ST rig from teamowner and isATST. JK2MP model selection supplies player and bot rigs, with no walker client state or independent rotating legs. jkxMount rejects multiplayer.

### Implementation presentation-weapon-media

[Bind weapon visuals and effect callbacks](#scope-presentation-weapon-media)

- **JK2SP, JK3SP** · partial · `presentation.weapon-media.sp.owner1` · `src/game/Weapon.cpp:rvWeapon::CacheWeapon`. SpawnToPoint and loadout grants call CacheWeapons. Native precaching follows weapon dictionaries and related definitions. Compare per-title effect callbacks separately.
- **JK2MP, JK3MP** · partial · `presentation.weapon-media.mp.owner2` · `src/game/Weapon.cpp:rvWeapon::CacheWeapon`. SpawnToPoint and loadout grants call CacheWeapons. Native precaching follows weapon dictionaries and related definitions. Compare per-title effect callbacks separately.

### Implementation presentation-weapon-pose

[Translate torso frames into weapon poses](#scope-presentation-weapon-pose)

- **JK2SP, JK3SP** · partial · `presentation.weapon-pose.sp.owner1` · `src/game/jkx/weapon/Weapon.cpp:jkxWeapon::PlayShot`. The shared firing path selects fire or altfire on the view weapon independently of the torso. Raise and putaway have their own clips and rvWeapon::Think updates the view model. Retail torso-to-hand frame remapping is absent.
- **JK2MP, JK3MP** · partial · `presentation.weapon-pose.mp.owner2` · `src/game/jkx/weapon/Weapon.cpp:jkxWeapon::PlayShot`. The shared firing path selects fire or altfire on the view weapon independently of the torso. Raise and putaway have their own clips and rvWeapon::Think updates the view model. Retail torso-to-hand frame remapping is absent.

### Implementation presentation-weather-command

[Forward authored weather commands](#scope-presentation-weather-command)

- **JK3MP** · missing. ReadAcademyScenery filters the MP scene to supported actors, brushes, runners and Siege entities. Its FX path accepts a small environment list. No weather zone or world effect command passes through to the MP client.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · missing. The map converter handles sprite weather flags and selected effect runners. Neither dispatches a CS_WORLD_FX-style command stream to the renderer at startup or when a script changes the weather.

### Implementation presentation-world-sound

[Emit sound at a fixed world point](#scope-presentation-world-sound)

- **JK2SP, JK3SP** · partial · `presentation.world-sound.sp.owner1` · `src/game/jkx/weapon/SaberBlade.h:PlayHiltSound`. LooseSaber and WeaponSaber provide the hilt position. A dedicated emitter is placed there, started and freed without stopping playback. This covers fixed hilt sounds, not generic event broadcast selection.
- **JK2MP, JK3MP** · partial · `presentation.world-sound.mp.owner2` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::SentryExplosion`. ClientReceiveEvent supplies an explicit origin and spawn ID. SentryExplosion deduplicates the event and releases a stationary sound emitter after starting the sample (87ca3c616). General channel selection remains separate.

### Implementation presentation-world-speaker

[Randomize speaker retrigger times](#scope-presentation-world-speaker)

- **JK2SP, JK3SP** · partial · `presentation.world-speaker.sp.owner1` · `src/game/Sound.cpp:idSound::Event_Timer`. Native activation schedules wait plus symmetric random variation after DoSound. Q4 gates on positive wait and clamps excessive variance. Raven CG_Speaker uses nonzero clientNum for auto-trigger.
- **JK2MP, JK3MP** · partial · `presentation.world-speaker.mp.owner2` · `src/game/Sound.cpp:idSound::Event_Timer`. Native activation schedules wait plus symmetric random variation after DoSound. Q4 gates on positive wait and clamps excessive variance. Raven CG_Speaker uses nonzero clientNum for auto-trigger.

### Implementation presentation-zoom-command

[Record manual zoom transitions](#scope-presentation-zoom-command)

- **JK2MP** · inactive. 85f5846 CG_ConsoleCommand has neither zoom handler and ui_shared comments out +zoom. CG_InitConsoleCommands advertises zoom separately. GENCMD_ZOOM uses ItemUse_Binoculars and playerState.zoomMode, never CG_ZoomDown_f or CG_ZoomUp_f. JKX UseBinoculars and PresentBinoculars (f18c209da) cover that separate item path. OpenJK has no JK2MP module.

### Implementation presentation-zoom-mask

[Draw active scopes and binocular masks](#scope-presentation-zoom-mask)

- **JK2SP, JK3SP** · partial · `presentation.zoom-mask.sp.owner1` · `src/game/jkx/gamesys/LightAmpGoggles.inl:idPlayerView::DrawGoggles`. PlayerView selects the scope or binocular mask, accounts for aspect and rotates scope scale by optics FOV. Both titles currently use jk2 optics assets. See f18c209da.
- **JK2MP, JK3MP** · partial · `presentation.zoom-mask.mp.owner2` · `src/game/jkx/gamesys/LightAmpGoggles.inl:idPlayerView::DrawGoggles`. PlayerView selects the scope or binocular mask, accounts for aspect and rotates scope scale by optics FOV. Both titles currently use jk2 optics assets. See f18c209da.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review presentation-dials

- **JK2SP** · Match warning and animation timing · missing. DrawHUDJK2 colors the empty ammo number and displays current ticks. The timed low-resource warning and pickup flash envelopes are absent from this path. [Prior evidence](#presentation-dials)
- **JK2MP** · Match warning and animation timing · missing. DrawHUDJK2 colors the empty ammo number and displays current ticks. The timed low-resource warning and pickup flash envelopes are absent from this path. [Prior evidence](../../tools/jkx/jk2mp_crosswalk.txt)
- **JK3SP** · Match warning and animation timing · partial · `src/game/jkx/hud/ClassicHudJK3.cpp:jkxClassicHud::DrawHUDJK3` · `presentation.dials.sp.2`. DrawHUDJK3 uses a 400 ms warning phase, low armor blink and a 200 ms ammo increase flash. Verify all warning producers and retrigger timing. [Prior evidence](jkx-sp-sourcemap.md#academy-graphical-hud)
- **JK3MP** · Match warning and animation timing · partial · `src/game/jkx/hud/ClassicHudJK3.cpp:jkxClassicHud::DrawHUDJK3` · `presentation.dials.mp.2`. DrawHUDJK3 uses a 400 ms warning phase, low armor blink and a 200 ms ammo increase flash. Verify all warning producers and retrigger timing. [Prior evidence](#academy-multiplayer-classic)

### Review presentation-actor-health-bars

- **JK3SP, JK3MP** · Display health for eligible world entities · missing. The Classic player and boss meters consume the player or assigned boss health. Neither the Academy SP entity projection list nor an MP target maxhealth bar is drawn. [Prior evidence](#scope-presentation-actor-health-bars)

### Review presentation-ambient-sets

- **JK2SP** · Update map ambience at the listener · missing. ExportLocalAmbience converts position-based target_speaker sets on the Outcast runner path. It does not select and refresh a global sound set relative to each rendered listener. [Prior evidence](#scope-presentation-ambient-sets)
- **JK3SP, JK3MP** · Update map ambience at the listener · missing. ReadAcademyScenery handles selected effect and brush sounds. Player view audio updates the listener without dispatching a map-wide ambient set at that position. [Prior evidence](#scope-presentation-ambient-sets)

### Review presentation-automap

- **JK3MP** · Gate the live team automap · missing. Classic DrawMatch shows team scores and flag state but has no automap projection or local team, alive and follow visibility gate. [Prior evidence](#scope-presentation-automap)

### Review presentation-boba-dust

- **JK3SP** · Place Boba encounter dust near traced impacts · missing. BobaUpdate requests jet and flamethrower effects. Combat and projectile impacts do not trace nearby surfaces for the additional localized dust bursts. [Prior evidence](#scope-presentation-boba-dust)

### Review presentation-break-effects

- **JK2SP** · Choose break effects by material and size · partial · `src/tools/q3converter/Q3Map.cpp:WriteCollisionMap` · `presentation.break-effects.sp.review1`. WriteCollisionMap distinguishes heavy, glass and thin breakables and emits the corresponding fx_break key. It does not reproduce the full debris material and size matrix. [Prior evidence](#scope-presentation-break-effects)
- **JK3SP, JK3MP** · Choose break effects by material and size · missing. ReadAcademyScenery marks supported breakables breakableNoExplosion. The map writer suppresses the generic heavy explosion rather than choosing an authored material and size effect. [Prior evidence](#scope-presentation-break-effects)

### Review presentation-brush-sound-stage

- **JK2SP, JK3SP** · Select authored brush audio by mover phase · partial · `src/tools/q3converter/Q3Convert.cpp:CollectDoorSounds` · `presentation.brush-sound-stage.sp.review1`. The map converter resolves named door sound sets into open, close, moving and endpoint keys for native mover playback. Supported door stages are covered, with other brush types and fallback banks pending (65078dbaf, eedb5667a). [Prior evidence](#scope-presentation-brush-sound-stage)
- **JK3MP** · Select authored brush audio by mover phase · partial · `src/tools/q3converter/Q3Convert.cpp:CollectDoorSounds` · `presentation.brush-sound-stage.mp.review2`. The map converter resolves named door sound sets into open, close, moving and endpoint keys for native mover playback. Supported door stages are covered, with other brush types and fallback banks pending (65078dbaf, eedb5667a). [Prior evidence](#scope-presentation-brush-sound-stage)

### Review presentation-buffered-announcements

- **JK2MP, JK3MP** · Schedule queued announcer sounds · partial · `src/game/MultiplayerGame.cpp:idMultiplayerGame::PlayAnnouncerSounds` · `presentation.buffered-announcements.mp.review1`. ScheduleAnnouncerSound queues timed cues. PlayAnnouncerSounds checks playback deadlines, override and arena ownership before playing. Raven queue spacing and overflow policy remain unverified. [Prior evidence](#scope-presentation-buffered-announcements)

### Review presentation-campaign-summary

- **JK2SP** · Show mission statistics during campaign loading · missing. Outcast loading uses the native loading screen. The mission summary painter in jkxCampaign::Draw requires GAME_JK3 and cannot show Kyle’s completion statistics. [Prior evidence](#scope-presentation-campaign-summary)

### Review presentation-custom-sound

- **JK2SP** · Resolve character-specific sound names · partial · `src/game/jkx/ai/NPC.cpp:jkxNPC::BindVoiceProfile` · `presentation.custom-sound.sp.review1`. AI spawn calls BindVoiceProfile to map numbered retail actor cues from the selected voice declaration onto Q4 sound keys. Player and uncommon token fallback coverage remains unverified. [Prior evidence](#scope-presentation-custom-sound)
- **JK3SP** · Resolve character-specific sound names · partial · `src/game/jkx/jk3sp/Character.cpp:CharacterSound` · `presentation.custom-sound.sp.review2`. Campaign sound playback calls CharacterSound with the speaker or local character voice profile. A missing remap preserves the original Academy path. NPC-specific token sets require separate comparison. [Prior evidence](#scope-presentation-custom-sound)
- **JK2MP, JK3MP** · Resolve character-specific sound names · partial · `src/tools/q3converter/Q3Convert.cpp:ExportBotVoice` · `presentation.custom-sound.mp.review3`. ExportBotRoster calls ExportBotVoice to resolve model voice directories and fallback samples into per-profile sound keys. Arbitrary MP custom sounds and NPC extensions are not established. [Prior evidence](#scope-presentation-custom-sound)

### Review presentation-cvar-reactions

- **JK2MP** · Refresh client presentation after setting changes · missing. UserInfoChanged reaches UpdateModelSetup, but the JKX route only processes Academy roster models. The Outcast forced model refresh and team overlay setting callbacks are not consumed. [Prior evidence](#scope-presentation-cvar-reactions)
- **JK3MP** · Refresh client presentation after setting changes · partial · `src/game/jkx/mp/Character.inl:jkxMultiplayerPlayer::SetupGameModelMP`. UserInfoChanged reaches SetupGameModelMP to apply validated model and team skin changes. General modified-cvar callback coverage remains unverified (571fe5c9d). Bound through `presentation.cvar-reactions.mp.inline`. [Prior evidence](#scope-presentation-cvar-reactions)
  - JK3MP · direct · different. Raven cg_main.c explicitly checks cg_forceModel and disables teamoverlay. OpenJK cg_cvar.c dispatches modified-cvar callbacks. UserInfoChanged refreshes validated Academy player models without the full callback table.
  - `CG_UpdateCvars → SetupGameModelMP`

### Review presentation-deferred-models

- **JK2MP, JK3MP** · Replace deferred multiplayer client models · missing. UpdateModelSetup skips the Q4 player model chooser for JKX. Outcast keeps its predefined model and Academy applies compatible roster models synchronously. Neither queues replacement based on remaining memory. [Prior evidence](#scope-presentation-deferred-models)

### Review presentation-flag-messages

- **JK2MP, JK3MP** · Announce flag events with team and actor names · partial · `src/game/mp/GameState.cpp:rvCTFGameState::GameStateChanged` · `presentation.flag-messages.mp.review1`. GameStateChanged selects flag drop and return announcements by listener team and updates flag HUD events. The retail text variants with explicit actor and team names remain unverified. [Prior evidence](#scope-presentation-flag-messages)

### Review presentation-gun-camera

- **JK2SP** · Position the locked gun camera · partial · `src/game/jkx/vehicle/Emplaced.cpp:jkxEmplaced::AddDriver` · `presentation.gun-camera.sp.review1`. AddDriver binds the player to the emplaced seat and initializes aim. Native camera offsets follow that mount. Verify the conditional lift and backoff against both gun poses. [Prior evidence](#scope-presentation-gun-camera)
- **JK3SP** · Position the locked gun camera · missing. jkxEmplaced::Spawn removes the gun outside Outcast SP. Ground mount cameras do not implement the Academy locked weapon view or bounceCount exclusion. [Prior evidence](#scope-presentation-gun-camera)

### Review presentation-landing-fx

- **JK3SP, JK3MP** · Emit surface effects on dry hard landings · missing. CrashLand evaluates velocity and water, sound and damage. It does not submit surface-specific dust or impact FX for a dry landing above the retail speed threshold. [Prior evidence](#scope-presentation-landing-fx)

### Review presentation-localized-token

- **JK2MP, JK3MP** · Resolve section-qualified multiplayer strings · partial · `src/game/jkx/mp/hud/ClassicHud.cpp:jkxClassicMatchHud::DrawMatch` · `presentation.localized-token.mp.review1`. DrawMatch translates score, status and countdown keys through common->GetLocalizedString. Converted Q4 keys cover these messages without arbitrary section-plus-name lookup. [Prior evidence](#scope-presentation-localized-token)

### Review presentation-looped-fx-restore

- **JK3SP** · Restore active looping effects by name · partial · `src/game/Effect.cpp:rvEffect::Restore` · `presentation.looped-fx-restore.sp.review1`. rvEffect::Save records loop, effect name, endpoint and client effect reference. Restore resolves the declaration by name and restores the client reference. Verify attachment and repeat phase after reload. [Prior evidence](#scope-presentation-looped-fx-restore)

### Review presentation-model-axis

- **JK2SP, JK3SP** · Scale each rendered model axis independently · partial · `src/tools/q3converter/Q3Convert.cpp:ReadPlacedModel` · `presentation.model-axis.sp.review1`. ReadPlacedModel parses per-axis or uniform scale for supported scenery. Conversion applies it to model vertices. This leaves dynamic per-axis changes and collision-independent runtime scaling unverified. [Prior evidence](#scope-presentation-model-axis)
- **JK3MP** · Scale each rendered model axis independently · partial · `src/tools/q3converter/Q3Convert.cpp:ReadPlacedModel` · `presentation.model-axis.mp.review2`. ReadPlacedModel parses per-axis or uniform scale for supported scenery. Conversion applies it to model vertices. This leaves dynamic per-axis changes and collision-independent runtime scaling unverified. [Prior evidence](#scope-presentation-model-axis)
- **JK2MP** · missing. JK2MP ReadMultiplayerArena bypasses PrepareCampaignRunners and Academy scenery model placement. Arena item conversion copies angle and position, not modelscale_vec. The native transform never sees that authored nonuniform scale. [Prior evidence](#scope-presentation-model-axis)

### Review presentation-mover-view

- **JK2SP, JK3SP** · Offset rendered origins for platform travel · partial · `src/game/Player.cpp:idPlayer::CanInterpolatePresentationView` · `presentation.mover-view.sp.review1`. CanInterpolatePresentationView checks the ground, bound or vehicle carrier and stays on its clock when it cannot interpolate. Q4 handles displacement through SetPushed. Verify render offsets across mover switches (cf941f179). [Prior evidence](#scope-presentation-mover-view)
- **JK2MP, JK3MP** · Offset rendered origins for platform travel · partial · `src/game/Player.cpp:idPlayer::CanInterpolatePresentationView` · `presentation.mover-view.mp.review2`. CanInterpolatePresentationView checks the ground, bound or vehicle carrier and stays on its clock when it cannot interpolate. Q4 handles displacement through SetPushed. Verify render offsets across mover switches (cf941f179). [Prior evidence](#scope-presentation-mover-view)

### Review presentation-moving-loops

- **JK2SP** · Start and clear class-specific movement sounds · partial · `src/game/jkx/ai/MouseDroid.cpp:jkxMouseDroid::Think` · `presentation.moving-loops.sp.review1`. MouseDroid::Think starts snd_motor on commanded movement and stops the body channel on rest. Other droid and flight loop policies require separate checks. [Prior evidence](#scope-presentation-moving-loops)
- **JK3SP** · Start and clear class-specific movement sounds · partial · `src/game/jkx/jk3sp/ai/RocketTrooper.inl:jkxStormtrooper::FlyStartJK3`. FlyStartJK3 starts the body jet loop and FlyStopJK3 releases flight sound with the movement state. This covers rocket flight, not the full retail class and velocity switch. Bound through `presentation.moving-loops.sp.inline`. [Prior evidence](#scope-presentation-moving-loops)
  - JK3SP · split · different. The flight pair starts and stops the body loop on state changes. Raven polls movement and class, including other actors. The OpenJK default arm adds no such actor to JKX.
  - `G_CheckMovingLoopingSounds → FlyStartJK3, FlyStopJK3`
- **JK3MP** · missing. The player_academy_mp and roster bot paths expose player motion. ReadAcademyScenery (09d498f34) does not spawn the Siege creature or flying NPC classes that select the dedicated loop by motion. [Prior evidence](#scope-presentation-moving-loops)

### Review presentation-npc-death-effects

- **JK2SP** · Place mechanical destruction effects by NPC class · partial · `src/game/jkx/ai/MouseDroid.cpp:jkxMouseDroid::OnDeath` · `presentation.npc-death-effects.sp.review1`. Mouse droid death plays fx_death at the Q4 actor origin plus four and disables collision. Probe, Sentry and Interrogator have separate OnDeath handlers. Verify offset equivalence with Raven model origins. [Prior evidence](#scope-presentation-npc-death-effects)
- **JK3SP** · missing. jkxImperialProbe::Spawn removes Academy and MP probes before any death callback. Outcast mechanical destruction and common character death are distinct from the Academy class-selected FX branch. [Prior evidence](#scope-presentation-npc-death-effects)
- **JK3MP** · missing. jkxImperialProbe::Spawn removes Academy and MP probes before any death callback. Outcast mechanical destruction and common character death are distinct from the Academy class-selected FX branch. [Prior evidence](#scope-presentation-npc-death-effects)

### Review presentation-proportional-text

- **JK2SP** · partial. `presentation.proportional-text.sp.boundary`. JK2 ClassicSelection publishes localized selector_weapon_name. remastered_objectives.rui binds selector-weapon-name in lowpixel with explicit line height and nowrap. The retained layout paints the label without Raven proportional glyph metrics and style flags. [Prior evidence](#scope-presentation-proportional-text)
- **JK2MP, JK3MP** · Align and style proportional text · partial · `src/game/jkx/mp/hud/ClassicHud.cpp:jkxClassicMatchHud::Text` · `presentation.proportional-text.mp.review1`. Classic selectors and match text use BuildHudText glyph extents, center or right alignment, aspect correction, scale and a shadow pass. The full Raven font and style set is not reproduced. [Prior evidence](#scope-presentation-proportional-text)
- **JK3SP** · Align and style proportional text · partial · `src/game/jkx/mp/hud/ClassicHud.cpp:jkxClassicMatchHud::Text` · `presentation.proportional-text.sp.review2`. Classic selectors and match text use BuildHudText glyph extents, center or right alignment, aspect correction, scale and a shadow pass. The full Raven font and style set is not reproduced. [Prior evidence](#scope-presentation-proportional-text)

### Review presentation-range-fog

- **JK3SP** · Adjust and release fog range while zooming · missing. GetPresentationFov interpolates scope changes and the player draws the zoom mask. Neither the zoom entry nor exit sets or clears a renderer range fog override. [Prior evidence](#scope-presentation-range-fog)

### Review presentation-remote-weapon-binding

- **JK2MP, JK3MP** · Refresh multiplayer character weapon attachments · partial · `src/game/Player.cpp:idPlayer::ReadFromSnapshot` · `presentation.remote-weapon-binding.mp.review1`. ReadFromSnapshot compares weapon view and world spawn IDs, invalidates a changed weapon and restores valid models on the player instance. Follow, death and thrown hilt exceptions need separate comparison. [Prior evidence](#scope-presentation-remote-weapon-binding)

### Review presentation-screen-effects

- **JK2MP, JK3MP** · Update view shake and music modulation before rendering · partial · `src/game/PlayerView.cpp:idPlayerView::CalculateShake` · `presentation.screen-effects.mp.review1`. ShakeOffsets obtains audio-driven angular shake from CalculateShake. The MP view path has no matching ordered music modulation step after shake. [Prior evidence](#scope-presentation-screen-effects)

### Review presentation-selector-restore

- **JK2SP, JK3SP** · Restore the selected power and inventory slot · missing. CycleJK2ForceSelection writes selectedForcePower as a cvar. Player initialization clears classicSelector and save restoration does not restore the pair of saved Force and inventory selections. [Prior evidence](#scope-presentation-selector-restore)

### Review presentation-sky-portal

- **JK3SP, JK3MP** · Build a separate view from the sky portal configuration · missing. ExportSkyMaterial emits a skybox texture stage. CalculateRenderView does not derive a separate portal scene from the retail alternate origin and portal configuration. [Prior evidence](#scope-presentation-sky-portal)

### Review presentation-slow-death

- **JK2SP, JK3SP** · Select encounter slow motion and duration · missing. The player death view selects camera position and damage feedback. Force and weapon wheel time scaling do not start a timed Matrix shot on falling deaths or Jedi encounters. [Prior evidence](#scope-presentation-slow-death)

### Review presentation-sound-tracking

- **JK2MP, JK3MP** · Track and mute networked sounds on moving actors · partial · `src/game/Entity.cpp:idEntity::UpdateSound` · `presentation.sound-tracking.mp.review1`. idEntity::UpdateSound follows physics position, transform and velocity on the allocated emitter. StopSound mutes channels separately. This does not establish indexed tracker reassignment or local listener substitution. [Prior evidence](#scope-presentation-sound-tracking)

### Review presentation-speed-smoothing

- **JK2SP, JK3SP** · Start camera smoothing on Force Speed activation · missing. ForceSpeed spends energy, records the active deadline and plays a cue. CalculateRenderView uses ordinary interpolation without starting a one-shot speed camera smoothing window. [Prior evidence](#scope-presentation-speed-smoothing)

### Review presentation-state-transition

- **JK2SP, JK3SP** · Reset view interpolation and order player feedback · partial · `src/game/Player.cpp:idPlayer::Teleport` · `presentation.state-transition.sp.review1`. Teleport clears velocity and resets the view and smoothing at relocation. SP damage and pickup feedback arrive separately rather than through an ordered old/new player state transition. [Prior evidence](#scope-presentation-state-transition)
- **JK2MP, JK3MP** · Reset view interpolation and order player feedback · partial · `src/game/Player.cpp:idPlayer::ReadFromSnapshot` · `presentation.state-transition.mp.review2`. ReadFromSnapshot resets smoothing when the spectator target changes and reconciles weapons and death state. Restart and local sound ordering relative to a new spawn still need review. [Prior evidence](#scope-presentation-state-transition)

### Review presentation-static-visibility

- **JK3MP** · partial. `presentation.static-visibility.mp.boundary`. idEntity::Present submits the static entity. AddAreaEntityRefs calls CullEntityByPortals on its reference bounds against native portal planes. This supplies area and frustum rejection without Raven radius-adjusted range checks. [Prior evidence](#scope-presentation-static-visibility)
- **JK3SP** · partial. `presentation.static-visibility.sp.boundary`. idEntity::Present submits the static entity. AddAreaEntityRefs calls CullEntityByPortals on its reference bounds against native portal planes. This supplies area and frustum rejection without Raven radius-adjusted range checks. [Prior evidence](#scope-presentation-static-visibility)

### Review presentation-view-selection

- **JK2SP, JK3SP** · Choose the active viewpoint and FOV · partial · `src/game/Player.cpp:idPlayer::CalculateRenderView` · `presentation.view-selection.sp.review1`. CalculateRenderView selects private and cinematic cameras, vehicle, chase and first-person poses before deriving the presentation FOV. SP remote player and scripted override precedence remains unverified. [Prior evidence](#scope-presentation-view-selection)
- **JK2MP, JK3MP** · Choose the active viewpoint and FOV · partial · `src/game/Player.cpp:idPlayer::CalculateRenderView` · `presentation.view-selection.mp.review2`. CalculateRenderView selects the local or followed perspective and uses presentation FOV. Native spectator and match transitions still need comparison against the early MP intermission return. [Prior evidence](#scope-presentation-view-selection)

### Review presentation-voice-chat-buffer

- **JK2MP** · Throttle queued voice chat playback · missing. VoiceChat throttles the sender for one second. ProcessVoiceChat immediately plays or routes each accepted cue with chat. It does not dequeue received speech on a playback deadline. [Prior evidence](#scope-presentation-voice-chat-buffer)

### Review presentation-muzzle-charge

- **JK2SP, JK3SP** · Display charging at the weapon muzzle · partial · `src/game/jkx/weapon/WeaponPresentation.cpp:jkxWeaponPresentation::PresentCharge` · `presentation.muzzle-charge.sp.review1`. rvWeapon::PresentCharge selects a view or world muzzle joint and falls back to the world model front extent. PresentCharge applies weapon-specific visual feedback. Full clip and remote muzzle coverage remains unverified. [Prior evidence](#reverse-presentation-muzzle-charge)
- **JK2MP, JK3MP** · Display charging at the weapon muzzle · partial · `src/game/jkx/weapon/WeaponPresentation.cpp:jkxWeaponPresentation::PresentCharge` · `presentation.muzzle-charge.mp.review2`. rvWeapon::PresentCharge selects a view or world muzzle joint and falls back to the world model front extent. PresentCharge applies weapon-specific visual feedback. Full clip and remote muzzle coverage remains unverified. [Prior evidence](#reverse-presentation-muzzle-charge)

### Review presentation-emplaced-health

- **JK2SP** · Draw mounted gun health · partial · `src/game/jkx/jk2/hud/ClassicHudJK2.cpp:jkxClassicHud::DrawClassicEmplaced` · `presentation.emplaced-health.sp.review1`. DrawHUD calls DrawClassicEmplaced for the stationary seat. It chooses the damageable gun health or the player health fallback. Authored maximum and damage updates require verification. [Prior evidence](#reverse-presentation-emplaced-health)
- **JK3MP** · missing. jkxEmplaced::Spawn (7c0f2a830) removes non-Outcast SP or network placements before health publication. Neither the Academy gun nor the E-Web supplies the mounted health data for Classic. [Prior evidence](#reverse-presentation-emplaced-health)
- **JK3SP** · missing. jkxEmplaced::Spawn (7c0f2a830) removes non-Outcast SP or network placements before health publication. Neither the Academy gun nor the E-Web supplies the mounted health data for Classic. [Prior evidence](#reverse-presentation-emplaced-health)

### Review presentation-inventory-command

- **JK2SP** · Cycle usable campaign inventory · missing. InventoryCommand returns for a campaign title other than GAME_JK3. The Outcast first-press display and usable inventory cycling do not run. [Prior evidence](#reverse-presentation-inventory-command)
- **JK3SP** · Cycle usable campaign inventory · partial · `src/game/jkx/hud/ClassicHudJK3.cpp:jkxClassicHud::InventoryCommand` · `presentation.inventory-command.sp.review1`. InventoryCommand cycles both directions, tests HasItem and times the strip outside cinematic and datapad modes. The converted item table covers only supported equipment. [Prior evidence](#reverse-presentation-inventory-command)

### Review presentation-objective-notice

- **JK2SP** · Flash the objective update indicator · partial · `src/game/jkx/jk2/hud/ClassicHudJK2.cpp:jkxClassicHud::DrawHUDJK2` · `presentation.objective-notice.sp.review1`. Objective changes arm a pending message. UpdateObjectiveNotice suspends it during private views and schedules the Classic close event. DrawHUDJK2 pulses the icon on 600 ms intervals. Verify sound and display restart ordering (37369158b). [Prior evidence](#reverse-presentation-objective-notice)
- **JK3SP** · Flash the objective update indicator · partial · `src/game/jkx/hud/ClassicHud.cpp:jkxClassicHud::DrawClassicHud` · `presentation.objective-notice.sp.review2`. UpdateObjectiveNotice schedules a Classic close event outside camera takeover. DrawClassicHud publishes mission_notice_jk3 to the objective GUI. The authored flashing cadence needs separate GUI verification (37369158b). [Prior evidence](#reverse-presentation-objective-notice)

### Review presentation-selector-timing

- **JK2SP** · Animate selection changes and expiration · partial · `src/game/jkx/jk2/hud/ClassicHudJK2.cpp:DrawClassicSelector` · `presentation.selector-timing.sp.review1`. DrawHUDJK2 routes weapon and Force deadlines through DrawClassicSelector. Its opening and closing travel lasts 130 ms. Inventory arbitration is separate in MP and absent from the SP strip. [Prior evidence](#reverse-presentation-selector-timing)
- **JK2MP** · Animate selection changes and expiration · partial · `src/game/jkx/jk2/hud/ClassicHudJK2.cpp:DrawClassicSelector` · `presentation.selector-timing.mp.review2`. DrawHUDJK2 routes weapon and Force deadlines through DrawClassicSelector. Its opening and closing travel lasts 130 ms. Inventory arbitration is separate in MP and absent from the SP strip. [Prior evidence](#reverse-presentation-selector-timing)
- **JK3SP** · Animate selection changes and expiration · partial · `src/game/jkx/hud/ClassicHudJK3.cpp:DrawSelection` · `presentation.selector-timing.sp.review3`. DrawHUDJK3 calls DrawSelection to compare weapon, holdable and Force expiry times and suppress expired strips. Verify input overlap and priority when deadlines tie. [Prior evidence](#reverse-presentation-selector-timing)
- **JK3MP** · Animate selection changes and expiration · partial · `src/game/jkx/hud/ClassicHudJK3.cpp:DrawSelection` · `presentation.selector-timing.mp.review4`. DrawHUDJK3 calls DrawSelection to compare weapon, holdable and Force expiry times and suppress expired strips. Verify input overlap and priority when deadlines tie. [Prior evidence](#reverse-presentation-selector-timing)

### Review presentation-shield-impact

- **JK2SP, JK3SP** · Show shield impacts after absorption · partial · `src/game/jkx/gamesys/ShieldImpact.inl:idPlayerView::AddShieldHit` · `presentation.shield-impact.sp.review1`. Damage queues an absorbed hit at the contacted or nearest joint. PresentShieldShell tracks two joint-relative hits for 500 ms. Other actors and retail shader timing are not covered. [Prior evidence](#reverse-presentation-shield-impact)
- **JK2MP, JK3MP** · Show shield impacts after absorption · missing. Damage gates AddShieldHit on IsJK2ForceWorld, which excludes MP. Armor loss remains visible on the meter without the directional impact duration on the remote model. [Prior evidence](#reverse-presentation-shield-impact)

### Review presentation-vehicle-gauges

- **JK2SP** · Show vehicle condition and available resources · partial · `src/game/jkx/hud/ClassicHudJK3.cpp:jkxClassicHud::DrawVehicleHud` · `presentation.vehicle-gauges.sp.review1`. DrawHUD dispatches mounted players to DrawVehicleHud. Outcast uses combined player and walker health against their combined maxima. Verify legacy damage updates separately. [Prior evidence](#reverse-presentation-vehicle-gauges)
- **JK3SP** · Show vehicle condition and available resources · partial · `src/game/jkx/hud/ClassicHudJK3.cpp:jkxClassicHud::DrawVehicleHud` · `presentation.vehicle-gauges.sp.review1`. DrawHUD routes mounts to a legacy health display or Academy health, speed, turbo and primary ammunition ticks. Fighter shield gauges and unsupported equipment remain outside this path. [Prior evidence](#reverse-presentation-vehicle-gauges)
- **JK3MP** · missing. jkxMount::Spawn rejects multiplayer. DrawVehicleHud has no mounted driver or authoritative vehicle resources and linked weapons. [Prior evidence](#reverse-presentation-vehicle-gauges)

### Review presentation-weapon-discharge

- **JK2SP, JK3SP** · Play discharge audio and muzzle flash · partial · `src/game/jkx/weapon/WeaponPresentation.cpp:jkxWeaponPresentation::Fired` · `presentation.weapon-discharge.sp.review1`. rvWeapon invokes Fired for shared non-saber discharges. It chooses alternate or fallback audio and FX, suppresses baton muzzle effects and updates light. Full per-weapon sound variation and exceptions remain unverified. [Prior evidence](#reverse-presentation-weapon-discharge)
- **JK2MP, JK3MP** · Play discharge audio and muzzle flash · partial · `src/game/jkx/weapon/WeaponPresentation.cpp:jkxWeaponPresentation::Fired` · `presentation.weapon-discharge.mp.review2`. rvWeapon invokes Fired for shared non-saber discharges. It chooses alternate or fallback audio and FX, suppresses baton muzzle effects and updates light. Full per-weapon sound variation and exceptions remain unverified. [Prior evidence](#reverse-presentation-weapon-discharge)

## Weapon presentation fingerprint review

2026-12-18, source review across both titles and modes. In `684836edd`, held third-person blades bind the clipped segment to the rendered hilt or hand. The scene preparation pass updates the display after interpolation. Contact, trail sampling, liquid tests and equipment decisions stay on the simulation tick. The free tip gradient (`f0e16156d`) and extension-dependent pulse (`f396a8b63`) affect the displayed beam, halo and light. Clear drops the binding. These changes do not add combat reach.

In `c49e4e335`, the Bryar material export selects brightness through parm6. The projectile presentation path boosts the first three blaster layers only with HDR bloom. Charge layers, flight, impacts, mounted firing and prediction retain their previous owners. These are JKX rendering enhancements. This review adds no gameplay verification or retail coverage.

### Actor foot command delivery

The former player-only hook now runs at the common actor command boundary. Left, right and heavy cues pass through the native virtual FootStep call, preserving AI script callbacks. The current material, fluid and skeletal checks run once for matching full-body commands. Outcast MP traces along the torso. Academy SP follows the animated leg, using the talus offset where available, while MP traces downward. The MD5 rig lacks the original foot bolt orientation. Noise alerts remain movement-driven. Material groups and effects still differ from retail. No emitted sound is inferred solely from conversion.

### Actor presentation lifetime

Outcast and Academy SP CG_Player read the game NPC's clientInfo. jkxNPC::Spawn (483f82373) seeds the available part animations. Native idActor, idAnimator and idEntity destruction stop sound, release joint and render resources, and detach client objects. The two SP outcomes concern lifetime only. Per-model dependencies are reviewed separately.

JK2MP CG_KillCEntityInstances deliberately keeps client entities. LocalMapRestart calls PrepareForRestart, MapClear(false) and player restart. Snapshot unstaling is separate. Academy's kg2 and limb/body queue restoration also require replicated NPC and dismemberment state.

In both MP variants ReadFromSnapshot compares the weapon's view and world spawn IDs per player. Compatible rig changes preserve hand binding and the BOTH_RUN2 clock across owner, server and remote observations (4510c53e4 and 22f2707c7). Spectating does not copy an observer's weapon to the followed player. PresentNetworkFlight hides the hand hilt for flight, and ClearThrow restores it (802191c94). The limb-loss exception remains open. Academy NPCs require server spawn and per-entity replicated model and attachment identity. Horde replicas, item seekers and player-slot bots do not supply that path.

The staged F3A2A1E06E3E module matched both build outputs. Both titles completed nested receiver save and restore, including two callers on the same player and repeat use. Yavin1b's Howler sequence reached zero remaining. Jan cleared the living target, retained 1618 ms on the next enemy check and fired after reacquisition. Five Academy Kyle encounters spawned successfully but selected no grabs. This run supplies no live evidence for mid-grab restoration.

### Deferred remote appearance

CG_ActualLoadDeferredPlayers in 85f5846 and d71d53e replaces queued client appearances. Outcast keeps the placeholder below four million hunk bytes. Academy has no such limit and bypasses Siege. JKX preserves the live remote character when a replacement is cold and compatible. The local scoreboard queues work after ten visible frames. A new prediction frame rechecks the latest userinfo. This avoids drawing-time replacement and keeps server and local choices immediate.

Two isolated clients on Pit MP and FFA2 with DLL B16479729ABD saw one deferred slot 1 and one drain each, via loaddeferred and scoreboard respectively. Morgan retained the 40560 ms clip clock and Tavion retained 53312 ms, each with six restored blends and a hand bind. The server and local owner never deferred. The initial Q4 body, bots and re-entry bind synchronously. Q4 lacks the Outcast hunk pool and JKX has no Raven server loaddefered command. Keep those differences open.

### Model-specific Academy frame sounds

Academy G_ParseAnimationEvtFile registers extra model events. CG_PlayerAnimEvents compares modelOnly to the actor type. The native converter therefore separates the Tusken and sniper declarations while keeping the same rig. The Reborn victory gesture and Tusken taunt do not propagate to unrelated actors. Trooper deaths replace 29 generic impacts and add 12 clanks. The hand-loss cue names absent samples and produces a diagnostic without substitution.

Fresh player, duelist and Yavin1b cast conversion passed the character inventory over 114 roles and 55 meshes. BOTH_DEATH13 plays on frames 13, 18, 34, 50 and 51. The initial assertion read declaration order before checking how AddFrameCommand groups playback by frame. Stable frame ordering preserves same-frame precedence. No audio listening claim.

### Remote actor visibility

Raven CG_ResetPlayerEntity restores a player returning to view. Academy resets the saber trail times and suppresses a spurious ignition. Outcast refreshes the weapon. In JKX, game snapshot loss calls ClientStale and skips subsequent client prediction. Native Hide clears the weapon world model but cannot see the independent blade and offhand effects added by b7a44998d. The MP player now retires those effects, flight and held sounds, and the Lightning light before native cleanup. The saber retains its equipment, extension and flight. The deterministic check covers duplicate notifications, primary and secondary blades and render handle zero. Teleport interpolation, limb restoration, NPC replicas and corpse transfer remain separate checks.

The reconnect run on 871DE19330BA returned with health 100, Speed cleared and the standing and crouched views at 60 and 36. Academy contact produced seven distinct held frames, visible arcs and 23 pulses on both clients. These checks cover restored play. Individual offscreen hilt removal remains fixture evidence.

### Campaign animation dependencies

The Academy actor voice plan includes Kyle and boss Kyle from 3ad671f9e. Its weapon check is unchanged. The player animation state consumes [campaign casting holds](jkx-force-source-inventory.md#campaign-lightning-channels). The 5e5791849 campaign switch retained independent actors and both Pit inventories. Outcast MP rejoined at health 100 with Speed cleared and the largest measured player baseline at 3084 of 4096 bits. The two unchanged console command bodies acquired template references during reindexing. No input policy changed.

### Academy victory impacts

The generic humanoid bank has 312 SOUNDCHAN records. Of these, 78 fixed samples and 45 actor-relative voices were already handled. BOTH_VICTORY_STAFF and BOTH_VICTORY_STRONG use a fixed CHAN_WEAPON impact at offsets 31 and 14. They now dispatch on upper frames 32 and 15 through the weapon emitter, with no contact or damage implied. The assignments retain prior frame-command ordinals.

OpenJK NPC_stats.cpp distinguishes 145 saberhup and 30 spin events from fixed samples, unlike the d71d53e source copy. The initial review assigned nine catches and three Tusken swings to gameplay. The [pose review](#academy-saber-frame-sounds) corrects the catch assignment. The initial check did not establish exact swing timing, automatic taunt selection or blade effect placement.

### Cross-title client reset

CG_GameStateReceived sets the selection to FP_HEAL, index zero in the local showPowers array in both SP releases and OpenJK. That index means Heal in Outcast and Absorb in Academy. JKX preserves explicit valid bindings and saved campaign selections from 49945b075. It now resolves an invalid power for display and save against the receiving actor without changing userinfo. Campaign startup and teardown own map media. idPlayer::Init clears the selector clocks, inventory cursor and current weapon before granting the new loadout.

On 474FF51E42E3 the first transition fixture cycled before its script granted items. Waiting for the grant before issuing input reproduced an active Pull selection, inventory item 4, both HUD clocks and two indefinite holds. Invalid input resolved to Absorb on Yavin1b. Pit arrived with the saber, both clocks and holds zero and Heal selected while the console retained Sight. Pit2 kept a valid Push binding. Both selector save/load cases passed independently.

The first impact inventory missed duelist_reborn_new_model because character-bindings imports shared gait clips only. Running duelist-profiles after refreshing the six families and campaign casts brought all 114 roles, 55 meshes and 1448 compatible clips through the character fixture.

### Multiplayer client reset

Both CG_KillCEntityInstances implementations keep client models across a map restart and clear transient state. LocalMapRestart calls PrepareForRestart, MapClear(false) and Restart. Weapon instances are released through Spectate and Init forces UpdateModelSetup. SetupGameModelMP clears queued work before selecting current userinfo. Disconnect deletes the old generation, releases per-instance animation channels and clears voice state. Shared renderer assets remain reusable. Outcast's third-person cvar reset is intentionally left to the Q4 user setting.

On 474FF51E42E3 the server, returning client and continuously connected observer agreed on slot 2 before and after reconnect. Outcast changed Tavion to Morgan with 73 joints. Academy changed Alora to Tavion with 54 joints. The model and death voice changed together on all peers. Both runs restored 100 health, cleared Speed and released standing and crouched cameras at 60 and 36. Same-map restart during flight remains source-only.

### Saved campaign cursors

This supersedes the earlier missing assessment for presentation.selector-restore. In 85f5846 and d71d53e the save writers append FPSL and IVSL. The readers arm a one-time application on CG_GameStateReceived. OpenJK 260c59c2 uses its chunk helper for the same pair. In 49945b075 the two campaign selectors moved into the player's saved dictionary. SaveGame writes them before serializing player state. InitFromSaveGame restores the selected item and validates the power after restoring references. Explicit later console commands still win. The archived cvar itself and the selector display deadlines are independent.

On 474FF51E42E3 jkx_selector_restore.py loaded Pull over a changed Speed default on Pit and Yavin1b. Cycling then selected Mind Trick. Academy restored item 4 and cycled to item 3. Outcast retained slot zero. Both responded to a subsequent explicit Heal selection. Cross-title rejection is covered in [client reset](#cross-title-client-reset).

### Deferred Academy bodies and frame voices

CG_SetDeferredClientInfo keeps a donor body separate from the client's sabers. JKX keeps the prior compatible body, with [BindPlayerSabers](../../src/game/jkx/jk3mp/SaberLoadout.inl "BindPlayerSabers") applying admitted equipment independently. The initial spectator shell can have Kyle's default hilt before userinfo. The FFA2 appearance fixture requires the admitted green and purple pair before swapping to Tavion and rejects a pending staff taking effect during the same life.

In Academy MP ParseAnimationEvtBlock writes a zero handle for both ranged and fixed star-prefixed samples. CG_PlayerAnimEventDo accepts only positive handles. This holds in Raven d71d53e and OpenJK. All 45 such commands on eight humanoid clips inherited by MP bodies reach a campaign-only [PlayAnimationVoice](../../src/game/jkx/jk3sp/Character.cpp "PlayAnimationVoice") gate before any random draw. No multiplayer fallback voice should be synthesized.

D9F883FB04F777185E24A06110C9C3C6B3873ECD549BB13E81AF852A1E453F19 passed FFA2 with two clients. Server, owner and observer retained the green and purple pair with six blends and the hand binding across the body change. The first run rejected the pre-admission shell. The amended check permits only the known bootstrap state before admission and still rejects any additional binding. FFA Raven passed fresh fast stance and both team skins. The same build passed Yavin1b grapple reloads with pitch 0 and yaw 90.14 unchanged under attack, jump, turning and weapon selection for both moves.

### Bolted cinematic staff event

Academy d71d53e8 and OpenJK CG_PlayerAnimEventDo interpret the special scepter event's probability column as the loop lifetime in milliseconds. [BindScepterBeam](../../src/tools/q3converter/Q3Academy.cpp "BindScepterBeam") reads the authored upper event on BOTH_CIN_15, offset three, and emits a native frame-four command. The beam line follows the GLM socket with the FX axis swap. Script audio and autonomous Jedi damage retain their own owners.

[Event_ScepterBeam](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_ScepterBeam") checks the active torso clip and the owned attachment. A pending stop rejects double dispatch from synchronized channels. The flagged SP_NPC_Tavion_New appearance alone inherits the socket and beam. The native cast refresh verifies actor identities before replacing that one role, without touching brushes, lights, animation clocks or other maps.

### Campaign staff event qualification

On staged Release 14E29DC041A0 the native refresh verified 24 source bindings. The only map byte change was the eight-character suffix on spawner 237. Both scenery fixtures passed. In jkx_yavin_exit --mode outro, BOTH_CIN_15 started at 44224 ms and exactly one 22500 ms loop was requested at 44368 ms on the equipped actor. The full 22-shot sequence and Academy1 continuation passed. The --mode skip run invoked the authored skip while the effect was active and completed the transition. These observations establish event and transition timing. They do not measure pixel alignment or prove the last particle's exact expiration.

### Animation waveform import

A Yavin1b run reported a rejected anim_player_roll1 sample. Four of 2,941 installed WAVs used mono unsigned 8-bit PCM. The same roll waveform appeared in both titles. Two short samples occurred in the interrogator and Academy saber exports. The SDK sound loader requires 16-bit PCM. [WriteRetailWave](../../src/tools/q3converter/Q3Convert.cpp "WriteRetailWave") dispatches by the WAV header and uses the existing bounded native expansion. PCM16 passes through unchanged. The staging migration checks the original hashes and applicable ownership receipts. Python validates the converted sample counts and publishes native output without rewriting audio.

Release 883E0C3E9550 passed the native signed sample, odd data padding, unchanged PCM16 metadata and truncated input checks in both namespaces. The refresh replaced four known hashes. A second inventory found all 2,941 installed WAV headers at 16 bits. Neither the Academy landing roll nor the Kejim Jan follow-target log contains the earlier PCM rejection. This was a muted check.

### Listen host deferred models

In both g_bot.c Svcmd_AddBot_f paths (85f5846 and d71d53e, retained by OpenJK), a named request with bots enabled after 1,000 ms on a local server sends loaddefered even if the request fails. Auto-population and dedicated servers do not. Cmd_AddBot_f now asks the listen host to send a zero-payload, non-replayed player event. Existing event numbers and snapshot fields stay intact. The listening player already binds immediately. Peers use their existing deferred-load queue.

The policy fixture covers the time boundary, host type, bot enablement and absent names. The listen-defer fixture changes the human owner's model first and waits for a remote deferral before requesting a bot, without pressing Tab.

Staged 925945C47436 passed listen-defer in both titles after the host fixture moved its extra match rules out of the truncated startup command list. The human host changed immediately. On Imperial Labs the observer drained Morgan once with three restored blends at 7040 ms. On FFA2 the observer drained Tavion once with four blends at 10800 ms. Voice, joints and hand attachment matched with no scoreboard input. Together with the earlier explicit command and scoreboard runs, this resolves Academy deferred replacement. Outcast's trap_MemoryRemaining < 4000000 remains specific to the original hunk allocator.

### Outcast liquid steps

85f5846 PM_Footsteps advances a separate byte cycle using movement commands after restrictions. Release below five units per second resets it, coasting and airborne movement pause it. Feet and waist crossings at 64 and 192 select EV_FOOTSPLASH and EV_SWIM, both using the same four retail samples. JKX advances this on the server and broadcasts through the native body channel. The dry foot frames and Q4 view bob remain independent. Academy has its own water banks and rates. Native water transitions and bot hearing are separate decisions.

The foundation export includes jk2-mp-splashes. Existing installations can request only this bank with refresh_walk_ik.py --mp-splashes. The native fixture checks both crossings, dry advancement, wrap, coasting, release and airborne suppression.

Staged 78AEC7313D2A passed the crossing fixture. The native refresh installed and verified all four WAVs and the shader. No live water crossing is claimed.

### Academy saber frame sounds

In d71d53e, SP PM_SetSaberMove (bg_pmove.cpp 9499) can sound at attack start independently of the animation event. The SP and MP CG_PlayerAnimEventDo paths (cg_players.cpp 965 and cg_players.c 2288) use the authored channel. OpenJK later replaces swing and spin events with hilt-aware choices. JKX keeps the pinned frame banks. Nine catches belong to protect, victory or showoff animations. None belongs to the thrown saber return.

ReadAnimationSounds retains 145 swings in three independent banks (88 fast, 44 medium and 13 strong), 30 spins and nine catches. Of these 184 cues, 172 use upper AUTO, one uses lower AUTO and 11 use upper WEAPON. Native frame commands keep torso and legs independent. Academy MP inherits the Jaden clip table. No change to move entry, contact damage or flight.

The installed character inventory passed on six families, 114 roles and 55 meshes after the duelist refresh. A check during conversion caught the prior Reborn declaration before publication. The final bank has 29 unique shaders and 46 samples. Attached effects, Tusken weapon cues and custom hilt overrides need separate comparisons.

Staged CC631D5737D6, Yavin1b --voice-frames. The live script saw exactly one upper command at BOTH_A3_SPECIAL frame 29, lower at BOTH_A7_SOULCAL frame 17 and upper weapon at BOTH_VICTORY_STAFF frame 15. Kyle's two jump cues and Jaden's three choke frames and final held pain cue passed. This checks command dispatch with audio muted.

### Academy victory pulses

The native converter now binds 14 upper-body events to the weighted `*r_hand` marker. The actor samples its world transform at each frame command and leaves the burst in world space. Missing bindings skip the event. Dedicated servers and command replays do not emit it. All 196 inspected Academy marker declarations had one full-weight right-hand binding.

Academy’s scheduler distributes three particles over 50 ms. The converted `force/pushblur` uses the authored `gfx/effects/force_push.jpg` image and BSE spawners at 0, 16 and 33 ms. Compare d71d53e and OpenJK FxScheduler.cpp, plus JKX e7df82b2d, d6f875b31 and c1fa82eb4. Eight `*blade1` events still require the nested smoke, volumetric, spark, tail, steam and sound effects. Conversion reports those omissions.

The 04A77A30999D staged module and matching converter passed the declaration audit across 114 roles and 55 meshes. Yavin1b `jkx_characters.py --voice-frames` dispatched 11 distinct right-hand effects for staff victory frames 84–94 alongside single upper, lower and weapon sound samples. This checks accepted effect launches. Pixel appearance and the strong-style burst remain unverified. Outcast MP splash timing follows 6ec92f0a4 and still needs a live water traversal.

### Dual saber display cues

Academy upper-body events at BOTH_SHOWOFF_DUAL frames 7, 9, 11 and 13 and BOTH_VICTORY_DUAL frames 16 through 19 request saber/saber_clash. The display pose reads the primary blade socket independently of the damage sweep. SP swaps the bolt's first two axes and samples the delayed smoke at the moving socket. MP retains the initial transform and uses the fixed forward axis. The client effect path ignores dedicated simulation and prediction replays. A local generator keeps presentation draws out of combat random state.

Native conversion reads the two tails, steam particles, delayed smoke child and three hit-wall samples. Each BSE sample has its own start. The generated line follows instantaneous velocity, whereas the retail tail uses prior endpoints. One event can start 11–18 initial particles, 4–10 delayed smoke particles and one sound. Simultaneous gestures under heavy effect load remain unmeasured.

The 5FFD651BA177 Release build passed the four native fixtures. The native environment export resolved the offset, sphere, counts, child delays and material definitions. This establishes conversion separately from actor playback.

### Replicated corpse and limb prerequisites

In 85f5846 and d71d53e, g_client.c copies the outgoing body before ClientSpawn, with intermission, nodrop and disintegration exclusions. Academy also handles noCorpse, falls and ships. Both keep eight bodies. Outcast begins sinking at 45 s. Academy sends EV_BODYFADE at 30 s. CG_BodyQueueCopy retains an independent skeletal pose. Academy includes tint, ragdoll and a BOTH_DEAD1 fallback.

A JKX player can re-enter SpawnToPoint via spectating, model changes and FreezeTag thaw. A life counter change by itself cannot authorize a corpse. The MP player definitions have no ragdoll. The 3000 ms window in Killed depends on StartRagdoll success, and the 2000 ms corpse removal clock is independent. A client cannot infer the former body's pose from the next skin.

The native spawn packet identifies the definition but omits runtime model overrides. idAnimatedEntity has no model snapshot. idStaticEntity sends physics, bind, color, GUI and visibility, and idMoveable sends physics. A separate authoritative animated body needs its own model, skin, tint, origin, facing, death pose, weapon, limb state and expiry. Compare the owned snapshot precedent in 8222b613e. Retain the current hand binding and visibility checks on existing players. The independent corpse, limb-loss and NPC model paths remain missing.

### Academy display event verification

The 5FFD651BA177 Yavin1b run launched all eight blade frame effects from an actual primary socket, each with a sound effect request, 13–17 initial particles and one or two smoke runners. Staff victory also issued all 11 hand pulses and the sampled sound and voice checks passed. The declaration audit passed 114 roles and 55 meshes after all duelists were refreshed. These are command and binding observations. The muted run did not verify audible output. The first use loaded previously uncached declarations.

### Academy lower channel contacts

The first Yavin1b staff qualification failed. The torso and leg copies of BOTH_TUSKENLUNGE1 dispatched frames 6 and 10 twice each, although last_step_time suppressed the second sound. The retail humanoid file places offsets 5 and 9 in LOWEREVENTS. CG_PlayerAnimEvents selects the legs array independently from torso events. A moving actor playing just the upper pose must keep its own gait.

ServiceAnims now assigns Academy actor steps to the active lower pose using the same channel filter as multiplayer players. Other campaign and native Q4 commands retain ordinary permission. The fixture still requires one command per authored offset and also requires two distinct successful step dispatches.

### Multiplayer water contacts

Both PM_Footsteps implementations update bobCycle before testing the 64 and 192 crossings. Air movement suspends the counter and a stop below five units per second clears it. The shared server decision chooses footstep_splash for Outcast and jk3/steps/water_run for Academy. Client prediction does not issue another splash. Academy's animated foot contact still queries the floor in multiplayer. Only campaign actors substitute shallow water and wading sounds for that contact.

The four samples in each bank exist in the runtime. No currently staged multiplayer arena has an authored liquid volume. Check wet crossings and byte wrap with the deterministic fixture and keep live water playback unverified.

### Multiplayer landing order

In both MP releases PM_GroundTrace calls PM_CrashLand on arrival from the air before PM_Footsteps. JKX captures the prior support, water level and vertical velocity in BeginMove. The server uses native contact and travel in EndMove to recover the impact delta. After crouch and water scaling, values below one leave the cycle alone. Other arrivals reset it. Values through seven can request a boot contact unless the surface suppresses damage. Landing and animated contacts share the material selector. Native Q4 fall damage stays separate. The three prior-frame values are scratch for one movement call, outside snapshots.

### Academy offhand during flight

Raven d71d53e and OpenJK CG_Player start the held hilt loop at index one during a primary throw. JKX b7a44998d and 684836edd cleared additional blades and skipped hand interpolation for the entire flight. For a live Academy multiplayer dual wielder, the left hand now keeps the secondary hilt, its active blade mask, interpolated pose and hum during outbound and return. The primary flight still owns attacks. Clearing the offhand history prevents a catch from sweeping across the entire flight. No extra snapshot data is needed. A remote limb loss still needs a replicated limb state.

The first two-client throw on 511761BFC530 recorded all primary transitions but only 70 outbound hand samples on client1. No return sample appeared. The next probe reads the same handles immediately after ReadHeldMove as well as Think because a snapshot can advance the flight before the next new command. Both phases and both handles remain mandatory.

### Batched pose and contact qualification

- Release 511761BFC530 passed 56 matched Outcast wall-run samples under Speed and 74 Academy samples with nominal timing. The client and server agreed on run and flip start times in each game. Outcast admitted three one-second gestures while Academy admitted two staff gestures. In Academy the server and both clients agreed on idle start 48896 following the final crouch at 43888. The owner and observer first displayed it 96 and 64 ms later. All three interrupted by 50080. These are connected peers, not mid-pose arrivals.
- On 5EFBEBBFD651 the two-player Academy throw moved through outbound, returning and held on all peers. The owner retained the left blade on 12 ticks. The observer retained it on 12 ticks and six snapshots including the return at 19872. This covers the repeat. The first run did not sample return handles. A short landing on that server requested stone_step at delta 4.600. The dedicated server sends EVENT_STARTSOUNDSHADER before declining local playback. The trace cannot establish remote audio quality.
- The development vehicle course recorded run frames 4 and 23 on both legacy Outcast and configured Academy walkers, then 4 and 14 on each Tauntaun. The first animal assertion expected a walker name. Its log showed BOTH_VT_RUN_FWD, so the repeat checks each rig's own run name and frame pair. All four passed boarding, motion and release. Galak's separate antenna-contact fixture missed its intended surface and remains under investigation.

### Frame contact review

- Outcast MP `CG_RunLerpFrame` checks the lower track and chooses at most one contact at a threshold or missed wrap. Native frame commands supply offsets 3 and 18 for forward motion, 3 and 9 in reverse, and 2, 8, 12 and 16 for a wall run when the authored span permits. [RecoverFootstep](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::RecoverFootstep") checks gaps between prediction ticks on the same blend. A clean replay cannot retrigger the upper track or a prior sound.
- `CG_FootStep` permits airborne wall runs but still traces for a surface. [FootstepForSurfaceJK2MP](../../src/game/jkx/gamesys/Footstep.inl "FootstepForSurfaceJK2MP") retains that trace, no-step rejection and material decision. [PlayerFootsteps](../../src/game/jkx/gamesys/Footstep.inl "PlayerFootsteps") filters duplicate and replayed events. Commits 3667f63bd, c5c51073e and cdd72141e distinguish this frame decision from water cadence and landing. Live water playback remains unverified.
- The eight blade-bound Academy commands previously listed as pending now have native effect handlers in 50a2731df. Humanoid and mounted event samples do not establish coverage for unconverted specialist models. MP still needs per-NPC model selection on the receiving client. The five missing Outcast samples remain explicit import diagnostics.

### Playable facial bindings

The campaign player and the cinematic actor can share a skeleton while using different motion libraries. Previously Kyle and the base Jaden model let the torso claim the entire face. Academy MP meshes redeclared the same masks after inheriting Jaden. Native conversion now assigns the face subtree separately and appends the expressions to the existing gait bank. This retains the previous gait indices. Kyle has eight poses and Jaden has nine including FACE_TALK0. Academy MP child models inherit the clips and repeat the masks after changing the mesh. Outcast MP keeps its body channels.

The native exporter and staging check recognize the original generated Academy MP masks only if every other byte of the declaration agrees. The character fixture checks the actual clip hierarchies. Actor-level expression selection and blink timing require their own playback check.

### Actor facial playback

In both SP implementations and Academy MP, CG_G2PlayerHeadAnims samples the actor's speaking state and chooses a facial pose independently of the weapon and gait. The 300 ms blink uses a signed deadline. The three-second timers in the older CG_PlayerHeadExtension instead operate on modular head skins. Those are absent from the converted skeletal profiles.

[UpdateHeadAnimation](../../src/game/jkx/gamesys/Face.inl "idActor::UpdateHeadAnimation") shares speech, blinking and death between compatible players and NPCs. [HeadExpression](../../src/game/jkx/gamesys/Face.inl "HeadExpression") handles Academy campaign speech pauses and the title-specific alert and frown decisions. Q4 provides normalized voice history. A separate actor-local random stream keeps cosmetic draws out of combat. Model replacement releases the previous face clip, preserving independent torso and leg clocks. Client replays, dedicated servers and Outcast MP skip the new player playback.

The converted inventory passed Kyle, six Jaden families, 138 Academy MP bodies and 43 bot declarations. This establishes rig compatibility. Non-player MP clients still need a replicated NPC owner. Separate legacy head skins, unavailable expression clips on secondary models and visual eyelid placement remain unverified.

On D4562B9DFFC7, the Yavin1b voice fixture resolved cue 38 to the female Jaden sample. It recorded 13 nonzero mouth samples at levels 1, 2 and 3. The jaw transform changed while both legs and torso retained BOTH_A3_SPECIAL. The same run retained all eleven staff bursts, eight blade-bound events and frame-specific Kyle and Jaden sounds.

### Secondary facial banks

Campaign actors now bind expressions from their own converted animation sets. The converter appends missing poses after established aliases to preserve existing animation indices. The head mask excludes the face from both combat channels. A matching bone name alone does not establish visible motion. Outcast shadowtroopers have no facial weights and Desann has only one weighted facial joint. Academy armored rigs with no facial library retain their original channels.

The Outcast refresh verified 22 staged outputs. The actor fixture checks the 20 secondary roles alongside Kyle, validates the head masks and hierarchy, and checks original footstep commands independently. Academy's character fixture requires all nine distinct poses on compatible actors, including cinematic substitutions. This checks asset bindings separately from visible speech or eyelid motion.

The first Academy assertion failed on portrait_kyle. Portraits creates a single whole-body talk clip for the menu animator in Campaign.cpp, independent of idActor. The corrected inventory checks that contract for all four portraits and the nine expressions on compatible actor bodies. The refreshed inventory passed with 114 humanoid roles, 55 meshes, 1,448 compatible animations and 100 specialist and view clips.

### Gunner facial ownership

Both campaign CG_Player implementations leave a living emplaced gunner on the weapon-controlled pose. Ordinary Academy vehicle riders still run the face controller. Multiplayer skips the seat exception. The two EF_LOCKED_TO_WEAPON tests require positive health and a current owner. The native driver relationship to jkxEmplaced supplies the lock. AddDriver clears all channels before cycling BOTH_GUNSIT1, so a new face request would replace a part of that seated pose. The policy fixture distinguishes a living gunner, a dead gunner, an ordinary rider and a multiplayer driver.

Academy CG_PlayerHeadExtension is disabled in the original source. Both samples of each imported FACE clip hold the same pose. The head controller can use a fixed frame while audio changes its selection. Separate ICARUS facial requests and retained captors have their own prerequisites. No Wampa, Sand Creature or Rancor capture is inferred from a generic grab pose.

Release 5CBE2ABB0BE2 passed the four native fixtures. The module linked under builddir/content/jkx matched the staged DLL. In muted isolated sessions the Kejim opening produced nine expected cues. Kyle's repeat request preserved the 10,434 ms gesture deadline and he recovered to BOTH_STAND2. Yavin1b produced 13 moving jaw samples during BOTH_A3_SPECIAL with both channels intact. The Academy transport passed its timing and entity checks with cues 22, 10 and 18 at 2,016, 10,480 and 26,112 ms. Its facial trace contained 23 changes for cinematic Jaden, 181 for Rosh and 22 for the pilot. These are command and transform observations. Eyelid placement and the fixed gunner exception have no visual qualification.

### Outcast segmented heads

The older CG_PlayerHeadExtension branch in 85f5846 and OpenJK requires ci->headModel. All three active headmodel entries in the effective Outcast NPC configuration specify none. The shipped player directories supply only droid parts as *_head.md3. Preserve the distinction between the absent modular asset path and the reachable script requests on skeletal actors.

### Native movement cue conversion

Native movement-media conversion reads title-qualified retail movement cues and effects. The new optional Particle argument enables movement-specific velocities, cylinders and fade handling only on these calls. Existing clash, tail, delay and curve callers retain the default. Run `python tools/build/convert_yavin.py --q4 <Q4> --title <jk2|jk3> --retail-base <GameData/base> movement-media` to refresh an existing installation. Fresh Outcast asset export and Academy campaign or arena publication use the same native conversion. Both isolated imports passed, with all receipt hashes verified against .install. Outcast produced 36 files including 31 waves and one effect. Academy produced 105 including 75 waves and twelve effects. The ownership fixture passed. The release installer itself was not rerun. No map recompilation was required for these media.

### Ground contacts and listener feedback

The collision surface carries the original metal-step flag independently of the Q4 type. Academy traces from the animated foot and uses the converted step category for the sample, soft terrain print and contact effect. Academy levels 2 and 3 allow contact effects and soft marks respectively. A per-foot trace uses tibia and ankle where the authored bolt axis is unavailable. The MP listener applies its own event setting after broadcast. Outcast MP animated steps retain their separate path. All 25 Academy step banks and Outcast boot, clank and first-person samples are staged. In the Outcast BSP shader inventory the six explicit metal flags belong to ctf_yavin and yavin_final. Neither is staged. Existing Academy collision data combines some generic and grass faces under one key. New conversion distinguishes those keys. Restoring those distinctions to previously cooked maps needs collision regeneration. No existing campaign geometry has been replaced.

### W8 numbered speaker voices

[Speaker asset paths](jkx-world-source-inventory.md#w8-speaker-asset-paths) documents the MP custom sound mapping. ExportBotVoice keeps randomized groups for gameplay and publishes the individual death and choke samples under separate keys for explicit target_speaker requests. No live match coverage is claimed.

### W8 timed actor breath

Academy SP d71d53e CG_BreathPuffs and OpenJK require third-person rendering, a live visible actor, the eye attachment and a separate head-front attachment. The converter found rigid *head_front tags on 53 of 77 stock player meshes. Missing tags suppress emission. The head sample rejects slime and lava. Mode 1 prefers bubbles underwater, 2 forces cold, and 3 emits bubbles only. An idle puff waits 3000 ms. Voiced syllables advance a longer pending wait and use 300 ms. Spawn arguments retain the next deadline. Academy SP bypasses the Q4 liquid loop, superseding the earlier native subset.

Native BSE uses grouped bubble delays and linear cold size growth without the randomized size clamp. These are visual differences. StormTest checks camera, speech and liquid decisions. W9 should check tagged and untagged actors, speech onset, third-person transitions, underwater placement and save continuation after fresh conversion.

### W8 Academy multiplayer voices

The active MP player voice directory supplies numbered Duel and team calls. Playback applies the current match restrictions even when a map supports multiple modes. See [speaker coverage and pending live checks](jkx-world-source-inventory.md#w8-academy-speaker-voice-banks).

### W8 arena spawn and departure

Both multiplayer players reach idPlayer::SpawnToPoint from jkxMultiplayerPlayer::SpawnToPoint. The shared transfer effect uses a stationary sound emitter at each server position. A successful floor probe supplies independent core and shell traces plus a client-only light trail. Academy adds voluntary team departure feedback. SP keeps the existing relocation path. See [the source comparison and pending W9 checks](jkx-world-source-inventory.md#w8-arena-teleport-events).

### Campaign loading title selection

Both loading interfaces receive the same quoted campaign message from Session. Only declarations with `jkx_campaign_message` use the converter's locale keys. Ordinary arena names still use the Q4 language dictionary. See [W8 campaign loading messages](jkx-world-source-inventory.md#w8-campaign-loading-messages) for source and qualification.

### W8 Outcast fragment baseline

The client copies the server pose transform and spin for the remaining lifetime, preserving a settled axis. It still samples the dead actor for the local mesh pose. Post-respawn pieces require independent appearance data. See [scope and outstanding checks](jkx-world-source-inventory.md#w8-outcast-fragment-baseline).

### W8 Outcast fragment visibility

The earlier proposed post-respawn mesh cache is unnecessary. A new client can duplicate the dead owner only while the matching part exists. The local corpse queue still owns its appearance separately. See [retail gates and qualification](jkx-world-source-inventory.md#w8-outcast-fragment-visibility).

### A0 arena weapon poses

Placed and launched arena weapons use the same bind-pose check in idItem. Both MP titles retain the animator with the render entity so the joint buffer survives drawing. A tossed item resolves its equipped world model from inv_weapon. The native simple-item reset invokes RestoreItemPose again. Static items, unrelated moveables and both SP titles skip the new allocation. No pose buffer is serialized.

Release compilation and semantic review cover the ownership change. Check thrown skeletal weapons on server and remote client after g_simpleItems toggles, pickup and removal in the MP batch.

### A4 direct-fire integration

Remote charge now uses the world attachment and local viewer. The shooter owns camera feedback. Compare charge levels one and five on a remote client and check segmented Outcast and single Academy campaign beams. See [A4 weapon evidence](jkx-weapon-source-inventory.md#a4-direct-fire-and-penetration). Live verification remains scheduled for A9.

### A5 multiplayer lock feedback

[DrawRocketLock](../../src/game/jkx/mp/hud/RocketLock.inl "jkxClassicMatchHud::DrawRocketLock") now serves both Classic arena paths. The first step appears after 75 ms or 150 ms in Siege. Eight steps fill the indicator, while ten permit guidance. The previously indexed Outcast DrawPlayer branch delegates to this shared owner. Target-space marker placement and individual tick audio remain open in both titles. See [A5 timing and pending checks](jkx-weapon-source-inventory.md#a5-explosive-lifecycle).

### F1 selector presentation

[F1 selector presentation](jkx-force-source-inventory.md#f1-selector-presentation) covers the order, labels and art consumed by ClassicSelection and DrawSelection. Academy adds seven native materials for the expanded campaign and team choices. Outcast keeps its campaign icons separate from the arena set. Validate the highlighted icon and label against the next cast after rank changes at F9.

### F7 concealment and team feedback

Both arenas fade by viewer and reset on slot changes. Conceal held weapons after blade contact submission. Keep thrown sabers visible. Opaque skins can ignore intermediate alpha and require a material review. The team shell uses the retail ysalshell image, counter-rotation and recipient tint. Native expansion lacks the spatial wave phase and secondary UV turbulence. Verify the one-second green or blue shell and sound on each accepted teammate in the staged runtime.

### F8 cast effects

The common actor path uses native Q4 sprites and retains both sides of each 120 ms puff independently. Push and Grip read the arena hand deadlines. Academy body samples use eight available joints and exclude concealed actors. Respawn, spectator and stale-client transitions discard old instances. Academy's optional refractive half-shield needs a distortion material and a first-200-ms hand-follow comparison. Outcast MP's separate left-arm shell needs a surface binding and third-person model check. Neither is verified by the puff tests. See [F8](jkx-force-source-inventory.md#f8-presentation).

### F9 remote concealment

The two MP titles use a monotonic presentation clock for Mind Trick fading across rewinds. The observed actor clock determines expiry. See [F9](jkx-force-source-inventory.md#f9-remote-visibility).

### S2 hilt animation overrides

The Academy gesture caller checks the equipped animator for a primary override then a secondary override. Custom taunts and gloats skip style-based activation. Bow and meditation still extinguish, flourish still ignites. Draw and putaway honor the existing playback gate. [S2](jkx-saber-source-inventory.md#s2-stance-and-style-restrictions) records the missing custom-profile live check.

### N19 creature sound events

Academy NPC_stats.cpp parses CHAN_VOICE_GLOBAL. The listener-relative treatment in snd_dma.cpp also applies when another event uses that sample at the actor. ReadAnimationSounds accepts the channel for creature event imports. ReadArenaSounds gives global cues a separate shader bank and keeps the existing upper or lower frame and alias replacement order. The mutant Rancor's BOTH_CIN_4 offset 3 uses death2.mp3 globally and offset 29 uses death3.mp3 positionally. Verify the generated global directive independently from audible playback. Muted sessions cannot qualify attenuation or lip movement.

### Academy Moves demonstrations

The fourth Classic Academy page supersedes the earlier deferral. Raven d71d53e8 and OpenJK use the six move tables in ui_main.cpp, Item_Model_Paint and ui/datapadmoves.menu. The native converter supplies datapad2, cue declarations and the four original language tables, complemented by eleven JKX translations. The retained UI uses Classic fonts on the 640×480 menu canvas. The preview has its own animator and render world. Neither category selection nor demonstration playback changes learned styles, the player's outfit or inventory.

The page opens in medium stance. Click the category or use Jump and Crouch to cycle, then click a move or use forward and back. The input latch survives command clearing. Classic datapad drawing temporarily hides overlapping dialogue subtitles without changing speech or caption timers. The shared input path leaves Outcast's Inventory and both titles' Force selection intact. No MP loadout or network changes.

Vulkan on Yavin1b and Pit, staged DLL 9FBF958A53CE76620F02B7FE3E81DEBDB549629E2678FEA70427EA5134DE4FE7. The Classic harness observed 20 ordered category and row selections, wrapped to Mission, resumed and captured Outcast Inventory. All 54 source entries and their clips were checked separately. Live coverage samples each category, not every transition or translation.

The targeted Moves asset check passes for all 15 languages, the background and ten cue files. Full Classic asset validation remains open on this stage. The Brazilian table lacks earlier HUD labels, and the standalone media check cannot find english_jk3_selector.lang. Neither file is supplied by the Moves-only refresh.

## R3 remote actors

The viewed player supplies the Force Sight rank and team colors. The receiving client controls aura visibility. See [R3 recipient filtering and view ownership](jkx-network-source-inventory.md#recipients-and-visibility).

## R4 match data

[R4 standings](jkx-network-source-inventory.md#requested-standings) update presentation.match-board. Both MP titles now match team colors to character skins and team messages. Check the carrier icon against both flags after a drop, reconnect and review. For Academy Siege, inspect [class-scoped teammate bars](jkx-network-source-inventory.md#siege-teammate-reports) separately from the destructible health bar.

### G0 campaign voice text

[Voice eligibility](jkx-systems-source-inventory.md#g0-campaign-dialogue-filter) is evaluated at cue start. UI preference, audio playback, lip cues and task duration remain independent. Check distance, broadcast, camera and skip boundaries.

See [G0 arena world settings](jkx-systems-source-inventory.md#g0-arena-world-settings) for worldspawn defaults and unchanged campaign and instance paths.

See [G0 campaign channel and mode settings](jkx-systems-source-inventory.md#g0-campaign-channel-and-mode-settings) for split requests, combat gates and unchanged arena paths.

See [G2 campaign segment sampling](jkx-systems-source-inventory.md#g2-campaign-segment-sampling) for item flight, thermal Force redirection and native trajectory consumers.

Stationary campaign flechette effects point up. Arena grenade rest corrections rebuild the visible model without relaunching it. See [G2 impact time and remote rest](jkx-systems-source-inventory.md#g2-impact-time-and-remote-rest).

Arena name collisions preserve complete UTF-8 characters and color sequences before HUD publication. See [R0 admission](jkx-network-source-inventory.md#r0-reconnect-and-retained-names).

Only Academy MP precise dynamic reticles confirm a body hit against its pose. See [R3 posed contacts](jkx-network-source-inventory.md#r3-confirming-posed-hull-contacts).

See [R3 and R4 remote presentation](jkx-network-source-inventory.md#r3-and-r4-remote-presentation) for remote snap recovery and scoreboard flags.

### G0 Outcast countdown

Classic DrawMatch (329008fd7) uses the native warmup deadline for [Outcast casual warmup](jkx-systems-source-inventory.md#g0-arena-warmup-team-labels-and-rotation). Verify a single three, two and one cue per second, suppression while following and unchanged Academy readiness, score, obituary and team rows.

### R3 Academy NPC projection

The [R3 Sight review](jkx-network-source-inventory.md#r3-academy-npc-sight) adds Academy NPCs to the viewed player's aura list. Per-view cleanup still runs when Sight expires or the shell setting is disabled. Team-owned objectives use a separate health bar color.

### R4 Classic intermission

[Review membership](jkx-network-source-inventory.md#r4-review-membership-and-notices) follows accepted player participation through the forced camera transition. The final Classic scoreboard can draw without the native stats menu covering it. The center-print trace runs at display on the listen host and remote receiver under d_predictionLog.

### R2 relative look

[Input decoding](jkx-network-source-inventory.md#r2-angled-use-regression) keeps Use independent from the native VR pointer, hand steering and body-turn path. The correction does not change remote weapon selection, local announcements or event replay.

### V9 exceptional flight

Gear and wing changes select one available clip per transition. TIE rigs expose ROOT alone and the Z-95 lacks folding wings. Verify transitions on an articulated rig at V10. See [vehicle evidence](jkx-vehicle-source-inventory.md#v9-exceptional-flight).

### H0 client state

This pass compares the four Raven client paths and their OpenJK successors. It supersedes the earlier exclusion of the Outcast MP map-change arm and the H0 ownership findings above. JKX keeps high-refresh presentation, the graphical Classic and Stock choices, enhanced projectile and saber rendering, HDR, lighting and vegetation. There is no new wire field or campaign save field.

| Decision | Source and implementation | Boundaries and checks |
|---|---|---|
| Configuration | Both SP clients receive userinfo through the local session. Both MP clients consume server settings and per-player changes through Q4 dictionaries. `SetUserInfo` reaches the player and resolves a new body independently of the server settings. | H1 must compare a changed model, sound and shader after initial load. H2 owns dynamic light styles and weather, H7 music and H8 effect replacement. A settings refresh alone cannot verify those paths. |
| Cvar reactions | Raven MP `CG_UpdateCvars` and OpenJK Academy's `CG_ForceModelChange` cause remote clients to reconsider the selected family. [ClientPredictionThink](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ClientPredictionThink") checks each eligible actor on a fresh frame, retaining pending changes for stale or dead actors. Outcast uses Kyle for teams. Academy retains the subject's skin and team tint. | The server and listen host keep authoritative bodies for posed damage. Check two clients, a deferred bot and a live team change. Raven's different teamoverlay request values do not gate delivery in team games. `cg_drawTeamOverlay` controls rows independently of the Siege radar. SP has no such roster callback. |
| Commands | Both SP and MP register local commands through Q4 before routing input. [Weapon cycling](../../src/game/gamesys/SysCmds.cpp "Cmd_CycleWeapon_f") uses the existing impulses. The campaigns support optics and selectors for the active datapad page. The arenas support scoreboard scrolling alongside native held input. The original scoreboard aliases differ from later OpenJK registrations. | The SP translator emits typed script calls. MP reliable messages dispatch center prints, chat and actor events. Arbitrary server text is never executed as local console input. Check recipient age and attacker identity at H17/H20 before binding direct messages, H19 scoreboard, H22 HUD reload and H25 level shots. |
| Player transitions | All four `CG_TransitionPlayerState` paths rebase a changed viewpoint before comparing health. Both SP titles already reset pose and attached equipment across teleports. [SpawnToPoint](../../src/game/Player.cpp "idPlayer::SpawnToPoint") and [arena snapshots](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReadFromSnapshot") stamp the equipped weapon for display independently of input delay. MP clears transient selector state and view interpolation on life or POV cuts. Both local sound paths require consecutive comparable team states. | No replay impulse, extra damage event or changes to remote pain messages. Check respawn without a death snapshot, followed slot changes and team changes during a wound. H4 and H16 own event and selector playback. |
| Map change | In JK2MP `85f5846` the `CG_MAP_CHANGE` case in `cgame/cg_main.c:vmMain` directly sets the pending flag. JK3MP `d71d53e8` also handles the trap. OpenJK Academy names the helper `CG_MapChange`. The two SP titles instead enter campaign loading. | [Native game init](../../src/framework/async/AsyncClient.cpp "idAsyncClient::ProcessUnreliableServerMessage") validates the new map, then presents the localized pure wait or enters loading immediately. There is no prior-frame two-line notice on the immediate path. H1 must check both paths and distinguish a local restart. |
| Disconnect | Both `CG_DrawDisconnect` paths detect exhaustion of unacknowledged input. The Classic warning uses the accepted snapshot frame and Q4's actual 256-command history, retaining an earlier transport warning. Reset and restart invalidate the sample. The native roster converter publishes the retail blinking network icon for each title. | Check buffer edge, invalid frames, icon cadence and paused match. Test with statistics disabled and when following another player. Restage both rosters before the icon check. |

History consulted includes `473275966` and `5cdd68e95` for discontinuities, `6d6627bc1` for pain, and `cc7259804`, `95ba8269c`, `097d2bdd1` for client presentation. The H0 source review does not certify playback. Run the native policy fixture at the batch boundary and group Vulkan client checks with the relevant presentation consumers.

#### H0 source and fixture checkpoint

JKX `7ceb7e924` with register `d69771d` covers 22 applicable H0 outcomes. Eight are implemented in source and fourteen remain partial with the downstream checks above. The register adds the previously excluded Outcast map-change arm. No live verification credit was assigned.

LLVM 23.1.7 Release linked the client, dedicated server and unified game module (DLL SHA-256 `089e38321f8b6a4a530fb953caa1e65cffe1083e344b552832d6001779fb6e26`). Fresh resolver diagnostics reported no errors. The native `openq4-jk2-combat-policy`, `openq4-q3-bsp` and `q3-raven-text` fixtures passed. The first includes the H0 forced-model, local comparison and disconnect boundary checks. The converter fixtures do not load the retail network icon. Stage both roster imports and run `tools/tests/jkx_classic_assets.py` before the grouped Vulkan HUD checks.

### H1 media registration

**Source comparison.** Raven Outcast 85f5846 and Academy d71d53e, compared with OpenJK 260c59c2 where available. In both campaigns CG_RegisterClientModels skips segmented registration for skeletal bodies. The JKX campaign path therefore uses converted rigs, Kyle's fixed bindings and Jaden's selected parts. Academy now warms both voice dictionaries on selection. A separate legacy segmented player library is outside this path. See 53abaf14f for selection ownership.

**Loading and connection.** Outcast UI_DrawThumbNail uses the save preview. A native campaign map declaration now identifies its source title. On full Outcast restore, validate the JPEG or, if absent, TGA and upload it through the existing expanded background owner. Missing, invalid and oversized images retain the level backdrop. Old declarations require refresh. Both arena vmMain handlers set the CG_MAP_CHANGE flag for a localized two-line message. The first authoritative Q4 signal is a distinct validated GAMEINIT on a playing client. Show the notice before clearing the roster or reuse the cancellable pure wait. Initial connections and deferred initialization skip it. There is no earlier retail broadcast on the native wire.

**Map and equipment.** Both CG_RegisterGraphics paths have native model and material registration. The deduplicated dictionary pass additionally resolves breakable wrecks and fixed beam shaders. Both MP bg_itemlist tables map explosive ammunition to the weapon sample. The native roster export requires seven cues per title plus the Academy E-Web exception. All eight sample stems exist in both archive sets. Registration follows the arena item index. The item sound channel keeps authored overrides and older imports retain the previous fallback. No new map geometry is required. See 51cd3ab6d for registration and a928187bd for pickups.

In all four variants CG_RegisterWeapon and CG_RegisterItemVisuals now correspond to native weapon cache, selector and charge material registration before use. Campaign ordinary ammunition does not grant a weapon, throwable ammunition does. Arena loadout registration now warms on-foot definitions before first fire. Raven SP selects ammunition by index and MP by weapon number. The separate ammoModel field has no display reader in the four pinned client paths. Map pickup models retain their authored poses. Charge rendering uses the same lookup as registration without changing its effects.

**Replacement and lifetime.** CG_ActualLoadDeferredPlayers corresponds to the existing deferred drains. Compare saved appearance rather than a transient cloak skin. Clear obsolete Academy gasp cues and restore the old surface mask before setting the new body. On a new life restore both bodies and additionally clear Academy body decals and invalidate the held pose. Remote saber state cannot carry over a skipped death. Academy CG_CreateNPCClient and CG_DestroyNPCClient now have an observed native actor equivalent, including the Siege Rancor import and replica path absent from the earlier review. ClientStale unlinks posed hit surfaces and resets the two hilts. Losing the viewer clears presentation independently of dedicated sweep poses. See 66904d502 and 7094f3f71. No save or network layout change.

**Open checks.** H2 and H7 own remaining per-level scene and effect dependencies. H4 and the sound and match passes own event-only voices and global pickup routing. H14 needs the Academy SP_INGAME_ALONGTIME localized introduction. H19 owns server and Siege layouts, including connecting and download feedback. The Outcast 4,000,000-byte hunk guard requires a comparable allocator budget from the engine memory owner. Test at the threshold before claiming equivalence. System free RAM measures a different pool.

H26 should stage refreshed declarations and both roster imports, verify cold pickup and weapon media, save previews and missing-image fallback, reconnect and pure waits, changed body and voice, skipped death and replica re-entry under Vulkan. Check original HUD artwork and positioning separately in H14–H21. Source review grants no live credit.

#### H1 source and fixture checkpoint

JKX `c37e909e1` with register `c3443a3` has 14 implemented and 15 partial H1 outcomes. Implemented counts are JK2SP 5/7, JK2MP 2/7, JK3SP 3/7 and JK3MP 4/8. Both H0 arena map-change outcomes now have notice consumers. Original HUD reproduction is an explicit H14–H21 acceptance requirement.

LLVM 23.1.7 Release linked the client, dedicated server and unified game module (DLL SHA-256 `f6d72f343f23cb88b1cc7e257ecd1428cb4a3462d87bfc8488444dee565adf95`). The dedicated build excludes save-preview decoding. Fresh resolver diagnostics found no errors. Native `openq4-jk2-combat-policy`, `openq4-q3-bsp` and `q3-raven-text` passed, including cue selection, campaign pickup registration, hilt visibility, preview eligibility and transition guards. These fixtures do not load converted media or exercise the live rendering and audio paths.

### H2 scene and visibility

**Dispatch and visibility.** Raven 85f5846 and d71d53e, with OpenJK 260c59c2 where applicable. CG_AddCEntity routes by type. The campaign Think dispatch covers detached limbs, a dormant light callback and the separate matrix effect. In both arenas CG_ManualEntityRender returns to CG_AddCEntity for a thrown saber. Native Think and Present own submission, with [limb updates](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Think") and [saber flight](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentThrownBlade") under the producing entities. JKX keeps the existing enhancements. This credits dispatch independently of which effects are ported.

Academy SP CG_DrawMiscEnts tests squared eye distance less squared diagonal against 8192 squared. Raven MP uses a scale-derived diagonal, distance and an offset PVS sample. OpenJK MP CG_DrawMiscStaticModels uses model bounds and frustum checks. Native AddAreaEntityRefs retains bounds, areas and per-view frustum culling. Exact range and offset tests remain with the renderer owner. Supply per-view metadata for converted static models and compare near/far cutoffs from both primary and portal views before altering visibility. Hiding an entity for the main camera would also remove its reflection and shadows.

**Portals.** The earlier targeted-camera gap predates 7b36c6069 and 30f611a7a. Across both titles and modes, [portal presentation](../../src/game/jkx/entity/PortalSurface.cpp "jkxPortalSurface::Present") distinguishes equal-origin mirrors from remote cameras. The latter project the eye using the encoded destination axis. The Academy sky uses a different path. The converter emits a native sky camera. Both Academy modes draw the secondary view before the main view with a separate cubemap stage condition. The MP orientation marker adds the scaled displacement of the viewer, while SP keeps a fixed anchor. MP onlyfoghere limits converted fog lights to the sky view. Receiving clients cannot rely on the server's merged visibility flag. Unregistering the camera clears ownership. Verify independent tournament instances, moving and zoomed cameras, and foreground occlusion under Vulkan. H7–H9 must check portal-only scheduled effects and flagged scene entities separately.

**World and weather.** JK3MP CG_SpawnCGameEntFromVars reads nonzero radar and fog overrides. OpenJK SP_worldspawn checks the first entity and defaults radar range to 2500. Native map population already validates worldspawn. The converter keeps both keys in Academy arenas. [Siege radar](../../src/game/jkx/jk3mp/hud/SiegeRadar.inl "DrawSiegeRadarJK3MP") now consumes the authored nonzero range, retaining the 121445e0d default otherwise.

Campaign CS_WORLD_FX registrations become ordered world keys rather than engine text commands. The map pass resolves the MP star-prefixed effect producer directly. In d71d53e codemp/cgame/cg_main.c the client independently parses weather brush entities after the server frees them. CG_CreateBrushEntData uses renderer bounds without collision padding or origin addition. OpenJK b319c52f moved this responsibility to SP_misc_weather_zone. The new converter path preserves these bounds for the outside cell test, correcting the earlier server-only reading. See 400c645a0 and dba3632fd. Test authored campaign registrations and any mid-map replacements with the campaign script owner before claiming all command changes. The SP cloud renderer from 51ed9acae already reproduces disk and tube geometry with the authored scroll and alternate haze. The Academy archive lacks gfx/world/bhaze. The asset owner needs a supplying archive to verify its material. Do not synthesize a replacement.

**Light styles.** Both releases call CG_RunLightStyles on a global 50 ms clock with byte quantization. One value is constant. Empty channels select white. The shared [style sampler](../../src/game/jkx/entity/LightSwitch.cpp "jkxLightSwitch::Event_Sample") from 2c42f6cba already preserves phase and last-writer behavior. The native converter now accepts an explicitly cleared RGB preset without treating it as malformed. Mixed empty and nonempty patterns stay invalid. Neither release calls CG_AddTempLight. Only misc_dlight_use_old selects CG_DLightThink. Both SP releases and OpenJK install the other use function, so the legacy fade is inactive. Verify switched lights, reload and late joins with the actual light owner.

**Open dependencies.** The previous JK3MP range-fog exclusion was incorrect. CG_DrawActiveFrame at d71d53e codemp/cgame/cg_view.c lines 3313–3326 selects the negative map override, zoom FOV times 64 or zero on release. OpenJK spells the call R_SetRangedFog. SP also resets the range on release. The native fog renderer must expose independent linear start and end values before the view owner can match the interval and clamp. Test a designer start, zoom and release with a fixed cull distance. For shader-cvar, the 35 retail image substitutions belong to ingame_objectives, siege_class and ingame_siegeobjectives. H14 and H21 must import the original Siege menu consumers and populate the icon cvars before checking substituted and ordinary names. Leave unrelated Q4 material lookups alone.

#### H2 source and fixture checkpoint

JKX `f26d9b933` with register `632dcda` has 14 implemented, eight partial, three dependency-blocked and two inactive H2 outcomes across the four variants. This includes the newly reopened Academy MP range-fog assignment. The partial items and dependencies above stay in scope.

LLVM 23.1.7 Release linked the client, dedicated server and unified game module (DLL SHA-256 `c7b4bc236ead13b7df2055b99a9f009f3cd3dbe1f8726e59896d051c94816fa8`). Fresh resolver diagnostics reported no errors. Native `openq4-jk2-combat-policy`, `openq4-q3-bsp` and `q3-raven-text` passed. Cases cover sky camera translation, four-way entity emission, portal fog routing, raw and padded weather bounds, fractional world keys and cleared light presets. They do not prove frame composition. Stage the matching build and converted content for H26 Vulkan comparisons before assigning runtime credit.

### H3 entity poses

**Shared geometry.** Raven 85f5846 and d71d53e8 interpolate client trajectories and compose attachment axes. OpenJK retains those consumers. JKX cf941f179 samples the composed transform after native platform travel. Applying a second mover delta would double the motion. Compare master spawn identity, joint, body and orientation before interpolation. Rebinding the same edge during snapshot application keeps continuity. The native client binding path composes the local rotation after joint placement. The new state is transient and changes neither saves nor snapshots.

**Visibility.** Both campaigns derive a radius from actor bounds in G_SetG2PlayerModelInfo and related setup. JK2MP uses the ordinary 64 unit player radius. JK3MP CG_RadiusForCent distinguishes large actors and vehicle overrides. Submit the union with the native skinned bounds so an extended limb remains visible. This adapts culling only. Collision, PVS membership and native fog and LOD remain with Q4. Check edge-of-frustum Wampa, Rancor and mounted actors. Outcast MP has no active mounted AT-ST consumer for its exceptional radius.

**Animation.** Compare cg_players in both original campaigns and arenas with 9054c86c2, 9d019b818 and 2d0092eee. Both campaigns limit leg turning to five degrees on a stride and ten on return before Speed adjustment. Seed gaze with half pitch and distinguish an enemy or explicit point from other targets. Academy excludes spinning from split correction. The Outcast arena client waits for the first frame of an existing sequence before changing playback rate. Academy changes immediately. Rage takes precedence over Speed. The listen server keeps one authoritative animator. Check warps, remote reversal and nonhuman channels. Academy SP experimental compensation above two still needs root and lumbar sampling in the player pose owner.

**Arena props.** Both CG_Item paths apply 0.7 to world flags. Extend c990148c2 by scaling every retained MD3 frame, tag origin, radius and bounds without changing normals, tag axes or pickup physics. Reconvert arena items to exercise this. The 0.5 carried model has a different owner. Player powerup attachment still needs the converted cloth and pole binding. Check dropped flags separately. The general model and mover reviews retain open dynamic scale, automatic sizing, secondary mesh and fast frame producers. Check script frame completion independently from shader time. Academy arena rotating and breakable brushes bind model2 on the client.

**Academy MP bones.** The 100 ms argument to Ghoul2 postmultiply does not introduce pitch smoothing in d71d53e8 codemp/renderer/tr_ghoul2.cpp. Match direct replica pitch before server muzzle sampling. Keep clip epoch blending for E-Web and turret under the general entity path. Those producers do not establish coverage of the separate ET_NPC animation mapper. R2 and R5 share head tracking. Independent randomized R2 lens angles need an NPC event channel and a late join check. Test elevated shots and remote head retargeting after the refresh interval.

#### H3 source and fixture checkpoint

JKX `57f0c8fff` with register `f3a6af0` records 12 implemented and 24 partial outcomes. Interpolation, attachment placement and actor bounds have source implementations across all four variants. JK2SP has 3/9, JK2MP 3/8, JK3SP 3/9 and JK3MP 3/10. No live verification credit was added.

LLVM 23.1.7 Release built the client, dedicated server and unified DLL (SHA-256 `035edf5da519423f135956e7d6122781a492489815b0abcb6c26c2d34237e279`). Fresh resolver diagnostics found no errors. Native `openq4-jk2-combat-policy`, `openq4-q3-bsp` and `q3-raven-text` passed, including binding changes, actor radius, turn limits, rate changes and signed multiframe flag vertices. At H26 use matched staged Vulkan builds for live correction, culling, rider, shot and reconverted CTF comparisons.

### H4 actor events

**Contacts.** Compare cg_players in Raven 85f5846 and d71d53e8 and OpenJK. Both campaigns trace from the actor and probe legacy walker feet separately. Both AT-ST meshes carry the dedicated *l_foot and *r_foot bolts. Their weighted points follow the rendered walker. Humanoid *l_leg_foot names do not identify walker bolts. Both gfx.shader archives use shadow.tga with alpha blending and splash.jpg with additive blending. The native movement-media export supplies these contact assets. Refresh both titles and walker profiles before visual comparison.

The new contact owner releases transient handles on hide, stale entity, instance loss and destruction. Time shifts with a paused match. Mode one adds a normal-aligned contact mark while retaining enhanced dynamic shadows. A flat mark can extend past a ledge. Compare ledges against retail clipping before closing shadow coverage. SP wake attempts are debounced even on dry ground, expand and fade over 1200 ms and do not consume combat randomness. MP refreshes one 64-unit quad while the water surface intersects the probe. Check both feet entering and leaving water, an underwater camera, cloak and Mind Trick.

**Delivery.** Raven CG_CheckEvents gates event-only entities and rejects repeated event identifiers. CG_CheckPlayerstateEvents compares a bounded history for newly added or replaced entries. JKX keeps Q4 entity-generation checks and the predicted life. A duplicate Outcast jump must leave the preceding move available. A changed move at the same timestamp may replace the latest request. Pain uses its own timestamp gate. Check duplicate and corrected delivery after respawn with impaired connections. Campaign foot contacts and leading animation channels retain their own interval owners. Follow dabaff27b and 96ffba5cd for per-rig cues. Full Academy AEV effect, fire, movement and saber event coverage still needs a producer-by-producer check.

**ROFF.** Extend fe7618950. Outcast MP g_trigger sends EV_PLAY_ROFF on initial playback. G_ROFF_NotetrackCallback restarts movement on loop without repeating this message. Use existing Q4 sound and effect transport on that first traversal. Academy MP registers a receiver, but neither the original nor OpenJK game emits this event. ICARUS requests server playback. Both campaigns reach G_RoffNotetrackCallback directly and sample the prior trajectory base. Keep OpenJK Academy's iteration over all notes and Outcast's single-note rule. The client media responsibility covers sounds and effects. Missing declarations, SP USE and loop commands and joining mid-track require separate checks.

**Death.** Queued bodies retain skin, tint, limb and animation epoch independently of the player. Academy MP broadsword defaults off. With it enabled, remote copies can switch to a compatible native articulated figure on contact, forced mode or airborne speed above 400. Test the hands after the authored fall, then recycle the slot and confirm figure cleanup. The player hull, server body, listen host and snapshot format remain unchanged. Live-player and host ragdoll parity stays open. Academy SP retains FinishAuthoredDeath and its separate holder and scripted kill gates.

**Speech.** Both campaign CG_AddHeadBob paths move the target on a voice rise above two, cap each component at seven degrees and relax toward neutral after speech. Sample the native voice envelope independently of lip playback so a masked speaker can still nod. Save the gaze before adding motion to avoid drift. Confirm live timing against the neck and scripted controllers before treating native amplitude as visually equivalent. Outcast retains direct numbered playback. Academy suppresses numbered lines during cinematic skips. Check other speech dispatchers independently.

Academy MP G_SpeechEvent posts an event. JKX c0adaf10e and dabaff27b already supply numbered NPC playback and debounce through native audio events. H4 connects remote NPC head playback on new frames and includes the talk, frown, alert and death clips in arena humanoid conversion. Check a fresh roster conversion, a missing sample and an interrupted line on a remote client. The separate Outcast campaign head extension remains open.

#### H4 source and fixture checkpoint

JKX `75649b4d1` with register `34377f2` has eight implemented, 27 partial and one inactive assignment. JK2SP has 2/9 implemented, JK2MP 2/7, JK3SP 3/10 and JK3MP 1/9 active. Academy MP client notetrack playback is inactive. Counts measure registered source outcomes only.

LLVM 23.1.7 Release linked the client, dedicated server and unified DLL (SHA-256 `09029b2a1e249f2601284cd464fcdf26992cdeff5bc48e47552f5e5b30709f26`). Fresh resolver diagnostics reported no errors after correction. Native `openq4-jk2-combat-policy`, `openq4-q3-bsp` and `q3-raven-text` passed. New assertions cover speech thresholds, wake and shadow gates, jump and pain replay, corpse trace deadlines and initial versus looped track media. These checks do not exercise archive conversion, rendering or client transport. Refresh movement media, walker tags and Academy arena actors for H26 Vulkan qualification.

### H5 view control

Raven JK2 85f5846 and JK3 d71d53e8 and their OpenJK counterparts use CG_CalcViewValues to choose the view before rendering. JKX keeps the native private camera, campaign camera, follow orbit, death focus and camera rig order from 22159d559 and e1ca67fd6. The third-person follow path uses spectator framing. Normal chase uses the active actor's title and native player physics. Camera history is local to presentation and does not change saves, user commands or snapshots.

* CG_OffsetThirdPersonView and the target and eye dampers now run through separate swept focus and eye positions. Damping uses 50 ms fractions, yaw stiffness and pitch. Campaign crouch raises the trace start six units. Moving platforms snap in SP. Arena pitch limits change after initialization. The Academy default range follows the original 90 rather than OpenJK's 80 when the inherited setting is 80. Check an explicitly configured 80, rotating platforms, slow time and native solid-mask differences. First-person campaign knockdown and recovery use opposing tilt curves. MP zoom retains bob.
* G_CheckClampUcmd uses mixed torso length and leg time for Outcast rear strikes. Academy adds separate attack clocks, Drain, grapple, protection and recovery framing. The optional Academy arena CG_ThirdPersonActionCam uses a recent blade sample, owner lifetime and one update per game time. Check interrupted specials, capture, controlled NPC views and slow death against H6. Lock_Disable clears only script_player_locked in both campaigns.
* CG_RunEmplacedWeapon uses the existing campaign joint and E-Web eye paths. Both arena CG_ScanForCrosshairEntity implementations constrain the gun ray to 40 degrees down at barrel height 46. Outcast retains its own fixed and dynamic trace distances. Academy CG_EmplacedView additionally constrains yaw and requests chase. Check seat tags and separately controlled passenger turrets with the vehicle owner.
* The original ClientThink_real walker offsets extend c16fbe9e5. Academy vehicle profiles provide range, pitch and campaign FOV. Speeder strafe-use reverses the camera outside turbo. The banked CG_OffsetFighterView path uses two box sweeps in alternate control. Check obstruction, mounted fire, dismount and a camera cut on the same actor. No additional rider or network state is inferred.
* **Blocked on renderer coverage.** SP CG_Player and Academy MP CG_CheckThirdPersonAlpha need per-view body and vehicle transparency. RenderWorld shader parameters reach ScenePackets, but Material.cpp still selects opaque interaction coverage and draw_common.cpp writes solid depth. The renderer owner must verify the scene behind an occluding body, equipment and rider in Vulkan depth and PBR passes while retaining shadows, portal and other spectator views. No material substitutions were made.

#### H5 source and fixture checkpoint

Release f490e4b14 linked jkx-game_x64.dll SHA-256 `AE54CC11F68EE603B4F0F0D1B579DA5A6D746A4FB79F0B2955D7A5FDB580894D`. Fresh warm diagnostics reported no errors in affected translation units. The combat policy fixture compiled the chase damping, tilt, attack clocks, blade sample lifetime, strafe and seat assertions. It passed alongside q3-raven-text and openq4-q3-bsp. The dashboard regenerated and matched the register. H5 has 3 implemented, 28 partial and 3 renderer-blocked rule outcomes. No live verification credit. At H26 verify the staged DLL against the campaign build before testing the four client paths with Vulkan.

### H6 view feedback

Compared the Raven Outcast and Academy paths (85f5846 and d71d53e8) with OpenJK and the current player view. Scope follows the active caller, including suppressed effects. No change to combat damage, physics integration, HUD scaling or the existing enhanced underwater filter.

* **Shake and pain.** The former JK3MP target receiver now shares local view selection with native effect delivery. Follow resolves the displayed player and checks the instance. Both campaign cameras and Academy MP accept blast shake, with a 16-unit ceiling and FOV-dependent decay. Keep the existing deterministic presentation noise and controller pulse. BSE supplies a distance-adjusted deadline as well as intensity, whereas Raven attenuates intensity. The remaining duration difference belongs to BSE. Compare two observers at different ranges. Academy Rancor smash sends a 4-unit, 1000 ms hand-position PVS event using a new NPC event ID and the existing unreliable payload. Test a remote client and a listen host. Outcast MP cg_effects.c and FxSystem.cpp leave blast submission disabled. Its only explicit server shake is the unsupported thedestroyer command (game command owner, global 10 for 800 ms). CG_AddPainTwitch writes roll and cg_players.c clears it immediately at 2434. Do not introduce visible recoil there.
* **Time.** Both campaigns check saber equipment and squad size before death drops, use PVS for living Jedi, and schedule a timed camera spin and dip through the existing game clock. Falling shots end on contact. Academy adds Wampa, protection and automatic kick cases. Verify crush exclusions, optional high settings, wheel overlap, camera takeover, save restoration and exit to MP. Further Academy aerial, speeder and specialized attack starts need comparison. Speed entry sets a five-second smoothing deadline even if released early. Native camera cuts discard the sampled origin.
* **Tints and overlays.** JK2MP CG_Draw2D and both Academy CG_Draw2DScreenTints share the Rage, recovery, Absorb and Protect envelopes. Match state is life-scoped, SP reads the active character. Check chase recovery, respawn, spectator changes and liquid exits. CTY carrier coverage requires mode support. Jedi Master pickup and dramatic death still need audio-side gain control. Campaign pickups and arena center messages fade over the last 200 ms. Check the distinct reward and name consumers during HUD work. Existing Force sprite retirement (ec83a2c11, 5cdd68e95) and DEMP shell curves cover specific local entities. Speed ghosts and general smoke remain partial.
* **Viewport.** CG_CalcVrect fixes both campaigns at full size. Both arenas accept 30–100 percent, use even virtual scene dimensions and return to full size during intermission. Both retail archives contain gfx/2d/backtile.jpg. Native HUD conversion resolves the shared image and publishes title-qualified repeating declarations. Check the 64-pixel pattern at 30, 51 and 100 percent in split and combined GUI passes and verify the full-screen HUD. Renderer resolution scaling stays independent.

#### H6 source and fixture checkpoint

Release 88490c9e1 linked jkx-game_x64.dll SHA-256 `8645785FB26D1E4E940E017B0C23D14661AE92715ED497578F6536575F6C103D`. Fresh warm diagnostics reported no errors in affected translation units. The combat policy target compiled the H6 time, feedback, tint and overlay assertions and passed alongside q3-raven-text and openq4-q3-bsp. The regenerated dashboard matched register 3d28558. H6 rule outcomes across the four variants total 5 implemented, 21 partial, 3 inactive and 1 blocked. No live verification credit. Reconvert both HUD sets and compare the staged campaign DLL with the linked build before grouped H26 Vulkan checks.

### H7 world audio

The ten presentation responsibilities here use the existing campaign and arena events. The release and OpenJK comparisons preserve the branches below. Native Q4 owns spatialization, emitter lifetime, sample choice within a shader and listener identity. JKX owns cue selection and timing. No new save fields or snapshot bits.

* **world-sound**. Follow G_SoundAtSpot to Galak's laser and Academy thunder, rail and flyby calls. Use an emitter at the supplied position, released after playback, as in the hilt path (718d2b904). Academy Boba deception footsteps still need their own trigger. In both w_force implementations the Seeker fires at its current orbit point (a928187bd). Send that position once through an instance event. Outcast general sounds use voice and Academy retains weapon. The sentry explosion (6610c63fc) uses the same fixed emitter.
* **world-speaker, ambient-sets, brush-sound-stage**. CG_Speaker uses tenths and symmetric random repeat timing. jkxSpeaker runs on new presentation frames, including predicted arena clients. Both campaigns and Academy MP select general, local and brush banks with last-definition replacement. Worldspawn changes feed jkxAmbientSet through the active view. Local sets follow the spectator target. Simulation time keeps pauses and saves coherent. Door and runner stages resolve start, loop and end at conversion. Audit other brush consumers separately. Outcast MP has no ambient set service.
* **moving-loops**. Both campaigns and Academy arena G_CheckMovingLoopingSounds keep blocked commands audible. Ground drift alone is silent. Probe flight (34adb7d95) additionally follows velocity. The second body channel avoids pain sound collisions. Academy arena R2 and R5 share the R2 bank with distinct samples. The Mark II sample was found only in Outcast. Missing motor bindings and unconverted rigs remain open.
* **custom-sound, fall-audio, stick-sound**. CG_CustomSound and registration resolve Academy female addressee variants before numbered fallback. The selected MP profile supplies the 15 base tokens (91e2d2cff). Only 12 of 43 Academy profiles have optional gasp. Arbitrary voice banks, campaign mod speaker tokens and nondefault variant caps remain partial. CG_EntityEvent checks survival on medium landings and defers pain for 500 ms after far falls. CG_MissileStick plays the registered charge attachment on AUTO after successful contact. The two campaign samples agree. Preserve established arena fall and campaign hilt behavior.
* **sound-tracking, flight-sound**. Q4 actor emitters follow the source and center the owning listener. Clear five tracker slots on lifetime changes and stale snapshots. Jump charge ends on release or cancellation and Rage uses its own channel. Check arbitrary replacement separately. The Outcast arena saberBackToOwner transition retains spin outside 512 units until crossing. Academy selects return hum immediately.

H26 should reconvert affected scenes, check SP voice, landing, charge attachment, moving probes and detachment, then follow a remote arena droid, release charge, die, respawn and switch spectator targets. Check both saber returns and one local and one remote Seeker shot without duplicate playback. Keep fixture evidence separate from audible results.

#### H7 source and fixture checkpoint

Release f2e050824 linked jkx-game_x64.dll SHA-256 CE9B890495E782B14934B5974F96A9251EA882F82DF720CC7AE310F64DA773C3. Fresh warm diagnostics reported no errors in the affected translation units. The combat policy target compiled the H7 voice, impact, tracker, return, motor and bank assertions. It passed alongside q3-raven-text and openq4-q3-bsp. Register 57cf1cd and the regenerated dashboard record 20 implemented and 13 partial rules across the four variants. No live playback credit. Reconvert scenes and verify the staged build against its linked module before H26 Vulkan checks.

### H8 effect lifetime

The source pass covers 11 responsibilities and 39 applicable variant outcomes. The client effect path is shared across the four variants. Native Q4 owns allocation, render handles and audio. JKX resolves converted names, trace endpoints, timing and attachment policy. No changes to shaders, existing enhanced trails, particle physics, campaign layout or snapshot fields.

* **effect-player**. PlayRunnerEffect (1ed333634, e2357ac81) resolves a declared choice before calling idGameLocal::PlayEffect. The campaigns submit directly. Outcast MP transmits individual pulses. Academy MP consumes replicated state on the viewing client. Client playback requires an accepted declaration and category. rvClientEffect::Play establishes time, loop and endpoints and Think adds the handle. This covers starting converted effects only.
* **effect-lifetime**. FX_Add advances active slots, FX_FreeMember retires them. The original full pool sacrifices slot zero. RegisterClientEntity rejects a new allocation at the shared client limit, preserving other owners. Keep this difference and test exhaustion separately. Inherited Stop left a pending binding until deletion and a graceful stop saved a negative start time with a declaration. Restore discarded the handle and Think could wait forever. Unbind immediately and retire an unstartable slot before the hidden-master gate. A valid hidden loop waits and a live stopped emitter may drain. Effect attenuation follows the bind list only. Check same-frame cancellation, two nearby owners and a save while draining.
* **continuous-effects**. InitMover packs channels and radius and CG_EntityEffects follows lerpOrigin. WriteMoverLight converts explicit light or color on supported movers. Event_SpawnBind sets the tagged light to local zero, including platforms already at their lower pose. Check cairn_reactor 174, vjun2 1333 and ctf2 71/220 after full scene conversion. No shipped Outcast arena example identified. Check brush midpoint sound independently of the light's origin.
* **effect-loop, looped-fx-restore**. Academy SP AddLoopedEffects services a due attachment once, then checks retirement. Both 50 ms jet slots and the 300 ms wrist slot keep separate deadlines. First actor Think reconstructs the remaining jump window from saved next time as in FX_CopeWithAnyLoadedSaveGames. Native client effects also restore declaration name and binding. Check renewed flight, cancellation and finite jump reload. Arbitrary portal scheduling and mutant Rancor breath require the relevant converted bolt and effect declarations. Renderer particle history is transient. In Academy MP d71d53e8 cg_event.c:1244 and cg_players.c:7879/8040 pass zero loop time. OpenJK cg_players.c:6085/6091 adds bladeEffect and bladeEffect2 loops. Reopen for a pinned repeating producer. No credit for inactive paths.
* **effect-delay, effect-curves, effect-emission, effect-sound**. rvSegment::Check schedules native births. Sprite curves and rotation (9e0c5de88, 295fa82c1) preserve converted envelopes. EmitSmokeParticles uses timed samples with birth-based age after bounce (f88d8c7cf). rvSegment::Handle and rvBSE::UpdateSoundEmitter use segment channels. The converter owns remaining template flags, portal delays, trajectory distance variance and attenuation/local-only routing. Compare a delayed portal effect, a bouncing trail and a terminating sound loop with H9 geometry before assigning further credit.
* **effect-collision, effect-death**. Native RunPhysics can bounce thermal chunks. jkxGlass::Fracture submits a single center burst and lacks the per-quad UV, delayed release and rebound required by CG_DoGlassQuad. H9 polygon and H11 glass owners must retain the pane surface through fracture and check delayed versus immediate impacts on both arena clients. Of 229 Outcast and 376 Academy effective EFX files inspected, only probehead in each title requested a death child. NPC_Probe_Pain tests the legacy separate head handle, absent on the converted GLM. Ordinary probe death is a different event. Native CheckTimeoutEffect exists but no converted timeout binding reaches it here. H11 debris conversion must distinguish the authored runner from normal probe death. Verify one child on natural expiry and none on impact kill. Raven clears FX_KILL_ON_IMPACT before expiry and uses the last position and a randomized direction. Native BSE samples expiry position and velocity. Keep these differences explicit.

#### H8 source and fixture checkpoint

Release 5be944552 linked jkx-game_x64.dll SHA-256 1B7290352E5F394428133B455ABB0BABEB48348E2C2168F69CF69B7181C04C6D. Fresh clangd 23.1.7 diagnostics reported no errors in affected translation units. The combat policy target compiled the cancellation, draining, hidden-loop, hitch and restore assertions. The BSP target exercised mover light naming, radius and color. Both passed alongside q3-raven-text and openq4-bse-particle-math. Register f634200 and the regenerated dashboard record 4 implemented, 28 partial, 6 missing and 1 inactive H8 rule outcomes. No live verification credit. Compare the staged module against the linked build and exercise the H8 checks above during grouped H26 Vulkan runs.

### H9 effect drawing

The eleven H9 rows cover 41 applicable outcomes. Forty have partial paths, one has no active producer. This records source coverage only. The related H8 collision review now includes both arena glass paths. Raven client primitives and OpenJK provide the drawing reference. JKX retains native Q4 render entities, BSE, enhanced trails, projectile lighting and replay ownership.

* **effect-bezier**. Compare FX_DisruptorAltMiss on the four client paths with HitScan (44d0504c7). SP rejects model hits here, MP permits non-damageable model hits. Both reject movers and damageable targets. Keep the existing prediction and actor visibility gates before emitting once. The normal-relative cubic ribbon uses sixteen segments and the two scrolling additive layers from gfx2.shader. Save its start time independently of weapon lifetime. Other moving control points and repeated remote events need separate checks in H10.
* **effect-cylinder**. The two thermal/shockwave cylinders match across the archives. The converter reads each radius pair, extent and lifetime. Preserve the fuse warning and skip repeated terminal snapshots. Independent client models outlive the missile. RB_SurfaceCylinder uses a minimum of eight sides with 40 at 2048 distance scale in SP and 32 at 1024 in MP. Check the two rings from near and far, mid-effect restoration and imports beyond this template.
* **effect-flash**. CFlash::Init and FX_AddFlash in both SP trees and the Outcast MP client sample distance and direction at onset. Academy MP supplies the explosion events through its client interface. A burst beyond 600 units is invisible. Below half facing, allow the close exception within 100. Apply quadratic attenuation. Unbound rvClientEffect::Play starts the 200 ms rocket wave or the DEMP2 pulse after 50 ms for 120 ms. Use a separate visual random sequence. Native additive view drawing respects reduced flashing and camera gates. Check side and rear views, cutoff, remote playback, and remaining concussion and vehicle producers in H10 and H13.
* **effect-polygon and effect-collision**. The old center burst (6abe292f4) lacked CG_DoGlassQuad motion. WriteGlassFaces now carries brush faces with the retail crackle material for both titles. Both arena conversion paths admit func_glass. Keep target, portal and collision order. Carry MP damage contact into the event when supplied. Send six floats through the existing unreliable PVS event envelope, leaving the hidden snapshot bit unchanged. Delayed local quads spin, trace, rebound, rest and fade. Old maps keep their break effect. H11 must check contactless pane-center substitution, local seeded jitter versus the original shared table and SP impact effects. Compare a player and remote observer, pause, stale removal and a load after breaking.
* **effect-tail and effect-oriented-particle**. PlayRicochet (f18f0412b, 2b5666448) feeds bowcaster_deflect and bowcaster_bounce_wall. BSE line evaluation follows velocity with a negative trailing length, while oriented quads use the surface basis. Do not reverse other generated lines globally. Verify remaining authored offsets, length curves and Academy quad inputs by producer.
* **effect-line, effect-light, effect-electricity and effect-trail**. Keep the disruptor line separate from its miss ribbon. Native PresentLight remains independent of view flash. Preserve PresentForceArc and indexed PresentTrail. Compare remaining overlays and beam endpoints in H10, shock branches in H12 and vehicle lights in H13. General EFX geometry beyond converted producers remains unverified.
* **particle-area**. In Outcast MP 85f5846, cg_main.c lines 1566–1577 comment out the sole CG_NewParticleArea loop. No game writer for CS_PARTICLES or matching arena key was found across 19 arenas. CG_ClearParticles and CG_AddParticles still run. Neither creates area snow or bubbles. Reopen for an active producer.

H26 requires refreshed native thermal and disruptor exports plus converted pane faces before matched Vulkan checks. Verify visible lifetime, scope misses, impact versus timer explosions, first and third person, duplicate suppression and transient cleanup in both campaigns and arenas.

#### H9 source and fixture checkpoint

Release 163f1a4f8 linked jkx-game_x64.dll SHA-256 E10190950CF81C38B396213159606053BCDD485DDD96E43955A3CDA4348755BE. The client and dedicated server linked. Fresh LLVM 23.1.7 diagnostics reported no errors in affected translation units. All four focused suites passed (JK2 combat policy including the H9 compile-time checks, Q3 BSP, Raven text and BSE particle math). The dashboard regenerated with no affected bindings outstanding. These checks do not exercise runtime media imports, event delivery or drawing. H26 must verify the staged build and the visual cases above.

### H10 weapon presentation

Review basis is Raven 85f5846 and d71d53e8, OpenJK 260c59c2 and JKX 44d0504c7, 2b5666448, f0cfbabbf and c37e909e1. The source findings below are independent of live verification.

* **view-weapon-motion**. CalculateViewModelTransform calls CalculateViewWeaponPos before native hide, muzzle rise and interpolation. The Q4 branch forced zero roll and yaw scale and applied turn lag. Both CG_CalculateWeaponPosition pairs reverse roll and yaw on odd legs and leave pitch positive. Use 0.0075 in campaigns and 0.005 in arenas for roll and pitch. SP drift uses 40 and half pitch. MP uses horizontal speed plus 40. Apply a quarter landing change over 150 ms down and 300 ms back. Raven compiles the separate stair dip out. Correct FOV height above 80 degrees in campaigns and 90 in arenas. Preserve converted offsets, lean, VR aiming and saber poses. OpenJK's optional viewmodel and bob cvars are later controls outside the pinned decision.
* **muzzle-charge and weapon-discharge**. Both CG_AddViewWeapon and CG_Player use the one-second sprite clock even when damage saturates earlier. The shared muzzle now applies random radius and rotation to all supported charging weapons. Convert radius to sprite diameter, scale DEMP2 by 1.75, and retain the enhanced light on its own clock. Local shake peaks at 0.3 in SP or 0.6 in MP, then falls to 0.1 or 0.2 after a second. Campaign third person participates. Arena world models and observer shots cannot shake the viewer. Keep the existing Fired audio and flash fallback. Check missing world joints and sustained repeater smoke separately.
* **remote-weapon-binding and weapon-pose**. CG_CheckPlayerG2Weapons selects current or followed equipment. SetSpawnId can leave an older valid reference on failure. ReadFromSnapshot now resolves the entire JK arena pair before adoption and clears both on a missing generation. Retry through the normal next snapshot. No new fields. Raise, putaway and PlayShot still play converted clips on the view animator. Explicit CG_MapTorsoToWeaponFrame frame-by-frame synchronization remains dependent on the hand animation export. Check follow, returning saber, death and respawn.
* **disruptor-beam and concussion-beam**. Preserve DisruptorPath and trace ownership. The shared line exporter reproduces primary width 4 over 120 ms in SP and 6 over 150 ms in MP. Preserve charged yellow overlay selection. The Academy alternate concussion shot now imports its own blue and violet lines and oriented ring. In d71d53e8 g_weapon.cpp and cg_event.c the ring starts at the muzzle and repeats every 64 units. SP draws the full line, MP ends at the last ring and adds disruptor smoke. Check the secondary sprite rotation, H11 hit and miss graphs, short shots and penetration with the native concussion-beam export.
* **target-beam, kothos-beam and beam-render**. Both SP archives supply identical default target effects. Keep custom keys, resolve info_notnull markers as well as moving targets, and respect independent OPEN and no-impact flags. Vjun2 has four marker, four train and four beam links. Kejim Base has 21 markers and 13 trains. Native BSE takes a single restitution coefficient for the impact sparks (0.325 versus 0.25–0.4) and the late tail fade table uses a fixed breakpoint. The Kothos heal pulse chooses a hand for the burst and independently for the paired lines. Use a presentation stream so neither choice changes healing. Refresh duelists and fixed-beam-assets before checking hand bolts, glow, impacts and live target motion. Arbitrary custom profiles and other ET_BEAM producers remain separate.
* **repeater-distortion and bolt-flight**. Only Academy MP requests the optional spun half-shell for the repeater secondary. Convert testboom.md3 through the arsenal export. CG_DistortionOrb and the Raven backend use a 256, 128, 64 or 32 pixel crop. Sample the corresponding square from native _currentRender. Advance the roll once per new frame. Keep cg_repeaterOrb off by default and honor cg_renderToTextureFX. Compare behind-camera removal, viewport edges and the capture orientation under Vulkan. Predicted and confirmed shots still use the same enhanced bolt layers, timing and cleanup. Verify remote charged layers before upgrading their status.

H26 needs refreshed assets, a matched staged build, both campaigns and both arena variants with first-person and remote views. Check alternating steps at fixed phase, long charges, shot replay and corrected endpoints. Keep the existing HDR bolt and saber comparisons separate from retail motion.

#### H10 source and fixture checkpoint

Release 7eeb0aed7 linked jkx-game_x64.dll SHA-256 9D31709153A7FDC4DDC9272EFDA83EDF3785B590B49688B4DDB94EEC403F1D11 and both executables. Fresh clangd 23.1.7 diagnostics reported no errors. The combat policy, Q3 BSP, Raven text and BSE particle math suites passed. H10 assertions cover motion, shake, charge diameter, hand selection, flags, ring endpoints, crop thresholds and paired model retry. The predicted hitscan and respawn harness passed with all 42 mutation controls rejected. The source register counts 13 implemented and 27 partial outcomes for H10, with zero outstanding block invalidations. Media imports, runtime appearance, remote replay and live Vulkan checks remain pending at H26.

### H11 impacts

- All four variants. The Raven blaster, Bryar, bowcaster and repeater impact graphs supply radii. The native projector takes a diameter. Bryar levels 2–3 and 4–5 select successively larger marks without the primary 1200-unit cull. The campaign-only guard excluded arena players. [WeaponImpactEffect](../../src/game/jkx/weapon/WeaponFire.cpp "idGameLocal::WeaponImpactEffect") now respects the caller's prediction gate and local view, actor attachments, surface flags and separate arena pellet projection. Keep the cooling material and enhanced sparks from ce55996c6. Check one accepted mark per ordinary bolt, two-layer effects separately and no actor scorch under replay.
- The four CG_DoGlassQuad paths share pane subdivision and animated geometry from 163f1a4f8. Campaign shards live 3500–4500 ms and a small subset terminates on impact. The secondary child respects no-impact surfaces. Both arenas keep six seconds and no child. Compare the SP child sprite mix and gravity after native glass re-export. Check startup and expiry across pause and stale entities.
- Both campaigns retain battlesuit feedback. Arena armor absorption uses a life-scoped direction event, Outcast origin or Academy victim PVS, and a view-local shell. Check rejected hits, remote visibility, expiry and respawn. Portable shield orientation and static use each game's materials. The native persistent field still differs from overlapping 50 ms lines. Exact odd extents require revisiting half-size replication. Check Academy glow separately.
- Lethal disruptor contact starts the model-space burn. Raven tr_shade_calc and the player render branches distinguish the Outcast arena shell omission from Academy smoke. Actor presentation removes fully consumed triangles on the current pose. Check world and body contacts, visibility, cleanup and restore. A late join without contact data retains the fade. NPC event replay and campaign screams need death media and lifecycle work.
- DeathFX binds ground droid and Gonk heights and sounds. Academy arena death broadcasts before corpse movement. Check high and low probe effects and remaining rigs. JK2MP lacks that NPC branch. Academy arena brush destruction already relays material and size through 7d5fca981. World conversion still needs generic SP chunk and JK2MP debris bindings. Check custom brush media, first bounce and timed removal before extending coverage. JK3MP vehicle surface smoke and detached parts require the MP vehicle owner's replicated component loss and attachment tags. Check a destroyed wing and the intermittent injury emission.
- In the pinned 85f5846 and d71d53e8 arena sources the flechette CG_SurfaceExplosion call is commented out and its MakeExplosion calls select models. No active sprite producer was found. Outcast CG_GibPlayer comments out the launches even after the blood gate. Neither blood trail has a live gib producer. Outcast haste has no retail grant and dust is uncalled. The corresponding OpenJK paths provide no new producer. Keep the earlier JKX repeater and thermal particle comparisons as supporting evidence only. Reopen if an active emitter is identified.

H11 batch evidence for `267051a17`. LLVM 23.1.7 Release client, dedicated server and JKX module compiled. Linked DLL SHA-256 `9F26A8A958F35B9AC51B4C181324602FE4C4A4DF40F75F9B420CDE112C3D602F`. Fresh resolver diagnostics found no errors. Combat policy, Q3 BSP, Raven text and BSE particle math passed. The predicted hitscan fixture rejected all 42 reversed controls. The dashboard regenerated with no affected stale blocks. These checks cover source decisions and fixtures only. H26 must refresh assets, match the staged module hash and check the visible cases above in Vulkan across both campaigns and arenas.

### H12 special effects

- Force Speed. JK2MP 85f5846 CG_Player lines 4536–4586 and 5523–5529 actively submit two previous render entities. CG_HasteTrail still has no PW_HASTE grant. The PW_SPEED producer was missing from this comparison. JK3MP d71d53e8 CG_Player stores positions and uses the current pose for both copies. Both arenas constrain spacing by velocity and use 100 and 50 alpha. JK3SP CG_AddRefEntityWithPowerups freezes a 75 ms image during Speed, long leap start and long leap attack. OpenJK adds the archived cg_speedTrail control to SP. JK2SP has no matching body trail. Keep the enhanced saber trail from 718d2b904 independent.
- [Actor presentation](../../src/game/Actor.cpp "idActor::Present") owns native transient models. Respect first person, mind trick, cloak, death and staleness. No new save or snapshot fields. The native converter emits a separate translucent diffuse declaration, including Outcast arena bodies without campaign fill. Verify duplicate-frame suppression, model swaps, fade after release, paired tint masks, supported diffuse surfaces and memory use with multiple actors. Cached rosters need fresh material exports.
- Combat camera. The orbit and deadline already existed in 88490c9e1. CG_MatrixEffect wraps on the first frame after a complete spin. Academy WP_SabersCheckLock2 uses the attacker clip duration, independent of the defender's release delay, at 0.75 speed. Apply one or two spins for the two supported Kyle pairings. Check landing cancellation, restored spin period and the camera takeover gate. The third pairing and vehicle enemy focus require their own combat producers.
- Both campaigns and Academy MP trace electrical arcs from posed joints. JK2MP retains overlay and crackle only. Compare native BSE taper and jitter against the bolt traces and verify arena NPC shock deadlines. Academy campaign Sight resolves free creature exceptions, projectile owners, key carriers and rank-three health bars. Check third person, neutral objects and unowned damageable targets. Keep the current arena observer depth and team rules.
- CG_AddRefEntWithTransportEffect highlights a living local player's dropped or returning unlit hilt. Both MP CG_General branches use bolt3 on a non-spinning return. The guiding hand remains on either flight leg. Keep the enhanced blade, check the yellow additive sprite against the original and clear it on loss or catch.
- Academy Boba_Precache enables nearby dust before an encounter begins. Trace eligible primary rocket and retreat bursts against the world with the original contact normal. Check a deferred spawn and absence outside the encounter. Custom player-as-Boba preload is outside the current character roster.
- Arena powerups. [Gear presentation](../../src/game/jkx/mp/ArenaGear.inl "jkxMultiplayerPlayer::PresentGearMP") attaches the Academy jetpack at the converted chest marker, shows accepted protection and powerup shells, lights flag carriers and updates Academy view-weapon electricity independently of body flicker. Protection uses an existing equipment flag bit. Check item pickup, power expiry, other instances, concealment, spectator and respawn cleanup. Compare shell distortion, jet exhaust and loop audio separately. CTY has no active match owner.

H12 batch evidence for `219847be2`. LLVM 23.1.7 Release client, dedicated server and module compiled. Linked module SHA-256 `3A2615D95D72B5590653D2B4911CEE053E27357C24DDBB341B5D8EFB7E4C891C`. Fresh resolver diagnostics reported no errors. Combat policy, material export, BSP, Raven text and BSE particle math passed. Register `d87c2be` regenerated the dashboard with no affected stale blocks. H26 must verify the staged hash, refresh media and check the above lifetimes and rendered images in Vulkan. No live credit awarded.

### H13 vehicle feedback

- Reviewed Raven 85f5846 and d71d53e8 and the OpenJK branches against the existing vehicle shots, seats and effects (909887a74, 121445e0d, 75649b4d1). The active split is between a campaign legacy walker, a configured Academy mount and an arena sentry. Keep weapon authority, physical axes, damage, existing projectile lighting and held saber rendering with their current owners.
- Both campaigns use CG_PlayerLegsYawFromMovement and CG_ATSTLegsYaw for the legacy rig. [DriveATST](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::DriveATST") turns Model_root from travel, reverse and held animation progress and offsets thoracic at the native command step. The configured walker retains its own gait. Outcast MP has a separate prerequisite. The player model owner must implement the CheatsOk-gated #mm command, G_PlayerBecomeATST and usingATST replication before a second client can check CG_SwingAnglesATST.
- Both MP clients use integer arc comparisons, positive ties and 361 degree wrap with the original 90 degree step in CreepToPosition. [TurretClientRunMP](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::TurretClientRunMP") converts the hinge rest pose and freezes on shutdown. Existing snapshot slots carry desired angles. Check remote idle, lock, release and shutdown against the retail target interpolation.
- Both Academy paths take [VehicleMuzzle](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::VehicleMuzzle") after muzzle obstruction checks. FireVehicleWeapon and CG_VehMuzzleFireFX emit per accepted socket. JKX broadcasts a world pulse for each accepted shot instead of transmitting the MP bolted bit mask. CG_VehicleWeaponImpact selects the weapon graph before ordinary actor and wall responses. Native contact prediction supplies the normal. Confirm local, remote and linked-bank counts under lag.
- The converter reads the named weapon graphs, including the immediate blaster/sparks child. The weapon profiles reference absent ships/bomb_launch, ships/ion_muzzleflash, ships/ion_blasterimpact and ships/yt_turbomuzzleflash. Check jobs/vehicles.txt for absent media and unconverted stages. The effect converter still needs secondary decals, cylinders, screen flashes and random delayed smoke. Check repeated audio, lifetime, orientation and culling against the original client.
- CG_BoltedEffects selects campaign speeder armor and turbo emissions. CG_VehicleEffects selects arena thrust, turbo, damaged and destroyed sockets. Native emissions sample the posed socket. Test fast motion, PVS loss, pauses, missing surfaces and continuous attachment. Detached hull fragments remain with the vehicle damage owner.
- Academy MP NPC_Begin resolves model2 before the vehicle droid default. CG_VehicleAttachDroidUnit uses positive X and roll from negative Y. An appended owner event replays with equipment on join. The campaign finds the socket but never populates m_pDroidUnit in either source tree. Check both X-wing droids, exposure, rear destruction and detach. Native suicide damage still needs an attacker credit comparison. CG_VehicleShouldDrawShields uses the absorbed hit before armor cost adjustment. The arena owner sends a PVS event to time the hull and droid overlay. Native cube reflection lacks the first stage's turbulence.
- H26 requires regenerated Academy vehicle profiles and actors, arena NPCs and matched Vulkan rider and observer captures. Check both campaign walker rigs, both sentries, linked shots against world and actors, boost and hull damage, late join, shield expiry and droid loss. No live verification credit here.

#### H13 batch evidence

- 456ece435, LLVM 23.1.7 Release. The linked and staged JKX module hashes both read `013700488ED94286A315617756D0B7223AE4604245DF6F5E415D07C2999257A1`. Fresh warm diagnostics reported no errors. Combat policy (including sentry arc, walker turn and vehicle emission assertions), Q3 BSP, Raven text, Q3 material and BSE particle math passed.
- The native vehicles and vehicle-actors jobs ran with Vulkan in the isolated charge-light profile. All 195 output paths matched the log. The profile and feedback checks covered 15 profiles, 13 weapon definitions at both damage scales, 17 shot graphs and the three X-wing attachment points. The export still reports four absent shot graphs, optional sb_revup audio and unconverted destruction primitives. Conversion data stayed in the fixture workspace. Refresh both vehicle jobs before H26. No map playback or network verification claimed.

### H14 text and layers

Nine responsibilities cover 31 registered title and mode paths. Four retain implemented status, 26 remain partial and one original path is inactive. This is the base for reproducing the graphical HUD in H15–H21. It does not establish a visual match.

- **Menu data and drawing.** Both releases load authored menu lists and item definitions. The native [menu export](../../src/tools/q3converter/Q3HudMenu.inl "ExportHudMenu") preserves layout fields for Classic. Academy label conversion now lives with the retail import. Both modes select their own title data. The [text painter](../../src/game/jkx/mp/hud/ArenaFont.inl "PaintArenaTextMP") uses retail atlas coordinates, advances and baselines for campaign and match consumers. Q4 handles picture drawing and unsupported glyph runs. Arbitrary retail menu scripting, selector measurements and complete mode-specific icon coverage remain open.
- **Campaign messages.** Compare both pinned cgame/cg_draw.cpp CG_Draw2D paths with cg_text.cpp. [Display commands](../../src/game/jkx/sp/camera/Interface.inl "idEntity::Event_SetDisplayText") wrap scroll text on arrival. The view moves lines at one pixel per 50 ms. Captions displace scrolling and center messages use a separate slot with title-specific timing and camera suppression. Native console output remains separate. Remote and mounted exit prompts need interaction-specific producers and correct exit bindings.
- **Arena messages.** The [client lookup](../../src/game/jkx/mp/hud/CenterPrint.inl "jkxClassicMatchHud::ServerText") expands server references using the recipient's language. Academy also accepts qualified references. Siege notices use existing map translation IDs. The local receiving player owns center text during follow, including the line limit, fade and scoreboard gate. Check unknown tokens, clipping and multi-client ordering.
- **Model views.** In Outcast 85f5846 code/cgame/cg_text.cpp the game text producers are commented out. OpenJK 260c59c2 removes them. CG_DrawTalk has no future gameNextTextTime writer, so the campaign head is inactive. Both MP cg_scoreboard.c flag paths reach CG_DrawFlagModel. Academy d71d53e8 codemp/cgame/cg_ents.c also passes a first-person carried objective to CG_DrawSiegeHUDItem. The [native preview](../../src/game/jkx/mp/hud/Model.inl "Draw3DModelMP") uses a separate render world with independent lighting, cleared at map shutdown. Check carrier model availability, flat fallback and icon toggles on CTF and Siege.
- **Layering.** [DrawHUD](../../src/game/Player.cpp "idPlayer::DrawHUD") keeps menus separate from Classic overlay admission. Compare the Outcast and Academy stats gates under zoom with arena death, score review and spectator ownership. H26 needs matched retail and Vulkan captures in both aspect ratios with Classic and Stock, including pickups, center text, camera takeover and unmodified gameplay effects. History includes 7ceb7e924, 121445e0d, a7959c8c8 and f77fdd653. Native animation, simulation, saves and network layouts are unchanged.

#### H14 batch evidence

- 04f3efec8, LLVM 23.1.7 Release. Linked and staged DLL SHA-256 `B0C5999F2ABDEA2411D9BD3EF048DA272985CE74ECE818995E8CD2C8780D0A77`. Fresh warm diagnostics reported no errors. Combat policy including all three H14 fixture groups, BSP, material, Raven text and BSE particle math passed.
- Native Vulkan conversion in isolated profiles verified both menu exports. Academy's initial server table pass failed on unrelated multiline Siege briefings. Reusing the 119 existing Siege map references fixed the export. The repeat in bespin-budget passed `tools/tests/jkx_classic_assets.py --menu-root .tmp/jkx/hud-check/h14/bespin-budget` for layouts, both font atlases per title and 66 Outcast plus 234 Academy server references across four languages. German Outcast omits SVINGAME_VERSUS.
- The exports remain isolated. Refresh Classic menus and arena text through the maintained publishing steps before H26. No live match, campaign or screenshot equivalence claimed.

### H15 meters

The four pinned cgame paths agree on first-person impact scaling. Both multiplayer releases agree on health coloring. The meter artwork, timings and mounted resource rules require separate paths. This review supersedes the earlier missing arena mount and gauge findings. History includes 88490c9e1, 6c005f697, 62a302064, 94550ff67 and 04f3efec8.

- **Dials.** [Outcast](../../src/game/jkx/jk2/hud/ClassicHudJK2.cpp "jkxClassicHud::DrawHUDJK2") and [Academy](../../src/game/jkx/hud/ClassicHudJK3.cpp "jkxClassicHud::DrawHUDJK3") draw the viewed character's resources using converted Classic artwork. The 200 ms campaign ammo highlight is separate from arena tints. Outcast MP toggles its low armor tick after 100 ms. Academy samples the old flag before advancing its 400 ms clock. The Academy campaign overcharge pulse is distinct from the multiplayer saber warning. The latter follows BG_EnoughForcePowerForMove and EV_NOAMMO on eligible kata and movement inputs without treating replay as a fresh event. Check throw denial, small odd maxima, remote follow, infinite ammo and authored bounds in H26.
- **Health and hit feedback.** CG_GetColorForHealth and CG_ColorForHealth agree on half absorption. The [arena gradient](../../src/game/jkx/mp/hud/ClassicHud.cpp "jkxClassicMatchHud::ColorForHealth") applies to numerical team rows and the optional viewed reticle. For all four variants CG_DamageFeedback and CG_OffsetFirstPersonView scale the blow by remaining health, clamp to 5–10 and apply 100 ms deflection followed by 400 ms return. [DamageImpulse](../../src/game/PlayerView.cpp "idPlayerView::DamageImpulse") reverses the incoming vector for attacker direction and keeps zero hits centered. The transient view offset expires independently of weapon recoil and resets on restore. Q4 retains directional effects, screen blobs, firing feedback and vibration. Compare shield-only and mixed MP damage, including multiple hits in one snapshot, before closing hit feedback.
- **Campaign mounts.** Outcast 85f5846 cg_draw.cpp CG_DrawCustomHealthHud and Academy d71d53e8 CG_DrawEmplacedGunHealth use different denominators. [Seat health](../../src/game/jkx/sp/hud/Vehicle.inl "jkxClassicHud::DrawClassicEmplaced") uses the rider for a protected gun. [Mounted gauges](../../src/game/jkx/sp/hud/Vehicle.inl "jkxClassicHud::DrawVehicleHud") retain distinct legacy walker normalization. Academy speeders use the inverse armor ratio, one ammo bank and a 400 ms turbo flash. Compare original AT-ST frame art separately.
- **Actor bars.** Academy SP rebuilds the visible list from the active view, with a separate debug gate. Compare Sight and debug visibility against CG_ClearHealthBarEnts and CG_Player. In MP [projected bars](../../src/game/jkx/mp/hud/ClassicHud.cpp "jkxClassicMatchHud::DrawHealthBar") distinguish the pilot's authorized Siege rows from the targeted hull. Check replication on entering visibility after damage.
- **Academy arena.** CG_Draw2D consumes depleted cloak and jetpack values from the viewed equipment lifetime. Current E-Web health stacks beside them. CG_LocalTimingBar belongs to the local dispenser user only. CG_DrawGenericTimerBar follows crosshair eligibility and uses the original position above the meter, which moved in OpenJK. [Arena mounts](../../src/game/jkx/jk3mp/hud/Gauges.inl "jkxClassicMatchHud::DrawVehicleHudMP") consume replica seat, speed, shields and hull. The seat snapshot owner must replicate bank rounds and mutable links before remote clients can display them. Test both seats after a shot, recharge and link change. Damage diagrams, ammo warning and link audio remain open.
- **Hacking blocked.** Academy g_trigger.c supplies hackingTime and hackingBaseTime for usetime, capped at 60000 ms. Q3Convert rejects those timed triggers. The Siege trigger and replicated player state owners must provide admission, cancellation and both times. Check held use, interrupted aim, release, completion and respawn before displaying CG_DrawHaqrBar. The dispenser timer is unrelated.

#### H15 batch evidence

- d6db5d2e4, LLVM 23.1.7 Release. The linked and staged JKX game DLLs both hash to `686E16B61C920B9E9A8F9799AE5F2D7EBC9F822BC321FD2F6A5242BDEF5A4853`. Fresh warm diagnostics reported no errors. Combat policy (including all four H15 fixture groups), BSP, Raven text, material and particle math passed. The ten responsibilities account for 26 outcomes, nine implemented, sixteen partial and one blocked. Runtime verification stays separate.
- Vulkan native conversion in the isolated Bespin profiles passed the two layout checks, 66 Outcast and 234 Academy server references, low shield tick and Force warning sample checks. Published the H14 fonts, server tables and layouts plus the new meter dependencies into the existing installation. The installed media check first exposed a legacy Western text decoding assumption and missing network icons. Both native roster jobs exported their 28 and 43 profiles. Only the missing icon declarations and shared image were published from those jobs. Existing absent voice cue warnings remain outside this check.
- `python tools/tests/jkx_classic_assets.py` passed 486 Classic and objective references in each of 15 languages, 26 Academy rectangles, 102 menu keys per retail language and 105 materials. The H15 isolated exports are under `.tmp/jkx/hud-check/h15`. H26 still needs gameplay, original HUD comparisons and remote observation. No stock map was run.

### H16 inventory

- The campaign CG_NextInventory_f and CG_PrevInventory_f paths both open the selector before advancing. [InventoryCommand](../../src/game/jkx/hud/ClassicHudJK3.cpp "jkxClassicHud::InventoryCommand") and [DrawInventorySP](../../src/game/jkx/hud/ClassicHudJK3.cpp "jkxClassicHud::DrawInventorySP") use the seven original stack identities including keys. Preserve the delayed switch between strips, count positions and use restrictions. Outcast and Academy retain different strip heights. Both MP CG_Draw2D paths prioritize weapons over inventory and inventory over Force on ties. The local accepted holdable path advances after consumption and Academy E-Web loss starts from cleared selection.
- CG_ItemPickup compares weapon numbers in the active retail table. A newly acquired campaign saber wins even with automatic switching disabled. An equipped saber always stays selected. Safe mode rejects the four explosives plus the Academy SP concussion rifle. Both MP games permit the latter where available. JKX uses the original cg_autoswitch preference (0 off, 1 safe, 2 best). [SelectPickupMP](../../src/game/Player.cpp "idPlayer::SelectPickupMP") evaluates userinfo after the server grant to avoid a speculative weapon switch. No new snapshot or save fields. The retained UI still binds the SDK preference. The settings owner must expose the original three labels and check left, right and confirm against the arena cvar.
- Both MP CG_DrawAmmoWarning bodies are disabled by preprocessing. The previous Outcast red message was extra JKX text. Retire that decision against the enclosing player draw and retain the prior block in history. Campaign warnings, enhanced meters and hit feedback remain independent. CG_GreyItem checks only opposite enlightenment alignment. The viewed side chooses the disabled retail material and 150/200 tint through native item presentation. Check remote side updates when following.
- Outcast prints pickup text. Academy retains the line for five seconds independently of the icon. Kyle's weapon lock replies share a local voice deadline with jumping and powers. Academy references the same recordings but its base archives lack them. Keep this audio dependency with the campaign media owner and check the three source names before enabling it. Both campaigns use their own optics samples. Arena medpac and seeker use request their original sounds. Local pickup pulses last 200 ms. Academy draws the 48-unit pickup at 573,300 for three seconds with a final fade, subject to weapon selection and scoreboard suppression.
- Source comparison spans Raven SP cg_event.cpp, cg_main.cpp and cg_weapons.cpp plus arena cg_event.c, cg_draw.c, cg_ents.c and ui_main.c. OpenJK retains the selector order and the disabled arena warning. The JKX inventory, item attachment and timing paths descend from 9779e1f9f, 51cd3ab6d and f7d937d11. Retain the current native presentation and enhanced effects. H26 must compare both campaign strips, selection changes during respawn, blocked and predicted pickups, script grants, equipment exits, spectator alignment and CTF events outside idItem. Remote selection media, console notices and complete weapon and Force strip animation remain partial.

#### H16 batch evidence

- JKX 873b85e16 and register 5a99f34. The eleven responsibilities contain 33 outcomes across the four variants, ten implemented, 22 partial and one inactive. Source review and dashboard regeneration left zero affected stale targets. No new gameplay verification credit.
- LLVM 23.1.7 Release and warm diagnostics passed. Both linked and staged JKX modules hash to `4B753EFA1E40C790F210DEC3AF2087BA6A991B28BBE59F38E64592AB6BDBEB82`. Combat policy including four H16 fixture groups, BSP, Raven text, material and particle math passed.
- Native Vulkan conversion in isolated profiles exported both campaign feedback sets, both arena rosters (28 and 43), both deployable sets and the Academy HUD. The first Outcast export refused existing clearance images. Repeated with the existing outputs parked and restored, confirming all old text entries survived. The first localization check exposed the occupied Forcefield ID, missing French batteries and thirteen older objective lines. The final package passes `python tools/tests/jkx_classic_assets.py` for 579 keys in each of 15 languages, both Classic layouts and 118 Academy materials including 78 shared images. Verify the original Academy choice prompt line breaks during H26 alongside the selector and pickup scenarios. No maps launched in this batch.

### H17 powers and targeting

- **Active powers and pickups.** Raven's Academy campaign disables the duration loop and draws Rage recovery at (96,400). Outcast SP has no equivalent row. Both multiplayer paths now draw from the viewed player's powers, outside zoom. Outcast starts at (96,400) and Academy at (160,332). Instant healing has no fabricated duration. OpenJK enables Academy's disabled holocron caller. JKX follows that change. Q4 flags have no countdown. The other four temporary items use their own expiration times after the timer, radar and team layout. CTY and split-screen layouts require those game modes.
- **Rank and icons.** Both arena clients consume the mastery and team state on a new life or change, and request the existing Force menu for invalid choices outside demos or other menus. This adapts the retail nfr event. MP session ownership still lacks the separate first-selection signal. Check a fresh unconfigured join as well as over-budget requests. Team, Master, Power Duel, chat, connection and voice sprites use native icon lifetimes. Siege class badges still need converted class media and team checks.
- **Reticle.** The player keeps native traces, skeletal confirmation, concealment, visibility and interaction queries. Classic resolves ten Outcast choices and OpenJK's expansion of Academy's single release choice to nine. Fixed offsets, pickup scale, Force mover tint and Academy linked camera and usable pickup hints share the actual view and eligibility checks. Check preview controls, scripted use targets and per-vehicle reticles against the authored shader names. The converter still needs those vehicle bindings.
- **Rockets.** Campaign weapon acquisition and predicted multiplayer acquisition remain independent. DrawHUD projects the accepted target into the camera and shares wedge placement, completion pulse and positional cues across four variants. Check target loss at the edge of campaign slack, where JKX retains a one-second grace. The Academy vehicle helper reads host weapon banks. Remote targets and deadlines require vehicle replication. No additional snapshot fields or save data.
- **Optics.** Classic media import resolves actual PK3 image leaves, shader layers and lock sounds through the native converter. One scope rotation covers 80 degrees in campaigns and 50 in arenas. The overlays read live ammo, charge, yaw, battery and zoom state. The earlier multiplayer binocular and superseded-weapon guards remain in effect. The light meter still needs a compatible brightness sample. Academy alone lacks the Outcast amp mask, bracket and side-bit art. Check goggle transitions separately from scope and binocular masks.
- **Qualification.** At H26 compare the original HUD at 4:3 and widescreen, including first and third person, zoom cancellation, lock reacquisition, a followed opponent, remote power expiry and loss of visibility. Preserve enhanced saber, projectile and lighting paths during this comparison.

#### H17 batch evidence

- Release d3528dcae with LLVM 23.1.7. Fresh resolver diagnostics reported no errors. Linked and staged module SHA-256 `F164E2B2B46AD70B7D6BFA3444EB026E0696DEC47CD724E2689446A48076AA81`. The scope uses the same reserve capacity as the weapon including Siege doubling.
- Combat policy including all four H17 groups, Q3 material, BSP, Raven text and BSE particle math passed. The native Vulkan conversion runs exported 40 Outcast and 30 Academy targeting materials and six lock sounds. Both staged layouts, image and cue references and 15 languages × 579 Classic keys passed. No duplicate targeting names found in the staged and tracked Classic material sets.
- Register 2e7412c covers 12 responsibilities and 28 applicable variant assignments. The targeted block refresh ended with zero affected reviews. The map-based Vulkan checks above remain pending. Asset checks do not establish visual parity.

### H18 campaign screens

The campaign paths below use Raven JK2SP 85f5846 and JK3SP d71d53e8, compared with OpenJK 260c59c2. Neither arena enters campaign notices, credits, mission statistics or the SP pickup presentation. MP item and intermission owners remain independent. Git history 04f3efec8 establishes the imported HUD font path. f04c8c80c and 4245b704f establish the campaign counters.

- **World pickups.** The Q4 item still owns the collision hull, renderer submission, pickup eligibility and hide/restore. JKX selects the campaign visual pose, holocron lift and yaw, locker pitch, sprite and saber shell. Authored racks already include their rotation. Both releases use −75° for the locker branch. Later OpenJK Academy special saber adjustments differ. Academy flag 64 suppresses the glow. Sight skips the icon path. Missing retail icon dependencies including Academy Force gems and the battery retain their model. Check pickup, respawn, save restoration and reveal transitions with both simple item settings.
- **Notices.** The shared Classic layer reads the pending objective and learned power separately. Outcast draws the datapad row at 320 and optional rows at 25 unit intervals. Academy draws the objective line at 30. Both measure OCR_A and paint ERGOEC. OpenJK Academy moved to 20 with medium measurement. Outcast retains optional left alignment. Check simultaneous changes, hidden updates, datapad entry and expiration. No arena notification state feeds the campaign rows.
- **Results.** A native objective failure can occur while alive. Explicit failure supersedes the campaign death deadline. Academy waits for the camera to release control. Q4 owns input, fades, save restrictions and reload. The original clickable Academy failure menu and exact background remain open. Check failure, camera exit and respawn in both campaigns.
- **Outcast completion.** CG_MissionCompletion is gated by cg_missionstatusscreen. The outgoing player captures the actual secret, weapon, accuracy, Force and saber counters. Only the loading GUI consumes them, before handing persistent data to the new player. No saber use hides both lower columns. Academy has separate mission selection. The summary uses native loading text and a panel. Compare its background, type and placement to retail before claiming visual equivalence.
- **Credits.** ICARUS SET_CLOSINGCREDITS activates the game view, independent of the menu credits page. The native converter reads CREDITS_RAVEN, capitalizes titles, sorts names by surname and resolves grouped rows. Both releases use one second in, two held, one out and fifteen seconds per screen of scroll. World state supplies the start time. Only Academy chooses music from LIGHTSIDE_OBJ failure. CG_DrawInformation is the neighboring loading routine, not a second trigger. Check cinematic skip cleanup, loaded scroll continuity, music ownership and final disconnect with the authored endings when those maps are available.

#### H18 batch evidence

- Release b760f1d60, LLVM 23.1.7. Fresh resolver diagnostics reported no errors. Both linked and staged JKX modules hash to `F1F755E1558DC144862C5017CD5D5CB8D14139A94D111BFB4AC001F3F964C239`. Combat policy including pose, notice, result and roll timing, BSP including both closing-credit script variants, Raven text, material and particle math passed.
- Native Vulkan conversion exported 39 Outcast and 33 Academy item icons, 17 and 18 credit cards, 210 and 222 scroll rows respectively, and both Academy music choices. The first Outcast run detected a battery icon collision. Separate item image paths passed re-export. Both layouts and 15 languages × 609 Classic and objective keys passed without fallback after CJK subset regeneration.
- Register 320dc8d updates five responsibilities, nine applicable assignments and the dashboard. No pending target invalidations in the affected block refresh. The converter runs validate media only. Campaign transitions, failure controls, credits and item appearance still require H26 gameplay checks.

### H19 match overlays

**Source review.** Raven Outcast 85f5846 and Academy d71d53e8, SP cg_draw.cpp CG_DrawTimer and MP cg_draw.c, cg_scoreboard.c, cg_event.c and cg_localents.c. OpenJK retains the SP timer and restores a graph alongside Academy's disconnect path. JKX 64280932b and ee3727137 established the shared arena layer and native match publications. H19 keeps those consumers separate from campaign HUDs.

- Both campaigns read simulation milliseconds from SingleView. The optional [clock](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::DrawCampaignClock") draws minutes and two-digit seconds at the original 635,2 anchor. Native diagnostics retain their own positioning.
- Both [boards](../../src/game/jkx/mp/hud/ClassicHud.cpp "jkxClassicMatchHud::DrawScoreboard") use the authored button backing and headings at 86, first row at 118, 25 or 15 pixel rows, local rank tint and overflow slot. Preserve JKX scrolling and ping. Local identity survives following. Check compact teams and the final pinned row. Remote Outcast losses, review-ready and optional duel health need replicated values from match rules. Academy Siege class icons need classShader media. Awards, board release fade and post-rotation winner retention remain open.
- Spectator and opponent overlays resolve registered contenders or reciprocal private opponents. Academy adds Power Duel roles and compound head selection. Outcast uses its warmup cues. Academy retains the native managed countdown where the original server disabled warmup. Check follow changes, queued spectators, team ties and intermission against both clients.
- The accepted snapshot supplies local ping and sequence gaps. The graph uses separate 128-entry frame and snapshot histories with 300 and 900 ms ranges. Disconnect remains independent. No transmitted SNAPFLAG_RATE_DELAYED exists, so duplicated user commands never color a column yellow. Preserve the existing numerical readout and native diagnostics.
- The client formats supported weapon, suicide and telefrag messages with the reported scores before the next snapshot. Generic native feedback remains for unrepresented causes. Alternate weapons, gender, Force, master status and environmental methods require richer death events. Both original score-plum producers were disabled. Preserve optional Q4 delivery and Raven digit animation when explicitly enabled. Check recipient, visibility, stacking and fade.
- Outcast game/g_main.c UpdateTournamentInfo requires ui_singlePlayerActive. Only UI_StartSkirmish sets it in the retail UI and the shipped menus do not start that path. The console entry and games records still depend on the skirmish UI. Verify ordinary multiplayer review creates no local record. Connection and download screens remain with native session UI.

**Qualification pending.** H26 should compare Classic and Stock, both SP timers after restore, remote duel and team play, packet loss and spectator changes on Vulkan. No campaign save or multiplayer wire changes.

**H19 batch checks.** LLVM 23.1.7 Release and five focused fixtures passed (JK2 combat policy including clock, row, lag and score vectors, Q3 material, BSP, Raven text and BSE particle math). Staged and linked game DLL SHA-256 `AFD1B12E35B341042E1E3C3D5D21BF3B0590501D89F7644C2A23DE6B64E8CCA9`. Fresh resolver diagnostics returned no errors. Vulkan converter runs exported 84 Outcast and 167 Academy portrait bindings. The original Academy speaker definition retained SHA-256 `A439914F83AF0A045EB8D8B25F96011F641750C7FBDBB9173499D064CA6D8764` after publication under separate multiplayer names. Classic asset checks passed both layouts, 616 keys in each of 15 languages and 118 Academy materials. Arena catalogs checked 192 Outcast and 234 Academy references with known empty translated strip entries using English fallback. These are asset and deterministic checks only. Live gameplay remains pending at H26.

### H20 communications

**Coverage and boundaries.** The two SP command tables register tcmd. Both original CG_TargetCommand_f paths require a positive slot and forward gc. Neither campaign has a game-side receiver, including after OpenJK changed the forwarding path. Leave both inactive. All other H20 decisions have multiplayer scope. Compare Outcast 85f5846 CODE-mp and Academy d71d53e8 codemp against OpenJK, JKX D3 097d2bdd1, H0 7ceb7e924, H19 0371fd552 and native QuickChat from 22159d559. Q4 owns input dispatch, reliable routing, chat history and announcer channels. JKX owns command meaning, styling and the time gates below.

- CG_CheckLocalSounds samples rank transitions and time and frag warnings under a strict three-second gate for the current player or spectator target. Both releases use red's score for the team comparison. Academy and OpenJK comment out individual lead sounds. Do not invent missing recordings. [Buffered cue playback](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::PlayAnnouncerSounds") uses the strict 750 ms gate for Raven buffered announcements, with 19 usable slots. Keep extra Q4 speech and managed matches. Test simultaneous flags, overtime, pause and switching follow targets separately.
- [Chat delivery](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::PrintChatLine") retains moderation and team-only filtering. Outcast keeps the existing four-line enhancement. Academy wraps at 550 virtual units using the current font, keeps five messages in arrival order, and uses cg_chatBoxHeight or 475 on the board. Verify local and remote chat, UTF-8 wrapping and sound once per delivery. Classic vote rows use the native proposal, bindings, tally and deadline. Team vote state exists on the host. D4 owns remote ballot transport, to be checked with two teams before exposing remote tallies.
- [Private commands](../../src/game/gamesys/SysCmds.cpp "Cmd_ArenaTell_f") use the reticle's 1000 ms window. tcmd retains the positive-slot quirk. Ordinary tells allow zero. Outcast adds voice tells and taskSuicide, a fixed chat line. The commented ten-second attacker expiry is inactive. The server validates the latest damage source by spawn and instance, including armor hits. Existing reliable widths carry a reserved private recipient (255 and spawn ID -1) and an Outcast attacker voice request. Both endpoints need these new meanings. No new snapshot or save fields. An intervening hit before server receipt can change the target. D3 should compare lagged replies and independently check spectator and Stock aim.
- Outcast CG_NextOrder_f advances through the seven team tasks, skipping retrieve and escort when the corresponding flag is home or dropped. Select a member or everyone, flush a pending CTF order on selection change or strictly after three seconds, and reject replaced recipients. The direct and pending retrieval lines differ. The five taunt aliases retain the rejected kill_guantlet spelling. Confirm and deny have no active accept window. There is no Q4 button gesture equivalent here. Check leader loss and flag return. CTY needs its own match rules.
- Outcast CG_Init leaves CG_LoadVoiceChats commented out. The shipped archives contain no .voice banks. No decoded order reaches the 1000 ms buffer or opens the response head. Academy has no response-head call either. The strict 2500 ms CG_DrawTimedMenus condition therefore cannot close the independent Academy voice picker.
- Academy IN_VoiceChatButton and UIMENU_VOICECHAT open the team-mode [voice picker](../../src/game/jkx/jk3mp/hud/VoiceMenu.inl "DrawVoiceMenuJK3MP"). Read the shipped ingame_voicechat.menu action and label order in native conversion. Preserve the 10,100 panel, original box texture, scrolling title stages and 30-unit rows. Six categories expose 28 calls. UI_Chat_Spot_HandleKey tests a fifth choice, but no spot_05 item exists. Pointer, number keys and focused selection share the same voice_cmd whitelist. Preserve the existing Q4 radial wheel. Check mouse, controller, Escape, team-only headset audio and world playback on Vulkan at H26.

**H20 batch checks at 3e425b0d5.** The LLVM 23.1.7 Release build and five focused fixtures passed, including the chat, tell, voice selection and sound checks in the combat policy fixture. The staged and linked game DLLs matched SHA-256 `4F72F2E4B298A3D1A7D8AD82E90FD0DE9AF22AAAE25ABDA5545F09BD82897B0B`. Both native arena text exports passed. The staged Outcast and Academy announcer sets contained 26 and 20 readable nonempty WAV clips respectively. Classic checks covered 616 keys in each of 15 languages, both HUD layouts, 192 Outcast and 234 Academy server references, and the Academy menu's 28 commands and 42 labels in four retail languages. H26 still needs live Vulkan checks for placement, input, recipient changes and sound playback.

### H21 team and objective displays

**Scope and ownership.** Compare Outcast 85f5846 (code, CODE-mp), Academy d71d53e8 (code, codemp) and OpenJK 260c59c2. Neither campaign has an arena team report, CTF event feed, Siege character chooser or a CG_DrawAutoMap call. Keep the existing campaign objectives, map HUD and vehicle gauges independent. Rechecked JKX D8 (2021480bd), D10 (adaee0312), spectator cleanup d9c52410b, H19 (0371fd552) and H20 (3e425b0d5) against the current consumers. H21 records 17 outcomes across 13 responsibilities. Three are implemented in source, 13 remain partial and one requires renderer work. These are source judgments pending the H26 playback checks.

- **Team reports.** Both CG_ParseTeamInfo and CG_DrawTeamOverlay paths consume reports in transmitted slot order. Preserve the upper-right placement for value 1, eight eligible rows, title-specific text limits, team color strip, weapon and health colors. Q4 owns accepted status and location visibility. [DrawTeamOverlayMP](../../src/game/jkx/mp/hud/Team.inl "DrawTeamOverlayMP") uses only available information. The Academy release disables the upper-right call. OpenJK restores it and JKX retains its enabled default. The native report omits the powerup mask, so remote icons depend on a current snapshot. Check mixed visibility, slot replacement and variable width locations in both arenas.
- **Flags.** [DrawFlagStatusMP](../../src/game/jkx/mp/hud/Flags.inl "DrawFlagStatusMP") shows the enemy flag first and the crossed home flag second. Outcast advances across the screen and Academy advances upwards. Keep the scoreboard models and extra JKX carrier names. Both titles use the existing reliable DB envelope with nine appended event values for CTF notices. Clients and server must match. [PrintCTFMessageMP](../../src/game/jkx/mp/hud/FlagMessage.inl "PrintCTFMessageMP") separates a timeout from a manual return and carrier frag. Preserve the opposing-flag pickup sound gate and replace capture audio on a tie or lead. Test duplicate pickup and return cues against Stock and Classic and check scorer slot reuse. CTY and neutral-flag rules remain outside these two-team displays.
- **Saga.** Outcast CG_InitSagaMode reads a bounded .saga file in GT_SAGA. JKX D8 already moved that step to [ReadSaga](../../src/tools/q3converter/Q3Arena.cpp "ReadSaga") and the shared group reader. [ObjectiveMessageMP](../../src/game/jkx/mp/ObjectiveNotice.inl "ObjectiveMessageMP") uses the winning side and viewer-specific objective, then the viewer side and win/loss for a round. Outcast prints to the console and Academy uses a HUD notice. Preserve authored sound playback. Test malformed groups, absent text and missing prototype fallback sounds with an authored Saga fixture. The generic compiled-map fallback still differs from silent retail omissions.
- **Academy radar.** [DrawSiegeRadarJK3MP](../../src/game/jkx/jk3mp/hud/SiegeRadar.inl "DrawSiegeRadarJK3MP") filters the living local team or mounted view. Check ally yaw, altitude, vChatTime, marker reveal and completion after side changes. [SetRadar](../../src/game/jkx/jk3mp/SiegeTarget.cpp "jkxSiegeTarget::SetRadar") publishes authored start state and toggle bits separately from the completion masks. Refresh converted Siege entities before testing markers and late join. Visibility outside the snapshot and player-to-vehicle missile warnings need network ownership data. Test pilot and guide identity before sounding an alarm. The fighter brackets still need the enemy damage panel, one-second hold, two-second fade and asteroid threat data. CG_DottedLine belongs to later OpenJK lead assistance.
- **Automap dependency.** Academy cg_view.c CG_DrawAutoMap requests an elevation-filtered wireframe view. The renderer and input owners need an RDF_AUTOMAP equivalent, height adjustment, independent yaw and zoom. Check two floor heights, dead and following views and restoration of the main camera. Keep the radar independent of this disabled-by-default view.
- **Siege timing.** Native match-relative elapsed time drives [DrawSiegeClockJK3MP](../../src/game/jkx/jk3mp/hud/SiegeClock.inl "DrawSiegeClockJK3MP"). The first switched round counts up. The time to beat and ordinary limited rounds count down. A queued local spawn ID gets the reinforcement countdown in the same ui/hud.menu mp_timer slot. The scaled radar reserves space above the clock. The queue cvar is replicated to all clients. Verify pause, late join, slot reuse and side switch.
- **Siege classes.** Use `ui_opensiegemenu ingame_siegeclass` on an Academy Siege map. [DrawSiegePageJK3MP](../../src/game/jkx/jk3mp/hud/SiegeMenu.inl "DrawSiegePageJK3MP") follows ui/jamp/siege_class.menu coordinates, with native rendering and input. Tab changes team, 1–6 choose a class, the wheel selects objectives, Enter submits siegeclass through existing server admission and Escape cancels. The base class and ordinal select the portrait independently of the unselected icon. The native export binds retail .siege, .team and .scl data, including two-stage highlights from gfx.shader and four retail languages. Confirm positions and text wrapping against retail at H26. The class page still needs automatic menu entry, complete equipment feeders, spectator and auto-team controls, and menu focus transitions under H22. Test both observers and rejected team requests.

**H21 batch checks at 88b4b9264.** LLVM 23.1.7 Release and five focused fixtures passed, including native team column, flag, radar, clock and class-order assertions. Fresh diagnostics reported no errors in the affected translation units. Staged and linked game DLL SHA-256 matched `EFD9930F0DC16FC44FDDCC80DD03987035BB9270151FF5B512D2B2518A5C882B`. The two arena receipts matched 51 Outcast and 186 Academy outputs. Both Classic layouts passed. Checked 36 team class portrait bindings, 34 objective graphics including layered outlines and 84 Siege strings in each of four retail languages. Verified all 15 packaged JKX language files against their inputs. Converter checks used Vulkan utility mode. H26 still owns in-match visuals, native event playback, observer visibility, side changes and menu input. Existing compiled Siege maps have not been refreshed for marker tests.

### H22 menu runtime

H22 reviews 14 menu responsibilities across the four variants. The new mappings refine 24 existing partial outcomes. Keep the remaining native and unavailable branches separate. No score increase or runtime certification follows from a key binding.

- **Routing and return.** Follow Raven 85f5846 and d71d53e8 UI_KeyEvent, Display_MouseMove, Item_SetFocus and Item_HandleKey through OpenJK 260c59c2. Rechecked JKX b760f1d60, 3e425b0d5 and 88b4b9264. [ProcessEvent](../../src/framework/Session.cpp "idSessionLocal::ProcessEvent") keeps console and native GUI precedence. The arena editor inhibits commands and consumes presses and pointer movement. The campaign still gets mouse motion and attack via usercmd. Key releases continue through native input. [HandleESC](../../src/game/Game_local.cpp "idGameLocal::HandleESC") routes active pages before pause. Check that closing, dying and changing maps return control without a repeated action.
- **Campaign.** [MenuKey](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::MenuKey") sends both titles to [datapad navigation](../../src/game/jkx/sp/hud/Datapad.cpp "jkxDatapad::MenuKey"). Outcast and Academy differ in tab order and dismissal audio. Academy skips completed missions, unavailable weapons and ineligible powers on hover, traversal and acceptance. The mission galaxy and markers change over 20 steps of 25 ms. Escape on tier pages differs from Back. Academy saber Escape applies the edit while explicit cancellation discards it. Check control shape and highlight timing against ui/saber.menu and all three mission tiers.
- **Arena.** [Force editor](../../src/game/jkx/mp/ForceMenu.inl "Cmd_ForceMenu_f") validates local ownership, focus and click bounds before editing either draft. The Academy [voice page](../../src/game/jkx/jk3mp/hud/VoiceMenu.inl "Cmd_VoiceInputJK3MP") distinguishes a blank row from an outside click. Escape releases capture without clearing pending team orders. [Siege selection](../../src/game/jkx/jk3mp/hud/SiegeMenu.inl "SiegeInputJK3MP") checks authored controls and class slots before applying a choice. Automatic entry occurs once per map on interactive joins. H23 checks the Academy MP saber list, pointer controls and preview cleanup. H24–H25 must verify Siege feeder data and server-session continuity across map changes.
- **Media and timing.** Native arena-text now imports menuRoam and button1 from both titles and Academy esc. Look up the actual shipped MP3 even where a menu names WAV. Per-item focusSound, soundLoop, playlooped, delay and cinematic had no consumers in the inspected shipped menu and include files. Typed page actions and retained RunCompletions do not implement a general Raven script cursor. Setup defer and video warning runDeferred still belong to the native settings owner. Check cancellation while changing a setting before claiming equivalence. Q4 already supplies grouping, layout, drawing, cvar and transition execution. Arbitrary named groups, orbit and movie windows remain separate import work.
- **Movie boundary.** Outcast MP UI_STARTMAPCINEMATIC falls back to a levelshot when the silent loop is absent. Academy release uses the map preview while OpenJK also routes the cinematic case. Neither retail archive set supplies the MP map movies. Native UpdateMPLevelShot and FindMapScreenshot address the static case. Do not count full-screen story playback or a levelshot as Window_CloseCinematic. A real window movie import needs converter and GUI ownership, checked by closing a looping item and reopening it at frame zero.

H26 compares matched original JK HUDs and interactive pages with Vulkan across all four variants. Preserve Classic scaling, Stock, lighting and saber enhancements. Include repeated cancel, keyboard after hover, disabled rows, menu takeover, map teardown, automated join suppression and camera input immediately after closing.

**H22 batch checks at ed36e6168.** LLVM 23.1.7 Release, fresh resolver diagnostics and the five native fixtures passed. The staged and linked module hashes matched `FE8B039E8B279288144AD148811509ECED97877DC6D8CD59AF2FBA970A75DD7E`. Vulkan utility conversion and SHA-256 checks covered 53 Outcast and 189 Academy arena files, including five menu samples. Both Classic layouts, 15 language tables, font metrics and Siege asset bindings passed. Reviewed 15 changed function identities and refreshed the dashboard with no outstanding affected fingerprints in this batch. Interactive controls and visual parity await H26.

### H23 menu controls

Rechecked the nine menu-control responsibilities against the Raven SP and MP UI paths at 85f5846 and d71d53e8, OpenJK 260c59c2 and JKX 649b0c149, 3ed1701aa, 58e790e32 and ed36e6168. H23 adds scoped evidence for ten partial outcomes. It does not certify every widget from a generic menu interpreter.

- **Common native controls.** RetainedControlsKey captures the pending binding. Escape cancels, Delete or Backspace clears, and BindForMenu preserves up to two assignments per input family (f6826ea1c). Interaction::SliderKey and SliderValue feed Propose for keyboard and pointer input (6c0defc81). Interaction::ChoiceKey owns retained options. Compare repeated input, page increments and inversion at H26. Number editing uses ApplyNumberInput. Both arena settings cards validate the name and clan before publishing 23 and 12 byte fields on UTF-8 boundaries (e79fa3e73). This leaves Raven maxPaintChars, clipboard and cursor behavior unproven. RetainedModelChoiceCached checks the slot before HandleRetainedMenuCommand applies the indexed value. Check actual JKX roster acceptance and separate Outcast head settings at H24.
- **Campaign.** Outcast and Academy retain their own datapad order. The original Outcast menus use models/map_objects/bespin/jk2logo.md3. That decoration has no Classic player preview equivalent. Its owner is native menu asset conversion, checked by loading and closing the corresponding converted Outcast page. Academy [saber controls](../../src/game/jkx/jk3sp/weapon/SaberMenu.inl "CampaignSaberCommand") distinguish focus from activation. The single multi-choice hilt control for each hand cycles forward and backward. The wheel extension comes from OpenJK Item_Multi_HandleKey. Tab traverses visible individual type and color buttons. Choosing the current type again still runs its hilt reset. Keep the existing extra style toggle. Check Continue and the story 13 handoff separately from Escape at H24.
- **Arena.** Academy ui/jamp/ingame_saber.menu has two independent hilt lists. [Cmd_SaberMenu_f](../../src/game/jkx/jk3mp/SaberMenu.inl "Cmd_SaberMenu_f") separates cursor movement, clicked row, scroll offset, current selection and commit. Feeder order follows the permitted single and two-handed sets. The list supports wheel, Ctrl+wheel, arrow buttons, page steps and captured thumb motion. Mouse release reaches both the capture owner and native input. The campaign multi-choice button and these lists have different retail actions. Held-arrow repetition and the original switch animation still need comparison. Outcast does not use this Academy hilt editor.
- **Siege text.** The class description in siege_class.menu reserves a 16-unit scrollbar and padding in a 300 by 85 region. The [description](../../src/game/jkx/jk3mp/hud/SiegeMenu.inl "SiegeClassDescriptionJK3MP") preserves a whole UTF-8 character at a forced break. It paints six 13-unit lines, with Raven's extra final offset. [Input](../../src/game/jkx/jk3mp/hud/SiegeMenu.inl "SiegeScrollKeyJK3MP") confines scrolling to the hovered control. Class changes clear the offset. The objective remains separate. Compare long translated descriptions at H26, including punctuation wrapping and drag release outside the track. Item-specific descriptions depend on the H24 equipment feeder.
- **Preview lifetime.** Both Academy editors use [DrawLoadout](../../src/game/jkx/weapon/SaberPreview.cpp "jkxSaberPreview::DrawLoadout") on standalone hilts. Only character move demonstrations apply category substitutions. MP exclusions stay in effect. An invalid request, closing the draft or map teardown releases the private scene. Rebuilding the selected datapad row after a restore no longer requests the completed action again. H26 checks scene cleanup, sound count and actual selected values across reopen, save and respawn. No game save or wire format changed.

**H23 batch checks at e67ec6602.** LLVM 23.1.7 Release and five focused fixtures passed, including the campaign, arena, preview and scroll assertions. Fresh diagnostics reported no errors. Linked and staged module SHA-256 matched `B01375FD35F239F5F4E0101CA793676E9C206B0F825F1DFB35E090A51DA693B9`. Native Vulkan utility conversion on the Arc B580 exported the four scrollbar images. All 32 Academy saber menu receipt hashes matched. Both Classic layouts and 616 keys across 15 languages passed. The register round trip and dashboard check passed with no remaining affected fingerprints in this batch. Interactive checks and matched visual comparisons remain pending at H26.

### H24 configuration

**Campaign identity and hilts.** Outcast SP still has no selectable campaign appearance. Its UI model list remains unmapped. Academy SP resolves the configured parts and voice in [Character](../../src/game/jkx/jk3sp/Character.cpp "characterSelection_t::Resolve") and recovers saved actor settings before console defaults. The initial creation grid and swatches still need the front end and portraits. The editor from 58e790e32 now distinguishes the authored style allowance from full saber selection. Academy's +saberstyleMenu and +saberMenu Continue actions select story 7 with the protocol droid and story 13 with Kyle respectively. [Confirmation](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::ContinueSaber") advances the briefing only for an accepted reward. Opening a console preview cannot grant progress. Exercise both allowances, Escape, save restoration and the first subsequent weapon change at H26.

**Multiplayer drafts.** Both UI_LoadForceConfig_List implementations reserve Custom before dark and light files. [Enumeration](../../src/game/jkx/mp/ForceTemplate.inl "ListPresetsMP") combines the title's converted templates with writable presets within the 128 and 16 entry limits. UI edits retain the custom allocation. The active life remains under server control until respawn, with spectator revalidation separate. The name for a new file still uses the console. Academy [saber submission](../../src/game/jkx/jk3mp/SaberMenu.cpp "saberMenu_t::Apply") checks the pair and colors before writing userinfo. Class locks and spawn validation remain authoritative. Check cancellation, server limits and first accepted spawn separately.

**Model and team acceptance.** Outcast keeps team_model. In Academy CG_NewClientInfo a forced class body outranks a preferred model. [Setup](../../src/game/jkx/mp/Character.inl "jkxMultiplayerPlayer::SetupGameModelMP") extends the existing c37e909e1 model path. The installed Siege side and slot select authored class skins. The Academy CG_AddSaberBlade and CG_RegisterClientModelname exemptions cover Siege and g_jediVmerc. The class page uses the active slot and preserves a matching live selection while spectators may still join. Refresh old Siege declarations with the native converter before checking remote appearance, respawn and spectator admission. No packet or save fields changed. Clan artwork, portrait lists and per-item Siege descriptions remain open.

**Roster and hosting.** Both ingame_addbot menus use the 240 by 128 panel at 105,40. [Host input](../../src/game/jkx/mp/hud/BotMenu.inl "BotInputMP") wraps the converted roster, disables side selection outside team games and converts the zero-based skill at submission. Native bot admission decides success. Exclude managed matches and Siege. Verify reverse cycling, names containing spaces, rejected additions and menu cancellation. Outcast member orders remain separate. The native retained Create Server page filters map declarations by mode, falls back to all MP entries on an empty result and searches localized names. It owns limits and hosting. This does not cover retail tier records, skirmish setup, clan opponents or all map previews. No change to the Stock HUD or enhanced rendering.

**H24 batch checks at 30cbf08b5.** LLVM 23.1.7 Release, fresh diagnostics, five native fixtures and four staging tests passed. Linked and staged DLL SHA-256 matched `4A61A4A78FBDD24CDBF00E16A2052484B9D55E3F05878CA3C92B3056CDAEA99C`. Vulkan utility conversion produced 55 Outcast and 190 Academy arena files with matching receipts, including ten Force templates each. Both Classic layouts and 636 keys per language passed across 15 languages. Academy roster staging verified 43 declarations, 146 meshes and 6,411 dependencies. The six modular Siege families use invisible head and torso parents. Checked nonempty detached and remaining head and torso meshes on all eight additional class bodies after resolving those parents. The importer still reports unsupported cut tags. Mesh presence does not verify animated severing. Sourcemap 50e420d passed register and dashboard checks, with zero outstanding impacts in the changed batch. Seven missing configuration outcomes became partial. H26 retains live input, respawn and matched visual checks. No Siege arena was staged for this batch.

### H25 browser and local tools

**Server browser.** Outcast MP 85f5846 ui_main.c uses UI_BuildServerDisplayList, UI_StartServerRefresh and UI_GetServerStatusInfo. Academy d71d53e8 UI_JoinServer has the Xbox paths. OpenJK codemp restores PC display lists, status and refresh. Neither campaign owns an arena search. Native [filtering](../../src/framework/async/ServerScan.cpp "idServerScan::IsFiltered") treats a missing password flag as unlocked. The active indicator accounts for either password filter. Internet discovery owns incoming master replies. Favorites queue their own addresses. [Back](../../src/framework/Session_menu.cpp "idSessionLocal::HandleRetainedJoinGameRequest") stops pending work without clearing the published servers. Picking, joining, spectating and favoriting must still resolve the displayed address in the current visible set. Invalid status rows clear old details. Q4 handles connect, passwords and transport. Overlapping Internet master replies lack a request ID. The native browser has no Raven score response, refresh date or exact mode catalog. Recheck Back during a delayed response, filtered row reuse and reconnect at H26.

**Local media.** Both SP CreateNextSaveName paths search 00 through 99. [Save suggestion](../../src/framework/Session_menu.cpp "Session_CampaignSaveSuggestion") reads the live worldspawn title before the campaign map declaration. Legacy conversions without loading text still have a world title. Sidecars and recovery files reserve the ordinal. Native editable names and overwrite checks still apply. The Outcast release's LoadMods action is commented out. OpenJK's shared SP UI exposes it. Outcast MP lists mods and demos. Academy's PC demo tree and mod feeder are OpenJK additions relative to the Xbox source. Native [selection](../../src/framework/Session_menu.cpp "idSessionLocal::SelectRetainedMod") rejects an absent row. [Console search](../../src/framework/Session_demo.cpp "Session_DemoFind_f") uses a private scan so it cannot invalidate the open demo library. Q4 retains its own demo formats, flat discovery and mod list limits. Verify manual names, all slots occupied, stale mod row and demoFind during list changes.

**Settings.** Both campaigns and both MP menus stage video changes in UI_GetVideoSetup and commit them in UI_UpdateVideoSetup. Native [dispatch](../../src/ui/SettingsService.cpp "UI_SettingsDispatch") validates the owner before beginning, applying or cancelling. Ordinary settings and the display confirmation coordinator have separate commit paths. Keep recovery and rollback, including restart refusal for a dirty draft. The native paths do not reproduce the old GL information panel, all reset options or every legacy rendering control. Check a cancelled display change and a kept change across restart.

**Screenshots.** The original Outcast menu requests an ordinary screenshot. OpenJK 59548a41 in SP and 5a3f8d96 in MP add developer F12 format selection. [Menu fallback](../../src/framework/Session_menu.cpp "MenuFunctionKey") acts only after the menu declines the default screenshot binding in JKX. The menu encoder interprets 0 as JPEG, 1 as TGA and 2 as PNG, independently of native renderer ordering. Invalid values default to JPEG. Numeric and invalid values normalize on capture. Q4 keeps filename allocation and image encoding. This front-end feature is also available before joining Outcast MP, whose source has no format selector and receives no credit for one. F8 and custom binds keep native routing.

#### H25 batch checks

Release c1f316eaf passed all nine selected native fixtures, including the screenshot format assertions and settings transaction, journal, display and exact-value tests. The browser contract and renderer screenshot readback checks passed. The retained UI stale-row scenario received a syntax check only.

The first Pit launch reported an unknown screenshot_ui command with a stale renderer. After explicitly building and staging both renderer modules, their SHA-256 digests matched the linked files (Vulkan D3AD85544744, GL 3BAAD251C78B, game 53A05ED078BA). Two muted 720p Vulkan runs on jk2/pit used an isolated profile. The first normalized ui_screenshotType 2 to png on capture. The second restored png without an override. Both files had PNG signatures with r_screenshotFormat 0. The fixture restored the profile configuration. It exercised screenshot_ui directly. Physical F12, interactive display confirmation, list selection and network joins still need end-to-end checks at H26.

### H26 campaign camera and Sight

The original SP CG_Draw2D paths and OpenJK place the timer after cinematic and misc_camera returns. [SingleView](../../src/game/PlayerView.cpp "idPlayerView::SingleView") keeps both campaigns' clocks available through ordinary zoom, remote droid and panel views, behind the existing Classic setting. Academy SP d71d53e8 cg_draw.cpp 4086–4099 also draws gfx/2d/jsense before health markers at every active Sight rank. The [native exporter](../../src/tools/q3converter/Q3Targeting.inl "ExportTargeting") supplies the two Jedi Academy images, blend modes and rotating, pulsing coordinates. Native Q4 compositing has no separate Raven glow-only pass here. Debug health bars alone skip the lens. Stock retains its own graphics. Neither arena enters these branches.

Rechecked the nine SingleView mappings and dependent sharing for captions, sky portals, tints, borders and replay. Their existing caller scopes and layer order remain intact. Check a rank-one activation, expiry and reload on Yavin1b, then camera transitions with cg_drawTimer enabled in both campaigns.

#### Arena Force menu publication

The H26 FFA Raven client displayed raw #str_900660xx keys. ExportForceLabels in Q3ForceMenu.inl (247c9d031) writes both titles’ labels with the roster. The staging inventory added stars in H24 but omitted their text. The roster publisher now validates the 26 native keys per title and language, including the endpoints for Apply, Discard, alignment and the title. All eight English, French, German and Spanish tables passed byte comparison after staging. Five roster tests passed, including incomplete and duplicate-key rejection. Existing #str_912002xx and #str_900660xx consumers and Force decisions are unchanged. Recheck the menu with a clean client profile, since a converter profile can mask missing files.

### H26 integrated qualification

Release 8f621c01f with 89e9b571c roster staging. The staged game matched builddir/content/jkx/jkx-game_x64.dll (SHA-256 3D994241D5BBD7712AC40E77A1FE430E86F57B02431B6CBD2CE25DD2DDFCCCDD). Vulkan, muted 1280×720 on the secondary monitor, isolated profiles. Nine native checks passed, covering combat policy, four settings contracts, BSP, material, Raven text and particle math. Fresh LLVM 23.1.7 diagnostics had warnings and no errors. The affected-block pass refreshed nine mappings, reviewed 42 sharing endpoints and added the two SP branch mappings with zero remaining propagated impacts. The full live register check was interrupted before the view changes and still needs a fresh run.

- **Campaigns.** The first startup command list overflowed Q4's 64-line limit. A config replay on Pit → Yavin1b → Pit2 captured each Classic → Stock → Classic change. After the camera correction, h26cam1798094384 ran Kejim Post → Yavin1 → Yavin1b → Pit2 with the timer enabled. Both styles hid the campaign clock and dials during the three authored camera shots. Pit2 restored the Outcast clock at 0:05, shield and boss gauge. Music cue logs, talking poses and captions were present. Audio used null output, so this cannot establish audible quality. Kejim also showed the native untranscribed speech fallback. Security camera use remains a separate check.
- **Sight.** Run tools/tests/jkx_classic_sight.py with --q4 pointing at the local Quake 4 directory. In sight1798094315202712300 the upper-left mean blue channel was 20.5 before activation, 171.1 active, 166.0 restored and 21.4 after expiry. Both active states had deadline 12232 and 80 points. The active rim, caption, dials and saber stayed visible. The test only changes the isolated player's rank.
- **Arenas.** Run tools/tests/jkx_match_presentation.py --q4 PATH --x 3840. Three clients played on FFA Raven and FFA2 (1798094610738314500). Client 2 matched its health and Force in 16 Outcast and 14 Academy samples. Reviewed both Force menus, three-row local highlights, scaling, Stock, follow and reconnect captures. Seven PNGs per title, with four active-phase reports per observer. No missing Force label IDs across the eight logs. Bright lamps can reduce Raven scoreboard contrast. The FFA2 spawn was dark. These checks cover active play, not a match ending or network impairment.
- **Open return path.** Both successful runs left follow with follow free before team free. In Outcast run 1798094393995926400, direct team free restored slot 2 health and participation but the reported spectator index remained 0 until reconnect. Check idPlayer::Spectate, authoritative target selection and snapshot restoration against both titles with a separate direct return capture. Do not treat the explicit free-camera route as proof of that path.

#### Direct spectator return

[MP re-entry](jkx-modes-source-inventory.md#h26-direct-return-from-follow) restores the player's identity before respawn. The HUD fixture now takes the direct team free path by default, checks the observer's own meters before reconnect and records a separate returned frame. The explicit free camera path remains independently selectable.

#### H26 direct return and campaign regression checks

The Release DLL SHA-256 was 992873F02B8D77A6F198E95E1F8BFFB9145F3872565A8CC9F8646D7B6E7087B7 in both builddir/content/jkx and .install/jkx. All runs used isolated profiles, muted Vulkan windows on the secondary monitor and the existing JK maps. The change is confined to JKX multiplayer player state. The new fixture tests direct return and retains the previously qualified explicit free-camera option.

- **FFA Raven and FFA2** (1798095031031201500). Both three-client matches reported active play, following client 0, direct team free and reconnect as 2 → 0 → 2 → 2 for client 2. In the 2.3-second interval after the return report and before the returned frame, four Outcast and two Academy HUD samples selected only client 2. The returned frames show local meters without the follow label. Earlier in the run 16 Outcast and nine Academy local health and Force samples matched prediction. The scoreboard showed all three clients. The tests used default network timing.
- **Kejim Base** (h26security1798095043). Triggered the authored security cameras 183 → 180 → 1152, recording five frames. The Classic clock read 0:08 on entry, disappeared with the dials during all three feeds, then returned at 0:12. This exercised the activation events independently of physical panel input.
- **Pit2 and Yavin1b** (h26aspect1798095164 and h26aspect1798095208). At 960×720 and 1280×720 inspected first person, third person and a first-person save restored on both maps. The Classic dials remained at the lower corners. The boss meter and Academy notifications remained title-specific. Neither timer reset after loading. The engine reported a compatible source revision difference during save, and both titles loaded successfully.

#### H26 Classic artwork, labels and view replay

- Run `python tools/tests/jkx_classic_assets.py` against the combined stage. Both retail layout checks passed, including 26 Academy rectangles and 118 Academy materials. All 15 languages resolved 636 Classic and objective keys each. Independently checked 26 arena Force labels per title in English, French, German and Spanish. The Outcast labels use the original strip encoding from ExportForceLabels (247c9d031). This checks staging and nonempty text, not translation quality.
- Run `python tools/tests/jkx_classic_views.py --logs STANDARD WIDE SECURITY` with the three engine logs above, or use `--q4 PATH` for fresh Vulkan captures. Replayed 17 frames from those runs. Both dials stayed within the 20% footprint tolerance across aspect ratios, and the restored first-person view was closer to the original than to third person on both maps. The three security feeds had zero dial pixels in the sampled corners. Both dials returned with the original 1,091 and 1,421 pixels. These checks use JKX frames and do not establish pixel identity with a retail capture.

#### H26 arena HUD and network graph checks

The direct-return captures (1798095031031201500) also passed the corner checks in `tools/tests/jkx_match_presentation.py`. Both arenas showed red health and blue Force at scale 1, scale 1.25, while following and after returning. Neither Classic pair remained under the scoreboard or Stock HUD. These color thresholds apply to the quiet 1280×720 FFA fixtures only.

Use `--impaired` to exercise DrawLagometerMP during play, follow and return with 100 ms delay, 20 ms jitter and 5% loss on the observer. The fixture checks actual receive drops and releases as well as green latency and red loss columns. Reconnect uses normal timing. Both unmodified HUD captures yielded zero columns. A synthetic detector control over each frame measured 46 green and two red columns. Live impairment remains pending.

#### H26 on-demand presentation media

The Pit and Yavin recipes omitted the H9 disintegration export. Both games supply identical death_smoke.efx, alpha_smoke2, black_smoke2, whiteflare and burn images or definitions in their effective PC archives. The native campaign-assets command reads the selected game's own directory. Both installers now request the smoke and require actor shadow and wake images. Both Yavin recipes also require the Academy concussion beam and ring. Seven ReleaseMapTests passed, including map-specific command and output checks. Fresh retail conversion remains a separate gate.

#### H26 localization packaging

The H24 rank labels and French Batteries supplement are present in the game but the package validator still assumed the older tab-only exceptions. The staged Outcast MP server tables omit Padawan and Jedi in German and Spanish. Require the exact supplemental keys there, both five-rank sets for the eleven additional languages and the French Batteries label. All 16 module packaging tests passed, including five deliberately incomplete packages.

#### H26 isolated thermal refresh

For a pre-H9 stage use `python tools/build/convert_yavin.py --q4 Q4 --title jk2 --retail-base OUTCAST_BASE thermal`. The native definition-only export replaces just player_thermal.def. The first upgrade recognizes the original generated digest from 163f1a4f8^ and later runs require the last receipt. Reject unknown edits or an incomplete shockwave. The thermal, disintegration and concussion-beam staging steps request Vulkan. All six offline campaign asset tests passed, including incomplete and edited definitions. Recheck the staged shockwave in gameplay after native refresh.

#### H26 campaign capture isolation

Each Classic runtime session now checks the renderer, input settings, HUD controls, player probes and ordered capture names in the engine log alone. The campaign views and menu checks preserve both rotating checkpoint sets, automation settings and the isolated profile configuration even on failure. Replayed all 17 aspect and security frames successfully. Fresh menu and checkpoint runs remain pending.

#### H26 CTF peer presentation fixture

Use `python tools/tests/jkx_mp_prediction.py --q4 PATH --x 3840 --academy-spawn ctf1 --clients 4 --ctf-hud` for the Academy Vulkan pass. The runner touches real flags via fixture teleports. A stationary teammate checks replicated score and flag state, paired team overlay frames, the stolen flag region, then the four scoreboard slots. The two-client invocation was rejected as required. Live four-client results remain pending. No Outcast CTF arena is staged.

#### H26 Outcast holdable art on first install

The Pit catalog and Windows campaign installer now request ExportOutcastHoldables through the native jk2-hud-holdables command. The Classic selector reads the seeker material and the arena selector also uses shieldwall. Both use the shared original images. Setup requires both textures, the material and six strip tables. The Windows batch publisher accepted the seven simulated campaign outputs. Both direct-write textures and all seven files were present in the existing stage. Seventeen packaging tests passed. This checks the contract separately from a cold retail install.

#### H26 original interface bank publication

The Windows publisher still accepted only the old font and server text paths. ExportArenaText, extended through H24 (30cbf08b5), also writes score digits, flag icons, announcements, menu sounds and Force templates. The map catalog and arena staging now use one required inventory. It matches all 55 Outcast receipt paths and 64 required Academy files in the 190-file receipt. Remaining Academy outputs include variable Siege imagery. The Windows function published a simulated 55-file batch and rejected an extra unlisted sound before moving any output. Eighteen packaging and six campaign asset checks passed.

#### H26 Academy Classic menu dependencies

Both Yavin recipes now run the native Moves, saber editor, vehicle dial, speaker portrait and selection jobs. The footsteps sound jobs precede Moves because its declarations reuse eight animation cues. Mission selection consumes four portrait models with their own talk clips. The arena scoreboard portrait table cannot supply these animations. Verify each language's menu, selector and objective tables before accepting the cache. Neither campaign requires the other game's directory.

All 19 packaging tests passed, including job ordering and distinct portrait requirements. The installed Classic check passed 636 keys per language across 15 languages, both retail layouts and 118 Academy materials. All new Academy menu requirements resolved in the development stage. Cold conversion and live interaction remain separate checks.

#### H26 radar declarations and menu background

The H21 team sheet (88b4b9264) emitted the retail YT-1300 name as bare text. Q4 stopped at the hyphen and reported an unexpected token. ArenaImageMP now quotes the declaration and image paths that contain hyphens. The original game path and RadarMaterialJK3MP lookup are unchanged. ExportTargeting also duplicated the Academy Classic button registered by ExportAcademyHud. Academy retains the additive base from ui.shader and Outcast retains its own targeting registration. This does not qualify the four decorative scrolling layers of the general button.

LLVM 23.1.7 Release client and dedicated builds passed. Fresh Q3Convert.cpp diagnostics showed 13 warnings and no errors. The material, BSP and Raven text fixtures passed. The staged executable matched the linked client at SHA-256 7A901B22FC80B4CFFB7FB77DEA04BCF4D5F2C0675B164E68CA9463C638A662A1. The unchanged game DLL matched 992873F02B8D77A6F198E95E1F8BFFB9145F3872565A8CC9F8646D7B6E7087B7.

On Vulkan (h26material1798097102) Q4 resolved both yt-1300 and the following swoop from hud_text.mtr, and menu_buttonback from classic.mtr without either prior HUD warning. The same probe found the native contact mark, wake, concussion beam material, disruptor burn and thermal shockwave declaration. Native imports refreshed 59 Outcast and 117 Academy movement files, six disintegration files, eight concussion files and one thermal definition. All 191 matched their receipts. All 137 Pit, 178 Yavin1 and 185 Yavin1b catalog requirements were present. These are declaration and installed-file checks, separate from visual gameplay verification. The two exporter helpers have no independent scored decision targets. No gameplay coverage changes.

#### H26 repeatable Academy interface refresh

Use `python tools/build/convert_yavin.py --q4 Q4 --academy ACADEMY_BASE hud-layout` for the two native interface exports without rebuilding scene geometry or campaign controls. The normal roster path still reuses its receipt. A requested refresh rechecks previous digests, including separately staged portrait, targeting and results declarations. The Classic stage now owns the generated view border as well.

The initial refresh correctly refused to overwrite the separately recorded targeting material before the legacy digest check was added. Two subsequent interface exports succeeded. The installed fixture now checks both font atlases, 192 Outcast and 234 Academy server references, 36 Siege class portraits, 34 objective graphics and 84 Siege labels per retail language. The 19 packaging and six campaign asset tests passed.

#### H26 original campaign HUD and selectors

The H26 Vulkan client and module above produced 60 fresh 1280×720 frames in the isolated charge-light profile. Reproduce with `tools/tests/jkx_classic_runtime.py --q4 Q4` and the arguments below. Tags omit the `classiccheck` prefix. Counts cover captured frames, not independently verified gameplay outcomes.

| Arguments | Tag | Frames | Observation |
|---|---|---:|---|
| pit | 1798097219482194400 | 7 | Outcast dials, mission and equipment pages |
| kejim_post | 1798097339594423500 | 7 | Outcast objectives, Bryar panel and initial powers page |
| yavin1b | 1798097254999970000 | 26 | Academy dials, Rosh captions and six Moves categories |
| --saber-menu yavin1b | 1798097317633802100 | 3 | Single, paired and staff previews, cancellation and staff commit retained on reopen |
| --gauges pit | 1798097448339744600 | 4 | Scale, Force carousel and binocular selection |
| --gauges yavin1b | 1798097405890655700, 1798097583927436100 | 4 + 5 | Scale, Mind Trick, empty inventory and populated Bacta carousel |
| --notices kejim_post | 1798097662335994400 | 2 | Notice expires, subtitle panel overlaps the second line |
| --notices yavin1b | 1798097721838103400 | 2 | Top notice clears while Rosh captions remain |

The Academy inventory check measures the blue-green icon strip above the caption. The populated frame added 2,407 pixels. Substituting the empty frame for both inputs failed as expected. The equipment grant is confined to the fixture.

Two visual findings remain open. Outcast cg_text.cpp reserves space for the update, but idPlayerView::DrawSubtitles places the Q4 backing over its second line. Repeat the Kejim notice pair with concurrent captions and check both text regions. Academy datapadmoves.menu positions its model independently of the decorative frame. Upper overlap is expected. Check the lower edge of the dual preview against Item_Model_Paint because SaberPreview clips the negative viewport symmetrically. These tests do not promote source coverage.

#### H26 Kejim objective contrast regression

Run `python tools/tests/jkx_classic_runtime.py --q4 Q4 --check-notice-overlap kejim_post` to reproduce with the English Classic HUD, retained subtitles and 0.6 backing. The ordinary `--notices` capture remains available for other languages and layouts. This check is expected to fail on the H26 build above. Both the original 1798097662335994400 capture and a fresh 1798097935386266700 Vulkan run had 1,711 bright title pixels and zero bright objective pixels. The two-line subtitle panel covered the second line. Expiration alone cannot establish readability.

Outcast cg_text.cpp reserves space between the weapon HUD and the update. Keep the existing objective rows and correct retained panel placement through idPlayerView::DrawSubtitles for Classic Outcast gameplay. Check simultaneous power and objective notices, enlarged text, cinematic and Stock positioning separately. Academy uses a top notice. No runtime fix or implementation credit in this diagnostic stage.

#### H26 live target review

The [fingerprint review](jkx-sourcemap-qualification.md#h26-fingerprint-review) distinguishes declaration movement from changed menu, animation, print and bar behavior. The Siege portrait function remains Academy MP only. Its earlier line now precedes the declaration because the image helper quotes radar paths. No change to class selection or portrait ownership. The Kejim notice and Academy preview findings above remain open.

## X0 item feedback

- `presentation.auto-switch` — Both arenas bind retained preferences to cg_autoswitch. CG_ItemPickup compares tags, preserves the saber, skips dangerous ordnance on safe mode and ignores the commented fourth choice.

- `presentation.campaign-item-pose` — Both CG_Item paths select simple art before model pose, preserve holocron elevation and yaw, and separate Academy saber flag 64. InitCampaignPose reuses source art on restore with model fallback.

- `presentation.inventory` — CG_DrawInvenSelect uses 40/80 icons, 16 padding and the extra slot on the right. Academy counts hidden tags against the side budget without drawing them.

- `presentation.item-use-cue` — Campaign zoom toggles play the optics cues. Camera interruption and empty batteries do not add a release cue. Both arenas broadcast accepted seeker and medpac use, including the Academy large medpac.

- `presentation.locked-weapon-voice` — The three-second local speech guard is present. Academy audio conversion needs 09kyk015, 09kyk016 and 16kyk007. All three are absent from the installed Academy archives. Recheck the sound inventory before testing a locked weapon outside dialogue.

- `presentation.mp-holdables` — Outcast cycles past the absent datapad and has five icon bindings. Academy skips passive tags 7–9. Held item use, generic commands, consumption and correction retain distinct entry points.

- `presentation.pickup-notice` — SP pickup icons use authored art first and survive live weapon switching. Datapad selection clears them. Both arenas localize PICKUPLINE with classname fallback and suppress team flags. Academy uses the release icon Y of 300 rather than the later OpenJK 320.

- `presentation.selector-timing` — Campaign inventory and Force clear the visible weapon clock with a conditional 130 ms offset. MP strips use a 1400 ms lifetime and resolve ties in weapon, inventory, Force order.

- `presentation.use-hint` — Academy now checks overlapping use triggers on trace failure, including facing and inactive targets. Campaign trigger conversion still needs team restrictions, plus separate E-Web and remote view checks against CanUseInfrontOf.

The item art audit found 39/41 Outcast and 33/44 Academy source icon paths. ExportItemArt needs the two missing Outcast Force icons and Academy battery, forcegem_icon2 and nine Force icons for exact media coverage. Check restored items with cg_simpleItems on and off.

## X1 effect scheduling

X1.1 spans ten responsibilities and 34 variant outcomes. The comparison uses 85f5846 code/cgame and CODE-mp/client, d71d53e8 code/cgame and codemp/client, then OpenJK 260c59c2. The starting points in JKX were H8 5be944552, H9 163f1a4f8 and W9 295fa82c1.

- **effect-curves.** CParticle::UpdateRGB shares a bias across channels in all four releases. The runner reader now keeps RGB flags and parameter ranges with size and alpha. Academy Particle converts each supported sprite directly instead of baking a single table per lifetime. The native particle samples a paired start and end color with one fraction for rgbComponentInterpolation. Sprites and lines support RGB, including the jet exhaust tail. Academy MP packs color before additive fade, which the arena converter selects independently. Native rounding still differs from the original byte shifts. Recheck non-sprite size and alpha and shared assets that lack mode context.
- **continuous-effects.** CG_SetEntitySoundPosition offsets the unrotated BSP render midpoint from the moving origin. Converted brushes use that offset instead of the collision proxy. See the world crosswalk for packed lights. Separate the actor loop channel from speech before applying lerpOrigin, hidden-state and attenuation rules to actors. Check a rotating brush with asymmetric bounds, a hidden actor and Academy cinematic speech.
- **effect-lifetime.** Both network effect event paths discard failed registrations before binding. The native 4096-entry client table also contains models and audio. Raven SP recycles primitive zero in its 1200-entry pool. Local entities have independent oldest-first replacement. Check native effect-only saturation and expiration independently before changing allocation policy.
- **effect-loop and looped-fx-restore.** The Howler and Tavion now use the finite actor clocks described in the NPC and Jedi crosswalks. Restore resolves the attachment and residual deadline. Other bolts including sword recharge, mutant breath and Kothos effects need declarations and actor triggers. Check interruption and a mid-pulse save with one resumed visual and no repeated hit.
- **effect-death.** The only deathFx template found in either archive was probehead. Neither SP profile registers a separate head and Academy MP comments out that path. No BSP, script or effect reference was found in the inspected archives. Keep the general runner outcome open until the native converter can bind an authored head emitter to the headland impact, smoke trail and small chunks on expiry. Test independent timeout and early removal.
- **effect-collision and effect-emission.** Native RunPhysics and EmitSmokeParticles still use a native trace and time sampling. A Raven emitter needs imported density and variance, a child declaration and per-particle restitution before distance-based emission can be compared at two speeds and at rest. Test impact kill, secondary effects, actor collision and delayed glass separately.
- **effect-delay and effect-sound.** rvSegment::Check starts delayed segments and sound. Handle updates the emitter. Verify separate sample times within bursts, portal-local starts, bolted motion and channel-specific attenuation with the relevant media owners. An attached sound must follow its owner without moving unrelated dialogue.

## X1 particle geometry

X1.2 compares Raven 85f5846 (code and CODE-mp), d71d53e8 (code and codemp), OpenJK 260c59c2 and the JKX paths below. H9 (163f1a4f8), actor feedback (219847be2), storm media (85e003a5f), bolt rendering (29dcc48bc) and X1.1 (fb8d548ba) supply the baseline. The source findings here are independent of live qualification.

- **effect-bezier**. The four live disruptor miss paths have stationary controls. Academy also uses the curve for concussion. Campaign events snap position and keep the raw normal. Arena events encode direction, reject a ribbon behind the viewer using both endpoints and the first control, and split shot effects from actor confirmation. Academy MP emits EV_CONC_ALT_IMPACT after the trace even on sky. A corrected actor hit must not duplicate it. [Smoke](../../src/game/jkx/weapon/DisruptorSmoke.inl "jkxDisruptorSmoke::Think") uses the presentation clock, shifts start on match pause and expires after 4000 ms. Keep both scrolling passes and sixteen segments. The dormant DEMP2 beam and uncalled random lightning do not introduce a moving producer. The fixture retains the repeated control velocity in the quadratic term.
- **effect-cylinder**. Both campaigns select wall, flesh, alternate miss and hit rings. Neither arena adds the campaign sniper flesh rings. Only Academy MP borrows the alternate miss rings for concussion. Native contact rings share [thermal drawing](../../src/game/jkx/weapon/ThermalShockwave.inl "jkxThermalShockwave::DrawCylinder") with an oriented axis and a stable lifetime draw across pause and restore. The converter reads the three disruptor cylinder profiles. The converter and carrier owners still need generic second-radius flags and attached cylinders. Compare both ends during a moving attachment.
- **effect-electricity**. Both releases and OpenJK use 16-unit campaign steps, two subdivision passes and three possible forks. Both arena renderers step by 20, subdivide once and leave the static fork counter at zero. The last full step reaches the tip. BSE applies that geometry to converted storm and arena drain declarations. ShockArc maps live joint positions, contact or rare free-air acceptance, 100–150 ms lifetime, growth and taper. Academy MP passes chaos 5 despite the explanatory example using the campaign value 5.5. Outcast MP has no such shock contact. Keep enhanced casting arcs and native random streams. Academy MP's mapped CG_ForceElectrocution path is covered at source. The broader SP and Outcast MP primitive reviews still require relative endpoint producers, with a moving bolt and a delayed discharge as checks.
- **effect-flash**. Local view feedback follows the accepted detached burst. Rocket, walker and vehicle impacts share a wave. The walker omits the 400-unit echo cull. Academy concussion uses a separate effect name, tint and 300-unit limit while retaining the existing blast art. DEMP2 and reduced flashing retain their controls. Check the projectile owner and observer, the repeater negative case and other runner flash bindings with the media converter.
- **effect-light**. Both CLight implementations update radius and RGB independently of sprite alpha. Native BSE evaluates the two curves before light submission and retains its budget and shadow controls. Academy ship and swoop explosions shrink from 120 to 10 over 250 ms with white tint. The sole CG_SurfaceExplosion light assignment in each arena has a commented-out flechette caller. Do not add a light there. Review offscreen lifetime and remaining scheduled light producers separately from projectile lights.
- **effect-tail**. CTail uses the signed animated length along previous minus current position. Both games use a three-millisecond prior sample for relative tails. BSE reconstructs the previous sample on the current trajectory and retains the last interval when paused. Blaster and bowcaster deflections, jet tails, rotor, deployable and beam sparks opt in. Ordinary generated lines retain their direction. A collision restart can change the trajectory between samples. Compare the endpoint on a bounce and a moving attachment before closing this decision.

## X1 trail and beam geometry

X1.2b covers six presentation rules. The register keeps the prior H9 and H10 findings. Compare Outcast 85f5846 (code and CODE-mp), Academy d71d53e8 (code and codemp) and OpenJK 260c59c2. The following findings concern active source paths. See [batch checks](jkx-sourcemap-qualification.md#x1-trail-and-beam-checks) for execution evidence.

- **effect-trail** · JKX 718d2b904 and 219847be2. In both campaigns CG_AddSaberBlade submits CTrail only during action, with the inner two-lifetime stale check. Both arena clients record the pose outside the attack so that the next swing starts at the correct point. Academy arena mode 2 can sample within 2 ms. Preserve one sample per advancing presentation tick, the 3-unit tip extension, the 2 s MP rejection and the SP 80 ms limit. PresentTrail keeps an idle pose separately, skips triangle links across inactive intervals and clears history on teardown. Native indexed strips retain the enhanced taper and highlight. The old spark FX_AddTrail example in cg_effects is inactive. No arbitrary non-saber strip producer established. The optional arena stencil treatment remains outside the fading strip decision.
- **beam-render** · JKX bf8275e1a and f0cfbabbf. All four g_target implementations set ET_BEAM in target_laser_start. CG_Beam submits the origin pair without shadows. Deployed mines use different presentation. OpenJK retains RB_SurfaceBeam’s six open sides, red additive material, four-unit radius and zero-length rejection. jkxLaser selects _HEXBEAM while idBeam retains endpoint and visibility transport. SetHexBeam builds a world-oriented ring in model space. Ordinary and rounded Q4 beams keep their shapes.
- **target-beam** · JKX 7eeb0aed7 and 410812213. Both campaigns resolve CG_DrawTargetBeam endpoints per activation. FireTargetBeam now uses the resolved direction including shortened rays and keeps a world-zero target. Legacy shader fallback excludes unresolved custom effects. WriteBeamBundle supplies polygon offset, the Academy clamp and the delayed burn fade. BSE still needs per-spark bounce sampling over 0.25–0.4. Compare rebound speeds to the current constant 0.325. Native conversion needs custom fxFile and fxFile2 graphs tested with missing beam and optional glow. Neither arena uses this campaign decision.
- **effect-polygon** · JKX 163f1a4f8 and 267051a17. CG_DoGlassQuad feeds CPoly. StartShards shares pane jitter across cells. Build and Advance preserve independent release delays and rotation. Both campaigns check shot and water contents, rotate visible moving shards and refresh matrices above 50% step variation. Arena shards rotate before culling and refresh above 10%. Outcast arena includes the extra velocity term and solid-only endpoint gate. Academy arena uses fx_nearCull 16 and skips ordinary map traces under the original RMG guard. OpenJK’s EXPENSIVE branch is separate. Q4 owns collision and surface submission. The bounded grid avoids retail out-of-range reads. No identical RNG stream claimed. Academy MP still needs predicted vehicle debug bounds (vehicle prediction, cg_showVehBounds) and clipped optional saber mark polygons (renderer and saber presentation, cg_saberDynamicMarks). Check six box faces and clipped mark lengths and lifetimes respectively.
- **effect-line** · JKX 55edab4f5. CLine uses two endpoints in all releases. OpenJK rejects two rear-facing endpoints. Keep native clipping for alternate views. Removing generatedLine from the stationary deflection flash avoids collapsing it against zero velocity. Arena CG_AddOLine uses the portable shield field. Academy import retains origin2 line size and alpha curves. Charged Bryar tiers emit 6–8 or 8–10 filaments. The enhanced spark material stays in place. Check each segment at an oblique angle.
- **effect-oriented-particle** · JKX 9e0c5de88, 295fa82c1 and fb8d548ba. Each FX_BryarAltHitWall separates charges 2–3 and 4–5. WeaponImpactEffect selects the corresponding surface flash, preserving actor hits. Raven quads use the surface plane, sampled rotation, radius, alpha and tint. The front near thresholds are 24 in both campaigns, 16 in Outcast MP and zero in Academy MP. The Academy waterfall splash imports its oriented stage. Check remote charge delivery separately in both arenas. Arbitrary moving bolt offsets still need a native converter binding and a rotating attachment check.

## X1 aim, charge and release

X1.3 compares 85f5846 code and CODE-mp, d71d53e8 code and codemp, and OpenJK 260c59c2. Revisit JKX 7eeb0aed7, d3528dcae, 3e425b0d5 and 2ecc29637. See [weapon dispatch](jkx-weapon-source-inventory.md#x1-weapon-dispatch) and [batch checks](jkx-sourcemap-qualification.md#x1-aim-and-release-checks). Source findings follow.

- **weapon-pose**. CG_MapTorsoToWeaponFrame maps drop 6–10, raise 11–14 in campaigns or 10–13 in arenas. Attacks map the first six torso frames. Campaigns use attacks 1–4, Outcast arena 1–12, Academy arena 1–4 and 10. Both arenas include thermal throws and the Force busy holster. PresentHand samples converted clips on new local frames without advancing the combat RNG. Native SetFrame cannot interpolate between distinct MD5 clips at boundaries. Animation export and weapon presentation need a continuous track or two-clip blending check for 10→11 and attack→idle.
- **gun-camera**. CG_RunEmplacedWeapon backs off 20 along the seat axis. GetEyePosition applies the extra 35 lift only without an operator private view. Keep Academy E-Web eye positioning and scripted camera ownership.
- **remote-weapon-binding**. Compare CG_CheckPlayerG2Weapons on snapshot change in Outcast and predicted actor submission in Academy. Follow cannot replace another actor’s equipment. The native pair attaches to its own player, independently of the viewed slot. UpdateWeapon waits for both model generations, skips dead players, and prediction excludes spectators. OwnerDied retires the weapon. ClientStale clears remote presentation. PresentNetworkFlight consumes the replicated throw and ClearThrow restores the held hilt. BindPlayerSabers owns Academy hilt substitutions. Torso loss in the retail guard corresponds to postmortem severing in JKX. Verify following a player through throw, death, respawn and PVS loss.
- **muzzle-charge**. Both CG_AddViewWeapon and CG_Player use vertex white with 0.7 alpha. Preserve the one-second ramp, DEMP2 scale and enhanced charge light. Arena CG_AddPlayerWeapon consumes remote Bowcaster primary and DEMP2 alternate charge, in addition to Bryar. ReadFromSnapshot filters by life, current slot and spectator state. PresentedChargeStart reads an observer-only clock, leaving command replay and projectile creation untouched. Native world model bounds remain the fallback for missing muzzle joints.
- **weapon-discharge**. CG_FireWeapon and CG_DoMuzzleFlash use the active fire mode. Keep authored audio, native flashes and JKX lighting. Only Outcast arena applies the charged, rocket, repeater and flechette release shake branch. Academy’s release block is commented in the original, restored by OpenJK. Keep the existing Academy kick. The animation clock and confirmed shot gate prevent extra release requests. Compare accepted versus cancelled charge and remote feedback.
- **campaign-rocket-lock**. CG_ScanForRocketLock uses the reticle target. DrawReticle records its spawn ID before projection. Both campaign launchers consume that sample, including Force interceptions, with a nominal ray when unavailable. The 500 ms reacquisition rule and stored excess dwell distinguish a brief miss from a new target.
- **rocket-lock**. PM_RocketLock uses the unsnapped muzzle in both arenas. FreezeWedges distinguishes misses and intervening non-clients by title. The Academy vehicle path reads authoritative seat target and timing on the host. A remote pilot lacks the corresponding seat snapshot sample. Vehicle networking owns that dependency. Compare the host and a remote pilot before enabling that indicator.
- **crosshair-choice**. The two archives share nine reticle images. Outcast declared ten and Academy one. OpenJK supports nine. Keep Outcast default B and Academy default A. Classic validates the custom choice against the converted registry and uses the existing preview and dynamic arena selector. Stock retains its own list. Retained UI owns the fixed 20-stop Game Options slider. Check the range after switching style, and verify mounted overrides separately.
- **reticle**. Q4 projects the traced point using the active view. Arena name display respects falling, concealment, client lifetime, role and team with a final 200 ms fade. Academy color uses pilot, NPC, owner and team information where available. World conversion and snapshot owners still need full target flags, authored tint and remote NPC allegiance. Compare mounted sight overrides, fog and team changes.
- **zoom-mask**. Optics consumes the existing HUD scale and title media. Retain the enhanced binocular display. Campaign light sampling still needs a renderer input. Check lit versus dark views, battery depletion and missing Academy overlays before closing the campaign paths.

## X1 projectile presentation

X1.4 compares Outcast 85f5846 and Academy d71d53e8 with OpenJK 260c59c2. Revisit 7eeb0aed7, 7d5fca981, 267051a17, 456ece435 and aeffa5110. See [weapon decisions](jkx-weapon-source-inventory.md#x1-projectile-decisions), [world dispatch](jkx-world-source-inventory.md#x1-point-weapon-repeats) and [checks](jkx-sourcemap-qualification.md#x1-projectile-checks). The earlier H10 and H11 findings remain historical.

- **bolt-flight**. FX_BryarAltProjectileThink repeats the charge effect once per level above one. The two campaign callbacks use the 75 ms launch or reflection ramp. Arena callbacks normalize trDelta and use positive Z at rest. Keep the existing SP heading fallback, enhanced cores and glow. ReadLayers now limits repeated layers to charged Bryar media. Check levels one through five through local prediction and remote snapshot launch.
- **concussion-beam**. Academy alternate lines follow the entire SP path and stop at the final 64-unit sample in MP. Native ring declarations share the same source file. Bind each mode's sprite rotation, near distance and decay in the converter. Compare by taking shots inside and beyond the first sample. **repeater-distortion** keeps the two Academy arena feature gates, per-frame spin, camera distance steps and clamped renderer copy. A stationary projectile now reaches the shell submission. Inspect a grazing viewport edge separately.
- **fragments**. Both campaigns call CG_Chunks on stone pain and broken brushes. ExportCampaignChunks supplies the native material bank, sounds and model references for the local brush bounds. Q4 traces and client models handle bounce, lost support, gravity and terminal fade. Academy arena siege brushes and rotors use the PVS relay. Check opaque material fading, moving floors, first bounce and missing references after reconversion. BreakableModel still needs custom model debris. Outcast MP g_mover.c:1678 selects EV_DEBRIS with distinct custom model and sound indices. Its installed stock archive lacks rock_small, rock_med, rock_big, wood and glchunks, with only two of six generic pieces. Q3ArenaBreakable and the arena brush death event need an Outcast media and event path. Check an explicit model, missing default rock and disabled debris independently.
- **surface-debris**. Academy arena CG_G2Animated compares removed surfaces each snapshot. Vehicle effects consume new wing and nose losses once before sustained fire, permit a later loss after repair and exclude landing gear. The native vehicle converter now imports the destruction burst. Emitter, Cylinder, thrown parts and individual wing and nose graphs still need the vehicle effect importer. Verify one burst per loss, fire without thrust and demo rewind. Inspect missing LS and YT dependencies before qualification.
- **shield-impact**. Outcast SP clears a previous pulse when armor returns zero. Academy SP keeps it then, but clears protection when an absorbed hit exhausts armor. Preserve the two joint-relative hits and 500 ms player window. Both player MP routes honor the PVS source, later deadline and 2 s cap. Outcast addresses client indices. Academy admits entity indices. The non-player armor and shell owners still need the campaign and Academy arena NPC paths. Check the last point of armor, simultaneous contacts and an offscreen client crossing the PVS.

## X1 actor impacts and debris

X1.4 follow-up to 11b949d44. Compare the releases 85f5846 and d71d53e8, OpenJK 260c59c2 and the current consumers. See [rifle defense](jkx-weapon-source-inventory.md#x1-arena-rifle-defense) and [qualification](jkx-sourcemap-qualification.md#x1-actor-and-debris-checks).

- **Personal armor**. Both campaigns report armor prevention for client-bearing NPCs as well as players (g_combat.cpp and cg_players.cpp). Share the 500 ms shell and two enhanced joint-local contacts. Outcast clears on zero prevention and retains the last hit at exhaustion. Academy retains the prior hit on zero and cancels on exhaustion. Exclude vehicle bodies. Outcast Galak's separate energy shield also takes contact hits. The shared player wrappers preserve the existing presentation and object lifetime. Clear NPC shells on stale, hidden, dead or destroyed actors.
- **Arena armor**. The client-index restriction in Outcast stays intact. Academy g_combat.c and cg_players.c also accept NPC victims. Report damage prevented separately from armor debited. Send the direction and capped amount in an appended NPC event to the victim PVS. The native spawn identifier protects reuse. Keep the longer deadline and direction on weaker hits. Player payloads, saves and snapshots are unchanged. Vehicle shielding keeps its own owner.
- **Campaign fragments**. In both g_breakable.cpp versions the model break uses the intact midpoint and 20–25 pieces before the radius multiplier. Brush death uses 18–23 and pain uses 1–3. The custom _c1.md3 sibling is independent of the damaged or used model and of the explosion flag. Keep the material family when no sibling exists. No such sibling was found in the installed stock archives. Compare the material, radius and model choice before targets fire. JKX fb8d548ba covered model death without this path.
- **Outcast arena fragments**. g_mover.c EV_DEBRIS uses a separate model and sound. Keep the established instance, PVS, bounds and declaration transport from 7d5fca981. Reconstruct the count locally from the diagonal, with a 512-piece pool limit. Retain the asymmetric samples, 5–8 s flight, gravity on angles as well as position, 0.3 bounce, repeated sound at the prior trajectory base and stationary fade. The installed archives lack rock, wood, glass and four of six generic slots. Only generic pieces 1 and 2 are available. Check a custom model and sound with a second instance and a silent brush. No substitute art was added.
- **Academy arena fragments**. The two reachable G_Chunks callers pass zero for the custom slot in release and OpenJK. Keep the existing material path and CG_Chunks consumer. Do not assign the unrelated CG_CreateDebris route to this outcome.
- **Academy fighter surfaces**. Compare CG_CreateSurfaceDebris and its consumers in codemp/cgame/cg_players.c at d71d53e8 (7155, 7371, 7952) and OpenJK 260c59c2 (7314, 7530, 8106). Keep the damage edges from 11b949d44 separate from continuous smoke. Each restored surface can break again. For destructive profiles the converter follows the authored left, right and nose effects, including hyphenated model paths. The two profiles without surface destruction that name six absent graphs do not enter this path.
- **Native playback**. Ship parts use the ship direction, independent emitter axes, 4–5 second lifetime, elapsed-time spin and 12 ms fire trail samples. Preserve the two surface-aligned shockwaves for 1.5 and 2 seconds. Q4 BSE uses one guaranteed probe leg and a second optional leg with 0.15 bounce in place of freely sampled legs and 0.1–0.2 bounce. The client owns these effects. They do not consume server random draws.
- **Converter correction**. The Academy arena volume writer already emits the cues through WriteSiegeHealing. Remove the second emission from 11b949d44 and compare cue names by value across native and fixture string types.

## X2 saber feedback

- **Attack camera.** Compare G_CheckClampUcmd and PM_AdjustAnglesForBackAttack in 85f5846 and d71d53e8 with OpenJK and f490e4b14. Both campaigns consume the rear move even when the torso no longer matches. Outcast uses torso length and leg time. Academy uses leg time and length except for the upper super break and the mixed drain clock. The grabbed victim does not orbit. Roll stab requires a present and lit second saber. The Academy converter appends the two wall-run exits and second wall flip to gameplay rigs after existing indices. The Outcast movement producer only requests BACK1. BACK2 is a dormant Outcast camera case without a standard Kyle binding.
- **Campaign choices.** The Academy UI checks Fast first even when Strong is known. Missing single-style training defaults the new style to Fast, with no alternate. The displayed current style defaults to Medium outside Fast and Strong. The draft resets both hilt lists on each type selection and applies the reward only on acceptance. JKX keeps campaign progress in player state. See [cinematic equipment](jkx-mission-source-inventory.md#x2-getdown).
- **Arena choices.** Follow 3ed1701aa, 30cbf08b5 and 7310df4b6 through the arena draft, preview, userinfo and spawn validation. The in-game saber menu has no independent style row. UI_SetSaberBoxesandHilts concerns separate front-end art. UI_HasSetSaberOnly feeds the Jedi/Merc selector via UI_TrueJediEnabled. OpenJK reads server info before the game type there. The Force editor owner still needs the in-game selector and tests for the mode, disabled weapons and Force restrictions. These controls do not select a hilt.
- **Damage feedback.** CG_DamageFeedback and CG_DamageBlendBlob in the four retail paths consume quantized angles and a health-scaled kick. The shared view projects the sprite from eight units ahead, preserving native recoil, camera suppression and reduced flashing. Both campaigns aggregate armor and blood on accepted flesh pain and center world hits without reproducing the signed byte sentinel artifact. Arena feedback separates health, shield and mixed hits. Outcast wraps pitch, Academy clamps negatives and defers small hits. An appended unreliable view event reaches the victim and followers with life and view checks. Packet loss can omit a flash. No snapshot or save fields changed. See [X2 checks](jkx-sourcemap-qualification.md#x2-equipment-checks).

The JK3SP hilt-choice outcome stays partial. UI_ResetSaberCvars belongs to the new-character menu, which has no JKX entry point yet. The campaign UI owner should start with two saved custom hilts, enter character creation and verify a `single_1` primary and empty offhand while retaining colors. Reopening a loaded character or a mandatory story reward must preserve its equipment.

## X3 Force feedback

- **Active powers.** `CG_DrawActivePowers` and `CG_IsDurationPower` in 85f5846 and d71d53e8 consume the viewed actor. JKX follows the releases’ (96,400) and (160,332) anchors. OpenJK Academy moved the row back to (96,400). H17 in d3528dcae supplied the retail order. Check each timed bit against its own expiry, keep the instant heal out of the duration row, and append recovery separately. Both titles send Speed and Trick in the player snapshot. Academy sends Sight there too. Outcast uses its enhancement message, which also supplies the defensive clocks in both titles. Zoom and free spectators suppress the row. The local spectator controls stay separate.
- **Pickup icons.** Both releases draw flags without numbers, then the four timed pickups in PW order. The upper right stack skips pause independently of the active row. JKX uses the native match freeze and carries the four expiry times through equipment messages including late join. The team overlay uses the same item order and checks snapshot freshness. The final partial second displays zero and the exact expiry is hidden. CTY flag art and Xbox split screen remain outside the selected modes.
- **Speed trail scope correction.** The previous [exclusion](#scope-presentation-haste-trail) missed 85f5846 `code/cgame/cg_players.cpp:3572–3591`, confirmed in OpenJK codeJK2. The call from CG_Player emits a stationary 75 ms image for an NPC or third-person player. JKX 219847be2 limited it to Academy or arenas. Outcast uses white, Academy carries custom RGB and includes leap start and attack. Preserve the user trail switch. Arena Speed uses two velocity-spaced positions. Outcast keeps previous poses and Academy draws the current pose there. The unused Outcast Haste pickup branch remains inactive. The native converter now splits fixed and tinted layers on masked Speed surfaces, retaining the underlying opacity.

- **Shock.** In both campaigns and Academy MP the actor pass chooses joint traces and collision fallbacks for arcs. Outcast MP has the electric surface pass only. Preserve the final half-second’s wrapped brightness byte and nested crackle chance. The Academy server reports NPC shock deadlines, including short droid hits and DEMP2 contact. The Academy MP renderer’s fork counter starts at zero and decrements, so its branch flag alone produces no visible forks. Keep the existing campaign branches and separate weapon effects.
- **Body effects.** Building on 55edab4f5 and 9df065ccc, the shared actor pass uses the live pose and keeps local visibility separate from remote effects. Both campaigns combine Protect and Absorb. Academy adds strong shells, Rage and Drain. Outcast’s SET_FORCE_INVINCIBLE emits ten independently sampled ellipsoid points per frame. Both arenas separate Rage, Protect and Absorb. Academy observers get a one-second Absorb response through the existing team power event. Outcast Master glow is independent of Sight. Native shells retain scrolling, rotation and blends. Exact environment and turbulence UVs remain unverified. The Outcast Galak shield still needs its antenna attachment and curved RT_LATHE surface. The mechanical actor and presentation owners should check shield continuity and collapse separately from impact ripples.

## X3 Mastery and combat cameras

- Arena rank. Follow WP_InitForcePowers through Outcast 85f5846 CG_ServerCommand
  and Academy d71d53e8 CG_NewForceRank_f. OpenJK 260c59c2 restores invalid
  request handling. The [local receiver](../../src/game/jkx/mp/ForceLoadout.inl "jkxMultiplayerPlayer::PresentForceRankMP")
  uses Q4 team, rank and userinfo as in d3528dcae. It consumes the signal, avoids
  repeat offers on respawn, revalidates an open editor and respects demo and menu
  ownership. An explicit auto-join skips a first valid offer. Outcast skips the
  tournament offer. Special modes still publish team information.
- Arena presets. Retain the 30cbf08b5 Custom and side buckets. Outcast ui_main.c
  UpdateForceStatus suppresses allocation for any disabled power. Academy
  UI_AllForceDisabled hides the panel only for a complete mask. Individual powers
  remain locked. Aligned teams restrict side while spectators choose. The Classic
  editor reads MASTERY0 through MASTERY7 from the converted arena text.
- Camera. Both SP CG_MatrixEffect implementations drive an orbit. Speed supplies
  afterimages independently. The 88490c9e1 and 219847be2 time and camera paths
  now include Academy's MEF_LOOK_AT_ENEMY for vehicle theft, fatal crashes and
  mounted saber cuts. Track the subject by spawn identity. Hold the 145 degree
  offset and triple distance for half a second and release over the next half.
  Check target removal and rider transitions with the on-foot and seated cameras.
- Galak. The Outcast AI_GalakMech and CG_AddRefEntityWithPowerups path places
  the continuous shield on antenna_effect. [PresentShield](../../src/game/jkx/ai/GalakBubble.inl "jkxGalakMech::PresentShield")
  sweeps Raven's cubic profile in a transient native model. A one-second build
  and UV ripple accompany the two iridescent stages. Use the high-detail mesh
  instead of variable lathe LOD. Retain separate 43dff63c1 impact feedback.
  Verify raising, hits, destruction and restoration separately. This does not
  resolve unrelated shell UV and refraction differences from the earlier X3 pass.

## X4 actor poses

- **Replay.** Both campaigns seed leg turn on scripted relocation as CG_ResetPlayerEntity does on a warp. Q4 blends live channels. Q3Skeletal reverses authored frames before import for negative rates. H3 (57f0c8fff) already resets remote interpolation and preserves phase. Outcast MP samples rate changes on first frames and Academy MP takes them immediately. Verify a model swap during a stride and remote Speed activation.
- **Aim.** Both campaigns retain Motion correction with split-body, flip and spin guards. Academy CG_G2ClientSpineAngles above cg_motionBoneComp 2 samples the upper clip on a separate pose. Compare it with the live pelvis in player space without changing animation commands. Outcast retains its roll correction. Its arena variant keeps CG_SwingAngles and native spine weighting. Academy WP_SaberStartMissileBlockCheck also considers visible nonvehicle NPCs. Validate spawn identity separately from player life and honor the primary saber blocking flag. Check stale targets, concealment, occlusion and independent looks on re-entry.
- **Server bones.** Academy CG_G2ServerBoneAngles applies cranium and independent lens angles. The authoritative pose now survives loss of target visibility. See the NPC inventory for the new event and replay checks.
- **Deferred models.** Outcast CG_ActualLoadDeferredPlayers in 85f5846 checks trap_MemoryRemaining against 4,000,000 bytes. H1 (c37e909e1) keeps compatible resident models and explicit drains. The remaining cutoff is blocked on the Q4 model manager exposing a bounded allocation budget to the game. System RAM and SDL low-memory notices cannot measure Quake III hunk headroom. Once available, check a cold replacement below, at and above the threshold and ensure a rejected model does not retry each scoreboard frame.

## X4 mounted poses and holds

- **Both campaigns.** ScaleModelAxis preserves a zero or unit component. Native ReadPlacedTransform now leaves that basis vector at unit size unless a nonzero uniform override applies. Existing static MD3 conversion applies the result to geometry. SET_SCALE writes a distinct field. Dynamic NPC modelScale still needs per-axis animated bounds and attachment evaluation in the actor pose owner. Compare an asymmetrically scaled actor's hand bolt against the normal rig without modifying collision.
- **Both arenas.** CG_PlayerFlag uses a half-size carried model distinct from the 70 percent world flag. ExportCarriedFlags scales vertices, tags and bounds. PresentGearMP uses rendered lower_lumbar orientation, carrier-relative offset, pitch and roll. Keep the existing light and first-person suppression. Clear the model on drop and lifetime changes. Use stage_jk2_bots.py --deployables-only for each title. Check remote carriers, death and return. Orbiting Holocron models still require their own held-power visibility and scaled media in the gear owner.

## X4 actor scale and arena receivers

- **Both campaigns.** NPC_ParseParms in 85f5846 and d71d53e8 and the corresponding OpenJK paths apply non-default percentages in order. ScaleModelAxis leaves zero axes alone. Preserve the saber lock offset from 0730520ea. The native importer records separate render factors for unscaled duelists and Academy infantry. Already scaled skeletal exports retain their baked size. SubmitPresentationModel uses transient MD5 joints and local bounds so the model axis remains orthonormal. The native feet-space root already includes the 24-unit offset. Scale bound attachments and joint translations once, retaining rigid orientation and unchanged movement hulls. Check nonuniform lighting and direct joint consumers independently.
- **Both arenas.** World flags retain 0.7 scale and carried flags use 0.5. CG_General draws a second Holocron shell at 1.1 scale and two units lower. The ordinary pickup retains its own collision and model. CG_Player draws the lowest three held powers in enum order at half scale. Academy's original release comments out the held orbit. OpenJK 260c59c2 restores it, and JKX limits it to the explicitly selected Holocron rules from 93cd67ad2 and 4faa6e11b. Preserve the native mask and suppress first-person body media. Check the two inclined paths, faster horizontal path and handle release on death or stale actors. Academy arena NPCs already bake uniform profile size. The disabled Power Duel size experiment stays disabled. Dynamic Academy ICARUS iModelScale on generic movers still requires a replicated scale producer and receiver. Check a changed scale without respawning the mover.
- **Outcast MP deferred models.** The 85f5846 trap calls Hunk_MemoryRemaining, subtracting both high and low allocation peaks. Native Q4 ModelManager's static retention target at EndLevelLoad cannot measure remaining dynamic character space. Retain the c37e909e1 resident and queued behavior. The remaining 4,000,000-byte cutoff needs a bounded native allocation policy. Check a replacement on either side of the limit and permanent placeholder retention below it. Academy's CG_ActualLoadDeferredPlayers loads every queued valid client without this check.

## X4 event dispatch and animation cues

The comparison uses Raven Outcast `85f5846` and Academy `d71d53e8` with the corresponding OpenJK paths. These are source findings. See [batch checks](jkx-sourcemap-qualification.md#x4-event-dispatch-and-animation-cues) for the narrower runtime evidence.

- **Entity events.** Both campaign versions of `CG_CheckEvents` check a one-shot flag or the full embedded event before decoding its event bits. Q4 dispatches at the producer. Animator intervals exclude the old frame, mover notes consume their cursor, and the accepted roll emits once. No replicated SP event number is needed. The arena queue waits for event time, resolves the spawn generation and consumes each message. A removed sentry uses its persistent owner and captured point. For both arenas, `CG_InClientBitflags` is the team-power recipient test in `TeamForce.inl` (bda68b926), with caster PVS and instance filtering separate from the 32-bit mask. Saber feedback (718d2b904) now rejects expired or repeated future-life contacts before queue eviction. Clashes key on the tick and hits on the per-life sequence so concurrent victims survive. Q4 retains its native message formats.
- **Player events.** The SP external-event branch in `CG_CheckPlayerstateEvents` is disabled. Active changed entries correspond to direct events in JKX. Outcast uses `PM_AddEvent` on roll, Academy calls `G_StartRoll` and `G_AddEvent`. Both versions of `CG_EntityEvent` play jump voice and body independently. History 413e4f8ef covered forced speeder rolls only. Ordinary and landing rolls now emit after admission, using Kyle's converted custom sample or the selected Jaden voice. Force jump sound is separate. Water-level edges and stride contacts remain with the movement owners. Audit corrected jump and fall events separately from the roll check.
- **Faces.** Follow `CG_G2PlayerHeadAnims` through native amplitude, silence gaps, alert, frown, blink and death (0731a3d4c, be93726b5, 9d9befd78). Academy arena death expires the blink without resetting the expression clocks on revival. Outcast's `CG_PlayerHeadExtension` requires a separate head model and numbered skins. The four stock archives provide no player head.md3. This finding covers stock bindings only.
- **Shadows.** Following 75649b4d1, the common actor check retains cloak, trick, death and sand exceptions. Academy campaign camera mode 2 requests temporary contact marks. Clip the oriented footprint to native static world triangles at −20/+32 with 128 fragments and 384 vertices, retaining SP alpha and arena intensity. Cache unchanged projection inputs. Q4 owns dynamic shadows and rendered triangle topology. Check ledges, walker feet, camera exits and cost on large surfaces separately.

- **Frame cues.** Follow [NPC event bindings](jkx-npc-source-inventory.md#x4-event-dispatch-and-animation-cues) from the authored bank to native animation channels. Campaign playback still depends on the active pose owner and actual samples. Missing media have no substitute. Arena player events accept corrected hazard or item data per stream. The prediction owner still needs a rejection identity for speculative jump sounds.
- **Client notetracks.** The SP client callback in cg_ents.cpp has no active retail caller. Follow g_roff.cpp and fe7618950 through the JKX mover cursor, body sound, local effect offsets and orientation. Outcast consumes the first note. Academy follows OpenJK's multiple-note behavior. In Outcast MP the client receives non-looped playback separately. The 68 Outcast ROFs contain no notes. Academy's 92 contain 20 camera commands only. Camera cut, FOV and zoom belong to the separate camera consumer. Use an authored sound/effect fixture to check media playback independently of this dispatch finding.

## X4 damage and corpse cleanup

Compared Raven 85f5846 and d71d53e8, OpenJK and the previous JKX implementations in 88490c9e1, 219847be2, d6d14e0fe, 75649b4d1 and 267051a17. Source review and outstanding checks follow.

- All four renderers test interpolated disintegration alpha at 0.75. BurnFace clips the two edges crossing that threshold and preserves winding and interpolated vertex attributes on the native posed mesh. Draw and AddSurface keep the independent shell and native lighting. Freeze the smoke joint and use yaw-relative world contact. Campaigns expire at 2000 ms. Their unregistered extra scream fields remain silent. Both arena player effects include 1500 ms. Outcast MP omits shell and smoke. Initial reliable sync replays the original contact for a matching player life. Academy also replays NPC and animal contacts on first acknowledged visibility. Check late join, PVS re-entry and mesh seams separately.
- DeathFX uses the actor origin and upward emission. Probe, interrogator and heavy droid offsets follow class and broken component. Academy arena ground droids already broadcast upward. Campaign profile conversion still needs verified droidexplosion1 and class sounds on Mark and interrogator rigs. Check both wreck hits, probe height and the sentry fallback.
- Both campaigns request slow motion after a committed Jedi dodge or flip against the viewer above level five. Academy also checks accepted long leaps and PM_HoverTrace's projected fall, cooldown and landing. Scripted cameras suppress and cancel Academy shots. Keep original Outcast level four last-in-group behavior despite OpenJK broadening the saber case. Academy accepts the saber and Wampa exceptions. Check a camera takeover and an airborne speeder landing separately.
- CG_BodyQueueCopy samples the next frame and clamps at the death pose. Use the existing start clock on late copies. The native fallback freezes the last death frame. The corpse snapshot owner still needs immutable death weapon identity including thrown sabers. Check queue reuse after respawn. Academy CG_Rag_Trace only considers world geometry. Native AF on compatible remote copies retains forced fallers. Live players and listen hosts need isolated presentation physics because idAF::Start replaces authoritative physics. Campaigns keep the authored final pose handoff. Test moving doors against static walls, pilot release and incompatible rigs.
- ArenaIcons retains Outcast friends and Academy role checks. Siege overrides come from the team theme FriendlyShader via ReadSiegeTeam and PublishMultiplayerArena. Regenerate arena metadata and targeting assets before checking ally markers on both sides. DrawSightHealthJK3SP needs a renderer submission comparison beyond 32 subjects. MP TargetHealth needs replicated arena NPC maxima and ownership for the pilot bar. BuildField still receives truncated shield half-extents. Check odd spans in both directions, 50 ms overlap and the damage boundary at 399/400 ms before changing replication.

## X5 dialogue and voice routing

Compared CG_CustomSound and G_SpeechEvent at 85f5846 and d71d53e8, OpenJK 260c59c2 and JKX f2e050824, e6a06478f and d1af99a2a. Preserve Outcast MP case-sensitive tokens and slot-zero player fallback. Academy MP imports basic, combat, extra and Jedi banks by profile. Speaker activation resolves the NPC key separately from player, Duel and team aliases. Missing slots remain silent and retain the use callback. Reconvert maps containing previously unresolved NPC speaker aliases. Campaign imports expand Outcast combat and extra slots. Academy jdetected uses the battle alias. Keep recipient variants and numbered retries separate from arena exact lookup. Unlisted third-party sound sets still need profile data.

Arena script tasks prevent ordinary combat chatter. Honor unnumbered warning, turn and push-fail requests and retain the debounce on absent samples. Test interruption and silence as well as actor, group and skip gates. See [script ownership](jkx-mission-source-inventory.md#x5-dialogue-and-voice-routing).

Both MP w_force implementations use five tracking channels. Jump, Speed, the shared Protect/Absorb/Rage loop, Rage start and Seeing use the native player emitter and channel replacement. The local listener follows the player number plus one. ClearSoundTrackersMP resets the channels on life and stale transitions. The separate positional ICARUS path has no tracking. Check simultaneous loops, replacement, cancellation, stale re-entry and local versus remote listeners. No additional arbitrary tracker producer appeared in either release.

## X6 load media and compose text

X6.1 follows the registration and draw paths across Outcast 85f5846, Academy d71d53e8 and OpenJK 260c59c2. The starting points were b1ff3675c and c37e909e1 for registration, 04f3efec8 for text, d6db5d2e4 for meter clocks and 0371fd552 for arena overlays.

- **Media and loading.** Both CG_RegisterSounds and CG_RegisterGraphics include contacts without a corresponding map entity. LoadMap registers the converted title's contact banks on fresh loads and restoration. CacheDictionaryMedia now recognizes the native hilt model and audio, trail, dropped key and wreck models and mine beam shader. It leaves source GLMs and collision decisions alone. Keep the existing arena item-index pass. Additional event-only voice banks and effect references still need per-profile media audits. Check cold first use against the declared sound, material and effect lists.
- **Opening.** CG_DrawInformation and CG_LoadBar share nine 40-unit steps. The Academy release includes demo and Yavin1. Maintained OpenJK only tests Yavin1. Full saves retain the existing screen. Classic uses the localized SP_INGAME_ALONGTIME line breaks and CT_ICON_BLUE over black. The original additive tick shader samples load_tick2. The native converter exports both surrounds and caps with shared image resolution. Q4 owns fractional progress and user input. An enabled continue gate restores the ordinary prompt.
- **Arena.** Both titles compose the hostname, pure notice, MOTD, map, game type and limits from live server data over the levelshot. The Q4 transfer dialog and cancellation path remain independent. Session still needs remaining rule descriptions, Siege-specific instructions, connection states and timing comparisons. Test pending downloads, disconnect and reconnect separately from map travel.
- **Text.** Both SP CG_DrawProportionalString paths paint left-aligned medium text even where inventory measurement uses the small face. Both arena releases call UI_DrawProportionalString. Academy's CG_DrawProportionalString and CG_DrawStringExt bindings describe OpenJK additions. Preserve the half-width score offset, leaderboard faces and shadow styles, color escapes and grid UVs. ClassicPic keeps each supplied rectangle. Native scaling and Unicode fallback remain active.
- **Center messages.** Both campaigns use one bounded slot. Kyle uses cg_centertime, Jaden three seconds. The original Academy exit prompt used 87 percent. Maintain OpenJK's lower placement and vehicle override. JKX only offers Jump where it releases control. Both arena releases truncate long lines. Outcast keeps that rule and Academy adopts OpenJK BugFix19 wrapping at a UTF-8 boundary. Section-qualified lookup and server substitutions preserve unknown tokens. Private Duel uses the same notice receiver.
- **Dials.** Preserve Outcast padding versus digit advances, reverse layer order and independent MP ammunition art. Arena pause shifts the local warning deadlines. Academy SP uses the actor's Force ceiling. Academy MP truncates only the vital increments, including the first partially filled armor segment. Force and ammunition retain fractional steps. See [qualification](jkx-sourcemap-qualification.md#x6-load-media-and-compose-text) for the limits of the live checks.

## X6 overlays and menu data

Second pass over X6.1, starting from 4da47d11f. Reviewed the Outcast 85f5846 and Academy d71d53e8 releases, OpenJK 260c59c2 and the JKX paths introduced at 88490c9e1, 04f3efec8, 88b4b9264 and 25fdea1dc. Counts below describe source scope. Live checks are tracked in [qualification](jkx-sourcemap-qualification.md#x6-overlays-and-menu-data).

- **Overlay order.** The two SP CG_Draw2D paths place the zoom mask before scrolling text and captions. Cinematic cameras return there. Miscellaneous cameras retain center text. Academy Sight follows those gates. Both arena versions skip normal status while scores are held but keep match information, warmup and follow feedback beneath the board. The local slot owns score display while following. Intermission takes precedence. JKX keeps separate native menus, VR, Stock and enhanced effects. Exact ordering of independent full-screen effects, spectator reticles and simultaneous status icons still needs comparison.
- **Fade.** Both arena CG_FadeColor functions reject a zero start, keep white RGB and fade alpha over the last 200 ms. OpenJK Academy also rejects a future start. Use elapsed time for the match and native absolute deadlines for campaign pickups. CG_ScoresUp starts the release interval. CG_DrawOldScoreboard reads the first color component, so the board stays white through the tail. Warmup suppresses automatic death boards. Both releases comment out CG_DrawReward. Native chat and kill rows have no demonstrated CG_FadeColor consumer. Retain the native ownership of the match pause.
- **HUD model.** CG_Draw3DModel uses a 30-degree isolated scene and no world shadows. The release renderer supplies 150 plus 32 ambient, 150 directional light and a normalized default sun. Native icon lighting uses separate declarations. Red model bounds position both flag colors, independent of stand visibility. Academy Siege uses OpenJK's 8,8 location instead of the release's 64,48. The objective must be carried by the first-person viewer in an active round. Check model appearance and lit surfaces in both flag modes and a carried Siege objective. Map-specific sun overrides remain unverified.
- **Menu data.** CG_LoadMenus and CG_ParseMenu select jk2hud.txt or jahud.txt. The native converter reads the shipped asset and window blocks into declarations, preserving signed extents. Outcast SP derives the selector prongs and strip from iconbackground. Outcast arena CG_LoadHudMenu only resets the menus and uses fallback geometry. Academy uses authored selector, mount, gauge and timer rectangles. Its disabled background stays disabled. Both campaigns support loadhud. Academy MP follows OpenJK's restored command. JKX reloads converted declarations, with native menu and control resources remaining independently owned.
- **Scrolling.** Both campaigns route Q3_ScrollText through CG_ScrollText_f to CG_ScrollText and CG_DrawScrollText. Preserve the PC width of 624, x of 8, medium glyph advances, 128 rows, terminal breaks and one and a half font heights per row. The last row clears at the upper edge after one pixel per 50 ms. The Academy 720 branch concerns Xbox. Neither campaign archive scan found an authored SET_SCROLLTEXT instruction. A controlled receiver is needed for multilingual scrolling checks.
- **Server feedback.** CG_Print_f receives literal text. The command handlers call the native game console in this unified session. The previous FormatPrint link describes a distinct ICARUS channel. The SP where prefix, spawn diagnostic and undead mode text have live command consumers. Campaign session ownership of the initial connect message still needs comparison at fresh start versus full restore and map transition. Only Outcast emits the connected rename message. The unused SP chat receiver cannot establish a live sender.

## X6 media and session layers

X6.1 follows 25fdea1dc and 2aaae817e. Compare Jedi-Outcast 85f5846 code and CODE-mp, Jedi Academy d71d53e8 code and codemp, and the corresponding OpenJK paths. These findings concern converted content and active callers. The qualification log tracks runtime observations separately.

* **Loading and connection.** Both arena cg_info implementations use the server's restrictions, mastery and game rules. DrawArenaLoadRules reads native server info using the title's converted language IDs. Suppress ordinary Duel instructions for Power Duel and generic rules in Siege. Session retains its native map background, cancel handling and transport. UI_DisplayDownloadInfo waits for 4096 bytes and a whole second. Use binary units and widened intermediate products for large archives, clock notation for ETA and omit estimates without a total. Updater transfers have no package file. SP ui_connect.cpp has no arena download loop. Academy draws the menu background and refreshes the screen on updates. The inactive connection dialog strings do not supply campaign text.
* **Academy campaign.** CG_DrawInformation distinguishes initial yavin1 from a restore. CG_DrawLoadingScreen and ui/loadscreen.menu place a 266 × 200 map picture over load_back, then center the inventory rows in 540 units with eight icons per row. Use carried native slots and positive ranks in showPowers order. The native converter exports the background, unknown fallback and levelshots alongside the shared bar. Resolve available mission briefings through jk3_presentation. Q4 owns glyph metrics, pacifier fraction, safe viewport, continue input and full-save state. No synthetic starter kit for empty carry data.
* **Map audio and graphics.** In all four CG_RegisterSounds and CG_RegisterGraphics paths, trace active consumers through LoadMap, CacheDictionaryMedia, SpawnMapEntities and the converted item tables. Resolve scene overlays, blade art, delayed fx and arena banks before use. Keep the ObjectiveMessageMP recipients for Saga and Siege. Academy CG_LoadCISounds adds team and duel banks when the actual voice is bound, including deferred models. Outcast does not run that Academy bank path. Optional missing samples stay absent. Native declarations and render-world loading replace configstring registration.
* **Campaign prints and layers.** Compare g_client ClientConnect and ClientUserinfoChanged with sv_client and sv_init. Only accepted first entry reports the local name. Carry and full restore skip it. The original Outcast connected rename survives here even though OpenJK comments it out. Academy also omits it. CG_Draw2D orders battery and recovery before zoom, then script layers, selectors, stats, pickup and use hints. Preserve native captions, view effects and credits.
* **Arena layers.** Compare CG_Draw2D, CG_DrawUpperRight and CG_ScanForCrosshairEntity. Locks, active powers and Academy gauges precede the scope. Spectator and reticle decisions use the viewed actor. Both team votes and the Outcast vote precede the lagometer. Academy's ordinary vote is part of the upper-right pause gate. Keep the scoreboard release, match feedback and native postprocessing independent.

Check a carried loadout, transfer cancellation, first use after map change, rename on restore, simultaneous votes, scope and spectator transitions. These source adaptations do not assert identical pixels or live coverage of every branch.

The three-client check exposed late number and reticle declarations despite the earlier scene pass. Both CG_RegisterGraphics paths preload the HUD. RegisterSceneMedia now revisits the selected HUD's material dictionary after level loading begins and registers every selectable entry from the reticle table used by ReticleDef. Keep the existing Academy layout windows, including their mode gate. The match harness checks for late digits, Outcast resource ticks and reticles across the initial load and reconnect.

FFA2 also requires academy_hud_media for numbered images. The separate academy_classic layout supplies windows and picture keys. RegisterArenaMedia follows UI_InitForceShaders for free stars and selectable ranks. CacheRegisteredItems now resolves Academy pickup icons after checking the active map item mask. See the [qualification sequence](jkx-sourcemap-qualification.md#x6-media-and-session-layers) for the failed intermediate check and follow-up.

## X6 menu input and lifecycle

The H22 command bridge (ed36e6168), Academy saber pages (e67ec6602) and arena presets (30cbf08b5) cover active Classic pages. Compare Raven 85f5846 code and CODE-mp and d71d53e8 code and codemp ui/ui_shared with the corresponding OpenJK desktop callers. Native retained controls own the front end. Classic menus use typed events. Those two routes do not implement a general retail script VM.

- Campaign input. Follow Menu_HandleKey, Item_SetFocus and Rect_ContainsPoint into the two datapads. Ignore borders, decorative selected pages and unavailable arrows. Focus sounds follow changes, not repeated motion. Academy Moves links primary selection to a timed second click. Keep separate Help and Back, dismiss Help before changing the underlying page, and release mandatory saber input on player death.
- Campaign actions. Script_SetCvar stores tier_mapname and Script_Exec consumes it through vstr. Import the 15 row actions, the weapon_menu exclusion and three positive conditions as data. Selection resolves the declaration. Confirm validates the final stem and compiled map before changing inventory, preserving script redirects. Old declarations retain the previous table. No menu text enters the command buffer. The Academy reward path and tier return stay separate.
- Arena input. Raven Menus_HandleOOBClick and ingame_playerforce onClose run setForce with no team change. Follow UI_UpdateClientForcePowers through typed submission on Escape or an outside click. Explicit Cancel and shutdown discard edits. Retain desktop keypad handling found in OpenJK. Draw the editor and communications for the local client after the viewed actor and scoreboard, independent of spectator HUD ownership.
- Motion. Academy Menu_TransitionItemByName and Item_Paint step once per eligible paint. Preserve reversal, authored tier planet rectangles and separate hilt transitions. The active Outcast pages have no equivalent motion. No inference about unconverted front-end transitions follows from that absence.

Remaining scope belongs to menu import and retained UI. Check arbitrary action and conditional blocks, nested stack capture, mouse exit and leave-focus scripts, looped voice and music, and orbit or scale against additional retail pages. Academy Siege spectator and auto-team controls still need their authored bindings. These broader contracts remain partial. Live evidence is recorded separately in [qualification](jkx-sourcemap-qualification.md#x6-menu-input-and-lifecycle).

## X6 menu capture and conditions

Follow-up to [Classic menu input](#x6-menu-input-and-lifecycle), d8820585d. Compared CL_KeyEvent and UI_SetActiveMenu in Raven 85f5846 and d71d53e8, OpenJK's desktop clients, and the JKX session and asynchronous user command paths. H22 (ed36e6168) introduced typed commands. Capturing a session event alone still allowed an asynchronous attack press.

- Both campaigns and arenas release existing gameplay bindings. Outcast SP ends processing at button release. The other three paths can forward key-up to the UI. Session remembers the pointer owner across intervening focus changes. UsercmdGen limits suppression of new presses to the Force and communications editors, including Academy's campaign saber editor. Release after closing cannot start an attack. Map initialization and shutdown clear ownership. Normal campaign datapad input still uses player commands.
- Both campaigns support named datapad pages according to title. New power information selects Force first. Outcast inventory now iterates owned entries including the seeker and sentry and resolves the original strip descriptions. Academy Menus_ActivateByName opens both first-story tutorials. Closing Help restores a valid parent row. Map takeover, death and failure release the previous editor. Reward state uses existing player keys. See [mission constraints](jkx-mission-source-inventory.md#x6-menu-capture-and-conditions).
- Academy Item_EnableShowViaCvar swaps the list and test for cvarSubString. Tier completion now tests whole tokens case-insensitively for drawing, navigation and acceptance. Native import preserves mission disable tokens, weapon story lists and authored portrait choices. Story restrictions intersect loadout eligibility. Both arena playerforce menus hide team powers outside team modes. Server-disabled visible rows remain distinct.
- Academy siege_class spectator and automatic team actions use the authored controls, textures and labels. Compare [team admission](jkx-modes-source-inventory.md#x6-menu-capture-and-conditions). No corresponding Outcast Siege controls exist.

Still partial across the generic menu families. Next verify front-end page loading, open and close hooks, enable and visibility conditions on non-campaign pages, owner-draw captures, deferred actions, and looping menu sound. Academy datapad still needs the extended power descriptions. Typed activation does not load arbitrary menu files. See [checks](jkx-sourcemap-qualification.md#x6-menu-capture-and-conditions).

## X6 menu event scripts

X6.1 follows the active controls from the retail menu definitions through their native consumers. Compare Outcast 85f5846 and Academy d71d53e8, OpenJK codeJK2/code and codemp, and JKX ed36e6168, d8820585d and e6fa7b2e2. The desktop Item_Action, Item_SetFocus, Item_MouseLeave and Menu_HandleKey paths dispatch scripts. Q4 owns input delivery and the retained desktop menus. JKX executes typed Classic events. No retail text is passed to the console.

- **Shared SP**. UI_RunMenuScript advances the selected weapon or power on page entry. CG_DPNextWeapon_f and CG_DPNextForcePower_f skip unknown entries. Keep the two cursors independent, including reopen, and distinguish page selection from list movement. Outcast queues commands and Academy updates directly. JKX updates the active GUI synchronously. Inventory is Outcast-specific. Academy orders the five additional powers with showDataPadPowers, restores Sense descriptions and rank text, and plays the Moves action cue only for an action. Escape has its own Academy cue. The tab shortcut closes silently.
- **Academy selection**. The campaign menus put focus on Next after acknowledgment and hide Back. Tiers one and two play the reply first. Tier three assigns focus first. Force selection stops the old voice. The converter reads the seven addweaponselection or addthrowweaponselection arguments and checks the pool before storing the ammo and cue. DEMP and repeater appear out of slot order. Trip mines use the detpack cue. A removal does not replay the purchase. Both Help menus reference an absent sound/misc/nomenu.wav. Report it at conversion and keep Done silent. Only the story3 startmap action on the mission summary selects t1_inter. Keep the required map check and player state on failure. The campaign content owner must stage that map before the successful travel check.
- **Shared MP**. Both ingame_playerforce menus run setForce on entry and closure. UI_UpdateClientForcePowers, UI_ForcePowerRank_HandleKey and Cmd_ForceChanged_f separate the request from acceptance. Publish the legal allocation, suppress duplicate change notices and spectator feedback, and retain server spawn authority. Match the authored action cue even for a rejected rank purchase. Leave restores visual feedback independently of keyboard focus. Outcast can route none or same through auto team selection. JKX keeps team requests explicit to preserve native tournament ownership. Academy Siege restores focus cues on available team, objective and class controls. Arena menus have no campaign player or story owner.
- **Scope remaining**. Classic Apply dismisses the Force editor. The original ingame_player page requires the X6.2 layout and groups and X6.3 name editor, then the team visibility and join actions can be exercised for both titles. Test successful and rejected joins. Generic item script execution, deferred events and other desktop menu families still require independent comparisons. These concrete callbacks do not establish full interpreter equivalence. No changes to saves, wire formats or user command replay.

## X6 menu layout and visibility

The X6.2 review follows Outcast 85f5846 and Academy d71d53e8, OpenJK codeJK2/code/codemp, and JKX d8820585d, e6fa7b2e2 and af2fe4930. In both multiplayer releases UI_BuildQ3Model_List, UI_HeadCountByColor, FEEDER_Q3HEADS and UI_OwnerDraw supply player controls. Both campaign ui_shared implementations match named items or groups. Only Academy uses the tier selection, Force allocation and weapon group scripts. Q4 owns input delivery, drawing and the retained front end.

- **Arena layout and painting**. The native converter reads both ingame_player menus. Repeated names keep distinct source-order entries. Match rect, text, backgrounds, action groups and owner draws to the title. The Classic Force page opens this parent after in-menu Apply. Keep console commit, teardown and Escape separate. Preserve model and skin selection, role and side, explicit team requests and the appropriate equipment controls. Native server admission remains authoritative. Compare JK2 saber color buttons with Academy saber configuration. Current button layers omit the Outcast texture distortion. Name entry, Academy custom character editing and drag scrolling remain X6.3 controls.
- **Campaign layout and groups**. The native converter preserves button_glow coordinates for the fifteen mission choices, Back, Accept and the Help windows. A moved deallocate button replaces a hidden Force control at the corresponding point. UI_ShowForceLevelDesc uses the selected rank including the pending point. Passive powers, fully upgraded entries, saber and pistol remain readable on hover. Keep the last description when the pointer leaves and clear the tint. Outcast does not enter this campaign screen.
- **Deferred scripts**. Both titles use VideoSetup in their settings menus. Script_Defer tests ui_r_modified and the warning calls Script_RunDeferred. Outcast MP also consumes ui_rules_backout once. Academy SP defines Script_Delay. The retained system.rui onBack handler uses settings.dirty and pending number drafts. UI_RetainedSettingsCanReturn queries the settings owner, then ReturnSystemSettings guards recursive back events. Discard cancels and dismisses, Apply waits for confirmation where needed and continueEditing returns to editing. This is native partial coverage of leaving a dirty page. It does not preserve an arbitrary script cursor or Outcast rules backout. Check dirty, clean, busy and nested warning paths.
- **Cinematic scope**. A scan of the installed menu files found no explicit cinematic items or delay tokens. The arena owner-draw code nevertheless supports preview loops and missing-movie fallbacks. Neither archive supplies matching map preview RoQs. RetainedUI still lacks a leased movie draw operation. Keep all four cinematic outcomes missing until the presentation owner can test a real rectangle with stop, reopen, clipping and fallback. Campaign fullscreen movies and animated planets do not qualify.

## X6 character and control editing

Compare Raven Outcast MP 85f5846 and Academy d71d53e8 with OpenJK codeJK2, code and codemp. JKX fab705f9d imported the arena player pages. The Q4 input handoff in e6fa7b2e2 supplies pointer capture. The following decisions extend those owners.

- Both multiplayer versions of Item_TextField_HandleKey put the cursor at the start of the field and use control-H for Backspace. JKX forwards native text as a numeric character and keeps the 26-byte menu draft separate from Q4's archived userinfo. Moving into the Force page retains the draft. Apply publishes it. Menu teardown releases SDL text entry. The existing bitmap character range remains in effect. Academy paste, generic field widgets and complete editing shortcuts remain open.
- In the two arena implementations of Item_ListBox_HandleKey, arrow and thumb movement scroll the list independently of UI_FeederSelection. Outcast uses a horizontal row and sets both model keys. Academy uses six-column movement and clears custom tint on selection of a standard model. The inherited odd last-page rule is based on visible rows. JKX retains the Q4 appearance and team validation paths from 30cbf08b5 and 367889f16. This covers the active portrait feeder, not every general list or model script.
- Academy campaign UI_BuildPlayerModel_List and UI_FeederSelection require a part icon. The native importer enumerates only eligible parts for cycling. Explicit valid skins still work through playerModel. Starting a new species resets all part rows and the authored tint. Character.cpp continues to own validation and application under its existing title guard (c37e909e1 and 5063f0dc7). Outcast SP has no corresponding retail playerchoice data. The shared OpenJK UI source alone cannot establish that it shipped. Character previews and a graphical Academy creation page remain open.
- All four controls menus refer to force_throw, force_pull, force_speed, force_distract and force_heal. After 451de65e2 and ec83a2c11, these spellings were still absent and the named command called the campaign-only path. Register both forms with the active game command owner. Campaigns use the existing player action, arenas use one native impulse. Retained key assignment and per-device defaults stay with Q4. Classic Force rows are still absent. The native settings option handler and gameplay CVar tables retain their previous assessments. Registering a console command does not implement a retail game CVar.

## X6 settings and text

Compare pinned Raven 85f5846 and d71d53e8, OpenJK code and codemp, the retained controls from e79fa3e73, capture integration c1f316eaf and the Classic setup page at 6a4475a21. Scope comprises 20 outcomes from the X6.4 selection before regrouping.

Raven's Item_Slider_HandleKey and Scroll_Slider_ThumbFunc map pointer travel into a bounded value. Native retained PointerPart, Pointer, SliderValue and SliderKey provide the equivalent bounded proposals for all four variants. Q4 applies authored ticks and commits the preview on release. The slider outcome measures input and bounds only. Vid setup uses native apply and cancellation transactions. The legacy GL information page and individual settings still need separate comparisons.

OpenJK UI_UpdateScreenshot normalizes ui_screenshotType on registration and changes. R_InitCommands and R_CheckCvars now normalize before capture for both campaigns and Academy MP. The explicit menu command keeps its own fallback and preserves recognized spelling. Ordinary screenshots retain r_screenshotFormat. Outcast MP has no corresponding source outcome.

Academy SP Item_TextScroll_BuildLines, Paint, MaxScroll and HandleKey map to ScrollLines, ScrollParagraph and ScrollInput in campaign selection. Story, briefing and rank text retain authored rectangles and scroll by row. Wheel input follows OpenJK. Other menu lists and the general layout system remain partial.

Both arena Item_Paint paths center descriptions with clearance, with Academy using the small second font. Native conversion now imports the authored anewhope and arialnb faces where requested. Arena setup uses actual glyph bearings and advances. The Academy name hint has an explicit ink bound between panel and actions to avoid overlap. Unavailable glyphs still use native fallback. General menu coverage remains partial.

## X6 campaign completion and libraries

Compare Raven 85f5846 and d71d53e8, OpenJK and the native paths from b760f1d60, c1f316eaf and c5cc2b3fe. This group covers the nine responsibilities selected before X6.5 regrouping.

- CG_DrawCredits in both campaigns ends cinematic acceleration and releases the camera. Outcast queues cinematic outcast before disconnect, Academy disconnects directly. The shared game frame now processes the handoff so skipped draws cannot strand the clock. The session stops game tics while playing a movie. World state records the request before playback so the next tic handles completion or skip once. Native conversion reads duration and audio presence and stages the original Outcast movie. CG_DrawInformation is the separate loading path.
- Outcast CG_MissionCompletion uses a strict favorite-weapon comparison, zero-safe two-decimal accuracy, and hides both lower columns without counted saber use. CaptureMissionSummaryJK2 and the session transfer already populate that information, unlike the earlier scope finding. Q4 owns glyph placement, panel and transition lifetime. This is coverage of the information, with exact artwork and font matching still open.
- CG_DrawIntermission delegates to CG_DrawScoreboard. Both campaigns select an explicit failure or a dead player past the deadline and suppress paused drawing. DrawMissionFailureSP provides the reason and native reload controls. Academy calls an interactive menu once. The corresponding pointer-driven page is still missing. Exercise a death, an explicit failure and a paused camera release separately.
- ReadSaveDirectory and CreateNextSaveName map to Q4's compatible save list and the first free campaign slot. An untouched suggestion advances after successful save. Preserve explicit names and selected overwrites, reserve interrupted files and clamp focus after deletion. UI_HandleLoadSelection consumes the load request and preview, not just the separately published save row. MP has no campaign save page.
- UI_LoadDemos uses root recordings in Outcast MP. OpenJK Academy adds InitLoadDemoContext and UI_LoadDemosInDirectory, absent in the pinned Academy MP UI. The shared front end can enumerate either native title's recording before entering a map. Preserve root formats and directory-qualified nested playback through eight levels, bound traversal to 2048 folders and nested collection to 2048 total results. Delete remains root only. No live UI_StartDemoLoop caller was found. Foreign demo protocols require a separate reader.
- UI_LoadMods consumes directory and description pairs. The Outcast SP call is commented out and the original Academy MP release lacks the later OpenJK enumeration. Q4 ListMods and the retained selection path own installed native manifests across variants. OpenJK UI_FilterDir feeds server filtering. JKX adds valid installed directories during explicit cycling, preserving the existing refresh selection and server-discovered entries. A loose Raven PK3 alone is not a native mod.
- idAnimatedEntity::ScalePresentation now owns the joint scratch formerly in jkxNPC. Both campaigns retain existing scale decisions. Academy MP may independently request the same palette execution. The renderer still gets rigid axes. See [scripted scale](jkx-mission-source-inventory.md#x6-campaign-completion-and-libraries).

## X6 failure and scale

For presentation.campaign-result, Raven 85f5846 and d71d53e8 and the corresponding OpenJK SP cg_scoreboard.cpp files route CG_DrawIntermission to CG_DrawScoreboard. The SP comparison found tests for PM_INTERMISSION but no separate assignment requiring an arena scoreboard. Both games suppress results during pause and wait strictly past missionStatusDeadTime unless a script forces failure. The Academy menu also waits for the camera. Preserve the Classic ownership introduced before 88b9a93e7 and leave Stock and both arenas alone.

Outcast draws the red heading and reason at 230 and 260 and the small cyan instruction at 450. Academy uses missionfailed.menu with focus pulse, hints, three recovery actions and a fourth tier-dependent mission selector. [Campaign input](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::HandleInput") takes over after the camera. Mouse and keyboard navigation use the same selection. The move to a new mission returns only the previous allocation and keeps the failed player out of ordinary campaign exits. Native [session handling](../../src/framework/Session.cpp "idSessionLocal::RunGameTic") resolves checkpoint ownership, including the existing devmap restart rule, and opens the retained load browser in place. The normal quickload command resolves the current profile slot. Outcast keeps native restart handling. Q4 controls and font rasterization remain native adaptations.

X6ResultTest covers layout, tier count and the delay and camera gates. No shipped script in the 1,356 Outcast and 1,011 Academy program inventories used SET_MISSIONSTATUSTIME. Custom timing setters remain a separate scripting dependency. See the [batch checks](jkx-sourcemap-qualification.md#x6-failure-and-scale) for observed paths.

## X6 glyph color

The X6 failure-screen captures exposed a shared text issue in the native font conversion used by both SP and MP. ArenaFont from fab705f9d and 209adb8d1 exported vertexColor while [the glyph painter](../../src/game/jkx/mp/hud/ArenaFont.inl "PaintArenaTextMP") uses SetColor and DrawStretchPic. GuiModel initializes those vertices to white and places the requested RGBA in the surface shader parameters. The atlas stage must read those parameters with colored. Preserve the existing glyph metrics, menu layout, palette, timing and other picture materials. Refresh both titles through the native arena-text task. Check seven atlas stages with jkx_classic_assets.py and compare the Pit and Yavin1b failure messages with [the matched captures](jkx-sourcemap-qualification.md#x6-failure-and-scale).

## X7 server and match setup

### Create Server

Both PC UI_RunMenuScript startServer paths (85f5846 CODE-mp/ui/ui_main.c and d71d53e8 codemp/ui/ui_main.c, retained by OpenJK) interleave eight blue and red pairs. Values above one address a zero-based roster after subtracting two. Keep the converted title's ordered roster from 30cbf08b5 and the input owner from d8820585d. On the host, ui_addbot optionally selects a name or index. ui_quickBots applies ui_blueteam1…8 and ui_redteam1…8 with g_spSkill through the normal server bot manager. The Create Server request preserves the launch marker across a module reload. Map changes, minimum population and manual addbot remain independent. The per-slot graphical editor, legacy opponent badges and handicap page remain incomplete. Test mixed slots at an odd player limit, with spaces in a name and a listen host, then switch maps without replaying the draft.

UI_MapCountByGameType groups Team FFA with FFA. Converted arena declarations require their authored Duel flag. Both browsers keep a filtered empty list when no compatible arena exists. An explicit all-modes view can still inspect the others. Validate the final selection after rotation edits. Both titles set the duel frag limit to one. Academy also resets the timer, enforces minimum seats for Duel and Power Duel and replaces hostname command separators with dots. Stock Q4 map rules keep their prior fallback. Retail tier pages remain outside the arena browser.

Levelshot follow-up. UI_FeederSelection selects `levelshots/<map>` at 85f5846 CODE-mp/ui/ui_main.c:5611 and OpenJK 260c59c2 codemp/ui/ui_main.c:8988. Native Q3ArenaText.inl::ArenaLevelshots called by ExportArenaText uses existing ReadArena and assetSet_t::List archive override precedence. Only playable named arenas exported, archived JPEG signature verified in place for all 19 JK2 and 23 JK3 names. Outcast uses levelshots/, Academy levelshots/mp/ (the existing campaign border export is nonrecursive). RetainedPauseShot in Session.cpp reads local normalized map declaration title, arenaOrder and path, accepts a safe single stem matching title and considers `textures/<title>/hud/levelshots/<stem>.jpg` after any explicit loadimage. It still checks UI_RetainedImageSource and Session_ImageInstalled. ValidImageSource in src/ui/retained/Document.cpp rejects traversal, RetainedUI.cpp and Material.cpp:5710 explicitly accept these direct _retained/ paths. Reuses all ordinary create, join, detail and cycle previews. Unknown/missing images preserve native fallback. UI retained gate checks installed path and rejected subfolder; jkx_classic_assets checks number, names and JPEG signature. Check the selected and hovered previews on ffa_raven and ffa2.

### Browser and connection

X7.1 browser. JK2MP release 85f5846 CODE-mp/ui/ui_main.c is the PC comparison. d71d53e8 codemp/ui/ui_main.c:9729 UI_JoinServer is XBL/SystemLink, with network display/status logic disabled. Use PC OpenJK 260c59c2 codemp/ui/ui_main.c for Academy, not a console network port. No SP clients. Native Q4 transport and game modes, both retained and original menus. Prior git 74778baeb hardened packets, 3f8385d02 retained inspector, c1f316eaf selection stability and stop, 88b9a93e7 installed mod filters. No protocol or save changes.

presentation.server-filter. JK2MP UI_BuildServerDisplayList:4634 and JK3MP OpenJK :7411 use listed source, favorites, full, empty, gametype, mod, sorted insertion. Existing idServerScan::InfoResponse/Cmp/ApplyFilter/IsFiltered/VisibleServers/UpdateFilterByMod retain native titles, tokens, modifiers and extra password choices. New ServerBrowserValidInfo for JK3MP based on :7307 UI_ServerInfoIsValid and ui_xcvar.h:57 ui_browserFilterInvalidInfo default 1, applied to short listing equivalents. Check first-party local mapDef title jk3, guard blank color-stripped names and ASCII control bytes in listing fields, keep printable UTF-8 and legitimate multiline status. JK2MP preserves address fallback. Unknown maps keep native behavior until mapDef title available.

presentation.server-join. JK2MP UI_RunMenuScript:4093-4101 ordinary and found player join by endpoint. OpenJK JK3MP UI_CheckPassword:5607 and UI_JoinServer:5649. Session_menu.cpp::Session_ConfirmServerJoin now invoked in idSessionLocal::HandleMainMenuCommands and HandleRetainedJoinGameRequest after selection, before changing spectator preference. ServerScan.cpp::idServerScan::CheckJoinAddress checks visible endpoint, locked Academy maps prompt using existing localized MSG_PROMPT, cancel or hidden/replaced endpoint aborts before changing credentials. Native idAsyncClient::ProcessPrintMessage denial handles incorrect password/unknown maps, typed IP native. Search uses identical rows.

presentation.server-refresh. JK2MP UI_StartServerRefresh:6988, OpenJK JK3MP :10500 with UI_DoServerRefresh and DrawServerRefreshDate. Native Session_ScanServers delegates LAN/master/favorites, AddServer, NetScan, RunFrame, StopRefresh gate timed replies. ServerRefreshDate and SetupLANScan/NetScan now capture localized native time at refresh, UpdateLoadProgress displays at completion in both. No persisted per-source history in native menu, no transaction identity in overlapping master UDP responses. Scheduling supported, track native differences. Check switch to Favorites midscan, Back, full and incremental, delayed master and stale challenge.

presentation.server-status. UI_BuildFindPlayerList/UI_GetServerStatusInfo/UI_BuildServerStatus and UI_DrawServerMOTD use status polling and cl_motdString (JK2MP :4649, JK3MP OpenJK :7426,7606,7856). JKX GetServerDetails now displays sanitized roster plus transmitted client pings and optional si_motd in eight-setting budget, keeping modifiers. GUIUpdateHover and PublishRetainedJoinDetail consume it. SetPlayerSearch filters actual replies with names, map and mode. Partial. idAsyncServer infoResponse only transmits slots, pings, rates, names, fitted serverinfo dictionary (optional si_motd); no player score or master cl_motdString. Do not equate server message and global master feed. Need explicit protocol decision for live status scores and master messaging. Check roster changes on refresh.

### Client configuration

Both campaigns use CG_ConfigStringModified -> CG_ParseServerinfo / CG_NewClientinfo. Both arenas also call CG_SetConfigValues. OpenJK retains those routes. Native initial declarations plus CacheDictionaryMedia, jkxLightSwitch::SetStyle, jkxCinematicMusic::SelectMusic and the weather owners replace media-index notifications. Session -> idGameLocal::SetUserInfo -> idPlayer::UserInfoChanged delivers user changes. No Q3 string transport added.
- JK3SP correction. d71d53e8 client/cl_main.cpp:1354 (snd USERINFO, SAVEGAME), game/g_client.cpp:457 and cgame/cg_players.cpp:539 load the basic and combat banks from snd. H1 c37e909e1 and 6a4475a21 loaded them on character changes only. jkx::characterSelection_t::Apply and jkx::UpdatePlayerVoiceJK3SP now share jkx::BindCharacterVoice. idPlayer::Think refreshes an edited snd independently of the rig. Restore takes the saved player bank before the next tick. A missing converted bank retains the known selection. Stays local to avoid exposing SP settings through network userinfo. No save layout or protocol change. X7ConfigTest.inl covers jkx::VoiceUpdateJK3SP choices. Check staged Yavin1b, set snd jaden_male then jaden_fmle while jumping, save, switch, restore and check the voice plus unchanged body. Unknown bank should warn and retain its predecessor.
- JK2SP CG_NewClientinfo:438 chooses Kyle except sex=female asks for Kyla. Zero Kyla paths in 14,832 unique Outcast `assets*.pk3` entries. Retain the shipped Kyle player bank. Kyla media and conversion would need a source bank and jump/pain test. No Academy snd route.
- JK2MP/JK3MP received GAME_RELIABLE_MESSAGE_SERVERINFO in idGameLocal::ClientProcessReliableMessage calls idGameLocal::SetServerInfo. Initial map, live rescan, time warning and scoreboard/HUD use serverInfo and native score/time/objective snapshots. Userinfo flows into idPlayer::UpdateModelSetup -> jkxMultiplayerPlayer::SetupGameModelMP, RegisterPlayerVoiceMP. Staged voice declarations have 28 JK2 banks with 17 keys and 43 JK3 banks of 16 or 17 keys. Only snd_gasp optional, explicitly deleted when absent. Existing forced/deferred, class and team appearance refresh retained. No raw ui_about_* consumer exists. Check two clients for team/skin, scoreboard deferred load, server timelimit changes and reconnect.
- Keep overall status partial until dynamic media changes (H1/H2/H7/H8 native owners), client join, save/restore and simultaneous appearance updates are qualified. No new unsupported arena UI fields.

## X7 commands and announcements

Compared Outcast 85f5846 code and CODE-mp, Academy d71d53e8 code and codemp, OpenJK 260c59c2. Git history 097d2bdd1 (orders/private), 3e425b0d5 (H20 direct/chat), 6a4475a21 (command aliases), e6fa7b2e2 (input capture), 2aaae817e (HUD). JKX resolver confirmed SysCmds.cpp registration of Cmd_ArenaTell_f, PlayerView.cpp calls into DrawReticle, server and listen paths into ProcessArenaTell and ClientProcessReliableMessage through native game and demo consumers.

* presentation.direct-chat JK2MP/JK3MP supported through shared typed tell path. cg_consolecmds.c:137-194/156-182 CG_TellTarget_f, CG_TellAttacker_f plus Outcast CG_VoiceTell*; cg_main.c CG_CrosshairPlayer (1000 ms, slot 0 valid except CG_TargetCommand_f), CG_LastAttacker, g_cmds.c Cmd_Tell_f:1109/1666. src/game/jkx/gamesys/Crosshair.inl idPlayer::DrawReticle now records active view's scan on local sender including follow (MultiplayerGame.cpp supplies viewPlayer to SingleView), clears across handoff before retaining Outcast fog. src/game/gamesys/SysCmds.cpp Cmd_ArenaTell_f rechecks viewed and recipient spawn IDs, instance and freshness. Calls native server or local ProcessArenaTell, ArenaAttackerMP, RouteVoiceMP. src/game/jkx/mp/ArenaChat.h ChatViewSlotMP, ChatPrefixBytesMP, RemoveChatEscapeMP, ArenaChatMP. Private paste clipped at native field boundary without partial UTF-8 or dangling color escape. Typed recipient separate from message unlike Raven's 128-byte formatted command. Existing attacker authority differs from PERS_ATTACKER snapshot timing. Player.cpp damage records sender's last attacker for server resolution on receipt. A subsequent hit en route can change recipient and spectator does not inherit followed actor's attacker. Exact timing would require replicated last attacker identity. SP lacks this command family.
* presentation.client-command-dispatch all four resolved at router level (Q4 + JKX). cg_consolecmds CG_InitConsoleCommands, CG_ConsoleCommand and cmdcmp where present. idGameLocal::InitConsoleCommands + idCmdSystemLocal::ExecuteTokenizedString register local handlers, native usercmd and typed server routes replace generic text pass-through. SP datapadCommands cycle inventory/Force/weapons, both MP arena command tables, Outcast taskCommandsJK2MP + voiceAliasesJK2MP. New Cmd_ViewSizeMP restores arena sizeup/sizedown +/-10 through existing cg_viewsize clamp and PlayerView.cpp viewport. Native _showScores owns press/release. No generic forwarding of unknown strings. Distinguish router from full legacy alias catalog, G2 dev controls and camera dumps. Academy arena briefing/siegeCvarUpdate/siegeCompleteCvarUpdate use live SiegeMenu.inl mask page instead of separate retail commands. Individual legacy aliases remain outside the router finding.
* presentation.server-command-dispatch JK2MP/JK3MP resolved at router level (mixed). cg_servercmds.c CG_ServerCommand, svcmdcmp and CG_RemoveChatEscapeChar (also OpenJK codemp/cgame/cg_servercmds.c:1107). src/game/Game_network.cpp idGameLocal::ClientProcessReliableMessage dispatches typed announcements, scores and events. Now validates arena chat exhaustion and strips ASCII 0x19 before display, including parameter and speaker. ServerProcessReliableMessage checks chat and tell payloads before delivery, Cmd_Say and Cmd_ArenaTell_f remove separators also for listen. Strict native unknown opcode handling and wire layouts retained. Dynamic remapShader remains separate.
* presentation.server-command-dispatch JK2SP/JK3SP unchanged typed mission adapter, partial for full CG_ServerCommand/svcmdcmp surface. src/tools/q3converter/Q3Icarus.cpp WriteIcarusBody -> src/game/jkx/sp/camera/Interface.inl idEntity::Event_SetDisplayText, Subtitles.inl for speech. No generic raw CG_ServerCommand stream. Dynamic cs, clientLevelShot and individual diagnostic console commands need separate producing-owner proof before counting them as equivalent. Check converted center and scroll messages + subtitle playback and dynamic config producer.


### Arena sound queues
Both campaigns excluded. CG_CheckLocalSounds is commented out in 85f5846 code/cgame/cg_playerstate.cpp:252 and d71d53e8 code/cgame/cg_playerstate.cpp:263. Neither has a buffered announcer in cg_view.cpp. Both arenas share the MP dispatch in idMultiplayerGame::CommonRun for casual DM/Duel/TDM/CTF including mapped special rules, excluding managed and Q4 Arena campaign. Existing H20 port 3e425b0d5. JKX resolver PlayAnnouncerSounds <- CommonRun, fresh MultiplayerGame.cpp v17 and Game_local.cpp v35 clean.
- presentation.buffered-announcements JK2MP/JK3MP. CG_AddBufferedSound and CG_PlayBufferedSounds CODE-mp/cgame/cg_view.c:1291/1306 and codemp/cgame/cg_view.c:2590/2605 (OpenJK:1839/1854). Nineteen usable slots, drop oldest safely, reject missing handles, strictly greater than 750 ms after prior playback. Producers include CG_CheckLocalSounds, cg_event.c team events and cg_consolecmds.c spWin/spLose. Keep native queue, title banks and Q4 shader fallback. idMultiplayerGame::ScheduleAnnouncerSound now validates the resolved shader before eviction. PlayAnnouncerSounds uses jkx::BufferedClipMP and jkx::bufferedAnnouncementsMP_t::Ready/Played for independent timing. A waiting CTF cue no longer blocks native pause/vote cues. ClearAnnouncerSounds resets both, RebaseCompetitivePauseFrame preserves both deadlines through gameplay pauses. Game_local.cpp idGameLocal::SetServerInfo preserves the FIFO while ScheduleTimeAnnouncements reschedules native clock cues. Native Q4 current speech priority and queue storage retained. No new console command aliases. Source supported for active playback. Verify in each title overlapping flag takes, returns and lead or tie, overflow, pause and vote then resume with developer traces.
- presentation.local-announcements JK2MP/JK3MP. CG_TransitionPlayerState -> CG_CheckLocalSounds cg_playerstate.c:295 and codemp counterpart. JK2 personal lead acquired/lost, tied silent, loss only above zero. Academy disables individual lead changes. Both direct one/five minute and buffered frag warnings share strict 3000 ms gate. jkx::CheckLocalSoundsMP now uses jkx::localAnnouncementsMP_t::Observe to retain own prior rank and tie even when native rankedPlayers was rebuilt elsewhere. Resets comparison on listener or team change, records suppressed transitions during cooldown. Live timelimit changes retain one-shot warning history and gate, but still permit a newly crossed unseen threshold. Both pins reset on map restart, OpenJK codemp cg_servercmds.c:176/182 additionally resets warnings on edits, not adopted. Existing jkxMultiplayerPlayer::ReadFromSnapshot local pain >3 and server pain route are independent. JK2AWARDS guarded. Verify live rank changes, spectator switch, hit/respawn, time limit edit while flag cues pending in both titles. Native phase and match clock rules retained. The announcement queues are local.

- presentation.team-orders JK2MP implemented for supported CTF. Cmd_OrderJK2MP and CheckOrderPendingJK2MP now localize Everyone, recheck OrderRecipientJK2MP on roster shrink and route self through Cmd_TeamTask_f. CG_NextOrder_f, CG_CheckOrderPending, CG_SelectPrevPlayer/NextPlayer and cg_draw.c:3811 use strict 3s delay or selection flush, selected teammate task vs global. Neither release sends a gesture for these orders. q_shared.h:1643–1654 explicitly removes buttons, bg_pmove.c:3710–3746 #if 0. No .voice load means no live acceptOrderTime or acceptLeader producer. Confirm/deny retain vtell 0 yes/no. CTY depends on mode owner, once available exercise flag-taken skips there too. The CTY branch remains partial.

Raven CG_AddToTeamChat keeps the Outcast optional eight-row team history separate from the normal feed. Respect disabled height, the 80-column wrap and colour continuation. Academy CG_ChatBox_AddString and DrawStrings sort five timed messages by expiry within the 550-unit width. Preserve scoreboard placement and isolate them from unrelated notices. Check long UTF-8 lines and changing durations.

CG_DrawVote and CG_DrawTeamVote retain different title layouts and the separate y=90 team row. Neither pin plays the commented vote beep. OpenJK later moved the Academy global prompt. H20 (3e425b0d5) drew the global ballot but D4 (ef73b9487) held team counts on the host. PublishTeamVotesMP now delivers changes to eligible clients for PublishRemasteredHud. Exercise private vote and chat visibility on both sides. Source review here does not establish live playback.

## X7 follow scores and rotation

JK2MP 85f5846 CODE-mp, JK3MP d71d53e8 codemp, OpenJK 260c59c2 codemp. These displays only run in multiplayer. Git 0371fd552 H19 roster, portraits and clocks, 88b4b9264 H21 team status/flags, 25fdea1dc and 2aaae817e X6 Classic font and layout. Warm jkx resolver confirmed MultiplayerGame.cpp DrawScoreBoard -> jkxClassicMatchHud::DrawScoreboard, ClassicTeamInfoMP -> DrawTeamOverlayMP -> TeamPowerupsMP, DrawMatch -> DrawDuelOpponentMP and both callers of DrawDuelistHealthJK3MP.

* presentation.match-board rows. Both cg_scoreboard.c CG_GetTeamCount / CG_DrawOldScoreboard (Outcast 385-498, Academy 695-828) cap groups before reserving losing team rows. MultiplayerGame.cpp idMultiplayerGame::ClassicScoreRowsMP now calls Match.h BoardLeadingRowsMP. First 19-row page keeps at least 10 leaders when a large leading team would crowd out the other side. Displaced players remain available by scrolling and local tail. Scoreboard.inl BoardSummaryMP skips Power Duel place text per Academy :522. BoardMarkerMP -> BoardClassIconJK3MP resolves active legal Siege role against team, converted map class and declaration name, then 24/12 icon per :152. Retain native ping, localized spectator labels and scrolling. Keep Outcast rows implemented. Academy normal row presentation supported, check 11 vs 9 teams, scroll and held board in Siege and Power Duel. Remote Outcast losses and review-ready markers require replicated source. Player.cpp jkxMultiplayerPlayer::WriteToSnapshot/ReadFromSnapshot carry losses only in Academy. ClassicScoreRowsMP uses server-only reviewAdvanceReady.
* presentation.match-board awards. Both CG_DrawTourneyScoreboard bodies are empty. JK2AWARDS disabled, no active medal strip to invent. Active CG_DrawOldScoreboard :291 / :441 shows winner + INGAMETEXT_DUEL_WINS or MP_INGAME_DUEL_WINS centered x320 y40, white outlined medium 1.0 at intermission. Remains missing for authoritative winner. g_main.c CS_CLIENT_DUELWINNER :740 / :1599ff has no persistent owner on native clients. rvDuelGameState::PackState sends current contenders, roundLoser server-only and rotation can replace an entrant. Avoid guessing from scores or slot. Check equal-score health tiebreak, late joins through review and after queue rotation before claiming winner. Existing BoardSummaryMP still uses versus title.
* presentation.spectate. Both CG_DrawSpectator / CG_DrawFollow :3266/3503 and :7200/7532. Implemented free/follow decisions via PlayerView.cpp SingleView and ClassicHud.cpp DrawMatch -> Match.inl DrawFreeSpectatorMP, DrawFollowMP, DuelTitleMP. Now use native Proportional medium at actual authored y and scale with localized queue/join cues, distinct follow role and viewed name. Check free->follow->free, swap Power Duel lone/double, hidden scores, and queue before both seats filled. Academy optional health caveat below.
* presentation.duel-opponent. CG_DrawEnemyInfo 1682 / 3771. JK2 supported for reciprocal private + ranked opponents and Master. DrawDuelOpponentMP restores both unclaimed saber icon/GET_SABER and FindMasterMP carrier/MASTERY7 from snapshot isJediMaster. OpenJK restores Academy Master mode. Power Duel excluded. Academy g_main.c:472,2995 g_showDuelHealths integer SERVERINFO default 0, CG_DrawDuelistHealth, SetDuelistHealthsFromConfigString. New DrawDuelistHealthJK3MP, Match.h ShowDuelHealthJK3MP and DuelHealthRatioJK3MP gate free Duel >=1, opponent >=2, clamp health/100. Native idPlayer snapshots carry health but only current, same-instance actors drawn. Partial Academy outside PVS as CS_CLIENT_DUELHEALTHS has no independent carrier, no protocol change. As in OpenJK align both bars 12 above portrait, preserving JKX Academy portraits x70 and x516 y368. Raven right x586 y372 clips. Check 0/1/2 server, overhealth, behind walls, private and Power exclusions.
* presentation.team-overlay. Outcast CG_DrawTeamOverlay:1904, Academy release disabled :4984, OpenJK restored :3835/4079. Both CG_ParseTeamInfo via native ClassicTeamInfoMP. Keep ranked/slot policy and eight-row caps. Team.inl TeamPowerupsMP + Team.h TeamPowerMaskMP now use rvCTFGameState flag carriers independently of actor visibility, clear drops, retain timed pickups only when snapshot current. Remaining partial for unseen timed boosts without team report mask. Check out-of-PVS carrier leaves base and drops, plus location width and expiration on visible teammates.

- presentation.match-summary JK2MP/JK3MP. Raven 85f5846 CODE-mp/cgame/cg_draw.c:2135 and d71d53e8 codemp/cgame/cg_draw.c:4970 CG_DrawUpperRight call CG_DrawTimer, CG_DrawEnemyInfo and CG_DrawMiniScoreboard. Both cg_main.c cvar tables default cg_drawTimer=0 and cg_drawScores=1 archived. OpenJK codemp cg_draw.c:2895/4088 retains these branches. Both campaigns excluded. H19 0371fd552 and 367889f16 left a generic clock and two raw team numbers including Siege. jkxClassicMatchHud::DrawMatch now calls DrawElapsedMP (idMultiplayerGame::PublishRemasteredHud -> oq4_elapsed from existing pause-adjusted matchStartedTime), DrawTeamSummaryMP and DrawLeaderSummaryMP in src/game/jkx/mp/hud/Summary.inl. JK2MP fixed 16x16 shadowed glyphs, JK3MP native proportional font. Existing cg_drawTimer selects elapsed m:ss instead of remaining match time. Keep the existing default enhanced clock and Siege clock. Team line localized red first, blue second, cg_drawScores gated, Siege suppressed, JKX flag rows retained separately. jkx::TeamSummaryMP, jkx::LeaderSummaryMP in Summary.h. CalculateRanks uses CS_CLIENT_DUELWINNER for sortedClients[0] outside duels in FFA. JKX uses the ranked list instead of the HUD's player1_name. Both display leader portrait, name and translated score label, Academy allows missing icon, Outcast requires it. DrawDuelOpponentMP gets precedence including the Master's separate branch. Both pins comment out the FFA two-place line. Preserve JKX Outcast comparison and gap as extra information without duplicating a rendered leader. BoardSummaryMP remains the separate held-board/review summary. Mixed native data and JKX presentation, no wire or save change. Source supported for these branches, visual parity pending. Check ties and follow, timed FFA with cg_drawTimer 0 and 1, each team's CTF with cg_drawScores 0/1 and both flags, Academy Siege objectives without a mini-score, HUD scale and simultaneous vote/overlay. Verify timer with paused/late-joining client.
- presentation.postgame-record JK2MP remains a skirmish dependency. 85f5846 game/g_main.c:196/1085 exposes ui_singlePlayerActive default empty, only true calls game/g_arenas.c:20 UpdateTournamentInfo. ui/ui_main.c:3482/3511/4142/4144 UI_StartSkirmish, nextSkirmish and SkirmishStart. Searched 173 Outcast assets*.pk3 text/menu/config candidates. Four ui/jk2mp/ingame.menu cvarTests, zero launcher actions. ui/ui_atoms.c:194/341 direct postgame command needs ui_currentMap, timeToBeat, ui_matchStartTime, g_spSkill and real award counters. Only victorious strict score improvement writes games/<map>_<game>.game. No supported launcher or record page, do not connect ordinary online review to this or PublishArenaCampaignDecidedResult (native Q4 only). Future skirmish UI owner must provide launch context, load/clear and comparison, then test loss, tie, best time and strict score improvement. Verify ordinary review creates no local .game. Academy codemp game/g_main.c:2062 comments out the producer even though command source remains. SP excluded. No new file writes.

### Warmup, connection and death notices

Raven 85f5846 CG_DrawWarmup counts the current second, announcing three, two and one. Academy d71d53e8 retains the display function but its server clears the original clock. OpenJK 260c59c2 restores server warmup. Keep JKX's existing native countdown and native announcer for that phase. DrawWarmupMP shares the retail scale and localized labels, with contender names from DuelTitleMP including the third Power Duel seat. Reset the old count when leaving Outcast warmup. Check repeated countdown, interrupted rosters and followed players. The native ready prompt remains available.

H19 (0371fd552) and H26 (3001c48d5) use the Outcast and maintained OpenJK history graph in both titles. The Academy release only calls CG_DrawDisconnect here. Sample on the final new prediction frame independently of HUD visibility and suppress local server history. Ping and percentage loss come from native player state and idMsgChannel. Sequence gaps remain red. Neither native title has a SNAPFLAG_RATE_DELAYED equivalent. The snapshot producer must distinguish bandwidth delays from skipped sends before testing yellow columns under rate limits. Do not equate packet loss with server throttling.

CG_Obituary and CG_PlaceString use the lethal cause and local rank. The old H19 slot alone could credit a held weapon for Grip or Lightning. Both w_force.c paths use MOD_FORCE_DARK. DamageCauseMP now differentiates those powers, sniper fire, alternate repeater, flechette grenade, sentry and fall declarations when available. Preserve the authoritative attacker and victim scores and ordinary ordinal rules. Verify remote delivery and a listen kill with another weapon held. Homing missiles and timed mines still require their projectile owner to preserve those modes through impact. A shared damage definition alone cannot establish the distinction.

The first X7.3 impaired follow capture showed the leader portrait over the cyan connection readout. Both Classic arena HUDs now right-align the numbers beside the graph, independently of leader, vote and team rows. The graph still uses its authored 48-column sample window. The layout correction leaves all outcome scores unchanged.

## X7 flags and objectives

This review covers arena presentation only. Both campaigns retain their own objectives. The comparisons use Outcast MP 85f5846, Academy MP d71d53e8 and OpenJK 260c59c2. The source findings below are independent of [qualification](jkx-sourcemap-qualification.md#x7-flags-and-objectives).

* **Flags and messages.** Following 88b4b9264 and 13e080e99, both Classic HUDs take possession from the viewed faction, as in the two cg_newDraw.c flag predicates. A dropped flag does not count. DrawFlagStatusMP reserves the second position for the crossed home flag only when both flags are taken. Outcast stacks horizontally and Academy vertically. PrintCTFMessage sends an invalid actor on an automatic return. Academy CG_GetCTFMessageEvent drops the unnamed text, unlike Outcast. Keep the independent team sound. Outcast accepts GT_CTY while the Academy release rejects it in g_main.c and OpenJK restores it. The game rules owner must supply Ysalamiri possession and check the CTY shaders in a real match before extending coverage.
* **Outcast Saga.** D8 (2021480bd) connected the native converter to arena notices. InitSagaMode and CG_InitSagaMode use case-sensitive Imperial, Rebel and Objective groups and the first exact paired key. ReadSaga requires quoted fields and a file shorter than 8192 bytes. Reject malformed input safely. Academy Siege retains the separate case-insensitive lookup. CG_SagaObjectiveCompleted uses the winner's objective group and the viewer's message. CG_SagaRoundOver uses the viewer's group and the round result. Follow copies the viewed faction as in g_active.c. Free spectators get neither notice. Print literal text before the announcer cue. Absent Saga fields stay silent. Stock Outcast archives lack a Saga arena and the two Kyle prototype fallback clips. Test custom content with both teams and a following client.
* **Academy radar.** CG_DrawRadar, SP_info_siege_radaricon and SiegeIconUse separate arbitrary markers from numbered goals. F26d9b933 introduced the H21 path. Native conversion now rejects missing or empty icons. Source order assigns the 31 independent network bits. SetRadar toggles visibility while OnRadar also gates numbered objectives on completion. DrawMatch suppresses radar for follow. The native HUD pins objectives and moving vehicles at 80% of range, drops ordinary distant teammates and applies relative altitude and the voice pulse. Vehicle prediction still needs missile owner and asteroid proximity data for the corresponding alarms. Check approach and separation in the vehicle qualification arena.
* **Academy class page.** The communications owner already opens the page once after the join offer for manual joins. Class counts now use the approved side and slot restored from the snapshot, following CG_GetClassCount and its class shader grouping. A pending userinfo change cannot move a player between counters. Check team changes and reinforcement separately. Equipment feeders still need the menu owner's converted weapon, holdable and Force icon lists and comparison against each selectable class.

### X7 Classic team colors

The four-client CTF check exposed a second instance of the font atlas defect fixed in d82590ceb. DrawTeamOverlayMP supplied a red surface color while ArenaImageMP emitted a vertex-colored stage. The submitted vertices are white, including the rotated radar arrow. Convert the two titles' team images to read the surface color and alpha. Keep the texture data and geometry intact. The arena-text receipt must be refreshed for an existing installation. The asset check now verifies the material keyword in each title.

## X8 wake and pursue creatures

Academy SP Sand Creature pulses use the movement particle converter with the source-oriented image alpha. Existing non-movement particles, tails, intervals and camera-facing effects keep their original path. Check wclouda and the sand mark against the authored motion and breach effect in the [creature batch](jkx-npc-source-inventory.md#x8-wake-and-pursue-creatures).

## X8 capture and release victims

Raven d71d53e8 FxSystem::GetBoltMatrix exchanges the first two axes. The native converter preserves negative Z on the mouth and imports four mrancor/breath groups for a 280 ms pulse. FxScheduler chooses spark elasticity once per particle. BSE accepts descending bounce ranges and leaves scalar random sequences unchanged. The Wampa uses the Rancor swipe sample. Humanoid models bind captive legs and hang poses. Check the pulse against direct damage, spark collision and channel interruption. Player severing uses the existing limb owner. NPC cut replication and death and jump cue equivalence remain unresolved.

## X9 Resolve boss phases

Trace EV_KOTHOS_BEAM through the two hand choices and linked partner separately from health transfer. Preserve the line and burst graphs from 7eeb0aed7. The Kothos pulse belongs on Rosh and eligible healers, with the independent rise interval. Academy sword and scepter effects are bound by the native duelist export. Outcast Galak's mechanical attachments and effects belong to its own export.

The native boss reader extends the existing runner envelopes. It exports sprite, light, beam, electricity, sound and impact stages into Q4 effect declarations. The runner's FinishSpawn curve seed remains owned by BSE. Keep visual differences open for the authored cylinder rims, randomized shader alternatives, Galak spark impacts and exact sphere distributions. Check the three slam rings and footprint against retail, including the two radius envelopes and height. The current oriented layer alone cannot verify the cylinder volume. Check additive intensity and transient sound ownership in Vulkan before claiming visual parity.

## X10 boarding and control

Outcast 85f5846 and Academy d71d53e8 PM_UpdateViewAngles and CG_RunEmplacedWeapon retain the original locked gun pitch range and Academy E-Web exception. CG_DrawActiveFrame scales SP aim to a quarter. Academy arena guns use a fifth. Outcast MP's reduction is walker-specific. Q4 publishes integer sensitivity only for the local player. Check entry, zoom, death, failed clearance and successful exit on a listen server. GetEyePosition owns the SP mount offset. The Academy arena CG_EmplacedView path retains its own yaw and pitch. CG_CheckPassengerTurretView requires the YT-1300 gunner joints. The native vehicle importer must first resolve the missing retail rig, then check both passenger view tags in a connected arena. Lambda's commented turrets do not substitute for it.

## X10 mounted weapon control

Both multiplayer TurretClientRun paths use the server aim request and creep each rendered hinge by integer arc choice, float snap and Raven's 361 wrap. Fold residual yaw above 360 only on idle. A clock rewind advances angles but skips that hinge write. Check remote idle, lock, shutdown and returning to visibility. Academy SP predicts muzzle position 75 ms horizontally and keeps the posed barrel for the flash before launch correction. MP uses the native bound effect offset and axis. Recheck a moving barrel on another client. Per-frame tag resampling and the four absent authored media references from H13 remain open.

Classic campaign health already uses player health for protected guns. For vulnerable seats Outcast uses the gun maximum and its health meter, Academy keeps the player maximum and vehicle frame. The H15 fixtures cover the denominators. Compare the rendered frames in protected and damageable seats during grouped qualification.

## X10 impacts and damage

Academy MP cg_draw.c at d71d53e8 gives lock precedence over crosshair, resolves the pilot to the fighter and holds the last panel one second before fading its hull images for two. OpenJK computes a fade but returns false on that path. DamageHud follows the release. The pilot sees fractional shield strength and the target reports tenths. Front, back, left and right indicators read bits in 0, 1, 3, 2 order. Hull pulses follow the sampled attachment while detached smoke stays in world space. JK2SP uses the combined walker and driver health range. JK3SP adds three AT-ST images after the tics.

Academy MP cg_weapons.c CG_VehicleWeaponImpact and cg_event.c hit, miss and metal paths share the shot impact owner with OpenJK SP cg_weapons.cpp. Proton impacts schedule four cylinders including the second at 350 ms and two with 550-unit culling. Remaining work belongs to the effect importer (check the 1000-unit parent spark runner and randomized scorch opacity against native decal lifetime) and renderer (check tcMod turb after environment mapping on MP shields, where base ST deformation cannot substitute). Verify moving attachments, late entry, delayed rings and damage panels in the grouped X10 run.

## X10 flight and recovery

H5 (f490e4b14) supplied campaign range, pitch, vertical offset and FOV via ClientThink_real and the mounted view. SP does not use arena lateral strafe. In codemp CG_CalcViewValues, unrestricted flight takes predicted vehicle angles, not the input angles. GetEyePosition now uses the hull before CG_OffsetFighterView's banked offset, four-unit hull sweep and second pullback sweep. Restricted views retain the ordinary chase path. Compare a bank against a wall while steering away. The YT-1300 turret camera requires an available rig and passenger turret attachment. Check CG_CheckPassengerTurretView separately when converted.

## X11 scene and visibility

X11.1 compares Jedi-Outcast 85f5846, Jedi-Academy d71d53e8 and OpenJK 260c59c2. The following findings describe source execution. Live checks remain in the X11 qualification group.

- **Static scenery**. Academy CG_DrawMiscEnts subtracts the squared frame diagonal before comparing against 8192 squared. CG_DrawMiscStaticModels in the arena subtracts the diagonal length from range. Retain the release's zero missing vector for MP culling independently of visible scale. OpenJK's radius and vector defaults differ. ExportPlacedModels and ReadPlacedTransform keep raw extents for WriteCollisionMap. SetStaticVisibilityJK3 recreates the range and zoffset + 1 sample on spawn and restore. AddAreaEntityRefs measures each view from the unshifted pivot and checks the adjusted point against native connected areas before ordinary portal culling. This uses Q4 connectivity in place of the old BSP PVS. Reconvert and check ctf2, siege_desert, ffa5 and Yavin on each side of the threshold. Rebuild the engine, renderer and game module together for game API 73 and renderer API 49.
- **Portal scene**. G_PortalifyEntities and CG_DrawSkyBoxPortal in both Academy modes separate the sky origin from a moving observer. H7's one-time runner PVS and trace select the local pulse or replicated runner. R_AddModelSurfaces and the renderer effect pass already reject a mismatching view. Light particles have independent render definitions. UpdateFromOwner now carries sky view -1 through InitLight and PresentLight. Normal first-person effects keep lighting the world. Check the same pulse in both views, with and without the authored MP orientation.
- **Campaign animation**. CG_General resolves hidden and shader-controlled models before the global ALLFAST clock. The only G_CreateObject sizing producer found in Academy is hidden by TieBomberThink, with none active in Outcast. ReadBreakableModels retains uniformly scaled MD3 samples. BindMd3Frames checks signed fixed-point range and preserves packed normals. The 100 ms clock survives late reveal and remains independent of script frame state. The archive scan found 45 multi-frame Academy props and none in Outcast. Check Taspir struts, hidden Vjun pipes and scaled turbines after restore. Nonuniform animated model conversion remains a separate limitation.
- **Mover model**. InitMover and CG_Mover use a second mesh independently of collision. ExportMoverModels, WriteMoverModel and WriteMoverAttachment now serve all four variants. idEntity::Spawn binds the imported client mesh once. PresentPresentation suppresses hidden clip-only movers and applies modelAngles only in Academy SP. The arena preserves the raw brush and scales only the secondary mesh for Academy static and rotating models. Check duel1's twinpod, siege_desert dishes and campaign trains. The campaign GLM train attachments still require skeletal conversion. Check Outcast ore carts and gliders separately.
- **Arena actors**. Academy CG_G2Animated enters CG_Player for ET_NPC. SpawnJK3MP, SpawnNetworkReplica, ReadFromSnapshot, ApplyNetworkAnimations and the separate mount snapshot supply native replicas. MarkSurfacesJK3MP handles component visibility. Full per-model Ghoul2 bolt, skin and vehicle surface initialization needs a per-rig comparison. Both arena CG_General paths have additional severed-part and effect branches. Do not infer completion from a rendered brush.
- **Atmosphere**. CG_ConfigStringModified consumes CS_WORLD_FX. Release and OpenJK game writers are the spawn producers in g_fx and Academy g_misc. No separate in-play campaign writer was found. WriteWeather and WeatherPolicy consume the authored order, including OpenJK's Outcast wind and Academy fallback drizzle. Weather zones use WriteWeatherZone. Academy CG_Clouds remains gated on the missing bhaze image. No fogstart override appeared in 61 Academy BSP records including patches. Custom linear fog start still needs a renderer path and a near/far test. See [world dependencies](jkx-world-source-inventory.md#x11-scene-and-visibility).

History reviewed includes f26d9b933 for sky and weather, 27587a6ef for submap modes, and bcacd0014 for BSE particle execution. The WriteCollisionMap callers for stations, autosave, radar, remaps and break effects still use the same output selection. Existing mover and breakable callers now share attachment submission. Native idEntity::Present continues to own ordinary submission.

## X11 camera and overlays

Compared Raven Outcast 85f5846 and Academy d71d53e8 with OpenJK and the H5, H6 and H12 implementations (f490e4b14, 88490c9e1 and 219847be2). This is source evidence. Live checks follow the environmental batch.

- All four CG_AdjustPositionForMover paths apply translation. Arena angle deltas never reach the result and campaign rotation remains a FIXME. GetPresentationCarrier and native push and interpolation already move the view. Applying the same delta again would move it twice. Keep native rotation, carrier discontinuity rejection, tracked VR and the existing saber view option.
- Both campaigns select a controlled NPC eye or chase point only during actual control. Preserve the private camera and script paths. Follow CG_ForceSpeedFOV rank and onset, real clock chase damping, saber eye blend and the five-second CGCam_Smooth deadline. Academy distinguishes creature heights, sand capture zoom cancellation and controlled attacks from player-only grapple and protection.
- Both arenas cap horizontal bob speed at 270 and quantize step events before accumulating the residual up to 32. Intermission takes the raw view and 80 degree FOV. Reset springs on time reversal. Academy adds capture, melee and action camera ownership. Compare collision on crouch, slow time, ramp steps, moving lifts and takeover on a new life.
- CG_CalcScreenEffects changes level music on local Jedi Master pickup and dramatic death. Use the existing master bit, converted goodsmall and badsmall one-shots and native class 3 gain. Hold 0.3 for five seconds and recover by 0.1 after each strict 200 ms deadline. Follow OpenJK restoring the Academy death latch. Remote ownership entirely between snapshots remains unobservable. Outcast uses authored relics and Academy alone can create a fallback.
- Both campaigns and Academy MP use distance at the displayed camera for Raven shake. The opt-in BSE token attenuates amplitude and retains sampled duration. Keep the existing deterministic noise and native controller pulse. Outcast MP has no active retail blast writer. Compare near and far observers, the Rancor and target_screenshake. Inventory medium.fx callers separately before replacing native bursts.
- Keep Rage recovery and the Absorb and Protect envelope separate from the enhanced underwater pass. Liquid fallback follows the Academy wash. MP carrier tint needs a CTY mode source. Check chase recovery, respawn and liquid exits.
- PresentSpeedTrail now supplies the short pose copies missing at H6. Force glows and DEMP use native expiry. Verify remaining smoke and fragment writers independently. Shared returning saber and loose master glow use the hilt axis, independent pulse slots and guiding spacing. The arena bubble uses the converted chrome reflection. Check depth and the remaining UV deformation against the retail pass.

## X11 breakage and ambience

Reviewed Raven 85f5846 and d71d53e8, OpenJK, the H7 and H11 callers, and the subsequent X1 BSE and X5 voice paths. Scope here is the registered consumer. Asset refresh and on-screen verification are separate gates.

- CG_MiscModelExplosion selects the graph and burst count by material and size. Both campaigns now feed the shared effect owner from brush and model deaths, before splash on brushes and after splash on models. Keep explicit effects and NO_EXPLOSION, separate debris and respect Academy MP snowy rock. Seven graphs share source bytes. The emitter model for grate debris still varies by graph. Compare all sizes and mixed glass/metal after native reconversion.
- CG_DoGlass and its bilinear quad path keep the campaign collision gate. The secondary glass effect draws four independently textured sprites with one size across both axes. FxScheduler adds gravity along world Z, independent of map gravity and emitter direction. Impact restitution is a birth sample. Compare the first collision against six-second arena retirement.
- CAS_GetBModelSound and Academy's trap read the authored start, middle or end entry. ReadWorldMovers, CollectDoorSounds and ReadAcademyScenery cover scene-owned script brushes and platforms as well as doors. Keep Outcast MP lookup independent. Check short moves and a reversal before the next snapshot.
- G_CheckMovingLoopingSounds follows the moving motor channel. A dedicated server can broadcast successfully without a local emitter. Record that start once, stop on death or stale visibility and replay to an entering Academy client through the existing sound event. Outcast and Academy campaign ground droids, Marks and probes retain class gates. Academy arena Mark II still needs a motor key, model and ThinkJK3MP dispatch. Verify one start and one stop after a PVS round trip.
- Academy G_SoundAtSpot includes Boba's hidden respawn footsteps. Event_BobaRespawn samples the negative XY offsets, height and three to eight footfalls with the four exported boot cues. Check location and timing independently of pilot flybys, thunder and rail sounds.

## X0 pickup follow-up

- `presentation.use-hint` Use the same campaign team and facing restrictions for trigger contact and the Academy use icon. Direct activation bypasses touch checks. E-Web hints use CanMount. CG_Draw2D exits before CG_UseIcon on security cameras even when the next camera is reachable.
- `presentation.locked-weapon-voice` Both clients gate on the local voice task and three-second debounce. Academy requests the same three Kyle samples as Outcast. Missing registration returns zero and custom playback refuses it. Keep the timer and search only the owning title, including in combined installs.

Raven d71d53e8 and OpenJK retain CanUseInfrontOf, G_IsTriggerUsable and the camera early return. The H17 camera chain from d3528dcae remains usable without the normal icon. Touch_Multi checks team before facing. TranslateTeamName treats unknown Outcast names as free. Academy TeamTable accepts TEAM_ aliases and rejects unknown teams. Reconvert campaign triggers to retain the team and full facing vector.

The H16 path from 873b85e16 now follows CG_PlayerLockedWeaponSpeech through G_SoundOnEnt, CG_CustomSound and S_RegisterSound. A filename census of assets0–3 in Academy found zero 09kyk015, 09kyk016 or 16kyk007 entries. Outcast assets1 has nine localized entries. A missing cue is expected silence. Check voice busy, camera, jump and repeated selection at the exact 3000 ms boundary.

[Batch qualification](jkx-sourcemap-qualification.md#x0-pickup-follow-up) records executable checks separately.

## Q6 interface image ownership

The H1 loading, H6 view border, H14 HUD layout and X6 arena text
consumers keep their existing material and layout names. The native
exporter selects each image by the winning PK3 member and verified
bytes. The standalone exporter still writes local copies. Neither
the catalog nor the installer supplies path aliases.

- `presentation.loading.sp.h1` and `presentation.view-border.mp.h6`
  keep the repeated tile, load_tick2, additive caps and Academy
  preview aspect from the existing border path (`88490c9e1`).
- `presentation.hud-menu-data.sp.owner3` and
  `presentation.hud-menu-data.mp.owner4` use the shared HUD image
  reader with its 4 MiB limit and loose collision check. Keep Academy
  scanlines, additive panels and signed layout data (`04f3efec8`).
- `presentation.menu-text.mp.x6` retains both arenas' glyph metrics,
  half-cell grid and eleven whole-cell score digits. Direct arena
  levelshots keep their explicit paths. The menu declaration still
  owns the atlas, pulse, rotation and team tint stages.

The Moves page, selection screens, saber panels, portraits, opening crawl,
movement and environmental effects also use their existing material
names. Check the actual stage order, scroll expressions, blends,
source bytes and owning PK4 separately. This changes asset ownership
only. In-game rendering and the four gameplay scores remain independent.

## Q6 arena preview paths

The arena browser and retained pause screen use the retail levelshot
directory under the title texture namespace. Academy keeps the multiplayer
`mp/` component. Outcast uses the map stem directly. The local arena
declaration still controls eligibility. Server addresses, rotation and
fallback selection are unchanged.

[RetainedPauseShot](../../src/framework/Session.cpp "idSessionLocal::RetainedPauseShot")
and [ArenaLevelshots](../../src/tools/q3converter/Q3ArenaText.inl "ArenaLevelshots")
agree on the path. ExportArenaText checks the source against installed
media when building packs and writes the same path for standalone exports.
PublishMultiplayerArena retains its prior selection policy after the
output namespace move. No new gameplay outcome is credited.

The combined Q6 pack run `20261225T231133.506903Z` verified identical
bytes for 19 JK2MP and 23 JK3MP previews and restarted offline. Retained
UI checks passed. Live mounted rendering remains a Q9 check.

## Q6 Outcast Classic materials

Both Outcast modes still enter ExportClassicHud through the H14 menu
export introduced in `04f3efec8`. The two menu-data mappings and their
view-border and loading dependencies were checked with clangd 23.1.7.
The border runs first in both modes. Menu parsing, Academy loading,
held-item selection and meter values retain their prior owners.

The Classic material names, blending, clamp settings, scanline math,
shadow flags and vertex colors match `1c27d4d36` across 64 declarations.
The fixed stages use 51 retail-relative image paths, including the
original directional tick suffixes. The native exporter binds another
16 images through the verified shared manifest or the title-local
winner if its bytes differ. Packed retail comparison verified all 67
image payloads. This is source and asset evidence only. In-game
presentation remains a mounted Q9 check.

## Q6 Outcast datapad art

The Outcast campaign and arena selector retain the same open, closed,
inventory, Force and weapon decisions. DrawClassicSelector now uses the
four retail prong image names. DrawInventorySP resolves the Outcast
item bank by the same inventory slot as before. Academy retains its own
Classic selection. The campaign-only Outcast datapad inventory passes
the single-stage item image to the retained picture, which consumes an
image instead of a shader name. This also fixes the seeker and sentry
entries that previously supplied material names. The Force page still
uses the learned ranks and original order, with Outcast selecting
retail glyphs and Academy calling ForceIconJK3.

ExportClassicDatapad retains the language and command contract from
`1fc71ce47`. Its native art export preserves the original 8 MiB read
limit. The frame is 4,194,348 bytes. The general HUD limit stays at
4 MiB. The three strips resolve the winning background and static
images while retaining all five stages, including the two slow passes
alternating at 3 Hz. Both retained UI variants reference the nine
retail frame, cursor, arrow and prong inputs directly.

Related dependency reviews covered the H14 menu cues in `66d6dbe20`
and `6927e9b7f`, and the arena text change in `25fdea1dc`. Academy
still binds three global HUD sounds after the Outcast menu branch.
Both arena text paths try PaintArenaTextMP before falling back to native
glyphs. No selector timing, grant, text layout or sharing credit changes.
The loose Classic asset checks cover both title layouts, the seven
inventory bindings, retained pictures and strip animations. Mounted
gameplay remains a Q9 check.

## Q6 scene effect images

The native converter now chooses the image path while constructing
each material. Setup binds the verified winning PK3 member under its
title or shared namespace. The material name, graph timing, blend mode
and frame order stay local to the consumer. Only locally written files
consume the scene output budget and participate in rollback. Loose
exports keep their own images.

The four-way disruptor export checks five generated files and two
independently owned images on reentry. Both campaign target beams and
both Academy concussion beams follow the same ownership rule. The
Outcast crawl and reticles retain their decode checks. The review also
covered the MP review-camera input guard in `62124372b` and the
campaign mover namespace dependency. Neither changes emplacement or
train behavior. Thirteen block reviews and seven sharing rechecks
retain the previous variant scopes. No gameplay or runtime credit changed.

Combined install `20261225T235054.540541Z` changed 238 image references
in 26 materials. Comparing against the datapad run confirmed matching
bytes from 88 retail images and identical remaining material syntax.
All other retained members matched by CRC. Mounted visuals await Q9.

## Q6 campaign effect bundles

Kejim's native exporters now bind the resolved image at material
construction. Fuel smoke, hall trails and tube, steam and coolant
effects keep the original frame and effect order. Only locally written
images enter cleanup. Crystal and mine stages still check JPEG bounds.
Lightning, sparks, fixed beams, gas and glass use the verified image
paths with the existing shader identifiers. The publisher also used by
the crawl and reticles now has the general name `PublishOwnedImage`.
Rechecked the campaign command split in `ba2bb07a0` and the extracted
hall effects in `58f87fa95`. The timing, shake and light choices remain
with the same consumers.

The shared campaign bank contains the disintegration declaration and
death smoke effect. Each title verifies all four shared images before
publishing. Older material spelling is accepted only with the matching
source digests and otherwise identical declaration. Standalone conversion
retains its own images. A worker upgrade of the previous combined installation regenerated
the Outcast and shared campaign packs with the same SHA-256 values as
the clean install, leaving the Academy campaign pack byte-identical.
The combined install and offline restart also passed. All five map
files matched the previous run by SHA-256. Mounted gameplay remains
a Q9 check.

## Q6 tracked materials

The native converter now owns the stage text for probe debris
(`6c158fa53`), Gonk explosions (`f568be28b`), turret impacts
(`19b3a505c`) and light amplification (`e0e4ebbb3`). The material
names remain stable for the effects and HUD. The `map` operands in
[Q3EffectMaterials.inl](../../src/tools/q3converter/Q3EffectMaterials.inl)
name retail members. `PublishEffectMaterial` resolves those operands
through the effective archive and image owner. Setup checks the
resulting declarations and never remaps image names.

Academy droid and turret consumers also use these stages. Both titles
produce four shared material files in `assets_jkx3.pk4` using verified
images in `assets_jkx0.pk4`. The two explosion effects share a spark.
Only Outcast supplies `gfx/2d/amp_mask.tga`. Its mask declaration stays
in Outcast's campaign bank. Academy assets0 through assets3 have no
such member. The shared goggles draw path still requests that name
when active. An Academy-only install lacks the mask image and needs
a retail presentation decision before a substitute can be considered.

The isolated Outcast export reproduced all 59 stage image inputs
byte for byte against the prior installation. Rejoining the mask
block and comparing the remaining syntax preserved all stage clocks,
blend expressions and built-in white maps. The staged developer
runtime received the five declarations and their image dependencies
by additive, conflict-checked copying. No map, rendering or gameplay
behavior was tested here. The schema 5 target scan found no linked
decision blocks among the changed definitions.

The first install rejected an unsorted common bank. Sorting the
publication list independently of the legacy membership checks fixed
that failure. In `20261226T004849.645125Z` the combined installer
completed in 280.547 seconds and the offline restart took 3.063 seconds.
The updated harness verified 17 package checksums, the shared image
owners and stage counts, the title-local mask and the absence of the
four old image directories. Comparing with the previous run found 40
removed images, five added declarations and unchanged CRCs for all
retained members.

The independent Academy Yavin1b export in `20261226T004859.317602Z`
matched the Outcast installation's four common declarations and 38
common images by SHA-256. Filtering either title's packages left all
applicable stage inputs present. This checks dependencies without
running a live uninstall. Native material fixtures and 14 archive
tests passed. Fresh clangd diagnostics reported warnings only.

## Q6 weapon image bindings

The native image resolver now serves Outcast weapon stages and interface
art. A pack lends the verified winning member, while loose exports check
existing bytes before writing. Rollback owns only new files. Classic HUD
and inventory names remain stable. For icons that formerly depended on
implicit material creation the generator emits the blend, color and clamp
operations of `idMaterial::SetDefaultText`. The two deployables and rocket
ammunition retain their existing explicit GUI stages. The three Academy
saber inputs are resolved by `SaberPresentationMedia` in the Academy
campaign export. The noise table and both shader names move with them.

Rechecked the eight mapped Bryar, repeater and disruptor targets against
the warm resolver. The weapon dispatch split in `ba2bb07a0` still calls
the same exporters. `BindWeaponImages` and `BindRetailArt` replace local
file ownership. Repeater layer order and transient timing remain intact.
Both smoke passes still use their original scroll and scale. The effect
graphs from the disruptor and DEMP2 work in `2b5666448` retain their
selection and timing. These are source and generated asset checks.
No gameplay outcome or sharing scope changes.

The combined Q6 run `20261226T010104.853473Z` produced 43,207 members
in 17 packs (7,631,608,743 bytes, down 548,418). Each of the 59 Outcast
and three Academy removed image copies matched its replacement byte for
byte. The 17 Outcast material banks preserved their prior stages in order
after path substitution. The new Academy saber bank binds the three retail
images. The offline restart took 2.968 seconds after a 341.344 second build.

Standalone run `20261226T010302.431850Z` produced 5,054 Pit and 9,887
Yavin1b members. All 144 overlapping files agreed. The 16 affected Pit
material files and Yavin1b saber bank matched the combined install by SHA-256.
The pack fixture checks authored input order, repeated passes and Force
image ownership. In-game presentation remains pending Q9.

### L6 shared actor support

NominalAnimLength (9e358da2a) serves bind poses, idle selection and arena
use holds. SoundAtSpot (f2e050824) serves hilt playback, ROFF events,
sentry detonations and pilot flybys. Both move to common/gamesys without
changing duration, emitter or playback ownership.

### L6 shared feedback

Campaign camera text and multiplayer center prints use CenterTextBytes
(25fdea1dc). QueueEffectFlash and its weights (163f1a4f8, 55edab4f5)
remain together. The shared player view still selects individual flashes
by authored effect identity. Moving the includes leaves the media filters,
view distance, colors and timing intact.
