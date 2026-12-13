#pragma once

namespace jkx {

// CG_Player uses the same animated overlay on humanoids and droids.
inline bool PresentActorShock( idActor &actor, int endTime, idRandom &random ) {
	const idMaterial *overlay  = NULL;
	float			  deadline = MS2SEC( endTime );
	if ( endTime <= gameLocal.time ) {
		deadline = 0.0f;
	} else if ( random.RandomFloat( ) > 0.4f ) {
		const char *material = random.RandomInt( 2 ) ? "jk2/electric" : "jk2/fullbodyelectric2";
		overlay				 = declManager->FindMaterial( material );
		if ( random.RandomFloat( ) > 0.9f ) {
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
	return overlay != NULL;
}
}

namespace jk2 {
inline void PresentActorShock( idActor &actor ) {
	const int endTime = actor.spawnArgs.GetInt( "shockedUntil" );
	if ( !endTime || !gameLocal.isNewFrame ) {
		return;
	}
	if ( endTime <= gameLocal.time ) {
		actor.spawnArgs.Delete( "shockedUntil" );
	}
	jkx::PresentActorShock( actor, endTime, gameLocal.random );
}
}
