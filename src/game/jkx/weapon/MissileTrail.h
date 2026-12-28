// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_RegisterWeapon resolves the data label once. CG_Missile selects
// the primary or alternate function on the projectile, even after the
// owner changes weapons. Keep callbacks independent of impact damage.
inline const char *MissileTrailSP( const char *callback, bool npc, int charge ) {
	if ( !callback || !callback[ 0 ] ) {
		return NULL;
	}
	if ( !idStr::Icmp( callback, "FX_BlasterProjectileThink" ) || !idStr::Icmp( callback, "FX_BlasterAltFireThink" ) ) {
		return npc ? "bolt_e11_npc" : "bolt_e11";
	}
	if ( !idStr::Icmp( callback, "FX_BryarProjectileThink" ) ) {
		return npc ? "bolt_bryar_npc" : "bolt_bryar";
	}
	if ( !idStr::Icmp( callback, "FX_BryarAltProjectileThink" ) ) {
		// Charged fire always draws the player bolt, adding a power-up
		// layer for each unit beyond the first regardless of ownership.
		return charge > 1 ? "bolt_bryar_charge" : "bolt_bryar";
	}

	static constexpr struct {
		const char *callback;
		const char *profile;
	} profiles[] = {
		{ "FX_BowcasterProjectileThink", "bowcaster_bolt" },
		{ "FX_RepeaterProjectileThink", "repeater_primary_bolt" },
		{ "FX_RepeaterAltProjectileThink", "repeater_alt_bolt" },
		{ "FX_DEMP2_ProjectileThink", "demp2_bolt" },
		{ "FX_DEMP2_AltProjectileThink", "demp2_alt_bolt" },
		{ "FX_FlechetteProjectileThink", "flechette_bolt" },
		{ "FX_TuskenShotProjectileThink", "bolt_tusken" },
		{ "FX_NoghriShotProjectileThink", "bolt_noghri" },
	};

	for ( int i = 0; i < int( sizeof( profiles ) / sizeof( profiles[ 0 ] ) ); ++i ) {
		if ( !idStr::Icmp( callback, profiles[ i ].callback ) ) {
			return profiles[ i ].profile;
		}
	}
	// Other missiles have native model, flight FX or scene-specific owners.
	return NULL;
}
}
