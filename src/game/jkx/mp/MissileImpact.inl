// Copyright (C) 2026 JKX
#include "MissileImpact.h"

namespace jkx {
inline bool FlechetteGrenadeMP( const idProjectile &shot ) {
	return gameLocal.isMultiplayer && shot.spawnArgs.GetBool( "flechette_grenade" ) &&
		   FlechetteGrenadeMP( gameLocal.GameVariant( ), true );
}

inline void FlechetteBaseMP( idProjectile &shot, const idVec3 &base ) {
	if ( !gameLocal.isClient && FlechetteGrenadeMP( shot ) ) {
		shot.spawnArgs.SetVector( "flechette_base", base );
	}
}

static void FlechetteBlastMP( idProjectile &shot, flechetteEventMP_t event, idVec3 origin, float power,
							  idEntity *contact, int *hits ) {
	if ( gameLocal.isClient ) {
		return;
	}
	const flechetteBurstMP_t burst = FlechetteBurstMP( event, shot.spawnArgs.GetBool( "flechette_blown" ) );
	if ( !burst.apply ) {
		return;
	}
	if ( burst.ignoreContact ) {
		const idVec3 base = shot.spawnArgs.GetVector( "flechette_base" );
		for ( int i = 0; i < 3; ++i ) {
			origin[ i ] = MissileSnapMP( origin[ i ], base[ i ] );
		}
	} else {
		// WP_flechette_alt_blow calls laserTrapExplode. Mark it spent
		// before damage callbacks, never re-enter a free on the same tick.
		shot.spawnArgs.SetBool( "flechette_blown", true );
		if ( !shot.GetOwner( ) ) {
			return;
		}
	}
	// Both pulses have the grenade's 128-unit range. Using the ordinary
	// mine declaration here would give its 200-unit range instead.
	const char	 *damage	 = shot.spawnArgs.GetString( "def_splash_damage" );
	const idDict *definition = gameLocal.FindEntityDefDict( damage, false );
	if ( definition ) {
		gameLocal.RadiusDamage( origin, &shot, shot.GetOwner( ), burst.ignoreContact ? contact : NULL, &shot, damage,
								FlechettePowerMP( power, definition->GetInt( "damage" ) ),
								burst.countAccuracy ? hits : NULL );
	}
}

inline bool FlechetteImpactMP( idProjectile &shot, const idVec3 &origin, float power ) {
	if ( !FlechetteGrenadeMP( shot ) ) {
		return false;
	}
	FlechetteBlastMP( shot, flechetteEventMP_t::Contact, origin, power, NULL, NULL );
	return true;
}

inline bool FlechetteSplashMP( idProjectile &shot, idEntity *ignore, float power, int &hits ) {
	if ( !FlechetteGrenadeMP( shot ) ) {
		return false;
	}
	// Collide supplies the contacted entity, including world. The native
	// fuse has no victim and calls just the grenade's think function.
	FlechetteBlastMP( shot, ignore ? flechetteEventMP_t::Impact : flechetteEventMP_t::Fuse,
					  shot.GetPhysics( )->GetOrigin( ), power, ignore, &hits );
	return true;
}
} // namespace jkx
