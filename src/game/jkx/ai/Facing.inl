// Copyright (C) 2026 JKX
#include "Facing.h"
#include "JediTactics.h"
#include "../weapon/ForceSpeed.h"
#include "../mp/Animation.h"

// idAI owns the turn request and movement axes. Raven's NPC_UpdateAngles
// consumes that request once per command, independently of render cadence.
bool jkxNPC::UpdateAngles( ) {
	if ( GetGameTitle( ) == jkx::TITLE_UNSET || ( gameLocal.isMultiplayer && GetGameTitle( ) != jkx::GAME_JK3 ) ||
		 health <= 0 || spawnArgs.GetBool( "playerControlled" ) ) {
		return false;
	}
	const int next = spawnArgs.GetInt( "nextFacingCommand", "-1" );
	if ( gameLocal.time < next ) {
		return true;
	}
	// Keep the remainder on native frames shorter than one Raven command.
	spawnArgs.SetInt( "nextFacingCommand", ( next < 0 || gameLocal.time - next >= 50 ? gameLocal.time : next ) + 50 );
	const bool			campaign = AcademyBehavior( );
	const char		   *kind	 = spawnArgs.GetString( "npc_class" );
	const bool			rocket	 = campaign && !idStr::Icmp( kind, "rockettrooper" );
	const char		   *attack	 = spawnArgs.GetString( "weapon_attack" );
	const jkx::weapon_t weapon	 = jkxWeaponFire::Equipped( *this );
	const bool	fast  = campaign && enemy.ent && !spawnArgs.GetBool( "no_groups" ) && !vehicleController.IsDriving( ) &&
						idStr::Icmp( kind, "vehicle" ) && jkx::FastAimJK3SP( weapon );
	const float scale = weapon == jkx::weapon_t::WP_SABER ? jkx::ForceMovementRate( *this ) : 1.0f;
	const float step  = jkx::FacingStep( spawnArgs.GetFloat( "turn_rate", "90" ), spawnArgs.GetBool( "emplaced" ),
										 rocket && !enemy.ent, scale, fast );
	idVec3		point;
	bool		face = GetWatchPoint( point );
	if ( !face ) {
		const bool combatFacing = gameLocal.isMultiplayer && jkx::ArenaBeast( kind ) &&
								  ( move.moveCommand == MOVE_TO_ENEMY || move.moveCommand == MOVE_NONE );
		const bool tracking		= spawnArgs.GetBool( "track_ranged_target" ) && !spawnArgs.GetBool( "force_fire" );
		idEntity  *target		= NULL;
		if ( move.moveCommand == MOVE_FACE_ENTITY ) {
			target = move.goalEntity.GetEntity( );
		} else if ( enemy.ent && !combat.fl.ignoreEnemies && !spawnArgs.GetBool( "noFaceEnemy" ) &&
					( move.moveCommand == MOVE_FACE_ENEMY ||
					  ( !aifl.scripted && IsEnemyVisible( ) && ( combatFacing || tracking ) ) ) ) {
			target = enemy.ent.GetEntity( );
		}
		if ( target ) {
			point = target->IsType( idActor::Type ) ? jk2::ActorHeadSpot( *static_cast<idActor *>( target ) )
													: target->GetPhysics( )->GetOrigin( );
			face  = true;
		}
	}
	float pitchError = 0;
	if ( face ) {
		idVec3 origin;
		if ( ( GetGameTitle( ) == jkx::GAME_JK3 && jkx::ArenaBeast( kind ) ) ||
			 ( campaign && !idStr::Icmp( kind, "sand_creature" ) ) ) {
			origin = jkx::OutcastActorOrigin( *this );
			origin.z += ( physicsObj.GetAbsBounds( )[ 1 ].z - origin.z ) * 0.75f;
		} else if ( !idStr::Icmp( kind, "galakmech" ) ) {
			origin = InfantryMuzzle( attack );
		} else {
			origin = jk2::ActorHeadSpot( *this );
			if ( rocket ) {
				point.z -= 32;
			}
		}
		idAngles target = ( point - origin ).ToAngles( );
		target.Normalize360( );
		if ( enemy.ent && !idStr::Icmp( enemy.ent->spawnArgs.GetString( "npc_class" ), "atst" ) ) {
			// Raven gives the walker a deliberately imprecise tracking point.
			target.yaw += gameLocal.random.CRandomFloat( ) * 5 + idMath::Sin( gameLocal.time * 0.004f ) * 7;
			target.pitch += gameLocal.random.CRandomFloat( ) * 2;
		}
		move.ideal_yaw = idMath::AngleNormalize180( target.yaw );
		pitchError	   = idMath::AngleDelta( lookAng.pitch, target.pitch );
		lookAng.pitch  = idMath::AngleNormalize180( jk2::JediFacingCommand( target.pitch, pitchError, step ) );
	}
	if ( gameLocal.isMultiplayer ) {
		// Academy's server assigns TID_ANGLE_FACE even though the SET itself
		// leaves the desired angles alone. Test the NPC's own incoming command.
		if ( gameLocal.isServer && spawnArgs.GetInt( "face_pending" ) > 0 &&
			 jkx::FacingExactSP( idMath::AngleDelta( move.current_yaw, move.ideal_yaw ), pitchError ) ) {
			spawnArgs.Delete( "face_pending" );
		}
	} else if ( spawnArgs.GetInt( "face_thread" ) ) {
		// NPC_UpdateAngles completes TID_ANGLE_FACE on the first exact
		// command. A watch target can take over either requested angle.
		const float pitch = -spawnArgs.GetFloat( "view_pitch" );
		// SDK head focus smooths independently after the movement command.
		// Do not feed that visual interpolation back into the script wait.
		float		command;
		const float error = !face && spawnArgs.GetFloat( "face_pitch_command", "0", command )
								? idMath::AngleDelta( command, pitch )
								: 0;
		if ( jkx::FacingExactSP( idMath::AngleDelta( move.current_yaw, move.ideal_yaw ), error ) ) {
			spawnArgs.Delete( "face_thread" );
			spawnArgs.Delete( "face_pitch_command" );
		} else if ( error ) {
			lookAng.pitch = idMath::AngleNormalize180( jk2::JediFacingCommand( pitch, error, step ) );
			spawnArgs.SetFloat( "face_pitch_command", lookAng.pitch );
		}
	}
	// NPC_KeepCurrentFacing leaves an unrequested axis alone. In particular
	// don't quantize the current heading again while waiting at the goal.
	if ( move.ideal_yaw != move.current_yaw ) {
		const float yaw	 = idMath::AngleNormalize360( move.ideal_yaw );
		move.current_yaw = idMath::AngleNormalize180(
			jk2::JediFacingCommand( yaw, idMath::AngleDelta( move.current_yaw, yaw ), step ) );
	}
	move.turnVel = 0;
	return true;
}

