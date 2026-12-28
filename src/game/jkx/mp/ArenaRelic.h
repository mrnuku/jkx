// Copyright (C) 2026 JKX
#pragma once

#include "../../Item.h"

class jkxArenaRelic : public idItem {
public:
	CLASS_PROTOTYPE( jkxArenaRelic );
	~jkxArenaRelic( ) override;
	void FreeModelDef( ) override;
	void Present( ) override;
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
	void ClearHolocronMP( );
	void ResetRelic( );
	void DropRelic( idPlayer &player, idPlayer *killer, bool death );
	idAnimator			  pose;
	int					  shellHandle = -1;
	int					  glowHandle		= -1;
	qhandle_t			  masterPulse[ 16 ] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
	idEntityPtr<idPlayer> carrier;
	idVec3				  home;
	int					  power			= -1;
	int					  acquired		= 0;
	int					  returnTime	= 0;
	bool				  held			= false;
};
