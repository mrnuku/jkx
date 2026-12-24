#pragma once

class jkxDatapad {
public:
	static void DrawJK3( idPlayer &player );
	static void MenuKey( idPlayer &player, int horizontal, int vertical, bool enter, bool cancel );
	static void UpdateMissionPage( idPlayer &player, int first );
	static void UpdateDatapadSelection( idPlayer &player, int page, int index );
	static void HandleDatapadInput( idPlayer &player, const usercmd_t &cmd, const usercmd_t &previous );

private:
	static bool ClickJK2( int x, int y, int &selected, int &delta );
	static bool ClickJK3( int x, int y, int &selected, int &delta );
	static const char *ForceIconJK3( const char *icon );
};
