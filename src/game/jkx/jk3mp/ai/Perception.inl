// Copyright (C) 2026 JKX
#include "Perception.h"

#include "../../jk3/ai/BeastTiming.h"

namespace jkx {

npcTeamMP_t ArenaNPCSide( const idEntity &actor, bool opponent, bool retaining ) {
	if ( actor.IsType( idPlayer::Type ) ) {
		return PlayerTeamJK3MP( gameLocal.IsTeamGame( ), static_cast<const idPlayer &>( actor ).team == TEAM_MARINE,
								retaining );
	}
	const char *side = actor.spawnArgs.GetString( opponent ? "npc_enemy_team" : "npc_team" );
	if ( !idStr::Icmpn( side, "npc", 3 ) ) {
		side += 3;
	}
	if ( !idStr::Icmpn( side, "team_", 5 ) ) {
		side += 5;
	}
	if ( !idStr::Icmp( side, "player" ) ) {
		return npcTeamMP_t::Player;
	}
	if ( !idStr::Icmp( side, "enemy" ) ) {
		return npcTeamMP_t::Enemy;
	}
	return !idStr::Icmp( side, "neutral" ) ? npcTeamMP_t::Neutral : npcTeamMP_t::Free;
}

bool ArenaBeast( const char *kind ) {
	return !idStr::Icmp( kind, "rancor" ) || !idStr::Icmp( kind, "wampa" );
}

static idVec3 ArenaSenseOrigin( const idEntity &target ) {
	return target.IsType( idActor::Type ) ? OutcastActorOrigin( static_cast<const idActor &>( target ) )
										  : target.GetPhysics( )->GetAbsBounds( ).GetCenter( );
}

static bool ClearSightJK3MP( jkxNPC &self, idEntity &target, idVec3 start, const idVec3 &end, int panes ) {
	idEntity *skip = &self;
	for ( int i = 0; i <= panes; ++i ) {
		trace_t trace;
		gameLocal.TracePoint( &self, trace, start, end, MASK_OPAQUE, skip );
		if ( trace.fraction == 1 || trace.c.entityNum == target.entityNumber ) {
			return true;
		}
		skip = gameLocal.entities[ trace.c.entityNum ];
		if ( !skip || idStr::Icmp( skip->spawnArgs.GetString( "classname" ), "glass_pane" ) ) {
			return false;
		}
		start = trace.endpos;
	}
	return false;
}

// G_ClearLOS3 checks the chest first and samples the head only when blocked.
// Callers may already have sampled the origin for range or facing.
static bool ClearLOS3JK3MP( jkxNPC &self, idEntity &target, const idVec3 &start, const idVec3 &spot ) {
	return ClearSightJK3MP( self, target, start, spot, 3 ) ||
		   ( target.IsType( idActor::Type ) &&
			 ClearSightJK3MP( self, target, start, jk2::ActorHeadSpot( static_cast<idActor &>( target ) ), 3 ) );
}
}

bool jkxNPC::ValidEnemyJK3MP( idEntity &candidate, bool retaining ) const {
	if ( &candidate == this || candidate.GetInstance( ) != GetInstance( ) || candidate.health <= 0 ||
		 candidate.fl.notarget || candidate.IsHidden( ) ) {
		return false;
	}
	const jkx::npcTeamMP_t own	  = jkx::ArenaNPCSide( *this );
	const bool			   player = candidate.IsType( idPlayer::Type );
	if ( !player && !candidate.IsType( jkxNPC::Type ) ) {
		// Native decoration can have positive default health. Only real
		// destructible objects stand in for non-client Raven targets.
		return candidate.fl.takedamage && ( retaining || candidate.spawnArgs.GetInt( "alliedTeam" ) != int( own ) );
	}
	if ( player &&
		 ( static_cast<idPlayer &>( candidate ).spectating || static_cast<idPlayer &>( candidate ).noclip ) ) {
		return false;
	}
	const jkx::npcTeamMP_t sought = jkx::ArenaNPCSide( *this, true );
	const jkx::npcTeamMP_t other  = jkx::ArenaNPCSide( candidate, false, retaining );
	if ( retaining ) {
		return jkx::RetainEnemyJK3MP( own, sought, other );
	}
	const char *kind		  = candidate.spawnArgs.GetString( "npc_class" );
	const bool	sameClass	  = !player && !idStr::Icmp( kind, spawnArgs.GetString( "npc_class" ) );
	idEntity   *prey		  = player ? NULL : static_cast<jkxNPC &>( candidate ).GetEnemy( );
	bool		threatensAlly = false;
	if ( prey && prey->IsType( idActor::Type ) && jkx::ArenaNPCSide( candidate, true ) == jkx::npcTeamMP_t::Free ) {
		// Good guys also defend innocent bystanders from unaligned creatures.
		const jkx::npcTeamMP_t side = jkx::ArenaNPCSide( *prey );
		threatensAlly = side == own || ( own == jkx::npcTeamMP_t::Player && side != jkx::npcTeamMP_t::Enemy );
	}
	return jkx::EnemyTeamJK3MP( own, sought, other, sameClass, prey && jkx::ArenaBeast( kind ), threatensAlly );
}

