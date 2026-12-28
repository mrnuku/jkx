// Copyright (C) 2026 JKX
#include "Troop.h"
#include "../../sp/ai/CeilingTurret.h"
#include "../../ai/PortableSentry.h"
#include "../../sp/vehicle/Emplaced.h"

bool jkxStormtrooper::ForceThrowReceiver( ) const {
	return BobaReceiver( ) ||
		   ( AcademyBehavior( ) && health > 0 && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "hazard_trooper" ) &&
			 !aifl.scripted && !CinematicOwnsBehavior( ) && !ForcedMarch( ) && !leader &&
			 !spawnArgs.GetInt( "navgoal_riding_goal" ) );
}

// WP_ForceThrowHazardTrooper does not pass through ordinary G_Throw.
void jkxStormtrooper::ReceiveForceThrow( idActor &caster, bool pull, int rank ) {
	if ( BobaReceiver( ) ) {
		ReceiveBobaThrow( caster, pull, rank );
		return;
	}
	const int now = gameLocal.time;
	spawnArgs.SetInt( "forcePushTime", now + 600 );
	if ( !enemy.ent && team != caster.team && !caster.fl.notarget && !combat.fl.ignoreEnemies &&
		 !spawnArgs.GetBool( "locked_enemy" ) ) {
		SetEnemy( &caster );
	}
	if ( rank <= 1 ) {
		return;
	}
	int until = now + DecisionDelay( 1500, 2500 );
	Pain( &caster, &caster, 0, physicsObj.GetOrigin( ) - caster.GetPhysics( )->GetOrigin( ), INVALID_JOINT );
	const idVec3 forward = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( );
	const bool	 front	 = ( caster.GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ) * forward > 0;
	const int	 speed	 = jkx::HazardStumble( rank, pull, front );
	if ( speed && StartReaction( speed > 0 ? "BOTH_PAIN4" : "BOTH_PAIN1" ) ) {
		until += animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) - now;
		physicsObj.ApplyImpulse( 0, physicsObj.GetOrigin( ), forward * ( speed * physicsObj.GetMass( ) ) );
	}
	spawnArgs.SetInt( "hazardStunUntil", until );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_HAZARD_PUSH actor=%s t=%d pull=%d speed=%d until=%d\n", GetName( ), now, pull, speed,
						  until );
	}
}

stateResult_t jkxStormtrooper::State_Reaction( const stateParms_t &parms ) {
	return SRESULT_WAIT;
}

bool jkxStormtrooper::StartReaction( const char *clip, bool stop ) {
	const int anim = animator.GetAnim( clip );
	if ( !anim || aifl.scripted || CinematicOwnsBehavior( ) || ForcedMarch( ) || leader ||
		 spawnArgs.GetInt( "navgoal_riding_goal" ) || spawnArgs.FindKey( "specialistClip" ) ) {
		return false;
	}
	if ( stop ) {
		StopMove( MOVE_STATUS_DONE );
	}
	SetAnimState( ANIMCHANNEL_TORSO, "SpecialistReaction", 0 );
	SetAnimState( ANIMCHANNEL_LEGS, "SpecialistReaction", 0 );
	animator.PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, 0 );
	animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 0 );
	spawnArgs.Set( "specialistClip", clip );
	return true;
}

