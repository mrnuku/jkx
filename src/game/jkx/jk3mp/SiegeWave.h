// Copyright (C) 2026 JKX
#pragma once

#include "../mp/Respawn.h"

namespace jkx {
// G_RunFrame schedules from the actual check, even on an empty wave.
// Keep the interval from that check until the next deadline.
constexpr int SiegeWaveDelayJK3MP( int seconds ) {
	return seconds > 0 && seconds <= 2147483 ? seconds * 1000 : 0;
}

constexpr bool SiegeWaveDueJK3MP( int elapsed, int last, int delay ) {
	return delay > 0 && elapsed - last > delay;
}

constexpr bool SiegeQueueJK3MP( int now, int ready, bool requested ) {
	// ClientThink_real forces a one-second timeout with waves enabled.
	return RespawnRequestedMP( now, ready, 1, false, requested, false );
}
}
