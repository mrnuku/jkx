// Copyright (C) 2026 JKX
#include "Dialogue.h"
#include "../weapon/SaberBlade.h"

namespace jkx {
// ui_subtitles remains the player's opt-in. Unlike the independent retail
// defaults (Outcast 2, Academy 0), don't hide opted-in dialogue by default.
static idCVar g_subtitles( "g_subtitles", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
						   "Campaign subtitle filter: 0 off, 1 dialogue, 2 cinematics" );

static bool AllowCaptionSP( const idEntity &speaker, const idSoundShader &shader, int mode ) {
	const bool forced = speaker.IsType( jkxNPC::Type ) && speaker.spawnArgs.GetInt( "use_subtitles" ) != 0;
	const soundShaderParms_t *parms			  = shader.GetParms( );
	const bool				  global		  = parms && ( parms->soundShaderFlags & SSF_GLOBAL );
	const bool				  broadcast		  = mode == 2 || global || speaker.IsType( jkxScriptRunner::Type );
	const idPlayer			 *listener		  = gameLocal.GetLocalPlayer( );
	float					  distanceSquared = idMath::INFINITY;
	if ( listener && !broadcast && !gameLocal.inCinematic ) {
		const idVec3 source = speaker.IsType( idActor::Type )
								  ? OutcastActorOrigin( static_cast<const idActor &>( speaker ) )
								  : speaker.GetPhysics( )->GetOrigin( );
		distanceSquared		= ( source - OutcastActorOrigin( *listener ) ).LengthSqr( );
	}
	// The converter emits explicit shaders for CHAN_VOICE_ATTEN and
	// CHAN_VOICE_GLOBAL. Ordinary CHAN_VOICE uses an implicit sample.
	return CaptionSP( g_subtitles.GetInteger( ), forced, gameLocal.inCinematic, gameLocal.skipCinematic, broadcast,
					  mode < 0 ? !shader.IsImplicit( ) : mode == 1, distanceSquared );
}
}
