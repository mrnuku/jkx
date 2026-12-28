// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// ForceDrain2 services a held victim before checking weaponTime. A new
// request must wait, including the fallback to ranged Drain.
constexpr bool JediDrainCommandJK3( bool requested, bool active, bool weaponBusy ) {
	return requested && ( active || !weaponBusy );
}

// Kyle and Tavion have an extra 200 ms beyond the native animation.
// Natural return to idle is valid then, but a new scripted pose owns
// the actor even during that tail.
constexpr bool JediPoseReplacedJK3( bool sameClip, bool scripted, int now, int poseEnd ) {
	return !sameClip && ( scripted || now < poseEnd );
}

}
