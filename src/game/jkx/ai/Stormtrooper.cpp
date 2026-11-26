#include "../../Game_local.h"
#include "../../ai/AI_Manager.h"
#include "../../../aas/AASFile.h"
#include "Stormtrooper.h"
#include "StormtrooperTactics.h"
#include "SquadTactics.h"
#include "AlertEvents.h"
#include "SightGrid.h"
#include "../OutcastRandom.h"
#include "../weapon/SaberBlade.h"
#include "../weapon/WeaponFire.h"

CLASS_DECLARATION( jkxNPC, jkxStormtrooper )
END_CLASS

CLASS_STATES_DECLARATION( jkxStormtrooper )
STATE( "State_Combat", jkxStormtrooper::State_Trooper )
STATE( "Torso_Idle", jkxStormtrooper::State_PatrolTorso )
STATE( "Legs_Idle", jkxStormtrooper::State_PatrolLegs )
STATE( "Torso_Surrender", jkxStormtrooper::State_Torso_Surrender )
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
	idEntity *target = GetEnemy( );
	if ( target == NULL || target->health <= 0 || spawnArgs.GetBool( "weapon_none" ) ||
		 spawnArgs.GetBool( "no_ranged_fire" ) || target->spawnArgs.GetBool( "no_npc_shots" ) ||
		 gameLocal.time < spawnArgs.GetInt( "attackDelay" ) ) {
		return false;
	}
	idVec3		direction = enemy.lastKnownPosition - physicsObj.GetOrigin( );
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
	idEntity	 *blocker = NULL;
	idVec3		  impact  = vec3_origin;
	const bool clear = enemy.fl.visible && HasRifleShot( *static_cast<idActor *>( target ), muzzle, &blocker, &impact );
	jk2::squad_t *group	  = jk2::CombatSquad( *this );
	if ( clear ) {
		spawnArgs.SetInt( "clearShotEnemy", gameLocal.GetSpawnId( target ) );
		spawnArgs.SetVector( "clearShotPosition", target->GetPhysics( )->GetOrigin( ) );
		if ( group ) {
			group->lastClearShot = gameLocal.time;
		}
	} else if ( group && enemy.fl.visible ) {
		const int				 now	 = gameLocal.time;
		const int				 until	 = Max( spawnArgs.GetInt( "roamTime" ), spawnArgs.GetInt( "stick" ) );
		const bool				 buddy	 = blocker && group->members.FindIndex( gameLocal.GetSpawnId( blocker ) ) >= 0;
		const jk2::blockedShot_t request = jk2::ResolveBlockedShot(
			spawnArgs.GetInt( "duck" ) > now, spawnArgs.GetInt( "stand" ) > now, buddy,
			buddy && blocker->spawnArgs.GetInt( "duck" ) > now, buddy && blocker->spawnArgs.GetInt( "stand" ) > now );
		if ( request == jk2::blockedShot_t::DUCK_SQUADMATE ) {
			blocker->spawnArgs.SetInt( "duck", until );
		} else if ( request == jk2::blockedShot_t::STAND ) {
			spawnArgs.SetInt( "stand", until );
		} else {
			spawnArgs.Delete( "roamTime" );
			spawnArgs.Delete( "stick" );
			spawnArgs.Delete( "duck" );
		}
	}
	if ( clear || !group ||
		 ( blocker && blocker->IsType( idActor::Type ) && static_cast<idActor *>( blocker )->team == team ) ) {
		return clear;
	}
	return RequestCoverFire( *group, muzzle, attackName, impact );
}

