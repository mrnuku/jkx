// Copyright (C) 2026 JKX
#include "Damage.h"
#include "Effects.h"

namespace jkx {
// G_ShipSurfaceForSurfName accepts authored suffixes. Direction alone
// is sufficient for knockback, but cannot select a damage component.
static shipRegionMP_t ShipRegionJK3MP( const char *surface ) {
	if ( !surface ) {
		return SHIP_UNKNOWN;
	}
	if ( !idStr::Cmpn( surface, "nose", 4 ) || !idStr::Cmpn( surface, "f_gear", 6 ) ||
		 !idStr::Cmpn( surface, "glass", 5 ) ) {
		return SHIP_FRONT;
	}
	if ( !idStr::Cmpn( surface, "body", 4 ) ) {
		return SHIP_BACK;
	}
	if ( !idStr::Cmpn( surface, "r_wing1", 7 ) || !idStr::Cmpn( surface, "r_wing2", 7 ) ||
		 !idStr::Cmpn( surface, "r_gear", 6 ) ) {
		return SHIP_RIGHT;
	}
	if ( !idStr::Cmpn( surface, "l_wing1", 7 ) || !idStr::Cmpn( surface, "l_wing2", 7 ) ||
		 !idStr::Cmpn( surface, "l_gear", 6 ) ) {
		return SHIP_LEFT;
	}
	return SHIP_UNKNOWN;
}

// Raven's removed-part bits address surfaces by name. Native suppression
// addresses the converted mesh index, which varies between fighter rigs.
static unsigned ShipSurfaceMaskJK3MP( const idDict &args, int removed ) {
	const char *const parts[] = { "l_gear", "r_gear", "l_wing1", "l_wing2", "r_wing1", "r_wing2", "nose" };
	unsigned		  mask	  = 0;
	for ( int i = 0; i < 32 && removed; ++i ) {
		const char *name = args.GetString( va( "veh_surface%d", i ) );
		if ( !name[ 0 ] ) {
			break;
		}
		for ( int part = 0; part < 7; ++part ) {
			if ( ( removed & ( 1 << part ) ) && !idStr::Icmp( name, parts[ part ] ) ) {
				mask |= 1u << i;
				break;
			}
		}
	}
	return mask;
}
} // namespace jkx

void jkxMount::DamageSurfaceJK3MP( const char *surface, int take ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !Fighter( ) ) {
		return;
	}
	const jkx::shipRegionMP_t region = jkx::ShipRegionJK3MP( surface );
	if ( !jkx::ShipHitJK3MP( region, take ) ) {
		return;
	}
	DamageRegionJK3MP( region, take, false, false );
}

void jkxMount::DamageRegionJK3MP( int index, int take, bool force, bool collision ) {
	if ( index < jkx::SHIP_FRONT || index > jkx::SHIP_LEFT ) {
		return;
	}
	const jkx::shipRegionMP_t region = static_cast<jkx::shipRegionMP_t>( index );
	const char *const limits[]		 = { "veh_health_front", "veh_health_back", "veh_health_right", "veh_health_left" };
	const int		  limit			 = spawnArgs.GetInt( limits[ region ] );
	// G_Damage treats zero as unset. The separate collision branch
	// breaks zero-health surfaces and only exempts the -1 sentinel.
	if ( limit < 0 || ( !collision && !limit ) ) {
		return;
	}
	const idStr key		 = va( "vehLocationDamage%d", int( region ) );
	const int	previous = spawnArgs.GetInt( key );
	const int	total	 = force ? limit : previous + Min( take, limit - previous );
	spawnArgs.SetInt( key, total );
	const int flags = jkx::ShipDamageFlagsJK3MP( spawnArgs.GetInt( "vehDamageFlags" ), region, total, limit,
												 spawnArgs.GetInt( "veh_malfunctionArmorLevel" ),
												 spawnArgs.GetInt( "veh_armor" ), collision );
	spawnArgs.SetInt( "vehDamageFlags", flags );
	if ( region == jkx::SHIP_BACK && spawnArgs.FindKey( "vehicleDroid" ) ) {
		if ( total >= limit ) {
			ReleaseDroidJK3MP( true );
		} else if ( flags & ( 16 << jkx::SHIP_BACK ) ) {
			ReleaseDroidJK3MP( false, true );
		}
	}
	if ( total < limit ) {
		return;
	}
	const int prior	  = spawnArgs.GetInt( "vehRemovedSurfaces" );
	const int removed = prior | jkx::RemovedShipPartsJK3MP( region );
	idActor	 *pilot	  = GetPosition( 0 )->GetDriver( );
	if ( jkx::PilotCrashVoiceJK3MP( prior, removed, pilot != NULL ) ) {
		pilot->StartSound( "snd_falling", SND_CHANNEL_VOICE, SSF_IS_VO, true, NULL );
	}
	spawnArgs.SetInt( "vehRemovedSurfaces", removed );
	renderEntity.suppressSurfaceMask |= jkx::ShipSurfaceMaskJK3MP( spawnArgs, removed );
	spawnArgs.SetInt( "electrifyTime", gameLocal.time + 10000 );
	UpdateVisuals( );
	// G_FlyVehicleDestroySurface excludes this ship from its own burst.
	gameLocal.ExplosionDamage( *this, this, this, "damage_fighter_surface",
							   physicsObj.GetOrigin( ) + idVec3( 0, 0, jkx::fighterCenterJK3MP ) );
}
