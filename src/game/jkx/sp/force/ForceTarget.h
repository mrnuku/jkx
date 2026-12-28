// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool GripPilotJK3( bool academy, bool occupied, bool driverVisible, bool hidden ) {
	return academy && occupied && driverVisible && !hidden;
}

constexpr bool TryGripSP( bool held, int now, int weaponUntil ) {
	return held && now >= weaponUntil;
}

constexpr int GripWeaponTimeSP( float scale ) {
	return int( 1000.0f * scale );
}

// InFront in both campaigns tests yaw alone. Academy also limits automatic
// acquisition, leaving key carriers available to an intentional hand trace.
constexpr bool GripEnemySP( bool academy, float facing, float distanceSquared, bool carriesKey, bool casterFixed ) {
	return facing > 0.2f && ( !academy || ( distanceSquared < 512 * 512 && !carriesKey && !casterFixed ) );
}

constexpr bool KeepGripSP( int rank, float facing, float distance ) {
	return rank != 2 || ( facing > 0.3f && distance <= 512.0f );
}

constexpr float GripCarrySpeedJK3( float offset ) {
	const float third = offset / 3.0f;
	return third < 2.0f ? 0.0f : third * third;
}

constexpr bool ThrowConeSP( float distance, float range, float facing, float cone, bool holdingCaster ) {
	return distance < range && facing >= ( holdingCaster ? cone - 0.3f : cone );
}

constexpr bool DodgeLightningSP( bool academy, bool saber, int levitation ) {
	return academy ? levitation > 0 : saber;
}

constexpr float drainGrabRangeJK3 = 64.0f;

constexpr bool KeepDrainGrabJK3( float distanceSquared ) {
	return distanceSquared <= drainGrabRangeJK3 * drainGrabRangeJK3;
}

} // namespace jkx
