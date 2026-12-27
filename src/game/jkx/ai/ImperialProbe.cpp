#include "../../Game_local.h"
#include "../gamesys/Timer.h"
#include "../../Projectile.h"
#include "ImperialProbe.h"
#include "Motor.inl"
#include "ProbeCombat.h"
#include "DroidDeath.h"
#include "../weapon/SaberBlade.h"
#include "../OutcastRandom.h"

// Copyright (C) 2026 DarkMatter Productions

// Raven/OpenJK AI_ImperialProbe.cpp and NPC_spawn.cpp at 260c59c2907187af555a676fe0cc798893bf7757.
// Source behavior attribution: Raven Software, Activision and OpenJK contributors.


CLASS_DECLARATION( jkxNPC, jkxImperialProbe )
END_CLASS

void jkxImperialProbe::Spawn( ) {
	if ( gameLocal.world == NULL ||
		 jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int baseHealth = spawnArgs.GetInt( "health", "200" );
	health				 = jkx::ProbeHealth( baseHealth, spawnArgs.GetInt( "map_health" ), skill );
	spawnArgs.SetInt( "max_health", health );
	spawnArgs.SetInt( "probe_max_health", health );
	SetMoveType( MOVETYPE_FLY );
	SetFlightClip( "idle" );
}

bool jkxImperialProbe::CheckActions( ) {
	return !UsesProbeBehavior( ) && jkxNPC::CheckActions( );
}

void jkxImperialProbe::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction, const char *definition,
							   float scale, int location ) {
	const idDict *damage  = gameLocal.FindEntityDefDict( definition, false );
	const bool	  primary = dempPrimary;
	const bool	  pulse	  = dempPulse;
	dempPulse			  = damage && damage->GetBool( "demp" ) && damage->GetFloat( "radius" ) > 0;
	dempPrimary			  = damage && damage->GetBool( "demp" ) && !dempPulse;
	jkxNPC::Damage( inflictor, attacker, direction, definition, scale, location );
	dempPrimary = primary;
	dempPulse	= pulse;
}

bool jkxImperialProbe::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction,
							 int location ) {
	const idVec3 origin	  = physicsObj.GetOrigin( );
	bool		 playPain = false;
	// NPC_Probe_Pain restores the last navigation facing without changing desired yaw.
	viewAxis = idAngles( 0, spawnArgs.GetFloat( "lastPathYaw" ), 0 ).ToMat3( );
	UpdateVisuals( );
	if ( health < 30 || dempPrimary || dempPulse ) {
		trace_t ground;
		gameLocal.TracePoint( this, ground, origin, origin - idVec3( 0, 0, 128 ), MASK_SOLID, this );
		if ( jkx::ProbeDrops( health, dempPrimary, dempPulse, ground.fraction ) ) {
			// Both campaigns use one GLM for this NPC. Its legacy separate head-model handle is zero.
			if ( ( dempPrimary || dempPulse ) && attacker ) {
				idVec3 away = origin - ( attacker->IsType( idActor::Type )
											 ? jkx::OutcastActorOrigin( *static_cast<idActor *>( attacker ) )
											 : attacker->GetPhysics( )->GetOrigin( ) );
				away.Normalize( );
				physicsObj.SetLinearVelocity( physicsObj.GetLinearVelocity( ) + away * 550.0f - idVec3( 0, 0, 127 ) );
				playPain = true;
			}
			spawnArgs.SetBool( "probe_drop", true );
			spawnArgs.SetInt( "shockedUntil", gameLocal.time + 3000 );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "PROBE_IMPACT actor=%s health=%d primary=%d pulse=%d ground=%.3f drop=%d\n", GetName( ),
							  health, dempPrimary, dempPulse, ground.fraction, spawnArgs.GetBool( "probe_drop" ) );
		}
	} else {
		const float chance =
			jk2::NPCPainChance( jk2::painSource_t::ORDINARY, false, false, false, !GetEnemy( ), jk2::RANK_CIVILIAN,
								g_skill.GetInteger( ), health, spawnArgs.GetInt( "probe_max_health" ), damage );
		playPain = jk2::RandomInteger( gameLocal.random, 32768 ) / 32768.0f < chance;
	}
	const bool reacted = jkxNPC::Pain( inflictor, attacker, damage, direction, location );
	if ( playPain && !aifl.scripted ) {
		const int animation = animator.GetAnim( "pain" );
		if ( animation ) {
			animator.PlayAnim( ANIMCHANNEL_ALL, animation, gameLocal.time, 0 );
			spawnArgs.SetInt( "probe_pain_until", gameLocal.time + animator.AnimLength( animation ) );
			spawnArgs.Delete( "probe_clip" );
		}
	}
	return reacted;
}

