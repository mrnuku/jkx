#include "../../Game_local.h"
#include "../../ai/AI_Manager.h"
#include "../../../aas/AASFile.h"
#include "Stormtrooper.h"
#include "StormtrooperTactics.h"
#include "SquadTactics.h"
#include "AlertEvents.h"
#include "SightGrid.h"
#include "Waypoints.h"
#include "../OutcastRandom.h"
#include "../weapon/SaberBlade.h"
#include "../weapon/WeaponFire.h"

CLASS_DECLARATION( jkxNPC, jkxStormtrooper )
END_CLASS

CLASS_STATES_DECLARATION( jkxStormtrooper )
STATE( "State_Combat", jkxStormtrooper::State_Trooper )
STATE( "Torso_Idle", jkxStormtrooper::State_PatrolTorso )
STATE( "Legs_Idle", jkxStormtrooper::State_PatrolLegs )
END_CLASS_STATES

bool jkxStormtrooper::OfficerPatrolPose( ) const {
	const char *kind = spawnArgs.GetString( "npc_class" );
	return ( !idStr::Icmp( kind, "imperial" ) || !idStr::Icmp( kind, "impworker" ) ) && !enemy.ent && health > 0 &&
		   !aifl.action && !move.fl.crouching && !cinematic && !gameLocal.inCinematic &&
		   !spawnArgs.GetBool( "force_fire" ) && !spawnArgs.GetBool( "weapon_none" ) &&
		   ( !aifl.scripted || move.goalEntity );
}

stateResult_t jkxStormtrooper::State_PatrolTorso( const stateParms_t &parms ) {
	if ( OfficerPatrolPose( ) && !( move.fl.moving && move.fl.running ) ) {
		const int clip = GetAnim( ANIMCHANNEL_TORSO, "BOTH_STAND4" );
		if ( clip ) {
			if ( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != clip ) {
				PlayCycle( ANIMCHANNEL_TORSO, "BOTH_STAND4", parms.blendFrames );
			}
			return SRESULT_WAIT;
		}
	}
	return State_Torso_Idle( parms );
}

stateResult_t jkxStormtrooper::State_PatrolLegs( const stateParms_t &parms ) {
	if ( OfficerPatrolPose( ) && !move.fl.moving ) {
		const int clip = GetAnim( ANIMCHANNEL_LEGS, "BOTH_STAND4" );
		if ( clip ) {
			move.fl.allowAnimMove = false;
			if ( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != clip ) {
				PlayCycle( ANIMCHANNEL_LEGS, "BOTH_STAND4", parms.blendFrames );
			}
			return SRESULT_WAIT;
		}
	}
	return State_Legs_Idle( parms );
}

// NPC_BSST_Patrol holsters Imperial weapons. G_SetEnemy restores the weapon
// from inventory on acquisition. Scripted disarm and surrender remove it.
void jkxStormtrooper::UpdateWeaponPresentation( ) {
	const char *kind = spawnArgs.GetString( "npc_class" );
	if ( health > 0 && !IsHidden( ) && ( !idStr::Icmp( kind, "imperial" ) || !idStr::Icmp( kind, "impworker" ) ) ) {
		if ( spawnArgs.GetBool( "weapon_none" ) ) {
			spawnArgs.Delete( "weaponHolstered" );
		} else if ( ( enemy.ent && enemy.ent->health > 0 ) || spawnArgs.GetBool( "force_fire" ) ) {
			if ( spawnArgs.GetBool( "weaponHolstered" ) ) {
				const char *attack =
					spawnArgs.GetString( "weapon_attack", spawnArgs.FindKey( "def_attack_bryar" ) ? "bryar" : "e11" );
				if ( EnsureWeaponAttachment( attack ) ) {
					spawnArgs.Delete( "weaponHolstered" );
					if ( DebugActions( ) ) {
						gameLocal.Printf( "ST_DRAW actor=%s weapon=%s\n", GetName( ), attack );
					}
				}
			}
		} else if ( !spawnArgs.GetBool( "weaponHolstered" ) ) {
			for ( int i = 0; i < attachments.Num( ); ++i ) {
				idEntity *item = attachments[ i ].ent.GetEntity( );
				if ( item && item->GetBindMaster( ) == this && item->spawnArgs.GetBool( "weapon_attachment" ) &&
					 !item->IsHidden( ) ) {
					item->Hide( );
					spawnArgs.SetBool( "weaponHolstered", true );
					if ( DebugActions( ) ) {
						gameLocal.Printf( "ST_HOLSTER actor=%s attachment=%s\n", GetName( ), item->GetName( ) );
					}
				}
			}
		}
	}
	jkxNPC::UpdateWeaponPresentation( );
}

