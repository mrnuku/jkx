// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "SandCreature.h"
#include "SandPolicy.h"
#include "BeastContact.h"
#include "../../ai/AlertEvents.h"
#include "../../ai/Capture.h"
#include "../../gamesys/Timer.h"
#include "../../weapon/SaberBlade.h"
#include "../../weapon/ThermalProjectile.h"
#include "../../weapon/SpecialContact.h"
#include "../../OutcastRandom.h"

CLASS_DECLARATION( jkxNPC, jkxSandCreature )
END_CLASS
CLASS_STATES_DECLARATION( jkxSandCreature )
STATE( "State_Combat", jkxSandCreature::State_SandCreature )
END_CLASS_STATES

bool jkxSandCreature::Autonomous( ) const {
	return !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !aifl.scripted &&
		   !CinematicOwnsBehavior( ) && !ForcedMarch( );
}

bool jkxSandCreature::CheckActions( ) {
	return !Autonomous( ) && jkxNPC::CheckActions( );
}

void jkxSandCreature::Present( ) {
	// EF_NODRAW only suppresses presentation. idAI::Hide also stops AI movement.
	if ( health > 0 && Autonomous( ) && !spawnArgs.GetBool( "sandVisible" ) ) {
		FreeModelDef( );
		return;
	}
	jkxNPC::Present( );
}

bool jkxSandCreature::LeavesTurf( const idVec3 &direction, float speed ) const {
	const float radius = spawnArgs.GetFloat( "radius" );
	if ( radius <= 0 ) {
		return false;
	}
	const idVec3 home	 = spawnArgs.GetVector( "origin" );
	const idVec3 current = physicsObj.GetOrigin( );
	// Raven checks the next hundredth of a second against the authored
	// turf. A creature pushed outside its range is allowed to come back.
	return jkx::SandLeaveTurf( radius, current.Dist2XY( home ),
							   ( current + direction * ( speed / 100 ) ).Dist2XY( home ) );
}

void jkxSandCreature::ApplyScriptMoveSpeed( idVec3 &delta ) const {
	if ( !Autonomous( ) || !move.fl.moving || !CanMove( ) ) {
		jkxNPC::ApplyScriptMoveSpeed( delta );
		return;
	}
	idVec3 direction = move.seekPos - physicsObj.GetOrigin( );
	direction.z		 = 0;
	direction.Normalize( );
	const float speed = spawnArgs.GetFloat( move.fl.idealRunning ? "run_speed" : "walk_speed" );
	delta			  = LeavesTurf( direction, speed ) ? vec3_origin : direction * ( speed * MS2SEC( gameLocal.msec ) );
}

void jkxSandCreature::Shake( float scale, int duration ) {
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( viewer ) {
		const float distance = ( jkx::OutcastActorOrigin( *viewer ) - jkx::OutcastActorOrigin( *this ) ).Length( );
		if ( distance < 256 ) {
			viewer->playerView.StartCameraShake( scale * distance / 128.0f, duration );
		}
	}
}

int jkxSandCreature::Pose( const char *name ) {
	const int clip = animator.GetAnim( name );
	if ( !clip ) {
		return 0;
	}
	animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	if ( !idStr::Icmp( name, "BOTH_ATTACK1" ) || !idStr::Icmp( name, "BOTH_ATTACK2" ) ) {
		spawnArgs.SetInt( "sandAttackEnd", gameLocal.time + animator.AnimLength( clip ) );
	}
	return animator.AnimLength( clip );
}

bool jkxSandCreature::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !Autonomous( ) ) {
		return jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	}
	const bool react = jkx::TimerDone( spawnArgs, "pain", gameLocal.time );
	if ( react ) {
		const int length = Pose( jk2::RandomInteger( gameLocal.random, 2 ) ? "BOTH_ATTACK2" : "BOTH_ATTACK1" );
		PlayPainSound( jk2::RandomInteger( gameLocal.random, 101 ) );
		spawnArgs.SetInt( "pain", gameLocal.time + length + 500 + jk2::RandomInteger( gameLocal.random, 1501 ) );
		Shake( 1.0f, length );
	}
	// Even a hit during the debounce loses the current vibration.
	ClearEnemy( );
	spawnArgs.Delete( "sandGoal" );
	if ( !spawnArgs.GetInt( "sandSwallowed" ) ) {
		spawnArgs.Delete( "sandThermal" );
	}
	StopMove( MOVE_STATUS_DONE );
	return react;
}

