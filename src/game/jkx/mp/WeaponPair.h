// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Follow changes the viewer, never the character owning the charge sprite.
constexpr int RemoteChargeMP( int start, int slot, int current, bool sameLife, int health, bool spectator ) {
	return slot == current && sameLife && health > 0 && !spectator ? start : -1;
}

// Entering play after spectating creates two new entities. SetSpawnId
// leaves an old valid pointer intact when the new generation is pending.
// Do not let UpdateWeapon attach either model to the preceding generation.
template<class World, class View>
constexpr bool InstallWeaponPairMP( World &world, View &view, int worldId, int viewId ) {
	World nextWorld;
	View  nextView;
	if ( !worldId || !viewId || !nextWorld.SetSpawnId( worldId ) || !nextView.SetSpawnId( viewId ) ||
		 !nextWorld.GetEntity( ) || !nextView.GetEntity( ) ) {
		world = nullptr;
		view  = nullptr;
		return false;
	}
	world = nextWorld;
	view  = nextView;
	return true;
}

}
