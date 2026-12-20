/*
game_worldspawn.cpp

Worldspawn class.  Each map has one worldspawn which handles global spawnargs.

*/

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"
#include "awakening/MissionScripts.h"
#include "jkx/mp/ShaderRemap.inl"
#include "jkx/entity/Weather.h"
#include "jkx/entity/CinematicMusic.h"
#include "jkx/jk3sp/entity/Storm.h"
#include "jkx/jk3sp/entity/Breath.h"

/*
================
idWorldspawn

Every map should have exactly one worldspawn.
================
*/
const idEventDef EV_StartMapScore( "<jkxStartMapScore>", NULL );

const idEventDef EV_RainThink( "<jkxRainThink>", "dd" );

CLASS_DECLARATION( idEntity, idWorldspawn )
EVENT( EV_RainThink, idWorldspawn::Event_RainThink )
EVENT( EV_StartMapScore, idWorldspawn::Event_StartScore )
EVENT( EV_Remove, idWorldspawn::Event_Remove )
EVENT( EV_SafeRemove, idWorldspawn::Event_Remove )
END_CLASS

/*
================
idWorldspawn::Spawn
================
*/
void idWorldspawn::Spawn( void ) {
	idStr				scriptname;
	idThread			*thread;
	const function_t	*func;
	const idKeyValue	*kv;

	assert( gameLocal.world == NULL );
	gameLocal.world = this;
	jkx::InitBreath( spawnArgs );
	if ( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		PostEventMS( &EV_StartMapScore, 0 );
		StartStorms( );
	}
	// Converted campaign scripts have no network entry point.
	if ( gameLocal.isMultiplayer && gameLocal.gameTitle != jkx::TITLE_UNSET ) {
		jkxCinematicMusic::StartLevelMusic( );
		return;
	}
	Awakening_PrepareLateMission( spawnArgs );

	// load script
	scriptname = gameLocal.GetMapName();
	scriptname.SetFileExtension( ".script" );
	if ( fileSystem->ReadFile( scriptname, NULL, NULL ) > 0 ) {
		gameLocal.program.CompileFile( Awakening_MissionScriptName( scriptname ) );

		// call the main function by default
		func = gameLocal.program.FindFunction( "main" );
		if ( func != NULL ) {
			thread = new idThread( func );
			thread->DelayedStart( 0 );
		}
	}

	Awakening_PrepareM05M06( spawnArgs );

	// call any functions specified in worldspawn
	kv = spawnArgs.MatchPrefix( "call" );
	while( kv != NULL ) {
		func = gameLocal.program.FindFunction( kv->GetValue() );
		if ( func == NULL ) {
			gameLocal.Error( "Function '%s' not found in script for '%s' key on worldspawn", kv->GetValue().c_str(), kv->GetKey().c_str() );
		}

		thread = new idThread( func );
		thread->DelayedStart( 0 );
		kv = spawnArgs.MatchPrefix( "call", kv );
	}
}

/*
=================
idWorldspawn::Save
=================
*/
void idWorldspawn::Save( idSaveGame *savefile ) const {
}

/*
=================
idWorldspawn::Restore
=================
*/
void idWorldspawn::Restore( idRestoreGame *savefile ) {
	assert( gameLocal.world == this );
	jkx::InitBreath( spawnArgs );

	// RAVEN BEGIN
	// bdube: gravity change
	if ( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		g_gravity.SetFloat( -gameLocal.GetGravity( ).z );
	} else {
		g_gravity.SetFloat( spawnArgs.GetFloat( "gravity", va( "%f", DEFAULT_GRAVITY ) ) );
	}
// RAVEN END
}

/*
================
idWorldspawn::~idWorldspawn
================
*/
idWorldspawn::~idWorldspawn() {
	delete weather;
	if ( gameLocal.world == this ) {
		gameLocal.world = NULL;
	}
}

/*
================
idWorldspawn::Event_Remove
================
*/
void idWorldspawn::Event_StartScore( ) {
	StartMapScore( );
}

void idWorldspawn::Event_Remove( void ) {
	gameLocal.Error( "Tried to remove world" );
}
