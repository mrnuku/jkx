// Copyright (C) 2026 JKX

namespace jkx {

static bool AcademySaber( const idPlayer *player ) {
	return player && GameVariant( player->GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP;
}

static const idDict *EquippedSaber( const idPlayer *player, int slot = 1 ) {
	if ( !player || ( !AcademySaber( player ) && !player->spawnArgs.FindKey( "mp_sabers" ) ) ) {
		return NULL;
	}
	return SaberDefinition( player->spawnArgs.GetString( slot == 1 ? "sab_primary" : "sab_secondary" ) );
}

} // namespace jkx