// ST_CheckFireState permits a stationary trooper to cover a moving squadmate.
bool jkxStormtrooper::RequestCoverFire( const jk2::squad_t &group, const idVec3 &muzzle, const char *attackName,
										idVec3 impact ) {
	const int state		 = spawnArgs.GetInt( "squadState" );
	const int retreat	 = static_cast<int>( jk2::squadState_t::RETREAT );
	const int transition = static_cast<int>( jk2::squadState_t::TRANSITION );
	const int scout		 = static_cast<int>( jk2::squadState_t::SCOUT );
	const int lastSeen	 = Max( enemy.lastVisibleTime, spawnArgs.GetInt( "enemyInPVSTime" ) );
	if ( state == retreat || state == transition || state == scout || physicsObj.GetLinearVelocity( ) != vec3_origin ||
		 !( group.stateCounts[ retreat ] || group.stateCounts[ transition ] || group.stateCounts[ scout ] ) ||
		 spawnArgs.GetInt( "clearShotEnemy" ) != gameLocal.GetSpawnId( enemy.ent.GetEntity( ) ) ||
		 !jk2::CoverFireRecent( gameLocal.time, lastSeen, group.lastSeen ) ||
		 jk2::RandomInteger( gameLocal.random, 11 ) ) {
		return false;
	}
	const idVec3 point = spawnArgs.GetVector( "clearShotPosition" );
	if ( !enemy.fl.visible ) {
		trace_t trace;
		gameLocal.TracePoint( this, trace, muzzle, muzzle + viewAxis[ 0 ] * 8192.0f, MASK_SHOT_BOUNDINGBOX, this );
		idEntity *hit = gameLocal.GetTraceEntity( trace );
		if ( hit && hit->IsType( idActor::Type ) && static_cast<idActor *>( hit )->team == team ) {
			return false;
		}
		impact = trace.endpos;
	}
	const int age = gameLocal.time - Min( lastSeen, group.lastSeen );
	if ( !jk2::CoverFireImpact( jkxWeaponFire::FromAttack( attackName ),
								spawnArgs.GetBool( va( "attack_%s_altfire", attackName ) ), age,
								( impact - muzzle ).LengthSqr( ), ( impact - point ).LengthSqr( ) ) ) {
		return false;
	}
	spawnArgs.SetVector( "coverFirePoint", point );
	spawnArgs.SetInt( "coverFireSightTime", gameLocal.time - age );
	spawnArgs.SetInt( "coverFireEnemy", gameLocal.GetSpawnId( enemy.ent.GetEntity( ) ) );
	TurnToward( point );
	return true;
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
		jk2::CheckAlertEvents( *this, sleeping ? -1 : spawnArgs.GetInt( "lastAlertID", "-1" ), sleeping );
	if ( event == NULL ) {
		return false;
	}
	if ( sleeping ) {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( look && event->level == jk2::alertLevel_t::DISCOVERED && player && player->health > 0 ) {
			return SetEnemy( player );
		}
		// Outcast stirs on the first noise and checks sight only during the shuffle window.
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
		   !cinematic && !gameLocal.inCinematic && !spawnArgs.GetInt( "searchHomeArea" ) &&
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
void jkxStormtrooper::CommandSquad( jk2::squad_t &group ) {
	if ( enemy.fl.visible ) {
		group.lastSeen	   = gameLocal.time;
		group.lastPosition = enemy.lastKnownPosition;
		spawnArgs.Delete( "enemyInPVSTime" );
	} else {
		// NPC_BSST_Attack refreshes personal sight time in PVS. The group still
		// needs actual sight, and the last clear firing point stays where it was.
		const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( GetPVSAreas( ), GetNumPVSAreas( ) );
		if ( gameLocal.pvs.InCurrentPVS( pvs, enemy.ent->GetPVSAreas( ), enemy.ent->GetNumPVSAreas( ) ) ) {
			spawnArgs.SetInt( "enemyInPVSTime", gameLocal.time );
		}
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
	if ( DebugActions( ) && gameLocal.time >= spawnArgs.GetInt( "squadReportTime" ) ) {
		idEntityPtr<idEntity> commander;
		commander.SetSpawnId( group.commander );
		gameLocal.Printf( "ST_SQUAD t=%d actor=%s enemy=%s visible=%d commander=%s rank=%d members=%d morale=%d "
						  "goal=%s state=%d point=%d lastSeen=%d clearShot=%d\n",
						  gameLocal.time, GetName( ), enemy.ent->GetName( ), int( enemy.fl.visible ),
						  commander.GetEntity( ) ? commander.GetEntity( )->GetName( ) : "none",
						  spawnArgs.GetInt( "rank" ), group.members.Num( ), group.morale,
						  move.goalEntity.GetEntity( ) ? move.goalEntity.GetEntity( )->GetName( ) : "none",
						  spawnArgs.GetInt( "squadState" ), spawnArgs.GetInt( "cp_point" ), group.lastSeen,
						  group.lastClearShot );
		spawnArgs.SetInt( "squadReportTime", gameLocal.time + 1000 );
	}
	if ( gameLocal.time < group.nextDecision ) {
		return;
	}
	group.nextDecision = gameLocal.time + 100;
	if ( jk2::SquadEnemyContact( gameLocal.time, group.lastSeen ) == jk2::enemyContact_t::DISSOLVE ) {
		const idVec3 enemyPosition = enemy.ent->GetPhysics( )->GetOrigin( );
		for ( int i = 0; i < group.members.Num( ); ++i ) {
			idEntityPtr<idEntity> reference;
			reference.SetSpawnId( group.members[ i ] );
			idEntity *member = reference.GetEntity( );
			if ( member && member->IsType( jkxStormtrooper::Type ) ) {
				static_cast<jkxStormtrooper *>( member )->StartLostEnemySearch( enemyPosition, DebugActions( ) );
			}
		}
		group.members.Clear( );
		group.target = 0;
		return;
	}
	group.activeMember = ( group.activeMember + 1 ) % group.members.Num( );
	idEntityPtr<idEntity> reference;
	reference.SetSpawnId( group.members[ group.activeMember ] );
	idEntity *member = reference.GetEntity( );
	if ( member && member->IsType( jkxStormtrooper::Type ) ) {
		static_cast<jkxStormtrooper *>( member )->AssignManeuver( group );
	}
}

// ST_Commander transfers eligible members into NPC_BSSearch at the enemy's
// reachable waypoint, or their own. Native navigation supplies the graph here.
void jkxStormtrooper::StartLostEnemySearch( const idVec3 &enemyPosition, bool traceGroup ) {
	if ( health <= 0 || aifl.scripted || leader || IsHoldingPosition( ) || !RangedChaseEnabled( ) ) {
		return;
	}
	ReleaseCombatPoint( );
	ClearEnemy( );
	StopMove( MOVE_STATUS_DONE );
	spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::IDLE ) );
	const idVec3 origin	 = physicsObj.GetOrigin( );
	const int	 ownArea = aas ? PointReachableAreaNum( origin ) : 0;
	if ( !ownArea ) {
		spawnArgs.Delete( "searchHomeArea" );
		spawnArgs.Delete( "searchGoalArea" );
		spawnArgs.Delete( "searchLookUntil" );
		if ( traceGroup || DebugActions( ) ) {
			gameLocal.Printf( "ST_SEARCH t=%d actor=%s home=0 ownArea=0 fallback=default\n", gameLocal.time,
							  GetName( ) );
		}
		return;
	}
	const int targetArea = PointReachableAreaNum( enemyPosition );
	aasPath_t path;
	const int home = targetArea && PathToGoal( path, ownArea, origin, targetArea, aas->AreaCenter( targetArea ) )
						 ? targetArea
						 : ownArea;
	spawnArgs.SetInt( "searchHomeArea", home );
	spawnArgs.SetInt( "searchGoalArea", home );
	spawnArgs.Delete( "searchLookUntil" );
	if ( traceGroup || DebugActions( ) ) {
		gameLocal.Printf( "ST_SEARCH t=%d actor=%s home=%d enemyArea=%d ownArea=%d\n", gameLocal.time, GetName( ), home,
						  targetArea, ownArea );
	}
}

void jkxStormtrooper::UpdateLostEnemySearch( ) {
	const int home	= spawnArgs.GetInt( "searchHomeArea" );
	const int goal	= spawnArgs.GetInt( "searchGoalArea" );
	const int until = spawnArgs.GetInt( "searchLookUntil" );
	if ( !aas || !home || !goal ) {
		return;
	}
	const idVec3 destination = aas->AreaCenter( goal );
	if ( !until ) {
		idVec3 delta = destination - physicsObj.GetOrigin( );
		if ( delta.z < 24.0f ) {
			delta.z = 0.0f;
		}
		if ( delta.LengthSqr( ) < Square( 32.0f ) ) {
			StopMove( MOVE_STATUS_DONE );
			spawnArgs.SetInt( "searchLookUntil", gameLocal.time + TrooperDelay( 3000, 10000 ) );
		} else if ( !move.fl.moving || move.moveCommand != MOVE_TO_POSITION || move.toAreaNum != goal ) {
			if ( !MoveTo( destination, 32.0f ) ) {
				spawnArgs.Delete( "searchHomeArea" );
			}
		}
		return;
	}
	if ( until > gameLocal.time ) {
		return;
	}
	int next = home;
	if ( goal == home ) {
		idList<int> branches;
		for ( const idReachability *edge = aas->GetFile( )->GetArea( home ).reach; edge; edge = edge->next ) {
			if ( !( edge->travelType & ~move.travelFlags ) ) {
				branches.AddUnique( edge->toAreaNum );
			}
		}
		if ( branches.Num( ) ) {
			next = branches[ jk2::RandomInteger( gameLocal.random, branches.Num( ) ) ];
		}
	}
	spawnArgs.SetInt( "searchGoalArea", next );
	spawnArgs.Delete( "searchLookUntil" );
}

bool jkxStormtrooper::TransferMoveGoal( jk2::squad_t &group ) {
	idEntity *blocker = move.obstacle.GetEntity( );
	if ( !move.fl.blocked || !blocker || !blocker->IsType( jkxStormtrooper::Type ) ||
		 group.members.FindIndex( gameLocal.GetSpawnId( blocker ) ) < 0 ) {
		return false;
	}
	jkxStormtrooper *other = static_cast<jkxStormtrooper *>( blocker );
	if ( other->aifl.scripted || other->health <= 0 || other->leader || other->enemy.ent != enemy.ent ||
		 other->IsHoldingPosition( ) || !other->RangedChaseEnabled( ) || other->spawnArgs.GetBool( "weapon_none" ) ) {
		return false;
	}
	idEntityPtr<idEntity> reference;
	reference.SetSpawnId( spawnArgs.GetInt( "cp_point" ) );
	idEntity *point = reference.GetEntity( );
	if ( point ) {
		if ( point->spawnArgs.GetInt( "cp_occupant" ) != gameLocal.GetSpawnId( this ) ) {
			return false;
		}
		idVec3 destination;
		if ( !other->CombatPointDestination( *point, destination ) ) {
			return false;
		}
		const int area = other->PointReachableAreaNum( destination );
		if ( !area || !other->StartMove( MOVE_TO_POSITION, destination, area, point, NULL, 12 ) ) {
			return false;
		}
		other->ReleaseCombatPoint( );
		ReleaseCombatPoint( );
		point->spawnArgs.SetInt( "cp_occupant", gameLocal.GetSpawnId( other ) );
		other->spawnArgs.SetInt( "cp_point", gameLocal.GetSpawnId( point ) );
		other->spawnArgs.SetInt( "cp_enemy", gameLocal.GetSpawnId( enemy.ent ) );
		other->spawnArgs.SetInt( "cp_retry", gameLocal.time + 500 );
	} else if ( move.moveCommand == MOVE_TO_POSITION && other->MoveTo( move.moveDest, move.range ) ) {
		other->ReleaseCombatPoint( );
	} else {
		return false;
	}
	other->spawnArgs.SetInt( "squadState", spawnArgs.GetInt( "squadState" ) );
	const char *const timers[] = { "attackDelay", "duck", "stick", "scoutTime", "roamTime", "stand" };
	for ( const char *timer : timers ) {
		other->spawnArgs.SetInt( timer, spawnArgs.GetInt( timer ) );
		spawnArgs.Delete( timer );
	}
	spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::STAND_AND_SHOOT ) );
	spawnArgs.SetInt( "stand", gameLocal.time + TrooperDelay( 1000, 3000 ) );
	StopMove( MOVE_STATUS_DONE );
	return true;
}

