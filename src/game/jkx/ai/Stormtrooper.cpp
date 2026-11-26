#include "../../Game_local.h"
#include "../../ai/AI_Manager.h"
#include "Stormtrooper.h"
#include "StormtrooperTactics.h"
#include "AlertEvents.h"
#include "SightGrid.h"
#include "../OutcastRandom.h"
#include "../weapon/SaberBlade.h"
#include "../weapon/WeaponFire.h"

CLASS_DECLARATION( jkxNPC, jkxStormtrooper )
END_CLASS

CLASS_STATES_DECLARATION( jkxStormtrooper )
STATE( "State_Combat", jkxStormtrooper::State_Trooper )
END_CLASS_STATES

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
	idEntity *target = GetEnemy( );
	if ( target == NULL || target->health <= 0 || !enemy.fl.visible || spawnArgs.GetBool( "weapon_none" ) ||
		 spawnArgs.GetBool( "no_ranged_fire" ) || target->spawnArgs.GetBool( "no_npc_shots" ) ||
		 gameLocal.time < spawnArgs.GetInt( "attackDelay" ) ) {
		return false;
	}
	idVec3		direction = target->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
	const float distance  = direction.Normalize( );
	const float dot		  = direction * viewAxis[ 0 ];
	if ( !jk2::InTrooperFiringCone( distance * distance, dot ) ) {
		return false;
	}
	idVec3		muzzle;
	idMat3		axis;
	const char *attackName =
		spawnArgs.GetString( "weapon_attack", spawnArgs.FindKey( "def_attack_bryar" ) ? "bryar" : "e11" );
	if ( !GetAttachedMuzzle( attackName, muzzle, axis ) ) {
		muzzle = GetEyePosition( );
	}
	if ( !target->IsType( idActor::Type ) ) {
		return jkxNPC::CheckAction_RangedAttack( action, animNum );
	}
	return HasRifleShot( *static_cast<idActor *>( target ), muzzle );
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
	const jk2::notice_t notice = jk2::RateTrooperSight( distance / range, 1 - yaw / hfov, 1 - pitch / vfov, light,
														target.GetPhysics( )->GetLinearVelocity( ).Length( ) / 250.0f,
														0, visibilityLoss, target.IsCrouching( ) );
	if ( notice == jk2::notice_t::REALIZED ) {
		return NoticeEnemy( target, TrooperDelay( 500, 2500 ) );
	}
	if ( notice == jk2::notice_t::CAUTIOUS && !spawnArgs.GetBool( "ignore_alerts" ) ) {
		const int deadline = spawnArgs.GetInt( "enemyLastVisible" );
		if ( gameLocal.time >= deadline ) {
			spawnArgs.SetInt( "enemyLastVisible", gameLocal.time + TrooperDelay( 4500, 8500 ) );
			lookTarget = &target;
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

void jkxStormtrooper::InvestigateEvent( const idVec3 &position, int level ) {
	const bool searching = spawnArgs.GetInt( "investigateUntil" ) > gameLocal.time;
	const int  count	 = Min( 4, spawnArgs.GetInt( "investigateCount" ) + ( searching ? 2 : 1 ) );
	const bool walk		 = level > int( jk2::alertLevel_t::MINOR ) && count > 1 && RangedChaseEnabled( );
	spawnArgs.SetInt( "investigateCount", count );
	spawnArgs.SetVector( "investigateGoal", position );
	spawnArgs.SetInt( "pauseTime", gameLocal.time );
	const int duration =
		level >= int( jk2::alertLevel_t::DANGER ) ? TrooperDelay( 500, 2500 ) : count * ( walk ? 5000 : 1000 );
	spawnArgs.SetInt( "investigateUntil", gameLocal.time + duration );
	spawnArgs.SetBool( "investigateWalk", walk );
	PlayCombatVoice( "suspicious" );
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
	if ( !sleeping && look ) {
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
	}
	if ( !sleeping && spawnArgs.GetBool( "ignore_alerts" ) ) {
		return false;
	}
	const jk2::alertEvent_t *event = jk2::CheckAlertEvents( *this, spawnArgs.GetInt( "lastAlertID", "-1" ), sleeping );
	if ( event == NULL ) {
		return false;
	}
	spawnArgs.SetInt( "lastAlertID", event->id );
	if ( sleeping ) {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		return look && event->level == jk2::alertLevel_t::DISCOVERED && player && player->health > 0 &&
			   SetEnemy( player );
	}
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
	}
	return false;
}

bool jkxStormtrooper::UpdateRunStatus( ) {
	if ( !aifl.scripted && !enemy.ent && spawnArgs.GetBool( "investigateWalk" ) &&
		 spawnArgs.GetInt( "investigateUntil" ) > gameLocal.time ) {
		move.fl.idealRunning = false;
		return move.fl.running;
	}
	return jkxNPC::UpdateRunStatus( );
}

void jkxStormtrooper::UpdateInvestigation( ) {
	const int deadline = spawnArgs.GetInt( "investigateUntil" );
	const int now	   = gameLocal.time;
	if ( !deadline ) {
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

// The SDK schedules this state after wake-up and after releasing an ICARUS
// action. Scripted navigation has its own state and retains its move goal.
stateResult_t jkxStormtrooper::State_Trooper( const stateParms_t &parms ) {
	if ( team != AITEAM_STROGG || leader || aifl.scripted ) {
		return idAI::State_Combat( parms );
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
	if ( spawnArgs.GetBool( "weapon_none" ) && !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_hunt_and_kill" ) ) {
		TurnToward( enemy.lastKnownPosition );
	} else if ( spawnArgs.GetBool( "weapon_none" ) && !spawnArgs.GetInt( "navgoal_riding_goal" ) ) {
		if ( gameLocal.time >= spawnArgs.GetInt( "flee" ) ) {
			spawnArgs.SetInt( "attackDelay", gameLocal.time + TrooperDelay( 500, 2500 ) );
			spawnArgs.SetInt( "flee", gameLocal.time + TrooperDelay( 5000, 10000 ) );
			spawnArgs.SetInt( "panic", gameLocal.time + TrooperDelay( 1000, 4000 ) );
			if ( !MoveToHide( ) ) {
				MoveOutOfRange( enemy.ent, 128 );
			}
		}
	} else {
		TurnToward( enemy.lastKnownPosition );
		if ( !RangedChaseEnabled( ) || IsHoldingPosition( ) || gameLocal.time < spawnArgs.GetInt( "stand" ) ) {
			if ( move.fl.moving ) {
				StopMove( MOVE_STATUS_DONE );
			}
		} else if ( spawnArgs.GetBool( "cover_nearest" ) && UpdateCombatPoint( ) ) {
			combat.tacticalCurrent = AITACTICAL_RANGED;
		} else if ( !enemy.fl.visible && move.moveCommand != MOVE_TO_ENEMY ) {
			MoveToEnemy( );
		}
	}
	UpdateAction( );
	return SRESULT_WAIT;
}