// Outcast NPC_ST_Pain changes posture before the common NPC pain sequence.
bool jkxStormtrooper::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction,
							int location ) {
	spawnArgs.SetBool( "underFire", true );
	spawnArgs.Delete( "duck" );
	spawnArgs.Delete( "hideTime" );
	spawnArgs.SetInt( "stand", gameLocal.time + 2000 );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "ST_PAIN t=%d actor=%s damage=%d stand=%d\n", gameLocal.time, GetName( ), damage,
						  spawnArgs.GetInt( "stand" ) );
	}
	const bool flinched = jkxNPC::Pain( inflictor, attacker, damage, direction, location );
	if ( damage == 0 && health > 0 ) {
		PlayCombatVoice( "pushed" );
	}
	return flinched;
}

bool jkxStormtrooper::CheckActions( ) {
	if ( team != AITEAM_STROGG || spawnArgs.GetBool( "force_fire" ) ) {
		return jkxNPC::CheckActions( );
	}
	if ( CheckPainActions( ) ) {
		return true;
	}
	return PerformAction( &actionRangedAttack, static_cast<checkAction_t>( &jkxStormtrooper::CheckAction_RangedAttack ),
						  &actionTimerRangedAttack );
}

// Raven's NPC_BSST_Attack tests the facing cone before tracing the shot.
// At close range even targets outside the forward cone can be fired on.
bool jkxStormtrooper::CheckAction_RangedAttack( rvAIAction *action, int animNum ) {
	if ( team != AITEAM_STROGG || action != &actionRangedAttack ) {
		return jkxNPC::CheckAction_RangedAttack( action, animNum );
	}
	if ( !GetEnemy( ) || !GetEnemy( )->IsType( idActor::Type ) ) {
		return CanAimInfantryWeapon( ) && jkxNPC::CheckAction_RangedAttack( action, animNum );
	}
	return InfantryShotAvailable( *static_cast<idActor *>( GetEnemy( ) ) );
}

static int TrooperDelay( int minimum, int maximum ) {
	return minimum + jk2::RandomInteger( gameLocal.random, maximum - minimum + 1 );
}

bool jkxStormtrooper::NoticeEnemy( idActor &target, int delay ) {
	if ( !SetEnemy( &target ) ) {
		return false;
	}
	spawnArgs.SetInt( "attackDelay", gameLocal.time + delay );
	spawnArgs.Delete( "investigateUntil" );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "ST_NOTICE t=%d actor=%s target=%s attackDelay=%d\n", gameLocal.time, GetName( ),
						  target.GetName( ), delay );
	}
	return true;
}

