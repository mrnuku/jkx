// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int RancorDelayMaxJK3SP( int skill ) {
	return 4000 + ( 2 - skill ) * 2000;
}

// PM_Footsteps keeps both idle timers at 100ms while suspended.
// Wampa_DropVictim extends the two body timers and weaponTime together.
constexpr int WampaHoldEndJK3SP( int now, int poseEnd, bool idle, bool release ) {
	return release ? poseEnd + 500 : idle && poseEnd < now + 100 ? now + 100 : poseEnd;
}

} // namespace jkx
