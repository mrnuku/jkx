// Copyright (C) 2026 JKX
// PM_CanBackstab and PM_CheckEnemyPresence deliberately use the first
// player-solid obstruction. A teammate also counts in predicted movement.
bool jkxSaberMoveController::SaberTargetMP( idActor &actor, const idVec3 &direction, bool mirror, bool academy ) {
	const idVec3 origin = jkx::OutcastActorOrigin( actor );
	const idVec3 extent = mirror ? idVec3( 12, 12, 12 ) : idVec3( 15, 15, 8 );
	trace_t		 hit;
	gameLocal.TraceBounds( &actor, hit, origin, origin + direction * ( mirror ? 100.0f : 128.0f ),
						   idBounds( -extent, extent ), MASK_PLAYERSOLID, &actor );
	if ( hit.fraction >= 1.0f || hit.c.entityNum < 0 || hit.c.entityNum >= ENTITYNUM_WORLD ) {
		return false;
	}
	idEntity *target = gameLocal.entities[ hit.c.entityNum ];
	return target && ( target->IsType( idPlayer::Type ) || ( academy && target->IsType( idAI::Type ) ) );
}
