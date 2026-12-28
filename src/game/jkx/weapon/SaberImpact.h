// Copyright (C) 2026 JKX
#pragma once

#include "../jk3/weapon/SaberProfile.h"

class idActor;
class idEntity;

namespace jkx {
// CheckSaberDamage checks the first group's flag twice in Academy MP.
constexpr bool SaberSeverGateJK3( bool arena, bool group2, bool disabled, bool disabled2 ) {
	return !( !arena && group2 ? disabled2 : disabled );
}

constexpr int SaberImpulseBitMP( int index, bool group2, float primaryScale ) {
	return primaryScale > 0.0f ? 1 << ( ( index >= 8 ? 1 : 0 ) + ( group2 ? 2 : 0 ) ) : 0;
}

// G_Damage enters the multiplier block only for the two primary bits.
// The B2 bits alone still lock movement and can join a merged B1 hit.
constexpr float SaberVelocityScaleMP( int flags, float velocity, float profile ) {
	return flags & 3 ? ( velocity == 0.0f ? 1.0f : velocity ) * profile : velocity;
}

// WP_SaberRadiusDamage tests the general monster flag in MP. Campaign
// sand creatures have a separate flag and do not grant this protection.
constexpr bool SaberSplashHeldJK3( bool multiplayer, bool rancor, bool wampa ) {
	return multiplayer || rancor || wampa;
}

constexpr bool SaberSplashFallJK3( float strength, float distance, float radius, bool grounded ) {
	return strength > 50.0f && ( distance < radius * 0.5f || grounded );
}

constexpr float SaberSplashScaleJK3( float distance, float radius ) {
	// Both radius functions scale up with distance despite the field comment.
	return radius > 0.0f && distance <= radius ? distance / radius : 0.0f;
}

constexpr int SaberImpulseStrengthSP( int damage, float scale ) {
	const float strength = ( damage > 200 ? 200 : damage ) * scale;
	return strength >= 60.0f ? 60 : strength > 0.0f ? int( strength ) : 0;
}

// Pass per-blade G_Damage flags through the synchronous native damage call.
// Nested hits restore the previous context. No actor state enters a save or snapshot.
class saberImpact_t {
public:
	saberImpact_t( const idActor &owner, int index, const idEntity &victim, int flags );
	~saberImpact_t( );
	saberImpact_t( const saberImpact_t & )			  = delete;
	saberImpact_t &operator=( const saberImpact_t & ) = delete;
	static float ScaleSP( const idEntity *attacker, const idEntity &victim );
	static void AdjustMP( const idEntity *attacker, const idEntity &victim, float &velocity, bool &lock );

private:
	const idActor			   &owner;
	const idEntity			   &target;
	int							blade;
	int							flags;
	const saberImpact_t		   *previous;
	static const saberImpact_t *current;
};

int SaberImpulseFlagsMP( const idActor &owner, int index );
} // namespace jkx
