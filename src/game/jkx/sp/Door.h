// Copyright (C) 2026 JKX
#pragma once

#include "../common/entity/Door.h"

namespace jkx {
inline bool EntIsUnlockedDoor( idDoor &leaf, bool academy ) {
	idDoor &door = DoorMaster( leaf );
	if ( door.spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		return DoorTrigger( door, true, academy ) != NULL;
	}
	return !door.IsLocked( ) && !door.IsNoTouch( ) && !door.health && !door.spawnArgs.GetBool( "inactive" ) &&
		   !door.spawnArgs.GetInt( "triggerLockCount" ) && !door.spawnArgs.GetBool( "player_use_brush" ) &&
		   !door.spawnArgs.GetBool( "force_activate" );
}
}
