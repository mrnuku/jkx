// Copyright (C) 2026 JKX
#pragma once

#include "WeaponData.h"
#include "../weapon/ArsenalPickupPolicy.h"
#include "../weapon/WeaponMedia.h"

namespace jkx {
// The native importer preserves the first g_items.h ordinal for each key.
// The item owns the lookup title. The receiver owns capacity and admission.
inline const idDict *ItemRecordSP( gameVariant_t variant, const char *type, const char *name ) {
	if ( !name || !*name ) {
		return NULL;
	}
	const idDict *index = ArsenalDataSP( variant, "item_index" );
	if ( !index ) {
		return NULL;
	}
	const char *entry = index->GetString( va( "%s_%s", type, name ) );
	return *entry ? ArsenalDataSP( variant, entry ) : NULL;
}

inline const idDict *FindItemSP( gameVariant_t variant, const char *classname ) {
	return ItemRecordSP( variant, "class", classname );
}

inline const idDict *FindItemForWeaponSP( gameVariant_t variant, weapon_t weapon ) {
	const idDict *data = WeaponDataSP( variant, weapon );
	return data ? ItemRecordSP( variant, "IT_WEAPON", data->GetString( "source_weapontype" ) ) : NULL;
}

inline const idDict *FindItemForInventorySP( gameVariant_t variant, const char *tag ) {
	return ItemRecordSP( variant, "IT_HOLDABLE", tag );
}

inline const idDict *FindItemForAmmoSP( gameVariant_t variant, const char *pool ) {
	return ItemRecordSP( variant, "IT_AMMO", !idStr::Icmp( pool, "ammo_rocketlauncher" ) ? "AMMO_ROCKETS" : pool );
}

inline bool DroppedItemSP( const idDict &args ) {
	// GunRackAddItem sets FL_DROPPED_ITEM to keep the rack-specific load.
	return args.GetBool( "dropped" ) || args.FindKey( "npcDropTime" ) || args.FindKey( "rack_parent" );
}

inline void BindItemSP( idItem &item ) {
	idDict			   &args	= item.spawnArgs;
	const gameVariant_t variant = GameVariant( item.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP ) {
		return;
	}
	const arsenalPickupPolicy_t *policy = ArsenalPickupPolicy( args.GetInt( "arsenal_slot", "-1" ) );
	const char					*weapon = policy ? policy->weapon : args.GetString( "inv_weapon" );
	if ( *weapon && PickupWeaponMediaSP( jkxWeaponFire::FromDefinition( weapon ), args.GetBool( "arsenal_ammo_only" ),
										 variant == gameVariant_t::JK3SP ) ) {
		rvWeapon::CacheWeapon( weapon );
	}
	const char *source = args.GetString( "source_classname", args.GetString( "source_class" ) );
	if ( !*source && args.GetBool( "inv_bacta" ) ) {
		source = "item_bacta";
	}
	if ( !*source && args.GetBool( "campaign_pickup" ) ) {
		const char *classname = args.GetString( "classname" );
		if ( !idStr::Icmp( classname, "shield_small" ) ) {
			source = "item_shield_sm_instant";
		} else if ( !idStr::Icmp( classname, "shield_large" ) ) {
			source = "item_shield_lrg_instant";
		} else if ( !idStr::Icmp( classname, "rack_energy" ) ) {
			source = "ammo_blaster";
		}
	}
	if ( *source && !args.FindKey( "source_classname" ) ) {
		args.Set( "source_classname", source );
	}
	const idDict *data = FindItemSP( variant, source );
	if ( !data ) {
		// Standalone maps can ship without the optional item data bank.
		// Their converter-supplied quantity still replaces the map count.
		if ( !DroppedItemSP( args ) && args.GetBool( "campaign_pickup" ) && !idStr::Icmpn( source, "ammo_", 5 ) ) {
			const idKeyValue *ammo = args.MatchPrefix( "inv_ammo_" );
			if ( ammo && args.GetInt( ammo->GetKey( ) ) > 0 ) {
				args.SetInt( "count", args.GetInt( ammo->GetKey( ) ) );
			}
		}
		return;
	}
	const char *type	 = data->GetString( "source_type" );
	const int	quantity = data->GetInt( "source_count" );
	if ( !idStr::Icmp( type, "IT_HEALTH" ) && quantity > 0 ) {
		// Academy item_bacta shares the medpak tag. Outcast stores a canister.
		args.Delete( "inv_bacta" );
		args.Delete( "inv_carry" );
		args.SetInt( "inv_health", quantity );
	} else if ( !idStr::Icmp( type, "IT_ARMOR" ) && quantity > 0 ) {
		// Pickup_Armor always uses the item definition, even after SET_COUNT.
		args.SetInt( "inv_armor", quantity );
	} else if ( !DroppedItemSP( args ) && quantity > 0 &&
				( !idStr::Icmp( type, "IT_AMMO" ) || !idStr::Icmp( type, "IT_BATTERY" ) ) ) {
		// FinishSpawningItem sets count before any later script overrides.
		args.SetInt( "count", quantity );
		if ( !idStr::Icmp( type, "IT_AMMO" ) ) {
			// A later SET_COUNT 0 restores the item's imported quantity.
			const idKeyValue *ammo = args.MatchPrefix( "inv_ammo_" );
			if ( ammo ) {
				args.SetInt( ammo->GetKey( ), quantity );
			}
		}
	}
}
}
