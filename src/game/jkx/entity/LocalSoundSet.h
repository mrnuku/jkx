// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int MAX_LOCAL_SUBWAVES = 8;

struct localSoundSet_t {
	int radius		 = 250;
	int timeStart	 = 10;
	int timeEnd		 = 25;
	int volumeStart	 = 255;
	int volumeEnd	 = 255;
	int count		 = 0;
	int masterVolume = 255;
};

struct localSoundFrame_t {
	int loopVolume;
	int lastTime;
	int wave;
	int waveVolume;
};

constexpr int LocalSetCount( int count ) {
	// OpenJK bounds the group before inserting a ninth subwave.
	return count < 0 ? 0 : count > MAX_LOCAL_SUBWAVES ? MAX_LOCAL_SUBWAVES : count;
}

constexpr int LocalSetVolume( float distance, int radius, int masterVolume = 255 ) {
	if ( radius <= 0 ) {
		return 0;
	}
	// Raven's local-set distance fade is in addition to the mixer's spatialization.
	const float halfRadius = radius * 0.5f;
	const float scale	   = distance < halfRadius ? 1.0f : ( radius - distance ) / halfRadius;
	return scale < 0.0f || scale > 1.0f ? 0 : int( masterVolume * scale );
}

constexpr int LocalSubWaveVolume( int volume, int bound ) {
	return int( ( float( volume ) / 255.0f ) * bound );
}

constexpr bool LocalSetDue( int now, int lastTime, int waitSeconds ) {
	return static_cast<long long>( now ) - lastTime >= waitSeconds * 1000LL;
}

template<class Draw>
constexpr localSoundFrame_t PlayLocalSet( const localSoundSet_t &set, float distance, int now, int lastTime,
										  Draw &draw ) {
	localSoundFrame_t frame = { LocalSetVolume( distance, set.radius, set.masterVolume ), lastTime, -1, 0 };
	// AS_PlayLocalSet samples a new threshold every update, even outside the
	// audible radius. Only the campaign caller keeps the returned timestamp.
	const int wait =
		set.timeStart <= set.timeEnd ? draw( set.timeStart, set.timeEnd ) : draw( set.timeEnd, set.timeStart );
	if ( !LocalSetDue( now, lastTime, wait ) ) {
		return frame;
	}
	frame.lastTime	 = now;
	const int first	 = LocalSubWaveVolume( frame.loopVolume, set.volumeStart );
	const int last	 = LocalSubWaveVolume( frame.loopVolume, set.volumeEnd );
	frame.waveVolume = static_cast<unsigned char>( first <= last ? draw( first, last ) : draw( last, first ) );
	const int count	 = LocalSetCount( set.count );
	if ( count > 0 ) {
		frame.wave = draw( 0, count - 1 );
	}
	return frame;
}

} // namespace jkx
