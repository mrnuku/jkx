// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Raven G_Timer treats an absent deadline as ready for a new action.
// A present deadline, even zero, stays active through the matching tick.
template<class Dict> inline bool TimerDone( const Dict &timers, const char *name, int now ) {
	int deadline;
	return !timers.GetInt( name, "0", deadline ) || deadline < now;
}

// Unlike TIMER_Set, a repeated request cannot extend an active action.
template<class Dict> inline bool TimerStart( Dict &timers, const char *name, int now, int duration ) {
	if ( !TimerDone( timers, name, now ) ) {
		return false;
	}
	timers.SetInt( name, now + duration );
	return true;
}

// Raven clears the actor's private timer table at death. JKX stores these
// deadlines alongside equipment, script keys and native state in spawnArgs.
template<class Dict, int N> inline void TimerClear( Dict &timers, const char *const ( &names )[ N ] ) {
	for ( const char *name : names ) {
		timers.Delete( name );
	}
}

// TIMER_Done2 reports a completed action only if it actually started.
template<class Dict> inline bool TimerDone2( Dict &timers, const char *name, int now, bool remove ) {
	int deadline;
	if ( !timers.GetInt( name, "0", deadline ) || deadline >= now ) {
		return false;
	}
	if ( remove ) {
		timers.Delete( name );
	}
	return true;
}
} // namespace jkx
