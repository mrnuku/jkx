// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_AddBracketedEnt reserves MAX_CLIENTS + 16 entries before any
// projection or visibility checks. The PC release has 32 player slots.
constexpr int bracketCapacityJK3MP = 32 + 16;

constexpr bool BracketRangeJK3MP( bool targeted, float distance ) {
	return targeted || distance >= 2000;
}

constexpr float asteroidRangeJK3MP = 10000.0f;
constexpr float missileRangeJK3MP  = 3000.0f;

struct missileAlarmJK3MP_t {
	int sound;
	int delay;
};

// CG_DrawRadar enlarges the rocket only on the frame that plays the alarm.
constexpr missileAlarmJK3MP_t MissileAlarmJK3MP( bool targeted, int deadline, int now, float distance ) {
	if ( !targeted || deadline >= now ) {
		return { 0, 0 };
	}
	if ( distance > missileRangeJK3MP * 0.66f ) {
		return { 1, 1000 };
	}
	if ( distance > missileRangeJK3MP / 3.0f ) {
		return { 2, 500 };
	}
	return { 3, 250 };
}

constexpr bool AsteroidInRangeJK3MP( float distance, float radius ) {
	return radius > 0 && distance < radius + asteroidRangeJK3MP;
}

constexpr float AsteroidIconJK3MP( float radius ) {
	const float scale = radius / 2000.0f;
	return 9.0f * ( scale < 0.2f ? 0.2f : scale > 3.0f ? 3.0f : scale );
}

constexpr int AsteroidAlarmJK3MP( float surface ) {
	return surface > asteroidRangeJK3MP * 0.66f ? 1000 : surface > asteroidRangeJK3MP / 3.0f ? 400 : 100;
}

template<class Sample> constexpr bool AsteroidDangerJK3MP( float surface, Sample &sample ) {
	if ( surface < 1200.0f ) {
		return true;
	}
	// The initial check uses horizontal range. Subsequent samples test
	// the full separation, including height, through 4.5 seconds.
	for ( int elapsed = 500; elapsed < 5000; elapsed += 500 ) {
		if ( sample( elapsed ) <= 1200.0f ) {
			return true;
		}
	}
	return false;
}

constexpr float TargetVehicleAlphaJK3MP( int elapsed ) {
	return elapsed < 0 || elapsed >= 3000 ? 0.0f : elapsed <= 1000 ? 1.0f : ( 3000 - elapsed ) / 2000.0f;
}

constexpr int VehicleRegionDamageJK3MP( int flags, int region ) {
	return ( ( flags >> region ) & 1 ) | ( ( ( flags >> ( region + 4 ) ) & 1 ) << 1 );
}

constexpr float RadarScaleJK3MP( float height, bool player, bool vehicle ) {
	const float delta = height / ( vehicle ? 4096.0f : 1024.0f );
	const float upper = player ? 1.0f : 0.5f;
	return 1.0f + ( delta < -0.5f ? -0.5f : delta > upper ? upper : delta );
}

constexpr float RadarDistanceJK3MP( float distance, float range, bool pinned ) {
	// Only vehicles in motion and EF_RADAROBJECT entities stay on the rim.
	return distance > range * 0.8f ? ( pinned ? 48.0f : -1.0f ) : distance * 60.0f / range;
}

constexpr float RadarVoiceJK3MP( int until, int time ) {
	return until + 2000 > time ? ( until + 2000 - time ) / 3000.0f : 0;
}

constexpr float BracketSizeJK3MP( float distance, float radius ) {
	const float size = radius * 400.0f / ( distance > 1 ? distance : 1 );
	return size < 1 ? 1 : size;
}

// CG_BracketEntity uses the driver's team first. Unlike the radar icon,
// an empty vehicle can still have an authored teamowner.
constexpr int BracketSideJK3MP( bool driven, bool allied, int owner, int side ) {
	if ( driven ) {
		return allied ? 1 : -1;
	}
	return !owner ? 0 : owner == side ? 1 : -1;
}

constexpr bool BracketTargetJK3MP( int mount, int pilot, int lock, int aim ) {
	return lock == mount || ( pilot != -1 && ( lock == pilot || aim == pilot ) );
}

constexpr bool ShowObjectiveJK3MP( int number, int completed, bool visible ) {
	return visible && number > 0 && number <= 16 && !( completed & ( 1 << ( number - 1 ) ) );
}
}
