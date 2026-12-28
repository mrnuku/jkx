// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_ItemPickup compares retail weapon numbers, never inventory slots.
// Explosives are consecutive after the flechette in all four tables.
constexpr bool AutoSelectPickup( int mode, int current, int picked, bool multiplayer, bool academy ) {
	const int saber = multiplayer ? ( academy ? 3 : 2 ) : 1;
	if ( current == saber || picked <= 0 ) {
		return false;
	}
	if ( !multiplayer && picked == saber ) {
		return true;
	}
	const int  rocket = saber + 8;
	const bool unsafe = ( picked >= rocket && picked <= rocket + 3 ) || ( !multiplayer && academy && picked == 13 );
	return picked > current && ( mode == 2 || ( mode == 1 && !unsafe ) );
}
}
