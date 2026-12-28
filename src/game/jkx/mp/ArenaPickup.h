// Copyright (C) 2026 JKX
#pragma once

#include "../../Item.h"

class jkxArenaPickup : public idItem {
public:
	CLASS_PROTOTYPE( jkxArenaPickup );

	~jkxArenaPickup( ) override;
	void Spawn( );
	void Present( ) override;
	bool ClientStale( ) override;
	void InstanceLeave( ) override;
	bool Pickup( idPlayer *player ) override;
	void RestoreItemPose( ) override;
	void ClientPredictionThink( ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	bool GiveToPlayer( idPlayer *player, bool updateHud = true ) override;

private:
	void ClearProjector( );
	bool GreyItem( ) const;
	qhandle_t  projector	  = -1;
	int		   projectorFrame = -1;
	idAnimator pose;
	int		   sampleTime = 0;
	int		   samples	  = 0;
};