const char *jkxNPC::ForwardGaitJK3MP( const char *clip ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 ) {
		return clip;
	}
	// Arena humanoids share the player animation bank and its Motion
	// joint. Wampas and droids have their own locomotion choices below.
	if ( animator.GetJointHandle( "Motion" ) != INVALID_JOINT && !IsInVehicle( ) ) {
		const jkx::weapon_t weapon	 = jkxWeaponFire::Equipped( *this );
		const bool			saber	 = weapon == jkx::weapon_t::WP_SABER;
		const bool			backward = jkx::BackwardGaitJK3MP( jediCommandJK3MP, jediForwardJK3MP, jediRetreatJK3MP,
															   move.idealDirection == MOVEDIR_BACKWARD );
		// NPC_Begin initializes holstered to 2 only for saber wielders.
		// OpenJK's fix gates non-saber weapons independently.
		const int holstered = saber && !spawnArgs.GetBool( "saber_active" ) ? 2 : spawnArgs.GetInt( "saberHolstered" );
		const char *requested = jkx::HumanoidGaitJK3MP(
			jediCommandJK3MP ? move.fl.idealRunning : move.fl.running, backward, move.fl.crouching,
			cvarSystem->GetCVarBool( "g_fixRunWalkAnims" ), saber, weapon == jkx::weapon_t::WP_MELEE,
			spawnArgs.GetInt( "saberAnimLevel" ), holstered, spawnArgs.GetBool( "force_speed" ) );
		return HasAnim( ANIMCHANNEL_LEGS, requested ) ? requested : clip;
	}
	if ( move.idealDirection != MOVEDIR_FORWARD || move.fl.crouching ) {
		return clip;
	}
	const char *kind	  = spawnArgs.GetString( "npc_class" );
	const char *requested = jkx::ForwardClipJK3MP( !idStr::Icmp( kind, "rancor" ), !idStr::Icmp( kind, "wampa" ),
												   move.fl.running, spawnArgs.GetInt( "run_speed", "300" ) );
	return HasAnim( ANIMCHANNEL_LEGS, requested ) ? requested : clip;
}
