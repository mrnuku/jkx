// Copyright (C) 2026 JKX
#pragma once
#include "SaberActivation.h"

namespace jkx {
inline bool InCinematicSaberAnim( idActor &actor ) {
	if ( GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) != gameVariant_t::JK3SP ||
		 !actor.IsType( jkxNPC::Type ) ) {
		return false;
	}
	const char *pose = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	return CinematicSaberPoseJK3( !idStr::Icmp( actor.spawnArgs.GetString( "behavior" ), "bs_cinematic" ),
								  !idStr::Icmp( pose, "BOTH_CIN_16" ), !idStr::Icmp( pose, "BOTH_CIN_17" ) );
}

inline bool SaberLiquidBlocksSP( const idActor &actor, const idDict *hilt ) {
	return SaberLiquidBlocksSP( GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP,
								hilt && hilt->GetBool( "onInWater" ) );
}
} // namespace jkx
