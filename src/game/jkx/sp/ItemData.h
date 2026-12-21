#pragma once

#include "WeaponData.h"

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
	const char *source = args.GetString( "source_classname", args.GetString( "source_class" ) );
	if ( !*source && args.GetBool( "inv_bacta" ) ) {
		source = "item_bacta";
	}
	const idDict *data = FindItemSP( variant, source );
	if ( !data ) {
		return;
	}
	const char *type	 = data->GetString( "source_type" );
	const int	quantity = data->GetInt( "source_count" );
	if ( !idStr::Icmp( type, "IT_HEALTH" ) && quantity > 0 ) {
		// Academy item_bacta shares the medpak tag. Outcast stores a canister.
		args.Delete( "inv_bacta" );
		args.Delete( "inv_carry" );
		args.SetInt( "inv_health", quantity );
	} else if ( !DroppedItemSP( args ) && quantity > 0 &&
				( !idStr::Icmp( type, "IT_AMMO" ) || !idStr::Icmp( type, "IT_BATTERY" ) ) ) {
		// FinishSpawningItem sets count before any later script overrides.
		args.SetInt( "count", quantity );
	}
}
}
