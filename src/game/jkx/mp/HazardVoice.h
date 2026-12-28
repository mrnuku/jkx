// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

// G_EntitySound attaches both cries to the affected client. The server
// owns the trigger and the damage roll, so prediction cannot supply them.
template<class Player, class Channel>
constexpr void HazardVoiceMP( Player &actor, Channel voice, int flags, bool falling ) {
	if ( actor.health <= 0 ) {
		return;
	}
	if ( falling ) {
		actor.StartSound( "snd_falling", voice, flags, true, nullptr );
	} else if ( actor.GetGameTitle( ) == GAME_JK3 ) {
		actor.StartSound( "snd_choke", voice, flags, true, nullptr );
	}
}

}
