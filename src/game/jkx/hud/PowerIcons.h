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
