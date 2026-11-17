#include "Game_local.h"
#include "../framework/GameDirPolicy.h"
#include "Projectile.h"
#include "vehicle/VehicleStatic.h"
#include "ScriptRunner.h"

const idEventDef EV_JKXRunnerExecute( "<jkxRunnerExecute>", "E" );


CLASS_DECLARATION( idTarget, idTarget_JKXScriptRunner )
EVENT( EV_Activate, idTarget_JKXScriptRunner::Event_Activate )
EVENT( EV_JKXRunnerExecute, idTarget_JKXScriptRunner::Event_Run )
EVENT( EV_JKXSetUseScript, idTarget_JKXScriptRunner::Event_SetUseScript )
END_CLASS

void idTarget_JKXScriptRunner::Spawn( ) {
	remaining = spawnArgs.GetInt( "count", "1" );
	if ( remaining == 0 ) {
		remaining = 1;
	}
	nextUse			   = 0;
	pending			   = false;
	useScriptSelection = -1;
	if ( JKXTargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "jkx_source_targetname" );
		PostEventMS( &EV_Remove, 0 );
	}
}

void idTarget_JKXScriptRunner::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( remaining );
	savefile->WriteInt( nextUse );
	savefile->WriteBool( pending );
	savefile->WriteInt( useScriptSelection );
}

void idTarget_JKXScriptRunner::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( remaining );
	savefile->ReadInt( nextUse );
	savefile->ReadBool( pending );
	savefile->ReadInt( useScriptSelection );
}

void idTarget_JKXScriptRunner::Event_SetUseScript( float selection ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ||
		 !spawnArgs.GetBool( "jkx_allow_use_script_switch" ) || !( selection == 0.0f || selection == 1.0f ) ) {
		gameLocal.Warning( "JKX runner '%s' rejected use script selection %g", GetName( ), selection );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( selection == 1.0f &&
		 FindJKXTargetScript( spawnArgs.GetString( "jkx_alternate_use_script" ), *this ) == NULL ) {
		idThread::ReturnInt( 0 );
		return;
	}
	useScriptSelection = int( selection );
	idThread::ReturnInt( 1 );
}

void idTarget_JKXScriptRunner::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	if ( pending || useScriptSelection == 0 || gameLocal.time < nextUse || remaining == 0 ||
		 spawnArgs.GetBool( "jkx_inactive" ) ) {
		return;
	}
	const float delay = spawnArgs.GetFloat( "delay" );
	if ( !( delay >= 0 && delay <= 600 ) ) {
		gameLocal.Warning( "JKX script runner '%s' has invalid delay", GetName( ) );
		return;
	}
	if ( delay == 0 ) {
		Event_Run( activator );
		return;
	}
	pending = true;
	PostEventMS( &EV_JKXRunnerExecute, SEC2MS( delay ), activator );
}

void idTarget_JKXScriptRunner::Event_Run( idEntity *activator ) {
	pending = false;
	if ( useScriptSelection == 0 ) {
		return;
	}
	const char *name = spawnArgs.GetString( useScriptSelection == 1 ? "jkx_alternate_use_script" : "jkx_function" );
	const function_t *function = FindJKXTargetScript( name, *this );
	if ( function == NULL ) {
		return;
	}
	idEntity   *owner = spawnArgs.GetBool( "jkx_run_on_activator" ) ? activator : this;
	const float wait  = spawnArgs.GetFloat( "wait" );
	if ( owner == NULL || !( wait >= 0 && wait <= 600 ) ) {
		gameLocal.Warning( "JKX script runner '%s' has no owner or has invalid wait", GetName( ) );
		return;
	}
	if ( remaining > 0 ) {
		--remaining;
	}
	nextUse = gameLocal.time + SEC2MS( wait );
	StartJKXTargetScript( function, owner, name, *this );
}
