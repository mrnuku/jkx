// Copyright (C) 2026 JKX
// codemp/ui/ui_main.c datapadMoveData. The MP feeder skips long jump,
// pull attacks and the SP-only staff kicks. Indices must match RulesMovesMP.
struct arenaMove_t {
	const char *clip;
	const char *cue;
};

static const arenaMove_t &Session_ArenaMove( int stance, int row ) {
	static const arenaMove_t base[]			  = { { "BOTH_RUN1", NULL },
												  { "BOTH_SABERFAST_STANCE", NULL },
												  { "BOTH_STAND2", NULL },
												  { "BOTH_SABERSLOW_STANCE", NULL },
												  { "BOTH_SABERDUAL_STANCE", NULL },
												  { "BOTH_SABERSTAFF_STANCE", NULL } };
	static const arenaMove_t moves[ 6 ][ 11 ] = { { { "BOTH_FORCEJUMP1", "jump" },
													{ "BOTH_FLIP_F", "jump" },
													{ "BOTH_ROLL_F", "roll" },
													{ "BOTH_WALL_FLIP_BACK1", "jump" },
													{ "BOTH_WALL_FLIP_RIGHT", "jump" },
													{ "BOTH_WALL_RUN_RIGHT", "jump" },
													{ "BOTH_FORCEWALLREBOUND_FORWARD", "jump" },
													{ "BOTH_FORCEWALLRUNFLIP_START", "jump" },
													{ "BOTH_KNOCKDOWN3", NULL },
													{ "BOTH_KNOCKDOWN2", NULL },
													{ "BOTH_KNOCKDOWN1", NULL } },
												  { { "BOTH_A2_STABBACK1", "saber" },
													{ "BOTH_LUNGE2_B__T_", "saber" },
													{ "BOTH_A1_SPECIAL", "saber" },
													{ "BOTH_STABDOWN", "jump" },
													{ "BOTH_ARIAL_RIGHT", "jump" },
													{ "BOTH_ROLL_STAB", "saber" } },
												  { { "BOTH_ATTACK_BACK", "saber" },
													{ "BOTH_JUMPFLIPSLASHDOWN1", "jump" },
													{ "BOTH_A2_SPECIAL", "saber" },
													{ "BOTH_STABDOWN", "jump" },
													{ "BOTH_ARIAL_RIGHT", "jump" },
													{ "BOTH_ROLL_STAB", "saber" } },
												  { { "BOTH_ATTACK_BACK", "saber" },
													{ "BOTH_FORCELEAP2_T__B_", "jump" },
													{ "BOTH_A3_SPECIAL", "saber" },
													{ "BOTH_STABDOWN", "jump" },
													{ "BOTH_ARIAL_RIGHT", "jump" },
													{ "BOTH_ROLL_STAB", "saber" } },
												  { { "BOTH_ATTACK_BACK", "saber" },
													{ "BOTH_JUMPATTACK6", "jump" },
													{ "BOTH_SPINATTACK6", "saber" },
													{ "BOTH_STABDOWN_DUAL", "jump" },
													{ "BOTH_A6_SABERPROTECT", "saber" },
													{ "BOTH_A6_FB", "saber" },
													{ "BOTH_A6_LR", "saber" },
													{ "BOTH_ARIAL_RIGHT", "jump" },
													{ "BOTH_ROLL_STAB", "saber" } },
												  { { "BOTH_A2_STABBACK1", "saber" },
													{ "BOTH_JUMPATTACK7", "jump" },
													{ "BOTH_SPINATTACK7", "saber" },
													{ "BOTH_STABDOWN_STAFF", "jump" },
													{ "BOTH_A7_SOULCAL", "saber" },
													{ "BOTH_A7_KICK_F", "jump" },
													{ "BOTH_A7_KICK_F_AIR", "jump" },
													{ "BOTH_BUTTERFLY_FR1", "saber" },
													{ "BOTH_ROLL_STAB", "saber" } } };
	if ( stance < 0 || stance >= 6 ) {
		return base[ 2 ];
	}
	return row >= 0 && row < 11 && moves[ stance ][ row ].clip ? moves[ stance ][ row ] : base[ stance ];
}

