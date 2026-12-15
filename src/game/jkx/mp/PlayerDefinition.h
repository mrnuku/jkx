#pragma once
#include "../GameVariant.h"

namespace jkx {
// One session chooses the base inventory for first spawn and every subsequent life.
constexpr const char *MultiplayerPlayerDefinition( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2MP ? "player_outcast_mp" : "player_marine_mp";
}
} // namespace jkx
