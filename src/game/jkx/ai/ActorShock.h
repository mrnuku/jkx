#pragma once

namespace jk2 {

// Outcast CG_Player electrocution uses the same overlay on humanoids and droids.
inline void PresentActorShock( idActor &actor ) {
	const int endTime = actor.spawnArgs.GetInt( "shockedUntil" );
	if ( !endTime || !gameLocal.isNewFrame ) {
		return;
	}
	const idMaterial *overlay  = NULL;
	float			  deadline = MS2SEC( endTime );
	if ( endTime <= gameLocal.time ) {
		actor.spawnArgs.Delete( "shockedUntil" );
		deadline = 0.0f;
	} else if ( gameLocal.random.RandomFloat( ) > 0.4f ) {
		const char *material = gameLocal.random.RandomInt( 2 ) ? "jk2/electric" : "jk2/fullbodyelectric2";
		overlay				 = declManager->FindMaterial( material );
		if ( gameLocal.random.RandomFloat( ) > 0.9f ) {
			const char *sound = actor.spawnArgs.GetString( "snd_shocked", "sound/jk2/energy_crackle.wav" );
			actor.StartSoundShader( declManager->FindSound( sound ), SND_CHANNEL_ANY, 0, false, NULL );
		}
	}
	renderEntity_t &render = *actor.GetRenderEntity( );
	if ( render.overlayShader != overlay || render.shaderParms[ 11 ] != deadline ) {
		render.overlayShader	 = overlay;
		render.shaderParms[ 11 ] = deadline;
		actor.UpdateVisuals( );
	}
}
}
