// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {

// IT_Name stores each record at its g_items.h ordinal, independently of
// items.dat order. FindItem and FindItemFor* scan from 1 to ITM_NUM_ITEMS
// and return the first match. Leave ITM_NONE and unknown rows unindexed.
struct campaignItemIndex_t {
	idDict classes;
	idDict tags;

	void Add( const char *name, const idDict &fields ) {
		const char *classname = fields.GetString( "classname" );
		const char *type	  = fields.GetString( "type" );
		const char *tag		  = fields.GetString( "tag" );
		if ( *classname ) {
			classes.Set( name, idStr( "class_" ) + classname );
		}
		if ( *type && *tag ) {
			tags.Set( name, idStr( type ) + "_" + tag );
		}
	}

	void Build( bool academy, idDict &index ) const {
		const char *const outcast[]		   = { "itm_saber_pickup",
											   "itm_bryar_pistol_pickup",
											   "itm_blaster_pickup",
											   "itm_disruptor_pickup",
											   "itm_bowcaster_pickup",
											   "itm_repeater_pickup",
											   "itm_demp2_pickup",
											   "itm_flechette_pickup",
											   "itm_rocket_launcher_pickup",
											   "itm_thermal_det_pickup",
											   "itm_trip_mine_pickup",
											   "itm_det_pack_pickup",
											   "itm_stun_baton_pickup",
											   "itm_bot_laser_pickup",
											   "itm_emplaced_gun_pickup",
											   "itm_turret_pickup",
											   "itm_melee",
											   "itm_atst_main_pickup",
											   "itm_atst_side_pickup",
											   "itm_tie_fighter_pickup",
											   "itm_rapid_fire_conc_pickup",
											   "itm_blaster_pistol_pickup",
											   NULL };
		const char *const academyWeapons[] = { "itm_saber_pickup",
											   "itm_blaster_pistol_pickup",
											   "itm_blaster_pickup",
											   "itm_disruptor_pickup",
											   "itm_bowcaster_pickup",
											   "itm_repeater_pickup",
											   "itm_demp2_pickup",
											   "itm_flechette_pickup",
											   "itm_concussion_rifle_pickup",
											   "itm_rocket_launcher_pickup",
											   "itm_thermal_det_pickup",
											   "itm_trip_mine_pickup",
											   "itm_det_pack_pickup",
											   "itm_stun_baton_pickup",
											   "itm_melee",
											   "itm_bryar_pistol_pickup",
											   "itm_emplaced_gun_pickup",
											   "itm_bot_laser_pickup",
											   "itm_turret_pickup",
											   "itm_atst_main_pickup",
											   "itm_atst_side_pickup",
											   "itm_tie_fighter_pickup",
											   "itm_rapid_fire_conc_pickup",
											   "itm_jawa_pickup",
											   "itm_tusken_rifle_pickup",
											   "itm_tusken_staff_pickup",
											   "itm_scepter_pickup",
											   "itm_noghri_stick_pickup",
											   NULL };
		const char *const shared[]		   = { "itm_ammo_force_pickup",		  "itm_ammo_blaster_pickup",
											   "itm_ammo_powercell_pickup",	  "itm_ammo_metal_bolts_pickup",
											   "itm_ammo_rockets_pickup",	  "itm_ammo_emplaced_pickup",
											   "itm_ammo_thermal_pickup",	  "itm_ammo_tripmine_pickup",
											   "itm_ammo_detpack_pickup",	  "itm_force_heal_pickup",
											   "itm_force_levitation_pickup", "itm_force_speed_pickup",
											   "itm_force_push_pickup",		  "itm_force_pull_pickup",
											   "itm_force_telepathy_pickup",  "itm_force_grip_pickup",
											   "itm_force_lightning_pickup",  "itm_force_saberthrow_pickup",
											   "itm_battery_pickup",		  "itm_seeker_pickup",
											   "itm_shield_pickup",			  "itm_bacta_pickup",
											   "itm_datapad_pickup",		  "itm_binoculars_pickup",
											   "itm_sentry_gun_pickup",		  "itm_la_goggles_pickup",
											   "itm_medpak_pickup",			  "itm_shield_sm_pickup",
											   "itm_shield_lrg_pickup",		  "itm_goodie_key_pickup",
											   "itm_security_key_pickup",	  NULL };
		index.Clear( );
		const char *const *const groups[] = { academy ? academyWeapons : outcast, shared };
		for ( const char *const *group : groups ) {
			for ( int i = 0; group[ i ]; ++i ) {
				const char *name   = group[ i ];
				const char *keys[] = { classes.GetString( name ), tags.GetString( name ) };
				for ( const char *key : keys ) {
					if ( *key && !index.FindKey( key ) ) {
						index.Set( key, name );
					}
				}
			}
		}
	}
};

}
