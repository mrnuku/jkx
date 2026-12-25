#pragma once

#include "../../ai/JediAmbush.h"

namespace jkx {
// Jedi_CheckCloak leaves the previous state alone on the exact pain deadline.
constexpr bool JediCloakStateJK3MP( bool cloaked, bool lit, bool flying, int remaining ) {
	return !lit && !flying && ( remaining < 0 || ( !remaining && cloaked ) );
}

constexpr bool JediIncomingBladeJK3MP( float distance, float approach ) {
	return distance < 200 && approach > 0.5f;
}

// Jedi_CheckDanger deliberately checks the ambusher's own side.
constexpr bool JediAmbushDangerJK3MP( bool self, bool sameTeam ) {
	return self || sameTeam;
}

constexpr bool JediFollowHiltJK3MP( float speedSquared ) {
	return speedSquared == 0;
}

constexpr bool JediVictoryWalkJK3MP( bool chase, float horizontalSquared ) {
	return chase && horizontalSquared > 4096;
}
}
