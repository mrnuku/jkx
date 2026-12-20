#pragma once
#include "../gamesys/PlayerAnimation.h"

class idPlayer;

namespace jkx {
void StartSpeederRollJK3( idPlayer &player );

// Both SP versions of PM_SetAnimFinal shorten HOLDLESS by one millisecond
// only at normal playback speed. An absent clip has no usable hold.
constexpr int RollHold( int length, float rate ) {
	return rate == 1.0f && length > 1 ? length - 1 : CampaignAnimHold( length, rate );
}

constexpr bool RollLanding( bool crouched, int airborne ) {
	return crouched && airborne > 500;
}

constexpr float RollLandingSeverity( float severity, bool landingRoll ) {
	return landingRoll ? severity * 0.5f : severity;
}

inline bool RollPathClear( bool blocked, bool unlockedDoor, bool glass, bool floor ) {
	return blocked ? unlockedDoor || glass : floor;
}
}