// Trooper_UpdateSmackAway rechecks reach after a quarter of the animation.
void jkxStormtrooper::UpdateReaction( ) {
	const bool		   torso = torsoAnim.GetStateThread( ).CurrentStateIs( "SpecialistReaction" );
	const bool		   legs	 = legsAnim.GetStateThread( ).CurrentStateIs( "SpecialistReaction" );
	const idAnimBlend &pose	 = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const int		   clip	 = animator.GetAnim( spawnArgs.GetString( "specialistClip" ) );
	const bool		   ownsPose =
		torso && legs && pose.AnimNum( ) == clip && animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == clip;
	if ( health > 0 && ownsPose && !aifl.scripted && !ForcedMarch( ) && !CinematicOwnsBehavior( ) && !leader &&
		 !IsHidden( ) && !spawnArgs.GetInt( "navgoal_riding_goal" ) && !spawnArgs.GetBool( "playerControlled" ) &&
		 !spawnArgs.FindKey( "staffFall" ) && pose.GetEndTime( ) > gameLocal.time ) {
		if ( !spawnArgs.FindKey( "smackTarget" ) ) {
			return;
		}
		idEntity *target = GetEnemy( );
		if ( target && target->health > 0 && target->IsType( idActor::Type ) &&
			 gameLocal.GetSpawnId( target ) == spawnArgs.GetInt( "smackTarget" ) ) {
			if ( jkx::TimerDone( spawnArgs, "Trooper_SmackAway", gameLocal.time ) ) {
				// NPC_Think evaluates non-saber behavior once per Raven FRAMETIME.
				spawnArgs.SetInt( "Trooper_SmackAway", gameLocal.time + 100 );
				idPhysics  *body	 = target->GetPhysics( );
				idVec3		dir =
					jkx::OutcastActorOrigin( *static_cast<idActor *>( target ) ) - jkx::OutcastActorOrigin( *this );
				const float distance = dir.Normalize( );
				const char *kind	 = target->spawnArgs.GetString( "npc_class" );
				if ( jkx::TroopSmackReach( distance ) && idStr::Icmp( kind, "atst" ) && idStr::Icmp( kind, "rancor" ) &&
					 idStr::Icmp( kind, "sand_creature" ) ) {
					const float mass	= target->spawnArgs.GetFloat( "physicsBounce" );
					const float speed	= g_knockback.GetFloat( ) * 200 / ( mass > 0 ? mass : 200 );
					idVec3		impulse = dir * speed;
					if ( g_gravity.GetFloat( ) > 0 ) {
						impulse *= 0.8f;
						if ( body->HasGroundContacts( ) ) {
							impulse.z = dir.z * speed * 1.5f;
						}
					}
					body->ApplyImpulse( 0, body->GetOrigin( ), impulse * body->GetMass( ) );
					if ( target->IsType( idPlayer::Type ) ) {
						static_cast<idPhysics_Player *>( static_cast<idPlayer *>( target )->GetPlayerPhysics( ) )
							->SetKnockBack( 200 );
					}
					if ( DebugActions( ) ) {
						gameLocal.Printf( "JK3_SMACK actor=%s target=%s distance=%.1f t=%d\n", GetName( ),
										  target->GetName( ), distance, gameLocal.time );
					}
				}
			}
			return;
		}
	}
	spawnArgs.Delete( "smackTarget" );
	spawnArgs.Delete( "Trooper_SmackAway" );
	if ( spawnArgs.FindKey( "bobaEvadeUntil" ) && ( !ownsPose || !BobaReceiver( ) ) ) {
		spawnArgs.Delete( "bobaEvadeUntil" );
		spawnArgs.Delete( "bobaEvadeDirection" );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_BOBA_INTERRUPT actor=%s t=%d clip=%s\n", GetName( ), gameLocal.time,
							  spawnArgs.GetString( "specialistClip" ) );
		}
	}
	spawnArgs.Delete( "specialistClip" );
	if ( spawnArgs.GetBool( "bobaRolling" ) ) {
		spawnArgs.Delete( "bobaRolling" );
		spawnArgs.Delete( "duck" );
		SetCombatPointCrouch( false );
	}
	if ( torso && health > 0 ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 3 );
	}
	if ( legs && health > 0 ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 3 );
	}
}

// CTroop::LeaderIssueAndUpdateOrders assigns the fifth and later members
// to routed points. If the search fails the regular line order remains valid.
void jkxStormtrooper::TroopFlank( idVec3 &order, bool eligible ) {
	const int			  now = gameLocal.time;
	idEntityPtr<idEntity> current;
	if ( current.SetSpawnId( spawnArgs.GetInt( "troopFlank" ) ) && current.GetEntity( ) && eligible &&
		 spawnArgs.GetInt( "cp_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) ) &&
		 current.GetEntity( )->spawnArgs.GetInt( "cp_occupant" ) == gameLocal.GetSpawnId( this ) ) {
		const idVec3 destination = spawnArgs.GetVector( "troopDestination" );
		const float	 remaining	 = ( destination - physicsObj.GetOrigin( ) ).Length( );
		// Moving allies can block a single physics frame. Retain the order
		// while advancing, with Trooper_Think's four-second stall limit.
		if ( remaining + 1 < spawnArgs.GetFloat( "flankRange" ) ) {
			spawnArgs.SetFloat( "flankRange", remaining );
			spawnArgs.SetInt( "flankProgress", now );
		}
		if ( remaining <= 10 || now - spawnArgs.GetInt( "flankProgress" ) <= 4000 ) {
			order = destination;
			if ( remaining <= 10 && move.moveCommand == MOVE_TO_POSITION ) {
				StopMove( MOVE_STATUS_DONE );
			}
			return;
		}
	}
	if ( spawnArgs.FindKey( "troopFlank" ) ) {
		if ( spawnArgs.GetInt( "cp_point" ) == spawnArgs.GetInt( "troopFlank" ) ) {
			ReleaseCombatPoint( );
		}
		spawnArgs.Delete( "troopFlank" );
		spawnArgs.Delete( "troopDestination" );
		spawnArgs.Delete( "flankRange" );
		spawnArgs.Delete( "flankProgress" );
	}
	if ( !eligible || spawnArgs.GetInt( "cp_point" ) || now < spawnArgs.GetInt( "flankRetry" ) ) {
		return;
	}
	spawnArgs.SetInt( "flankRetry", now + 4000 );
	const idVec3 origin	  = physicsObj.GetOrigin( );
	const idVec3 threat	  = enemy.lastKnownPosition;
	idVec3		 away	  = origin - threat;
	const float	 range	  = away.Normalize( );
	int			 best	  = 4;
	float		 nearest  = 0;
	idEntity	*selected = NULL;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( !point->spawnArgs.GetBool( "combat_point" ) || ( point->spawnArgs.GetInt( "spawnflags" ) & 8 ) ) {
			continue;
		}
		const idVec3 position = point->GetPhysics( )->GetOrigin( );
		const float	 distance = ( position - origin ).LengthSqr( );
		if ( distance >= 512 * 512 ) {
			continue;
		}
		idVec3		offset	   = position - threat;
		const float separation = offset.Normalize( );
		if ( separation < 128 || separation > spawnArgs.GetFloat( "vis_range", "1024" ) ) {
			continue;
		}
		idVec3 dest;
		int	   area;
		int	   cost;
		if ( !RouteToFreePoint( *point, dest, area, cost ) ||
			 ( range > 128 && !SafePathExistsJK3( area, dest, threat, 128 * 128 ) ) ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_POINT actor=%s goal=%s rejected=route\n", GetName( ), point->GetName( ) );
			}
			continue;
		}
		trace_t trace;
		// The point trace used for AAS locates the floor under the center.
		// Settle the actual hull from the marker before testing occupancy on slopes.
		trace_t support;
		gameLocal.TraceBounds( this, support, position, dest + physicsObj.GetGravityNormal( ), physicsObj.GetBounds( ),
							   MASK_MONSTERCLIP, this );
		if ( support.fraction <= 0 || support.fraction >= 1 ||
			 support.c.normal * -physicsObj.GetGravityNormal( ) < 0.7f ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_POINT actor=%s goal=%s rejected=support fraction=%.3f\n", GetName( ),
								  point->GetName( ), support.fraction );
			}
			continue;
		}
		dest = support.endpos - physicsObj.GetGravityNormal( ) * 0.25f;
		if ( gameLocal.Translation( this, trace, dest, dest, physicsObj.GetClipModel( ), physicsObj.GetAxis( ),
									physicsObj.GetClipMask( ), this ) ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_POINT actor=%s goal=%s rejected=hull\n", GetName( ), point->GetName( ) );
			}
			continue;
		}
		const idVec3 head = threat + GetEnemy( )->GetPhysics( )->GetBounds( ).GetCenter( );
		gameLocal.TracePoint( this, trace, dest + GetEyePosition( ) - origin, head, MASK_SHOT_BOUNDINGBOX, this );
		if ( trace.fraction < 1 && gameLocal.GetTraceEntity( trace ) != GetEnemy( ) ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_POINT actor=%s goal=%s rejected=sight\n", GetName( ), point->GetName( ) );
			}
			continue;
		}
		gameLocal.TracePoint( this, trace, position, threat, MASK_OPAQUE, this );
		const bool cover = trace.fraction < 1 && gameLocal.GetTraceEntity( trace ) != GetEnemy( );
		const int  pass	 = jkx::TroopPointPass( offset * away < 0.4f, separation <= range, cover );
		if ( pass < best || ( pass == best && distance < nearest ) ) {
			selected = point;
			order	 = dest;
			best	 = pass;
			nearest	 = distance;
		}
	}
	if ( selected && jkx::ReserveCombatPoint( *this, *selected, GetEnemy( ) ) ) {
		const int id = gameLocal.GetSpawnId( selected );
		spawnArgs.SetInt( "troopFlank", id );
		spawnArgs.SetVector( "troopDestination", order );
		spawnArgs.SetFloat( "flankRange", ( order - origin ).Length( ) );
		spawnArgs.SetInt( "flankProgress", now );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_FLANK actor=%s goal=%s pass=%d\n", GetName( ), selected->GetName( ), best );
		}
	}
}

