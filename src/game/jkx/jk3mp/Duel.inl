// Included by Game_local.cpp. Keep the SDK instance, hull test and distance sort.
namespace jkx {
static void DuelStarts( idPlayer *player, idList<idPlayerStart *> &starts ) {
	static const char *const classes[] = { "info_player_duel", "info_player_deathmatch" };
	for ( const char *name : classes ) {
		idEntity *first = NULL;
		for ( idEntity *entity = gameLocal.FindEntityUsingDef( NULL, name ); entity;
			  entity		   = gameLocal.FindEntityUsingDef( entity, name ) ) {
			if ( entity->GetInstance( ) != player->GetInstance( ) || !entity->IsType( idPlayerStart::Type ) ) {
				continue;
			}
			if ( !first ) {
				first = entity;
			}
			idPlayerStart *spot = static_cast<idPlayerStart *>( entity );
			if ( gameLocal.SpotWouldTelefrag( player, spot ) ||
				 spot->spawnArgs.GetBool( player->IsBot( ) ? "nobots" : "nohumans" ) ) {
				continue;
			}
			starts.Append( spot );
		}
		if ( starts.Num( ) ) {
			return;
		}
		// SelectDuelSpawnPoint falls back to the first DM start if all are blocked.
		if ( first && !idStr::Icmp( name, "info_player_deathmatch" ) ) {
			starts.Append( static_cast<idPlayerStart *>( first ) );
		}
	}
}
}
