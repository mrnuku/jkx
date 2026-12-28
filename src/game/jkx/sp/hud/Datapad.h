// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct datapadLayout_t {
	datapadLayout_t( bool isAcademy, int selectedPage );
	int Hit( int x, int y ) const;
	int Step( int focus, int direction ) const;
	idVec4 Rect( int control ) const;
	idVec4 Glow( int control ) const;
	idVec4 Panel( const char *name, const idVec4 &fallback ) const;
	float Border( const char *name, float fallback ) const;
	int RowHeight( ) const;
	void PublishColors( idUserInterface &gui ) const;

private:
	const idDict *layout;
	bool		  academy;
	int			  page;
};
}

class jkxDatapad {
public:
	static void DrawJK3( idPlayer &player );
	static void MenuKey( idPlayer &player, int horizontal, int vertical, bool enter, bool cancel, bool tab = false );
	static void UpdateMissionPage( idPlayer &player, int first );
	static void UpdateDatapadSelection( idPlayer &player, int page, int index );
	static void HandleDatapadInput( idPlayer &player, const usercmd_t &cmd, const usercmd_t &previous );

private:
	static bool ClickJK2( int x, int y, int &selected, int &delta );
	static bool ClickJK3( int x, int y, int &selected, int &delta );
	static const char *ForceIconJK3( const char *icon );
};