void jkxImperialProbe::UpdateMotor( bool moving ) {
	jkx::UpdateMotorLoop( *this, moving, "probe_motor", "snd_probe_hover" );
}

void jkxImperialProbe::ClearPursuit( ) {
	const int id = spawnArgs.GetInt( "probe_route_enemy" );
	if ( !id ) {
		return;
	}
	if ( move.moveCommand == MOVE_TO_ENTITY && move.goalEntity &&
		 gameLocal.GetSpawnId( move.goalEntity.GetEntity( ) ) == id ) {
		StopMove( MOVE_STATUS_DONE );
	}
	spawnArgs.Delete( "probe_route_enemy" );
}

void jkxImperialProbe::MaintainIdleHeight( ) {
	idVec3 velocity = physicsObj.GetLinearVelocity( );
	velocity.x		= jkx::ProbeDecay( velocity.x );
	velocity.y		= jkx::ProbeDecay( velocity.y );
	idEntityPtr<idEntity> previous;
	idEntity			 *goal = move.goalEntity.GetEntity( );
	if ( !goal && previous.SetSpawnId( spawnArgs.GetInt( "lastGoalEntity" ) ) ) {
		goal = previous.GetEntity( );
	}
	velocity.z =
		goal ? jkx::ProbeGoalDecay( velocity.z, goal->GetPhysics( )->GetOrigin( ).z - physicsObj.GetOrigin( ).z )
			 : jkx::ProbeDecay( velocity.z );
	physicsObj.SetLinearVelocity( velocity );
}

void jkxImperialProbe::Drift( ) {
	if ( spawnArgs.GetInt( "probe_route_enemy" ) && move.fl.moving && move.moveCommand == MOVE_TO_ENTITY &&
		 move.goalEntity == enemy.ent ) {
		// FlyMove already steps physics and touches triggers. Finish the
		// animated entity once without applying a second movement frame.
		FlyMove( );
		UpdateAnimation( );
		Present( );
		return;
	}
	const idVec3 origin = physicsObj.GetOrigin( );
	Turn( );
	ApplyFlightInputSP( );
	physicsObj.UseFlyMove( true );
	physicsObj.UseVelocityMove( false );
	physicsObj.SetDelta( vec3_origin );
	idAnimatedEntity::Think( );
	if ( physicsObj.GetOrigin( ) != origin ) {
		TouchTriggers( );
	}
}

void jkxImperialProbe::SetFlightClip( const char *clip ) {
	if ( idStr::Cmp( spawnArgs.GetString( "probe_clip" ), clip ) == 0 ) {
		return;
	}
	idAnimator *animator = GetAnimator( );
	const int	anim	 = animator->GetAnim( clip );
	if ( anim != 0 ) {
		animator->CycleAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
		spawnArgs.Set( "probe_clip", clip );
	}
}

