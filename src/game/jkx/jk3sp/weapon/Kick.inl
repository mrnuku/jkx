// Copyright (C) 2026 JKX
#include "Kick.h"

namespace jkx {
bool InvertedPoseJK3SP( const char *clip ) {
	static const char *const names[] = { "BOTH_WALL_RUN_RIGHT_FLIP", "BOTH_WALL_RUN_LEFT_FLIP", "BOTH_WALL_FLIP_RIGHT",
										 "BOTH_WALL_FLIP_LEFT",		 "BOTH_FLIP_BACK1",			"BOTH_FLIP_BACK2",
										 "BOTH_FLIP_BACK3",			 "BOTH_WALL_FLIP_BACK1",	"BOTH_ALORA_FLIP_B",
										 "BOTH_FORCEWALLRUNFLIP_END" };
	for ( const char *name : names ) {
		if ( !idStr::Icmp( name, clip ) ) {
			return true;
		}
	}
	return false;
}

bool FlippingJK3SP( const char *clip ) {
	static const char *const names[] = { "BOTH_FLIP_F",
										 "BOTH_FLIP_B",
										 "BOTH_FLIP_L",
										 "BOTH_FLIP_R",
										 "BOTH_ALORA_FLIP_1",
										 "BOTH_ALORA_FLIP_2",
										 "BOTH_ALORA_FLIP_3",
										 "BOTH_WALL_RUN_RIGHT",
										 "BOTH_WALL_RUN_LEFT",
										 "BOTH_WALL_RUN_RIGHT_STOP",
										 "BOTH_WALL_RUN_LEFT_STOP",
										 "BOTH_BUTTERFLY_LEFT",
										 "BOTH_BUTTERFLY_RIGHT",
										 "BOTH_BUTTERFLY_FL1",
										 "BOTH_BUTTERFLY_FR1",
										 "BOTH_ARIAL_LEFT",
										 "BOTH_ARIAL_RIGHT",
										 "BOTH_ARIAL_F1",
										 "BOTH_CARTWHEEL_LEFT",
										 "BOTH_CARTWHEEL_RIGHT",
										 "BOTH_JUMPFLIPSLASHDOWN1",
										 "BOTH_JUMPFLIPSTABDOWN",
										 "BOTH_JUMPATTACK6",
										 "BOTH_JUMPATTACK7",
										 "BOTH_FORCEWALLRUNFLIP_ALT",
										 "BOTH_FLIP_ATTACK7",
										 "BOTH_A7_SOULCAL" };
	for ( const char *name : names ) {
		if ( !idStr::Icmp( name, clip ) ) {
			return true;
		}
	}
	return InvertedPoseJK3SP( clip );
}

static float KickRadiusJK3SP( idActor &actor ) {
	return float( int( actor.GetPhysics( )->GetBounds( )[ 1 ].x * 3.0f + 16 + 24 ) );
}

static bool KickTargetJK3SP( idActor &actor, idEntity *other ) {
	return other && other != &actor && other->IsType( idActor::Type ) && !other->IsHidden( ) && other->health > 0 &&
		   static_cast<idActor *>( other )->team != actor.team && other->GetBindMaster( ) != &actor;
}

saberMoveName_t SelectKickJK3SP( idPlayer &actor, idActor *enemy ) {
	const usercmd_t &cmd = actor.usercmd;
	if ( cmd.upmove < 0 || actor.IsCrouching( ) ) {
		return LS_NONE;
	}
	return AutoKickJK3SP( actor, enemy, actor.viewAngles.yaw, true, &cmd );
}

saberMoveName_t AutoKickJK3SP( idActor &actor, idEntity *enemy, float yaw, bool multiAllowed, const usercmd_t *cmd ) {
	const idPhysics	  &body		= *actor.GetPhysics( );
	const idVec3	   origin	= body.GetOrigin( );
	const bool		   ground	= body.HasGroundContacts( );
	const idAnimBlend &legs		= *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const bool		   flipping = !legs.IsDone( gameLocal.time ) && FlippingJK3SP( legs.AnimFullName( ) );
	const float		   vz		= body.GetLinearVelocity( ).z;
	float			   distance = 0.0f;
	if ( !ground ) {
		trace_t trace;
		gameLocal.TraceBounds( &actor, trace, origin, origin + body.GetGravityNormal( ) * 4096.0f, body.GetBounds( ),
							   body.GetClipMask( ), &actor );
		distance = 4096.0f * trace.fraction;
	}
	if ( cmd && ( cmd->rightmove || cmd->forwardmove ) ) {
		const saberMoveName_t kick = cmd->rightmove ? ( cmd->rightmove > 0 ? LS_KICK_R : LS_KICK_L )
													: ( cmd->forwardmove > 0 ? LS_KICK_F : LS_KICK_B );
		return AirKickJK3SP( kick, ground, cmd->upmove > 0, flipping, distance, vz );
	}
	const idMat3	axes   = idAngles( 0, yaw, 0 ).ToMat3( );
	const float	 radius = KickRadiusJK3SP( actor );
	idEntity	*nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( &actor, idBounds( origin ).Expand( radius ), MASK_ALL, nearby,
														MAX_GENTITIES );
	int		  counts[ 5 ]  = { };
	saberMoveName_t single = LS_NONE;
	if ( KickTargetJK3SP( actor, enemy ) &&
		 !jk2::InKnockdown( *enemy->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		idVec3		offset = enemy->GetPhysics( )->GetOrigin( ) - origin;
		if ( JediKickRangeJK3( offset.z, offset.ToVec2( ).LengthSqr( ), body.GetBounds( )[ 1 ].x,
							   enemy->GetPhysics( )->GetBounds( )[ 1 ].x ) ) {
			offset.Normalize( );
			single = KickAxisJK3SP( offset * axes[ 0 ], -( offset * axes[ 1 ] ) );
			if ( !ground ) {
				return AirKickJK3SP( single, false, false, flipping, distance, vz );
			}
		}
	}
	if ( !multiAllowed ) {
		return single;
	}
	// The AI asks for groups only, then tries a single against its actual enemy.
	const bool autoSingle = cmd && single == LS_NONE;
	for ( int i = 0; i < count; ++i ) {
		idEntity *other = nearby[ i ];
		if ( !KickTargetJK3SP( actor, other ) ) {
			continue;
		}
		idVec3 offset = other->GetPhysics( )->GetOrigin( ) - origin;
		if ( offset.Normalize( ) > radius ) {
			continue;
		}
		const saberMoveName_t kick = AirKickJK3SP( KickAxisJK3SP( offset * axes[ 0 ], -( offset * axes[ 1 ] ) ), ground,
												   false, flipping, distance, vz );
		++counts[ kick >= LS_KICK_F && kick <= LS_KICK_L ? int( kick ) - int( LS_KICK_F ) : 4 ];
		// G_PickAutoMultiKick never updates bestDistToEnt. Its last viable single wins.
		if ( autoSingle && kick != LS_NONE ) {
			single = kick;
		}
	}
	const saberMoveName_t multi =
		ground ? MultiKickJK3SP( counts[ 0 ], counts[ 1 ], counts[ 2 ], counts[ 3 ], counts[ 4 ] ) : LS_NONE;
	return multi == LS_NONE ? single : multi;
}

static void AimKickJK3SP( idPlayer &actor, int elapsed ) {
	const idVec3 origin	 = actor.GetPhysics( )->GetOrigin( );
	const idVec3 forward = idAngles( 0, actor.viewAngles.yaw, 0 ).ToForward( );
	const float	 radius	 = KickRadiusJK3SP( actor );
	idEntity	*nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( &actor, idBounds( origin ).Expand( radius ), MASK_ALL, nearby,
														MAX_GENTITIES );
	float	  dot	= -1.1f;
	float	  distance = 0;
	float	  yaw	   = actor.viewAngles.yaw;
	for ( int i = 0; i < count; ++i ) {
		idEntity *other = nearby[ i ];
		if ( !KickTargetJK3SP( actor, other ) ||
			 jk2::InKnockdown( *other->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
			continue;
		}
		idVec3		dir	  = other->GetPhysics( )->GetOrigin( ) - origin;
		const float range = dir.Normalize( );
		if ( elapsed >= 850 ) {
			dir = -dir;
		}
		const float facing = dir * forward;
		if ( range <= radius && facing >= 0.0f &&
			 ( facing > dot || ( dot - facing < 0.25f && range - distance > 8.0f ) ) ) {
			dot		 = facing;
			yaw		 = dir.ToYaw( );
			distance = range;
		}
	}
	actor.viewAngles.yaw += idMath::ClampFloat( -3.0f, 3.0f, idMath::AngleDelta( yaw, actor.viewAngles.yaw ) );
}

static void UpdateMeleePoseJK3SP( idPlayer &actor, const usercmd_t &cmd ) {
	idDict	   &args	 = actor.spawnArgs;
	idAnimator &animator = *actor.GetAnimator( );
	const char *pose	 = args.GetString( "meleeSpecial" );
	const int	clip	 = *pose ? animator.GetAnim( pose ) : 0;
	const bool	interrupted =
		actor.health <= 0 || gameLocal.inCinematic || gameLocal.GetCamera( ) || actor.IsHidden( ) ||
		( clip && ( !actor.weapon || !actor.weapon->IsType( jkxWeaponMelee::Type ) || actor.WeaponDropping( ) ||
					animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != clip ) );
	if ( interrupted ) {
		ResetSpecialContactJK3( actor );
	} else if ( UpdateSpecialContactJK3( actor, cmd ) ) {
		args.Delete( "jkGrabUntil" );
		args.Delete( "meleeSpecial" );
		args.Delete( "meleeSpecialUntil" );
		return;
	}
	if ( !clip ) {
		return;
	}
	if ( !interrupted && args.GetInt( "jkGrabUntil" ) && args.GetInt( "jkGrabUntil" ) - gameLocal.time <= 200 ) {
		args.Delete( "jkGrabUntil" );
		const int miss = animator.GetAnim( "BOTH_KYLE_MISS" );
		if ( miss && actor.StartSaberAttackPose( miss, 0, true, clip ) ) {
			args.Set( "meleeSpecial", "BOTH_KYLE_MISS" );
			args.SetInt( "meleeSpecialUntil", animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) );
			return;
		}
	}
	if ( interrupted || gameLocal.time >= args.GetInt( "meleeSpecialUntil" ) ) {
		if ( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == clip ) {
			actor.StopSaberAttackPose( clip );
		}
		args.Delete( "jkGrabUntil" );
		args.Delete( "meleeSpecial" );
		args.Delete( "meleeSpecialUntil" );
	}
}
}
