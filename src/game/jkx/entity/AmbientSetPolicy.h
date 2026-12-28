// Copyright (C) 2026 JKX
#pragma once

#include "LocalSoundSet.h"

namespace jkx {

// AS_UpdateSetVolumes truncates the incoming level first, then subtracts
// it from full volume. Both channels together therefore stay at 255.
constexpr int AmbientFadeVolume( int elapsed, bool old ) {
	const int level = elapsed <= 0 ? 0 : elapsed >= 1000 ? 255 : int( elapsed / 1000.0f * 255.0f );
	return old ? 255 - level : level;
}

template<class Draw>
constexpr localSoundFrame_t PlayAmbientSet( const localSoundSet_t &set, int masterVolume, int now, int lastTime,
											Draw &draw ) {
	// General sets follow the listener. They share the subwave draw order
	// with local sets but a subwave cannot be louder than its fading loop.
	localSoundSet_t listener = set;
	listener.radius			 = 1;
	listener.masterVolume	 = masterVolume;
	localSoundFrame_t frame	 = PlayLocalSet( listener, 0.0f, now, lastTime, draw );
	if ( frame.waveVolume > masterVolume ) {
		frame.waveVolume = masterVolume;
	}
	return frame;
}
}
