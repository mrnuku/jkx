#pragma once

#include "../GameVariant.h"

class idEntity;

namespace jkx {

// ValidEntity promotes a targetname only when a behavior set needs ICARUS.
// The player receives a fixed alias from ClientSpawn in each campaign.
constexpr const char *ScriptAlias( gameTitle_t campaign, bool player, const char *scriptName, const char *targetName,
								   bool behavior ) {
	if ( campaign == TITLE_UNSET ) {
		return "";
	}
	if ( player ) {
		return campaign == GAME_JK3 ? "player" : "kyle";
	}
	if ( *scriptName ) {
		return scriptName;
	}
	return behavior ? targetName : "";
}

void ReleaseScriptAlias( const idEntity &entity );

} // namespace jkx
