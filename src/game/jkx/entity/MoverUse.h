// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
inline void InitMoverUse( idEntity &mover ) {
	// A brush still carries riders and blocks other movers outside the PVS.
	mover.fl.neverDormant = true;
	if ( GameVariant( mover.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK2MP ) {
		return;
	}
	const int flags = mover.spawnArgs.GetInt( "source_spawnflags" );
	mover.fl.usable = ( flags & 64 ) != 0;
	mover.spawnArgs.SetBool( "player_use_brush", mover.fl.usable );
	if ( flags & 128 ) {
		mover.SetInactive( true );
	}
}
}