// Joining needs a clear hull trace. When two formed troops merge, Raven
// compares their leaders at half the radius and does not repeat that trace.
static jkxStormtrooper *NearbyTroopJK3( jkxStormtrooper &actor, bool merge ) {
	const idPhysics *physics = actor.GetPhysics( );
	const idVec3	 origin	 = physics->GetOrigin( );
	const int		 own	 = merge ? actor.spawnArgs.GetInt( "troopCount", "1" ) : 1;
	float			 nearest = 1000 * 1000;
	jkxStormtrooper *result	 = NULL;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent == &actor || !ent->IsType( jkxStormtrooper::Type ) || ent->health <= 0 || ent->IsHidden( ) ||
			 ent->spawnArgs.GetInt( "troopHead" ) != gameLocal.GetSpawnId( ent ) ||
			 ent->spawnArgs.GetInt( "troopScan", "-1" ) == gameLocal.time ) {
			continue;
		}
		jkxStormtrooper *other = static_cast<jkxStormtrooper *>( ent );
		if ( other->team != actor.team || other->GetGameTitle( ) != jkx::GAME_JK3 ||
			 !jkx::TroopEligible( jkxWeaponFire::Equipped( *other ), ent->spawnArgs.GetBool( "no_groups" ) ) ) {
			continue;
		}
		const idVec3 goal	  = ent->GetPhysics( )->GetOrigin( );
		const float	 distance = ( goal - origin ).LengthSqr( );
		if ( !jkx::TroopJoinJK3( merge, own, ent->spawnArgs.GetInt( "troopCount" ), distance, nearest ) ) {
			continue;
		}
		if ( !merge ) {
			trace_t trace;
			gameLocal.TraceBounds( &actor, trace, origin, goal, physics->GetBounds( ),
								   MASK_SOLID | CONTENTS_MONSTERCLIP, &actor );
			if ( trace.fraction < 1 && trace.c.entityNum != ent->entityNumber ) {
				continue;
			}
		}
		nearest = distance;
		result	= other;
	}
	return result;
}