void jkxSandCreature::PushEnts( ) {
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	idEntity	*nearby[ 128 ];
	const int count = gameLocal.EntitiesTouchingBounds( this, idBounds( origin ).Expand( 70 ), MASK_ALL, nearby, 128 );
	for ( int i = 0; i < count; ++i ) {
		if ( nearby[ i ] == this || !nearby[ i ]->IsType( idActor::Type ) ) {
			continue;
		}
		idActor &actor = *static_cast<idActor *>( nearby[ i ] );
		if ( jkx::CapturedJK3( actor ) ) {
			continue;
		}
		idVec3 dir = jkx::OutcastActorOrigin( actor ) - origin;
		if ( jkx::SandPush( dir.Normalize( ) ) ) {
			jkx::ContactThrowSP( actor, dir, 90 );
		}
	}
}

void jkxSandCreature::Strike( idActor &target, bool miss ) {
	const int length = Pose( jk2::RandomInteger( gameLocal.random, 2 ) ? "BOTH_ATTACK2" : "BOTH_ATTACK1" );
	if ( !length ) {
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	spawnArgs.SetInt( "attacking", gameLocal.time + length );
	Shake( 0.75f, length );
	if ( !miss ) {
		if ( CaptureVictimJK3( target, "*mouth" ) ) {
			jkx::CaptiveScreamJK3SP( target );
		}
		return;
	}
	idVec3 dir = jkx::OutcastActorOrigin( target ) - jkx::OutcastActorOrigin( *this );
	if ( dir.z < 30 ) {
		dir.z = 30;
	}
	const float distance = dir.Normalize( );
	if ( g_skill.GetInteger( ) > 0 && distance < 200 && target.GetPhysics( )->HasGroundContacts( ) ) {
		jkx::ContactThrowSP( target, dir, jkx::SandThrow( distance ) );
		if ( g_skill.GetInteger( ) > 1 && target.health > 0 &&
			 jk2::RandomFloat( gameLocal.random, 50, 150 ) > distance ) {
			StaffKnockdown( target, dir, false, 300, this );
			if ( target.IsType( idPlayer::Type ) ) {
				// SandCreature_Attack reverses the pitch of the throw while
				// preserving the player's yaw, even if the fall was resisted.
				idPlayer &player = static_cast<idPlayer &>( target );
				player.SetViewAngles(
					idAngles( -idMath::AngleNormalize180( dir.ToAngles( ).pitch ), player.viewAngles.yaw, 0 ) );
			}
		}
	}
}

void jkxSandCreature::Seek( const idVec3 &pos ) {
	spawnArgs.SetInt( "sandSeen", gameLocal.time );
	spawnArgs.SetVector( "sandGoal", pos );
}

void jkxSandCreature::CheckMovingEnts( ) {
	if ( !spawnArgs.GetBool( "ignore_alerts" ) ) {
		const jkx::alertEvent_t *event =
			jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::MINOR, true, jkx::alertSense_t::SOUND );
		if ( event ) {
			Seek( event->position );
		}
	}
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	idEntity	*nearby[ 128 ];
	const int	 count = gameLocal.EntitiesTouchingBounds(
		this, idBounds( origin ).Expand( spawnArgs.GetFloat( "earshot", "1024" ) ), MASK_ALL, nearby, 128 );
	float	  bestScore = 0;
	idEntity *best		= NULL;
	for ( int i = 0; i < count; ++i ) {
		idEntity *ent = nearby[ i ];
		if ( ent == this || ent->fl.notarget || ent->IsHidden( ) ) {
			continue;
		}
		float  speedSquared;
		idVec3 position;
		if ( ent->IsType( jkxThermalProjectile::Type ) ) {
			jkxThermalProjectile &thermal = *static_cast<jkxThermalProjectile *>( ent );
			if ( !thermal.IsMovingMissile( ) || thermal.spawnArgs.GetInt( "sandHolder" ) ) {
				continue;
			}
			speedSquared = thermal.FlightDeltaSP( ).LengthSqr( );
			position	 = thermal.GetPhysics( )->GetOrigin( );
		} else if ( ent->IsType( idActor::Type ) ) {
			idActor &actor = *static_cast<idActor *>( ent );
			// Raven commented out the rancor and AT-ST exclusion.
			if ( actor.health <= 0 || jkx::CapturedJK3( actor ) || actor.GetGroundEntity( ) != gameLocal.world ||
				 !idStr::Icmp( actor.spawnArgs.GetString( "npc_class" ), "sand_creature" ) ) {
				continue;
			}
			speedSquared = actor.GetPhysics( )->GetLinearVelocity( ).LengthSqr( );
			position	 = jkx::OutcastActorOrigin( actor );
		} else {
			continue;
		}
		const float score = jkx::SandScore( speedSquared, ( position - origin ).LengthSqr( ) );
		if ( score > bestScore ) {
			bestScore = score;
			best	  = ent;
		}
	}
	if ( best ) {
		Seek( best->GetPhysics( )->GetOrigin( ) );
		if ( best->IsType( jkxThermalProjectile::Type ) ) {
			ClearEnemy( );
			spawnArgs.SetInt( "sandThermal", gameLocal.GetSpawnId( best ) );
		} else if ( SetEnemy( best ) ) {
			spawnArgs.Delete( "sandThermal" );
		}
	}
}

