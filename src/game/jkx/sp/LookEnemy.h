// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
idAngles PlayerLookAngles( idPlayer &player, bool aim );
void BlendLookTorso( idAngles &adjustment, const idAngles &gaze );

// Both SP Grip paths and Academy contact Drain make the attacker the
// player's enemy. NPCs retain their own desired-angle controller.
inline void SetForceLookTarget( idActor &caster, idEntity &victim ) {
	if ( victim.IsType( idPlayer::Type ) && !gameLocal.isMultiplayer ) {
		victim.spawnArgs.Delete( "lookItem" );
		victim.spawnArgs.SetInt( "lookEnemy", gameLocal.GetSpawnId( &caster ) );
		victim.spawnArgs.SetInt( "lookTargetClearTime", gameLocal.time + 1000 );
	}
}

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