// A reservation stays valid while occupied by this living actor and reachable.
// Other members cannot take it unless its owner dies, leaves, or transfers it.
bool jkxStormtrooper::EvaluateCombatPoint( idEntity &point, const idEntity &target, int &cost ) {
	if ( !spawnArgs.FindKey( "squadPointFlags" ) ) {
		return idAI::EvaluateCombatPoint( point, target, cost );
	}
	idVec3 destination;
	int	   area;
	return RouteToFreePoint( point, destination, area, cost );
}

bool jkxStormtrooper::RouteToFreePoint( idEntity &point, idVec3 &destination, int &area, int &cost ) {
	idEntityPtr<idEntity> occupant;
	occupant.SetSpawnId( point.spawnArgs.GetInt( "cp_occupant" ) );
	if ( occupant.GetEntity( ) && occupant.GetEntity( ) != this && occupant.GetEntity( )->health > 0 &&
		 !occupant.GetEntity( )->IsHidden( ) ) {
		return false;
	}
	if ( !aas || !CombatPointDestination( point, destination ) ) {
		return false;
	}
	const idVec3	origin = physicsObj.GetOrigin( );
	const int		from   = PointReachableAreaNum( origin );
	area				   = PointReachableAreaNum( destination );
	idReachability *reach  = NULL;
	return from && area && aas->RouteToGoalArea( from, origin, area, move.travelFlags, cost, &reach );
}

