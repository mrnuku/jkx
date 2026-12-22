#pragma once

class jkxSaberPreview {
public:
	static void Clear( );
	static void DrawTest( idPlayer &player );
	static bool DrawLoadout( idPlayer &player, const idVec4 &rect, int category, const char *primary,
							 const char *secondary, const char *rightColor, const char *leftColor, float yaw );
	static bool Draw( idPlayer &player, const idVec4 &rect, int category, const char *primary, const char *secondary,
					  const char *animation, float yaw, int move = -2, bool replay = false );
};
