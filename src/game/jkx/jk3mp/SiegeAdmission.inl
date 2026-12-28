// Copyright (C) 2026 JKX
#include "SiegeClass.h"
#include "../jk3/weapon/SaberEquipment.h"

namespace jkx {
// BG_PrecacheSabersForSiegeTeam only caches matching named profiles. Do
// not replace an unknown class hilt with the player's default at map load.
static void PrecacheSiegeSabersJK3MP( const idDict &map ) {
	for ( int side = 1; side <= 2; ++side ) {
		const int count = map.GetInt( va( "siege%d_classCount", side ) );
		for ( int slot = 1; slot <= count && slot <= 16; ++slot ) {
			for ( int hand = 1; hand <= 2; ++hand ) {
				const char *name = map.GetString( va( "siege%d_class%d_saber%d", side, slot, hand ) );
				if ( *name && idStr::Icmp( name, "none" ) && !ValidHilt( SaberDefinition( name ) ) ) {
					gameLocal.Warning( "Unavailable Siege hilt '%s' on side %d class %d", name, side, slot );
				}
			}
		}
	}
}

// A changed siegeclass userinfo value is the native class command. Resolve it
// before UserInfoChanged so the normal team locks and balance checks still run.
static void ChangeSiegeClassJK3MP( idPlayer &player, idDict &info, const char *previous ) {
	const idDict *map  = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	const char	 *name = info.GetString( "siegeclass" );
	const int	  side =
		map ? SiegeRequestedSideJK3MP( FindSiegeClassJK3MP( *map, 1, name ), FindSiegeClassJK3MP( *map, 2, name ) ) : 0;
	rvGameState *state = gameLocal.mpGame.GetGameState( );
	if ( !side || !state || state->GetMPGameState( ) == GAMEREVIEW || state->GetMPGameState( ) == NEXTGAME ) {
		info.Set( "siegeclass", previous );
		player.UserInfoChanged( );
		return;
	}
	const int  team		 = side == 1 ? TEAM_MARINE : TEAM_STROGG;
	const bool spectator = player.spectating;
	const int  score	 = gameLocal.mpGame.GetScore( &player );
	info.SetBool( "ui_joined", true );
	info.Set( "ui_spectate", "Play" );
	info.Set( "ui_team", gameLocal.mpGame.teamNames[ team ] );
	player.UserInfoChanged( );
	if ( player.wantSpectate || player.latchedTeam != team ) {
		info.Set( "siegeclass", previous );
		return;
	}
	// A side switch already withdrew the old life. A living player on
	// the same side must lose carried objectives before the next kit.
	if ( SiegeClassDeathJK3MP( spectator, player.spectating, player.health ) ) {
		player.Kill( false, false );
	}
	if ( gameLocal.mpGame.GetScore( &player ) != score ) {
		gameLocal.mpGame.SetPlayerScore( &player, score );
		gameLocal.mpGame.UpdatePlayerRanks( );
	}
	// Raven left the five-second switchClassTime assignment disabled.
}
} // namespace jkx
