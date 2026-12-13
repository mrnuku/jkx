#pragma once

#include "../../Item.h"

class jkxArenaPickup : public idItem {
public:
	CLASS_PROTOTYPE( jkxArenaPickup );

	void Spawn( );
	bool GiveToPlayer( idPlayer *player, bool updateHud = true ) override;

private:
	idAnimator pose;
};
