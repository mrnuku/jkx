// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct effectPulseJK3SP_t {
	bool play;
	int next;
};

// CFxScheduler::AddLoopedEffects plays one due pulse, even if the stop
// time has just passed. Never catch up by spawning a burst after a hitch.
constexpr effectPulseJK3SP_t EffectPulseJK3SP( int now, int interval, int next, int stop ) {
	if ( interval <= 0 || next < 0 ) {
		return { false, 0 };
	}
	if ( next && now <= next ) {
		return { false, next };
	}
	return { true, stop && now > stop ? 0 : now + interval };
}

// Raven resets the scheduler clock on load and measures the residual
// duration from the saved next pulse. Q4 restores the absolute game clock.
constexpr int RestoredLoopStopJK3SP( int now, int next, int stop ) {
	return next > 0 && stop ? now + ( stop - next ) : stop;
}
}