namespace jkx {
// Pmove measures completed displacement. Pushing against a wall
// must not make a stationary target sound like a running one.
// RunPhysics saves the starting origin and restores it on rollback.
static float TroopMoveSpeedJK3( idEntity &target ) {
	idPhysics *body = target.GetPhysics( );
	if ( body->IsType( idPhysics_Player::Type ) ) {
		return TroopResultSpeedJK3( static_cast<idPhysics_Player *>( body )->GetMoveDelta( ).Length( ),
									gameLocal.msec );
	}
	if ( body->IsType( idPhysics_Monster::Type ) && !body->IsAtRest( ) ) {
		return TroopResultSpeedJK3( static_cast<idPhysics_Monster *>( body )->GetMoveDelta( ).Length( ),
									gameLocal.msec );
	}
	return 0.0f;
}

// CTroop::ScanForTarget retains the gun itself as the tracked entity.
// Only G_SetEnemy resolves an emplaced gun to its current operator.
static idEntity *TroopTargetJK3( jkxStormtrooper &observer, idEntity *candidate ) {
	if ( !candidate || candidate == &observer || candidate->health <= 0 || candidate->fl.notarget ||
		 candidate->IsHidden( ) || !observer.IsAllowedTarget( candidate ) || !observer.CanAssignEnemy( *candidate ) ) {
		return NULL;
	}
	if ( candidate->IsType( idActor::Type ) ) {
		return observer.ValidOpponentSP( candidate ) ? candidate : NULL;
	}
	if ( candidate->IsType( jkxCeilingTurret::Type ) ) {
		const jkxCeilingTurret &gun = *static_cast<jkxCeilingTurret *>( candidate );
		return TroopTurretJK3( gun.Turbo( ), gun.ProtectedTeam( ), ActorSideSP( observer ) ) ? candidate : NULL;
	}
	if ( candidate->IsType( jkxPortableSentry::Type ) ) {
		const jkxPortableSentry &gun = *static_cast<jkxPortableSentry *>( candidate );
		const int				 side =
			gun.Owner( ) ? ActorSideSP( *gun.Owner( ) ) : gun.spawnArgs.GetInt( "turret_protected_team", "-1" );
		return TroopTurretJK3( false, side, ActorSideSP( observer ) ) ? candidate : NULL;
	}
	return candidate->IsType( jkxEmplaced::Type ) && ControlledEnemySP( observer, candidate, true ) ? candidate : NULL;
}

static idVec3 TroopScanPointJK3( idEntity &target ) {
	if ( !target.IsType( idActor::Type ) ) {
		return target.GetPhysics( )->GetOrigin( );
	}
	idActor &actor = static_cast<idActor &>( target );
	if ( !actor.spawnArgs.GetInt( "leanofs" ) ) {
		return OutcastActorOrigin( actor );
	}
	if ( actor.IsType( idPlayer::Type ) ) {
		const idVec3 &eye = static_cast<idPlayer &>( actor ).firstPersonViewOrigin;
		return eye != vec3_origin ? eye : actor.GetEyePosition( );
	}
	idVec3 eye;
	jk2::ActorSightPose( actor, eye, NULL, false );
	return eye;
}

static idVec3 TroopAimPointJK3( idEntity &target, const idVec3 &scan ) {
	if ( !target.IsType( idActor::Type ) ) {
		return scan;
	}
	if ( target.IsType( idPlayer::Type ) ) {
		const idPlayer &player = static_cast<idPlayer &>( target );
		const int		lean   = player.spawnArgs.GetInt( "leanofs" );
		if ( lean && player.firstPersonViewOrigin != vec3_origin ) {
			return TroopHeadJK3( scan, player.viewAngles.ToMat3( )[ 1 ], lean );
		}
	}
	return jk2::ActorHeadSpot( static_cast<idActor &>( target ) );
}
} // namespace jkx

