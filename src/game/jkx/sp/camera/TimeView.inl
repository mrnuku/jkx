// Copyright (C) 2026 JKX
#pragma once
#include "TimeView.h"
#include "../ActorScale.h"
#include "MatrixFocus.h"

namespace jkx {
static bool JediInRoomSP( idPlayer &player ) {
	const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( player.GetPhysics( )->GetOrigin( ) );
	bool			  present = false;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent->health > 0 && ent->IsType( jkxNPC::Type ) && !ent->IsHidden( ) &&
			 ent->spawnArgs.GetBool( "saber_equipped", ent->IsType( jkxJedi::Type ) ? "1" : "0" ) &&
			 gameLocal.pvs.InCurrentPVS( pvs, ent->GetPhysics( )->GetOrigin( ) ) ) {
			present = true;
			break;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return present;
}

static speedViewSP_t PlayerSpeedViewSP( const idPlayer &player ) {
	const int until = player.spawnArgs.GetInt( "force_speed_until" );
	if ( !SpeedActive( gameLocal.time, until ) ) {
		return { };
	}
	const int rank	   = player.spawnArgs.GetInt( "force_speed_level" );
	const int duration = int( JK2_FORCE_SPEED_DURATION * ForceSpeedScale( rank ) );
	return SpeedViewSP( rank, duration, until - gameLocal.time );
}

static captureView_t CaptureViewJK3SP( const idActor *holder ) {
	if ( holder ) {
		const char *kind = holder->spawnArgs.GetString( "npc_class" );
		if ( !idStr::Icmp( kind, "sand_creature" ) ) {
			return captureView_t::Sand;
		}
		if ( !idStr::Icmp( kind, "wampa" ) ) {
			return captureView_t::Wampa;
		}
		if ( !idStr::Icmp( kind, "rancor" ) ) {
			return captureView_t::Rancor;
		}
	}
	return captureView_t::Free;
}

static void PlayerDeathViewSP( idPlayer &player, const char *damage ) {
	if ( !cvarSystem->GetCVarInteger( "d_slowmodeath" ) || !idStr::Icmp( damage, "damage_crush" ) ||
		 !idStr::Icmp( damage, "damage_mover_crush" ) || !idStr::Icmp( damage, "damage_moverCrush" ) ||
		 !idStr::Icmp( damage, "damage_crushing_tree" ) || !idStr::Icmp( damage, "damage_tower_crush" ) ) {
		return;
	}
	const bool falling = !player.GetPhysics( )->HasGroundContacts( ) &&
						 ( !idStr::Icmp( damage, "damage_fall" ) || !idStr::Icmp( damage, "damage_fall_unprotected" ) ||
						   !idStr::Icmp( damage, "damage_target_fall" ) );
	player.StartMatrixEffectSP( falling ? 10000 : 1000, 1, falling );
}

void FocusMatrixJK3SP( idPlayer &player, idEntity &enemy ) {
	if ( gameLocal.isMultiplayer || player.GetGameTitle( ) != GAME_JK3 || player.spawnArgs.FindKey( "matrixStart" ) ) {
		return;
	}
	player.StartMatrixEffectSP( 1000, 0 );
	if ( player.spawnArgs.FindKey( "matrixStart" ) ) {
		player.spawnArgs.SetInt( "matrixEnemy", gameLocal.GetSpawnId( &enemy ) );
	}
}

static idEntity *MatrixEnemyJK3SP( idPlayer &player ) {
	idEntityPtr<idEntity> enemy;
	return enemy.SetSpawnId( player.spawnArgs.GetInt( "matrixEnemy" ) ) ? enemy.GetEntity( ) : NULL;
}

bool MatrixFocusViewJK3SP( idPlayer &player, float &range, float &angle ) {
	if ( !player.spawnArgs.FindKey( "matrixStart" ) || !player.spawnArgs.FindKey( "matrixEnemy" ) ) {
		return false;
	}
	idEntity *enemy	  = MatrixEnemyJK3SP( player );
	const int elapsed = gameLocal.time - player.spawnArgs.GetInt( "matrixStart" );
	if ( !enemy || elapsed < 0 || elapsed > 1000 ) {
		return false;
	}
	const idVec3 direction = enemy->GetPhysics( )->GetOrigin( ) - player.GetPhysics( )->GetOrigin( );
	angle				   = idMath::AngleNormalize180( direction.ToYaw( ) - player.viewAngles.yaw + 145.0f ) *
							 MatrixFocusScaleJK3SP( elapsed );
	range				   = pm_thirdPersonRange.GetFloat( ) * 3;
	return true;
}

static float MatrixTimeSP( idPlayer &player ) {
	const int		 elapsed  = gameLocal.time - player.spawnArgs.GetInt( "matrixStart" );
	const int		 duration = player.spawnArgs.GetInt( "matrixDuration" );
	const bool		 falling  = player.spawnArgs.GetBool( "matrixFalling" );
	const bool		 camera = player.GetGameTitle( ) == GAME_JK3 && ( gameLocal.inCinematic || gameLocal.GetCamera( ) );
	const rvVehicle *ride	= player.GetVehicleController( ).GetVehicle( );
	const bool		 landed = player.spawnArgs.FindKey( "matrixSpeeder" ) &&
							  ( !ride || gameLocal.GetSpawnId( ride ) != player.spawnArgs.GetInt( "matrixSpeeder" ) ||
								!ride->spawnArgs.GetBool( "vehFlying" ) );
	if ( duration <= 0 || landed || ( player.spawnArgs.FindKey( "matrixEnemy" ) && !MatrixEnemyJK3SP( player ) ) ||
		 DeathViewDoneSP( elapsed, duration, falling, falling && player.GetPhysics( )->HasGroundContacts( ),
						  cvarSystem->GetCVarBool( "cg_missionstatusscreen" ), camera ) ) {
		player.spawnArgs.Delete( "matrixStart" );
		player.spawnArgs.Delete( "matrixEnemy" );
		player.spawnArgs.Delete( "matrixSpeeder" );
		return 1.0f;
	}
	if ( player.spawnArgs.GetInt( "matrixGrabSpins" ) > 0 ) {
		return 0.75f;
	}
	return DeathScaleSP( int( 1000.0f * elapsed / duration ), falling );
}

void MatrixViewSP( idPlayer &player, float baseRange, float &range, float &angle, float &pitchOffset ) {
	if ( !player.spawnArgs.FindKey( "matrixStart" ) ) {
		return;
	}
	const bool falling	= player.spawnArgs.GetBool( "matrixFalling" );
	const int  duration = MatrixPeriodSP( player.spawnArgs.GetInt( "matrixDuration" ), falling,
										  player.spawnArgs.GetInt( "matrixGrabSpins" ) );
	const int  elapsed	= gameLocal.time - player.spawnArgs.GetInt( "matrixStart" );
	if ( elapsed < 0 || duration <= 0 ) {
		return;
	}
	if ( MatrixFocusViewJK3SP( player, range, angle ) ) {
		pitchOffset = 0;
		return;
	}
	const int phase = MatrixPhaseSP( elapsed, duration );
	const int spin	= player.spawnArgs.GetInt( "matrixSpin" );
	if ( spin ) {
		angle = spin * 360.0f * phase / duration;
	}
	// Saber protection keeps its own attack camera. Academy's falling
	// spins still vary range, whereas Outcast suppresses both adjustments.
	if ( !player.spawnArgs.GetBool( "matrixProtect" ) ) {
		const float dip = DeathViewDipSP( int( 1000.0f * phase / duration ) );
		if ( !falling || player.GetGameTitle( ) == GAME_JK3 ) {
			range = baseRange + 80.0f * dip;
		}
		if ( !falling ) {
			pitchOffset = -30.0f * dip;
		}
	}
}
}

