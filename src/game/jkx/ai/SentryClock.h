// Copyright (C) 2026 JKX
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

// pas_adjust_enemy renews the campaign grace period while visible.
// MP debounces losses instead, and pas_think drops even a recently
// acquired target immediately on death without playing a second cue.
enum class sentryTrack_t {
	Keep,
	Renew,
	Lose,
	Clear
};

constexpr sentryTrack_t SentryTrack( bool arena, bool alive, bool visible, int now, int deadline ) {
	if ( alive && visible ) {
		return arena ? sentryTrack_t::Keep : sentryTrack_t::Renew;
	}
	if ( deadline < now ) {
		return sentryTrack_t::Lose;
	}
	return arena && !alive ? sentryTrack_t::Clear : sentryTrack_t::Keep;
}

// Campaign TEAM_FREE and TEAM_NEUTRAL are distinct. Map sentries
// protect neutral by default, placed sentries copy even TEAM_FREE.
constexpr int SentryProtectedSide( bool placed, int side, int neutral ) {
	return !placed && side < 0 ? neutral : side;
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
