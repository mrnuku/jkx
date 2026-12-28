// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/MissileTrail.h"
#include "../../../src/tools/q3converter/Q3MissileCallback.h"

static void TestMissileTrails( ) {
	struct trailCase_t {
		const char *label;
		const char *profile;
		bool npc = false;
		int charge = 1;
		bool academyOnly = false;
	};
	static constexpr trailCase_t cases[] = {
		{ "blaster_func", "bolt_e11" },
		{ "blaster_alt_func", "bolt_e11_npc", true },
		{ "bryar_func", "bolt_bryar_npc", true },
		{ "bryar_alt_func", "bolt_bryar", true },
		{ "bryar_alt_func", "bolt_bryar_charge", false, 5 },
		{ "bowcaster_func", "bowcaster_bolt" },
		{ "repeater_func", "repeater_primary_bolt" },
		{ "repeater_alt_func", "repeater_alt_bolt" },
		{ "demp2_func", "demp2_bolt" },
		{ "demp2_alt_func", "demp2_alt_bolt" },
		{ "flechette_func", "flechette_bolt" },
		{ "tusk_shot_func", "bolt_tusken", true, 1, true },
		{ "noghri_shot_func", "bolt_noghri", true, 1, true },
	};
	for ( int title = 0; title < 2; ++title ) {
		for ( const trailCase_t &sample : cases ) {
			const q3converter::missileCallback_t *binding = q3converter::MissileCallback( sample.label, title != 0 );
			if ( sample.academyOnly && !title ) {
				Check( !binding, "Outcast excludes Academy-only callbacks" );
				continue;
			}
			const char *profile = binding ? jkx::MissileTrailSP( binding->function, sample.npc, sample.charge ) : NULL;
			Check( profile && !idStr::Icmp( profile, sample.profile ), sample.label );
		}
	}
	Check( !jkx::MissileTrailSP( "", false, 0 ) && !jkx::MissileTrailSP( "FX_Custom", true, 1 ),
		   "missing or unknown callbacks retain the native projectile profile" );
}
