// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/LocalSoundSet.h"
#include "src/game/jkx/entity/AmbientSetPolicy.h"

namespace {

struct localSetDraw_t {
	bool high;
	int	 calls			= 0;
	int	 lowBound[ 3 ]	= { };
	int	 highBound[ 3 ] = { };

	constexpr int operator( )( int low, int upper ) {
		lowBound[ calls ]  = low;
		highBound[ calls ] = upper;
		calls++;
		return high ? upper : low;
	}
};

constexpr bool AmbientFrameChecks( ) {
	for ( int elapsed = -1; elapsed <= 1001; ++elapsed ) {
		if ( jkx::AmbientFadeVolume( elapsed, false ) + jkx::AmbientFadeVolume( elapsed, true ) != 255 ) {
			return false;
		}
	}
	jkx::localSoundSet_t set;
	set.count						   = 3;
	localSetDraw_t				 upper = { true };
	const jkx::localSoundFrame_t due   = jkx::PlayAmbientSet( set, 127, 25030, 30, upper );
	return jkx::AmbientFadeVolume( 0, false ) == 0 && jkx::AmbientFadeVolume( 500, true ) == 128 &&
		   jkx::AmbientFadeVolume( 1000, true ) == 0 && due.wave == 2 && due.waveVolume == 127 &&
		   due.loopVolume == 127 && due.lastTime == 25030 && upper.calls == 3;
}

static_assert( AmbientFrameChecks( ) );

constexpr bool LocalSetFrameChecks( ) {
	jkx::localSoundSet_t		 set;
	localSetDraw_t				 high  = { true };
	const jkx::localSoundFrame_t early = jkx::PlayLocalSet( set, 125.0f, 10010, 10, high );
	if ( high.calls != 1 || high.lowBound[ 0 ] != 10 || high.highBound[ 0 ] != 25 || early.loopVolume != 255 ||
		 early.lastTime != 10 || early.wave != -1 ) {
		return false;
	}
	// At the same elapsed time a low draw is due, even with no subwaves.
	localSetDraw_t				 low = { false };
	const jkx::localSoundFrame_t due = jkx::PlayLocalSet( set, 125.0f, 10010, early.lastTime, low );
	if ( low.calls != 2 || due.wave != -1 || due.lastTime != 10010 || due.waveVolume != 255 ) {
		return false;
	}
	set.timeStart					   = 25;
	set.timeEnd						   = 10;
	set.volumeStart					   = 200;
	set.volumeEnd					   = 50;
	set.count						   = 9;
	localSetDraw_t				 upper = { true };
	const jkx::localSoundFrame_t faded = jkx::PlayLocalSet( set, 187.5f, 35010, due.lastTime, upper );
	if ( upper.calls != 3 || upper.lowBound[ 0 ] != 10 || upper.highBound[ 0 ] != 25 || upper.lowBound[ 1 ] != 24 ||
		 upper.highBound[ 1 ] != 99 || upper.lowBound[ 2 ] != 0 || upper.highBound[ 2 ] != 7 || faded.wave != 7 ||
		 faded.loopVolume != 127 || faded.waveVolume != 99 ) {
		return false;
	}
	// Academy MP supplies current client time instead of the previous result.
	localSetDraw_t				 arena	= { false };
	const jkx::localSoundFrame_t repeat = jkx::PlayLocalSet( set, 0.0f, 60000, 60000, arena );
	if ( repeat.wave != -1 || arena.calls != 1 ) {
		return false;
	}
	set.timeEnd							 = 0;
	set.count							 = 1;
	localSetDraw_t				 silent	 = { false };
	const jkx::localSoundFrame_t outside = jkx::PlayLocalSet( set, 251.0f, 60000, 60000, silent );
	return silent.calls == 3 && silent.highBound[ 2 ] == 0 && outside.loopVolume == 0 && outside.wave == 0 &&
		   outside.waveVolume == 0 && outside.lastTime == 60000;
}

static_assert( LocalSetFrameChecks( ) );
static_assert( !jkx::LocalSetDue( 10999, 1000, 10 ) && jkx::LocalSetDue( 11000, 1000, 10 ) );
static_assert( jkx::LocalSetVolume( 100.0f, 250, 140 ) == 140 && jkx::LocalSetVolume( 250.0f, 250 ) == 0 );
static_assert( jkx::LocalSetVolume( 0.0f, 0 ) == 0 && jkx::LocalSetVolume( 0.0f, -1 ) == 0 );
static_assert( jkx::LocalSetCount( -1 ) == 0 && jkx::LocalSetCount( 8 ) == 8 );

} // namespace
