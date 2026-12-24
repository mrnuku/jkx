#include "../../Game_local.h"
#include "Interrogator.h"
#include "DroidDeath.h"
#include "../weapon/SaberBlade.h"
#include "ProbeFlight.h"
#include "ImperialProbe.h"

// Copyright (C) 2026 DarkMatter Productions

// Raven/OpenJK AI_Interrogator.cpp and NPC_spawn.cpp at 260c59c2907187af555a676fe0cc798893bf7757.
// Source behavior attribution: Raven Software, Activision and OpenJK contributors.


static const float INTERROGATOR_REACH = 64.0f;


CLASS_DECLARATION( jkxNPC, jkxInterrogator )
END_CLASS

void jkxInterrogator::Spawn( ) {
	if ( gameLocal.world == NULL ||
		 jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int baseHealth = spawnArgs.GetInt( "health", "100" );
	health				 = jkx::ProbeHealth( baseHealth, spawnArgs.GetInt( "map_health" ), skill );
	SetMoveType( MOVETYPE_FLY );
	idAnimator *animator = GetAnimator( );
	const int	idle	 = animator->GetAnim( "idle" );
	if ( idle != 0 ) {
		animator->CycleAnim( ANIMCHANNEL_ALL, idle, gameLocal.time, 0 );
	}
	StartSound( "snd_interrogator_hover", SND_CHANNEL_BODY, 0, false, NULL );
}

bool jkxInterrogator::CheckActions( ) {
	return false;
}

void jkxInterrogator::OnEnemyChange( idEntity *oldEnemy ) {
	idAI::OnEnemyChange( oldEnemy );
	if ( GetEnemy( ) != NULL && GetEnemy( ) != oldEnemy ) {
		StartSound( "snd_interrogator_anger", SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "interrogator_chatter_at", gameLocal.time + 4000 );
	}
}

void jkxInterrogator::PartsMove( ) {
	int syringe = spawnArgs.GetInt( "syringe" );
	int scalpel = spawnArgs.GetInt( "scalpel" );
	if ( gameLocal.time >= spawnArgs.GetInt( "syringeDelay" ) ) {
		if ( syringe < 60 || syringe > 300 ) {
			syringe += gameLocal.random.RandomInt( 41 ) - 20;
		} else {
			syringe = ( syringe > 180 ? 300 : 0 ) + gameLocal.random.RandomInt( 61 );
		}
		spawnArgs.SetInt( "syringe", syringe );
		spawnArgs.SetInt( "syringeDelay", gameLocal.time + 100 + gameLocal.random.RandomInt( 901 ) );
	}
	if ( gameLocal.time >= spawnArgs.GetInt( "scalpelDelay" ) ) {
		// Raven normalizes 360 to zero before the next downward stroke.
		if ( spawnArgs.GetBool( "bladeDown" ) ) {
			scalpel -= 30;
			if ( scalpel < 180 ) {
				scalpel = 180;
				spawnArgs.SetBool( "bladeDown", false );
			}
		} else {
			scalpel += 30;
			if ( scalpel >= 360 ) {
				scalpel = 360;
				spawnArgs.SetBool( "bladeDown", true );
				spawnArgs.SetInt( "scalpelDelay", gameLocal.time + 100 + gameLocal.random.RandomInt( 901 ) );
			}
		}
		scalpel = int( idMath::AngleNormalize360( scalpel ) );
		spawnArgs.SetInt( "scalpel", scalpel );
	}
	syringe = int( idMath::AngleNormalize360( syringe ) );
	spawnArgs.SetInt( "syringe", syringe );
	const int claw = ( spawnArgs.GetInt( "claw" ) + 10 + gameLocal.random.RandomInt( 21 ) ) % 360;
	spawnArgs.SetInt( "claw", claw );
	const char	  *names[]	= { "left_arm", "right_arm", "claw" };
	const idAngles angles[] = { idAngles( 0, syringe, 0 ), idAngles( scalpel, 0, 0 ), idAngles( 0, claw, 0 ) };
	for ( int i = 0; i < 3; ++i ) {
		const jointHandle_t joint = GetAnimator( )->GetJointHandle( names[ i ] );
		if ( joint != INVALID_JOINT ) {
			GetAnimator( )->SetJointAxis( joint, JOINTMOD_LOCAL, angles[ i ].ToMat3( ) );
		}
	}
}

void jkxInterrogator::Hunt( const idVec3 &origin, idEntity &target, const idVec3 &targetOrigin, bool inRange ) {
	PartsMove( );
	const bool visible	= IsEnemyVisible( );
	idVec3	   velocity = physicsObj.GetLinearVelocity( );
	velocity.x			= jkx::ProbeDecay( velocity.x );
	velocity.y			= jkx::ProbeDecay( velocity.y );
	velocity.z = jkx::ProbeCombatHeight( velocity.z, target.GetPhysics( )->GetAbsBounds( )[ 1 ].z - origin.z, 16, 2 );
	if ( visible && gameLocal.time > spawnArgs.GetInt( "interrogator_strafe_at" ) ) {
		const float difference = targetOrigin.z + 32.0f - origin.z;
		const float lift	   = idMath::Fabs( difference ) > 8.0f ? ( difference < 0 ? -2.0f : 2.0f ) : difference;
		if ( jkx::ProbeCanStrafe(
				 jkx::StrafeDroidSP( *this, viewAxis[ 1 ], velocity, "interrogator_strafe_at", 32.0f, lift ) ) ) {
			physicsObj.SetLinearVelocity( velocity );
			return;
		}
	}
	if ( !inRange ) {
		idVec3 direction = targetOrigin - origin;
		if ( !visible && AcademyBehavior( ) ) {
			MoveToEntity( &target, 12 );
			return;
		}
		if ( visible || FlightRouteJK2( target, direction ) ) {
			direction.Normalize( );
			velocity += direction * ( 10.0f + 2.0f * idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) );
		}
	}
	physicsObj.SetLinearVelocity( velocity );
}