// NPC_CheckEnemyStealth (Outcast SP). Distance alone only wakes a trooper
// inside the immediate notice radius. Partial sightings start a timed look.
bool jkxStormtrooper::CheckEnemyStealth( idActor &target ) {
	const idVec3 targetOrigin = target.GetPhysics( )->GetOrigin( );
	const float	 distance	  = ( targetOrigin - physicsObj.GetOrigin( ) ).Length( );
	const bool	 blade		  = jkx::HasActiveSaber( target );
	if ( distance < ( blade ? 100.0f : 40.0f ) ) {
		return NoticeEnemy( target, TrooperDelay( 500, 2500 ) );
	}
	const float range = Max( 1024.0f, spawnArgs.GetFloat( "vis_range", spawnArgs.GetString( "visRange", "1024" ) ) );
	if ( distance > range ) {
		return false;
	}
	idVec3 top			   = targetOrigin;
	top.z				   = target.GetPhysics( )->GetAbsBounds( )[ 1 ].z - 4;
	const idAngles bearing = ( top - GetEyePosition( ) ).ToAngles( );
	const idAngles facing  = viewAxis.ToAngles( );
	const float	   hfov	   = spawnArgs.GetFloat( "fov", "180" ) * 0.5f;
	const float	   vfov	   = spawnArgs.GetFloat( "vfov", "120" ) * 0.5f;
	const float	   yaw	   = idMath::Fabs( idMath::AngleNormalize180( bearing.yaw - facing.yaw ) );
	const float	   pitch   = idMath::Fabs( idMath::AngleNormalize180( bearing.pitch - facing.pitch ) );
	if ( hfov <= 0 || vfov <= 0 || yaw > hfov || pitch > vfov || !CanSee( &target, false ) ) {
		return false;
	}
	// CG_GetPlayerLightLevel samples lerpOrigin. The SDK origin is at the feet;
	// Outcast places DEFAULT_MINS_2 twenty-four units below that sample.
	const idVec3 gridOrigin		= targetOrigin - target.GetPhysics( )->GetGravityNormal( ) * 24.0f;
	const float	 light			= jk2::DirectedLightLevel( gridOrigin ) + ( blade ? 200.0f / 255.0f : 0.0f );
	const int	 contents		= gameLocal.clip[ 0 ]->PointContents( top );
	float		 visibilityLoss = 0;
	if ( contents & CONTENTS_WATER ) {
		visibilityLoss = ( gameLocal.clip[ 0 ]->PointContents( GetEyePosition( ) ) & CONTENTS_WATER ) ? 0.15f : 0.35f;
	} else if ( contents & CONTENTS_FOG ) {
		visibilityLoss = 0.15f;
	}
	const jk2::notice_t notice =
		jk2::RateTrooperSight( distance / range, 1 - yaw / hfov, 1 - pitch / vfov, light,
							   target.GetPhysics( )->GetLinearVelocity( ).Length( ) / 250.0f, jk2::SightTurn( target ),
							   visibilityLoss, target.IsCrouching( ) );
	if ( notice == jk2::notice_t::REALIZED ) {
		return NoticeEnemy( target, TrooperDelay( 500, 2500 ) );
	}
	if ( notice == jk2::notice_t::CAUTIOUS && !spawnArgs.GetBool( "ignore_alerts" ) ) {
		const int deadline = spawnArgs.GetInt( "enemyLastVisible" );
		if ( gameLocal.time >= deadline ) {
			spawnArgs.SetInt( "enemyLastVisible", gameLocal.time + TrooperDelay( 4500, 8500 ) );
			// NPC_TempLookTarget leaves a script-owned gaze in place.
			if ( !lookTarget ) {
				spawnArgs.SetInt( "suspicionLookTarget", gameLocal.GetSpawnId( &target ) );
				if ( DebugActions( ) ) {
					gameLocal.Printf( "ST_CAUTION t=%d actor=%s target=%s until=%d\n", gameLocal.time, GetName( ),
									  target.GetName( ), spawnArgs.GetInt( "enemyLastVisible" ) );
				}
			}
			PlayCombatVoice( "suspicious" );
		} else if ( deadline <= gameLocal.time + 500 ) {
			if ( spawnArgs.GetInt( "rank" ) < jk2::RANK_LT && !jk2::RandomInteger( gameLocal.random, 3 ) ) {
				const int duration = TrooperDelay( 2000, 4000 );
				spawnArgs.SetInt( "interrogating", gameLocal.time + duration );
				spawnArgs.SetInt( "stand", gameLocal.time + duration );
				return NoticeEnemy( target, duration );
			}
			const int delay = TrooperDelay( 500, 2500 );
			spawnArgs.SetInt( "stand", gameLocal.time + TrooperDelay( 500, 2500 ) );
			return NoticeEnemy( target, delay );
		}
	}
	return false;
}

