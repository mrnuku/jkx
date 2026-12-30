// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// A restart before the first save has no player header. Capture the request
// once at StartNewGame, which direct map starts also use. Keep the incoming
// player dictionary empty so the game still applies its fresh-start loadout.
inline void CaptureEncounterSettings( idDict &settings ) {
	settings.SetInt( "encounter_density", idMath::ClampInt( 1, 4, cvarSystem->GetCVarInteger( "jkx_enemyDensity" ) ) );
	settings.SetInt( "encounter_variety", idMath::ClampInt( 0, 2, cvarSystem->GetCVarInteger( "jkx_enemyVariety" ) ) );
	settings.SetInt( "encounter_equipment",
					 idMath::ClampInt( 0, 2, cvarSystem->GetCVarInteger( "jkx_enemyEquipment" ) ) );
	int seed = cvarSystem->GetCVarInteger( "jkx_encounterSeed" );
	if ( !seed ) {
		// Independent of the simulation RNG, including the first ICARUS draw.
		static int previous = 0;
		seed				= Sys_Milliseconds( ) & 0x7fffffff;
		if ( !seed || seed == previous ) {
			seed = previous == 0x7fffffff ? 1 : previous + 1;
		}
		previous = seed;
	}
	settings.SetInt( "encounter_seed", seed );
}

inline void CopyEncounterSettings( const idDict &from, idDict &to ) {
	for ( const char *key : { "encounter_density", "encounter_variety", "encounter_equipment", "encounter_seed" } ) {
		to.SetInt( key, from.GetInt( key ) );
	}
}
}
