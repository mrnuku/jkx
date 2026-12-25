// Academy ui_main.cpp: datapadMoveTitleData and datapadMoveData, then
// ui/datapadmoves.menu. The same move can have a different help string in
// another stance. Preserve unique references in first-use order.
static bool ExportAcademyMoves( assetSet_t &assets ) {
	static const char *const keys[] = {
		"ACROBATICS",
		"SINGLE_FAST",
		"SINGLE_MEDIUM",
		"SINGLE_STRONG",
		"DUAL_SABERS",
		"SABER_STAFF",
		"FORCE_JUMP1",
		"FORCE_JUMP1_DESC",
		"FORCE_FLIP",
		"FORCE_FLIP_DESC",
		"ROLL",
		"ROLL_DESC",
		"BACKFLIP_OFF_WALL",
		"BACKFLIP_OFF_WALL_DESC",
		"SIDEFLIP_OFF_WALL",
		"SIDEFLIP_OFF_WALL_DESC",
		"WALL_RUN",
		"WALL_RUN_DESC",
		"LONG_JUMP",
		"LONG_JUMP_DESC",
		"WALL_GRAB_JUMP",
		"WALL_GRAB_JUMP_DESC",
		"RUN_UP_WALL_BACKFLIP",
		"RUN_UP_WALL_BACKFLIP_DESC",
		"JUMPUP_FROM_KNOCKDOWN",
		"JUMPUP_FROM_KNOCKDOWN_DESC",
		"JUMPKICK_FROM_KNOCKDOWN",
		"JUMPKICK_FROM_KNOCKDOWN_DESC",
		"ROLL_FROM_KNOCKDOWN",
		"ROLL_FROM_KNOCKDOWN_DESC",
		"STAB_BACK",
		"STAB_BACK_DESC",
		"LUNGE_ATTACK",
		"LUNGE_ATTACK_DESC",
		"FORCE_PULL_IMPALE",
		"FORCE_PULL_IMPALE_DESC",
		"FAST_ATTACK_KATA",
		"FAST_ATTACK_KATA_DESC",
		"ATTACK_ENEMYONGROUND",
		"ATTACK_ENEMYONGROUND_DESC",
		"CARTWHEEL",
		"CARTWHEEL_DESC",
		"BOTH_ROLL_STAB",
		"BOTH_ROLL_STAB2_DESC",
		"SLASH_BACK",
		"SLASH_BACK_DESC",
		"FLIP_ATTACK",
		"FLIP_ATTACK_DESC",
		"FORCE_PULL_SLASH",
		"FORCE_PULL_SLASH_DESC",
		"MEDIUM_ATTACK_KATA",
		"MEDIUM_ATTACK_KATA_DESC",
		"JUMP_ATTACK",
		"JUMP_ATTACK_DESC",
		"STRONG_ATTACK_KATA",
		"STRONG_ATTACK_KATA_DESC",
		"FLIP_FORWARD_ATTACK",
		"FLIP_FORWARD_ATTACK_DESC",
		"DUAL_SABERS_TWIRL",
		"DUAL_SABERS_TWIRL_DESC",
		"DUAL_SABER_BARRIER",
		"DUAL_SABER_BARRIER_DESC",
		"DUAL_STAB_FRONT_BACK",
		"DUAL_STAB_FRONT_BACK_DESC",
		"DUAL_STAB_LEFT_RIGHT",
		"DUAL_STAB_LEFT_RIGHT_DESC",
		"BOTH_ROLL_STAB_DESC",
		"BACK_FLIP_ATTACK",
		"BACK_FLIP_ATTACK_DESC",
		"SABER_STAFF_TWIRL",
		"SABER_STAFF_TWIRL_DESC",
		"SPINNING_KATA",
		"SPINNING_KATA_DESC",
		"KICK1",
		"KICK1_DESC",
		"JUMP_KICK",
		"JUMP_KICK_DESC",
		"SPLIT_KICK",
		"SPLIT_KICK_DESC",
		"SPIN_KICK",
		"SPIN_KICK_DESC",
		"FLIP_KICK",
		"FLIP_KICK_DESC",
		"BUTTERFLY_ATTACK",
		"BUTTERFLY_ATTACK_DESC",
		"MOVES",
		"MOVE_TYPES",
		"CHOOSE_MOVE_DESC",
		"MOVE_DESC2",
		"MOVES_DESC",
		"DATAPADTITLE",
		"DP_MISSION",
		"AN_OVERVIEW_OF_MISSION",
		"WEAPONS",
		"VIEW_CURRENTLY_OWNED",
		"DP_FORCE",
		"VIEW_CURRENT_FORCE_POWERS",
		"RESUME",
		"RETURN_TO_GAME",
	};
	constexpr int first		 = 91200400;
	constexpr int count		 = sizeof( keys ) / sizeof( keys[ 0 ] );
	idStr		  definition = "entityDef classic_moves_text\n{\n";
	for ( int i = 0; i < count; ++i ) {
		definition += va( "\"%s\" \"#str_%d\"\n", keys[ i ], first + i );
	}
	for ( const char *language : languages ) {
		idStr labels = "{\n";
		if ( !ReadAcademyMenuLabels( assets, language, keys, count, first, labels ) ||
			 !WriteText( va( "strings/%s_jk3_moves.lang", language ), labels + "}\n" ) ) {
			return false;
		}
	}
	// ui/ingame.menu names the same samples as the humanoid animation
	// bank. A move preview plays one specific cue globally, without the
	// positional attenuation or random choice of a gameplay swing.
	idStr shaders = "jk3/moves_jump\n{\nglobal\nsound/jk3/weapons/force/jump.wav\n}\n"
					"jk3/moves_roll\n{\nglobal\nsound/jk3/player/roll1.wav\n}\n";
	for ( int i = 1; i <= 6; ++i ) {
		shaders += va( "jk3/moves_saber%d\n{\nglobal\nsound/jk3/weapons/saber/saberhup%d.wav\n}\n", i, i );
	}
	static const char *const buttons[] = { "button", "esc" };
	for ( const char *button : buttons ) {
		const idStr	  source = idStr::Cmp( button, "esc" ) ? "sound/interface/button1.mp3" : "sound/interface/esc.mp3";
		const idStr	  target =
			idStr::Cmp( button, "esc" ) ? "sound/jk3/interface/button1.wav" : "sound/jk3/interface/esc.wav";
		idFile_Memory audio;
		if ( !BuildCampaignSound( assets, source, audio ) ||
			 !WriteAsset( target, audio.GetDataPtr( ), audio.Length( ) ) ) {
			return false;
		}
		shaders += va( "jk3/moves_%s\n{\nglobal\n%s\n}\n", button, target.c_str( ) );
	}
	return CopyImage( assets, "gfx/menus/datapad2.jpg", "textures/jk3/classic/datapad2.jpg" ) &&
		   WriteText( "materials/jk3/moves.mtr", "jk3/classic/datapad2\n{\nnoShadows\n{\nblend blend\nclamp\n"
												 "map textures/jk3/classic/datapad2.jpg\ncolored\n}\n}\n" ) &&
		   WriteText( "sound/jk3_moves.sndshd", shaders ) && WriteText( "def/jk3_moves.def", definition + "}\n" );
}