// NPC_ST_InvestigateEvent first tries the alert position itself. Outcast's
// hull expands from a waist-height origin; the SDK actor origin is at its feet.
bool jkxStormtrooper::InvestigationDestination( const idVec3 &position, idVec3 &goal ) {
	const idClipModel *clip	  = physicsObj.GetClipModel( );
	const int		   mask	  = physicsObj.GetClipMask( ) & ~CONTENTS_BODY;
	const idMat3	  &axis	  = physicsObj.GetAxis( );
	const idVec3	   offset = -physicsObj.GetGravityNormal( ) * 24.0f;
	const idBounds	   bounds = physicsObj.GetBounds( ).Rotate( axis ).Translate( -offset );
	idVec3			   center = position;
	bool			   fits	  = true;
	for ( int dim = 0; dim < 3; dim++ ) {
		idVec3 end = center;
		end[ dim ] += bounds[ 0 ][ dim ];
		trace_t trace;
		gameLocal.TracePoint( this, trace, center, end, mask, this );
		if ( trace.fraction < 1.0f ) {
			end = center;
			end[ dim ] += bounds[ 1 ][ dim ] - bounds[ 0 ][ dim ] * trace.fraction;
			gameLocal.TracePoint( this, trace, center, end, mask, this );
			if ( trace.fraction < 1.0f ) {
				fits = false;
				break;
			}
			center = end;
		}
	}
	const idVec3 start = center - offset;
	if ( fits && !gameLocal.Contents( this, start, clip, axis, mask, this ) ) {
		trace_t floor;
		gameLocal.Translation( this, floor, start, start + physicsObj.GetGravityNormal( ) * 512.0f, clip, axis, mask,
							   this );
		goal = floor.endpos;
		return floor.fraction < 1.0f;
	}

	// NPC_CollectCombatPoints skips marked INVESTIGATE and SQUAD points
	// for this query, despite the name of the INVESTIGATE flag.
	float bestDistance = Square( 512.0f );
	bool  found		   = false;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( !point->spawnArgs.GetBool( "combat_point" ) || ( point->spawnArgs.GetInt( "spawnflags" ) & ( 4 | 8 ) ) ) {
			continue;
		}
		const float distance = ( point->GetPhysics( )->GetOrigin( ) - position ).LengthSqr( );
		idVec3		destination;
		int			area;
		int			cost;
		if ( distance < bestDistance && RouteToFreePoint( *point, destination, area, cost ) ) {
			bestDistance = distance;
			goal		 = destination;
			found		 = true;
		}
	}
	return found;
}

void jkxStormtrooper::InvestigateEvent( const idVec3 &position, int level ) {
	const bool searching = spawnArgs.GetInt( "investigateUntil" ) > gameLocal.time;
	const int  count	 = Min( 4, spawnArgs.GetInt( "investigateCount" ) + ( searching ? 2 : 1 ) );
	idVec3	   goal		 = position;
	const bool walk		 = level > int( jk2::alertLevel_t::MINOR ) && count > 1 && RangedChaseEnabled( ) &&
						   InvestigationDestination( position, goal );
	spawnArgs.SetInt( "investigateCount", count );
	spawnArgs.SetVector( "investigateGoal", walk ? goal : position );
	spawnArgs.SetInt( "pauseTime", gameLocal.time );
	const int duration =
		level >= int( jk2::alertLevel_t::DANGER ) ? TrooperDelay( 500, 2500 ) : count * ( walk ? 5000 : 1000 );
	spawnArgs.SetInt( "investigateUntil", gameLocal.time + duration );
	spawnArgs.SetBool( "investigateWalk", walk );
	PlayCombatVoice( "suspicious" );
}

bool jkxStormtrooper::CheckPlayerTeamStealth( ) {
	idList<int> candidates;
	for ( idActor *actor = aiManager.GetEnemyTeam( static_cast<aiTeam_t>( team ) ); actor;
		  actor			 = actor->teamNode.Next( ) ) {
		if ( actor->health > 0 && !actor->fl.notarget && !actor->IsHidden( ) && IsAllowedTarget( actor ) ) {
			candidates.Append( actor->entityNumber );
		}
	}
	candidates.Sort( );
	for ( int i = 0; i < candidates.Num( ); ++i ) {
		if ( CheckEnemyStealth( *static_cast<idActor *>( gameLocal.entities[ candidates[ i ] ] ) ) ) {
			return true;
		}
	}
	return false;
}

bool jkxStormtrooper::UsesDefaultSleep( ) const {
	return team != AITEAM_STROGG;
}

