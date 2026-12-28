// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../ai/AI.h"
#include "MouseSpawner.h"
#include "../../ai/MouseDroid.h"


CLASS_DECLARATION( idEntity, jkxMouseSpawner )
EVENT( EV_Activate, jkxMouseSpawner::Event_Activate )
END_CLASS

void jkxMouseSpawner::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
}

void jkxMouseSpawner::Save( idSaveGame *savefile ) const {
	liveMouse.Save( savefile );
}

void jkxMouseSpawner::Restore( idRestoreGame *savefile ) {
	liveMouse.Restore( savefile );
}

void jkxMouseSpawner::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL ||
		 jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ||
		 ( liveMouse.GetEntity( ) != NULL && liveMouse.GetEntity( )->health > 0 ) ) {
		return;
	}
	const char *alias = spawnArgs.GetString( "mouse_alias" );
	const char *definition =
		spawnArgs.GetString( "def_mouse", GetGameTitle( ) == jkx::GAME_JK2 ? "mouse_droid" : "academy_mouse" );
	const char		 *callback = spawnArgs.GetString( "spawn_function" );
	const function_t *function = callback[ 0 ] != '\0' ? FindTargetScript( callback, *this ) : NULL;
	if ( !*definition || alias[ 0 ] == '\0' || function == NULL ) {
		gameLocal.Warning( "JKX_MOUSE_SPAWN_UNBOUND on '%s'", GetName( ) );
		return;
	}
	idDict args;
	args.Set( "classname", definition );
	args.Set( "title", jkx::GameTitleName( GetGameTitle( ) ) );
	args.Set( "source_script_targetname", alias );
	args.Set( "source_targetname", alias );
	const bool oneShot = spawnArgs.GetBool( "mouse_one_shot" );
	if ( oneShot ) {
		args.SetBool( "mouse_scripted", true );
	} else {
		args.Set( "mouse_respawn_target", spawnArgs.GetString( "source_targetname" ) );
	}
	args.SetVector( "origin", GetPhysics( )->GetOrigin( ) );
	args.SetMatrix( "rotation", GetPhysics( )->GetAxis( ) );
	idEntity *mouse = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &mouse ) || mouse == NULL || !mouse->IsType( jkxMouseDroid::Type ) ) {
		gameLocal.Warning( "JKX_MOUSE_SPAWN_FAILED on '%s'", GetName( ) );
		return;
	}
	liveMouse = static_cast<jkxMouseDroid *>( mouse );
	if ( oneShot ) {
		spawnArgs.Delete( "source_targetname" );
	}
	RunTargetScript( function, mouse, callback, *this );
}
