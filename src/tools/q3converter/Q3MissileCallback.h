// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {

// g_weaponLoad.cpp resolves a label to a cgame function, not an EFX path.
// Preserve the callback identity without serializing a function pointer.
struct missileCallback_t {
	const char *label;
	const char *function;
	bool		academyOnly = false;
};

inline const missileCallback_t *MissileCallback( const char *label, bool academy ) {
	static const missileCallback_t table[] = { { "bryar_func", "FX_BryarProjectileThink" },
											   { "bryar_alt_func", "FX_BryarAltProjectileThink" },
											   { "blaster_func", "FX_BlasterProjectileThink" },
											   { "blaster_alt_func", "FX_BlasterAltFireThink" },
											   { "bowcaster_func", "FX_BowcasterProjectileThink" },
											   { "repeater_func", "FX_RepeaterProjectileThink" },
											   { "repeater_alt_func", "FX_RepeaterAltProjectileThink" },
											   { "demp2_func", "FX_DEMP2_ProjectileThink" },
											   { "demp2_alt_func", "FX_DEMP2_AltProjectileThink" },
											   { "flechette_func", "FX_FlechetteProjectileThink" },
											   { "flechette_alt_func", "FX_FlechetteAltProjectileThink" },
											   { "rocket_func", "FX_RocketProjectileThink" },
											   { "rocket_alt_func", "FX_RocketAltProjectileThink" },
											   { "emplaced_func", "FX_EmplacedProjectileThink" },
											   { "turret_func", "FX_TurretProjectileThink" },
											   { "atstmain_func", "FX_ATSTMainProjectileThink" },
											   { "atst_side_alt_func", "FX_ATSTSideAltProjectileThink" },
											   { "atst_side_main_func", "FX_ATSTSideMainProjectileThink" },
											   { "conc_func", "FX_ConcProjectileThink", true },
											   { "tusk_shot_func", "FX_TuskenShotProjectileThink", true },
											   { "noghri_shot_func", "FX_NoghriShotProjectileThink", true } };
	for ( const missileCallback_t &entry : table ) {
		if ( ( academy || !entry.academyOnly ) && !idStr::Icmp( label, entry.label ) ) {
			return &entry;
		}
	}
	return NULL;
}

}
