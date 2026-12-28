// Copyright (C) 2026 JKX
#pragma once

namespace openq4 {
// Raven queues joint effects for the next millisecond so a pose can be
// submitted before sampling its bolt. Negative times denote stopped effects.
constexpr int EffectStartMsec( int requested, bool jkx, bool bolted ) {
	return jkx && bolted && requested >= 0 && requested < 2147483647 ? requested + 1 : requested;
}

enum class effectStep_t {
	Retire,
	Wait,
	Stop,
	Start,
	Advance
};

// A graceful stop leaves the live handle draining. Its negative start time
// survives a save, but the renderer handle and remaining particles do not.
constexpr effectStep_t EffectStep( bool live, bool declared, float startTime, bool hidden, bool loop ) {
	if ( !live && ( !declared || startTime < 0.0f ) ) {
		return effectStep_t::Retire;
	}
	if ( hidden ) {
		return loop ? effectStep_t::Wait : effectStep_t::Stop;
	}
	return live ? effectStep_t::Advance : effectStep_t::Start;
}
}
