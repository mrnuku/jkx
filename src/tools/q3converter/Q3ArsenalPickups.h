// Historical JK2 arsenal source classes from 1b7f5a605, not a generic Q3 item claim.
#ifndef __Q3_CONVERTER_ARSENAL_PICKUPS_H__
#define __Q3_CONVERTER_ARSENAL_PICKUPS_H__
#include "Q3Entities.h"

namespace q3converter {
struct jk2ArsenalPickup_t {
	const char *sourceClass;
	const char *nativeClass;
	int			slot;
	bool		ammoOnly;
};

inline const jk2ArsenalPickup_t *JK2ArsenalPickup( int slot, bool ammoOnly ) {
	static const jk2ArsenalPickup_t rows[] = { { "weapon_disruptor", "jkx_source_weapon_disruptor", 3, false },
											   { "weapon_bowcaster", "jkx_source_weapon_bowcaster", 4, false },
											   { "weapon_repeater", "jkx_source_weapon_repeater", 5, false },
											   { "weapon_demp2", "jkx_source_weapon_demp2", 6, false },
											   { "weapon_flechette", "jkx_source_weapon_flechette", 7, false },
											   { "weapon_rocket_launcher", "jkx_source_weapon_rocket", 8, false },
											   { "weapon_thermal", "jkx_source_weapon_thermal", 9, false },
											   { "weapon_trip_mine", "jkx_source_weapon_tripmine", 10, false },
											   { "weapon_det_pack", "jkx_source_weapon_detpack", 11, false },
											   { "weapon_stun_baton", "jkx_source_weapon_baton", 12, false },
											   { "ammo_rockets", "jkx_source_ammo_rockets", 8, true },
											   { "ammo_thermal", "jkx_source_ammo_thermal", 9, true },
											   { "ammo_tripmine", "jkx_source_ammo_tripmine", 10, true },
											   { "ammo_detpack", "jkx_source_ammo_detpack", 11, true } };
	for ( int index = 0; index < 14; ++index ) {
		if ( rows[ index ].slot == slot && rows[ index ].ammoOnly == ammoOnly ) {
			return &rows[ index ];
		}
	}
	return NULL;
}

inline const jk2ArsenalPickup_t *JK2ArsenalPickup( const entityView_t &entities, const entityString_t &classname ) {
	for ( int slot = 3; slot <= 12; ++slot ) {
		for ( int kind = 0; kind < 2; ++kind ) {
			const jk2ArsenalPickup_t *row = JK2ArsenalPickup( slot, kind != 0 );
			if ( row != NULL && entities.Equal( classname, row->sourceClass ) ) {
				return row;
			}
		}
	}
	return NULL;
}
}
#endif