// NPC_StartFlee searches for routed cover outside the threat's PVS first.
// The remaining three searches drop PVS, minimum displacement, then cover.
bool jkxStormtrooper::MoveToRetreatPoint( ) {
	const idVec3	  threat = enemy.ent->GetPhysics( )->GetOrigin( );
	const pvsHandle_t pvs	 = gameLocal.pvs.SetupCurrentPVS( threat );
	idEntity		 *best	 = NULL;
	idVec3			  bestDestination;
	int				  bestArea	   = 0;
	int				  bestPass	   = 4;
	float			  bestDistance = 0.0f;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( !point->spawnArgs.GetBool( "combat_point" ) || ( point->spawnArgs.GetInt( "spawnflags" ) & 8 ) ) {
			continue;
		}
		const idVec3 origin	  = point->GetPhysics( )->GetOrigin( );
		const float	 distance = ( origin - threat ).LengthSqr( );
		if ( distance >= Square( 2048.0f ) ) {
			continue;
		}
		trace_t trace;
		gameLocal.TracePoint( this, trace, origin, threat, MASK_OPAQUE, this );
		const bool cover	 = trace.fraction < 1.0f && gameLocal.GetTraceEntity( trace ) != enemy.ent;
		const bool displaced = ( origin - physicsObj.GetOrigin( ) ).LengthSqr( ) >= Square( 128.0f );
		const int pass = jk2::RetreatPointPass( distance, cover, displaced, gameLocal.pvs.InCurrentPVS( pvs, origin ) );
		if ( pass == 4 || pass > bestPass || ( pass == bestPass && distance >= bestDistance ) ) {
			continue;
		}
		idVec3 destination;
		int	   area;
		int	   cost;
		if ( RouteToFreePoint( *point, destination, area, cost ) ) {
			best			= point;
			bestDestination = destination;
			bestArea		= area;
			bestPass		= pass;
			bestDistance	= distance;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( !best || !StartMove( MOVE_TO_POSITION, bestDestination, bestArea, best, NULL, 8 ) ) {
		return false;
	}
	best->spawnArgs.SetInt( "cp_occupant", gameLocal.GetSpawnId( this ) );
	spawnArgs.SetInt( "cp_point", gameLocal.GetSpawnId( best ) );
	spawnArgs.SetInt( "cp_enemy", gameLocal.GetSpawnId( enemy.ent ) );
	return true;
}

idEntity *jkxStormtrooper::FindCombatPoint( const idEntity &target, int &cost ) {
	using namespace jk2;
	if ( !spawnArgs.FindKey( "squadPointFlags" ) ) {
		return idAI::FindCombatPoint( target, cost );
	}
	const idVec3 enemyPosition = target.GetPhysics( )->GetOrigin( );
	const idVec3 origin		   = physicsObj.GetOrigin( );
	const idVec3 away		   = origin - enemyPosition;
	const float	 range		   = away.LengthSqr( );
	int			 bestPass	   = idMath::INT_MAX;
	float		 bestScore	   = 0;
	idEntity	*best		   = NULL;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( !point->spawnArgs.GetBool( "combat_point" ) ) {
			continue;
		}
		const idVec3 position = point->GetPhysics( )->GetOrigin( );
		const idVec3 offset	  = position - enemyPosition;
		const float	 distance = offset.LengthSqr( );
		const int	 marker	  = point->spawnArgs.GetInt( "spawnflags" );
		if ( distance >= Square( 512.0f ) || ( marker & 8 ) ) {
			continue;
		}
		int routeCost = 0;
		if ( !EvaluateCombatPoint( *point, target, routeCost ) ) {
			continue;
		}
		trace_t sight;
		gameLocal.TracePoint( this, sight, position, enemyPosition, MASK_OPAQUE, this );
		const bool cover		  = sight.fraction < 1.0f && gameLocal.GetTraceEntity( sight ) != &target;
		const bool clear		  = CanSeeFrom( position, &target, false );
		idVec3	   flank		  = offset;
		idVec3	   enemyDirection = away;
		idVec3	   pointDirection = origin - position;
		flank.Normalize( );
		enemyDirection.Normalize( );
		pointDirection.Normalize( );
		int rejected = 0;
		if ( !cover ) {
			rejected |= CP_COVER;
		}
		if ( !clear ) {
			rejected |= CP_CLEAR;
		}
		if ( marker & 1 ) {
			rejected |= CP_DUCK;
		}
		if ( marker & 2 ) {
			rejected |= CP_FLEE;
		}
		if ( distance > range ) {
			rejected |= CP_APPROACH_ENEMY;
		}
		if ( distance < range ) {
			rejected |= CP_RETREAT;
		}
		if ( flank * enemyDirection >= 0.4f ) {
			rejected |= CP_FLANK;
		}
		if ( ( position - origin ).LengthSqr( ) < Square( 128.0f ) ) {
			rejected |= CP_AVOID;
		}
		if ( pointDirection * enemyDirection >= 0.75f || distance < Square( 256.0f ) ) {
			rejected |= CP_AVOID_ENEMY;
		}
		int flags = spawnArgs.GetInt( "squadPointFlags" );
		int pass  = 0;
		while ( flags & rejected ) {
			flags = RelaxPointFlags( flags );
			++pass;
		}
		const float score = flags & CP_NEAREST ? float( routeCost ) : distance;
		if ( pass < bestPass || ( pass == bestPass && score < bestScore ) ) {
			best	  = point;
			bestScore = score;
			bestPass  = pass;
			cost	  = routeCost;
		}
	}
	return best;
}

