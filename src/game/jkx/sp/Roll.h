// Copyright (C) 2026 JKX
#pragma once
#include "../gamesys/PlayerAnimation.h"

class idActor;

namespace jkx {
void StartSpeederRollJK3( idActor &attacker, int side = 0 );

struct rollSounds_t {
	const char *voice;
	const char *body;
};

constexpr rollSounds_t RollSoundsSP( gameVariant_t variant ) {
	switch ( variant ) {
		case gameVariant_t::JK2SP:
			return { "jk2/movement/kyle_jump1", "jk2/anim/0/player/roll1_0_0" };
		case gameVariant_t::JK3SP:
			return { "snd_jk3frame_0_jump1", "jk3/anim/player/roll1" };
		default:
			return { nullptr, nullptr };
	}
}

// G_StartRoll releases the weapon before either animation channel finishes.
constexpr int RollWeaponTimeJK3( int hold ) {
	return hold - 200;
}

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
