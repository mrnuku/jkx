// Copyright (C) 2026 JKX
#include "ArenaPrecache.h"
#include "hud/Pickup.h"
#include "Charge.h"
#include "../entity/WeaponShooter.h"

namespace jkx {
static void RegisterSiegeItems( arenaPrecache_t &items, const idDict &map ) {
	// G_SiegeRegisterWeaponsAndHoldables walks only the two active themes,
	// before any player selects a class. Team ordinals are one-based.
	for ( int side = 1; side <= 2; ++side ) {
		const int count = map.GetInt( va( "siege%d_classCount", side ) );
		for ( int i = 1; i <= count && i <= 16; ++i ) {
			const idStr key = va( "siege%d_class%d_", side, i );
			items.RegisterSiegeClass( map.GetInt( key + "weapons" ), map.GetInt( key + "holdables" ) );
		}
	}
}

static void RegisterMapItem( arenaPrecache_t &items, const idDict &args ) {
	const char *classname = args.GetString( "classname" );
	if ( !idStr::Icmp( classname, "arena_pickup" ) ) {
		items.RegisterItem( FindItemMP( args.GetString( "arena_item" ), items.academy ) );
	} else if ( !idStr::Icmp( classname, "map_shooter" ) ||
				( !items.academy && !idStr::Icmp( classname, "arena_emplaced" ) ) ) {
		items.RegisterItem( FindWeaponForSlotMP( 1, items.academy ) );
	} else if ( items.academy && !idStr::Icmp( classname, "weapon_shooter" ) ) {
		// OpenJK restores SP_misc_weapon_shooter in codemp. Resolve the
		// actual firing definition even when the map has no matching pickup.
		const weapon_t weapon = jkxWeaponShooter::ShooterWeapon( args.GetString( "weapon" ) );
		for ( int slot = 0; slot < 16; ++slot ) {
			if ( ArenaWeapon( slot, true ) == weapon ) {
				items.RegisterItem( FindWeaponForSlotMP( slot, true ) );
				break;
			}
		}
	} else if ( items.academy && !idStr::Icmp( classname, "arena_turret" ) &&
				!idStr::Icmp( args.GetString( "source_class" ), "misc_turretG2" ) ) {
		items.RegisterItem( FindWeaponForSlotMP( 1, true ) );
	} else if ( items.academy &&
				( !idStr::Icmp( classname, "arena_emplaced" ) || !idStr::Icmp( classname, "arena_turret" ) ) ) {
		items.RegisterItem( FindItemByTagMP( arenaItemType_t::WEAPON, 17, true ) );
	}
}

static const char *ArenaItemMedia( const arenaItemDef_t &item, bool academy, const idDict &world ) {
	const int tag = item.tag[ academy ];
	switch ( item.type ) {
		case arenaItemType_t::WEAPON:
			if ( academy && tag == 18 ) {
				return "arena_eweb";
			}
			// Mounted actors already cache their own map-bound models and
			// projectiles. Only on-foot weapons need a player definition.
			return GiveWeaponName( int( ArenaWeapon( item.slot[ academy ], academy ) ) );
		case arenaItemType_t::HOLDABLE:
			switch ( tag ) {
				case 1:
					return "seeker_mp";
				case 2:
					return "portable_shield_mp";
				case 6:
					return "pas_mp";
			}
			break;
		case arenaItemType_t::POWERUP:
			if ( tag == 14 ) {
				return "toss_force_boon";
			}
			break;
		case arenaItemType_t::HEALTH:
			return world.GetString( "def_medpak_instant" );
		case arenaItemType_t::AMMO:
			if ( tag == -1 ) {
				return world.GetString( "def_ammo_all" );
			}
			break;
		default:
			break;
	}
	return NULL;
}

static void CacheRegisteredItems( const arenaPrecache_t &items, const idDict &world ) {
	// The map pass handles authored pickup models, sounds and effects.
	// Cache the additional definitions only used later at fire, deployment
	// or drop, including declarations already parsed without media by menus.
	for ( const arenaItemDef_t &item : arenaItems ) {
		if ( !items.registered[ item.index[ items.academy ] ] ) {
			continue;
		}
		const char *icon = items.academy ? PickupIconJK3MP( item.index[ 1 ] ) : NULL;
		if ( icon ) {
			declManager->FindMaterial( va( "jk3/classic/%s", icon ), false );
		}
		const char *cue = ArenaPickupCue( item, items.academy );
		if ( cue ) {
			declManager->FindSound( va( "%smp/pickup/%s", items.academy ? "jk3" : "jk2", cue ), false );
		}
		const char *name = ArenaItemMedia( item, items.academy, world );
		if ( name && item.type == arenaItemType_t::WEAPON &&
			 jkxWeaponFire::FromDefinition( name ) != weapon_t::WP_NONE ) {
			rvWeapon::CacheWeapon( name );
			continue;
		}
		const idDict *media = name && *name ? gameLocal.FindEntityDefDict( name, false ) : NULL;
		if ( media ) {
			gameLocal.CacheDictionaryMedia( media );
		}
	}
}
}
