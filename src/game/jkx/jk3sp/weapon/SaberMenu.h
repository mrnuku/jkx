#pragma once

namespace jkx {
struct campaignSaberMenu_t {
	int	 row;
	int	 option;
	int	 type;
	int	 hilt[ 2 ];
	int	 color[ 2 ];
	int	 style;
	int	 alternate;
	int	 upgrade;
	bool rejected;
	bool pointer;
	int	 pointerX = 320;
	int	 pointerY = 240;

	const char *Hilt( int slot ) const;
	const char *Color( int slot ) const;
	void Open( idPlayer &actor, int allow );
	void Cycle( int direction );
	bool Apply( idPlayer &actor ) const;
};

const campaignSaberMenu_t *CampaignSaberMenu( );
void DrawCampaignSabers( idPlayer &player );
}
