// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// PM_ClientImpact is absent from Outcast multiplayer. Its DoImpact belongs
// to G_RunObject, not to slide contacts made by the player.
constexpr bool ClientImpactAllowed( gameVariant_t variant, float speed, int airborneTime ) {
	return ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP ) &&
		   speed >= 100.0f && airborneTime > 100;
}

constexpr bool EasyBreakBrush( gameVariant_t variant, bool glass, bool grate, int flags, int health ) {
	// Outcast checks bit 4 here even though its separate thin collision proxy uses bit 8.
	return glass || grate || ( flags & ( variant == gameVariant_t::JK2SP ? 4 : 8 ) ) ||
		   ( variant == gameVariant_t::JK3MP && health <= 10 );
}

constexpr float ClientImpactMagnitude( gameVariant_t variant, float speed, bool easyBreakBrush ) {
	// Human clients have mass 10 in SP and default to 10 on Academy servers.
	// Keep Q4's rigid body mass independent of this damage calculation.
	const float magnitude = speed * 10.0f / ( variant == gameVariant_t::JK3MP ? 10.0f : 50.0f );
	return easyBreakBrush ? magnitude * 2.0f : magnitude;
}

constexpr float ImpactForce( gameVariant_t variant, float magnitude, float dot, bool water ) {
	if ( magnitude < 100.0f || dot < 0.2f ) {
		return 0.0f;
	}
	const float force = dot * ( magnitude / 50.0f );
	if ( !water ) {
		return force;
	}
	return variant == gameVariant_t::JK3SP ? force * 0.33333f : force / 3.0f;
}

// G_RunObject reaches the outbound saber in Outcast. Academy explicitly
// skips WP_SABER here. The hilt has mass ten, a linear trajectory and no
// takedamage, so the object branch only transfers force to the contact.
constexpr float SaberObjectForce( gameVariant_t variant, float speed, float dot, bool water, int target ) {
	if ( variant != gameVariant_t::JK2MP ) {
		return 0;
	}
	const float force = ImpactForce( variant, speed * 10.0f / 10.0f, dot, water );
	// Raven preserves the original player-zero exception even on a server.
	if ( force < ( target == 0 ? 10.0f : 1.0f ) ) {
		return 0;
	}
	return force;
}

constexpr int SaberObjectImpact( gameVariant_t variant, float speed, float dot, bool water, int target ) {
	// G_Damage truncates the force. G_ApplyKnockback uses the full value.
	return int( SaberObjectForce( variant, speed, dot, water, target ) );
}

constexpr int ImpactInjury( gameVariant_t variant, float magnitude, float force, bool grounded, bool architecture,
							float forceJumpZStart, float height ) {
	if ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP ) {
		return 0;
	}
	// Academy moved this exception into the vehicle branch.
	if ( variant == gameVariant_t::JK2SP && forceJumpZStart != 0.0f ) {
		magnitude = height >= forceJumpZStart ? 0.0f : ( forceJumpZStart - height ) / 3.0f;
	}
	if ( magnitude < 700.0f ) {
		return 0;
	}
	if ( grounded && magnitude < 1000.0f ) {
		magnitude /= 2.0f;
	}
	// Breaking architecture in Academy absorbs less of the blow than glass.
	magnitude /= 40.0f;
	magnitude -= force / ( variant == gameVariant_t::JK3SP && architecture ? 8.0f : 2.0f );
	return magnitude >= 1.0f ? int( magnitude / 2.0f ) : 0;
}
} // namespace jkx
