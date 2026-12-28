// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Projectile.h"
#include "PanelTurret.h"
#include "PanelPolicy.h"

CLASS_DECLARATION( idCamera, jkxPanelTurret )
EVENT( EV_Activate, jkxPanelTurret::Event_Use )
END_CLASS

jkxPanelTurret::~jkxPanelTurret( ) {
	if ( gameLocal.GameState( ) == GAMESTATE_ACTIVE ) {
		Stop( );
	}
}

void jkxPanelTurret::Spawn( ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	health		  = spawnArgs.GetInt( "health", "200" );
	fl.takedamage = ( spawnArgs.GetInt( "spawnflags" ) & 1 ) != 0;
	spawnArgs.SetAngles( "panel_angles", spawnArgs.GetAngles( "source_angles" ) );
	GetPhysics( )->SetClipBox( idBounds( idVec3( -8, -8, -12 ), idVec3( 8, 8, 0 ) ), 1 );
	GetPhysics( )->SetContents( CONTENTS_SOLID );
	renderEntity.suppressSurfaceInViewID = entityNumber + 1;
	UpdateVisuals( );
}

bool jkxPanelTurret::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	// Only the visual model turns. The source shot box remains axis aligned.
	origin.Zero( );
	axis = spawnArgs.GetAngles( "panel_angles" ).ToMat3( );
	return true;
}

void jkxPanelTurret::GetViewParms( renderView_t *view ) {
	view->vieworg  = GetPhysics( )->GetOrigin( );
	view->viewaxis = spawnArgs.GetAngles( "panel_angles" ).ToMat3( );
	view->viewID   = entityNumber + 1;
	gameLocal.CalcFov( jkx::PanelFov( GetGameTitle( ) == jkx::GAME_JK3 ), view->fov_x, view->fov_y );
}

void jkxPanelTurret::Stop( ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player && player->GetPrivateCameraView( ) == this ) {
		player->ClearPanelTurret( );
	}
}

void jkxPanelTurret::FireTarget( const char *key, idPlayer &player ) {
	const char *target = spawnArgs.GetString( key );
	if ( *target ) {
		ActivateNamedTargets( target, GetName( ), &player );
	}
}

void jkxPanelTurret::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction,
							 int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	fl.takedamage	 = false;
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player ) {
		return;
	}
	idEntityPtr<idEntity> self( this );
	FireTarget( "source_target3", *player );
	if ( self.GetEntity( ) ) {
		FireTarget( "source_target2", *player );
	}
	if ( self.GetEntity( ) ) {
		Stop( );
	}
}

void jkxPanelTurret::Event_Use( idEntity *activator ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || activator != player || player->health <= 0 || gameLocal.isMultiplayer ||
		 GetGameTitle( ) == jkx::TITLE_UNSET || health <= 0 || IsUseInactive( ) ||
		 spawnArgs.GetInt( "panel_use_until" ) > gameLocal.time ) {
		return;
	}
	if ( fl.takedamage && *spawnArgs.GetString( "snd_panel_on" ) ) {
		StartSound( "snd_panel_on", SND_CHANNEL_ANY, 0, false, NULL );
	}
	spawnArgs.SetInt( "panel_use_until", gameLocal.time + jkx::PANEL_USE_DELAY );
	// Compensate for the difference between the player's incoming command
	// and the authored base of the gun. Roll has no compensating offset.
	spawnArgs.SetInt( "panel_pitch", -player->usercmd.angles[ PITCH ] );
	spawnArgs.SetInt( "panel_yaw", -player->usercmd.angles[ YAW ] );
	idEntityPtr<idEntity> self( this );
	FireTarget( "source_target", *player );
	if ( self.GetEntity( ) && health > 0 && player->BeginPanelTurret( this ) ) {
		spawnArgs.SetInt( "panel_next", gameLocal.time + jkx::PANEL_START_DELAY );
	}
}

