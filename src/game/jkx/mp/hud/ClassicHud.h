// Copyright (C) 2026 JKX
#pragma once

class jkxMount;
class jkxMultiplayerPlayer;

struct jkxScoreRow {
	idStr name;
	int	  client;
	int	  team;
	int	  score;
	int	  minutes;
	int	  ping;
	bool  spectator;
	int	  powerups		 = 0;
	int	  accuracy		 = 0;
	int	  impressive	 = 0;
	int	  excellent		 = 0;
	int	  gauntlet		 = 0;
	int	  defend		 = 0;
	int	  assist		 = 0;
	int	  perfect		 = 0;
	int	  captures		 = 0;
	int	  wins			 = 0;
	int	  losses		 = 0;
	bool  reviewReady	 = false;
	bool  statsAvailable = false;
};

class jkxClassicMatchHud {
public:
	static bool AcceptChatMP( bool team );
	static void StoreChatJK3MP( idDict &line );
	static void AddToTeamChatJK2MP( idList<idDict> &log, idDict &line );
	static void DrawTeamChatJK2MP( const idList<idDict> &log );
	static void DrawChatJK3MP( const idList<idDict> &log, bool board );
	static idVec2 FontMetrics( const char *text, bool smallFont = false );
	static void FontLine( const char *text, float x, float y, const idVec4 &color );
	static float MenuLabelWidth( const char *text, int face );
	static void MenuLabel( const char *text, float x, float y, float width, const idVec4 &color, int face, float scale,
						   float height, int align = 0 );
	static void CenterMenuLine( const char *text, float y, float width, float height, const idVec4 &color, int face,
								float scale, bool caption = false );
	static void Proportional( const char *text, float x, float y, float width, const idVec4 &color, float scale = 1.f,
							  bool centered = false, bool smallFont = false, bool shadow = false, bool blink = false );
	static float TextWidth( const char *text, float size = 1.f );
	static const char *LocalizedTokenMP( const char *section, const char *name );
	static idStr ServerText( const char *text );
	static void CenterPrint( idPlayer &viewer, const idStr &message, int y = 144 );
	static void DrawCenterString( const idPlayer &viewer );
	static void ClearModels( );
	static void DrawScoreboard( const jkxScoreRow *rows, int count, int local, bool review, int scroll );
	static idVec4 ColorForHealth( int health, int armor );
	static void Text( const char *text, float x, float y, float width, const idVec4 &color, float size = 1.f,
					  bool alignRight = false, bool alignLeft = false, bool smallFont = false, bool dropShadow = true,
					  bool topAligned = false );
	static void DrawBeforeZoomMP( idPlayer &view );
	static void DrawBeforeStatsMP( idPlayer &view );
	static void DrawFreeSpectatorMP( );
	static void DrawMatch( idPlayer &view, idUserInterface &hud );
	static bool DrawVehicleHudMP( const idPlayer &player, const jkxMount &mount );
	static void DrawActionTimer( idUserInterface &status, const jkxMultiplayerPlayer &view );
	static void ReticleName( idUserInterface &status, const idStr &name, const idVec4 &tint );
	static bool DrawForceMenu( );
	static const char *ForceLabelMP( bool academy, int index );
	static void DrawRocketLock( idPlayer &view );
	static void ReticleColorMP( const idPlayer &view, const idEntity &target, idVec4 &color );
	static float DrawHealthBar( idUserInterface &status, const idPlayer &view, const idEntity &target );
	static void DrawHackingJK3MP( const jkxMultiplayerPlayer &view, const idVec2 &screen, float height, float offset );
	static void DrawPlayer( idPlayer &view, int weaponEnd );
	static void InventoryCommand( idPlayer &view, const char *command );
};
