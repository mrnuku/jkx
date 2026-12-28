// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Native player channel for UI feedback. Scripted acknowledgments use
// RADIO independently, so moving focus cannot silence the speaker.
inline void MenuSoundSP( idPlayer &player, const char *path ) {
	const idSoundShader *sound = declManager->FindSound( path, false );
	if ( sound ) {
		player.StartSoundShader( sound, SND_CHANNEL_ITEM, 0, false, NULL );
	}
}

inline void MenuFocusSoundSP( idPlayer &player, bool academy ) {
	MenuSoundSP( player, academy ? "sound/jk3/interface/menuroam" : "sound/jk2/interface/menuroam" );
}
}
