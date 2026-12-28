// Copyright (C) 2026 JKX
#pragma once

#include "../mp/ForceLoadout.h"

namespace jkx {
constexpr bool CampaignRecoveryIcon( int now, int recovery, bool zoom ) {
	return !zoom && recovery > now;
}

// BG_CycleForce omits the four passive skills. Holocrons still show them,
// in both games' full forcePowerSorted order rather than their bit order.
namespace powerIcons {
using fp			   = forceLoadout_t;
constexpr int sorted[] = { fp::Telepathy, fp::Heal, fp::Absorb,	   fp::Protect,		 fp::TeamHeal,	   fp::Levitation,
						   fp::Speed,	  fp::Push, fp::Pull,	   fp::See,			 fp::Lightning,	   fp::Drain,
						   fp::Rage,	  fp::Grip, fp::TeamForce, fp::SaberOffense, fp::SaberDefense, fp::SaberThrow };
static_assert( sizeof( sorted ) / sizeof( sorted[ 0 ] ) == fp::Count );

constexpr bool Duration( int power ) {
	return power == fp::Heal || power == fp::Speed || power == fp::Telepathy || power == fp::Rage ||
		   power == fp::Protect || power == fp::Absorb || power == fp::See;
}

constexpr bool Show( bool spectator, bool zoom ) {
	return !spectator && !zoom;
}

// The active strip follows forcePowersActive. A zero deadline means off,
// including the first server frame. Rage recovery is a separate trailing icon.
constexpr int DurationMask( int now, bool speed, bool trick, int seeing, int rage, int protect, int absorb ) {
	return ( speed ? 1 << fp::Speed : 0 ) | ( trick ? 1 << fp::Telepathy : 0 ) |
		   ( seeing > 0 && seeing >= now ? 1 << fp::See : 0 ) | ( rage > 0 && rage >= now ? 1 << fp::Rage : 0 ) |
		   ( protect > 0 && protect >= now ? 1 << fp::Protect : 0 ) |
		   ( absorb > 0 && absorb >= now ? 1 << fp::Absorb : 0 );
}

// Both CG_DrawPowerupIcons and the team strip follow PW order. Carried
// flags have no clock, even when a timed pickup is also active.
constexpr const char *pickups[]	  = { "rflag", "bflag", "jlight", "dklight", "fboon", "ysamari" };
constexpr int		  pickupCount = sizeof( pickups ) / sizeof( pickups[ 0 ] );

constexpr bool VisiblePickup( int slot, bool red, bool blue, int now, int expiry ) {
	return slot == 0 ? red : slot == 1 ? blue : expiry > now;
}

constexpr int Seconds( int now, int expiry ) {
	return expiry > now && ( expiry - now ) / 1000 < 999 ? ( expiry - now ) / 1000 : -1;
}

constexpr int ColumnX( int slot ) {
	return 10 + slot / 9 * 42;
}

constexpr int ColumnY( int slot ) {
	return 10 + slot % 9 * 42;
}

constexpr int ActiveX( bool academy, int slot ) {
	return ( academy ? 160 : 96 ) + slot * 42;
}

constexpr int ActiveY( bool academy ) {
	return academy ? 332 : 400;
}
} // namespace powerIcons
} // namespace jkx
