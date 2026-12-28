// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../Player.h"
#include "HudState.h"
#include "../../jk3mp/hud/LocalTimer.h"
#include "../../jk3mp/Dispenser.h"

jkxHudState::jkxHudState( const jkxMultiplayerPlayer &view ) {
	const jkx::predictionState_t &state = view.predicted;
	const int					  now	= gameLocal.time;
	energy								= state.forcePower;
	style								= view.SaberDrawStyle( );
	speed								= jkx::SpeedActive( now, state.speedUntil );
	grip								= state.gripUntil > now;
	lightning							= state.lightningUntil > now;
	trick								= jkx::TrickActiveMP( state.trickUntil, now );
	medpac								= state.medpac;
	medpacBig							= state.medpacBig;
	portableShield						= view.HasPortableShield( );
	seeker								= view.HasSeeker( );
	eweb								= view.spawnArgs.GetBool( "has_eweb" );
	cloak								= state.cloak.carried;
	jetpack								= state.jetpack.carried;
	healthDispenser						= view.hasHealthDispenser;
	ammoDispenser						= view.hasAmmoDispenser;
	binoculars							= state.binoculars;
	sentry								= state.sentry;
	zoom								= state.usingBinoculars || state.scope.active;
	const idPlayer *local				= gameLocal.GetLocalPlayer( );
	// CG_Draw2D reads the snapshot rather than speculative command fuel.
	const bool received = !gameLocal.isClient || view.equipment.life == state.life;
	jetpackFuel			= !received ? 100 : gameLocal.isClient ? view.equipment.pack.fuel : state.jetpack.fuel;
	cloakFuel			= !received ? 100 : gameLocal.isClient ? view.equipment.cloak.fuel : state.cloak.fuel;
	ammoTimerHeight = local == &view && !view.spectating && view.health > 0 && view.GetGameTitle( ) == jkx::GAME_JK3
						  ? jkx::LocalTimerHeight( now, view.tossableItemDebounce, jkx::TOSS_DEBOUNCE_TIME, state.life,
												   view.ammoTimerLife )
						  : 0.0f;
	concealed = trick && local && ( state.trickTargets & jkx::MindTrickBit( local->entityNumber ) ) != 0;
}
