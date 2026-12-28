// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ClientSpawn gives the local campaign player both names. A scripted
// rename can clear targetname without clearing the ICARUS association.
inline const char *ScriptTargetName( const idEntity &entity ) {
	if ( !gameLocal.isMultiplayer && entity.entityNumber == gameLocal.localClientNum ) {
		const char *initial = gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ? "player" : "kyle";
		return entity.spawnArgs.GetString( "source_targetname", initial );
	}
	return entity.spawnArgs.GetString( "source_targetname" );
}
} // namespace jkx
