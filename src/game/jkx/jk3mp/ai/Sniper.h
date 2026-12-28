// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// NPC_CollectCombatPoints tests the actor's neighbourhood first. Only the
// retry flattens collection distance. For CP_CLEAR even that pass uses a
// full three-dimensional enemy range unless throwing a thermal.
constexpr bool SpecialistCollectJK3MP( bool thermal, bool retry, float actorSq, float enemySq, float horizontalSq,
									   float range ) {
	return ( retry ? horizontalSq : actorSq ) < 512 * 512 && ( thermal ? horizontalSq : enemySq ) <= range * range;
}

constexpr int SniperModeJK3MP( bool alternate, float distanceSq, bool direct ) {
	return alternate && distanceSq < 128 * 128 && direct ? -1 : !alternate && distanceSq > 256 * 256 ? 1 : 0;
}

constexpr bool SniperHideJK3MP( int flags, int roll ) {
	return !( flags & 2 ) && roll == 0;
}

constexpr bool SniperResetJK3MP( int now, int seen ) {
	return now - seen > 10000;
}

constexpr bool SniperFollowShotJK3MP( bool clear, bool runner, bool still ) {
	return !clear && !runner && still;
}

} // namespace jkx
