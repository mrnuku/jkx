#include "Game_local.h"
#include "ai/AI.h"
#include "MouseSpawner.h"
#include "MouseDroid.h"


CLASS_DECLARATION( idEntity, idJKXMouseSpawner )
EVENT( EV_Activate, idJKXMouseSpawner::Event_Activate )
END_CLASS

void idJKXMouseSpawner::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
}

void idJKXMouseSpawner::Save( idSaveGame *savefile ) const {
	liveMouse.Save( savefile );
}

void idJKXMouseSpawner::Restore( idRestoreGame *savefile ) {
	liveMouse.Restore( savefile );
}

void idJKXMouseSpawner::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ||
		 ( liveMouse.GetEntity( ) != NULL && liveMouse.GetEntity( )->health > 0 ) ) {
		return;
	}
	const char		 *alias	   = spawnArgs.GetString( "jkx_mouse_alias" );
	const char		 *callback = spawnArgs.GetString( "jkx_spawn_function" );
	const function_t *function = callback[ 0 ] != '\0' ? FindJKXTargetScript( callback, *this ) : NULL;
	if ( alias[ 0 ] == '\0' || function == NULL ) {
		gameLocal.Warning( "JKX_MOUSE_SPAWN_UNBOUND on '%s'", GetName( ) );
		return;
	}
	idDict args;
	args.Set( "classname", "jkx_mouse_droid" );
	args.Set( "jkx_source_script_targetname", alias );
	args.Set( "jkx_source_targetname", alias );
	const bool oneShot = spawnArgs.GetBool( "jkx_mouse_one_shot" );
	if ( oneShot ) {
		args.SetBool( "jkx_mouse_scripted", true );
	} else {
		args.Set( "jkx_mouse_respawn_target", spawnArgs.GetString( "jkx_source_targetname" ) );
	}
	args.SetVector( "origin", GetPhysics( )->GetOrigin( ) );
	args.SetMatrix( "rotation", GetPhysics( )->GetAxis( ) );
	idEntity *mouse = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &mouse ) || mouse == NULL || !mouse->IsType( idJKXMouseDroid::Type ) ) {
		gameLocal.Warning( "JKX_MOUSE_SPAWN_FAILED on '%s'", GetName( ) );
		return;
	}
	liveMouse = static_cast<idJKXMouseDroid *>( mouse );
	if ( oneShot ) {
		spawnArgs.Delete( "jkx_source_targetname" );
	}
	StartJKXTargetScript( function, mouse, callback, *this );
}
