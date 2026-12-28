// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "ToggleFloor.h"

CLASS_DECLARATION( idStaticEntity, jkxToggleFloor )
END_CLASS

jkxToggleFloor::~jkxToggleFloor( ) {
	SetBlocked( false );
}

void jkxToggleFloor::SetBlocked( bool blocked ) {
	if ( blocked && obstacle < 0 ) {
		obstacle = gameLocal.AddAASObstacle( GetPhysics( )->GetAbsBounds( ) );
	} else if ( !blocked && obstacle >= 0 ) {
		gameLocal.RemoveAASObstacle( obstacle );
		obstacle = -1;
	}
}

void jkxToggleFloor::Spawn( ) {
	SetBlocked( IsHidden( ) );
}

void jkxToggleFloor::Save( idSaveGame *savefile ) const {
	// idEntity already saved visibility. Pair the class frames without persisting an AAS handle.
}

void jkxToggleFloor::Restore( idRestoreGame *savefile ) {
	// Obstacle handles belong to the loaded routing cache.
	SetBlocked( IsHidden( ) );
}

void jkxToggleFloor::Hide( ) {
	idStaticEntity::Hide( );
	SetBlocked( true );
}

void jkxToggleFloor::Show( ) {
	idStaticEntity::Show( );
	SetBlocked( false );
}
