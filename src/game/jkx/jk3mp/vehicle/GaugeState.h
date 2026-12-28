// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Spawner overrides stay with the hull across pilot changes. Replay on
// confirmed entry only, even when the vehicle has no driver or weapons.
constexpr bool ReplayHullReticleJK3MP( int clientNum, bool showHealth, int teamOwner ) {
	return clientNum >= 0 && ( showHealth || teamOwner != 0 );
}

// PM_VehicleWeaponAnimate publishes the chosen torso pose. A remote
// rider has neither the pilot command nor the weapon's acceptance result.
struct riderStrikeMP_t {
	int pilot = 0;
	int life  = 0;
	int start = 0;
	int end	  = 0;
	int pose  = 0;

	constexpr bool Valid( ) const {
		return pilot && pose >= 1 && pose <= 5 && end > start;
	}

	constexpr bool Active( int owner, int generation, int now ) const {
		return Valid( ) && pilot == owner && life == generation && start <= now && now < end;
	}
};

constexpr int RiderStrikeJK3MP( bool saber, int right ) {
	return saber ? ( right < 0 ? 4 : 5 ) : ( right < 0 ? 1 : right > 0 ? 2 : 3 );
}

constexpr const char *RiderStrikeNameJK3MP( bool animal, int pose ) {
	switch ( pose ) {
		case 1:
			return animal ? "BOTH_VT_ATL_G" : "BOTH_VS_ATL_G";
		case 2:
			return animal ? "BOTH_VT_ATR_G" : "BOTH_VS_ATR_G";
		case 3:
			return animal ? "BOTH_VT_ATF_G" : "BOTH_VS_ATF_G";
		case 4:
			return animal ? "BOTH_VT_ATL_S" : "BOTH_VS_ATL_S";
		case 5:
			return animal ? "BOTH_VT_ATR_S" : "BOTH_VS_ATR_S";
		default:
			return nullptr;
	}
}

// WP_FireVehicleWeapon warns only for barrels that could have fired.
// Linked banks need all sockets ready before testing the combined cost.
constexpr bool VehicleAmmoWarningJK3MP( int bank, int ready, int next, bool linked, int rounds, int cost ) {
	if ( !ready ) {
		return false;
	}
	if ( rounds <= 0 ) {
		return true;
	}
	if ( !linked ) {
		return ( ready & ( ( next & bank ) ? next : bank & -bank ) ) && rounds < cost;
	}
	if ( ( ready & bank ) != bank ) {
		return false;
	}
	for ( int bits = bank; bits; bits &= bits - 1 ) {
		rounds -= cost;
	}
	return rounds < 0;
}

// Only the pilot's two banks are shown on swoopvehiclehud. Keep display
// state separate from vehicle command replay and authoritative ordnance.
struct vehicleGaugeMP_t {
	int pilot		 = 0;
	int life		 = 0;
	int primary		 = 0;
	int secondary	 = 0;
	int lock		 = -1;
	int links		 = 0;
	int warning		 = 0;
	int warningUntil = 0;

	constexpr bool Matches( int owner, int generation ) const {
		return pilot && pilot == owner && life == generation;
	}

	constexpr bool Publish( const vehicleGaugeMP_t &previous, int now, int next ) const {
		return pilot && ( !previous.Matches( pilot, life ) || links != previous.links || lock != previous.lock ||
						  warningUntil != previous.warningUntil || warning != previous.warning ||
						  ( now >= next && ( primary != previous.primary || secondary != previous.secondary ) ) );
	}
};

// The pilot view uses vehicle weaponstate for the bank, and playerstate
// for the lock clock. Never pair that clock with a replacement target.
struct vehicleLockMP_t {
	int	 pilot	= 0;
	int	 life	= 0;
	int	 target = -1;
	int	 start	= 0;
	int	 bank	= 0;
	bool frozen = false;

	constexpr bool MatchesGauges( const vehicleGaugeMP_t &state ) const {
		return state.Matches( pilot, life ) && target != -1 && target == state.lock && ( bank == 1 || bank == 2 ) &&
			   start > 0;
	}

	constexpr bool Changed( const vehicleLockMP_t &previous ) const {
		return pilot != previous.pilot || life != previous.life || target != previous.target ||
			   start != previous.start || bank != previous.bank || frozen != previous.frozen;
	}
};

} // namespace jkx