static bool LaunchDroidBolt( idActor &owner, const char *projectile, const idVec3 &muzzle, const idVec3 &direction ) {
	const idDict *definition = gameLocal.FindEntityDefDict( projectile, false );
	idEntity	 *entity	 = NULL;
	if ( definition == NULL || !gameLocal.SpawnEntityDef( *definition, &entity ) || entity == NULL ||
		 !entity->IsType( idProjectile::Type ) ) {
		if ( entity != NULL ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		return false;
	}
	idProjectile *bolt = static_cast<idProjectile *>( entity );
	bolt->Create( &owner, muzzle, direction );
	bolt->Launch( muzzle, direction, vec3_origin );
	return true;
}

bool jkx::ProbeFire( idActor &actor, idActor &target, int skill, bool remote ) {
	// Both ranged routines spend the timer before attempting the muzzle lookup.
	idDict	 &args = actor.spawnArgs;
	const int draw = jk2::RandomInteger( gameLocal.random, ProbeDelayCount( skill, remote ) );
	args.SetInt( "attackDelay", gameLocal.time + ProbeDelay( skill, remote, draw ) );

	idVec3		muzzle;
	idVec3		aim;
	const char *projectile;
	if ( remote ) {
		muzzle	   = actor.GetPhysics( )->GetOrigin( );
		aim		   = jk2::ActorHeadSpot( target );
		projectile = args.GetString( "def_remote_bolt" );
	} else {
		idMat3				axis;
		const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( args.GetString( "probe_muzzle_joint" ) );
		if ( joint == INVALID_JOINT || !actor.GetJointWorldTransform( joint, gameLocal.time, muzzle, axis ) ) {
			return false;
		}
		muzzle += args.GetVector( "probe_muzzle_offset" ) * axis;
		aim = target.GetChestPosition( );
		aim.x += jk2::RandomInteger( gameLocal.random, 11 );
		aim.y += jk2::RandomInteger( gameLocal.random, 11 );
		projectile = skill > 1 ? args.GetString( "def_probe_bolt_hard", "probe_bolt_hard" )
							   : args.GetString( "def_probe_bolt", "probe_bolt" );
	}
	idVec3 direction = aim - muzzle;
	if ( !direction.Normalize( ) || !LaunchDroidBolt( actor, projectile, muzzle, direction ) ) {
		return false;
	}
	const idVec3 flash = remote ? direction : idVec3( 0, 0, 1 );
	gameLocal.PlayEffect( args, "fx_probe_muzzle", muzzle, flash.ToMat3( ), false, vec3_origin,
						  gameLocal.isMultiplayer );
	if ( !remote ) {
		// Remote_Fire precaches its sound but never plays it.
		actor.StartSound( "snd_probe_fire", gameLocal.isMultiplayer ? SND_CHANNEL_ANY : SND_CHANNEL_WEAPON, 0,
						  gameLocal.isMultiplayer, NULL );
	}
	return true;
}

using jkx::DroidFlightOrderSP;

bool jkx::DroidFlightOrderSP( const idDict &args ) {
	return IsProbeOrder( args.GetString( "behavior" ) );
}

bool jkxImperialProbe::UsesProbeBehavior( ) const {
	return !aifl.scripted && !CinematicOwnsBehavior( ) && !ForcedMarch( ) && DroidFlightOrderSP( spawnArgs );
}

void jkxImperialProbe::Chatter( bool engaged ) {
	// Raven's patrolNoise runs in both states. In combat, wait for the
	// acquisition cry to finish before drawing the next chatter sample.
	if ( combat.fl.noChatter ||
		 !jkx::ProbeChatterDue( engaged, jkx::TimerDone( spawnArgs, "probe_chatter_at", gameLocal.time ),
								jkx::TimerDone( spawnArgs, "angerNoise", gameLocal.time ) ) ) {
		return;
	}
	StartSound( va( "snd_probe_talk%d", 1 + gameLocal.random.RandomInt( 3 ) ), SND_CHANNEL_ANY, 0, false, NULL );
	const int delay = engaged ? 4000 + gameLocal.random.RandomInt( 6001 ) : 2000 + gameLocal.random.RandomInt( 2001 );
	spawnArgs.SetInt( "probe_chatter_at", gameLocal.time + delay );
}

// Remote, Sentry, Interrogator and Probe strafe decisions test a point, not the flight
// hull. The ensuing native physics step handles actual collisions.
float jkx::StrafeDroid( idActor &actor, const idVec3 &left, idVec3 &velocity, const char *deadline, float lateral,
						float lift ) {
	const idVec3 side	= left * ( gameLocal.random.RandomInt( 2 ) ? 1.0f : -1.0f );
	const idVec3 origin = actor.GetPhysics( )->GetOrigin( );
	trace_t		 clearance;
	gameLocal.TracePoint( &actor, clearance, origin, origin + side * 200.0f, MASK_SOLID, &actor );
	if ( jkx::ProbeCanStrafe( clearance.fraction ) ) {
		velocity += side * lateral;
		velocity.z += lift;
		actor.spawnArgs.SetInt( deadline, gameLocal.time + 3000 + int( gameLocal.random.RandomFloat( ) * 500 ) );
	}
	return clearance.fraction;
}

float jkx::ProbeStrafe( idActor &actor, const idVec3 &left, idVec3 &velocity, const char *deadline, bool remote ) {
	const float fraction = StrafeDroid( actor, left, velocity, deadline );
	if ( remote && ProbeCanStrafe( fraction ) ) {
		actor.StartSound( "snd_remote_hiss", SND_CHANNEL_ANY, 0, gameLocal.isMultiplayer, NULL );
	}
	return fraction;
}

void jkxImperialProbe::Hunt( idActor &target, bool visible, idVec3 &velocity, int skill ) {
	const idVec3 origin = physicsObj.GetOrigin( );
	// Raven's ImperialProbe_Hunt spends this turn on the strafe attempt, even if
	// the side trace fails. With no sight, follow the navigator instead.
	if ( jkx::AirborneStrafe( visible, gameLocal.time, spawnArgs.GetInt( "probe_strafe_at" ) ) ) {
		const float fraction = jkx::ProbeStrafe( *this, viewAxis[ 1 ], velocity, "probe_strafe_at", false );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "PROBE_STRAFE actor=%s clearance=%.3f\n", GetName( ), fraction );
		}
		return;
	}
	const idVec3 destination = jkx::OutcastActorOrigin( target );
	idVec3		 direction	 = destination - origin;
	if ( !jkx::ProbeAdvances( direction.ToVec2( ).LengthSqr( ) ) ) {
		return;
	}
	if ( !visible ) {
		// Academy calls NPC_MoveToGoal and returns, leaving the full
		// routed move to navigation. Only Outcast adds a pursuit impulse.
		if ( AcademyBehavior( ) ) {
			if ( MoveToEntity( &target, 12 ) ) {
				spawnArgs.SetInt( "probe_route_enemy", gameLocal.GetSpawnId( &target ) );
			}
			return;
		}
		if ( !FlightRouteJK2( target, direction ) ) {
			return;
		}
		spawnArgs.SetFloat( "lastPathYaw", direction.ToYaw( ) );
	}
	direction.Normalize( );
	velocity += direction * ( 10.0f + 5.0f * skill );
}

