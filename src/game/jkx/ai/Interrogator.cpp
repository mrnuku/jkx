#include "../../Game_local.h"
#include "Interrogator.h"
#include "DroidDeath.h"
#include "../weapon/SaberBlade.h"
#include "FlyingDroid.inl"
#include "ImperialProbe.h"
#include "Motor.inl"

// Copyright (C) 2026 DarkMatter Productions

// Raven/OpenJK AI_Interrogator.cpp and NPC_spawn.cpp at 260c59c2907187af555a676fe0cc798893bf7757.
// Source behavior attribution: Raven Software, Activision and OpenJK contributors.


CLASS_DECLARATION( jkxNPC, jkxInterrogator )
END_CLASS

void jkxInterrogator::Spawn( ) {
	if ( gameLocal.world == NULL ||
		 ( gameLocal.isMultiplayer ? GetGameTitle( ) != jkx::GAME_JK3
								   : jkx::CampaignTitle( GetGameTitle( ), false ) == jkx::TITLE_UNSET ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( !gameLocal.isMultiplayer ) {
		health = jkx::ProbeHealth( spawnArgs.GetInt( "health", "100" ), spawnArgs.GetInt( "map_health" ),
								   jkx::FlyingSkill( ) );
	}
	SetMoveType( MOVETYPE_FLY );
	idAnimator *animator = GetAnimator( );
	const int	idle	 = animator->GetAnim( "idle" );
	if ( idle != 0 ) {
		animator->CycleAnim( ANIMCHANNEL_ALL, idle, gameLocal.time, 0 );
	}
	if ( !gameLocal.isMultiplayer ) {
		jkx::UpdateHoverSP( *this, 1, "snd_interrogator_hover" );
	}
}

bool jkxInterrogator::CheckActions( ) {
	return false;
}

void jkxInterrogator::OnEnemyChange( idEntity *oldEnemy ) {
	idAI::OnEnemyChange( oldEnemy );
	if ( GetEnemy( ) != NULL && GetEnemy( ) != oldEnemy ) {
		if ( *spawnArgs.GetString( "snd_interrogator_anger" ) ) {
			StartSound( "snd_interrogator_anger", SND_CHANNEL_VOICE, 0, gameLocal.isMultiplayer, NULL );
		}
		spawnArgs.SetInt( "interrogator_chatter_at", gameLocal.time + 4000 );
	}
}

void jkxInterrogator::PartsMove( ) {
	int syringe = spawnArgs.GetInt( "syringe" );
	int scalpel = spawnArgs.GetInt( "scalpel" );
	if ( jkx::TimerDone( spawnArgs, "syringeDelay", gameLocal.time ) ) {
		if ( syringe < 60 || syringe > 300 ) {
			syringe += DecisionDelay( -20, 20 );
		} else {
			syringe = ( syringe > 180 ? 300 : 0 ) + DecisionDelay( 0, 60 );
		}
		spawnArgs.SetInt( "syringe", syringe );
		spawnArgs.SetInt( "syringeDelay", gameLocal.time + DecisionDelay( 100, 1000 ) );
	}
	if ( jkx::TimerDone( spawnArgs, "scalpelDelay", gameLocal.time ) ) {
		bool down = spawnArgs.GetBool( "bladeDown" );
		scalpel	  = jkx::ScalpelStroke( scalpel, down );
		spawnArgs.SetBool( "bladeDown", down );
		if ( !scalpel ) {
			spawnArgs.SetInt( "scalpelDelay", gameLocal.time + DecisionDelay( 100, 1000 ) );
		}
		spawnArgs.SetInt( "scalpel", scalpel );
	}
	syringe = int( idMath::AngleNormalize360( syringe ) );
	spawnArgs.SetInt( "syringe", syringe );
	const int claw = ( spawnArgs.GetInt( "claw" ) + DecisionDelay( 10, 30 ) ) % 360;
	spawnArgs.SetInt( "claw", claw );
	droidEye.Set( syringe, scalpel, claw );
	ApplyTools( );
	if ( gameLocal.isMultiplayer ) {
		SendDroidPoseJK3MP( -1 );
	}
}

void jkxInterrogator::ApplyToolsJK3MP( ) {
	ApplyTools( );
}

void jkxInterrogator::ApplyTools( ) {
	const float	   syringe	= droidEye[ 0 ];
	const float	   scalpel	= droidEye[ 1 ];
	const float	   claw		= droidEye[ 2 ];
	const char	  *names[]	= { "left_arm", "right_arm", "claw" };
	const idAngles angles[] = { idAngles( 0, syringe, 0 ), idAngles( scalpel, 0, 0 ), idAngles( 0, claw, 0 ) };
	for ( int i = 0; i < 3; ++i ) {
		const jointHandle_t joint = GetAnimator( )->GetJointHandle( names[ i ] );
		if ( joint != INVALID_JOINT ) {
			GetAnimator( )->SetJointAxis( joint, JOINTMOD_LOCAL, angles[ i ].ToMat3( ) );
		}
	}
}

void jkxInterrogator::Hunt( const idVec3 &origin, idEntity &target, const idVec3 &targetOrigin, bool inRange,
							bool visible ) {
	PartsMove( );
	idVec3 velocity = physicsObj.GetLinearVelocity( );
	if ( jkx::AirborneStrafe( visible, gameLocal.time, spawnArgs.GetInt( "interrogator_strafe_at" ) ) ) {
		const float lift = jkx::InterrogatorLift( targetOrigin.z + 32.0f - origin.z );
		if ( jkx::ProbeCanStrafe(
				 jkx::StrafeDroid( *this, viewAxis[ 1 ], velocity, "interrogator_strafe_at", 32.0f, lift ) ) ) {
			physicsObj.SetLinearVelocity( velocity );
			return;
		}
	}
	// Unlike the sentry, a blocked sidestep still allows an advance.
	if ( !inRange ) {
		idVec3 direction = targetOrigin - origin;
		if ( !visible && !gameLocal.isMultiplayer && AcademyBehavior( ) ) {
			MoveToEntity( &target, 12 );
			return;
		}
		if ( visible || jkx::FlyingRoute( *this, target, direction ) ) {
			direction.Normalize( );
			physicsObj.SetLinearVelocity( velocity + direction * ( 10.0f + 2.0f * jkx::FlyingSkill( ) ) );
		}
	}
}

void jkxInterrogator::AdjustFlySpeed( idVec3 &velocity ) {
	if ( gameLocal.isMultiplayer || health <= 0 || aifl.scripted || !jkx::DroidFlightOrderSP( spawnArgs ) ||
		 ForcedMarch( ) || move.moveCommand == MOVE_SLIDE_TO_POSITION ) {
		idAI::AdjustFlySpeed( velocity );
		return;
	}
	if ( move.fl.moving && move.goalEntity ) {
		idAI::AdjustFlySpeed( velocity );
		velocity.z =
			jkx::FlightStepHeight( physicsObj.GetLinearVelocity( ).z, move.seekPos.z - physicsObj.GetOrigin( ).z );
	} else {
		// The decision tick already applied friction and hover. Keep that command until the next one.
		velocity = physicsObj.GetLinearVelocity( );
	}
}

void jkxInterrogator::ThinkNPC( ) {
	idAI::Think( );
	jkx::UpdateHoverSP( *this, 1, "snd_interrogator_hover" );
	if ( health <= 0 || IsHidden( ) || gameLocal.inCinematic || aifl.scripted || CinematicOwnsBehavior( ) ||
		 ForcedMarch( ) || !jkx::DroidFlightOrderSP( spawnArgs ) || move.moveType != MOVETYPE_FLY || IsFrozenSolid( ) ||
		 gameLocal.time < spawnArgs.GetInt( "interrogator_hunt_at" ) ) {
		return;
	}
	spawnArgs.SetInt( "interrogator_hunt_at", gameLocal.time + 100 );
	Decide( );
}

void jkxInterrogator::BehaviorJK3MP( ) {
	if ( !spawnArgs.GetBool( "interrogator_motor" ) ) {
		StartSound( "snd_interrogator_hover", SND_CHANNEL_BODY, 0, true, NULL );
		spawnArgs.SetBool( "interrogator_motor", true );
	}
	Decide( );
}

void jkxInterrogator::Decide( ) {
	const bool arena  = gameLocal.isMultiplayer;
	idEntity  *target = GetEnemy( );
	if ( target && !( arena ? CheckEnemyJK3MP( false ) : CheckEnemySP( ) ) ) {
		ClearEnemy( );
	}
	target = GetEnemy( );
	if ( !target && !combat.fl.ignoreEnemies && ( arena ? InfantryPatrolJK3MP( ) : CheckPlayerTeamStealth( ) ) ) {
		return;
	}
	jkx::HoverDroid( *this, move.goalEntity.GetEntity( ), target, false );
	if ( !target || !target->IsType( idActor::Type ) || combat.fl.ignoreEnemies ) {
		if ( arena ) {
			IdleJK3MP( );
		}
		return;
	}
	if ( !combat.fl.noChatter && jkx::TimerDone( spawnArgs, "interrogator_chatter_at", gameLocal.time ) &&
		 jkx::TimerDone( spawnArgs, "angerNoise", gameLocal.time ) ) {
		const int	cue = DecisionDelay( 1, 3 );
		const char *key = va( "snd_interrogator_talk%d", cue );
		if ( *spawnArgs.GetString( key ) ) {
			StartSound( key, SND_CHANNEL_VOICE, 0, arena, NULL );
		}
		spawnArgs.SetInt( "interrogator_chatter_at", gameLocal.time + DecisionDelay( 4000, 10000 ) );
	}
	const idVec3 origin		  = jkx::OutcastActorOrigin( *this );
	const idVec3 targetOrigin = jkx::OutcastActorOrigin( *static_cast<idActor *>( target ) );
	const bool visible = arena ? CanSee( target, false ) : TargetVisibleSP( *static_cast<idActor *>( target ), false );
	const bool inRange = jkx::InjectionRange( visible, origin.Dist2XY( targetOrigin ) );
	const bool chase   = arena ? spawnArgs.GetBool( "chaseEnemies", "1" ) : !spawnArgs.GetBool( "no_enemy_chase" );
	TurnToward( targetOrigin );
	if ( chase ) {
		Hunt( origin, *target, targetOrigin, inRange, visible );
	}
	if ( !inRange ) {
		return;
	}
	const idBounds bounds = target->GetPhysics( )->GetAbsBounds( );
	if ( jkx::InjectionHeight( origin.z, physicsObj.GetAbsBounds( )[ 0 ].z, bounds[ 0 ].z, bounds[ 1 ].z ) &&
		 !spawnArgs.GetBool( "no_ranged_fire" ) &&
		 jkx::TimerDone( spawnArgs, "interrogator_attack_at", gameLocal.time ) ) {
		spawnArgs.SetInt( "interrogator_attack_at", gameLocal.time + DecisionDelay( 500, 3000 ) );
		if ( arena ) {
			// The server version omits campaign poison and the drugged view event.
			target->Damage( this, this, vec3_origin, "damage_interrogator_melee", 1.0f, INVALID_JOINT );
		} else {
			target->ApplyInterrogatorInjection( this );
		}
		StartSound( "snd_interrogator_inject", SND_CHANNEL_WEAPON, 0, arena, NULL );
	}
	// Interrogator_Melee runs a second hunt even during the injection cooldown.
	if ( chase && GetEnemy( ) == target ) {
		Hunt( origin, *target, targetOrigin, true, visible );
	}
}

void jkxInterrogator::OnDeath( ) {
	idAI::OnDeath( );
	spawnArgs.Delete( "hoverPlaying" );
	StopSound( SND_CHANNEL_BODY, gameLocal.isMultiplayer );
	StopSound( SND_CHANNEL_VOICE, gameLocal.isMultiplayer );
	if ( !gameLocal.isMultiplayer ) {
		DeathEffect( );
	}
}

void jkxInterrogator::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	const bool fall = !gameLocal.isMultiplayer && !aifl.dead;
	jkxNPC::Killed( inflictor, attacker, damage, dir, location );
	if ( fall && aifl.dead && GetPhysics( ) == &physicsObj ) {
		// Native death setup can clear velocity. Apply the campaign fall after that handoff.
		SetMoveType( MOVETYPE_DEAD );
		const int x = DecisionDelay( -20, -10 );
		const int y = DecisionDelay( -20, -10 );
		physicsObj.SetLinearVelocity( idVec3( x, y, -100 ) );
	}
}

void jkxInterrogator::DeathJK3MP( ) {
	DeathEffect( );
}

void jkxInterrogator::DeathEffect( ) {
	const idVec3 origin = jkx::OutcastActorOrigin( *this ) + idVec3( 0, 0, jkx::HeavyDroidDeathOffset( ) );
	gameLocal.PlayEffect( spawnArgs, "fx_interrogator_death", origin, idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin,
						  gameLocal.isMultiplayer );
	StartSound( "snd_interrogator_death", SND_CHANNEL_ANY, 0, gameLocal.isMultiplayer, NULL );
}
