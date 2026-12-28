// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_Damage checks for an expired effect before drawing. The expanding
// pulse checks again after damage, so the first deadline wins.
constexpr int DempDurationJK3MP( int now, int until, bool fighter, bool extended, int draw ) {
	return fighter || until >= now ? 0 : ( extended ? 3000 : 300 ) + draw;
}

// G_MissileImpact extends the existing deadline, including the duration
// granted by this same hit. Only ship-mounted ion guns affect a fighter.
constexpr int DempImpactJK3MP( int now, int until, bool speeder, bool landed, bool suspended, int extra ) {
	if ( !speeder || landed || suspended ) {
		return until;
	}
	const int remaining = until > now ? until - now : 0;
	return now + ( remaining >= 4000 - extra ? 4000 : remaining + extra );
}

// A pre-damage seat packet puts its model selector in this position.
constexpr int mountDamageVersionJK3MP = 255;

constexpr bool MountModelJK3MP( int choice ) {
	return choice >= -1 && choice < mountDamageVersionJK3MP - 1;
}

enum shipRegionMP_t {
	SHIP_UNKNOWN = -1,
	SHIP_FRONT,
	SHIP_BACK,
	SHIP_RIGHT,
	SHIP_LEFT
};

// G_Damage checks surface > 0. SHIPSURF_FRONT is zero in codemp,
// unlike the campaign enum. A collision can still break off the nose.
constexpr bool ShipHitJK3MP( shipRegionMP_t region, int take ) {
	return region > SHIP_FRONT && region <= SHIP_LEFT && take > 0;
}

// SHIPSURF_BROKEN_A..G are shared physical parts. Losing the rear
// removes the lower wing and gear on both sides, not either upper wing.
constexpr int RemovedShipPartsJK3MP( shipRegionMP_t region ) {
	switch ( region ) {
		case SHIP_FRONT:
			return 0x40;
		case SHIP_BACK:
			return 0x2b;
		case SHIP_RIGHT:
			return 0x32;
		case SHIP_LEFT:
			return 0x0d;
		default:
			return 0;
	}
}

constexpr int ShipThresholdJK3MP( float point ) {
	return int( point ) + ( point > int( point ) ? 1 : 0 );
}

// Raven's release tests heavy first, then light. OpenJK exchanged
// the thresholds and the test order. When neither band matches, the
// previous damage indicators remain until the component is destroyed.
constexpr int ShipDamageFlagsJK3MP( int flags, shipRegionMP_t region, int damage, int limit, int malfunction, int armor,
									bool collision = false ) {
	if ( region < SHIP_FRONT || region > SHIP_LEFT || limit < 0 || ( !collision && ( !limit || damage <= 0 ) ) ) {
		return flags;
	}
	const int light = 1 << region;
	const int heavy = light << 4;
	if ( damage >= limit ) {
		return flags | light | heavy;
	}
	const bool	configured = malfunction > 0 && armor > 0;
	const float ratio	   = configured ? float( malfunction ) / float( armor ) : 0.0f;
	const float point	   = limit * ( ratio > 0.99f ? 0.99f : ratio );
	if ( damage <= ShipThresholdJK3MP( configured ? point * 0.25f : limit * 0.66f ) ) {
		return ( flags | heavy ) & ~light;
	}
	if ( damage <= ShipThresholdJK3MP( configured ? point : limit * 0.14f ) ) {
		return ( flags | light ) & ~heavy;
	}
	return flags;
}

struct shipStatusMP_t {
	int shields;
	int flags;
	int removed;

	constexpr int Packed( ) const {
		const int charge = shields < 0 ? 0 : shields > 65535 ? 65535 : shields;
		return charge | ( ( flags & 255 ) << 16 ) | ( ( removed & 127 ) << 24 );
	}
};

constexpr shipStatusMP_t ShipStatusJK3MP( int word ) {
	return { word & 65535, ( word >> 16 ) & 255, ( word >> 24 ) & 127 };
}
} // namespace jkx
