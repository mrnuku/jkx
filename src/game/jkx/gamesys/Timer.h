#pragma once

namespace jkx {
// Raven G_Timer treats an absent deadline as ready for a new action.
// A present deadline, even zero, stays active through the matching tick.
template<class Dict> inline bool TimerDone( const Dict &timers, const char *name, int now ) {
	int deadline;
	return !timers.GetInt( name, "0", deadline ) || deadline < now;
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