void jkxImperialProbe::AdjustFlySpeed( idVec3 &velocity ) {
	if ( health <= 0 || !move.fl.moving || !move.goalEntity ) {
		idAI::AdjustFlySpeed( velocity );
		return;
	}
	// NPC_ApplyScriptFlags can override the walking request made in ImperialProbe_Patrol.
	const bool run = move.fl.noWalk || spawnArgs.GetInt( "probe_route_enemy" );
	move.speed	   = spawnArgs.GetFloat( run ? "script_run_speed" : "script_walk_speed",
										 spawnArgs.GetString( run ? "runSpeed" : "walkSpeed" ) );
	idAI::AdjustFlySpeed( velocity );
	const idVec3 travel = move.seekPos - physicsObj.GetOrigin( );
	if ( travel.ToVec2( ).LengthSqr( ) > 0.0f ) {
		spawnArgs.SetFloat( "lastPathYaw", travel.ToYaw( ) );
	}
	if ( travel.z != 0.0f ) {
		velocity.z = jkx::ProbeRouteHeight( travel.z );
	} else if ( !enemy.ent ) {
		velocity.z = jkx::ProbeGoalDecay( velocity.z,
										  move.goalEntity->GetPhysics( )->GetOrigin( ).z - physicsObj.GetOrigin( ).z );
	}
}

