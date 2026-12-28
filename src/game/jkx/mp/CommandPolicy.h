// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// DuplicateUsercmd advances gameTime even if the packet never arrived.
// Raven's G_CheckClientTimeouts measures silence, including held input.
constexpr bool CommandExpiredMP( int duplicates, int tickMS, int seconds ) {
	return seconds > 0 && duplicates > 0 && tickMS > 0 && 1LL * duplicates * tickMS > 1000LL * seconds;
}
}
