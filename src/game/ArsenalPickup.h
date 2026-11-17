#pragma once

class idJKXArsenalPickup : public idItem {
public:
	CLASS_PROTOTYPE( idJKXArsenalPickup );
	void Spawn( );
	bool GiveToPlayer( idPlayer *player, bool updateHud = true ) override;
	bool Pickup( idPlayer *player ) override;
};
