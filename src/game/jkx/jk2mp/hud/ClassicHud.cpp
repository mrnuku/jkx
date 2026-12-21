#include "../../../Game_local.h"
#include "../../mp/hud/ClassicHud.h"
#include "../../mp/hud/HudState.h"
#include "../../mp/Player.h"
#include "../../hud/ClassicHud.h"
#include "../../gamesys/ForceBindings.h"
#include "../../../Weapon.h"

// BG_CycleInven visits the holdable tags in order. HI_DATAPAD between
// medpac and binoculars is never placed and has no selectable icon.
struct outcastHoldable_t {
	bool jkxHudState::*owned;
	int				   impulse;
	const char		  *icon;
	const char		  *label;
};

static constexpr outcastHoldable_t outcastHoldables[] = {
	{ &jkxHudState::seeker, jkx::useSeekerImpulse, "jk2/classic/seeker", "#str_90001900" },
	{ &jkxHudState::portableShield, jkx::useShieldImpulse, "jk2/classic/shieldwall", "#str_90001971" },
	{ &jkxHudState::medpac, jkx::useBactaImpulse, "jk2/classic/holdable0", "#str_90001970" },
	{ &jkxHudState::binoculars, jkx::useBinocularsImpulse, "jk2/classic/holdable1", "#str_90001898" },
	{ &jkxHudState::sentry, jkx::useSentryImpulse, "jk2/classic/holdable2", "#str_90001902" } };
static constexpr int outcastItemCount = sizeof( outcastHoldables ) / sizeof( outcastHoldables[ 0 ] );

static bool HasHoldable( const jkxHudState &state, int item ) {
	return item >= 0 && item < outcastItemCount && state.*outcastHoldables[ item ].owned;
}

void jkxClassicMatchHud::InventoryCommand( idPlayer &view, const char *command ) {
	if ( !view.IsType( jkxMultiplayerPlayer::Type ) || view.health <= 0 || view.spectating ) {
		return;
	}
	const jkxHudState state( *static_cast<jkxMultiplayerPlayer *>( &view ) );
	int				 &item = view.classicSelector.item;
	if ( !idStr::Icmp( command, "invuse" ) ) {
		if ( HasHoldable( state, item ) ) {
			cmdSystem->BufferCommandText( CMD_EXEC_APPEND, va( "_impulse%d\n", outcastHoldables[ item ].impulse ) );
		}
		return;
	}
	const int step		= !idStr::Icmp( command, "invprev" ) ? outcastItemCount - 1 : 1;
	int		  candidate = item;
	for ( int i = 0; i < outcastItemCount; i++ ) {
		candidate = ( candidate + step ) % outcastItemCount;
		if ( HasHoldable( state, candidate ) ) {
			item							 = candidate;
			view.classicSelector.itemEndTime = gameLocal.time + CLASSIC_SELECTOR_HOLD_TIME;
			return;
		}
	}
}

void jkxClassicMatchHud::DrawPlayer( idPlayer &view ) {
	if ( !view.IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	const jkxHudState state( *static_cast<jkxMultiplayerPlayer *>( &view ) );
	const int		  now	= gameLocal.time;
	int				  y		= 340;
	DrawRocketLock( view );
	if ( view.inventory.armor > 0 && view.inventory.armor < view.inventory.maxHealth / 4 && ( now / 400 ) % 2 ) {
		renderSystem->SetColor4( 1, .1f, .1f, .65f );
		jkxClassicHud::ClassicPic( 0, 400, 80, 80, "jk2/classic/armor2" );
		renderSystem->SetColor( colorWhite );
	}
	int maxAmmo = 0;
	if ( view.weapon && view.weapon->ReserveKey( maxAmmo ) != NULL && view.weapon->TotalAmmoCount( ) == 0 ) {
		Text( common->GetLocalizedString( "#str_981194" ), 320, 280, 230, colorRed );
	}
	const bool				 active[] = { state.speed, state.trick, state.grip, state.lightning };
	static const char *const icons[]  = { "speed", "telepathy", "grip", "l1" };
	for ( int i = 0; i < 4; i++ ) {
		if ( active[ i ] ) {
			renderSystem->SetColor( colorWhite );
			jkxClassicHud::ClassicPic( 603, y, 28, 28, va( "jk2/classic/force_%s", icons[ i ] ) );
			y -= 30;
		}
	}
	if ( &view != gameLocal.GetLocalPlayer( ) ) {
		return;
	}
	if ( view.health > 0 && view.classicSelector.itemEndTime > now &&
		 view.classicSelector.itemEndTime > view.classicSelector.forceEndTime &&
		 HasHoldable( state, view.classicSelector.item ) ) {
		const int item = view.classicSelector.item;
		idStaticList<int, outcastItemCount> visible;
		int									center = 0;
		for ( int i = 0; i < outcastItemCount; ++i ) {
			if ( HasHoldable( state, i ) ) {
				if ( i == item ) {
					center = visible.Num( );
				}
				visible.Append( i );
			}
		}
		// CG_DrawInvenSelect places the extra icon on the right for even inventories.
		const int left = ( visible.Num( ) - 1 ) / 2;
		for ( int offset = -left; offset < visible.Num( ) - left; ++offset ) {
			const int slot = visible[ ( center + offset + visible.Num( ) ) % visible.Num( ) ];
			const int size = offset ? 40 : 80;
			const int x	   = offset < 0 ? 280 + offset * 56 : offset > 0 ? 320 + offset * 56 : 280;
			renderSystem->SetColor( colorWhite );
			jkxClassicHud::ClassicPic( x, 440 - size / 2, size, size, outcastHoldables[ slot ].icon, true );
		}
		Text( common->GetLocalizedString( outcastHoldables[ item ].label ), 320, 455, 260,
			  idVec4( .312f, .75f, .621f, 1.f ) );
	}
}
