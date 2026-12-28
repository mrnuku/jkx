// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// WP_ForcePowerStop passes BOTH_FORCEGRIP_RELEASE as the *parts* argument
// in Outcast (1057 & SETANIM_BOTH == SETANIM_TORSO), and Lightning's release
// as the animation. Academy supplies the intended full-body Grip release.
constexpr const char *GripReleaseSP( bool academy ) {
	return academy ? "BOTH_FORCEGRIP_RELEASE" : "BOTH_FORCELIGHTNING_RELEASE";
}

constexpr bool ReleaseGestureSP( bool ownsChannel, bool blocked, bool pending ) {
	return ownsChannel && !blocked && !pending;
}

// WP_ForcePowerStop checks legs and torso independently. Losing the upper
// channel to pain or a script does not relinquish the meditation on the legs.
constexpr bool HealLegRecoverySP( bool stopping, bool ownsStart, bool playingStop, bool blocked ) {
	return !blocked && ( ( stopping && ownsStart ) || playingStop );
}

}
