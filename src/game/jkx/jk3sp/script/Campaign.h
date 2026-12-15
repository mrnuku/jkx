#pragma once

class jkxCampaign {
public:
	static bool Open( idPlayer &player, const idDict &exit );
	static void RecordPower( idActor &actor, const char *name );
	static void RecordExit( idDict &state, const idDict &exit );
	static void Store( const idDict &state, idDict &persistent );
	static bool HandleInput( idPlayer &player, const usercmd_t &cmd );
	static void FreePortrait( );
	static void Draw( const idPlayer &player );
};
