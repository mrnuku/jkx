// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Both CG_DrawDisconnect paths wait until even the oldest buffered command
// is newer than the last snapshot. Q4 stamps the frame after consuming a
// command, so an exact buffer's worth of pending inputs still fits.
constexpr bool DisconnectWarningMP( int frame, int snapshot, int history, bool timeout ) {
	return snapshot >= 0 && frame >= snapshot && ( timeout || frame - snapshot > history );
}

constexpr bool DisconnectIconMP( int time ) {
	return !( ( time >> 9 ) & 1 );
}

} // namespace jkx
