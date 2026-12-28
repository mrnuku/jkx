// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_EntityEvent checks the listener's cg_jumpSounds in Academy only.
constexpr bool JumpVoiceMP( bool academy, bool enabled ) {
	return !academy || enabled;
}

struct jumpTakeoffMP_t {
	int tick	= -1;
	int command = -1;
};

// Both Raven player states retain MAX_PS_EVENTS == 2. Store the server
// tick as well as the input stamp: a delayed saber hop can be accepted
// on a server-synthesized command without a fresh button press.
struct jumpHistoryMP_t {
	jumpTakeoffMP_t events[ 2 ];

	constexpr bool Accept( int tick, int command ) {
		if ( tick <= events[ 1 ].tick || command < 0 || command <= events[ 1 ].command ) {
			return false;
		}
		events[ 0 ] = events[ 1 ];
		events[ 1 ] = { tick, command };
		return true;
	}
};

struct jumpListenerMP_t {
	int life	 = 0;
	int instance = -1;
	int through	 = -1;
};

// CG_CheckPlayerstateEvents compares against the previous snapshot, not
// the last predicted pose. Only server takeoffs can speak: consuming the
// whole interval also retires rejected predictions and muted events.
constexpr int SnapshotJumpMP( jumpListenerMP_t &listener, const jumpHistoryMP_t &history, int life, int instance,
							  int snapshot, bool audible ) {
	if ( life <= 0 || life < listener.life || snapshot < 0 ||
		 ( life == listener.life && snapshot <= listener.through ) ) {
		return 0;
	}
	int starts = 0;
	if ( audible && life == listener.life && instance == listener.instance ) {
		int previous = listener.through;
		for ( const jumpTakeoffMP_t &event : history.events ) {
			if ( event.tick > previous && event.tick <= snapshot && event.command >= 0 ) {
				previous = event.tick;
				++starts;
			}
		}
	}
	listener = { life, instance, snapshot };
	return starts;
}

// Native player events carry server time and life rather than a global
// player-state sequence. Compare each independent stream: e.g. a fall
// must not recapture its camera origin on a duplicate, while a changed
// volume on that same command must replace the preceding assignment.
struct playerEventMP_t {
	int life  = 0;
	int time  = -1;
	int value = 0;

	constexpr bool Admit( int currentLife, int incomingLife, int sent, int incomingValue ) {
		if ( incomingLife <= 0 || incomingLife < currentLife || incomingLife < life || sent < 0 ||
			 ( incomingLife == life && ( sent < time || ( sent == time && incomingValue == value ) ) ) ) {
			return false;
		}
		life  = incomingLife;
		time  = sent;
		value = incomingValue;
		return true;
	}
};
}
