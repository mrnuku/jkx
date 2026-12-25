#include "Investigation.h"
#include "Group.h"
#include "../../movement/HullClearance.inl"
#include "../../ai/Investigation.inl"

namespace jkx {

static jkxNPC *InvestigationCommanderJK3MP( const jkxNPC &actor ) {
	const jk2::squad_t *group = CurrentSquadJK3MP( actor );
	idEntityPtr<jkxNPC> commander;
	if ( group ) {
		commander.SetSpawnId( group->commanderSpawnId );
	}
	return commander.GetEntity( );
}

void InvestigationSpeechJK3MP( jkxNPC &actor, const char *key, int count ) {
	const int	now		  = gameLocal.time;
	const idStr team	  = va( "groupSpeechDebounceTime%d_%d", actor.GetInstance( ), int( ArenaNPCSide( actor ) ) );
	jkxNPC	   *commander = InvestigationCommanderJK3MP( actor );
	if ( commander ) {
		if ( commander->spawnArgs.GetInt( "squadSpeech" ) > now ) {
			return;
		}
		commander->spawnArgs.SetInt( "squadSpeech", now + 2000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
	} else {
		if ( !TimerDone( actor.spawnArgs, "chatter", now ) || gameLocal.world->spawnArgs.GetInt( team ) > now ) {
			return;
		}
		actor.spawnArgs.SetInt( "chatter", now + 2000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
	}
	gameLocal.world->spawnArgs.SetInt( team, now + 2000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
	if ( actor.spawnArgs.GetInt( "blockedSpeechDebounceTime" ) <= now ) {
		actor.AddVoiceEventJK3MP( key, 1 + jk2::RandomInteger( gameLocal.random, count ), 2000 );
		actor.spawnArgs.SetInt( "blockedSpeechDebounceTime", now + 2000 );
	}
}

static void InvestigationCueJK3MP( jkxNPC &actor, bool followUp, bool sound ) {
	if ( followUp ) {
		jkxNPC	  *chief   = InvestigationCommanderJK3MP( actor );
		const bool officer = chief && !idStr::Icmp( chief->spawnArgs.GetString( "npc_class" ), "imperial" );
		InvestigationSpeechJK3MP( officer && !jk2::RandomInteger( gameLocal.random, 4 ) ? *chief : actor, "snd_look",
								  2 );
	} else {
		InvestigationSpeechJK3MP( actor, sound ? "snd_sound" : "snd_sight", 3 );
	}
}
} // namespace jkx

bool jkxNPC::SleepJK3MP( ) {
	const jkx::specialistMP_t role = jkx::ArenaSpecialist( *this, ForcedMarch( ) );
	if ( role == jkx::specialistMP_t::Wampa || role == jkx::specialistMP_t::Disabled || ForcedMarch( ) ) {
		return false;
	}
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	const bool trooper = role == jkx::specialistMP_t::Default &&
						 jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Enemy && weapon != jkx::weapon_t::WP_THERMAL &&
						 weapon != jkx::weapon_t::WP_STUN_BATON &&
						 !( weapon == jkx::weapon_t::WP_DISRUPTOR && spawnArgs.GetBool( "alt_fire" ) );
	// Raven requests opposite senses here. G_CheckAlertEvents on the MP
	// server scans both regardless, with sound winning equal severity.
	const jkx::alertEvent_t *event = jkx::CheckAlertEvents(
		*this, -1, jkx::alertLevel_t::MINOR, false, trooper ? jkx::alertSense_t::SOUND : jkx::alertSense_t::SIGHT );
	if ( !event ) {
		return true;
	}
	idEntity *player = gameLocal.entities[ 0 ];
	if ( trooper && player &&
		 jkx::SleepTargetJK3MP( event->level, spawnArgs.GetBool( "look_for_enemies", "1" ), player->health ) ) {
		SetEnemy( player );
		return true;
	}
	if ( ActivateBehaviorSlot( "awakescript" ) || !trooper ) {
		return true;
	}
	const int now = gameLocal.time;
	switch (
		jk2::SleepShuffle( now, spawnArgs.GetInt( "shuffleTime", "-1" ), spawnArgs.GetInt( "sleepTime", "-1" ) ) ) {
		case jk2::sleepAction_t::STIR:
			spawnArgs.SetInt( "shuffleTime", now + 4000 );
			spawnArgs.SetInt( "sleepTime", now + 2000 );
			break;
		case jk2::sleepAction_t::CHECK_SIGHT:
			InfantryPatrolJK3MP( );
			spawnArgs.SetInt( "sleepTime", now + 2000 );
			break;
		case jk2::sleepAction_t::WAIT:
			break;
	}
	return true;
}

bool jkxNPC::DangerJK3MP( const jkx::alertEvent_t *event ) {
	if ( jkx::CheckForDanger( *this, event ) != jkx::dangerReaction_t::LONG_FLEE ) {
		return false;
	}
	idEntityPtr<idEntity> owner;
	owner.SetSpawnId( event->ownerSpawnId );
	// An armed actor may fail to find cover. G_CheckForDanger still
	// consumed this command, including the warning to nearby allies.
	StartFleeJK3MP( owner.GetEntity( ), event->position, 3000, 6000, event->level == jkx::alertLevel_t::DANGER_GREAT );
	jkx::InvestigationSpeechJK3MP( *this, "snd_cover", 5 );
	return true;
}

bool jkxNPC::InvestigationLookJK3MP( idVec3 &point ) {
	if ( enemy.ent || aifl.scripted || aifl.dead || spawnArgs.GetBool( "investigateWalk" ) ||
		 jkx::InvestigationExpiredJK3MP( spawnArgs.GetInt( "investigateUntil", "-1" ), gameLocal.time ) ) {
		return false;
	}
	point = jkx::InvestigationLook( *this );
	return true;
}

bool jkxNPC::InvestigateJK3MP( bool active ) {
	const int				 now   = gameLocal.time;
	const bool				 clear = spawnArgs.GetInt( "mind_trick_until" ) < now;
	const int				 last  = spawnArgs.GetInt( "lastAlertID", "-1" );
	const jkx::alertEvent_t *event =
		spawnArgs.GetBool( "ignore_alerts" ) ? NULL : jkx::CheckAlertEvents( *this, active ? last : -1 );
	if ( active && clear && DangerJK3MP( event ) ) {
		return true;
	}
	if ( event && ( !active || event->id != last ) ) {
		const bool sound = event->type == jkx::alertType_t::SOUND;
		// Record even invalid owners and dim events. In patrol the discovered
		// branch precedes the duplicate check, unlike ongoing investigation.
		spawnArgs.SetInt( "lastAlertID", event->id );
		if ( clear && event->level == jkx::alertLevel_t::DISCOVERED && spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
			idEntityPtr<idEntity> owner;
			owner.SetSpawnId( event->ownerSpawnId );
			idEntity *target = owner.GetEntity( );
			if ( target && target->IsType( idActor::Type ) && target->health > 0 &&
				 jkx::ArenaNPCSide( *target ) == jkx::ArenaNPCSide( *this, true ) && SetEnemy( target ) ) {
				spawnArgs.SetInt( "enemyLastSeenTime", now );
				spawnArgs.SetInt( "attackDelay", now + 500 + jk2::RandomInteger( gameLocal.random, 2001 ) );
				if ( sound ) {
					spawnArgs.SetInt( "roamTime", now + 500 + jk2::RandomInteger( gameLocal.random, 2001 ) );
				}
				return true;
			}
		} else if ( event->id != last &&
					( sound ||
					  jkx::SightLightJK3MP( event->addLight, 30 + jk2::RandomInteger( gameLocal.random, 151 ) ) ) ) {
			const int  count = jkx::InvestigationCount( spawnArgs.GetInt( "investigateCount" ), active );
			const bool pursue =
				jkx::InvestigateWalkJK3MP( event->level, count, spawnArgs.GetBool( "chaseEnemies", "1" ) );
			idVec3 goal = event->position;
			bool   walk = false;
			if ( pursue ) {
				// Expand around Raven's waist, then use native feet for movement.
				// Only expansion failure tries a combat point, never a long drop.
				const idVec3   offset = -physicsObj.GetGravityNormal( ) * 24.0f;
				const idBounds bounds = physicsObj.GetBounds( ).Rotate( physicsObj.GetAxis( ) ).Translate( -offset );
				const int	   mask	  = ( physicsObj.GetClipMask( ) & ~CONTENTS_BODY ) | CONTENTS_AAS_SOLID;
				if ( jkx::ExpandPointToBBox( *this, goal, bounds, mask ) ) {
					trace_t floor;
					gameLocal.TraceBounds( this, floor, goal, goal + physicsObj.GetGravityNormal( ) * 512.0f, bounds,
										   mask, this );
					if ( floor.fraction < 1 ) {
						goal = floor.endpos;
						spawnArgs.SetVector( "investigateDestination", goal - offset );
						walk = true;
					}
				} else {
					idEntity *point = InvestigationPointJK3MP( goal );
					if ( point ) {
						spawnArgs.SetVector( "investigateDestination", point->GetPhysics( )->GetOrigin( ) );
						walk = true;
					}
				}
			}
			jkx::InvestigationCueJK3MP( *this, pursue && spawnArgs.GetInt( "investigateUntil" ) > now, sound );
			const int draw =
				event->level >= jkx::alertLevel_t::DANGER ? jk2::RandomInteger( gameLocal.random, 2001 ) : 0;
			const int duration = jkx::InvestigationDurationJK3MP( event->level, count, pursue, draw );
			spawnArgs.SetInt( "investigateCount", count );
			spawnArgs.SetVector( "investigateGoal", goal );
			spawnArgs.SetInt( "pauseTime", now );
			spawnArgs.SetInt( "investigateUntil", now + duration );
			spawnArgs.SetInt( "investigateSoundDebounceTime", now + ( pursue ? 2000 : 1000 ) );
			if ( walk ) {
				spawnArgs.SetBool( "investigateWalk", true );
			}
			if ( !active ) {
				return true;
			}
		}
	}
	if ( !active ) {
		return false;
	}
	const bool expired = jkx::InvestigationExpiredJK3MP( spawnArgs.GetInt( "investigateUntil" ), now );
	if ( spawnArgs.GetBool( "investigateWalk" ) ) {
		const idVec3 goal	   = spawnArgs.GetVector( "investigateDestination" );
		const bool	 following = move.moveCommand == MOVE_TO_POSITION && move.moveDest.Compare( goal, 0.01f );
		// NAV_HitNavGoal receives a plain 32, so use a box overlap.
		const idVec3 center = goal - physicsObj.GetGravityNormal( ) * 24.0f;
		const bool	 travel = !expired && !physicsObj.GetAbsBounds( ).Expand( 32 ).ContainsPoint( center );
		// Native arena maps can rely entirely on waypoint steering, without
		// an AAS. Keep the exact destination for the next command's test.
		if ( travel &&
			 ( following ? move.fl.moving && !move.fl.blocked
						 : StartMove( MOVE_TO_POSITION, goal, PointReachableAreaNum( goal ), NULL, NULL, 16 ) ) ) {
			move.fl.running = false;
			spawnArgs.SetInt( "pauseTime", now );
			spawnArgs.SetInt( "investigateUntil", now + spawnArgs.GetInt( "investigateCount" ) * 5000 );
			return true;
		}
		if ( following ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "investigateWalk" );
	}
	if ( expired ) {
		spawnArgs.Delete( "investigateUntil" );
		UpdateGoalJK3MP( );
		jkx::InvestigationSpeechJK3MP( *this, "snd_giveup", 4 );
	} else {
		TurnToward( jkx::InvestigationLook( *this ) );
	}
	return true;
}
