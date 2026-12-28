// Copyright (C) 2026 JKX
#include "SaberNPC.h"

saberMoveName_t jkxSaberMoveController::DualAttackNPCJK3SP( idActor &actor, saberMoveName_t move, int rank,
															bool controlled ) {
	// In SP the dual branch in PM_SetSaberMove starts at LS_S_TL2BR,
	// so the ordinary strike and back-attack cases inside it are unreachable.
	if ( !NPCMirrorOpeningJK3SP( move ) || !actor.IsType( jkxNPC::Type ) ) {
		return move;
	}
	if ( !controlled &&
		 rank < jk2::RANK_LT_COMM + jk2::RandomInteger( gameLocal.random, jk2::RANK_CAPTAIN + 3 - jk2::RANK_LT_COMM ) &&
		 !ForceClass( actor, "alora" ) ) {
		return move;
	}
	const bool			  across = move != LS_S_T2B;
	const saberMoveName_t mirror = across ? LS_DUAL_LR : LS_DUAL_FB;
	if ( HiltBlocksAttackJK3( actor, mirror ) ) {
		return move;
	}
	const idVec3 origin = OutcastActorOrigin( actor );
	idEntity	*nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( &actor, idBounds( origin ).Expand( 150.0f ), MASK_ALL, nearby,
														MAX_GENTITIES );
	bool	  positive = false;
	bool	  negative = false;
	for ( int i = 0; i < count; ++i ) {
		if ( !static_cast<jkxNPC &>( actor ).ValidOpponentSP( nearby[ i ] ) ) {
			continue;
		}
		const idVec3 target	   = nearby[ i ]->IsType( idActor::Type )
									 ? OutcastActorOrigin( *static_cast<idActor *>( nearby[ i ] ) )
									 : nearby[ i ]->GetPhysics( )->GetOrigin( );
		idVec3		 direction = target - origin;
		if ( direction.Normalize( ) > 150.0f ) {
			continue;
		}
		const float dot = direction * actor.viewAxis[ across ? 1 : 0 ];
		positive |= dot >= 0.75f;
		negative |= dot <= -0.75f;
		if ( positive && negative ) {
			return mirror;
		}
	}
	return move;
}
