// Copyright (C) 2026 JKX
#pragma once
#include "../../jk3/hud/MenuTransition.h"

class idUserInterface;

namespace jkx {
struct campaignSaberMenu_t {
	mutable idUserInterface	 *document = NULL;
	mutable saberTransition_t motion{ false };
	int	 row;
	int	 option;
	int	 type;
	int	 hilt[ 2 ];
	int	 color[ 2 ];
	int	 style;
	int	 alternate;
	int	 upgrade;
	int	 story;
	int	 currentStyle;
	bool					  fixedStyle;
	bool					  creation;
	bool rejected;
	bool pointer;
	int	 pointerX = 320;
	int	 pointerY = 240;

	const char *Hilt( int slot ) const;
	const char *Color( int slot ) const;
	void Open( idPlayer &actor, int allow, bool create = false );
	void Cycle( int direction );
	void SaveChoices( idPlayer &actor ) const;
	void ResetHiltPreferences( ) const;
	void SavePreferences( ) const;
	bool Apply( idPlayer &actor ) const;
};

const campaignSaberMenu_t *CampaignSaberMenu( );
void OpenSaberRewardJK3SP( idPlayer &player, int story );
void DrawCampaignSabers( idPlayer &player );
}
