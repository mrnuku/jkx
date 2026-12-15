#pragma once
#include "../GameVariant.h"

namespace jkx {
// One session chooses the base inventory for first spawn and every subsequent life.
constexpr const char *MultiplayerPlayerDefinition( gameVariant_t variant ) {
	if ( variant == gameVariant_t::JK3MP ) {
		return "player_academy_mp";
	}
	return variant == gameVariant_t::JK2MP ? "player_outcast_mp" : "player_marine_mp";
}

constexpr bool StartWithBryar( gameVariant_t variant, int weaponDisable ) {
	// WP_MELEE shifts the Academy disable mask by one relative to Outcast.
	const int pistol = variant == gameVariant_t::JK3MP ? 4 : 3;
	return !( weaponDisable & ( 1 << pistol ) );
}

constexpr int SpawnWeaponSlot( gameVariant_t variant, bool saber, bool bryar ) {
	if ( saber && variant == gameVariant_t::JK3MP ) {
		return 2;
	}
	return bryar ? 0 : ( saber ? 2 : 12 );
}
} // namespace jkx