void jkxInterrogator::ThinkNPC( ) {
	idAI::Think( );
	if ( health <= 0 || IsHidden( ) || gameLocal.inCinematic || aifl.scripted || CinematicOwnsBehavior( ) ||
		 ForcedMarch( ) || !jkx::DroidFlightOrderSP( spawnArgs ) || move.moveType != MOVETYPE_FLY ) {
		return;
	}
	if ( !combat.fl.noChatter && gameLocal.time >= spawnArgs.GetInt( "interrogator_chatter_at" ) ) {
		const int cue = 1 + gameLocal.random.RandomInt( 3 );
		StartSound( va( "snd_interrogator_talk%d", cue ), SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "interrogator_chatter_at", gameLocal.time + 4000 + gameLocal.random.RandomInt( 6001 ) );
	}
	idEntity *target = GetEnemy( );
	if ( target == NULL || target->health <= 0 || !target->IsType( idActor::Type ) || combat.fl.ignoreEnemies ) {
		if ( move.moveCommand == MOVE_TO_POSITION ) {
			StopMove( MOVE_STATUS_DONE );
		}
		return;
	}
	const idVec3 origin		  = physicsObj.GetOrigin( );
	const idVec3 targetOrigin = target->GetPhysics( )->GetOrigin( );
	TurnToward( targetOrigin );
	const bool inRange	  = ( targetOrigin - origin ).ToVec2( ).LengthSqr( ) <= INTERROGATOR_REACH * INTERROGATOR_REACH;
	const idBounds bounds = target->GetPhysics( )->GetAbsBounds( );
	const bool inHeight	  = origin.z >= bounds[ 0 ].z && origin.z + physicsObj.GetBounds( )[ 0 ].z + 8 < bounds[ 1 ].z;
	if ( !spawnArgs.GetBool( "no_enemy_chase" ) && gameLocal.time >= spawnArgs.GetInt( "interrogator_hunt_at" ) ) {
		spawnArgs.SetInt( "interrogator_hunt_at", gameLocal.time + 100 );
		Hunt( origin, *target, targetOrigin, inRange );
	} else if ( move.moveCommand == MOVE_TO_POSITION ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( !IsEnemyVisible( ) || !inRange || !inHeight || spawnArgs.GetBool( "no_ranged_fire" ) ||
		 gameLocal.time < spawnArgs.GetInt( "interrogator_attack_at" ) ) {
		return;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, origin, bounds.GetCenter( ), MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP,
						  this );
	if ( trace.fraction < 1.0f && trace.c.entityNum != target->entityNumber ) {
		return;
	}
	spawnArgs.SetInt( "interrogator_attack_at", gameLocal.time + 500 + gameLocal.random.RandomInt( 2501 ) );
	StartSound( "snd_interrogator_inject", SND_CHANNEL_WEAPON, 0, false, NULL );
	target->ApplyInterrogatorInjection( this );
}

void jkxInterrogator::OnDeath( ) {
	idAI::OnDeath( );
	StopSound( SND_CHANNEL_BODY, false );
	StopSound( SND_CHANNEL_VOICE, false );
	// Both player_die implementations dispatch Interrogator_die directly.
	SetMoveType( MOVETYPE_DEAD );
	idVec3 fall;
	fall.x = gameLocal.random.RandomInt( 11 ) - 20;
	fall.y = gameLocal.random.RandomInt( 11 ) - 20;
	fall.z = -100;
	physicsObj.SetLinearVelocity( fall );
	const idVec3 origin = jkx::OutcastActorOrigin( *this ) + idVec3( 0, 0, jkx::HeavyDroidDeathOffset( ) );
	gameLocal.PlayEffect( spawnArgs, "fx_interrogator_death", origin, idVec3( 0, 0, 1 ).ToMat3( ) );
	int soundLength = 0;
	StartSound( "snd_interrogator_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	GetPhysics( )->SetContents( CONTENTS_CORPSE );
	PostEventMS( &EV_Remove, Max( 1000, soundLength ) );
}
