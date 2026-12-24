#pragma once

class jkxCampaign {
public:
	static bool Open( idPlayer &player, const idDict &exit );
	static void ContinueSaber( idPlayer &player );
	static void StyleDescription( const char *text );
	static void RecordExit( idDict &state, const idDict &exit );
	static void Store( const idDict &state, idDict &persistent );
	static bool HandleInput( idPlayer &player, const usercmd_t &cmd );
	static void OpenNamed( const idCmdArgs &args );
	static void MenuKey( const idCmdArgs &args );
	static void FreePortrait( );
	static void Shutdown( );
	static void Draw( const idPlayer &player );
};
