// Copyright (C) 2026 JKX
#pragma once

#include "PortalCamera.h"

class jkxPortalSurface : public idEntity {
public:
	CLASS_PROTOTYPE( jkxPortalSurface );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	renderView_t *GetRenderView( ) override;
	void Present( ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

	bool GetPortalOrigin( idVec3 &origin ) const;
	static jkxPortalSurface *NextRemote( jkxPortalSurface *previous );
	static void MergeVisiblePVS( pvsHandle_t &handle, int instance = -1 );

private:
	void Event_LocateCamera( );
	void Event_Activate( idEntity *activator );
	void SetLinked( bool active );
	bool IsPortalMirror( ) const;

	idLinkList<jkxPortalSurface> link;
	idEntityPtr<idEntity>		 owner;
	jkx::portalCamera_t			 camera = { };
	bool						 linked = false;
};
