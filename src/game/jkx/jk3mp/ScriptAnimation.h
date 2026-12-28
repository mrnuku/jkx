// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Q3_TaskIDSet completes the previous task on the selected channel.
// Q3_TaskIDComplete clears every other reference to the same task.
struct animationTasksJK3MP_t {
	int serial;
	int upper;
	int lower;

	constexpr void Assign( bool torso, bool legs ) {
		if ( upper == lower && ( torso || legs ) ) {
			upper = 0;
			lower = 0;
		}
		do {
			serial = serial == 0x7fffffff ? 1 : serial + 1;
		} while ( serial == upper || serial == lower );
		if ( torso ) {
			upper = serial;
		}
		if ( legs ) {
			lower = serial;
		}
	}
};

// BG_SetAnimFinal applies Rage to the torso and only modifies leg timers
// for walking and running. Rage takes precedence over Speed.
constexpr int ScriptDurationJK3MP( int duration, bool torso, bool gait, bool rage, bool speed ) {
	if ( torso ) {
		return rage ? int( duration / 1.7 ) : duration;
	}
	return !gait ? duration : rage ? int( duration / 1.3 ) : speed ? int( duration / 1.7 ) : duration;
}

struct scriptChannelJK3MP_t {
	int animation;
	int start;
	int end;

	constexpr bool Valid( int time ) const {
		return !animation ? !start && !end : animation > 0 && start >= 0 && start <= time && end > start;
	}
};

struct scriptPoseJK3MP_t {
	int					 life;
	scriptChannelJK3MP_t channels[ 2 ];

	constexpr bool Accept( int current, int pending, int time ) const {
		return life > 0 && life >= current && life >= pending && channels[ 0 ].Valid( time ) &&
			   channels[ 1 ].Valid( time );
	}
};
}
