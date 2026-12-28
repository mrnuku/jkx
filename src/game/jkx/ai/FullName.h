// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Outcast SP and Academy MP use this exact default as ICARUS data.
// The display name never becomes an alias for AFFECT or USE.
inline void InitSpawnerFullName( idDict &args ) {
	if ( !*args.GetString( "fullName" ) ) {
		args.Set( "fullName", "Humanoid Lifeform" );
	}
}

// NPC_Spawn_Do copies the current spawner name before NPC_ParseParms.
// Let the selected profile supply its own name when it has one.
inline void CopySpawnerFullName( idDict &actor, const idDict &spawner, const idDict *profile ) {
	if ( profile && !profile->FindKey( "fullName" ) ) {
		actor.Set( "fullName", spawner.GetString( "fullName" ) );
	}
}

} // namespace jkx
