// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ForceGrip ejects immediately on acquisition. ForceThrow instead uses
// the rank left by Absorb, independent of the rider's counter rank.
constexpr bool EjectRiderJK3MP( bool grip, int rank, float distance, bool down ) {
	return grip || ( rank == 3 && !down && distance <= 128.0f );
}

// ForceThrow gathers ET_ITEM, loose limbs and settled thermals too, but
// neither arena game has an impulse branch for them. Pull does not
// reflect a moving missile.
constexpr bool PushMissileMP( bool pull, bool moving, bool deployment ) {
	return !pull && moving && !deployment;
}

constexpr bool PushButtonJK3MP( bool pull, int flags ) {
	return !pull && ( flags & 2 ) != 0;
}

constexpr bool ThrowReachMP( float distance, float dot, bool waistClear, bool academy, bool eyeClear ) {
	return distance < 1024.0f && dot >= 0.6 && ( waistClear || ( academy && eyeClear ) );
}

constexpr int ThrowSpeed( int rank, int counter, float distance ) {
	const int power	   = 256 * rank;
	const int resisted = !counter ? power : counter >= rank ? 0 : rank - counter == 1 ? power / 5 : power * 3 / 5;
	const int speed	   = static_cast<int>( resisted - distance * 0.7 );
	return speed < 16 ? 16 : speed;
}

constexpr float ReflectedSpeedMP( float speed, bool own ) {
	return own ? speed * 1.5f : speed;
}

// Reliable corrections can arrive before a missile enters the PVS.
// Never apply a future leg to the old trajectory, or reuse a freed slot.
struct missileSpeedMP_t {
	int	  spawnId = 0;
	int	  time	  = 0;
	float speed	  = 0.0f;
	bool  shrapnelGravity = false;

	constexpr bool Matches( int id, int launchTime ) const {
		return spawnId == id && time <= launchTime && speed > 0.0f;
	}

	constexpr missileSpeedMP_t ForLaunch( int id, int launchTime ) const {
		return Matches( id, launchTime ) ? *this : missileSpeedMP_t{ };
	}
};
}
