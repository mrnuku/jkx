// Copyright (C) 2026 JKX
// Publish only data. The retained documents own wrapping, rows, caps and progress.
static void PublishLoadEquipment( idUserInterface &gui, const idDict &player, bool force ) {
	// CG_DrawLoadForce uses showPowers order, excluding passive saber
	// skills and jump. Inventory bits here are native JKX weapon slots.
	static const char *const powers[]  = { "absorb", "heal",  "protect", "mindtrick", "speed", "push",
										   "pull",	 "sight", "drain",	 "lightning", "rage",  "grip" };
	static const char *const symbols[] = { "lt_absorb", "lt_heal", "lt_protect", "lt_telepathy", "speed",	"push",
										   "pull",		"sight",   "dk_drain",	 "dk_l1",		 "dk_rage", "dk_grip" };
	static const char *const weapons[] = { "briar", "blaster",	 "lightsaber", "disruptor", "bowcaster", "repeater",
										   "demp2", "flechette", "merrsonn",   "thermal",	"tripmine",	 "detpack",
										   "melee", "briar",	 "c_rifle",	   "stunbaton" };
	static const int		 slots[]   = { 15, 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 13 };
	const char				*kind	   = force ? "force" : "weapon";
	int						 count = 0;
	for ( int i = 0; i < ( force ? 12 : 16 ); ++i ) {
		if ( force ? player.GetInt( va( "force_%s_level", powers[ i ] ) ) <= 0
				   : !( player.GetInt( "weapon_bits" ) & ( 1 << slots[ i ] ) ) ) {
			continue;
		}
		const idMaterial *icon = declManager->FindMaterial(
			va( "jk3/classic/%c_icon_%s", force ? 'f' : 'w', force ? symbols[ i ] : weapons[ slots[ i ] ] ), false );
		if ( icon ) {
			gui.SetStateString( va( "jk.%s%d", kind, count++ ), va( "q4-decl/%s", icon->GetName( ) ) );
		}
	}
	gui.SetStateInt( va( "jk.%sCount", kind ), count );
	for ( ; count < ( force ? 12 : 16 ); ++count ) {
		gui.SetStateString( va( "jk.%s%d", kind, count ), "" );
	}
}

static void PublishCampaignLoad( idUserInterface &gui, const char *name, const idDict &player ) {
	const idStr shot = idStr( "jk3/controls/levelshots/" ) + name;
	gui.SetStateString( "jk.shot", declManager->FindMaterial( shot, false ) ? va( "q4-decl/%s", shot.c_str( ) )
																			: "q4-decl/jk3/controls/unknownmap" );
	PublishLoadEquipment( gui, player, false );
	PublishLoadEquipment( gui, player, true );
	const idDeclEntityDef *presentation =
		static_cast<const idDeclEntityDef *>( declManager->FindType( DECL_ENTITYDEF, "jk3_presentation", false ) );
	const char *key = presentation ? presentation->dict.GetString( va( "briefing_%s", name ),
																   presentation->dict.GetString( "briefing_none" ) )
								   : "";
	gui.SetStateString( "jk.briefing", *key ? common->GetLanguageDict( )->GetString( key ) : "" );
}

static void AddArenaLoadLine( idUserInterface &gui, int &count, const char *line ) {
	if ( line && *line && count < 18 ) {
		gui.SetStateString( va( "jk.line%d", count++ ), line );
	}
}

