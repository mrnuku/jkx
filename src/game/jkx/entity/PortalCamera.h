// Copyright (C) 2026 JKX
#pragma once

#include "PortalPolicy.h"

class jkxPortalCamera : public idEntity {
public:
	CLASS_PROTOTYPE( jkxPortalCamera );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	idVec3 MoveDir( );

private:
	idAngles angles = ang_zero;
};

namespace jkx {
struct portalCamera_t {
	idVec3 origin	 = vec3_origin;
	idVec3 direction = idVec3( 1, 0, 0 );
	int	   roll		 = 0;
	int	   speed	 = 0;
	int	   wait		 = 0;
	bool   swing	 = false;
	bool   cycle	 = false;
};

idEntity *LocateCamera( idEntity &surface, idEntity *previous, portalCamera_t &selection );
idVec3 PortalPerpendicular( const idVec3 &normal );
idMat3 PortalAxis( const portalCamera_t &selection, int now );
} // namespace jkx
