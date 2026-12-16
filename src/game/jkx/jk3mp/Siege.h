#pragma once

namespace jkx {
// Siege uses the native team session. Only an authored Siege map selects its rules.
inline bool SiegeJK3MP( ) {
	if ( gameLocal.gameType != GAME_TDM || gameLocal.GameVariant( ) != gameVariant_t::JK3MP ) {
		return false;
	}
	const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	return map && map->GetBool( "Siege" );
}

inline const char *SiegeSpawnRole( int team ) {
	return team == TEAM_MARINE ? "info_player_siegeteam1" : "info_player_siegeteam2";
}
}
