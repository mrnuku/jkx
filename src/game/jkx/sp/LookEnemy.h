#pragma once

namespace jkx {
// Resolve the saved spawn ID each time: a removed actor's slot may have been reused.
inline idActor *PlayerLookEnemy( const idPlayer &player ) {
	idEntityPtr<idEntity> target;
	if ( !target.SetSpawnId( player.spawnArgs.GetInt( "lookEnemy" ) ) ) {
		return NULL;
	}
	idEntity *entity = target.GetEntity( );
	if ( entity && entity->IsType( idActor::Type ) ) {
		return static_cast<idActor *>( entity );
	}
	return NULL;
}
}
