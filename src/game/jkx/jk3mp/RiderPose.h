// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// PM_CheckDuck tests a full standing hull for the two exposed seat types.
// Each blocked check renews the grace period, even during boarding.
constexpr int RiderSolidDeadlineJK3MP( bool mounted, bool blocked, int now, int until ) {
	return !mounted ? 0 : blocked ? now + 200 : until > now ? until : 0;
}

constexpr bool GrappleHoldJK3MP( int pose, int eventLife, int life, int start, int end, int now ) {
	return pose >= 0 && pose < 6 && eventLife == life && start <= now && now < end;
}

} // namespace jkx