bool jkxStormtrooper::CheckForEnemy( bool useFov, bool force ) {
	if ( team != AITEAM_STROGG ) {
		return jkxNPC::CheckForEnemy( useFov, force );
	}
	if ( DebugActions( ) && gameLocal.time >= spawnArgs.GetInt( "senseReportTime" ) ) {
		spawnArgs.SetInt( "senseReportTime", gameLocal.time + 1000 );
		gameLocal.Printf( "ST_SCAN t=%d actor=%s yaw=%.1f scripted=%d ignore=%d look=%d enemy=%s\n", gameLocal.time,
						  GetName( ), viewAxis[ 0 ].ToYaw( ), int( aifl.scripted ), int( combat.fl.ignoreEnemies ),
						  int( spawnArgs.GetBool( "look_for_enemies", "1" ) ),
						  enemy.ent ? enemy.ent->GetName( ) : "none" );
	}
	if ( combat.fl.ignoreEnemies || aifl.dead ) {
		return false;
	}
	if ( enemy.ent && enemy.ent->health > 0 ) {
		return true;
	}
	if ( enemy.checkTime && gameLocal.time - enemy.checkTime < 100 ) {
		return false;
	}
	enemy.checkTime		= gameLocal.time;
	const bool sleeping = !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_sleep" );
	const bool look =
		spawnArgs.GetBool( "look_for_enemies", "1" ) && gameLocal.time >= spawnArgs.GetInt( "mind_trick_until" );
	if ( !sleeping && look && CheckPlayerTeamStealth( ) ) {
		return true;
	}
	if ( !sleeping && spawnArgs.GetBool( "ignore_alerts" ) ) {
		return false;
	}
	const jk2::alertEvent_t *event =
		jk2::CheckAlertEvents( *this, sleeping ? -1 : spawnArgs.GetInt( "lastAlertID", "-1" ) );
	if ( event == NULL ) {
		return false;
	}
	if ( sleeping ) {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( look && event->level == jk2::alertLevel_t::DISCOVERED && player && player->health > 0 ) {
			return SetEnemy( player );
		}
		if ( ActivateBehaviorSlot( "awakescript" ) ) {
			return false;
		}
		// Outcast stirs on the first alert and checks sight only during the shuffle window.
		switch ( jk2::SleepShuffle( gameLocal.time, spawnArgs.GetInt( "shuffleTime", "-1" ),
									spawnArgs.GetInt( "sleepTime", "-1" ) ) ) {
			case jk2::sleepAction_t::STIR:
				spawnArgs.SetInt( "shuffleTime", gameLocal.time + 4000 );
				spawnArgs.SetInt( "sleepTime", gameLocal.time + 2000 );
				break;
			case jk2::sleepAction_t::CHECK_SIGHT:
				spawnArgs.SetInt( "sleepTime", gameLocal.time + 2000 );
				return look && CheckPlayerTeamStealth( );
			case jk2::sleepAction_t::WAIT:
				break;
		}
		return false;
	}
	spawnArgs.SetInt( "lastAlertID", event->id );
	if ( look && event->level == jk2::alertLevel_t::DISCOVERED ) {
		idEntityPtr<idEntity> owner;
		owner.SetSpawnId( event->ownerSpawnId );
		idEntity *entity = owner.GetEntity( );
		if ( !entity || !entity->IsType( idActor::Type ) || !IsAllowedTarget( entity ) || entity->health <= 0 ||
			 entity->fl.notarget || static_cast<idActor *>( entity )->team != AITEAM_MARINE ) {
			return false;
		}
		if ( NoticeEnemy( *static_cast<idActor *>( entity ), TrooperDelay( 500, 2500 ) ) ) {
			if ( event->type == jk2::alertType_t::SOUND ) {
				spawnArgs.SetInt( "roamTime", gameLocal.time + TrooperDelay( 500, 2500 ) );
			}
			return true;
		}
	}
	if ( event->type == jk2::alertType_t::SOUND ||
		 jk2::DirectedLightLevel( event->position ) * 255 >= TrooperDelay( 30, 180 ) ) {
		InvestigateEvent( event->position, static_cast<int>( event->level ) );
		if ( DebugActions( ) ) {
			idEntityPtr<idEntity> owner;
			owner.SetSpawnId( event->ownerSpawnId );
			gameLocal.Printf( "ST_INVESTIGATE t=%d actor=%s owner=%s type=%s level=%d walk=%d enemy=%s\n",
							  gameLocal.time, GetName( ), owner.GetEntity( ) ? owner.GetEntity( )->GetName( ) : "none",
							  event->type == jk2::alertType_t::SOUND ? "sound" : "sight", int( event->level ),
							  int( spawnArgs.GetBool( "investigateWalk" ) ),
							  enemy.ent ? enemy.ent->GetName( ) : "none" );
		}
	}
	return false;
}