void jkxStormtrooper::AssignManeuver( jk2::squad_t &group ) {
	if ( !enemy.ent || health <= 0 || aifl.scripted || leader || IsHoldingPosition( ) || !RangedChaseEnabled( ) ||
		 spawnArgs.GetBool( "weapon_none" ) || gameLocal.time < spawnArgs.GetInt( "flee" ) ) {
		return;
	}
	if ( TransferMoveGoal( group ) ) {
		return;
	}
	const bool duck = spawnArgs.GetInt( "duck" ) > gameLocal.time && spawnArgs.GetInt( "stand" ) <= gameLocal.time;
	if ( duck && !move.fl.moving && !move.fl.crouching ) {
		SetCombatPointCrouch( true );
		spawnArgs.SetBool( "squadDuck", true );
	} else if ( !duck && spawnArgs.GetBool( "squadDuck" ) ) {
		spawnArgs.Delete( "squadDuck" );
		if ( !spawnArgs.GetBool( "cp_crouched" ) ) {
			SetCombatPointCrouch( false );
		}
	}
	bool retreat  = false;
	int	 hitFlags = jk2::CP_ANY;
	if ( spawnArgs.GetBool( "underFire" ) ) {
		spawnArgs.Delete( "underFire" );
		if ( spawnArgs.GetInt( "squadState" ) != static_cast<int>( jk2::squadState_t::RETREAT ) ) {
			idEntityPtr<idEntity> commander;
			commander.SetSpawnId( group.commander );
			const int		  rank = commander.GetEntity( ) ? commander.GetEntity( )->spawnArgs.GetInt( "rank" ) : 0;
			const pvsHandle_t pvs  = gameLocal.pvs.SetupCurrentPVS( GetPVSAreas( ), GetNumPVSAreas( ) );
			const bool		  inPVS =
				gameLocal.pvs.InCurrentPVS( pvs, enemy.ent->GetPVSAreas( ), enemy.ent->GetNumPVSAreas( ) );
			gameLocal.pvs.FreeCurrentPVS( pvs );
			if ( !inPVS && health > 10 && gameLocal.time >= spawnArgs.GetInt( "roamTime" ) &&
				 gameLocal.time >= spawnArgs.GetInt( "hideTime" ) ) {
				hitFlags = jk2::CP_CLEAR | jk2::CP_COVER;
			} else {
				const float distance =
					( enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( );
				hitFlags =
					jk2::UnderFirePointFlags( jkxWeaponFire::Equipped( *enemy.ent ), distance, health, rank, retreat );
			}
		}
	}
	// ST_Commander has a stationary member cover a runner once at its assigned point.
	const bool runner = group.stateCounts[ static_cast<int>( jk2::squadState_t::SCOUT ) ] ||
						group.stateCounts[ static_cast<int>( jk2::squadState_t::TRANSITION ) ] ||
						group.stateCounts[ static_cast<int>( jk2::squadState_t::RETREAT ) ];
	if ( !hitFlags && runner && !move.fl.moving ) {
		idEntityPtr<idEntity> point;
		if ( point.SetSpawnId( spawnArgs.GetInt( "cp_point" ) ) && point.GetEntity( ) &&
			 ( physicsObj.GetOrigin( ) - point.GetEntity( )->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) <=
				 Square( 64.0f ) ) {
			spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::STAND_AND_SHOOT ) );
			spawnArgs.Delete( "duck" );
			spawnArgs.Delete( "attackDelay" );
			return;
		}
	}
	if ( !hitFlags && jk2::SquadEnemyContact( gameLocal.time, group.lastSeen ) == jk2::enemyContact_t::SCOUT ) {
		ReleaseCombatPoint( );
		if ( move.moveCommand != MOVE_TO_POSITION || !move.moveDest.Compare( group.lastPosition, 0.01f ) ) {
			if ( MoveTo( group.lastPosition, 16 ) ) {
				spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::SCOUT ) );
			}
		}
		return;
	}
	if ( !hitFlags && group.lastClearShot < gameLocal.time - 5000 && !spawnArgs.GetInt( "cp_point" ) &&
		 ( gameLocal.time < spawnArgs.GetInt( "roamTime" ) ||
		   jk2::RandomInteger( gameLocal.random, group.members.Num( ) + 1 ) ) ) {
		return;
	}
	if ( hitFlags ) {
		ReleaseCombatPoint( );
	}
	if ( !spawnArgs.GetInt( "cp_point" ) && gameLocal.time >= spawnArgs.GetInt( "cp_retry" ) ) {
		const bool officer = group.commander == gameLocal.GetSpawnId( this ) &&
							 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "imperial" );
		int flags =
			hitFlags ? hitFlags : jk2::SquadPointFlags( officer, group.morale, group.members.Num( ), gameLocal.random );
		if ( spawnArgs.GetBool( "cover_nearest" ) ) {
			flags &= ~( jk2::CP_FLANK | jk2::CP_APPROACH_ENEMY | jk2::CP_CLOSEST );
			flags |= jk2::CP_NEAREST;
		}
		if ( jkx::HasActiveSaber( *enemy.ent ) ) {
			flags |= jk2::CP_AVOID_ENEMY;
		}
		spawnArgs.SetInt( "squadPointFlags", flags );
	}
	if ( UpdateCombatPoint( true ) ) {
		jk2::squadState_t state = jk2::squadState_t::STAND_AND_SHOOT;
		if ( move.fl.moving ) {
			const bool retreating =
				retreat || spawnArgs.GetInt( "squadState" ) == static_cast<int>( jk2::squadState_t::RETREAT );
			state = retreating ? jk2::squadState_t::RETREAT : jk2::squadState_t::TRANSITION;
		}
		if ( DebugActions( ) && spawnArgs.GetInt( "squadState" ) != static_cast<int>( state ) ) {
			gameLocal.Printf( "ST_ORDER t=%d member=%s commander=%d point=%d state=%d\n", gameLocal.time, GetName( ),
							  group.commander, spawnArgs.GetInt( "cp_point" ), static_cast<int>( state ) );
		}
		spawnArgs.SetInt( "squadState", static_cast<int>( state ) );
	} else {
		spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::IDLE ) );
	}
}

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
	idVec3 eye;
	idMat3 view;
	player->GetViewPos( eye, view );
	trace_t trace;
	gameLocal.TracePoint( player, trace, eye, eye + view[ 0 ] * 8192.0f, MASK_SHOT_BOUNDINGBOX, player );
	const bool			targeted = gameLocal.GetTraceEntity( trace ) == this;
	const jk2::weapon_t weapon	 = jkxWeaponFire::Equipped( *this );
	// NPC.cpp dispatches grenadiers and scoped disruptor users before surrender.
	if ( weapon == jk2::weapon_t::WP_THERMAL ||
		 ( weapon == jk2::weapon_t::WP_DISRUPTOR && spawnArgs.GetBool( "attack_disruptor_altfire" ) ) ) {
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

bool jkxStormtrooper::Surrender( ) {
	if ( aifl.action || !physicsObj.HasGroundContacts( ) || !GetAnim( ANIMCHANNEL_TORSO, "TORSO_SURRENDER_START" ) ||
		 jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return false;
	}
	if ( !spawnArgs.GetBool( "weapon_none" ) ) {
		const jk2::weapon_t weapon = jkxWeaponFire::Equipped( *this );
		// TossClientItems leaves the Imperial blaster pistol without a pickup.
		if ( weapon != jk2::weapon_t::WP_BRYAR_PISTOL && weapon != jk2::weapon_t::WP_NONE ) {
			const char *name = jkxWeaponFire::DefinitionName( weapon );
			const idStr item = weapon == jk2::weapon_t::WP_BLASTER		? "item_e11"
							   : weapon == jk2::weapon_t::WP_DEMP2		? "item_demp2"
							   : weapon == jk2::weapon_t::WP_STUN_BATON ? "item_baton"
																		: va( "%s_pickup", name );
			idDict		args;
			args.Set( "classname", item );
			args.SetVector( "origin", physicsObj.GetAbsBounds( ).GetCenter( ) );
			args.SetBool( "dropped", true );
			idEntity *drop = NULL;
			if ( !gameLocal.SpawnEntityDef( args, &drop ) || !drop ) {
				return false;
			}
		}
		Disarm( );
		spawnArgs.Delete( "e11_drop" );
		spawnArgs.Delete( "def_dropsItemE11" );
	}
	if ( spawnArgs.GetInt( "surrenderTime" ) < gameLocal.time - 5000 ) {
		PlayCombatVoice( "pushed" );
	}
	StopMove( MOVE_STATUS_DONE );
	spawnArgs.SetInt( "surrenderTime", gameLocal.time + 1000 );
	if ( !torsoAnim.GetStateThread( ).CurrentStateIs( "Torso_Surrender" ) ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Surrender", 0 );
	}
	TurnToward( enemy.lastKnownPosition );
	return true;
}

// NPC_Surrender holds the last torso frame for the rest of its one-second timer.
stateResult_t jkxStormtrooper::State_Torso_Surrender( const stateParms_t &parms ) {
	if ( !parms.stage ) {
		const int clip = GetAnim( ANIMCHANNEL_TORSO, "TORSO_SURRENDER_START" );
		torsoAnim.PlayAnim( clip );
		return SRESULT_STAGE( 1 );
	}
	if ( gameLocal.time < spawnArgs.GetInt( "surrenderTime" ) && enemy.ent && health > 0 && !aifl.scripted &&
		 spawnArgs.GetBool( "weapon_none" ) ) {
		return SRESULT_WAIT;
	}
	SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
	return SRESULT_DONE_WAIT;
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
			if ( spawnArgs.GetInt( "searchHomeArea" ) ) {
				UpdateLostEnemySearch( );
			} else {
				UpdateInvestigation( );
			}
			UpdateAction( );
			return SRESULT_WAIT;
		}
	}
	if ( spawnArgs.GetInt( "searchHomeArea" ) ) {
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.Delete( "searchHomeArea" );
		spawnArgs.Delete( "searchGoalArea" );
		spawnArgs.Delete( "searchLookUntil" );
	}
	if ( CheckSurrender( ) ) {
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
			ReleaseCombatPoint( );
			if ( !MoveToRetreatPoint( ) && !MoveOutOfRange( enemy.ent, 128 ) ) {
				if ( Surrender( ) ) {
					return SRESULT_WAIT;
				}
			}
			spawnArgs.SetInt( "attackDelay", gameLocal.time + TrooperDelay( 500, 2500 ) );
			spawnArgs.SetInt( "flee", gameLocal.time + TrooperDelay( 5000, 10000 ) );
			spawnArgs.SetInt( "panic", gameLocal.time + TrooperDelay( 1000, 4000 ) );
			spawnArgs.SetInt( "duck", gameLocal.time );
			spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::RETREAT ) );
		}
	} else {
		jk2::squad_t *group = jk2::CombatSquad( *this );
		if ( group ) {
			CommandSquad( *group );
			if ( !enemy.ent ) {
				return SRESULT_WAIT;
			}
		}
		TurnToward( enemy.lastKnownPosition );
		if ( !RangedChaseEnabled( ) || IsHoldingPosition( ) ) {
			if ( move.fl.moving ) {
				StopMove( MOVE_STATUS_DONE );
			}
		} else if ( spawnArgs.GetBool( "cover_nearest" ) && UpdateCombatPoint( ) ) {
			combat.tacticalCurrent = AITACTICAL_RANGED;
		} else if ( !group && !enemy.fl.visible && move.moveCommand != MOVE_TO_ENEMY ) {
			MoveToEnemy( );
		}
	}
	UpdateAction( );
	return SRESULT_WAIT;
}
