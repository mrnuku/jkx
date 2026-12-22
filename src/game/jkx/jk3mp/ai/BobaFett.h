#pragma once

#include "../../weapon/WeaponIdentity.h"

namespace jkx {

// Jedi_TryJump leaves the proposed 320-unit minimum disabled. Raising
// a shallow arc would miss the landing selected by the hull probes.
constexpr float BobaJumpVelocityJK3MP( float vertical, float duration, float gravity ) {
	return vertical + duration * 0.5f * gravity;
}

constexpr bool BobaSniperJK3MP( bool flying, bool targeted, int health, int maximum, float distanceSq ) {
	return !flying && !targeted && health == maximum && distanceSq > 800 * 800;
}

constexpr weapon_t BobaWeaponJK3MP( bool sniper, bool saber ) {
	return sniper ? weapon_t::WP_DISRUPTOR : saber ? weapon_t::WP_ROCKET_LAUNCHER : weapon_t::WP_BLASTER;
}

constexpr bool BobaAlternateJK3MP( weapon_t weapon, int health, int maximum ) {
	return weapon == weapon_t::WP_DISRUPTOR || ( weapon == weapon_t::WP_BLASTER && health < maximum * 0.5f );
}

constexpr bool BobaFacingJK3MP( float distanceSq, float dot ) {
	return dot > 0.5f || distanceSq * ( 1 - dot ) < 10000;
}

constexpr bool BobaFlameJK3MP( float distanceSq, bool facing, bool active ) {
	return active || ( distanceSq < 128 * 128 && facing );
}

constexpr bool BobaCanFlyJK3MP( bool onGround, float startZ, bool flipping ) {
	return !onGround && startZ != 0 && !flipping;
}

constexpr bool BobaSuppressJK3MP( bool rocket, int age, float impactDistanceSq, float missSq ) {
	return age < 10000 && impactDistanceSq >= ( rocket ? 256 * 256 : 128 * 128 ) &&
		   ( age <= 5000 || missSq <= ( rocket ? 512 * 512 : 256 * 256 ) );
}

} // namespace jkx