void jkxImperialProbe::ThinkNPC( ) {
	UpdateMotor( jkx::MovingLoop( health > 0 && !IsFrozenSolid( ), move.fl.moving, move.moveType == MOVETYPE_FLY,
								  physicsObj.GetLinearVelocity( ).LengthSqr( ) > 0.0f ) );
	if ( health <= 0 || IsHidden( ) || gameLocal.inCinematic || !UsesProbeBehavior( ) || IsFrozenSolid( ) ) {
		jkxNPC::ThinkNPC( );
		return;
	}
	if ( CheckDormant( ) ) {
		return;
	}
	idEntity *target = GetEnemy( );
	if ( target && ( target->health <= 0 || target->fl.notarget ) ) {
		ClearEnemy( target->health <= 0 );
		target = NULL;
	}
	const bool look = spawnArgs.GetBool( "look_for_enemies", "1" ) && !combat.fl.ignoreEnemies;
	if ( !target ) {
		ClearPursuit( );
		if ( look && gameLocal.time >= spawnArgs.GetInt( "probe_scan_at" ) ) {
			spawnArgs.SetInt( "probe_scan_at", gameLocal.time + 100 );
			if ( CheckPlayerTeamStealth( ) ) {
				// Patrol updates angles and returns on a new sighting. Attack starts on the next decision.
				spawnArgs.SetInt( "probe_decide_at", gameLocal.time + 100 );
				Drift( );
				return;
			}
			target = GetEnemy( );
			if ( target ) {
				StartSound( "snd_probe_anger", SND_CHANNEL_ANY, 0, false, NULL );
				spawnArgs.SetInt( "angerNoise", gameLocal.time + 2000 + gameLocal.random.RandomInt( 2001 ) );
			}
		}
		if ( !target ) {
			if ( jkx::ProbeWaitForDrop( target != NULL, look, spawnArgs.GetBool( "probe_drop" ) ) ) {
				if ( gameLocal.time >= spawnArgs.GetInt( "probe_decide_at" ) ) {
					spawnArgs.SetInt( "probe_decide_at", gameLocal.time + 100 );
					TurnToward( move.ideal_yaw + 25.0f );
					trace_t		 impact;
					const idVec3 origin = physicsObj.GetOrigin( );
					gameLocal.TracePoint( this, impact, origin, origin - idVec3( 0, 0, 32 ), MASK_SOLID, this );
					if ( impact.fraction < 1.0f ) {
						Damage( gameLocal.world, gameLocal.world, vec3_origin, "damage_probe_impact", 1.0f,
								INVALID_JOINT );
						return;
					}
				}
				Drift( );
				return;
			}
			if ( look ) {
				Chatter( false );
			}
			if ( !move.fl.moving ) {
				if ( gameLocal.time >= spawnArgs.GetInt( "probe_decide_at" ) ) {
					spawnArgs.SetInt( "probe_decide_at", gameLocal.time + 100 );
					MaintainIdleHeight( );
				}
				Drift( );
			} else {
				jkxNPC::ThinkNPC( );
			}
			if ( gameLocal.time >= spawnArgs.GetInt( "probe_pain_until" ) ) {
				SetFlightClip( look || move.fl.moving ? "flight" : "idle" );
			}
			return;
		}
	}
	if ( !target->IsType( idActor::Type ) || combat.fl.ignoreEnemies ) {
		jkxNPC::ThinkNPC( );
		return;
	}
	if ( gameLocal.time >= spawnArgs.GetInt( "probe_decide_at" ) ) {
		spawnArgs.SetInt( "probe_decide_at", gameLocal.time + 100 );
		idVec3 velocity = physicsObj.GetLinearVelocity( );
		velocity.x		= jkx::ProbeDecay( velocity.x );
		velocity.y		= jkx::ProbeDecay( velocity.y );
		velocity.z		= jkx::ProbeCombatHeight(
			velocity.z, jkx::OutcastActorOrigin( *static_cast<idActor *>( target ) ).z - physicsObj.GetOrigin( ).z );
		Chatter( true );
		if ( !CheckEnemySP( ) || !GetEnemy( ) || !GetEnemy( )->IsType( idActor::Type ) ) {
			ClearPursuit( );
			physicsObj.SetLinearVelocity( velocity );
			MaintainIdleHeight( );
			Drift( );
			return;
		}
		target							 = GetEnemy( );
		const bool				 visible = TargetVisibleSP( *static_cast<idActor *>( target ), false );
		const bool				 chase	 = !spawnArgs.GetBool( "no_enemy_chase" );
		const int				 skill	 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
		const jkx::probeRanged_t ranged =
			jkx::ProbeRanged( visible, chase, jkx::TimerDone( spawnArgs, "attackDelay", gameLocal.time ), false );
		if ( ranged.face || spawnArgs.GetInt( "probe_route_enemy" ) != gameLocal.GetSpawnId( target ) ||
			 !jkx::ProbeAdvances(
				 ( target->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).ToVec2( ).LengthSqr( ) ) ) {
			ClearPursuit( );
		}
		if ( ranged.face ) {
			TurnToward( target->GetPhysics( )->GetOrigin( ) );
		}
		if ( ranged.fire && !spawnArgs.GetBool( "no_ranged_fire" ) &&
			 jkx::ProbeFire( *this, *static_cast<idActor *>( target ), skill, false ) && DebugActions( ) ) {
			gameLocal.Printf( "PROBE_SHOT actor=%s skill=%d target=%s time=%d\n", GetName( ), skill, target->GetName( ),
							  gameLocal.time );
		}
		if ( ranged.hunt ) {
			Hunt( *static_cast<idActor *>( target ), visible, velocity, skill );
		}
		physicsObj.SetLinearVelocity( velocity );
	}
	if ( gameLocal.time >= spawnArgs.GetInt( "probe_pain_until" ) ) {
		SetFlightClip( "flight" );
	}
	Drift( );
}

void jkxImperialProbe::OnDeath( ) {
	idAI::OnDeath( );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "PROBE_DEATH actor=%s\n", GetName( ) );
	}
	UpdateMotor( false );
	StopSound( SND_CHANNEL_BODY, false );
	StopSound( SND_CHANNEL_VOICE, false );
	const idVec3 origin = jkx::OutcastActorOrigin( *this ) + idVec3( 0, 0, jkx::ProbeDeathOffset( ) );
	gameLocal.PlayEffect( spawnArgs, "fx_probe_death", origin, idVec3( 0, 0, 1 ).ToMat3( ) );
	int soundLength = 0;
	// Academy's DeathFX graph plays its own explosion at the raised origin.
	// Outcast keeps the separate actor channel alive until its cue finishes.
	if ( *spawnArgs.GetString( "snd_probe_death" ) ) {
		StartSound( "snd_probe_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	}
	GetPhysics( )->SetContents( 0 );
	Hide( );
	PostEventMS( &EV_Remove, Max( 1000, soundLength ) );
}

#include "../sp/ai/Remote.inl"
