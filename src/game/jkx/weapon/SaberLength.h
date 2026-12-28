// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Outcast CG_AddSaberBlade starts lit at one unit. The inactive path
// resets immediately instead of running the campaign retraction.
constexpr float BladeLengthJK2MP( bool active, int elapsed ) {
	return !active ? 0.0f : elapsed >= 780 ? 40.0f : elapsed > 0 ? 1.0f + elapsed * 0.05f : 1.0f;
}

// PMF_FOLLOW belongs to the viewer. Keep the simulation and its contact
// samples independent of whether the local client follows another player.
constexpr float DisplayBladeJK2MP( float length, bool spectating, int viewer, int followed ) {
	return length > 0.0f && spectating && followed >= 0 && followed != viewer ? 40.0f : length;
}

// Both campaign PM_BeginWeaponChange paths zero the blade immediately.
// The arenas retain the equipped weapon through the timed drop.
constexpr bool ShowLoweringBlade( bool multiplayer, bool dropping, bool lit ) {
	return multiplayer && dropping && lit;
}

// Both campaign Ghoul2 player paths travel the full length in one second.
// The signed completion time saves each direction and its progress in one
// actor key. Zero means fully retracted.
constexpr int BladeProgressSP( int finish, int now ) {
	if ( finish > 0 ) {
		return finish <= now ? 1000 : finish - now >= 1000 ? 0 : 1000 - ( finish - now );
	}
	return finish >= -now ? 0 : finish <= -now - 1000 ? 1000 : -finish - now;
}

constexpr int BladeFinishSP( int finish, bool active, int now, bool superBreakWin ) {
	if ( active && superBreakWin && BladeProgressSP( finish, now ) < 1000 ) {
		return now;
	}
	if ( active == ( finish > 0 ) ) {
		return finish;
	}
	const int progress = BladeProgressSP( finish, now );
	return active ? now + 1000 - progress : -( now + progress );
}

struct bladeTravelJK3MP_t {
	float length   = 0.0f;
	int	  debounce = 0;
	int	  sampled  = -1;

	// BG_SI_SetLengthGradual accelerates from the last endpoint. A
	// mid-stroke reversal keeps the original debounce. Repeated views or
	// command replay must not add another step at the same game time.
	constexpr void Advance( bool active, float maximum, int now ) {
		const float desired = active ? maximum : 0.0f;
		if ( now <= sampled || length == desired ) {
			return;
		}
		sampled = now;
		if ( length == 0.0f || length == maximum ) {
			debounce = now;
			length += active ? 1.0f : -1.0f;
		}
		const float step = now - debounce < 20 ? 0.2f : ( now - debounce ) * 0.01f;
		length += active ? step : -step;
		length = length < 0.0f ? 0.0f : length > maximum ? maximum : length;
	}
};
} // namespace jkx
