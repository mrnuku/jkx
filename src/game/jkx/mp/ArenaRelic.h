#pragma once

#include "../../Item.h"

class jkxArenaRelic : public idItem {
public:
	CLASS_PROTOTYPE( jkxArenaRelic );
	void Spawn( );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	bool Pickup( idPlayer *player ) override;
	void RestoreItemPose( ) override;
	static void Release( idPlayer &player, idPlayer *killer, bool death );
	static void EnsureMasterSaber( int instance );

	bool LooseMasterSaber( ) const {
		return power < 0 && !held && !IsHidden( );
	}

private:
	void ResetRelic( );
	void DropRelic( idPlayer &player, idPlayer *killer, bool death );
	idAnimator			  pose;
	idEntityPtr<idPlayer> carrier;
	idEntityPtr<idPlayer> excluded;
	idVec3				  home;
	int					  power			= -1;
	int					  acquired		= 0;
	int					  returnTime	= 0;
	int					  excludedUntil = 0;
	bool				  held			= false;
};