bool jkxStormtrooper::GetWatchPoint( idVec3 &point ) {
	if ( jkxNPC::GetWatchPoint( point ) ) {
		return true;
	}
	const int targetId = spawnArgs.GetInt( "suspicionLookTarget" );
	if ( !targetId ) {
		if ( spawnArgs.FindKey( "patrolPitch" ) && CanLookAround( ) ) {
			point = GetEyePosition( ) +
					idAngles( spawnArgs.GetFloat( "patrolPitch" ), move.ideal_yaw, 0 ).ToForward( ) * 256.0f;
			return true;
		}
		return false;
	}
	idEntityPtr<idActor> reference;
	reference.SetSpawnId( targetId );
	const idActor *target = reference.GetEntity( );
	if ( enemy.ent || gameLocal.time >= spawnArgs.GetInt( "enemyLastVisible" ) || !target || target->health <= 0 ||
		 target->IsHidden( ) ) {
		spawnArgs.Delete( "suspicionLookTarget" );
		return false;
	}
	point = target->GetEyePosition( );
	return true;
}

bool jkxStormtrooper::UpdateRunStatus( ) {
	if ( !aifl.scripted && !enemy.ent && spawnArgs.GetBool( "investigateWalk" ) &&
		 spawnArgs.GetInt( "investigateUntil" ) > gameLocal.time ) {
		move.fl.idealRunning = false;
		return move.fl.running;
	}
	return jkxNPC::UpdateRunStatus( );
}

bool jkxStormtrooper::CanLookAround( ) const {
	const char *kind  = spawnArgs.GetString( "npc_class" );
	const char *state = spawnArgs.GetString( "behavior", "bs_default" );
	return !enemy.ent && !aifl.scripted && !aifl.action && !lookTarget && !move.goalEntity && !move.fl.moving &&
		   !cinematic && !gameLocal.inCinematic && !spawnArgs.GetBool( "temporarySearch" ) &&
		   gameLocal.time > spawnArgs.GetInt( "investigateUntil" ) &&
		   gameLocal.time > spawnArgs.GetInt( "enemyLastVisible" ) && idStr::Icmp( kind, "imperial" ) &&
		   idStr::Icmp( kind, "impworker" ) &&
		   ( !idStr::Icmp( state, "bs_default" ) || !idStr::Icmp( state, "bs_patrol" ) ||
			 !idStr::Icmp( state, "bs_stand_guard" ) || !idStr::Icmp( state, "bs_stand_and_shoot" ) ||
			 !idStr::Icmp( state, "bs_hunt_and_kill" ) );
}

void jkxStormtrooper::UpdatePatrolLook( ) {
	if ( !CanLookAround( ) ) {
		spawnArgs.Delete( "patrolPitch" );
		return;
	}
	if ( gameLocal.time < spawnArgs.GetInt( "patrolLookTime" ) ) {
		return;
	}
	spawnArgs.SetInt( "patrolLookTime", gameLocal.time + 100 );
	// NPC_BSST_Patrol rolls yaw and pitch independently, in this order.
	if ( !jk2::RandomInteger( gameLocal.random, 31 ) ) {
		const int offset = jk2::RandomInteger( gameLocal.random, 181 ) - 90;
		TurnToward( move.current_yaw + offset );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "ST_PATROL_LOOK actor=%s yawOffset=%d\n", GetName( ), offset );
		}
	}
	if ( !jk2::RandomInteger( gameLocal.random, 31 ) ) {
		const int pitch = jk2::RandomInteger( gameLocal.random, 41 ) - 20;
		spawnArgs.SetInt( "patrolPitch", pitch );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "ST_PATROL_LOOK actor=%s pitch=%d\n", GetName( ), pitch );
		}
	}
}

