#pragma once

namespace jkx {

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

} // namespace jkx
