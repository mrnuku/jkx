// Copyright (C) 2026 JKX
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

// G_Find resolves SET_ICARUS_FREEZE in entity slot order. Remember the
// first script_targetname only until an ordinary targetname is found.
struct freezeTarget_t {
	int slot = -1;

	constexpr bool Visit( int number, bool targetName, bool scriptName ) {
		if ( targetName || ( slot < 0 && scriptName ) ) {
			slot = number;
		}
		return targetName;
	}
};

// An explicit script_targetname already lives on the receiver. ValidEnt
// promotes targetname only once, after the spawn function has run.
void AssociateScriptAlias( idEntity &entity );
void InitScriptEntity( idEntity &entity );
void ReleaseScriptAlias( const idEntity &entity );
bool MatchesScriptAlias( const idEntity &entity, const char *name );

// AFFECT can address an alias, while a behavior can run on its own
// unnamed receiver. A bare targetname alone does not register with ICARUS.
constexpr bool ScriptPoseJK3MP( bool alias, bool behavior ) {
	return alias || behavior;
}

constexpr bool RoffReceiverJK3MP( bool tracks, bool alias, bool behavior ) {
	return tracks && ScriptPoseJK3MP( alias, behavior );
}

bool ScriptPoseJK3MP( const idEntity &entity );
bool RoffReceiverJK3MP( const idEntity &entity );

} // namespace jkx
