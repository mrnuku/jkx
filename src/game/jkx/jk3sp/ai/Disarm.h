// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ForceThrow bypasses resistance before checking the attack rank.
// The saber transfer itself requires master Pull.
constexpr bool KylePullReadyJK3( bool pull, bool kyle, int flags, int now, int next ) {
	return pull && kyle && ( flags & 1 ) && now >= next;
}

constexpr bool TakeSaberAllowedJK3( int rank, bool ready, bool held ) {
	return rank >= 3 && ready && held;
}
}