void idPlayer::StartMatrixEffectSP( int duration, int spin, bool falling, bool protect, int grabSpins ) {
	if ( !UsesJediMovementBounds( ) || gameLocal.GetLocalPlayer( ) != this || duration <= 0 ||
		 common->GetGameTimeScale( ) != 1.0f || cvarSystem->GetCVarFloat( "timescale" ) != 1.0f ||
		 ( GetGameTitle( ) == jkx::GAME_JK3 && ( gameLocal.inCinematic || gameLocal.GetCamera( ) ) ) ) {
		return;
	}
	// Persist only the shot's parameters. The shared game clock is reapplied
	// through SetPlayerTimeScale, including on restore, without changing user cvars.
	spawnArgs.Delete( "matrixEnemy" );
	spawnArgs.Delete( "matrixSpeeder" );
	spawnArgs.SetInt( "matrixStart", gameLocal.time );
	spawnArgs.SetInt( "matrixDuration", duration );
	spawnArgs.SetInt( "matrixGrabSpins", grabSpins );
	spawnArgs.SetInt( "matrixSpin", spin );
	spawnArgs.SetBool( "matrixFalling", falling );
	spawnArgs.SetBool( "matrixProtect", protect );
}

void idPlayer::SaberKillViewSP( idEntity &victim, bool saber, bool lastInGroup ) {
	const int level = cvarSystem->GetCVarInteger( "d_slowmodeath" );
	if ( !level || !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ||
		 !static_cast<jkxWeaponSaber *>( weapon )->HeldForLightning( ) ) {
		return;
	}
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool wampa   = !idStr::Icmp( victim.spawnArgs.GetString( "npc_class" ), "wampa" );
	if ( jkx::SaberDeathViewSP( level, academy, saber, wampa, level < 3 && !jkx::JediInRoomSP( *this ),
								lastInGroup ) ) {
		const char *pose = GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
		StartMatrixEffectSP( 1000, 1, false, academy && !idStr::Icmp( pose, "BOTH_A6_SABERPROTECT" ) );
	}
}

