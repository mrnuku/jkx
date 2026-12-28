// Copyright (C) 2026 JKX
#include "BobaDust.h"
#include "../../../WorldSpawn.h"

namespace jkx {

// Boba_Precache enables this for the whole encounter, including rockets
// fired by the player before the hunter enters the fight.
inline void BobaDustFallNear( const idVec3 &origin, int count ) {
	if ( !gameLocal.world || !gameLocal.world->spawnArgs.GetBool( "bobaActive" ) ) {
		return;
	}
	idPlayer	 *player = gameLocal.GetLocalPlayer( );
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/jk3/chunks/dustfall", false );
	if ( !player || !effect ) {
		return;
	}
	for ( int i = 0; i < count; ++i ) {
		idVec3 direction;
		direction.x = gameLocal.random.CRandomFloat( );
		direction.y = gameLocal.random.CRandomFloat( );
		direction.z = 1.0f;
		trace_t trace;
		if ( gameLocal.TracePoint( player, trace, origin, origin + direction * 1000.0f, MASK_SHOT_BOUNDINGBOX,
								   player ) &&
			 BobaDustHitJK3SP( trace.fraction ) ) {
			gameLocal.PlayEffect( effect, trace.endpos, trace.c.normal.ToMat3( ) );
		}
	}
}

} // namespace jkx
