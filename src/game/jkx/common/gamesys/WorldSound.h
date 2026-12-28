// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_SoundAtSpot and G_SoundAtLoc use a temporary event. Let the native
// emitter finish at that position even if the source moves or disappears.
inline int SoundAtSpot( const idVec3 &position, const idSoundShader *sound, s_channelType channel = SND_CHANNEL_ANY,
						const soundShaderParms_t *parameters = NULL ) {
	idSoundWorld *world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	if ( !world || !sound ) {
		return 0;
	}
	idSoundEmitter			*emitter   = world->AllocSoundEmitter( );
	const soundShaderParms_t overrides = { };
	emitter->UpdateEmitter( position, 0, parameters ? parameters : &overrides );
	const int duration = emitter->StartSound( sound, channel );
	emitter->Free( false );
	return duration;
}
}