void idPlayer::AutoKickViewJK3SP( int kick ) {
	// Directional kicks bypass PM_PickAutoKick's camera entirely.
	if ( usercmd.forwardmove || usercmd.rightmove || cvarSystem->GetCVarInteger( "d_slowmodeath" ) <= 3 ) {
		return;
	}
	const bool still   = kick == jkx::LS_KICK_RL || kick == jkx::LS_KICK_B || kick == jkx::LS_KICK_B_AIR;
	const bool reverse = kick == jkx::LS_KICK_L || kick == jkx::LS_KICK_L_AIR;
	const int  end	   = GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->GetEndTime( );
	StartMatrixEffectSP( end - gameLocal.time + 500, still ? 0 : reverse ? -1 : 1 );
}

void idPlayer::SmoothSpeedViewSP( idVec3 &origin ) {
	const bool active = jkx::SpeedActive( gameLocal.time, spawnArgs.GetInt( "force_speed_until" ) );
	if ( active != spawnArgs.GetBool( "speedViewActive" ) ) {
		spawnArgs.SetBool( "speedViewActive", active );
		if ( active ) {
			spawnArgs.SetInt( "speedViewUntil", gameLocal.time + 5000 );
			speedViewTime = -1;
		}
	}
	// Releasing Speed early does not stop the five-second camera blend.
	const int remaining = spawnArgs.GetInt( "speedViewUntil" ) - gameLocal.time;
	if ( remaining <= 0 || gameLocal.GetCamera( ) || privateCameraView || gameLocal.inCinematic ) {
		speedViewTime = -1;
		return;
	}
	if ( speedViewTime < 0 || speedViewTime > gameLocal.time ) {
		speedViewOrigin = origin;
	} else if ( speedViewTime != gameLocal.time ) {
		speedViewOrigin += ( origin - speedViewOrigin ) * jkx::SpeedCameraBlendSP( remaining );
	}
	speedViewTime = gameLocal.time;
	origin		  = speedViewOrigin;
}
