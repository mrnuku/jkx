// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Q3_GetFloat returns the SCF_USE_SUBTITLES bit itself in both campaigns.
constexpr int USE_SUBTITLES = 0x01000000;

// Keep the identifier exact in a script float and reserve zero for skipped lines.
constexpr int NextVoiceToken( int previous ) {
	return previous % 1000000 + 1;
}

constexpr bool PendingVoiceSP( int token, int current, int until, int now ) {
	return token > 0 && token == current && now < until;
}

constexpr bool CaptionSP( int mode, bool forced, bool camera, bool skipping, bool broadcast, bool attenuated,
						  float distanceSquared ) {
	// A cue started during camera fast-forward would linger after the skip.
	if ( camera && skipping ) {
		return false;
	}
	if ( mode != 1 && !forced ) {
		return mode == 2 && camera;
	}
	const float range = attenuated ? 350.0f : 1200.0f;
	return camera || broadcast || distanceSquared < range * range;
}
}