// Item_Model_Paint advances one segment per frame. A knockdown has no
// startup cue. Play the jump or roll only when the get-up actually starts.
static arenaMove_t Session_ArenaNextMove( int stance, const char *clip ) {
	if ( !idStr::Cmp( clip, "BOTH_FORCEJUMP1" ) || !idStr::Cmp( clip, "BOTH_FORCEWALLREBOUND_FORWARD" ) ) {
		return { "BOTH_FORCEINAIR1", NULL };
	}
	if ( !idStr::Cmp( clip, "BOTH_FORCEINAIR1" ) ) {
		return { "BOTH_FORCELAND1", NULL };
	}
	if ( !idStr::Cmp( clip, "BOTH_FORCEWALLRUNFLIP_START" ) ) {
		return { "BOTH_FORCEWALLRUNFLIP_END", NULL };
	}
	if ( !idStr::Cmp( clip, "BOTH_KNOCKDOWN3" ) ) {
		return { "BOTH_FORCE_GETUP_F1", "jump" };
	}
	if ( !idStr::Cmp( clip, "BOTH_KNOCKDOWN2" ) ) {
		return { "BOTH_GETUP_BROLL_F", "jump" };
	}
	if ( !idStr::Cmp( clip, "BOTH_KNOCKDOWN1" ) ) {
		return { "BOTH_GETUP_BROLL_R", "roll" };
	}
	return Session_ArenaMove( stance, -1 );
}

static const char *Session_ArenaDemo( idUserInterface *gui, bool advance ) {
	const int		  stance = gui->State( ).GetInt( "play.stance" );
	const arenaMove_t move	 = advance ? Session_ArenaNextMove( stance, gui->State( ).GetString( "play.anim" ) )
									   : Session_ArenaMove( stance, gui->State( ).GetInt( "play.selected" ) );
	const char		 *family = cvarSystem->GetCVarString( "ui_char_model" );
	const idStr		  model	 = va( "%s_model", family );
	const idMD5Anim	 *anim =
		gameEdit && *family ? gameEdit->ANIM_GetAnimFromEntityDef( model.c_str( ), move.clip ) : NULL;
	gui->SetStateInt( "play.deadline", 0 );
	gui->SetStateString( "play.body", anim ? model.c_str( ) : "" );
	gui->SetStateString( "play.anim", anim ? move.clip : "" );
	if ( !anim ) {
		return NULL;
	}
	gui->SetStateString( "play.skin", va( "jk3/%s/%s_%s_%s", family, cvarSystem->GetCVarString( "ui_char_skin_head" ),
										  cvarSystem->GetCVarString( "ui_char_skin_torso" ),
										  cvarSystem->GetCVarString( "ui_char_skin_legs" ) ) );
	const char *const tint[] = { "ui_char_color_red", "ui_char_color_green", "ui_char_color_blue" };
	for ( int i = 0; i < 3; ++i ) {
		gui->SetStateFloat( va( "play.tint%d", i ), cvarSystem->GetCVarInteger( tint[ i ] ) / 255.0f );
	}
	if ( idStr::Cmp( move.clip, Session_ArenaMove( stance, -1 ).clip ) ) {
		// UI_G2SetAnim releases the last two frames before returning to idle.
		const int frames   = gameEdit->ANIM_GetNumFrames( anim );
		const int length   = gameEdit->ANIM_GetLength( anim );
		int		  duration = frames > 2 ? ( ( length + frames - 2 ) / ( frames - 1 ) ) * ( frames - 2 ) : 0;
		if ( !duration && !idStr::Cmp( move.clip, "BOTH_FORCEINAIR1" ) ) {
			duration = 500;
		}
		gui->SetStateInt( "play.deadline", common->GetPresentationTime( ) + duration );
	}
	if ( !move.cue ) {
		return NULL;
	}
	if ( !idStr::Cmp( move.cue, "saber" ) ) {
		static idRandom random;
		return va( "jk3/moves_saber%d", 1 + random.RandomInt( 6 ) );
	}
	return va( "jk3/moves_%s", move.cue );
}

// The front end has no active game world. Read the same imported Rules
// pages as the in-game controls, including each button's named show target.
static const char *Session_ArenaRuleText( const idDict &rules, const char *field ) {
	const char *key = rules.GetString( field );
	return *key ? common->GetLanguageDict( )->GetString( key ) : "";
}

