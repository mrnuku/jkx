#pragma once

class jkxClassicMatchHud {
public:
	static void Text( const char *text, float x, float y, float width, const idVec4 &color, float size = 1.f );
	static void DrawMatch( idPlayer &view, idUserInterface &hud );
	static void DrawPlayer( idPlayer &view );
	static void InventoryCommand( idPlayer &view, const char *command );
};
