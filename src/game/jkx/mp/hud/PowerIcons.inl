// Copyright (C) 2026 JKX
#include "../../hud/PowerIcons.h"
#include "../../hud/ForceSelector.h"

namespace jkx {
static int ActivePowerMaskMP( const jkxMultiplayerPlayer &view ) {
	const predictionState_t &state = view.ForceGlowStateMP( );
	if ( !powerIcons::Show( view.spectating, state.usingBinoculars || state.scope.active ) ) {
		return 0;
	}
	const jkxHudState hud( view );
	// Heal applies immediately in MP. Do not infer an active interval from
	// a cast animation or a health increase.
	const enhancementMP_t &power = state.enhancement;
	return powerIcons::DurationMask( gameLocal.time, hud.speed, hud.trick, state.seeingUntil, power.rageUntil,
									 power.protectUntil, power.absorbUntil );
}

static void DrawActivePowersMP( const jkxMultiplayerPlayer &view, bool academy ) {
	const predictionState_t &state = view.ForceGlowStateMP( );
	if ( !powerIcons::Show( view.spectating, state.usingBinoculars || state.scope.active ) ) {
		return;
	}
	const int	active = ActivePowerMaskMP( view );
	const int	now	   = gameLocal.time;
	const char *title  = academy ? "jk3" : "jk2";
	// Academy's release left the holocron call disabled. OpenJK restores
	// it alongside the mode, using the same snapshot mask as Outcast.
	const int held	 = view.HolocronsMP( );
	if ( !held && !active && state.enhancement.rageRecovery <= now ) {
		return;
	}
	idUserInterface *gui = StatusDocument( STATUS_POWERS );
	if ( !gui ) {
		return;
	}
	gui->SetStateString( "phase", "force" );
	int	 column		= 0;
	int	 row		= 0;
	auto activeIcon = [ & ]( const char *icon ) {
		gui->SetStateString( va( "active%d", row ), va( "q4-decl/%s/classic/f_icon_%s", title, icon ) );
		gui->SetStateInt( va( "activeX%d", row ), powerIcons::ActiveX( academy, row ) );
		++row;
	};
	for ( int power : powerIcons::sorted ) {
		if ( held & ( 1 << power ) ) {
			gui->SetStateString( va( "held%d", column ),
								 va( "q4-decl/%s/classic/f_icon_%s", title, ForceIcon( power ) ) );
			++column;
		}
		if ( ( active & ( 1 << power ) ) && powerIcons::Duration( power ) ) {
			activeIcon( ForceIcon( power ) );
		}
	}
	if ( state.enhancement.rageRecovery > now ) {
		activeIcon( "ragerec" );
	}
	gui->SetStateInt( "heldCount", column );
	gui->SetStateInt( "activeCount", row );
	gui->SetStateInt( "activeY", powerIcons::ActiveY( academy ) );
	gui->StateChanged( gameLocal.realClientTime );
	gui->Redraw( gameLocal.realClientTime );
}

struct powerupIconsMP_t {
	int mask							   = 0;
	int seconds[ powerIcons::pickupCount ] = { };

	explicit powerupIconsMP_t( const jkxMultiplayerPlayer &view ) {
		const bool red	= view.PowerUpActive( POWERUP_CTF_MARINEFLAG );
		const bool blue = view.PowerUpActive( POWERUP_CTF_STROGGFLAG );
		for ( int i = 0; i < powerIcons::pickupCount; ++i ) {
			const int expiry = view.TimedPowerupEndMP( i - 2 );
			if ( powerIcons::VisiblePickup( i, red, blue, gameLocal.time, expiry ) ) {
				mask |= 1 << i;
			}
			seconds[ i ] = powerIcons::Seconds( gameLocal.time, expiry );
		}
	}
};

static int DrawPowerupIconsMP( const jkxMultiplayerPlayer &view, bool academy, float bottom, float scale ) {
	const powerupIconsMP_t items( view );
	if ( !items.mask ) {
		return 0;
	}
	idUserInterface *gui = StatusDocument( STATUS_POWERS );
	if ( !gui ) {
		return items.mask;
	}
	gui->SetStateString( "phase", "items" );
	gui->SetStateFloat( "stackTop", bottom / scale + 16.f );
	int row = 0;
	for ( int i = 0; i < powerIcons::pickupCount; ++i ) {
		if ( !( items.mask & ( 1 << i ) ) ) {
			continue;
		}
		const bool capture = i < 2 && jkx::CaptureYsalamiriMP( );
		const char *image	= va( "q4-decl/%s/classic/mpi_%s%s", academy ? "jk3" : "jk2", powerIcons::pickups[ i ],
								  capture ? "_ys" : "" );
		gui->SetStateString( va( "item%d", row ), image );
		const int seconds = items.seconds[ i ];
		gui->SetStateString( va( "seconds%d", row ), i >= 2 && seconds >= 0 ? va( "%d", seconds ) : "" );
		++row;
	}
	gui->SetStateInt( "itemCount", row );
	gui->StateChanged( gameLocal.realClientTime );
	gui->Redraw( gameLocal.realClientTime );
	return items.mask;
}
} // namespace jkx
