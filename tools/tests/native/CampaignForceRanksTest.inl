// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/script/ForceRanks.h"
#include "src/game/jkx/sp/UserInfo.h"

static void TestCampaignForceRanks( ) {
	Check( jkx::ScriptHolocronMaskSP( "set_force_pull_level", 1, 2 ) == 17 &&
			   jkx::ScriptHolocronMaskSP( "SET_FORCE_MINDTRICK_LEVEL", 33, 0 ) == 1 &&
			   jkx::ScriptHolocronMaskSP( "SET_SABER_THROW", 0, 3 ) == 256 &&
			   jkx::ScriptHolocronMaskSP( "SET_SABER_OFFENSE", 256, 0 ) == 256,
		   "scripted rank changes replace only the matching holocron knowledge bit" );
	static_assert( jkx::CampaignSpawnRefill( true, false ) && !jkx::CampaignSpawnRefill( true, true ) );
	static_assert( !jkx::CampaignSpawnRefill( false, false ) && !jkx::CampaignSpawnRefill( false, true ) );

	struct scriptRank_t {
		const char *field;
		const char *operand;
		bool		academy;
		bool		accepted;
	};

	const scriptRank_t rows[] = {
		{ "SET_SABER_THROW", "2", false, true },		   { "SET_SABER_DEFENSE", "3", false, true },
		{ "SET_SABER_OFFENSE", "3", false, true },		   { "SET_SABER_OFFENSE", "4", false, false },
		{ "SET_SABER_OFFENSE", "7", true, true },		   { "SET_SABER_OFFENSE", "8", true, false },
		{ "SET_SABER_DEFENSE", "4", true, false },		   { "SET_FORCE_PULL_LEVEL", "0", true, true },
		{ "SET_FORCE_LIGHTNING_LEVEL", "3", false, true }, { "SET_FORCE_ABSORB_LEVEL", "2", false, false },
		{ "SET_FORCE_ABSORB_LEVEL", "2", true, true },	   { "SET_FORCE_JUMP_LEVEL", "4", true, false },
		{ "SET_FORCE_SIGHT_LEVEL", "0", true, true },	   { "SET_FORCE_RAGE_LEVEL", "3", true, true },
		{ "SET_FORCE_PROTECT_LEVEL", "1", true, true },	   { "SET_FORCE_DRAIN_LEVEL", "2", true, true },
		{ "SET_FORCE_SIGHT_LEVEL", "1", false, false },	   { "SET_FORCE_RAGE_LEVEL", "3", false, false },
		{ "SET_FORCE_PROTECT_LEVEL", "1", false, false },  { "SET_FORCE_DRAIN_LEVEL", "2", false, false } };
	for ( const scriptRank_t &row : rows ) {
		unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
		int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
		offset					   = AddCameraFixtureText( bytes, offset, row.field );
		offset					   = AddCameraFixtureText( bytes, offset, row.operand );
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), row.academy ), "campaign force rank fixture" );
		Check( WriteIcarusScript( view, "ranks", &output, result ) == row.accepted, row.field );
		for ( int npc = 0; npc < 2; ++npc ) {
			const char *key = jkx::ForceRankSP( row.field, float( row.operand[ 0 ] - '0' ), row.academy, npc != 0 );
			Check( ( key != NULL ) == row.accepted, "campaign rank receiver differs from translation" );
		}
	}
	Check( !strcmp( jkx::ForceRankSP( "set_saber_throw", 1, true, false ), "saber_throw" ) &&
			   !strcmp( jkx::ForceRankSP( "SET_SABER_THROW", 1, true, true ), "force_saber_throw_level" ) &&
			   !strcmp( jkx::ForceRankSP( "SET_FORCE_MINDTRICK_LEVEL", 2, true, true ), "force_telepathy_level" ) &&
			   !strcmp( jkx::ForceRankSP( "SET_FORCE_SIGHT_LEVEL", 1, true, true ), "force_see_level" ) &&
			   !strcmp( jkx::ForceRankSP( "SET_FORCE_SIGHT_LEVEL", 1, true, false ), "force_sight_level" ),
		   "player and NPC campaign rank keys" );
	Check( !jkx::ForceRankSP( "SET_FORCE_PULL_LEVEL", 1.5f, false, false ) &&
			   !jkx::ForceRankSP( "SET_FORCE_PUSH_LEVEL", -1, true, true ) &&
			   strcmp( jkx::ForceRankSP( "SET_FORCE_PULL_LEVEL", 3, true, true ),
					   jkx::ForceRankSP( "SET_FORCE_PUSH_LEVEL", 3, true, true ) ),
		   "independent campaign ranks" );
}
