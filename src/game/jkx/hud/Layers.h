// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// CG_Draw2D exits before intermission and the ordinary player overlays.
// The datapad and loadout screens are separately owned interactive menus.
constexpr bool Hide2D( bool classic, int draw2D ) {
	return classic && draw2D == 0;
}

constexpr bool ShowClassicPlayer( bool multiplayer, bool scores, bool intermission, int health ) {
	return health > 0 && !( multiplayer && ( scores || intermission ) );
}

// The carried item rotates with cg.autoAngles. Do not accumulate an angle
// across frames, pauses or a change of carrier.
constexpr float SiegeItemYaw( int now ) {
	return float( ( now & 2047 ) * 360 ) / 2048.0f;
}

constexpr bool ShowSiegeItem( bool local, bool spectator, int viewID, int carrier ) {
	return local && !spectator && viewID == carrier + 1;
}

}
