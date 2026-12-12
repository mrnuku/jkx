# Outcast and JKX client presentation

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| C01 | [`CG_DrawActiveFrame`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1819), [`CG_DrawStats`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1209) | [`idPlayer::DrawHUD`](../../src/game/Player.cpp#L5706), [`DrawClassicHud`](../../src/game/jkx/gamesys/ClassicHud.inl#L213), [`ClassicTicks`](../../src/game/jkx/gamesys/ClassicHud.inl#L38) | The view dispatches HUD drawing. Health, armor and Force values are sampled from gameplay state. The Classic layout supplies screen coordinates and scaled ticks. |
| C02 | [`CG_ScanForCrosshairEntity`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1684), [`CG_DrawCrosshair`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1318) | [`idPlayer::DrawReticle`](../../src/game/jkx/gamesys/Crosshair.inl#L43), [`ProjectReticle`](../../src/game/jkx/gamesys/Crosshair.inl#L17) | The trace produces a world point. Projection converts it to screen coordinates. Target classification supplies color independently. |
| C03 | [`CG_DrawDataPadHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L824), [`CG_DrawDataPadWeaponSelect`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L1453), [`CG_DrawDataPadForceSelect`](../../references/OpenJK/codeJK2/cgame/cg_main.cpp#L3634) | [`HandleDatapadInput`](../../src/game/jkx/gamesys/ClassicDatapad.inl#L148), [`UpdateMissionPage`](../../src/game/jkx/gamesys/ClassicDatapad.inl#L2), [`UpdateDatapadSelection`](../../src/game/jkx/gamesys/ClassicDatapad.inl#L35) | The current and previous commands detect edges. Page and selection indices select content. Mission status lives beyond page dismissal. |
| C04 | [`CG_ToggleLAGoggles`](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp#L145), [`CG_DrawBatteryCharge`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L715) | [`Cmd_UseLightAmpGoggles_f`](../../src/game/gamesys/SysCmds.cpp#L1249), [`idPlayerView::UpdateGogglesBattery`](../../src/game/jkx/gamesys/LightAmpGoggles.inl#L2), [`idPlayerView::PresentGoggles`](../../src/game/jkx/gamesys/LightAmpGoggles.inl#L35) | The command checks ownership. battery_charge is stored in units, goggles_drain_time in ms. A depleted battery stops the view light. HUD drawing is a separate operation. |
| C05 | [`CG_ImpactMark`](../../references/OpenJK/codeJK2/cgame/cg_marks.cpp#L131), [`CG_EntityEvent`](../../references/OpenJK/codeJK2/cgame/cg_event.cpp#L258) | [`idGameLocal::WeaponImpactEffect`](../../src/game/jkx/weapon/WeaponFire.cpp#L496), [`ProjectWeaponMark`](../../src/game/jkx/weapon/WeaponFire.cpp#L455) | Trace position and normal select decal placement. Surface flags and impact effects are evaluated separately. Q4 handles decal lifetime. |

## Limits and verification

The Pit2 top-center meter reuses the vehicle frame as a JKX enhancement. Classic selectors and the datapad have distinct lifetimes. Runtime qualification needs camera transitions, depletion, weapon changes and level changes.

C02. Crosshair.inl shares static material selection with the SDK HUD fallback. The sight trace produces a world point. The render view supplies camera origin, axes and FOV for projection. The request returns early behind the camera. Drawing restores the previous UI viewport. The HUD path keeps cvar registration order.
