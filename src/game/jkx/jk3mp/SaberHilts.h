// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Stable snapshot identities for the 15 player hilts. Never send local declaration indices.
static const char *const hiltNames[] = { "",		 "kyle",	 "single_1", "single_2", "single_3", "single_4",
										 "single_5", "single_6", "single_7", "single_8", "single_9", "dual_1",
										 "dual_2",	 "dual_3",	 "dual_4",	 "dual_5" };
static_assert( sizeof( hiltNames ) / sizeof( hiltNames[ 0 ] ) == 16 );
} // namespace jkx
