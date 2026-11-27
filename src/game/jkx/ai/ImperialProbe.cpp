#include "../../Game_local.h"
#include "../../Projectile.h"
#include "ImperialProbe.h"
#include "ProbeFlight.h"

// Copyright (C) 2026 DarkMatter Productions

// Raven/OpenJK AI_ImperialProbe.cpp and NPC_spawn.cpp at 260c59c2907187af555a676fe0cc798893bf7757.
// Source behavior attribution: Raven Software, Activision and OpenJK contributors.


CLASS_DECLARATION( jkxNPC, jkxImperialProbe )
END_CLASS

void jkxImperialProbe::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int baseHealth = spawnArgs.GetInt( "health", "200" );
	health				 = baseHealth + baseHealth / 4 * skill;
	SetMoveType( MOVETYPE_FLY );
	SetFlightClip( "idle" );
}

bool jkxImperialProbe::CheckActions( ) {
	return false;
}

bool jkxImperialProbe::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction,
							 int location ) {
	const bool reacted = idAI::Pain( inflictor, attacker, damage, direction, location );
	if ( reacted && health > 0 && !aifl.scripted ) {
		idAnimator *animator  = GetAnimator( );
		const int	animation = animator->GetAnim( "pain" );
		if ( animation != 0 ) {
			animator->PlayAnim( ANIMCHANNEL_ALL, animation, gameLocal.time, 0 );
			spawnArgs.SetInt( "probe_pain_until", gameLocal.time + animator->AnimLength( animation ) );
			spawnArgs.Delete( "probe_clip" );
		}
	}
	return reacted;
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

void jkxImperialProbe::OnEnemyChange( idEntity *oldEnemy ) {
	idAI::OnEnemyChange( oldEnemy );
	if ( GetEnemy( ) != NULL && GetEnemy( ) != oldEnemy ) {
		StartSound( "snd_probe_anger", SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "probe_chatter_at", gameLocal.time + 2000 + gameLocal.random.RandomInt( 2001 ) );
	}
}

bool jkxImperialProbe::FireBolt( idActor &target, int skill ) {
	idVec3				muzzle;
	idMat3				axis;
	const jointHandle_t joint = GetAnimator( )->GetJointHandle( spawnArgs.GetString( "probe_muzzle_joint" ) );
	if ( joint == INVALID_JOINT || !GetJointWorldTransform( joint, gameLocal.time, muzzle, axis ) ) {
		return false;
	}
	muzzle += spawnArgs.GetVector( "probe_muzzle_offset" ) * axis;
	idVec3 aim = target.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	aim.x += gameLocal.random.RandomInt( 11 );
	aim.y += gameLocal.random.RandomInt( 11 );
	idVec3 direction = aim - muzzle;
	if ( direction.Normalize( ) == 0.0f ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, muzzle, aim, MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP, this );
	if ( trace.fraction < 1.0f && trace.c.entityNum != target.entityNumber ) {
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
	if ( combat.fl.noChatter || gameLocal.time < spawnArgs.GetInt( "probe_chatter_at" ) ) {
		return;
	}
	StartSound( va( "snd_probe_talk%d", 1 + gameLocal.random.RandomInt( 3 ) ), SND_CHANNEL_VOICE, 0, false, NULL );
	const int delay = engaged ? 4000 + gameLocal.random.RandomInt( 6001 ) : 2000 + gameLocal.random.RandomInt( 2001 );
	spawnArgs.SetInt( "probe_chatter_at", gameLocal.time + delay );
}

void jkxImperialProbe::Hunt( idActor &target, bool visible, idVec3 &velocity, int skill ) {
	const idVec3 origin = physicsObj.GetOrigin( );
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
	}
	direction.Normalize( );
	velocity += direction * ( 10.0f + 5.0f * skill );
}

void jkxImperialProbe::ThinkNPC( ) {
	if ( health <= 0 || IsHidden( ) || gameLocal.inCinematic || !UsesProbeBehavior( ) || IsFrozenSolid( ) ) {
		jkxNPC::ThinkNPC( );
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
			CheckForEnemy( true, true );
			target = GetEnemy( );
		}
		if ( !target ) {
			if ( look ) {
				Chatter( false );
				if ( move.goalEntity && !spawnArgs.GetBool( "probe_motor" ) ) {
					StartSound( "snd_probe_hover", SND_CHANNEL_BODY, 0, false, NULL );
					spawnArgs.SetBool( "probe_motor", true );
				}
			}
			jkxNPC::ThinkNPC( );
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
		if ( visible || !chase ) {
			TurnToward( target->GetPhysics( )->GetOrigin( ) );
			if ( !spawnArgs.GetBool( "no_ranged_fire" ) && gameLocal.time >= spawnArgs.GetInt( "probe_attack_at" ) ) {
				const int minimum[] = { 500, 300, 500 };
				const int maximum[] = { 3000, 1500, 2000 };
				spawnArgs.SetInt( "probe_attack_at",
								  gameLocal.time + minimum[ skill ] +
									  gameLocal.random.RandomInt( maximum[ skill ] - minimum[ skill ] + 1 ) );
				FireBolt( *static_cast<idActor *>( target ), skill );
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
	Turn( );
	physicsObj.UseFlyMove( true );
	physicsObj.UseVelocityMove( false );
	physicsObj.SetDelta( vec3_origin );
	idAnimatedEntity::Think( );
	TouchTriggers( );
}

void jkxImperialProbe::OnDeath( ) {
	idAI::OnDeath( );
	StopSound( SND_CHANNEL_BODY, false );
	StopSound( SND_CHANNEL_VOICE, false );
	const idVec3 origin = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	gameLocal.PlayEffect( spawnArgs, "fx_probe_death", origin, GetPhysics( )->GetAxis( ) );
	int soundLength = 0;
	StartSound( "snd_probe_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	GetPhysics( )->SetContents( 0 );
	Hide( );
	PostEventMS( &EV_Remove, Max( 1000, soundLength ) );
}
