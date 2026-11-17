#include "Score.h"
#include "Game_local.h"
#include "awakening/PrisonAlarms.h"
#include "CinematicMusic.h"

CLASS_DECLARATION( idEntity, idJKXCinematicMusic )
EVENT( EV_Activate, idJKXCinematicMusic::Event_Activate )
END_CLASS

void idJKXCinematicMusic::Event_Activate( idEntity * ) {
	if ( gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	const char *shaderName = spawnArgs.GetString( "s_shader" );
	if ( shaderName[ 0 ] == '\0' || declManager->FindSound( shaderName, false ) == NULL ) {
		gameLocal.Warning( "JKX cinematic music target '%s' has no sound shader '%s'", name.c_str( ), shaderName );
		return;
	}
	if ( idJKXScore *score = FindJKXScore( ) ) {
		const bool restart = idStr::Icmp( spawnArgs.GetString( "jkx_source_targetname" ), "restart_music02" ) == 0;
		score->SetCinematicCue( shaderName, restart );
		return;
	}
	// Use the same exclusive sound-world channel as sys.music so the restart replaces the cinematic loop.
	soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, shaderName );
}