void jkxStormtrooper::UpdateInvestigation( ) {
	const int deadline = spawnArgs.GetInt( "investigateUntil" );
	const int now	   = gameLocal.time;
	if ( !deadline ) {
		UpdatePatrolLook( );
		return;
	}
	if ( deadline < now ) {
		if ( spawnArgs.GetBool( "investigateWalk" ) && move.moveCommand == MOVE_TO_POSITION ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "investigateUntil" );
		spawnArgs.Delete( "investigateWalk" );
		PlayCombatVoice( "lost" );
		return;
	}
	const idVec3 goal = spawnArgs.GetVector( "investigateGoal" );
	if ( spawnArgs.GetBool( "investigateWalk" ) ) {
		const bool following =
			move.moveCommand == MOVE_TO_POSITION && move.fl.moving && move.moveDest.Compare( goal, 0.01f );
		if ( ( goal - physicsObj.GetOrigin( ) ).LengthSqr( ) > Square( 32.0f ) &&
			 ( following || MoveTo( goal, 16 ) ) ) {
			spawnArgs.SetInt( "pauseTime", now );
			spawnArgs.SetInt( "investigateUntil", now + spawnArgs.GetInt( "investigateCount" ) * 5000 );
			return;
		}
		spawnArgs.Delete( "investigateWalk" );
	}
	const int	start	 = spawnArgs.GetInt( "pauseTime" );
	const float progress = float( now - start ) / Max( 1, deadline - start );
	if ( progress < 0.25f ) {
		TurnToward( goal );
	} else {
		const float offset = progress < 0.5f ? 0.0f : ( progress < 0.75f ? 45.0f : -45.0f );
		TurnToward( ( goal - physicsObj.GetOrigin( ) ).ToYaw( ) + offset );
	}
}

// ST_Commander defaults to asynchronous group AI. One member receives a
// decision per NPC think, even when several members think in this frame.
// NPC_CheckSurrender is an optional Outcast SP decision. Trapped, disarmed
// actors can also request the same pose from NPC_BSFlee with this disabled.
static idCVar g_AIsurrender( "g_AIsurrender", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
							 "Allow isolated Outcast troopers to surrender" );

static bool SurrenderFOV( const idActor &observer, const idActor &subject, float yaw ) {
	idVec3 eyes;
	idMat3 axis;
	observer.GetViewPos( eyes, axis );
	const idAngles view		= axis.ToAngles( );
	const idVec3   points[] = { subject.GetPhysics( )->GetAbsBounds( ).GetCenter( ), subject.GetEyePosition( ),
								subject.GetPhysics( )->GetOrigin( ) };
	for ( const idVec3 &point : points ) {
		const idAngles aim = ( point - eyes ).ToAngles( );
		if ( idMath::Fabs( idMath::AngleDelta( aim.yaw, view.yaw ) ) <= yaw &&
			 idMath::Fabs( idMath::AngleDelta( aim.pitch, view.pitch ) ) <= 30.0f ) {
			return true;
		}
	}
	return false;
}

static bool SharesPVS( idEntity &first, idEntity &second ) {
	const pvsHandle_t pvs	 = gameLocal.pvs.SetupCurrentPVS( first.GetPVSAreas( ), first.GetNumPVSAreas( ) );
	const bool		  shared = gameLocal.pvs.InCurrentPVS( pvs, second.GetPVSAreas( ), second.GetNumPVSAreas( ) );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return shared;
}

bool jkxStormtrooper::CheckSurrender( ) {
	if ( !g_AIsurrender.GetBool( ) || aifl.action || !physicsObj.HasGroundContacts( ) ||
		 spawnArgs.GetInt( "navgoal_riding_goal" ) || !enemy.ent || !enemy.ent->IsType( idActor::Type ) ||
		 jk2::CurrentSquadSize( *this ) != 1 ||
		 jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return false;
	}
	idActor	  &other	   = *static_cast<idActor *>( enemy.ent.GetEntity( ) );
	idPlayer  *player	   = gameLocal.GetLocalPlayer( );
	const bool playerEnemy = &other == player;
	if ( !player ||
		 ( playerEnemy ? player->spawnArgs.GetInt( "opponentSpawnId" ) != gameLocal.GetSpawnId( this )
					   : ( !other.IsType( idAI::Type ) || static_cast<idAI &>( other ).GetEnemy( ) != this ) ) ) {
		return false;
	}
	const jk2::weapon_t threat = jkxWeaponFire::Equipped( other );
	if ( threat == jk2::weapon_t::WP_NONE || other.health <= 20 ||
		 other.GetPainDebounceTime( ) >= gameLocal.time - 3000 ||
		 other.spawnArgs.GetInt( "saberDefenseDebounce" ) >= gameLocal.time - 1000 ) {
		return false;
	}
	const bool			targeted = UnderPlayerCrosshair( *player );
	const jk2::weapon_t weapon	 = jkxWeaponFire::Equipped( *this );
	// NPC.cpp dispatches grenadiers and scoped disruptor users before surrender.
	if ( weapon == jk2::weapon_t::WP_THERMAL ||
		 ( weapon == jk2::weapon_t::WP_DISRUPTOR && UsesAlternateFire( "disruptor" ) ) ) {
		return false;
	}
	const float playerDistance = ( physicsObj.GetOrigin( ) - player->GetPhysics( )->GetOrigin( ) ).LengthSqr( );
	const bool	playerInPVS	   = SharesPVS( *this, *player );
	if ( !jk2::CanYieldWeapon( weapon, health, spawnArgs.GetInt( "health" ),
							   targeted && GetPainDebounceTime( ) > gameLocal.time, SurrenderFOV( *this, *player, 60 ),
							   playerDistance, playerInPVS ) ) {
		return false;
	}
	const float distance = ( physicsObj.GetOrigin( ) - other.GetPhysics( )->GetOrigin( ) ).LengthSqr( );
	return jk2::SurrenderToOpponent( 1, weapon != jk2::weapon_t::WP_NONE, playerEnemy, jkx::HasActiveSaber( other ),
									 jk2::CurrentSquadSize( other ), targeted, threat == jk2::weapon_t::WP_SABER,
									 SurrenderFOV( other, *this, playerEnemy ? 60.0f : 30.0f ), distance,
									 playerEnemy ? playerInPVS : SharesPVS( *this, other ) ) &&
		   Surrender( );
}

