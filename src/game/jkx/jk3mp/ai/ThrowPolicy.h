// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// BG_KnockDownable excludes both mounts and emplaced guns, including E-Webs.
constexpr bool KnockDownableJK3MP( bool mounted, bool emplaced ) {
	return !mounted && !emplaced;
}

// G_Throw adds velocity on every hit but never extends an existing pm_time.
constexpr int ThrowDeadlineJK3MP( int now, int previous, int hold ) {
	return hold > 0 && previous <= now ? now + hold : previous;
}
} // namespace jkx
