// Copyright (C) 2026 JKX
#include "ClientSound.h"

namespace jkx {
static void SetClientSound( idPlayer &player, bool active, bool hazard ) {
	if ( gameLocal.isClient || !gameLocal.isMultiplayer || player.GetGameTitle( ) == TITLE_UNSET ) {
		return;
	}
	idDict			   &args	= player.spawnArgs;
	const gameVariant_t variant = GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer );
	const clientSound_t cue =
		active ? ClientSound( variant, hazard, args.GetBool( "isHacking" ), args.GetInt( "isMedHealed" ),
							  args.GetInt( "isMedSupplied" ), gameLocal.time )
			   : clientSound_t::NONE;
	const clientSound_t		  previous = static_cast<clientSound_t>( args.GetInt( "jkx_client_sound" ) );
	const clientSoundChange_t change   = ClientSoundChange( previous, cue, gameLocal.isNewFrame );
	if ( change.stop ) {
		player.StopSound( SND_CHANNEL_AMBIENT, true );
		args.Delete( "jkx_client_sound" );
	}
	if ( change.start ) {
		const char			*title = variant == gameVariant_t::JK2MP ? "jk2" : "jk3";
		const idSoundShader *shader =
			declManager->FindSound( va( "%s/movement/%s", title, ClientSoundName( cue ) ), false );
		if ( shader ) {
			// StartSoundShader broadcasts before declining local playback on a
			// dedicated server. Remember the broadcast to send exactly one stop.
			player.StartSoundShader( shader, SND_CHANNEL_AMBIENT, 0, true, NULL );
			args.SetInt( "jkx_client_sound", static_cast<int>( cue ) );
		}
	}
}
}