void jkxSandCreature::Travel( bool walk ) {
	const idVec3 dest = spawnArgs.GetVector( "sandGoal" );
	if ( !spawnArgs.FindKey( "sandGoal" ) || ( dest - physicsObj.GetOrigin( ) ).LengthSqr( ) < 128 ||
		 !MoveTo( dest ) ) {
		StopMove( MOVE_STATUS_DONE );
		return;
	}
	move.fl.idealRunning = !walk;
	idVec3 direction	 = dest - physicsObj.GetOrigin( );
	direction.Normalize( );
	if ( LeavesTurf( direction, spawnArgs.GetFloat( walk ? "walk_speed" : "run_speed" ) ) ) {
		StopMove( MOVE_STATUS_DONE );
		return;
	}
	MoveEffect( );
}

void jkxSandCreature::MoveEffect( ) {
	spawnArgs.SetInt( "sandMoving", gameLocal.time );
	Shake( 0.375f, 250 );
	if ( !spawnArgs.GetBool( "sandSlither" ) ) {
		StartSound( "snd_slither", SND_CHANNEL_BODY, 0, false, NULL );
		spawnArgs.SetBool( "sandSlither", true );
	}
	const int now = gameLocal.time;
	if ( jkx::TimerDone( spawnArgs, "breachDebounce", now ) && jkx::TimerDone( spawnArgs, "breaching", now ) &&
		 !jk2::RandomInteger( gameLocal.random, 11 ) ) {
		trace_t		 trace;
		const idVec3 origin = physicsObj.GetOrigin( );
		gameLocal.TraceBounds( this, trace, origin, origin, physicsObj.GetBounds( ), MASK_MONSTERSOLID, this );
		if ( trace.fraction == 1 ) {
			const int end = now + Pose( "BOTH_WALK2" );
			spawnArgs.SetInt( "breaching", end );
			spawnArgs.SetInt( "breachDebounce", end + jk2::RandomInteger( gameLocal.random, 10001 ) );
		}
	}
	const char *effect = jkx::TimerDone( spawnArgs, "breaching", now ) ? "fx_sand_move" : "fx_sand_move_breach";
	if ( *spawnArgs.GetString( effect ) ) {
		idVec3 point = physicsObj.GetOrigin( );
		point.z		 = physicsObj.GetAbsBounds( )[ 0 ].z + 2;
		gameLocal.PlayEffect( spawnArgs, effect, point, idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin, false );
	}
}