bool jkxNPC::SomeoneLookingJK3MP( ) {
	// Forced march checks every armed viewer's cone in the PVS, not LOS.
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *viewer = gameLocal.GetClientByNum( i );
		if ( !viewer || viewer->GetInstance( ) != GetInstance( ) ||
			 !jkx::NPCWatcherJK3MP( viewer->spectating, viewer->GetCurrentWeapon( ) ) ) {
			continue;
		}
		idVec3 origin;
		idMat3 axis;
		viewer->GetViewPos( origin, axis );
		if ( SharesPVS( *viewer ) && jk2::ActorInFOV( *viewer, *this, axis[ 0 ], 30, 30 ) ) {
			return true;
		}
	}
	return false;
}

bool jkxNPC::TargetVisibleJK3MP( idEntity &target, bool replacement ) {
	const idVec3 spot  = jkx::ArenaSenseOrigin( target );
	const idVec3 eyes  = jk2::ActorHeadSpot( *this );
	const float	 range = spawnArgs.GetFloat( "vis_range", "1024" );
	const float	 weaponRange = replacement && jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER
								   ? RangedWeaponDistance( )
								   : idMath::INFINITY;
	if ( !jkx::EnemyInRangeJK3MP( ( spot - jkx::OutcastActorOrigin( *this ) ).LengthSqr( ),
								  ( spot - eyes ).LengthSqr( ), range, replacement, weaponRange ) ) {
		return false;
	}
	const float horizontal = spawnArgs.GetFloat( "hfov", "90" );
	const float vertical   = spawnArgs.GetFloat( "vfov", "60" );
	if ( !target.IsType( idActor::Type ) ) {
		const idAngles aim	  = ( spot - eyes ).ToAngles( );
		const idAngles facing = viewAxis[ 0 ].ToAngles( );
		return idMath::Fabs( idMath::AngleDelta( aim.yaw, facing.yaw ) ) <= horizontal &&
			   idMath::Fabs( idMath::AngleDelta( aim.pitch, facing.pitch ) ) <= vertical &&
			   jkx::ClearSightJK3MP( *this, target, eyes, spot, 3 );
	}
	idActor &actor = static_cast<idActor &>( target );
	const char *behavior = spawnArgs.GetString( "behavior" );
	const bool	useFov	 = !replacement || ( idStr::Icmp( behavior, "bs_stand_and_shoot" ) &&
											 idStr::Icmp( behavior, "bs_hunt_and_kill" ) );
	if ( useFov && !jk2::ActorInFOV( *this, actor, viewAxis[ 0 ], horizontal, vertical ) ) {
		return false;
	}
	// NPC_ClearLOS4 traces origin and head through up to three panes.
	// The older CanSee retarget search gets one pane and a third leg probe.
	const int panes = replacement ? 1 : 3;
	return jkx::ClearSightJK3MP( *this, target, eyes, spot, panes ) ||
		   jkx::ClearSightJK3MP( *this, target, eyes, jk2::ActorHeadSpot( actor ), panes ) ||
		   ( replacement && jkx::ClearSightJK3MP( *this, target, eyes, spot - idVec3( 0, 0, 12 ), panes ) );
}

idEntity *jkxNPC::FindNearestEnemyJK3MP( bool checkAlerts ) {
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	const float	 range	= spawnArgs.GetFloat( "vis_range", "1024" );
	idEntity	*nearby[ 256 ];
	const int	 count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( origin, origin ).Expand( range ), -1, nearby, 256 );
	idEntity *best	  = NULL;
	float	  closest = idMath::INFINITY;
	for ( int i = 0; i < count; ++i ) {
		idEntity &target = *nearby[ i ];
		if ( !ValidEnemyJK3MP( target, false ) ) {
			continue;
		}
		const float distance = ( jkx::ArenaSenseOrigin( target ) - origin ).LengthSqr( );
		if ( distance < closest && TargetVisibleJK3MP( target ) ) {
			best	= &target;
			closest = distance;
		}
	}
	if ( best || !checkAlerts || spawnArgs.GetBool( "ignore_alerts" ) ) {
		return best;
	}
	const jkx::alertEvent_t *event = jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::DISCOVERED, true );
	idEntityPtr<idEntity>	 owner;
	if ( !event || !owner.SetSpawnId( event->ownerSpawnId ) || !owner || owner.GetEntity( ) == this ) {
		return NULL;
	}
	// NPC_PickEnemyExt still singles out slot zero for alerts. Other
	// allied observers pass along their enemy rather than themselves.
	if ( owner->entityNumber == 0 ) {
		best = owner.GetEntity( );
	} else if ( owner->IsType( jkxNPC::Type ) &&
				jkx::ArenaNPCSide( *owner.GetEntity( ) ) == jkx::ArenaNPCSide( *this ) ) {
		best = static_cast<jkxNPC *>( owner.GetEntity( ) )->GetEnemy( );
	}
	return best && ValidEnemyJK3MP( *best, false ) ? best : NULL;
}

