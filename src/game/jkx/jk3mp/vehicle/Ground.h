#pragma once

#include "../../vehicle/AnimalGait.h"

namespace jkx {
constexpr int waterJumpDurationJK3MP = 2000;

constexpr bool WaterJumpActiveJK3MP( int now, int until ) {
	return now < until && now >= until - waterJumpDurationJK3MP;
}

template<class Probe> constexpr bool WaterJumpLedgeJK3MP( int level, bool timed, Probe probe ) {
	return level == 2 && !timed && probe( 4 ) && !probe( 20 );
}

constexpr bool WaterJumpLandJK3MP( float z, float dot, float normal, float slope ) {
	return normal >= slope && ( z <= 0 || dot <= 10 );
}

// PM_Friction adds water drag independently of the profile contribution.
// The sub-unit early return zeros lateral drift but allows sinking.
constexpr float SpeederFrictionJK3MP( float length, float profile, float seconds, int waterLevel, bool knockback ) {
	if ( length < 1 ) {
		return 0;
	}
	const float drop =
		( knockback ? 0.0f : ( length < 100 ? 100 : length ) * profile * seconds ) + length * waterLevel * seconds;
	return drop >= length ? 0.0f : ( length - drop ) / length;
}

constexpr float SpeederSwimLimitJK3MP( float wish, float speed ) {
	return wish > speed * 0.5f ? speed * 0.5f : wish;
}

// All three MP ground families turn using the previous speed. Scale the
// signed arc before applying the family's limit, including in reverse.
constexpr float GroundYawStepJK3MP( float arc, float speed, float maximum, float limit, float timeModifier ) {
	if ( maximum <= 0.0f || limit <= 0.0f || speed == 0.0f ) {
		return 0.0f;
	}
	if ( arc > 180.0f ) {
		arc -= 360.0f;
	} else if ( arc < -180.0f ) {
		arc += 360.0f;
	}
	const float scaled = arc * ( ( speed < 0.0f ? -speed : speed ) / maximum );
	return ( scaled > limit ? limit : scaled < -limit ? -limit : scaled ) * ( timeModifier * 0.2f );
}

constexpr float BankTowardJK3MP( float angle, float target, float step ) {
	return angle >= target + step ? angle - step : angle <= target - step ? angle + step : target;
}

// PM_SetVehicleAngles applies less of the fore/aft mass bias in liquid.
constexpr float SpeederPitchJK3MP( float pitch, float slope, float center, bool flying, bool immersed, bool surface ) {
	const float bias = center * 90.0f;
	if ( immersed ) {
		return pitch * 0.75f + bias * 0.5f;
	}
	if ( flying ) {
		return pitch * 0.5f + bias;
	}
	return surface ? slope + ( pitch - slope ) * 0.5f + bias * 0.5f : slope;
}

// PM_GetOkWeaponForVehicle takes the first owned eligible Raven ordinal.
// The native inventory keeps melee, saber and blaster in slots 12, 2 and 1.
constexpr bool SpeederBoostWeaponJK3MP( int slot, int weapons, bool saberActive ) {
	if ( slot != 12 && slot != 2 && slot != 1 ) {
		return ( weapons & ( 1 << 12 ) ) || ( ( weapons & ( 1 << 2 ) ) && !saberActive );
	}
	return slot == 12 || ( slot == 2 && !saberActive );
}

// Ground control recovers at equality. Fighter damage uses a different boundary.
constexpr bool GroundShockJK3MP( int now, int until ) {
	return now < until;
}

constexpr float WalkerLimitJK3MP( float maximum, bool walking, bool shocked ) {
	const float limit = shocked ? maximum * 0.5f : maximum;
	return walking ? limit * 0.275f : limit;
}

constexpr float SpeederSpeedJK3MP( float speed, float modifier, bool shocked ) {
	return shocked ? speed * ( modifier / 60.0f ) : speed;
}

constexpr float SpeederShockYawJK3MP( float speed, float modifier, bool shocked, float wave ) {
	return shocked && speed != 0.0f ? wave * 3.0f * modifier : 0.0f;
}

constexpr bool GroundBoostJK3MP( int now, int until, int recharge, float turboSpeed, bool alternate, bool allowed,
								 bool shocked = false ) {
	// Raven left automatic turbo disabled. Only the hand weapon test is bypassed.
	return alternate && ( allowed || shocked ) && turboSpeed > 0.0f && now - until > recharge;
}

constexpr bool SlideBrakeJK3MP( bool braking, int now, int until, int forward, bool flying, float roll ) {
	return forward < 0 && ( braking || ( now > until && !flying && ( roll > 25.0f || roll < -25.0f ) ) );
}

constexpr float GroundLimitJK3MP( float maximum, float turboSpeed, int now, int until, bool animalWalk ) {
	return now < until ? turboSpeed : animalWalk && now > until ? maximum * 0.275f : maximum;
}

} // namespace jkx
