// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/SaberMissile.h"
#include "../../jk3sp/force/SaberPose.h"

namespace jkx {
// WP_SaberStartMissileBlockCheck controls active defense. G_MissileImpact
// can still redirect a physical blade contact when the pose is unavailable.
inline bool MissilePoseAllowedSP( idActor &actor ) {
	const bool	  academy = actor.GetGameTitle( ) == GAME_JK3;
	const idDict &args	  = actor.spawnArgs;
	if ( args.GetInt( "saberDefenseDebounce" ) > gameLocal.time ||
		 ( academy && args.GetInt( "force_drain_until" ) > gameLocal.time ) ||
		 args.GetInt( "force_lightning_until" ) > gameLocal.time || args.GetInt( "force_grip_target" ) ||
		 ( args.GetInt( "force_weapon_until" ) > gameLocal.time &&
		   !idStr::Icmp( args.GetString( "force_pose" ), "BOTH_FORCEPUSH" ) ) ||
		 jk2::InKnockdown( *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return false;
	}
	if ( !academy ) {
		return true;
	}
	const idDict	  *hilt = SaberDefinition( actor.IsType( idPlayer::Type ) ? args.GetString( "sab_primary" )
																			  : args.GetString( "saber", "reborn" ) );
	const idAnimBlend &pose = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	return MissileAutoBlockSP( academy, args.GetInt( "saber_defense" ), !hilt || hilt->GetBool( "blocking", "1" ),
							   !pose.IsDone( gameLocal.time ) && ForceSuperBreakJK3( pose.AnimFullName( ) ) );
}

inline saberMoveName_t MissileBlockSP( idActor &actor, const idVec3 &position, float yaw ) {
	const idVec3 eye	= actor.GetEyePosition( );
	idVec3		 offset = position - eye;
	offset.z			= 0;
	offset.Normalize( );
	return MissileBlockForBlock(
		SaberParryQuadrant( false, position.z - eye.z, offset * -idAngles( 0, yaw, 0 ).ToMat3( )[ 1 ] ) );
}
} // namespace jkx