static void Session_ArenaRules( idUserInterface *gui, bool academy, int page, int choice ) {
	const idDeclEntityDef *decl = static_cast<const idDeclEntityDef *>(
		declManager->FindType( DECL_ENTITYDEF, academy ? "jk3/hud/rules" : "jk2/hud/rules", false, true ) );
	const idDict  empty;
	const idDict &rules = decl ? decl->dict : empty;
	if ( !decl || page < 0 || page > ( academy ? 5 : 4 ) ) {
		page = 0;
	}
	const bool moves   = page == 5;
	const int  initial = rules.GetInt( va( "page%d_initial", page ) );
	int		   stance  = 0;
	if ( moves ) {
		// Moving to another stance clears the move and its description.
		stance = choice < 0 ? initial : gui->State( ).GetInt( "play.stance" );
		if ( choice >= 100 && choice < 106 ) {
			stance = choice - 100;
		}
		if ( stance < 0 || stance >= 6 ) {
			stance = 0;
		}
	}
	const idStr prefix	 = moves ? va( "page5_%d_", stance ) : va( "page%d_", page );
	const int	count	 = rules.GetInt( va( "%scount", prefix.c_str( ) ) );
	int			selected = choice < 0 && !moves ? initial : choice;
	if ( !page || selected < 0 || selected >= count || selected >= 15 ) {
		selected = -1;
	}
	gui->SetStateInt( "play.page", page );
	gui->SetStateInt( "play.selected", selected );
	gui->SetStateInt( "play.stance", stance );
	gui->SetStateString( "play.typesTitle", moves ? Session_ArenaRuleText( rules, "page5_titles_text" ) : "" );
	gui->SetStateString( "play.movesTitle", moves ? Session_ArenaRuleText( rules, "page5_moves_text" ) : "" );
	gui->SetStateString( "play.heading", Session_ArenaRuleText( rules, va( "page%d_header", page ) ) );
	gui->SetStateString(
		"play.desc", selected < 0 ? "" : Session_ArenaRuleText( rules, va( "%s%d_desc", prefix.c_str( ), selected ) ) );
	for ( int i = 0; i < 15; ++i ) {
		const char *text = i < count ? Session_ArenaRuleText( rules, va( "%s%d_text", prefix.c_str( ), i ) ) : "";
		const char *hint = i < count ? Session_ArenaRuleText( rules, va( "%s%d_hint", prefix.c_str( ), i ) ) : "";
		gui->SetStateString( va( "play.row%d", i ), text );
		gui->SetStateString( va( "play.hint%d", i ), hint );
	}
	for ( int i = 0; i < 6; ++i ) {
		const char *type = moves ? Session_ArenaRuleText( rules, va( "page5_%d_text", i ) ) : "";
		gui->SetStateString( va( "play.type%d", i ), type );
	}
	// Bacta has two pictures. Clear both the source and all bounds when
	// switching to a topic with fewer pictures or no initial selection.
	for ( int i = 0; i < 2; ++i ) {
		idStr image;
		float rect[ 4 ] = { };
		if ( selected >= 0 && !moves ) {
			const char *suffix = i ? "2" : "";
			const char *icon   = rules.GetString( va( "%s%d_icon%s", prefix.c_str( ), selected, suffix ) );
			const char *bounds = rules.GetString( va( "%s%d_iconrect%s", prefix.c_str( ), selected, suffix ) );
			float		x, y, w, h;
			if ( *icon && sscanf( bounds, "%f %f %f %f", &x, &y, &w, &h ) == 4 && w > 0 && h > 0 ) {
				image	  = va( "q4-decl/%s", icon );
				rect[ 0 ] = x;
				rect[ 1 ] = y;
				rect[ 2 ] = w;
				rect[ 3 ] = h;
			}
		}
		gui->SetStateString( va( "play.icon%d", i ), image.c_str( ) );
		for ( int axis = 0; axis < 4; ++axis ) {
			gui->SetStateFloat( va( "play.icon%d%c", i, "XYWH"[ axis ] ), rect[ axis ] );
		}
	}
}
