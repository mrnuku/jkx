// Copyright (C) 2026 JKX
#pragma once

class jkxArsenalPickup : public idItem {
public:
	CLASS_PROTOTYPE( jkxArsenalPickup );
	void Spawn( );
	bool GiveToPlayer( idPlayer *player, bool updateHud = true ) override;
	bool Pickup( idPlayer *player ) override;
};
