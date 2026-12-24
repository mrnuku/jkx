#include "../../hud/PowerIcons.h"
#include "../../hud/ForceSelector.h"

namespace jkx {
static void DrawActivePowersMP( const jkxMultiplayerPlayer &view, bool academy ) {
	const predictionState_t &state = view.ForceGlowStateMP( );
	if ( !powerIcons::Show( view.spectating, state.usingBinoculars || state.scope.active ) ) {
		return;
	}
	const jkxHudState hud( view );
	const int		  now	= gameLocal.time;
	const char		 *title = academy ? "jk3" : "jk2";
	// Heal applies immediately in MP. Do not infer an active interval from
	// a cast animation or a health increase.
	int active = 0;
	if ( hud.speed ) {
		active |= 1 << forceLoadout_t::Speed;
	}
	if ( hud.trick ) {
		active |= 1 << forceLoadout_t::Telepathy;
	}
	if ( state.seeingUntil > 0 && state.seeingUntil >= now ) {
		active |= 1 << forceLoadout_t::See;
	}
	const int enhancement = state.enhancement.Active( );
	if ( enhancement && Max( state.enhancement.rageUntil,
							 Max( state.enhancement.absorbUntil, state.enhancement.protectUntil ) ) >= now ) {
		active |= 1 << enhancement;
	}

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

static void DrawPowerupIconsMP( const jkxMultiplayerPlayer &view, bool academy, float bottom, float scale ) {
	// CG_DrawUpperRight stacks flags first, then the four timed pickups in
	// powerup order. A carried flag never gets a countdown.
	static const char *const icons[] = { "rflag", "bflag", "jlight", "dklight", "fboon", "ysamari" };
	const float				 x		 = 640.f - 64.f * 1.1f;
	const float				 aspect	 = float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
									   ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
	float					 y		 = bottom / scale + 16.f;
	for ( int i = 0; i < 6; ++i ) {
		const int expiry = i < 2 ? 0 : view.TimedPowerupEndMP( i - 2 );
		if ( i < 2 ? !view.PowerUpActive( i ? POWERUP_CTF_STROGGFLAG : POWERUP_CTF_MARINEFLAG )
				   : expiry <= gameLocal.time ) {
			continue;
		}
		renderSystem->SetColor( colorWhite );
		jkxClassicHud::ClassicPic( x, y, 64, 64, va( "%s/classic/mpi_%s", academy ? "jk3" : "jk2", icons[ i ] ), false,
								   false, true );
		y += 64;
		const int seconds = powerIcons::Seconds( gameLocal.time, expiry );
		if ( i >= 2 && seconds >= 0 ) {
			jkxClassicMatchHud::Text( va( "%d", seconds ), 640.f + ( x + 32.f - 640.f ) * scale * aspect,
									  ( y - 8 ) * scale, 64 * scale, colorWhite, 1.5f );
		}
		y += 64 / 3;
	}
}
} // namespace jkx
