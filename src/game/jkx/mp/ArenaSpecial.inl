// Copyright (C) 2026 JKX
#include "ArenaSpecial.h"
#include "Player.h"

namespace jkx {
// Academy's release disables these two game types at startup. The explicit
// selector follows their restored OpenJK rules on the native FFA session.
static idCVar si_jkRules( "si_jkRules", "0", CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_MAPLATCH,
						  "Casual FFA rules: 0 normal, 1 Holocron, 2 Jedi Master", 0, 2 );

static idCVar si_jkCTY( "si_jkCTY", "0", CVAR_GAME | CVAR_SERVERINFO | CVAR_BOOL | CVAR_MAPLATCH,
						"Outcast Capture the Ysalamiri on supported CTF arenas" );

bool CaptureYsalamiriMP( ) {
	if ( gameLocal.gameType != GAME_CTF || gameLocal.GameVariant( ) != gameVariant_t::JK2MP ||
		 !gameLocal.serverInfo.GetBool( "si_jkCTY" ) || gameLocal.serverInfo.GetBool( "si_managedMatch" ) ||
		 gameLocal.serverInfo.GetInt( "si_arenaCampaign" ) > 0 ) {
		return false;
	}
	const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	return map && CaptureArenaMP( gameLocal.GameVariant( ), true, map->GetBool( "CTF" ), map->GetBool( "CTY" ) );
}

static arenaSpecial_t ActiveSpecialRulesMP( ) {
	if ( !gameLocal.isMultiplayer || gameLocal.gameType != GAME_DM || !gameLocal.serverInfo.GetInt( "si_jkRules" ) ||
		 ( gameLocal.world && gameLocal.world->spawnArgs.GetBool( "predictionArsenal" ) ) ) {
		return NORMAL_DM;
	}
	// This also selects the snapshot layout. A client's match view may
	// arrive after its first snapshot, so use the replicated map settings.
	return SpecialRulesMP( gameLocal.GameVariant( ), true, gameLocal.serverInfo.GetBool( "si_managedMatch" ),
						   gameLocal.serverInfo.GetInt( "si_arenaCampaign" ) > 0,
						   gameLocal.serverInfo.GetInt( "si_jkRules" ) );
}

bool HolocronMP( ) {
	return ActiveSpecialRulesMP( ) == HOLOCRON_DM;
}

bool JediMasterMP( ) {
	return ActiveSpecialRulesMP( ) == MASTER_DM;
}

static bool MasterPlayerMP( const idPlayer &player ) {
	return player.IsType( jkxMultiplayerPlayer::Type ) &&
		   static_cast<const jkxMultiplayerPlayer &>( player ).IsJediMasterMP( );
}

idPlayer *FindMasterMP( int instance ) {
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *player = gameLocal.GetClientByNum( i );
		if ( player && player->GetInstance( ) == instance && MasterPlayerMP( *player ) ) {
			return player;
		}
	}
	return NULL;
}

idPlayer *MasterCreditMP( idPlayer &dead, idPlayer &killer ) {
	if ( &dead == &killer || !JediMasterMP( ) ) {
		return &killer;
	}
	idPlayer *master	= FindMasterMP( dead.GetInstance( ) );
	const int recipient = MasterFragMP( dead.entityNumber, killer.entityNumber, master ? master->entityNumber : -1 );
	return recipient == killer.entityNumber ? &killer : master;
}

bool MasterProtectionMP( const idPlayer &victim, const idPlayer &attacker ) {
	if ( !JediMasterMP( ) ) {
		return false;
	}
	return MasterProtectsMP( &victim == &attacker, gameLocal.serverInfo.GetBool( "si_teamDamage" ),
							 MasterPlayerMP( victim ), MasterPlayerMP( attacker ),
							 FindMasterMP( victim.GetInstance( ) ) != NULL );
}
}
