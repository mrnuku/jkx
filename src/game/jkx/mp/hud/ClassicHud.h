#pragma once

struct jkxScoreRow {
	idStr name;
	int	  client;
	int	  team;
	int	  score;
	int	  minutes;
	int	  ping;
	bool  spectator;
};

class jkxClassicMatchHud {
public:
	static void DrawScoreboard( const jkxScoreRow *rows, int count, int local, bool review, int scroll );
	static void Text( const char *text, float x, float y, float width, const idVec4 &color, float size = 1.f,
					  bool alignRight = false );
	static void DrawMatch( idPlayer &view, idUserInterface &hud );
	static bool DrawForceMenu( );
	static const char *ForceLabelMP( bool academy, int index );
	static void DrawRocketLock( idPlayer &view );
	static void DrawHealthBar( const idPlayer &view, const idEntity &target, const idVec2 &screen, float height );
	static void DrawPlayer( idPlayer &view );
	static void InventoryCommand( idPlayer &view, const char *command );
};
