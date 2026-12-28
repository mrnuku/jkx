// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

constexpr int MAX_TARGET_CHOICES = 32;
constexpr int TARGET_FRAME_TIME	 = 100;

constexpr int NullMarkerLifetime( gameVariant_t variant, int flags ) {
	// SP_info_null leaves time for two rounds of startup linking. Only
	// Academy recognizes the light-only flag. MP discards all such markers.
	if ( variant == gameVariant_t::JK2SP || ( variant == gameVariant_t::JK3SP && !( flags & 1 ) ) ) {
		return 3 * TARGET_FRAME_TIME;
	}
	return 0;
}

constexpr bool RejectDelayUse( bool multiplayer, int flags, int nextThink, int now ) {
	return multiplayer && ( flags & 1 ) && nextThink > now;
}

constexpr float DelayWait( bool hasDelay, float delay, float wait ) {
	// SP_target_delay checks the older key first. Explicit zero means one second.
	const float seconds = hasDelay ? delay : wait;
	return seconds ? seconds : 1.0f;
}

constexpr float TimerRandom( gameTitle_t title, float wait, float random ) {
	// Raven corrected the units in Academy. Outcast subtracts a frame in
	// milliseconds from a wait in seconds, even for the default 1 / 1 pair.
	return random < wait ? random : wait - ( title == GAME_JK3 ? 1 : TARGET_FRAME_TIME );
}

constexpr int TargetDeadline( int time, float wait, float random, float draw ) {
	return int( time + 1000.0f * ( wait + random * draw ) );
}

constexpr bool RelayAllowsClient( int flags, bool red, bool blue ) {
	// In SP the two team comparisons are disabled, leaving both flags
	// independently blocking every client, including NPCs.
	return ( !( flags & 1 ) || red ) && ( !( flags & 2 ) || blue );
}

// A compiled SET_USESCRIPT replaces the next callback even when an
// older save selected a fixed alternate. Clearing never runs the old one.
constexpr const char *RunnerCallback( bool replaced, int selection, const char *current, const char *alternate ) {
	return replaced || selection < 0 ? current : selection == 1 ? alternate : "";
}

constexpr bool RunnerSelection( gameVariant_t variant, bool enabled, float selection ) {
	// The zero selector represents a literal NULL, including scripts
	// without a run table. The fixed crystal alternate is Outcast-only.
	return selection == 0 || ( selection == 1 && enabled && variant == gameVariant_t::JK2SP );
}

constexpr bool ConsumeRunnerCount( int &count ) {
	// scriptrunner_run spends a use before checking the callback or the activator.
	if ( count == -1 ) {
		return true;
	}
	if ( count <= 0 ) {
		return false;
	}
	--count;
	return true;
}

constexpr bool RepeatRunner( bool delayed, bool world, int wait, int deadline ) {
	// Only the delay branch installed scriptrunner_run as the think function.
	// An immediate use shares the deadline but has no scheduled callback.
	return delayed && !world && wait != 0 && deadline > 0;
}

constexpr int CounterStart( int count ) {
	return count ? count : 2;
}

constexpr int CounterPulse( int count ) {
	// SET_COUNT can supply the full signed range. Negative counts keep
	// producing intermediate pulses without overflowing the decrement.
	return count && count > ( -2147483647 - 1 ) ? count - 1 : count;
}

constexpr int ResetCounter( int count, int &bounceCount ) {
	if ( !bounceCount ) {
		return 0;
	}
	// A negative bounceCount keeps resetting indefinitely.
	if ( bounceCount > 0 ) {
		--bounceCount;
	}
	return CounterStart( count );
}

} // namespace jkx
