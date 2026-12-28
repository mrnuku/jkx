// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CTaskManager::Wait compares the integer game clock to a float sum.
// The same timestamp survives each poll of a GET expression.
constexpr bool IcarusElapsed( int stamp, float milliseconds, int now ) {
	return float( stamp ) + milliseconds < float( now );
}

constexpr int IcarusWakeTime( int stamp, float milliseconds, int clockLimit ) {
	const float deadline = float( stamp ) + milliseconds;
	if ( deadline >= float( clockLimit ) ) {
		return clockLimit;
	}
	// After 2^24 ms adjacent integer ticks can compare equal. Schedule
	// the first representable tick satisfying the strict comparison.
	int wake = int( deadline ) + 1;
	while ( wake < clockLimit && !IcarusElapsed( stamp, milliseconds, wake ) ) {
		++wake;
	}
	return wake;
}

// CSequencer::Flush retains the executing sequence and task groups.
// Detached DO workers inherit the receiver but are not sequence roots.
constexpr bool FlushIcarusSequence( int receiver, int owner, bool sequence, bool executing ) {
	return receiver != 0 && owner == receiver && sequence && !executing;
}
}
