// Copyright (C) 2026 JKX
#pragma once

#include "TargetActions.h"

namespace jkx {
constexpr bool ScriptPlacement( gameVariant_t variant, bool client ) {
	return !client &&
		   ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP );
}

// An actor override can restrict arena scripts, never grant them to a map.
// Campaigns allow both playable titles on the same map.
constexpr bool ScriptOwnerPlacement( gameVariant_t world, gameTitle_t owner, bool client ) {
	const bool multiplayer = world == gameVariant_t::JK2MP || world == gameVariant_t::JK3MP;
	return TargetScriptAuthority( world, client ) && ScriptPlacement( GameVariant( owner, multiplayer ), client );
}

// Live players retain script-owned contents across movement commands.
// Death, spectator mode and noclip still own their native hulls.
constexpr bool UseScriptContents( gameVariant_t variant, bool client, bool noclip, bool spectator, int health ) {
	return ( ScriptPlacement( variant, client ) || variant == gameVariant_t::JK3MP ) && !noclip && !spectator &&
		   health > 0;
}

// Q3_SetInvisible clears contents, but revealing a player does not restore
// solidity. SET_SOLID can also finish while the player is still hidden.
constexpr int ScriptHullJK3MP( bool assigned, int contents, int body, bool hidden ) {
	return ( hidden ? 4 : 0 ) | ( !assigned ? 0 : contents == 0 ? 1 : contents == body ? 2 : 3 );
}

constexpr int ScriptContentsJK3MP( int hull, int body, int corpse ) {
	return ( hull & 3 ) == 2 ? body : ( hull & 3 ) == 3 ? corpse : 0;
}

// SpotWouldTelefrag2 tests the proposed contents, including non-client solids.
constexpr bool BlocksPlacement( bool self, int contents, int otherContents ) {
	return !self && ( contents & otherContents ) != 0;
}
}