void jkxSandCreature::Chase( idEntity &target ) {
	const int  now	  = gameLocal.time;
	const bool locked = spawnArgs.GetBool( "locked_enemy" );
	int		   age	  = now - spawnArgs.GetInt( "sandSeen" );
	idActor	  *actor  = target.IsType( idActor::Type ) ? static_cast<idActor *>( &target ) : NULL;
	if ( ( !locked && age > 10000 ) || ( actor && ( jkx::CapturedJK3( *actor ) || actor->health <= 0 ) ) ||
		 ( !actor && ( target.IsHidden( ) || target.spawnArgs.GetInt( "sandHolder" ) ) ) ) {
		ClearEnemy( );
		spawnArgs.Delete( "sandThermal" );
		spawnArgs.Delete( "sandGoal" );
		spawnArgs.Delete( "locked_enemy" );
		StopMove( MOVE_STATUS_DONE );
		return;
	}
	const idVec3 origin		  = jkx::OutcastActorOrigin( *this );
	const idVec3 point		  = actor ? jkx::OutcastActorOrigin( *actor ) : target.GetPhysics( )->GetOrigin( );
	const float	 speedSquared = actor ? actor->GetPhysics( )->GetLinearVelocity( ).LengthSqr( )
									  : static_cast<jkxThermalProjectile &>( target ).FlightDeltaSP( ).LengthSqr( );
	if ( locked ) {
		spawnArgs.SetInt( "sandSeen", now );
		age = 0;
	}
	if ( jkx::SandTracks( locked, !actor || actor->GetGroundEntity( ) == gameLocal.world, speedSquared,
						  ( point - origin ).LengthSqr( ) ) ) {
		Seek( target.GetPhysics( )->GetOrigin( ) );
		age = 0;
	}
	if ( age > 5000 ) {
		CheckMovingEnts( );
		if ( actor ? enemy.ent.GetEntity( ) != actor
				   : gameLocal.GetSpawnId( &target ) != spawnArgs.GetInt( "sandThermal" ) ) {
			return;
		}
		age = now - spawnArgs.GetInt( "sandSeen" );
	}
	// Non-client goals use a common feet plane for attack distance.
	idVec3 offset = point - origin;
	if ( !actor ) {
		offset.z = target.GetPhysics( )->GetAbsBounds( )[ 0 ].z - physicsObj.GetAbsBounds( )[ 0 ].z;
	}
	const float distanceSquared = offset.LengthSqr( );
	if ( jkx::SandChase( age, distanceSquared ) ) {
		Travel( false );
	} else {
		// During the two-second dead zone even a new sound only stirs sand.
		StopMove( MOVE_STATUS_DONE );
		if ( !locked && age <= 5000 &&
			 jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::MINOR, true, jkx::alertSense_t::SOUND ) ) {
			MoveEffect( );
		}
	}
	if ( !jkx::TimerDone( spawnArgs, "breaching", now ) ) {
		return;
	}
	if ( distanceSquared < 128 ) {
		if ( actor ) {
			move.current_yaw = actor->viewAxis[ 0 ].ToYaw( );
			move.ideal_yaw	 = move.current_yaw;
			viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
			Strike( *actor, false );
		} else {
			const int length = Pose( "BOTH_ATTACK1" );
			if ( length > 0 ) {
				spawnArgs.SetInt( "attacking", now + length );
				spawnArgs.SetInt( "sandSwallowed", gameLocal.GetSpawnId( &target ) );
				target.spawnArgs.SetInt( "sandHolder", gameLocal.GetSpawnId( this ) );
				target.GetPhysics( )->SetContents( 0 );
				target.GetPhysics( )->SetClipMask( 0 );
				Shake( 0.75f, length );
			}
		}
	} else if ( actor && jkx::SandMiss( distanceSquared ) && jkx::TimerDone( spawnArgs, "missDebounce", now ) &&
				origin != spawnArgs.GetVector( "sandMiss" ) && !jk2::RandomInteger( gameLocal.random, 11 ) &&
				!locked ) {
		Strike( *actor, true );
		spawnArgs.SetVector( "sandMiss", origin );
		spawnArgs.SetInt( "missDebounce", now + 3000 + jk2::RandomInteger( gameLocal.random, 7001 ) );
	}
}

