// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr float BobSpeedMP( float xy ) {
	return xy > 270.0f ? 270.0f : xy;
}

// PM_StepSlideMove sends one of four step events. Only the camera uses
// the quantized height, including when two steps overlap.
constexpr float StepChangeMP( float delta ) {
	return delta <= 2.0f ? 0.0f : delta < 7.0f ? 4.0f : delta < 11.0f ? 8.0f : delta < 15.0f ? 12.0f : 16.0f;
}

constexpr bool CombatCameraMP( bool academy, bool knocked, bool falling, bool melee, bool grapple ) {
	return knocked || falling || ( academy && ( melee || grapple ) );
}

constexpr int ChaseElapsedMP( int last, int now ) {
	return last <= 0 || last > now ? -1 : now - last;
}

constexpr float HeldRangeJK3MP( bool rancor, float range ) {
	return rancor ? 120.0f : range;
}

// CG_SE_UpdateMusic advances by one step per frame even after a long hitch.
// Keep this independent of the listener's chosen music volume.
struct masterMusicMP_t {
	int	 level	 = 10;
	int	 until	 = 0;
	bool pending = false;

	constexpr void Start( int now ) {
		level	= 3;
		until	= now > 0x7fffffff - 5000 ? 0x7fffffff : now + 5000;
		pending = true;
	}

	constexpr bool Update( int now ) {
		if ( level >= 10 ) {
			return false;
		}
		if ( now > until ) {
			++level;
			until	= now > 0x7fffffff - 200 ? 0x7fffffff : now + 200;
			pending = true;
		}
		const bool changed = pending;
		pending			   = false;
		return changed;
	}
};

}