static void PublishArenaLoadRules( idUserInterface &gui, int &count, const idDict &server, bool academy ) {
	const char *type = server.GetString( "si_gameType" );
	const bool	duel = !idStr::Icmp( type, "Tourney" ) || !idStr::Icmp( type, "Duel" );
	const int	base = academy ? 91205146 : 90000573;
	gui.SetStateString( va( "jk.line%d", count++ ), "" );
	if ( server.GetBool( "g_forceBasedTeams" ) ) {
		AddArenaLoadLine( gui, count, common->GetLocalizedString( va( "#str_%d", base + 5 ) ) );
	}
	const bool disabled = server.GetInt( "g_forcePowerDisable" ) != 0;
	const int  rank		= server.GetInt( "g_maxForceRank" );
	if ( !disabled && server.FindKey( "g_maxForceRank" ) ) {
		const idStr label = common->GetLocalizedString( va( "#str_%d", base ) );
		const idStr level =
			common->GetLocalizedString( va( "#str_%d", base + 8 + ( rank > 0 && rank < 8 ? rank : 7 ) ) );
		AddArenaLoadLine( gui, count, label + " " + level );
	}
	if ( server.GetInt( duel ? "g_duelWeaponDisable" : "g_weaponDisable" ) ) {
		AddArenaLoadLine( gui, count, common->GetLocalizedString( va( "#str_%d", base + 2 ) ) );
	}
	if ( disabled ) {
		AddArenaLoadLine( gui, count, common->GetLocalizedString( va( "#str_%d", base + 3 ) ) );
	}
	const int rule = Session_ArenaRule( type, academy, server.GetBool( "si_powerDuel" ) );
	if ( rule ) {
		AddArenaLoadLine( gui, count, common->GetLocalizedString( va( "#str_%d", rule ) ) );
		if ( rule != 91205171 && rule != 90000598 ) {
			AddArenaLoadLine( gui, count, common->GetLocalizedString( va( "#str_%d", rule + 1 ) ) );
		}
	}
}

static void PublishArenaLoad( idUserInterface &gui, const idDict &server, const char *map, bool academy, bool siege ) {
	gui.SetStateBool( "jk.academy", academy );
	gui.SetStateBool( "classic_siege", siege );
	gui.SetStateString( "jk.shot", "" );
	for ( const char *ext : { "jpg", "tga" } ) {
		const idStr shot =
			va( "textures/%s/levelshots/%s%s.%s", academy ? "jk3" : "jk2", academy ? "mp/" : "", map, ext );
		if ( Session_FileExistsInSearchPaths( shot ) ) {
			gui.SetStateString( "jk.shot", shot );
			break;
		}
	}
	gui.SetStateString(
		"jk.motd",
		academy ? Session_RetainedColoredText( cvarSystem->GetCVarString( "cl_motdString" ), 256, 1 ).c_str( ) : "" );
	int count = 0;
	AddArenaLoadLine( gui, count, common->GetLocalizedString( "#str_102087" ) );
	const int header = count;
	if ( !cvarSystem->GetCVarBool( "net_serverDedicated" ) && idAsyncNetwork::client.IsActive( ) ) {
		AddArenaLoadLine( gui, count, gui.GetStateString( "server_name" ) );
		if ( server.GetBool( "si_pure" ) ) {
			AddArenaLoadLine( gui, count, common->GetLocalizedString( "#str_200073" ) );
		}
		AddArenaLoadLine( gui, count, Session_RetainedColoredText( server.GetString( "si_motd" ), 256, 1 ) );
	}
	gui.SetStateInt( "jk.remoteCount", count - header );
	AddArenaLoadLine( gui, count, gui.GetStateString( "loading_levelname" ) );
	const bool managed = server.GetBool( "si_managedMatch" );
	const int  rules   = managed || server.GetInt( "si_arenaCampaign" ) > 0 ? 0 : server.GetInt( "si_jkRules" );
	const int  mode	   = Session_ArenaLoadMode( server.GetString( "si_gameType" ), academy, siege,
												!managed && server.GetBool( "si_powerDuel" ), rules );
	AddArenaLoadLine( gui, count,
					  mode ? common->GetLocalizedString( va( "#str_%d", mode ) )
						   : gui.GetStateString( "server_gametype" ) );
	if ( !siege ) {
		if ( server.GetInt( "si_timeLimit" ) > 0 ) {
			AddArenaLoadLine(
				gui, count,
				va( "%s %d", common->GetLocalizedString( "#str_200061" ), server.GetInt( "si_timeLimit" ) ) );
		}
		AddArenaLoadLine( gui, count, Session_GetMPLoadLimitString( server ) );
		PublishArenaLoadRules( gui, count, server, academy );
	}
	gui.SetStateInt( "jk.lineCount", count );
	for ( ; count < 18; ++count ) {
		gui.SetStateString( va( "jk.line%d", count ), "" );
	}
}