// Trooper_UpdateTroop and CTroop::Update. Keep the roster on its actors:
// spawn IDs survive saves, and a dead or reassigned leader owns no global slot.
bool jkxStormtrooper::ScanTroopTargetJK3( ) {
	if ( spawnArgs.FindKey( "troopBlaster" ) && !aifl.action ) {
		spawnArgs.Delete( "troopBlaster" );
	}
	if ( !jkx::TroopEligible( jkxWeaponFire::Equipped( *this ), spawnArgs.GetBool( "no_groups" ) ) || BobaReceiver( ) ||
		 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) || CinematicOwnsBehavior( ) ||
		 combat.fl.ignoreEnemies || spawnArgs.GetBool( "weapon_none" ) ||
		 spawnArgs.GetInt( "mind_trick_until" ) > gameLocal.time || spawnArgs.GetInt( "navgoal_riding_goal" ) ) {
		return false;
	}
	const int now = gameLocal.time;
	if ( spawnArgs.GetInt( "troopScan", "-1" ) == now ) {
		return TrooperThinkJK3( );
	}
	jkxStormtrooper		 *members[ jkx::troopLimit ] = { this };
	int					  count						 = 1;
	const int			  prior						 = spawnArgs.GetInt( "troopHead" );
	idEntityPtr<idEntity> commander;
	commander.SetSpawnId( prior );
	jkxStormtrooper *old = commander.GetEntity( ) && commander->health > 0 && commander->IsType( jkxStormtrooper::Type )
							   ? static_cast<jkxStormtrooper *>( commander.GetEntity( ) )
							   : NULL;
	jkxStormtrooper *nearby	   = NearbyTroopJK3( old ? *old : *this, old != NULL );
	const int		 joining   = nearby ? gameLocal.GetSpawnId( nearby ) : 0;
	const int		 preferred = joining ? joining : prior;
	bool			 merged	   = false;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent && count < jkx::troopLimit;
		  ent			= ent->spawnNode.Next( ) ) {
		if ( ent == this || !ent->IsType( jkxStormtrooper::Type ) || ent->health <= 0 || ent->IsHidden( ) ||
			 !ent->spawnArgs.GetBool( "no_groups" ) || ent->spawnArgs.GetInt( "troopScan", "-1" ) == now ) {
			continue;
		}
		jkxStormtrooper *member = static_cast<jkxStormtrooper *>( ent );
		if ( !member->AcademyBehavior( ) || member->team != team || member->aifl.scripted || member->leader ||
			 member->ForcedMarch( ) || member->CinematicOwnsBehavior( ) || member->combat.fl.ignoreEnemies ||
			 member->BobaReceiver( ) || !idStr::Icmp( ent->spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ||
			 ent->spawnArgs.GetInt( "mind_trick_until" ) > now || ent->spawnArgs.GetInt( "navgoal_riding_goal" ) ||
			 ent->spawnArgs.GetBool( "force_fire" ) || ent->spawnArgs.GetBool( "weapon_none" ) ||
			 !jkx::TroopEligible( jkxWeaponFire::Equipped( *member ), true ) ) {
			continue;
		}
		const idVec3 position = member->physicsObj.GetOrigin( );
		const idVec3 anchor	  = members[ 0 ]->physicsObj.GetOrigin( );
		const int	 group	  = member->spawnArgs.GetInt( "troopHead" );
		if ( group && group != prior && group != joining ) {
			continue;
		}
		if ( !group ) {
			if ( joining ) {
				continue;
			}
			if ( ( position - anchor ).LengthSqr( ) >= 1000 * 1000 ) {
				continue;
			}
			trace_t trace;
			gameLocal.TraceBounds( member, trace, position, anchor, member->physicsObj.GetBounds( ),
								   MASK_SOLID | CONTENTS_MONSTERCLIP, member );
			if ( trace.fraction < 1 && trace.c.entityNum != members[ 0 ]->entityNumber ) {
				continue;
			}
		}
		members[ count ] = member;
		merged			 = merged || member == nearby;
		if ( member->spawnArgs.GetInt( "rank" ) > members[ 0 ]->spawnArgs.GetInt( "rank" ) ||
			 ( member->spawnArgs.GetInt( "rank" ) == members[ 0 ]->spawnArgs.GetInt( "rank" ) &&
			   preferred == gameLocal.GetSpawnId( member ) ) ) {
			members[ count ] = members[ 0 ];
			members[ 0 ]	 = member;
		}
		++count;
	}
	jkxStormtrooper *head	= members[ 0 ];
	const int		 headId = gameLocal.GetSpawnId( head );
	idDict			&args	= head->spawnArgs;
	// MergeInto keeps the receiving troop's target, inheriting the
	// other troop's sight history only when the receiver has no target.
	if ( merged ) {
		const jkxStormtrooper *source = nearby->spawnArgs.GetInt( "troopTarget" ) ? nearby : old;
		if ( source && source != head ) {
			const char *keys[] = { "troopTarget", "troopKnown", "troopVisited", "troopLast", "troopSeen", "troopAim" };
			for ( const char *key : keys ) {
				if ( source->spawnArgs.FindKey( key ) ) {
					args.Set( key, source->spawnArgs.GetString( key ) );
				} else {
					args.Delete( key );
				}
			}
		}
	}
	bool		 reform	  = count != args.GetInt( "troopCount" );
	float		 farthest = 0;
	const idVec3 anchor	  = head->physicsObj.GetOrigin( );
	for ( int i = 0; i < count; ++i ) {
		idDict &member = members[ i ]->spawnArgs;
		reform		   = reform || member.GetInt( "troopHead" ) != headId;
		member.SetInt( "troopScan", now );
		member.SetInt( "troopHead", headId );
		farthest = Max( farthest, ( anchor - members[ i ]->physicsObj.GetOrigin( ) ).LengthSqr( ) );
	}
	args.SetInt( "troopCount", count );
	idEntityPtr<idEntity> tracked;
	tracked.SetSpawnId( args.GetInt( "troopTarget" ) );
	idEntity *target = jkx::TroopTargetJK3( *head, tracked.GetEntity( ) );
	if ( head->spawnArgs.GetBool( "locked_enemy" ) && head->GetEnemy( ) ) {
		target = jkx::TroopTargetJK3( *head, head->GetEnemy( ) );
	}
	if ( !target || target != tracked.GetEntity( ) ) {
		// A replacement must earn its own firing window, even if the
		// previous target was visible immediately before the switch.
		args.Delete( "troopSeen" );
		args.Delete( "troopAim" );
	}
	const idVec3 eye  = jk2::ActorHeadSpot( *head );
	const float	 view = args.GetFloat( "vis_range", "1024" );
	const float	 hear = args.GetFloat( "earshot", args.GetString( "earRange", "1024" ) );
	// Only the leader scans. A tracked opponent is not replaced by a
	// nearer one, and hearing updates pursuit without extending fire time.
	const int first = target ? target->entityNumber : 0;
	const int stop	= target ? first + 1 : gameLocal.num_entities;
	for ( int i = first; i < stop; ++i ) {
		idEntity *ent = jkx::TroopTargetJK3( *head, gameLocal.entities[ i ] );
		if ( !ent ) {
			continue;
		}
		const idVec3 position = jkx::TroopScanPointJK3( *ent );
		idVec3		 toward	  = position - jkx::OutcastActorOrigin( *head );
		const float	 distance = toward.Normalize( );
		const bool	 saber	  = ent->IsType( idActor::Type ) && jkx::HasActiveSaber( *ent );
		bool		 seen	  = false;
		if ( jkx::TroopSight( distance, view, toward * head->viewAxis[ 0 ], saber ) ) {
			seen = head->SightLineSP( eye, position, *ent );
		}
		if ( !seen &&
			 !jkx::TroopHearing( distance, hear,
								 jkx::TroopMoveSpeedJK3( *ent ) / Max( 1, cvarSystem->GetCVarInteger( "g_speed" ) ),
								 saber ) ) {
			continue;
		}
		if ( head->DebugActions( ) &&
			 ( target != ent || ent->spawnArgs.GetInt( "leanofs" ) || ( seen && !args.FindKey( "troopSeen" ) ) ) ) {
			gameLocal.Printf( "JK3_TROOP_TARGET actor=%s target=%s seen=%d lean=%d point=(%s)\n", head->GetName( ),
							  ent->GetName( ), seen, ent->spawnArgs.GetInt( "leanofs" ), position.ToString( 2 ) );
		}
		if ( !target || now - args.GetInt( "troopKnown" ) > 8000 ) {
			head->PlayCombatVoice( target ? "sight" : "detected" );
		}
		target = ent;
		args.SetVector( "troopLast", ent->GetPhysics( )->GetOrigin( ) );
		args.SetInt( "troopKnown", now );
		args.SetBool( "troopVisited", false );
		if ( seen ) {
			args.SetInt( "troopSeen", now );
			args.SetVector( "troopAim", jkx::TroopAimPointJK3( *ent, position ) - idVec3( 0, 0, 10 ) );
		}
		break;
	}
	if ( !target || target->IsHidden( ) || !head->CanAssignEnemy( *target ) ) {
		args.Delete( "troopTarget" );
		args.Delete( "troopSeen" );
		args.Delete( "troopOrder" );
		return false;
	}
	args.SetInt( "troopTarget", gameLocal.GetSpawnId( target ) );
	const idVec3 last	 = args.GetVector( "troopLast" );
	const bool	 visited = args.GetBool( "troopVisited" ) || ( anchor - last ).LengthSqr( ) < 10000;
	args.SetBool( "troopVisited", visited );
	const float				range	 = ( count / 2 + 2 ) * 75.0f;
	const jkx::troopOrder_t previous = static_cast<jkx::troopOrder_t>( args.GetInt( "troopOrder" ) );
	const jkx::troopOrder_t state	 = jkx::TroopOrder( previous, now - args.GetInt( "troopSeen", "-10000" ),
														farthest <= range * range, visited, count );
	const bool				attack	 = state >= jkx::troopOrder_t::LINE;
	const bool				issue	 = reform || previous != state || !attack;
	const bool				hazard	 = !idStr::Icmp( args.GetString( "npc_class" ), "hazard_trooper" );
	if ( state != previous ) {
		const char *const speech[] = { "", "", "look", "cover", "escaping", "chase", "outflank", "giveup" };
		const char		 *cue	   = speech[ static_cast<int>( state ) ];
		if ( *cue ) {
			head->PlayCombatVoice( cue );
		}
		args.SetInt( "troopOrder", static_cast<int>( state ) );
	}
	idVec3 back = anchor - ( head->move.fl.moving ? head->move.seekPos : last );
	back.z		= 0;
	if ( back.Normalize( ) == 0 ) {
		back = -idAngles( 0, head->viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( );
	}
	idVec3 base = anchor;
	if ( issue && attack ) {
		// Forming or replacing a member should not walk the whole line
		// forward again. Only advance on the transition into an attack.
		if ( !reform ) {
			base -= back * ( 75.0f * ( count / 2 + 1 ) );
		}
		trace_t trace;
		gameLocal.TraceBounds( head, trace, anchor, base, head->physicsObj.GetBounds( ),
							   head->physicsObj.GetClipMask( ), head );
		head->spawnArgs.SetVector( "troopPosition", trace.endpos );
	} else if ( issue ) {
		head->spawnArgs.SetVector( "troopPosition", last );
	}
	// Match each non-point order to the nearest remaining soldier. Keep
	// existing point owners in place, rather than swapping their claims.
	for ( int i = 1; i < count; ++i ) {
		const idVec3 position = base + back * ( 75.0f * jkx::TroopRow( i ) ) +
								back.Cross( idVec3( 0, 0, 1 ) ) * jkx::TroopSide( i, hazard );
		int			 best	  = i;
		for ( int j = i + 1; j < count; ++j ) {
			if ( ( ( !issue || reform ) && members[ j ]->spawnArgs.GetInt( "troopSlot" ) == i ) ||
				 ( issue && !reform && !members[ best ]->spawnArgs.FindKey( "troopFlank" ) &&
				   !members[ j ]->spawnArgs.FindKey( "troopFlank" ) &&
				   ( position - members[ j ]->physicsObj.GetOrigin( ) ).LengthSqr( ) <
					   ( position - members[ best ]->physicsObj.GetOrigin( ) ).LengthSqr( ) ) ) {
				best = j;
			}
		}
		jkxStormtrooper *other = members[ best ];
		members[ best ]		   = members[ i ];
		members[ i ]		   = other;
		if ( issue ) {
			other->spawnArgs.SetVector( "troopPosition", position );
		}
	}
	for ( int i = 0; i < count; ++i ) {
		idDict &member = members[ i ]->spawnArgs;
		if ( members[ i ]->DebugActions( ) && member.GetInt( "troopSlot", "-1" ) != i ) {
			gameLocal.Printf( "JK3_TROOP actor=%s head=%s slot=%d goal=%s\n", members[ i ]->GetName( ),
							  head->GetName( ), i, member.GetString( "troopPosition" ) );
		}
		member.SetInt( "troopSlot", i );
		member.Delete( "troopAvoid" );
		for ( int j = 0; j < i; ++j ) {
			const idVec3 delta = members[ i ]->physicsObj.GetOrigin( ) - members[ j ]->physicsObj.GetOrigin( );
			if ( jkx::TroopTooClose( i, j, delta.LengthSqr( ) ) ) {
				member.SetInt( "troopAvoid", gameLocal.GetSpawnId( members[ j ] ) );
				break;
			}
		}
	}
	return TrooperThinkJK3( );
}

bool jkxStormtrooper::TrooperThinkJK3( ) {
	idEntityPtr<idEntity> leaderRef;
	leaderRef.SetSpawnId( spawnArgs.GetInt( "troopHead" ) );
	idEntity *head = leaderRef.GetEntity( );
	if ( !head || head->health <= 0 ) {
		return false;
	}
	idEntityPtr<idEntity> tracked;
	tracked.SetSpawnId( head->spawnArgs.GetInt( "troopTarget" ) );
	idEntity *target   = jkx::TroopTargetJK3( *this, tracked.GetEntity( ) );
	idEntity *opponent = ControlledEnemySP( *this, target, true );
	if ( !opponent || ( spawnArgs.GetBool( "locked_enemy" ) && GetEnemy( ) && GetEnemy( ) != opponent ) ) {
		return false;
	}
	if ( GetEnemy( ) != opponent ) {
		SetEnemy( opponent );
		if ( GetEnemy( ) != opponent ) {
			return false;
		}
	}
	const int				now		= gameLocal.time;
	const int				index	= spawnArgs.GetInt( "troopSlot" );
	const idVec3			origin	= physicsObj.GetOrigin( );
	const jkx::troopOrder_t state	= static_cast<jkx::troopOrder_t>( head->spawnArgs.GetInt( "troopOrder" ) );
	const bool				canMove = RangedChaseEnabled( ) && !IsHoldingPosition( );
	idVec3					order	= spawnArgs.GetVector( "troopPosition" );
	if ( index && state >= jkx::troopOrder_t::LINE && canMove ) {
		trace_t trace;
		gameLocal.TraceBounds( this, trace, order, order + idVec3( 0, 0, 10 ), physicsObj.GetBounds( ),
							   MASK_SOLID | CONTENTS_MONSTERCLIP, this );
		const bool solid = trace.fraction <= 0;
		TroopFlank( order, solid || ( state == jkx::troopOrder_t::FLANK && index >= 4 ) );
		if ( solid && !spawnArgs.FindKey( "troopFlank" ) ) {
			order = head->spawnArgs.GetVector( "troopPosition" );
		}
	} else if ( spawnArgs.FindKey( "troopFlank" ) ) {
		TroopFlank( order, false );
	}

	const idVec3 muzzle	   = InfantryMuzzle( spawnArgs.GetString( "weapon_attack" ) );
	const idVec3 aim	   = head->spawnArgs.GetVector( "troopAim" );
	idVec3		 toward	   = aim - muzzle;
	const float	 distance  = toward.Normalize( );
	const float	 alignment = toward * viewAxis[ 0 ];
	idEntity	*hit	   = NULL;
	bool		 clear	   = false;
	if ( alignment > 0.95f && head->spawnArgs.FindKey( "troopSeen" ) ) {
		trace_t trace;
		gameLocal.TracePoint( this, trace, muzzle, aim, MASK_SHOT_BOUNDINGBOX, this );
		if ( trace.fraction > 0 ) {
			hit	  = gameLocal.GetTraceEntity( trace );
			clear = jkx::TroopClearShot( alignment, hit == target, trace.fraction );
		}
	}

	idEntityPtr<idEntity> avoid;
	avoid.SetSpawnId( spawnArgs.GetInt( "troopAvoid" ) );
	const bool flee = canMove && avoid.GetEntity( );
	if ( flee ) {
		// Yield only to members ahead of us. This overrides reaching
		// the assigned position, even when a firing lane is already open.
		idVec3 away = origin - avoid.GetEntity( )->GetPhysics( )->GetOrigin( );
		away.z		= 0;
		if ( away.Normalize( ) == 0 ) {
			away = -viewAxis[ 0 ];
		}
		order = avoid.GetEntity( )->GetPhysics( )->GetOrigin( ) + away * 75.0f;
	}
	const int seen		 = now - head->spawnArgs.GetInt( "troopSeen", "-10000" );
	bool	  atPosition = !flee && ( ( order - origin ).LengthSqr( ) < 100 || !canMove ||
									  jkx::TroopFireFromRoute( spawnArgs.GetInt( "cp_point" ) != 0, clear, false, 0 ) );
	const bool kneeling	 = spawnArgs.GetBool( "troopKneel" );
	if ( atPosition ) {
		if ( move.fl.moving && ( move.moveCommand == MOVE_TO_POSITION || move.moveCommand == MOVE_TO_ENEMY ) ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "troopProgress" );
	} else {
		if ( kneeling ) {
			spawnArgs.Delete( "troopKneel" );
			spawnArgs.SetInt( "troopPostureTime", now );
			spawnArgs.SetInt( "kneelTime", now + DecisionDelay( 3000, 6000 ) );
			SetCombatPointCrouch( false );
		}
		if ( !spawnArgs.FindKey( "troopProgress" ) ||
			 ( origin - spawnArgs.GetVector( "troopOrigin" ) ).LengthSqr( ) > 1 ) {
			spawnArgs.SetVector( "troopOrigin", origin );
			spawnArgs.SetInt( "troopProgress", now );
		}
		bool failed = false;
		if ( !move.fl.moving || ( order - move.moveDest ).LengthSqr( ) > 100 ) {
			failed = !MoveTo( order, 10 );
		}
		atPosition =
			!flee && jkx::TroopFireFromRoute( false, false, failed, now - spawnArgs.GetInt( "troopProgress" ) );
	}
	TurnToward( seen < 1500 ? aim - idVec3( 0, 0, distance <= 100 ? 20 : 0 )
							: head->spawnArgs.GetVector( "troopLast" ) );
	if ( !jkx::TroopCanFire( atPosition, seen ) ) {
		return true;
	}
	const int posture = spawnArgs.GetInt( "troopPostureTime" );
	if ( posture ) {
		const int clip = animator.GetAnim( kneeling ? "BOTH_STAND_TO_KNEEL" : "BOTH_KNEEL_TO_STAND" );
		if ( clip && now - posture < animator.GetAnim( clip )->Length( ) ) {
			return true;
		}
		if ( !kneeling ) {
			spawnArgs.Delete( "troopPostureTime" );
		}
	}
	if ( jkx::TrooperSmackAway( kneeling, distance, alignment, clear ) && !aifl.action &&
		 StartReaction( "BOTH_MELEE1" ) ) {
		const int deadline = jkx::TroopSmackDeadline( now, animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) );
		spawnArgs.SetInt( "Trooper_SmackAway", deadline );
		spawnArgs.SetInt( "smackTarget", gameLocal.GetSpawnId( GetEnemy( ) ) );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_SMACK_START actor=%s t=%d deadline=%d\n", GetName( ), now, deadline );
		}
	} else if ( clear ) {
		if ( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_BLASTER ) {
			// A temporary weapon command, not the script's alt_fire setting.
			spawnArgs.SetBool( "troopBlaster", true );
		}
		specialistShot = true;
		UpdateAction( );
		specialistShot = false;
	} else if ( kneeling ) {
		if ( now > spawnArgs.GetInt( "kneelTime" ) ) {
			spawnArgs.Delete( "troopKneel" );
			spawnArgs.SetInt( "troopPostureTime", now );
			spawnArgs.SetInt( "kneelTime", now + DecisionDelay( 3000, 6000 ) );
			SetCombatPointCrouch( false );
		}
	} else if ( hit && hit->IsType( jkxStormtrooper::Type ) ) {
		jkxStormtrooper *buddy = static_cast<jkxStormtrooper *>( hit );
		if ( buddy->team == team && buddy->health > 0 && buddy->AcademyBehavior( ) && !buddy->aifl.scripted &&
			 !buddy->ForcedMarch( ) && !buddy->leader && !buddy->spawnArgs.GetBool( "weapon_none" ) &&
			 jkx::TroopEligible( jkxWeaponFire::Equipped( *buddy ), buddy->spawnArgs.GetBool( "no_groups" ) ) &&
			 jkx::TroopCanKneel( jkx::TroopMoveSpeedJK3( *buddy ), buddy->spawnArgs.GetBool( "troopKneel" ), now,
								 buddy->spawnArgs.GetInt( "kneelTime" ) ) ) {
			buddy->spawnArgs.SetBool( "troopKneel", true );
			buddy->spawnArgs.SetInt( "kneelTime", now + DecisionDelay( 3000, 6000 ) );
			buddy->SetCombatPointCrouch( true );
			if ( buddy->animator.GetAnim( "BOTH_STAND_TO_KNEEL" ) ) {
				buddy->spawnArgs.SetInt( "troopPostureTime", now );
				if ( !buddy->aifl.action ) {
					buddy->SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 0 );
				}
			}
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_KNEEL actor=%s blocker=%s height=%.1f\n", GetName( ), buddy->GetName( ),
								  buddy->GetPhysics( )->GetBounds( )[ 1 ].z );
			}
		}
	}
	return true;
}
