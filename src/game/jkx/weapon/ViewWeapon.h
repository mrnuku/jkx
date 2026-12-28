// Copyright (C) 2026 JKX
#pragma once
#include "WeaponIdentity.h"

namespace jkx {
// CG_Player hands SP NPC muzzle effects a world point. The player
// uses the client-ID overload, which replaces CHAN_WEAPON instead.
constexpr bool WorldMuzzleSound( bool multiplayer, bool npc ) {
	return !multiplayer && npc;
}

struct weaponMotion_t {
	float pitch;
	float yaw;
	float roll;
	float height;
};

// CG_CalculateWeaponPosition. Invert yaw and roll on the other foot,
// but keep the pitch pulse on both steps. Stair drop was disabled in
// Raven's builds, so the view already owns that correction.
constexpr weaponMotion_t CalculateWeaponMotion( bool arena, bool odd, float speed, float bob, float wave, int elapsed,
												float change ) {
	const float scale = odd ? -speed : speed;
	const float gain  = arena ? 0.005f : 0.0075f;
	const float drift = ( arena ? speed + 40.0f : 40.0f ) * wave * 0.01f;
	const float land  = elapsed < 0 || elapsed >= 450 ? 0.0f
						: elapsed < 150				  ? elapsed / 150.0f
													  : ( 450 - elapsed ) / 300.0f;
	return { speed * bob * gain + ( arena ? drift : 0.5f * drift ), scale * bob * 0.01f + drift,
			 scale * bob * gain + drift, change * 0.25f * land };
}

constexpr float WeaponFovOffset( bool arena, float fov ) {
	const float base = arena ? 90.0f : 80.0f;
	return fov > base ? ( arena ? -0.2f : -0.1f ) * ( fov - base ) : 0.0f;
}

// CG_AddViewWeapon and CG_AddPlayerWeapon use a one-second visual
// ramp even when the weapon finishes charging its damage earlier.
constexpr float ChargeShake( bool arena, int elapsed ) {
	const float val = elapsed * 0.001f;
	return elapsed < 0 ? 0.0f : elapsed > 1000 ? ( arena ? 0.2f : 0.1f ) : val * val * ( arena ? 0.6f : 0.3f );
}

constexpr float ChargeDiameter( float progress, float random, bool demp ) {
	return 6.0f * ( progress + 0.5f * random ) * ( demp ? 1.75f : 1.0f );
}

// Each imported fire clip contains hand frames 1 through 6. The campaigns
// recognize only the first four torso attacks. Both arenas also map throws.
constexpr bool HandAttack( bool arena, bool academy, int attack, bool thermal ) {
	return thermal ? arena
				   : ( attack > 0 && ( attack <= 4 || ( arena && ( academy ? attack == 10 : attack <= 12 ) ) ) );
}

constexpr int RaiseHandFrame( bool arena, int index ) {
	return index < 0 || index >= 4 ? 0 : ( arena ? 10 : 11 ) + index;
}

struct handFramePair_t {
	int firstClip;
	int firstFrame;
	int secondClip;
	int secondFrame;
};

// The arena raise begins on the final putaway frame. Each endpoint
// must be converted to the zero-based frame within its own clip.
constexpr handFramePair_t RaiseHandPair( int drop, int raise, int first, int second ) {
	const int a = RaiseHandFrame( true, first );
	const int b = RaiseHandFrame( true, second );
	return { a == 10 ? drop : raise, a == 10 ? 4 : a - 11, b == 10 ? drop : raise, b == 10 ? 4 : b - 11 };
}

// CG_AddViewWeapon treats an invalid incoming arena frame as fully
// idle. Campaigns instead map each endpoint separately to frame zero.
constexpr handFramePair_t AttackHandPair( bool arena, int idle, int fire, int first, int second ) {
	if ( arena && second >= 6 ) {
		return { idle, 0, idle, 0 };
	}
	if ( arena && first >= 6 ) {
		first = second;
	}
	return { first < 6 ? fire : idle, first < 6 ? first : 0, second < 6 ? fire : idle, second < 6 ? second : 0 };
}

// Both arena releases lower the hand in 10 ms steps. Hold the last
// frame briefly so the gun cannot flicker to idle between gestures.
struct handHolster_t {
	int frame = 0;
	int until = 0;

	constexpr int Update( int now, bool busy ) {
		if ( !busy && now >= until ) {
			frame = 0;
			until = 0;
		} else if ( frame < 6 ) {
			frame = 6;
			until = now + 10;
		} else if ( frame < 10 && now > until ) {
			++frame;
			until = now + 10;
		}
		if ( busy && frame == 10 ) {
			until = now + 100;
		}
		return frame;
	}
};

struct dischargeShake_t {
	float amplitude;
	int	  duration;
};

// CG_FireWeapon. Academy replaces this block with a first-person kick.
constexpr dischargeShake_t DischargeShakeJK2MP( weapon_t weapon, bool alternate, int held, bool high ) {
	if ( ( alternate && ( weapon == weapon_t::WP_BRYAR_PISTOL || weapon == weapon_t::WP_DEMP2 ) ) ||
		 ( !alternate && weapon == weapon_t::WP_BOWCASTER ) ) {
		return { held < 200 ? 0.4f : held > 3000 ? 6.0f : held * 0.002f, 250 };
	}
	if ( weapon == weapon_t::WP_FLECHETTE && !alternate ) {
		return { 1.5f, 250 };
	}
	if ( weapon == weapon_t::WP_ROCKET_LAUNCHER ||
		 ( alternate && ( weapon == weapon_t::WP_REPEATER || weapon == weapon_t::WP_FLECHETTE ) ) ) {
		return { high ? 3.0f : 2.0f, 350 };
	}
	return { };
}
}
