// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {

// OpenJK's WP_LoadWeaponParms moved Raven's weapon constants into six
// independently overridable fields. Match by name because the two campaigns
// give the same weapons different ordinals. All stock radii are whole units.
inline bool ApplyWeaponDamageDefaults( const char *name, bool academy, idDict &fields ) {
	struct row_t {
		const char *weapon;
		int			values[ 6 ];
		bool		academyOnly = false;
	};

	static const char *const keys[]		= { "damage",		"altdamage",	   "splashdamage",
											"splashradius", "altsplashdamage", "altsplashradius" };
	static const row_t		 defaults[] = { { "wp_none", { } },
											{ "wp_saber", { } },
											{ "wp_bryar_pistol", { 14, 14 } },
											{ "wp_blaster_pistol", { 14, 14 } },
											{ "wp_blaster", { 20, 20 } },
											{ "wp_disruptor", { 14, 12 } },
											{ "wp_bowcaster", { 45, 45 } },
											{ "wp_repeater", { 8, 60, 0, 0, 60, 128 } },
											{ "wp_demp2", { 15, 15, 0, 0, 15, 256 } },
											{ "wp_flechette", { 15, 20, 0, 0, 20, 128 } },
											{ "wp_rocket_launcher", { 100, 100, 100, 160, 100, 160 } },
											{ "wp_thermal", { 100, 100, 90, 128, 90, 128 } },
											{ "wp_trip_mine", { 150, 150, 90, 256, 90, 256 } },
											{ "wp_det_pack", { 100, 100, 200, 200, 200, 128 } },
											{ "wp_stun_baton", { 22, 22 } },
											{ "wp_melee", { } },
											{ "wp_emplaced_gun", { 150, 150 } },
											{ "wp_bot_laser", { 14, 14 } },
											{ "wp_turret", { } },
											{ "wp_atst_main", { 25, 25 } },
											{ "wp_atst_side", { 75, 130, 10, 16, 130, 200 } },
											{ "wp_tie_fighter", { 150, 150 } },
											// The alternate shot uses the repeater's damage at fire time.
											{ "wp_rapid_fire_conc", { 150, 0 } },
											{ "wp_concussion", { 150, 225, 50, 300 }, true },
											{ "wp_jawa", { 14, 14 }, true },
											{ "wp_tusken_rifle", { }, true },
											{ "wp_tusken_staff", { }, true },
											{ "wp_scepter", { }, true },
											{ "wp_noghri_stick", { }, true } };
	for ( const row_t &row : defaults ) {
		if ( ( row.academyOnly && !academy ) || idStr::Icmp( name, row.weapon ) ) {
			continue;
		}
		// Keep authored values, including explicit zero and fractional radii.
		int index = 0;
		for ( const char *key : keys ) {
			if ( !fields.FindKey( key ) ) {
				fields.SetInt( key, row.values[ index ] );
			}
			++index;
		}
		return true;
	}
	return false;
}

}
