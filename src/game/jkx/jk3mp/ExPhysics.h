// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

struct exPhysics_t {
	float mass;
	float bounce;
};

constexpr int EX_PHYS_STEP_MSEC = 50;

constexpr float GravityJK3MP( float previous, bool grounded, float gravity = 3.0f ) {
	return grounded ? 0.0f : previous + gravity > 512.0f ? 512.0f : previous + gravity;
}

inline void ImpactJK3MP( const exPhysics_t &part, const idVec3 &normal, idVec3 &velocity, float &gravity ) {
	// G_RunExPhys adds an impulse proportional to total *post-drag*
	// speed, not just the incoming component along the normal.
	const idVec3 impulse = normal * ( velocity.Length( ) * part.bounce );
	if ( impulse.z > 0.0f ) {
		gravity -= impulse.z * ( 1.0f - part.mass );
		if ( gravity < 0.0f ) {
			gravity = 0.0f;
		}
	}
	velocity = velocity + impulse;
}

}
