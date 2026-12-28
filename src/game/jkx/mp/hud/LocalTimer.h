// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_LocalTimingBar uses the server start time, so delivery latency
// shortens the visible interval rather than restarting the countdown.
constexpr float LocalTimerHeight( int now, int deadline, int duration, int life, int timerLife ) {
	if ( life <= 0 || life != timerLife || duration <= 0 || now >= deadline || now < deadline - duration ) {
		return 0.0f;
	}
	const float height = float( deadline - now ) / float( duration ) * 50.0f;
	return height < 0.1f ? 0.1f : height;
}
}
