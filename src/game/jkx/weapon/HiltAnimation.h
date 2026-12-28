// Copyright (C) 2026 JKX
#pragma once
#include "../jk3/weapon/HiltAnimation.h"

namespace jkx {
inline const char *PlayerHiltAnimation( const idPlayer &actor, const char *key ) {
	if ( !key || actor.GetGameTitle( ) != GAME_JK3 ) {
		return NULL;
	}
	return HiltAnimation( *actor.GetAnimator( ), key, SaberDefinition( actor.spawnArgs.GetString( "sab_primary" ) ),
						  SaberDefinition( actor.spawnArgs.GetString( "sab_secondary" ) ) );
}

inline tauntAnim_t PlayerHiltGesture( const idPlayer &actor, taunt_t taunt, bool saber, tauntAnim_t fallback ) {
	const char *key = HiltGestureKey( taunt, saber, gameLocal.isMultiplayer );
	return HiltGesture( taunt, PlayerHiltAnimation( actor, key ), fallback );
}
} // namespace jkx