idEntity *jkxNPC::PickEnemyJK3MP( bool findPlayersFirst ) {
	if ( jkx::ArenaNPCSide( *this, true ) == jkx::npcTeamMP_t::Neutral ) {
		return NULL;
	}
	// NPC_CheckEnemy uses the older client-only search. Don't alternate
	// between two targets just because one is a little closer this tick.
	const idVec3 origin	 = jkx::OutcastActorOrigin( *this );
	idEntity	*best	 = NULL;
	float		 closest = idMath::INFINITY;
	for ( int i = 0; i < gameLocal.num_entities; ++i ) {
		idEntity *candidate = gameLocal.entities[ i ];
		if ( !candidate || candidate == previousEnemyJK3MP.GetEntity( ) ||
			 !( candidate->IsType( idPlayer::Type ) || candidate->IsType( jkxNPC::Type ) ) ||
			 !ValidEnemyJK3MP( *candidate, false ) ) {
			continue;
		}
		const float distance = ( jkx::ArenaSenseOrigin( *candidate ) - origin ).LengthSqr( );
		if ( distance < closest && SharesPVS( *candidate ) && TargetVisibleJK3MP( *candidate, true ) ) {
			// Raven's findPlayersFirst probes only client zero, even in MP.
			if ( findPlayersFirst && i == 0 ) {
				return candidate;
			}
			best	= candidate;
			closest = distance;
		}
	}
	return best;
}

bool jkxNPC::CheckEnemyJK3MP( bool checkAlerts ) {
	// NPC_FindEnemy retains a valid opponent even through occlusion. Unlike
	// Academy campaign, arena confusion does not discard the current enemy.
	if ( spawnArgs.GetInt( "mind_trick_until" ) > gameLocal.time ) {
		return false;
	}
	idEntity *current = GetEnemy( );
	if ( current && ValidEnemyJK3MP( *current, false ) ) {
		return true;
	}
	idEntity *found = FindNearestEnemyJK3MP( checkAlerts );
	return found && SetEnemy( found );
}

bool jkxNPC::CheckClassicEnemyJK3MP( ) {
	idEntity *current = GetEnemy( );
	if ( current && ( current->health <= 0 || current->fl.notarget ) ) {
		ClearEnemy( current->health <= 0 );
		current = NULL;
	}
	if ( current ) {
		const float distance = ( jkx::ArenaSenseOrigin( *current ) - jkx::OutcastActorOrigin( *this ) ).LengthSqr( );
		if ( !jkx::SearchForReplacement( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER, distance,
										 RangedWeaponDistance( ) ) ) {
			return true;
		}
	}
	// A distant opponent stays assigned when the visible search fails.
	idEntity *found = PickEnemyJK3MP( );
	if ( found && found != current && SetEnemy( found ) ) {
		previousEnemyJK3MP = current;
		return true;
	}
	return current != NULL;
}

void jkxNPC::PerceptionJK3MP( ) {
	const char *kind = spawnArgs.GetString( "npc_class" );
	if ( !jkx::ArenaBeast( kind ) ) {
		// The neutral R5's default droid behavior doesn't hunt clients.
		return;
	}
	const int now	  = gameLocal.time;
	idEntity *current = GetEnemy( );
	if ( combat.fl.ignoreEnemies || spawnArgs.GetInt( "mind_trick_until" ) > now ) {
		return;
	}
	if ( !current ) {
		if ( !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
			return;
		}
		if ( CheckEnemyJK3MP( ) ) {
			BeastRoarJK3MP( !idStr::Icmp( kind, "rancor" ) );
			lookForNewEnemyJK3MP = now + 5000 + gameLocal.random.RandomInt( 10001 );
		}
		return;
	}
	if ( !idStr::Icmp( kind, current->spawnArgs.GetString( "npc_class" ) ) ) {
		if ( spawnArgs.GetInt( "infightUntil" ) < now ) {
			CheckEnemyJK3MP( );
		}
		return;
	}
	const bool retain = ValidEnemyJK3MP( *current, true );
	if ( !retain ) {
		lookForNewEnemyJK3MP = 0;
		if ( jkx::BeastLostEnemyJK3( now, current->spawnArgs.GetInt( "deathTime" ),
									 10000 + jk2::RandomInteger( gameLocal.random, 5001 ) ) ) {
			ClearEnemy( current->health <= 0 );
			UpdateGoalJK3MP( );
			CheckEnemyJK3MP( );
			return;
		}
	}
	if ( retain && now <= lookForNewEnemyJK3MP ) {
		return;
	}
	idEntity *found = PickEnemyJK3MP( );
	if ( found && found != current && SetEnemy( found ) ) {
		previousEnemyJK3MP	 = current;
		lookForNewEnemyJK3MP = now + 5000 + gameLocal.random.RandomInt( 10001 );
	} else {
		lookForNewEnemyJK3MP = now + 2000 + gameLocal.random.RandomInt( 3001 );
	}
}