// The SDK schedules this state after wake-up and after releasing an ICARUS
// action. Scripted navigation has its own state and retains its move goal.
stateResult_t jkxStormtrooper::State_Trooper( const stateParms_t &parms ) {
	if ( team != AITEAM_STROGG || leader || aifl.scripted ) {
		return State_DefaultCombat( parms );
	}
	if ( !parms.stage ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		return SRESULT_STAGE( 1 );
	}
	if ( !enemy.ent || enemy.ent->health <= 0 ) {
		if ( enemy.ent ) {
			ClearEnemy( );
		}
		CheckForEnemy( true );
		if ( !enemy.ent ) {
			UpdateInvestigation( );
			UpdateAction( );
			return SRESULT_WAIT;
		}
	}
	if ( CheckSurrender( ) || UpdateWeaponGoal( ) ) {
		return SRESULT_WAIT;
	}
	if ( spawnArgs.GetBool( "weapon_none" ) && !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_hunt_and_kill" ) ) {
		TurnToward( enemy.lastKnownPosition );
	} else if ( spawnArgs.GetBool( "weapon_none" ) && !spawnArgs.GetInt( "navgoal_riding_goal" ) ) {
		const int surrenderTime = spawnArgs.GetInt( "surrenderTime" );
		if ( surrenderTime > gameLocal.time ) {
			TurnToward( enemy.lastKnownPosition );
			return SRESULT_WAIT;
		}
		if ( gameLocal.time >= spawnArgs.GetInt( "flee" ) ) {
			if ( ActivateBehaviorSlot( "fleescript" ) ) {
				return SRESULT_WAIT;
			}
			ReleaseCombatPoint( );
			if ( !MoveToRetreatPoint( ) ) {
				spawnArgs.SetVector( "investigateGoal", enemy.ent->GetPhysics( )->GetOrigin( ) );
				spawnArgs.SetVector( "fleeGoal", enemy.ent->GetPhysics( )->GetOrigin( ) );
				spawnArgs.Delete( "fleeGoalEntity" );
				spawnArgs.SetBool( "fleeOnWaypoints", true );
			} else {
				spawnArgs.Delete( "fleeOnWaypoints" );
			}
			spawnArgs.SetInt( "attackDelay", gameLocal.time + TrooperDelay( 500, 2500 ) );
			spawnArgs.SetInt( "flee", gameLocal.time + TrooperDelay( 5000, 10000 ) );
			spawnArgs.SetInt( "panic", gameLocal.time + TrooperDelay( 1000, 4000 ) );
			spawnArgs.SetInt( "duck", gameLocal.time );
			spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::RETREAT ) );
		}
		if ( spawnArgs.GetBool( "fleeOnWaypoints" ) ) {
			UpdateFleeOrder( );
			return SRESULT_WAIT;
		}
	} else {
		UpdateInfantryCombat( );
		return SRESULT_WAIT;
	}
	UpdateAction( );
	return SRESULT_WAIT;
}