idAngles jkxPanelTurret::Aim( const usercmd_t &cmd ) {
	const idAngles base = spawnArgs.GetAngles( "source_angles" );
	idAngles	   aim;
	for ( int i = 0; i < 3; ++i ) {
		const char *key	   = i == PITCH ? "panel_pitch" : "panel_yaw";
		const int	offset = i == ROLL ? 0 : spawnArgs.GetInt( key );
		const int	raw	   = cmd.angles[ i ] + ANGLE2SHORT( base[ i ] ) + offset;
		aim[ i ]		   = idMath::AngleNormalize180( SHORT2ANGLE( raw ) );
		if ( i == ROLL ) {
			continue;
		}
		// Pitch limits are absolute. Yaw limits are relative to the starting
		// direction. Feed the excess back so reversing at a stop moves at once.
		const float range	 = i == PITCH ? spawnArgs.GetFloat( "random", "60" ) : spawnArgs.GetFloat( "radius", "90" );
		const float center	 = i == PITCH ? 0.0f : base.yaw;
		const float relative = idMath::AngleNormalize180( aim[ i ] - center );
		const float limited	 = jkx::PanelLimit( relative, range );
		if ( relative != limited ) {
			const float correction = idMath::AngleNormalize180( limited - relative );
			spawnArgs.SetInt( key, ( offset + ANGLE2SHORT( correction ) ) & 65535 );
			aim[ i ] = idMath::AngleNormalize180( center + limited );
		}
	}
	return aim;
}

void jkxPanelTurret::UpdateCommand( idPlayer &player, const usercmd_t &cmd ) {
	const int time = gameLocal.time;
	if ( time < spawnArgs.GetInt( "panel_next" ) ) {
		return;
	}
	const idAngles aim = Aim( cmd );
	spawnArgs.SetAngles( "panel_angles", aim );
	UpdateVisuals( );
	const bool academy	= GetGameTitle( ) == jkx::GAME_JK3;
	const bool movement = cmd.forwardmove || cmd.rightmove || cmd.upmove;
	// Outcast checks the held block command even with automatic saber defense.
	const bool blocking = ( cmd.flags & UCF_SABER_BLOCK ) != 0;
	if ( jkx::PanelExit( academy, time, spawnArgs.GetInt( "panel_use_until" ), cmd.buttons & BUTTON_USE, blocking,
						 movement ) ) {
		spawnArgs.SetInt( "panel_use_until", time + jkx::PANEL_USE_DELAY );
		idEntityPtr<idEntity> self( this );
		FireTarget( "source_target2", player );
		if ( !self.GetEntity( ) ) {
			return;
		}
		Stop( );
		if ( academy && cmd.upmove > 0 ) {
			player.spawnArgs.SetInt( "security_exit_until", time + 500 );
		}
	} else {
		spawnArgs.SetInt( "panel_next", time + jkx::PANEL_THINK_DELAY );
	}
	// The exit and attack checks are independent in panel_turret_think.
	if ( jkx::PanelShot( time, spawnArgs.GetInt( "panel_attack_until" ), cmd.buttons & BUTTON_ATTACK,
						 cmd.buttons & BUTTON_ZOOM ) ) {
		Shoot( aim.ToForward( ) );
		spawnArgs.SetInt( "panel_attack_until", time + spawnArgs.GetInt( "delay", "200" ) );
	}
}

void jkxPanelTurret::Shoot( const idVec3 &dir ) {
	const bool	 academy = GetGameTitle( ) == jkx::GAME_JK3;
	const float	 radius	 = jkx::PanelShotRadius( academy );
	const idVec3 extent( radius, radius, radius );
	idDict		 args;
	args.SetVector( "mins", -extent );
	args.SetVector( "maxs", extent );
	args.SetFloat( "speed", spawnArgs.GetFloat( "speed", "3000" ) );
	args.SetFloat( "fuse", 10.0f );
	args.SetInt( "bounce_count", 0 );
	args.Set( "def_damage", "panel_turret_hit" );
	if ( academy ) {
		args.Set( "def_bolt", spawnArgs.GetString( "def_panel_bolt" ) );
	}
	idEntity *entity = gameLocal.SpawnEntityDef( academy ? "panel_projectile" : "emplaced_retail_projectile", &args );
	if ( !entity || !entity->IsType( idProjectile::Type ) ) {
		if ( entity ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "misc_panel_turret %s missing projectile", GetName( ) );
		return;
	}
	idProjectile *projectile = static_cast<idProjectile *>( entity );
	idVec3		  origin	 = GetPhysics( )->GetOrigin( );
	origin.z -= 4;
	projectile->Create( this, origin, dir );
	projectile->Launch( origin, dir, vec3_origin, 0.0f, spawnArgs.GetInt( "damage", "50" ) );
	if ( *spawnArgs.GetString( "snd_panel_fire" ) ) {
		StartSound( "snd_panel_fire", SND_CHANNEL_ANY, 0, false, NULL );
	}
	if ( *spawnArgs.GetString( "fx_panel_flash" ) ) {
		origin += dir * 32;
		origin.z -= academy ? 4 : 5;
		gameLocal.PlayEffect( spawnArgs, "fx_panel_flash", origin, dir.ToMat3( ) );
	}
}
