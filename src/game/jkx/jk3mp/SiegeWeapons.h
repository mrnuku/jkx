// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct siegeWeapons_t {
	int	 mask;
	int	 slot;
	int	 unsupported;
	int	 blaster;
	int	 powercell;
	int	 metalBolts;
	int	 rockets;
	int	 thermal;
	int	 tripmine;
	int	 detpack;
	bool doubleAmmo;
};

// ClientSpawn ranks weapons by the codemp ordinal, independently of the
// native inventory slot. A class that carries a saber always starts with it.
constexpr siegeWeapons_t SiegeWeapons( int weapons, bool extraAmmo, bool singleRocket ) {
	constexpr int  melee   = 2;
	constexpr int  saber   = 3;
	constexpr int  pistol  = 4;
	constexpr int  rocket  = 11;
	constexpr int  detpack = 14;
	constexpr int  oldBryar = 16;
	constexpr int  slots[]	= { -1, 15, 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 13 };
	siegeWeapons_t result  = { };
	// BG_SiegeParseClassFile ensures a melee fallback for every non-Jedi.
	const bool hasSaber = ( weapons & ( 1 << saber ) ) != 0;
	if ( !hasSaber ) {
		weapons |= 1 << melee;
	}
	// Emplaced and turret weapons remain owned by their mounted actors.
	result.unsupported = weapons & ~( ( 1 << ( oldBryar + 1 ) ) - 1 );
	for ( int weapon = 1; weapon <= oldBryar; ++weapon ) {
		if ( !( weapons & ( 1 << weapon ) ) ) {
			continue;
		}
		result.mask |= 1 << slots[ weapon ];
		if ( !hasSaber || weapon == saber ) {
			result.slot = slots[ weapon ];
		}
		if ( weapon < pistol ) {
			continue;
		}
		// Rockets have a fixed Siege allowance and never set EF_DOUBLE_AMMO.
		if ( weapon == rocket ) {
			result.rockets = singleRocket ? 1 : 10;
			continue;
		}
		result.doubleAmmo	 = extraAmmo;
		const int maximum	 = extraAmmo ? 600 : 300;
		const int explosives = extraAmmo ? 20 : 10;
		// Each owned weapon fills its ammoData pool, even when shared.
		switch ( weapon ) {
			case pistol:
			case oldBryar:
			case 5: // blaster
				result.blaster = maximum;
				break;
			case 6: // disruptor
			case 7: // bowcaster
			case 9: // DEMP2
				result.powercell = maximum;
				break;
			case 8:	 // repeater
			case 10: // flechette
			case 15: // concussion
				result.metalBolts = maximum;
				break;
			case 12:
				result.thermal = explosives;
				break;
			case 13:
				result.tripmine = explosives;
				break;
			case detpack:
				result.detpack = explosives;
				break;
		}
	}
	return result;
}
} // namespace jkx
