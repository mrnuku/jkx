// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int SecretTotal( int previous, int count ) {
	// Each map target describes the whole level. The last nonzero count
	// wins, even when several different routes point at the same secret.
	return count ? count : previous;
}

} // namespace jkx