void jkxSandCreature::Surface( ) {
	const int  now	  = gameLocal.time;
	const bool breach = !jkx::TimerDone( spawnArgs, "breaching", now );
	const bool visible =
		breach || !jkx::TimerDone( spawnArgs, "attacking", now ) || !jkx::TimerDone( spawnArgs, "pain", now );
	physicsObj.SetContents( breach ? CONTENTS_BODY : 0 );
	physicsObj.SetClipMask( breach ? MASK_MONSTERSOLID : CONTENTS_SOLID | CONTENTS_MONSTERCLIP );
	if ( !breach && jkx::TimerDone( spawnArgs, "speaking", now ) ) {
		StartSound( va( "snd_voice%d", 1 + jk2::RandomInteger( gameLocal.random, 3 ) ), SND_CHANNEL_VOICE, 0, false,
					NULL );
		spawnArgs.SetInt( "speaking", now + 3000 + jk2::RandomInteger( gameLocal.random, 7001 ) );
	}
	if ( jkx::SandSpray( spawnArgs.GetInt( "sandAttackEnd" ) - now ) && *spawnArgs.GetString( "fx_sand_spray" ) ) {
		const idVec3 point = jkx::OutcastActorOrigin( *this ) - idVec3( 0, 0, 40 );
		gameLocal.PlayEffect( spawnArgs, "fx_sand_spray", point, idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin,
							  false );
	}
	if ( spawnArgs.GetInt( "sandMoving" ) != now && spawnArgs.GetBool( "sandSlither" ) ) {
		StopSound( SND_CHANNEL_BODY, false );
		spawnArgs.Delete( "sandSlither" );
	}
	if ( visible != spawnArgs.GetBool( "sandVisible" ) ) {
		spawnArgs.SetBool( "sandVisible", visible );
		UpdateVisuals( );
	}
	if ( visible ) {
		PushEnts( );
	}
}

stateResult_t jkxSandCreature::State_SandCreature( const stateParms_t &parms ) {
	if ( !Autonomous( ) ) {
		return State_DefaultCombat( parms );
	}
	const int now = gameLocal.time;
	if ( IsFrozenSolid( ) || now < spawnArgs.GetInt( "sandThink" ) ) {
		return SRESULT_WAIT;
	}
	move.fl.allowAnimMove = true;
	spawnArgs.SetInt( "sandThink", now + 100 );
	if ( jkx::TimerDone( spawnArgs, "pain", now ) && jkx::TimerDone( spawnArgs, "attacking", now ) ) {
		idActor *victim = HeldVictimJK3( );
		if ( victim ) {
			ReleaseVictimJK3( );
			ClearEnemy( );
			spawnArgs.Delete( "sandGoal" );
			if ( victim->health > 0 ) {
				victim->Damage( this, this, vec3_origin, "damage_beast_crush", victim->health + 1000, INVALID_JOINT );
			}
			if ( victim->health <= 0 && !victim->IsType( idPlayer::Type ) ) {
				victim->PostEventMS( &EV_Remove, 0 );
			}
		}
		idEntityPtr<idEntity> thermal;
		if ( spawnArgs.GetInt( "sandThermal" ) ) {
			thermal.SetSpawnId( spawnArgs.GetInt( "sandThermal" ) );
			if ( !thermal || !thermal->IsType( jkxThermalProjectile::Type ) || thermal->IsHidden( ) ||
				 spawnArgs.GetInt( "sandSwallowed" ) ) {
				if ( thermal && thermal->IsType( jkxThermalProjectile::Type ) &&
					 thermal->spawnArgs.GetInt( "sandHolder" ) == gameLocal.GetSpawnId( this ) ) {
					static_cast<jkxThermalProjectile *>( thermal.GetEntity( ) )
						->Explode( NULL, true, NULL, "snd_explode" );
				}
				thermal = NULL;
				spawnArgs.Delete( "sandThermal" );
				spawnArgs.Delete( "sandSwallowed" );
				spawnArgs.Delete( "sandGoal" );
			}
		}
		idEntity *target = enemy.ent.GetEntity( );
		if ( thermal ) {
			Chase( *thermal.GetEntity( ) );
		} else if ( target && target->IsType( idActor::Type ) ) {
			Chase( *target );
		} else {
			CheckMovingEnts( );
			Travel( true );
		}
	}
	Surface( );
	return SRESULT_WAIT;
}
