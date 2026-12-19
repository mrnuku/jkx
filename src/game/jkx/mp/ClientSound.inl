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
	const int previous = args.GetInt( "jkx_client_sound" );
	if ( previous == static_cast<int>( cue ) ) {
		return;
	}
	if ( previous ) {
		player.StopSound( SND_CHANNEL_AMBIENT, true );
		args.Delete( "jkx_client_sound" );
	}
	if ( cue != clientSound_t::NONE ) {
		const char			*title = variant == gameVariant_t::JK2MP ? "jk2" : "jk3";
		const idSoundShader *shader =
			declManager->FindSound( va( "%s/movement/%s", title, ClientSoundName( cue ) ), false );
		if ( shader && player.StartSoundShader( shader, SND_CHANNEL_AMBIENT, 0, true, NULL ) ) {
			args.SetInt( "jkx_client_sound", static_cast<int>( cue ) );
		}
	}
}
}
