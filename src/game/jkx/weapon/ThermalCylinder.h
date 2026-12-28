// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// FX_RepeaterAltHitPlayer omits the direction in both campaigns. Both
// arena implementations pass the same contact normal as a wall impact.
constexpr bool RepeaterRippleUp( bool arena, bool actor ) {
	return !arena && actor;
}

// FX_Add avoids freeing an effect until the clock passes its kill time.
constexpr bool CylinderVisible( int age, int life ) {
	return life > 0 && age >= 0 && age <= life;
}

// Only Academy MP delegates fixed-length cylinders to CParticle::Cull.
// The original fx_nearCull value is already compared to squared distance.
constexpr bool CylinderInView( bool academyArena, float forward, float distanceSquared, float nearCull = 16.0f ) {
	return !academyArena || ( forward >= 0 && distanceSquared >= nearCull );
}

// FxScheduler first culls a primitive against the view, then schedules
// an evenly distributed group in steps of (max - min) / count.
constexpr bool ImpactVisibleJK3( float range, float distanceSquared, bool arena = false ) {
	// Academy's MP FxTemplate consumes cullrange without setting mCullRange.
	return arena || range <= 0.0f || distanceSquared <= range * range;
}

constexpr int ImpactDelayJK3( int index, int count, int minimum, int maximum ) {
	return count > 0 ? index * ( maximum - minimum ) / count : 0;
}

// FX_LINEAR plus FX_NONLINEAR is an even blend with a second ramp
// which remains at the initial radius until its own authored breakpoint.
constexpr float ThermalRadius( float start, float end, float percent, float age ) {
	if ( percent <= 0 ) {
		return start + ( end - start ) * age;
	}
	const float phase	= percent / 100.0f;
	const float delayed = age > phase && phase < 1.0f ? ( age - phase ) / ( 1.0f - phase ) : 0.0f;
	return start + ( end - start ) * ( age + delayed ) * 0.5f;
}

constexpr int ThermalSides( bool arena, float distance, float fov ) {
	const int	maximum = arena ? 32 : 40;
	const float detail	= 1.0f - distance * ( fov / 90.0f ) / ( arena ? 1024.0f : 2048.0f );
	const int	sides	= int( maximum * detail );
	return sides < 8 ? 8 : sides > maximum ? maximum : sides;
}

// RB_SurfaceCylinder uses size2 at origin and size at oldorigin.
// A negative length reverses the axial displacement, never the UVs.
struct cylinderRim_t {
	float offset;
	float radius;
	float t;
};

constexpr cylinderRim_t CylinderRim( bool farEnd, float length, float size, float size2 ) {
	return farEnd ? cylinderRim_t{ length, size, 0.0f } : cylinderRim_t{ 0.0f, size2, 1.0f };
}
}
