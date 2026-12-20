#include "../../Game_local.h"
#include "../gamesys/Timer.h"
#include "../../Projectile.h"
#include "ImperialProbe.h"
#include "ProbeFlight.h"
#include "../OutcastRandom.h"

// Copyright (C) 2026 DarkMatter Productions

// Raven/OpenJK AI_ImperialProbe.cpp and NPC_spawn.cpp at 260c59c2907187af555a676fe0cc798893bf7757.
// Source behavior attribution: Raven Software, Activision and OpenJK contributors.


CLASS_DECLARATION( jkxNPC, jkxImperialProbe )
END_CLASS

void jkxImperialProbe::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK2 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int baseHealth = spawnArgs.GetInt( "health", "200" );
	health				 = baseHealth + baseHealth / 4 * skill;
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
	if ( ( dempPrimary || dempPulse ) &&
		 jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
		scale *= 5.0f;
	}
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
		if ( jk2::ProbeDrops( health, dempPrimary, dempPulse, ground.fraction ) ) {
			// Outcast uses one GLM for this NPC. Its legacy separate head-model handle is zero.
			if ( ( dempPrimary || dempPulse ) && attacker ) {
				idVec3 away = origin - attacker->GetPhysics( )->GetOrigin( );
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
	if ( moving == spawnArgs.GetBool( "probe_motor" ) ) {
		return;
	}
	if ( moving ) {
		StartSound( "snd_probe_hover", SND_CHANNEL_BODY, 0, false, NULL );
	} else {
		StopSound( SND_CHANNEL_BODY, false );
	}
	spawnArgs.SetBool( "probe_motor", moving );
}

void jkxImperialProbe::Drift( ) {
	const idVec3 origin = physicsObj.GetOrigin( );
	Turn( );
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

bool jkxImperialProbe::FireBlaster( idActor &target, int skill ) {
	idVec3				muzzle;
	idMat3				axis;
	const jointHandle_t joint = GetAnimator( )->GetJointHandle( spawnArgs.GetString( "probe_muzzle_joint" ) );
	if ( joint == INVALID_JOINT || !GetJointWorldTransform( joint, gameLocal.time, muzzle, axis ) ) {
		return false;
	}
	muzzle += spawnArgs.GetVector( "probe_muzzle_offset" ) * axis;
	idVec3 aim = target.GetChestPosition( );
	aim.x += gameLocal.random.RandomInt( 11 );
	aim.y += gameLocal.random.RandomInt( 11 );
	idVec3 direction = aim - muzzle;
	if ( direction.Normalize( ) == 0.0f ) {
		return false;
	}
	const idDict *definition = gameLocal.FindEntityDefDict( skill == 2 ? "probe_bolt_hard" : "probe_bolt", false );
	idEntity	 *entity	 = NULL;
	if ( definition == NULL || !gameLocal.SpawnEntityDef( *definition, &entity ) || entity == NULL ||
		 !entity->IsType( idProjectile::Type ) ) {
		if ( entity != NULL ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		return false;
	}
	idProjectile *bolt = static_cast<idProjectile *>( entity );
	bolt->Create( this, muzzle, direction );
	bolt->Launch( muzzle, direction, vec3_origin );
	gameLocal.PlayEffect( spawnArgs, "fx_probe_muzzle", muzzle, direction.ToMat3( ) );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "PROBE_SHOT actor=%s skill=%d target=%s time=%d\n", GetName( ), skill, target.GetName( ),
						  gameLocal.time );
	}
	StartSound( "snd_probe_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
	return true;
}

bool jkxImperialProbe::UsesProbeBehavior( ) const {
	const char *order = spawnArgs.GetString( "behavior", "bs_default" );
	return !aifl.scripted && !CinematicOwnsBehavior( ) && !ForcedMarch( ) &&
		   ( !idStr::Icmp( order, "bs_default" ) || !idStr::Icmp( order, "bs_patrol" ) ||
			 !idStr::Icmp( order, "bs_stand_guard" ) || !idStr::Icmp( order, "bs_stand_and_shoot" ) ||
			 !idStr::Icmp( order, "bs_hunt_and_kill" ) );
}

void jkxImperialProbe::Chatter( bool engaged ) {
	// Raven's patrolNoise runs in both states. In combat, wait for the
	// acquisition cry to finish before drawing the next chatter sample.
	if ( combat.fl.noChatter || !jkx::TimerDone( spawnArgs, "probe_chatter_at", gameLocal.time ) ||
		 ( engaged && !jkx::TimerDone( spawnArgs, "angerNoise", gameLocal.time ) ) ) {
		return;
	}
	StartSound( va( "snd_probe_talk%d", 1 + gameLocal.random.RandomInt( 3 ) ), SND_CHANNEL_VOICE, 0, false, NULL );
	const int delay = engaged ? 4000 + gameLocal.random.RandomInt( 6001 ) : 2000 + gameLocal.random.RandomInt( 2001 );
	spawnArgs.SetInt( "probe_chatter_at", gameLocal.time + delay );
}

void jkxImperialProbe::Hunt( idActor &target, bool visible, idVec3 &velocity, int skill ) {
	const idVec3 origin = physicsObj.GetOrigin( );
	// Raven's ImperialProbe_Hunt spends this turn on the strafe attempt, even if
	// the side trace fails. With no sight, follow the navigator instead.
	if ( visible && gameLocal.time > spawnArgs.GetInt( "probe_strafe_at" ) ) {
		const idVec3 side = viewAxis[ 1 ] * ( gameLocal.random.RandomInt( 2 ) ? 1.0f : -1.0f );
		trace_t		 clearance;
		gameLocal.TracePoint( this, clearance, origin, origin + side * 200.0f, MASK_SOLID, this );
		if ( jk2::ProbeCanStrafe( clearance.fraction ) ) {
			velocity += side * 256.0f;
			velocity.z += 32.0f;
			spawnArgs.SetInt( "probe_strafe_at", gameLocal.time + 3000 + gameLocal.random.RandomInt( 501 ) );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "PROBE_STRAFE actor=%s clearance=%.3f\n", GetName( ), clearance.fraction );
		}
		return;
	}
	const idVec3 destination = target.GetPhysics( )->GetOrigin( );
	idVec3		 direction	 = destination - origin;
	if ( !jk2::ProbeAdvances( direction.ToVec2( ).LengthSqr( ) ) ) {
		return;
	}
	if ( !visible ) {
		aasPath_t path;
		const int from = PointReachableAreaNum( origin );
		const int to   = PointReachableAreaNum( destination );
		if ( !from || !to || !PathToGoal( path, from, origin, to, destination ) ) {
			return;
		}
		direction = path.moveGoal - origin;
		spawnArgs.SetFloat( "lastPathYaw", direction.ToYaw( ) );
	}
	direction.Normalize( );
	velocity += direction * ( 10.0f + 5.0f * skill );
}

void jkxImperialProbe::AdjustFlySpeed( idVec3 &velocity ) {
	if ( health <= 0 || !move.fl.moving || !move.goalEntity || !move.goalEntity->spawnArgs.FindKey( "navgoal_name" ) ) {
		idAI::AdjustFlySpeed( velocity );
		return;
	}
	// NPC_ApplyScriptFlags can override the walking request made in ImperialProbe_Patrol.
	const bool run = move.fl.noWalk;
	move.speed	   = spawnArgs.GetFloat( run ? "script_run_speed" : "script_walk_speed",
										 spawnArgs.GetString( run ? "runSpeed" : "walkSpeed" ) );
	idAI::AdjustFlySpeed( velocity );
	const idVec3 travel = move.seekPos - physicsObj.GetOrigin( );
	if ( travel.ToVec2( ).LengthSqr( ) > 0.0f ) {
		spawnArgs.SetFloat( "lastPathYaw", travel.ToYaw( ) );
	}
	if ( travel.z != 0.0f ) {
		velocity.z = jk2::ProbeRouteHeight( travel.z );
	}
}

void jkxImperialProbe::ThinkNPC( ) {
	UpdateMotor( health > 0 && move.fl.moving );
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
				StartSound( "snd_probe_anger", SND_CHANNEL_VOICE, 0, false, NULL );
				spawnArgs.SetInt( "angerNoise", gameLocal.time + 2000 + gameLocal.random.RandomInt( 2001 ) );
			}
		}
		if ( !target ) {
			if ( !look && spawnArgs.GetBool( "probe_drop" ) ) {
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
			if ( !move.goalEntity && !move.fl.moving ) {
				if ( gameLocal.time >= spawnArgs.GetInt( "probe_decide_at" ) ) {
					spawnArgs.SetInt( "probe_decide_at", gameLocal.time + 100 );
					idVec3 velocity = physicsObj.GetLinearVelocity( );
					for ( int axis = 0; axis < 3; ++axis ) {
						velocity[ axis ] = jk2::ProbeDecay( velocity[ axis ] );
					}
					physicsObj.SetLinearVelocity( velocity );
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
		velocity.x		= jk2::ProbeDecay( velocity.x );
		velocity.y		= jk2::ProbeDecay( velocity.y );
		velocity.z =
			jk2::ProbeCombatHeight( velocity.z, target->GetPhysics( )->GetOrigin( ).z - physicsObj.GetOrigin( ).z );
		Chatter( true );
		const bool visible = CanSee( target, false );
		const bool chase   = !spawnArgs.GetBool( "no_enemy_chase" );
		const int  skill   = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
		if ( jk2::ProbeMayShoot( visible, chase ) ) {
			TurnToward( target->GetPhysics( )->GetOrigin( ) );
			if ( !spawnArgs.GetBool( "no_ranged_fire" ) &&
				 jkx::TimerDone( spawnArgs, "attackDelay", gameLocal.time ) ) {
				const int minimum = jk2::ProbeDelayMinimum( skill );
				const int maximum = jk2::ProbeDelayMaximum( skill );
				spawnArgs.SetInt( "attackDelay",
								  gameLocal.time + minimum + gameLocal.random.RandomInt( maximum - minimum + 1 ) );
				FireBlaster( *static_cast<idActor *>( target ), skill );
			}
		}
		if ( chase ) {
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
	StopSound( SND_CHANNEL_BODY, false );
	StopSound( SND_CHANNEL_VOICE, false );
	const idVec3 origin = physicsObj.GetOrigin( ) + idVec3( 0, 0, 50 );
	gameLocal.PlayEffect( spawnArgs, "fx_probe_death", origin, idVec3( 0, 0, 1 ).ToMat3( ) );
	int soundLength = 0;
	StartSound( "snd_probe_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	GetPhysics( )->SetContents( 0 );
	Hide( );
	PostEventMS( &EV_Remove, Max( 1000, soundLength ) );
}
