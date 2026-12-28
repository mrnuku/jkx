// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_FireWeapon starts one view kick per predicted fire event. Replaying a
// command after a snapshot cannot start that event or choose a new pitch.
struct recoilReplay_t {
	int	  time	  = -1;
	float pitch	  = 0.0f;
	bool  pending = false;

	constexpr void Fire( int command, float angle ) {
		time	= command;
		pitch	= angle;
		pending = true;
	}

	constexpr void Reconcile( int processed, bool reset, bool rejected ) {
		if ( reset || ( pending && time <= processed && rejected ) ) {
			*this = { };
		} else if ( time <= processed ) {
			pending = false;
		}
	}

	constexpr float Pitch( int now ) const {
		if ( time < 0 || now < time || now - time >= 800 ) {
			return 0.0f;
		}
		const int elapsed = now - time;
		return pitch * ( elapsed <= 200 ? elapsed / 200.0f : ( 800 - elapsed ) / 600.0f );
	}
};

// Weapon threads run only on new frames. Restore the impulse on its own
// replay tick, never on a later tic or over a newer authoritative origin.
constexpr bool ReplayConcussionJK3MP( int command, int snapshot, int tick, bool newFrame ) {
	return !newFrame && command >= 0 && command > snapshot && tick == command;
}

// A veto applies to the originating press, even if its cut is newer than
// the acknowledged frame. An idle sample carries no originating press.
constexpr bool DiscardRecoilMP( int command, int rejected ) {
	return rejected >= 0 && command == rejected;
}

constexpr bool ReleasedTraceMP( bool academy, bool released, int damage, int style ) {
	return released && damage > ( academy ? 1 : 5 ) && style < 3;
}
} // namespace jkx
