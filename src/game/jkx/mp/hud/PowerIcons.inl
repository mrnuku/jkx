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
	int		  column = 0;
	int		  row	 = 0;
	renderSystem->SetColor( colorWhite );
	for ( int power : powerIcons::sorted ) {
		if ( held & ( 1 << power ) ) {
			jkxClassicHud::ClassicPic( powerIcons::ColumnX( column ), powerIcons::ColumnY( column ), 40, 40,
									   va( "%s/classic/f_icon_%s", title, ForceIcon( power ) ), false, false, true );
			++column;
		}
		if ( ( active & ( 1 << power ) ) && powerIcons::Duration( power ) ) {
			jkxClassicHud::ClassicPic( powerIcons::ActiveX( academy, row ), powerIcons::ActiveY( academy ), 40, 40,
									   va( "%s/classic/f_icon_%s", title, ForceIcon( power ) ) );
			++row;
		}
	}
	if ( state.enhancement.rageRecovery > now ) {
		jkxClassicHud::ClassicPic( powerIcons::ActiveX( academy, row ), powerIcons::ActiveY( academy ), 40, 40,
								   va( "%s/classic/f_icon_ragerec", title ) );
	}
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
	const powerupIconsMP_t	 items( view );
	const float				 x		 = 640.f - 64.f * 1.1f;
	const float				 aspect	 = float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
									   ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
	float					 y		 = bottom / scale + 16.f;
	for ( int i = 0; i < powerIcons::pickupCount; ++i ) {
		if ( !( items.mask & ( 1 << i ) ) ) {
			continue;
		}
		renderSystem->SetColor( colorWhite );
		const bool capture = i < 2 && jkx::CaptureYsalamiriMP( );
		jkxClassicHud::ClassicPic(
			x, y, 64, 64,
			va( "%s/classic/mpi_%s%s", academy ? "jk3" : "jk2", powerIcons::pickups[ i ], capture ? "_ys" : "" ), false,
			false, true );
		y += 64;
		const int seconds = items.seconds[ i ];
		if ( i >= 2 && seconds >= 0 ) {
			// Both UI_DrawProportionalString implementations select the medium
			// face for UI_BIGFONT and take y as the top of the shadowed label.
			jkxClassicMatchHud::Proportional( va( "%d", seconds ), 640.f + ( x + 32.f - 640.f ) * scale * aspect,
											  ( y - 8 ) * scale, 64 * scale, colorWhite, 1, true, false, true );
		}
		y += 64 / 3;
	}
	return items.mask;
}
} // namespace jkx
