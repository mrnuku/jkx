#pragma once

namespace jkx {

// Raven pas_use schedules pas_think again after 50 ms. Only a packed
// sentry still needs the opening animation. Keep that distinction while
// paused in the existing saved deadlines (-1 packed, 0 already opened).
constexpr void ToggleSentryClock( int now, int flags, int &deployAt, int &nextTrack ) {
	const bool off = ( flags & 1 ) != 0;
	if ( deployAt ) {
		deployAt = off ? -1 : now + 50;
	} else {
		nextTrack = off ? 0 : now + 50;
	}
}

// Both MP turret_die paths dispatch targets before rechecking the deployer.
// Losing the owner during the callback suppresses the blast, not the target.
constexpr bool SentryUseTargets( bool destroyed, bool hasTarget ) {
	return destroyed && hasTarget;
}

constexpr bool SentryExplodes( bool destroyed, bool hasDeployer ) {
	return destroyed && hasDeployer;
}

} // namespace jkx
