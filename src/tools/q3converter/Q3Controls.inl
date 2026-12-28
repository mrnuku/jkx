// Copyright (C) 2026 JKX
// The SP page and arena popup reuse item names within each binding group.
// Preserve itemDef order, including Academy's weapon 13 ahead of weapon 9.
static int ControlsLabelBase( const idStr &title ) {
	return title == "jk3" ? 91209000 : 90069000;
}

// Keep the published label IDs stable when another tab precedes movement
// in the retail file. The same label can occur in more than one group.
enum controlsBank_t {
	CONTROL_MOVEMENT,
	CONTROL_COMBAT,
	CONTROL_ADDITIONAL,
	CONTROL_PREFERENCES,
	CONTROL_PAUSE,
	CONTROL_QUIT,
	CONTROL_ABOUT,
	CONTROL_VOTE,
	CONTROL_CALLVOTE,
	CONTROL_SAVE,
	CONTROL_LOAD,
	CONTROL_SETUP,
	CONTROL_OPTIONS,
	CONTROL_LITERAL,
	CONTROL_RULES,
	CONTROL_RULES_EQUIPMENT,
	CONTROL_RULES_MOVES,
	CONTROL_DRIVER,
	CONTROL_VIDWARN,
	CONTROL_FRONT,
	CONTROL_BROWSER,
	CONTROL_HOST,
	CONTROL_PLAY,
	CONTROL_SOLO,
	CONTROL_MODS,
	CONTROL_NOTICE,
	CONTROL_JOIN,
	CONTROL_JOIN_ROLE,
	CONTROL_BANKS
};

static constexpr int controlsBankSize = 100;

struct controlsGroup_t {
	const char	  *group;
	const char	  *button;
	const char	  *tab;
	const char	  *prefix;
	const char	  *count;
	controlsBank_t bank;
	int			   rows[ 4 ]; // JK2 SP, JK2 MP, JK3 SP, JK3 MP
};

static const controlsGroup_t controlsGroups[] = {
	{ "movecontrols", "movementcontrolbutton", "movement", "row", "count", CONTROL_MOVEMENT, { 10, 10, 10, 10 } },
	{ "attackcontrols", "attackcontrolbutton", "attack", "attack", "attack_count", CONTROL_COMBAT, { 9, 8, 8, 11 } },
	{ "weaponcontrols",
	  "weaponscontrolbutton",
	  "weapons",
	  "weapon",
	  "weapon_count",
	  CONTROL_COMBAT,
	  { 12, 12, 13, 13 } },
	{ "forcecontrols", "forcecontrolbutton", "force", "force", "force_count", CONTROL_ADDITIONAL, { 10, 7, 15, 7 } },
	{ "forcecontrols2",
	  "forcecontrolbutton2",
	  "forceAlt",
	  "forceAlt",
	  "forceAlt_count",
	  CONTROL_ADDITIONAL,
	  { 0, 10, 0, 10 } },
	{ "invcontrols",
	  "inventorycontrolbutton",
	  "inventory",
	  "inventory",
	  "inventory_count",
	  CONTROL_ADDITIONAL,
	  { 8, 7, 0, 0 } },
	{ "quickcontrols", "quickcontrolbutton", "quick", "quick", "quick_count", CONTROL_ADDITIONAL, { 5, 0, 5, 0 } },
	{ "othercontrols", "othercontrolbutton", "other", "other", "other_count", CONTROL_ADDITIONAL, { 0, 5, 1, 12 } } };

static bool ControlsLabels( assetSet_t &assets, const idStr &title, const idStrList &labels, int bank, idStr *tables ) {
	const bool		   academy = title == "jk3";
	const int		   first   = ControlsLabelBase( title ) + controlsBankSize * bank;
	const int		   count   = labels.Num( );
	const char		  *keys[ controlsBankSize ];
	jk2ObjectiveText_t entries[ controlsBankSize ];
	if ( !count || count >= controlsBankSize ) {
		return false;
	}
	if ( bank == CONTROL_JOIN_ROLE ) {
		for ( int lang = 0; lang < jk2ObjectiveLanguageCount; ++lang ) {
			if ( tables[ lang ].IsEmpty( ) ) {
				continue;
			}
			idDict arena;
			if ( !ReadArenaTextTable( assets, jk2ObjectiveLanguages[ lang ].language, "mp_ingame", arena ) ) {
				return false;
			}
			for ( int i = 0; i < count; ++i ) {
				const char *value = arena.GetString( labels[ i ].c_str( ) + 10 );
				if ( !*value ) {
					return false;
				}
				AppendJK2ObjectiveString( tables[ lang ], first + i, value );
			}
		}
		return true;
	}
	if ( bank == CONTROL_LITERAL ) {
		// PC language names and Outcast's shadow choices are literals in
		// the menu scripts. Keep the original display names in the same
		// UTF-8 tables as string-package labels.
		for ( int i = 0; i < count; ++i ) {
			idStr		 utf8;
			const idStr &source	   = labels[ i ];
			const bool	 converted = LangDict_ConvertCodePageToUtf8( source, source.Length( ), LANGCP_WESTERN, utf8 );
			for ( int lang = 0; lang < jk2ObjectiveLanguageCount; ++lang ) {
				if ( !tables[ lang ].IsEmpty( ) ) {
					AppendJK2ObjectiveString( tables[ lang ], first + i, converted ? utf8 : source );
				}
			}
		}
		return true;
	}
	for ( int i = 0; i < count; ++i ) {
		const idStr &key = labels[ i ];
		if ( key.Icmpn( "MENUS", 5 ) || key.Find( '_' ) != ( academy ? 5 : 6 ) ||
			 ( !academy && ( key[ 5 ] < '0' || key[ 5 ] > '3' ) ) ) {
			return false;
		}
		keys[ i ] = key.c_str( ) + ( academy ? 6 : 7 );
	}
	// UI_DrawKeyBindStatus uses the arena notice. Neither SP menu table
	// contains the old WAITINGFORKEY reference.
	const bool	status	= bank == CONTROL_MOVEMENT;
	const char *waiting = "WAITING_FOR_NEW_KEY";
	if ( !academy ) {
		for ( int package = 0; package < 4; ++package ) {
			const char *parts[ controlsBankSize ];
			for ( int i = 0; i < count; ++i ) {
				parts[ i ] = labels[ i ][ 5 ] == '0' + package ? keys[ i ] : "";
			}
			if ( !ReadJK2ObjectiveText( assets, va( "strip/menus%d.sp", package ), entries, parts, count ) ) {
				return false;
			}
		}
		if ( status && !ReadJK2ObjectiveText( assets, "strip/mp_ingame.sp", entries + count, &waiting, 1 ) ) {
			return false;
		}
	}
	for ( int lang = 0; lang < jk2ObjectiveLanguageCount; ++lang ) {
		const char *language = jk2ObjectiveLanguages[ lang ].language;
		if ( !idStr::Icmp( language, "british" ) || !idStr::Icmp( language, "italian" ) ) {
			continue;
		}
		idStr &output = tables[ lang ];
		if ( output.IsEmpty( ) ) {
			output = "{\n";
		}
		if ( academy ) {
			if ( !ReadAcademyMenuLabels( assets, language, keys, count, first, output ) ) {
				return false;
			}
			if ( status ) {
				idDict arena;
				if ( !ReadArenaTextTable( assets, language, "mp_ingame", arena ) || !*arena.GetString( waiting ) ) {
					return false;
				}
				AppendJK2ObjectiveString( output, first + count, arena.GetString( waiting ) );
			}
		} else {
			for ( int i = 0; i < count + int( status ); ++i ) {
				const idStr &value =
					entries[ i ].texts[ lang ].IsEmpty( ) ? entries[ i ].texts[ 0 ] : entries[ i ].texts[ lang ];
				if ( value.IsEmpty( ) ) {
					common->Warning( "jkxQ3Convert: missing %s controls label %s", language,
									 i == count ? waiting : keys[ i ] );
					return false;
				}
				idStr	   utf8;
				const bool converted = LangDict_ConvertCodePageToUtf8( value, value.Length( ), LANGCP_WESTERN, utf8 );
				AppendJK2ObjectiveString( output, first + i, converted ? utf8 : value );
			}
		}
	}
	return true;
}

static bool ControlsCommand( const idStr &command, const idStr &group ) {
	if ( group == "weaponcontrols" ) {
		if ( command == "weapnext" || command == "weapprev" || command == "weapon 10" || command == "weapon 13" ) {
			return true;
		}
		return command.Length( ) == 8 && !command.Cmpn( "weapon ", 7 ) && command[ 7 ] >= '1' && command[ 7 ] <= '9';
	}
	// Only the exact stock quick keys have arguments or wildcards. Outcast
	// spells its quicksave stem differently from Academy.
	if ( group == "quickcontrols" ) {
		return command == "datapad" || command == "uimenu ingamesavemenu" || command == "uimenu ingameloadmenu" ||
			   command == "save quik*" || command == "load quik" || command == "save quick" || command == "load quick";
	}
	if ( group == "forcecontrols" || group == "forcecontrols2" ) {
		static const char *const powers[] = {
			"force_throw",	 "force_pull",	   "force_speed",	  "force_seeing",		   "force_sight",
			"force_heal",	 "force_rage",	   "force_healother", "force_forcepowerother", "force_absorb",
			"force_protect", "force_distract", "+force_drain",	  "+force_grip",		   "+force_lightning",
			"+useforce",	 "forcenext",	   "forceprev" };
		for ( const char *power : powers ) {
			if ( command == power ) {
				return true;
			}
		}
		return false;
	}
	if ( group == "invcontrols" ) {
		return command == "zoom" || command == "use_field" || command == "use_bacta" || command == "use_seeker" ||
			   command == "use_lightamp_goggles" || command == "use_sentry" || command == "invuse" ||
			   command == "invnext" || command == "invprev" || command == "+button2";
	}
	if ( group == "othercontrols" ) {
		return command == "cg_thirdperson !" || command == "messagemode" || command == "messagemode2" ||
			   command == "voicechat" || command == "automap_toggle" || command == "+scores" || command == "+use" ||
			   command == "engage_duel" || command == "taunt" || command == "bow" || command == "meditate" ||
			   command == "flourish" || command == "gloat";
	}
	return command == "cg_thirdperson !" || command == "saberAttackCycle" || command == "centerview" ||
		   command == "invnext" || command == "invprev" || command == "+button2" ||
		   ( command.Length( ) > 1 && command[ 0 ] == '+' &&
			 strspn( command.c_str( ) + 1, "abcdefghijklmnopqrstuvwxyz" ) == size_t( command.Length( ) - 1 ) );
}

static bool ControlsPreference( const idStr &title, const idDict &item, idDict &page, idStrList &labels, bool joy,
								idStr &slot ) {
	const idStr command = item.GetString( "cvar" );
	const idStr type	= item.GetString( "type" );
	const char *count	= joy ? "joy_count" : "prefs_count";
	const int	row		= page.GetInt( count );
	if ( row >= ( joy ? 9 : 2 ) || !item.FindKey( "desctext" ) ) {
		return false;
	}
	slot = va( "%s%d", joy ? "joy" : "prefs", row );
	if ( joy && ( command == "sensitivity" || command == "joy_threshold" ) ) {
		if ( type.Icmp( "ITEM_TYPE_SLIDER" ) || !item.FindKey( "default" ) ||
			 item.GetFloat( "min" ) >= item.GetFloat( "max" ) || item.GetFloat( "default" ) < item.GetFloat( "min" ) ||
			 item.GetFloat( "default" ) > item.GetFloat( "max" ) ) {
			return false;
		}
		page.Set( slot + "_type", "slider" );
		page.Set( slot + "_min", item.GetString( "min" ) );
		page.Set( slot + "_max", item.GetString( "max" ) );
		page.Set( slot + "_default", item.GetString( "default" ) );
	} else if ( !joy && command == "cg_autoswitch" ) {
		if ( type.Icmp( "ITEM_TYPE_MULTI" ) ) {
			return false;
		}
		page.Set( slot + "_type", "multi" );
		for ( int i = 0; i < 3; ++i ) {
			idStr choice = item.GetString( va( "choice%d", i ) );
			if ( !choice.StripLeadingOnce( "@" ) ) {
				return false;
			}
			const int index =
				ControlsLabelBase( title ) + controlsBankSize * CONTROL_PREFERENCES + labels.AddUnique( choice );
			page.Set( va( "autoswitch%d_text", i ), va( "#str_%d", index ) );
		}
	} else {
		const bool toggle = joy ? ( command == "cl_freelook" || command == "ui_mousePitch" || command == "m_filter" ||
									command == "in_joystick" || command == "joy_xbutton" || command == "joy_ybutton" ||
									command == "use_ff" )
								: command == "cl_run";
		if ( !toggle || type.Icmp( "ITEM_TYPE_YESNO" ) ) {
			return false;
		}
		page.Set( slot + "_type", "yesno" );
	}
	page.SetInt( count, row + 1 );
	page.Set( slot + "_command", command );
	return true;
}

// Academy swaps the add-bot and player positions, and Siege reuses three
// buttons for class, objectives and chat. Keep actions independent of x order.
static void PauseSlot( const idStr &name, bool multiplayer, idStr &slot, bool &button ) {
	static const char *const campaign[] = {
		"savegamebutton", "loadgamebutton", "controlsbutton", "setupbutton", "exitgamebutton", "resume", NULL };
	static const char *const arena[] = { "about",	 "join",  "addBot", "player",	  "controls", "setup", "vote",
										 "callvote", "leave", "class",	"objectives", "chat",	  NULL };
	const char *const		*names	 = multiplayer ? arena : campaign;
	for ( int i = 0; names[ i ]; ++i ) {
		idStr backing = names[ i ];
		if ( multiplayer ) {
			backing += "Button";
		} else {
			backing += i == 5 ? "button_glow" : "_glow";
		}
		button = !name.Icmp( backing );
		if ( button || !name.Icmp( names[ i ] ) ) {
			slot = va( "pause%d", i );
			return;
		}
	}
}

static void QuitSlot( const idStr &name, const idDict &page, bool multiplayer, idStr &slot, bool &button ) {
	if ( multiplayer ) {
		// Each action group reuses the same item name for all three rows.
		// The popup shares the three backing shaders across the four groups.
		static const char *const groups[] = { "leave", "leaveConfirm", "restartConfirm", "quitConfirm" };
		for ( int i = 0; i < 3; ++i ) {
			if ( !name.Icmp( va( "button%d", i + 1 ) ) ) {
				slot   = va( "quit%d", i );
				button = true;
				return;
			}
		}
		for ( int i = 0; i < 4; ++i ) {
			if ( name.Icmp( groups[ i ] ) ) {
				continue;
			}
			for ( int row = 0; row < 3; ++row ) {
				slot = va( "quit%d", 3 * i + row );
				if ( !page.FindKey( slot + "_rect" ) ) {
					return;
				}
			}
			return;
		}
		return;
	}
	static const char *const names[] = {
		"quitgame_current", "quitgame_program",		"abandongame_cancel",	"abandongame_yes", "quitprogram_cancel",
		"quitprogram_yes",	"fakequitgame_current", "fakequitgame_program", "quit_title",	   NULL };
	for ( int i = 0; names[ i ]; ++i ) {
		const idStr action = names[ i ];
		button			   = !name.Icmp( action + "_glow" ) || !name.Icmp( action + "_button" );
		if ( button || !name.Icmp( action ) ) {
			slot = va( "quit%d", i );
			return;
		}
	}
}

static bool AboutSlot( const idDict &item, idDict &page, idStr &slot ) {
	static const char *const fields[] = { "ui_about_hostname",
										  "cl_currentServerAddress",
										  "ui_about_mapname",
										  "ui_about_gametype",
										  "ui_about_maxclients",
										  "ui_about_timelimit",
										  "ui_about_fraglimit",
										  "ui_about_capturelimit",
										  "ui_about_duellimit",
										  "ui_about_botminplayers",
										  "version",
										  NULL };
	for ( int i = 0; fields[ i ]; ++i ) {
		if ( idStr::Icmp( item.GetString( "cvar" ), fields[ i ] ) ) {
			continue;
		}
		slot = va( "about%d", i );
		page.Set( slot + "_cvar", fields[ i ] );
		page.SetInt( slot + "_maxpaintchars", item.GetInt( "maxpaintchars" ) );
		page.SetInt( slot + "_showcvar", item.GetInt( "showcvar" ) );
		page.SetInt( slot + "_hidecvar", item.GetInt( "hidecvar" ) );
		return true;
	}
	return false;
}

static bool AboutGameTypes( idLexer &lexer, const idStr &title, idDict &page, idStrList &labels ) {
	if ( !lexer.CheckTokenString( "{" ) ) {
		return false;
	}
	// Academy skips type 5, while Outcast repeats FFA for type 4.
	// The displayed name and the visibility masks use the authored values.
	for ( int i = 0; i < 9; ++i ) {
		idToken label, value;
		if ( !lexer.ReadToken( &label ) || !label.StripLeadingOnce( "@" ) || !lexer.ReadToken( &value ) ||
			 value.Length( ) != 1 || !idStr::CharIsNumeric( value[ 0 ] ) ) {
			return false;
		}
		const idStr key = va( "about_type%s_text", value.c_str( ) );
		if ( page.FindKey( key ) ) {
			return false;
		}
		const int index = ControlsLabelBase( title ) + controlsBankSize * CONTROL_ABOUT + labels.AddUnique( label );
		page.Set( key, va( "#str_%d", index ) );
	}
	return lexer.CheckTokenString( "}" );
}

static bool CallVoteSlot( const idStr &name, const idDict &item, const idDict &page, idStr &slot, bool &button ) {
	static const char *const tabs[] = { "misc", "gametype", "changemap", "kick" };
	for ( int i = 0; i < 4; ++i ) {
		const idStr tab = tabs[ i ];
		button			= !name.Icmp( tab + "_glow" );
		if ( button || !name.Icmp( tab + "button" ) ) {
			slot = va( "callvote%d", i );
			return true;
		}
	}
	if ( !name.Icmp( "background_pic" ) ) {
		slot   = "callvote";
		button = true;
	} else if ( !name.Icmp( "setup_background2" ) ) {
		slot = "callvote_panel";
	} else if ( !name.Icmp( "doneButton" ) ) {
		slot   = "callvote8";
		button = true;
	} else if ( !name.Icmp( "playerconfigtitle" ) ) {
		slot = "callvote15";
	} else if ( !name.Icmp( "misc" ) ) {
		// All three general actions use the same name and differ by itemDef order.
		for ( int i = 4; i <= 6; ++i ) {
			slot = va( "callvote%d", i );
			if ( !page.FindKey( slot + "_rect" ) ) {
				return true;
			}
		}
		return false;
	} else if ( !name.Icmp( "type" ) ) {
		slot = item.FindKey( "ownerdraw" ) ? "callvote7" : "callvote8";
	} else if ( !name.Icmp( "map" ) || !name.Icmp( "maplist" ) ) {
		slot = item.FindKey( "ownerdraw" ) ? "callvote9" : item.FindKey( "feeder" ) ? "callvote10" : "callvote11";
	} else if ( !name.Icmp( "kick" ) ) {
		slot = item.FindKey( "feeder" ) ? "callvote13" : item.FindKey( "type" ) ? "callvote14" : "callvote12";
	}
	return true;
}

static void StorageSlot( const idStr &name, const idDict &item, const idDict &page, bool save, idStr &slot,
						 bool &button ) {
	const idStr prefix = save ? "save" : "load";
	const idStr game   = prefix + "game";
	if ( !name.Icmp( game + "_title" ) ) {
		slot = prefix + "0";
	} else if ( !name.Icmp( game + "desc" ) ) {
		slot = prefix + "1";
	} else if ( !name.Icmp( game + "list" ) ) {
		slot = prefix + "2";
	} else if ( !name.Icmp( game + "pic" ) ) {
		slot = prefix + "3";
	} else if ( !name.Icmp( "savegame_desc" ) ) {
		slot = prefix + "7";
	} else {
		// The Save action and top navigation tab share a name. Only the
		// action uses the same localized label as the page title.
		const char *const actions[] = { save ? "savegamebutton" : "loadgameaction", "deletegamebutton",
										"resumeautobutton", NULL, "backbutton" };
		const char *const glows[]	= { save ? "savegameaction_glow" : "loadgameaction_glow", "deletegameaction_glow",
										"resumegameaction_glow", NULL, "backbutton_glow" };
		for ( int i = 0; i < 5; ++i ) {
			if ( !actions[ i ] ) {
				continue;
			}
			button = !name.Icmp( glows[ i ] );
			if ( !button && name.Icmp( actions[ i ] ) ) {
				continue;
			}
			if ( !button && save && !i && !page.FindKey( "save0_text" ) ) {
				return;
			}
			// Academy's mission-failure Back targets a different menu with
			// the same artwork, geometry and caption.
			if ( !button && !save && i == 4 && item.GetInt( "showcvar" ) ) {
				return;
			}
			slot = prefix + va( "%d", i + 4 );
			return;
		}
	}
}

static bool StorageColumns( idLexer &lexer, idDict &item ) {
	if ( !lexer.CheckTokenString( "2" ) ) {
		return false;
	}
	item.SetInt( "columns", 2 );
	for ( int i = 0; i < 2; ++i ) {
		idStr triplet;
		for ( int j = 0; j < 3; ++j ) {
			idToken number;
			if ( !lexer.ReadToken( &number ) || !number.IsNumeric( ) ) {
				return false;
			}
			if ( j ) {
				triplet += " ";
			}
			triplet += number;
		}
		item.Set( va( "column%d", i ), triplet );
	}
	return true;
}

#include "Q3Setup.inl"

static bool ControlsItem( const idStr &title, const idDict &item, idDict &page, idStrList *labels,
						  controlsBank_t section, bool multiplayer ) {
	const idStr	   name	 = item.GetString( "name" );
	const idStr	   group = item.GetString( "group" );
	controlsBank_t bank	 = CONTROL_MOVEMENT;
	idStr		   slot;
	bool		   button = false;
	if ( section == CONTROL_MOVEMENT && ( !group.Icmp( "highlights" ) || name.Find( "controlbutton", false ) >= 0 ) &&
		 ( !name.Icmpn( "highlight", 9 ) || !name.Right( 5 ).Icmp( "_glow" ) ) ) {
		// MouseEnter names a separate strip. It can start to the left of the
		// input rectangle and does not have to follow the binding row order.
		const float border = page.GetInt( "border" ) ? page.GetFloat( "bordersize", "1" ) : 0;
		page.SetVec4( "rollover_" + name, MenuScreenRect( page.GetVec4( "rect" ), item.GetVec4( "rect" ), border, 0 ) );
		return true;
	}
	if ( section == CONTROL_MOVEMENT && !multiplayer ) {
		// The sidebar retains its pause geometry, but each destination page
		// supplies its own actions, including Academy's saber shutdown on Exit.
		idStr pause;
		bool  backing;
		PauseSlot( name, false, pause, backing );
		if ( !pause.IsEmpty( ) && !backing ) {
			page.SetInt( "controls_" + pause + "_order", item.GetInt( "order" ) );
			if ( item.FindKey( "actionSound" ) ) {
				page.Set( "controls_" + pause + "_sound", item.GetString( "actionSound" ) );
			}
		}
	}
	if ( section != CONTROL_MOVEMENT ) {
		if ( section == CONTROL_SETUP ) {
			if ( !SetupSlot( title, item, page, labels, slot, button ) ) {
				return false;
			}
			if ( slot.IsEmpty( ) && !multiplayer && item.FindKey( "defer" ) ) {
				idStr pause;
				PauseSlot( name, false, pause, button );
				if ( !pause.IsEmpty( ) && !button ) {
					SetupActionFields( item, page, "setup_" + pause );
					if ( item.FindKey( "actionSound" ) ) {
						page.Set( "setup_" + pause + "_sound", item.GetString( "actionSound" ) );
					}
				}
			}
		} else if ( section == CONTROL_VIDWARN ) {
			VideoWarningSlot( name, slot, button );
		} else if ( section == CONTROL_DRIVER ) {
			DriverSlot( name, slot, button );
			if ( slot == "driver_info" && idStr::Icmp( item.GetString( "ownerdraw" ), "UI_GLINFO" ) &&
				 item.GetInt( "ownerdraw" ) != 249 ) {
				return false;
			}
		} else if ( section == CONTROL_SAVE || section == CONTROL_LOAD ) {
			StorageSlot( name, item, page, section == CONTROL_SAVE, slot, button );
		} else if ( section == CONTROL_CALLVOTE ) {
			if ( !CallVoteSlot( name, item, page, slot, button ) ) {
				return false;
			}
		} else if ( section == CONTROL_JOIN ) {
			// Every actionable item has the same name. Preserve declaration order,
			// including mutually exclusive roles that light the same named strip.
			button = name.Icmp( "team" ) != 0;
			if ( !button ) {
				const int row = page.GetInt( "join_count" );
				slot		  = va( "join%d", row );
				page.SetInt( "join_count", row + 1 );
				page.SetInt( slot + "_showcvar", item.GetInt( "showcvar" ) );
				page.SetInt( slot + "_hidecvar", item.GetInt( "hidecvar" ) );
				page.Set( slot + "_command", item.GetString( "command" ) );
				page.SetInt( slot + "_strip", item.GetInt( "strip", "-1" ) );
			} else if ( !name.Icmp( "background_pic" ) ) {
				slot = "join";
			} else if ( !name.Icmpn( "button", 6 ) ) {
				slot = va( "join%d", atoi( name.c_str( ) + 6 ) - 1 );
			}
		} else if ( ( section == CONTROL_ABOUT || section == CONTROL_VOTE ) && !name.Icmp( "background_pic" ) ) {
			// Academy's About backing is larger than its menu horizontally.
			slot   = section == CONTROL_ABOUT ? "about" : "vote";
			button = true;
		} else if ( section == CONTROL_ABOUT ) {
			if ( !name.Icmp( "about" ) && !AboutSlot( item, page, slot ) ) {
				return false;
			}
		} else if ( section == CONTROL_VOTE ) {
			button = !name.Icmp( "button1" ) || !name.Icmp( "button2" );
			if ( !name.Icmp( "yes" ) || !name.Icmp( "button1" ) ) {
				slot = "vote0";
			} else if ( !name.Icmp( "no" ) || !name.Icmp( "button2" ) ) {
				slot = "vote1";
			}
		} else if ( section == CONTROL_QUIT ) {
			QuitSlot( name, page, multiplayer, slot, button );
		} else {
			PauseSlot( name, multiplayer, slot, button );
		}
		if ( slot.IsEmpty( ) ) {
			return true;
		}
		bank = section == CONTROL_JOIN && title == "jk3" && !idStr::Icmpn( item.GetString( "text" ), "@MP_INGAME_", 11 )
				   ? CONTROL_JOIN_ROLE
				   : section;
		if ( section == CONTROL_SETUP && SetupRow( item ) >= 35 ) {
			bank = SetupRow( item ) >= 63 ? CONTROL_MODS : CONTROL_OPTIONS;
		}
	} else if ( !name.Icmp( "playerconfigtitle" ) || !name.Icmp( "control_title" ) ) {
		slot = "heading";
	} else if ( !name.Icmp( "backbutton" ) ) {
		slot = "back";
	} else if ( !name.Icmp( "resume" ) ) {
		slot = "resume";
	} else if ( !name.Icmp( "keyBindStatus" ) ) {
		slot = "status";
	} else if ( !name.Icmp( "mousejoystickcontrolbutton" ) ) {
		bank = CONTROL_PREFERENCES;
		slot = "joy";
	} else if ( !group.Icmp( "joycontrols" ) ||
				( !group.Icmp( "othercontrols" ) && idStr::Icmp( item.GetString( "type" ), "ITEM_TYPE_BIND" ) ) ) {
		bank = CONTROL_PREFERENCES;
		if ( !ControlsPreference( title, item, page, labels[ bank ], !group.Icmp( "joycontrols" ), slot ) ) {
			return false;
		}
	} else {
		for ( const controlsGroup_t &entry : controlsGroups ) {
			if ( !name.Icmp( entry.button ) ) {
				slot = entry.tab;
			} else if ( !group.Icmp( entry.group ) && !idStr::Icmp( item.GetString( "type" ), "ITEM_TYPE_BIND" ) ) {
				const char *command = item.GetString( "cvar" );
				const int	row		= page.GetInt( entry.count );
				if ( row >= 15 || !ControlsCommand( command, entry.group ) || !item.FindKey( "desctext" ) ) {
					return false;
				}
				slot = va( "%s%d", entry.prefix, row );
				page.SetInt( entry.count, row + 1 );
				page.Set( slot + "_command", command );
			} else {
				continue;
			}
			bank = entry.bank;
			break;
		}
		if ( slot.IsEmpty( ) ) {
			return true;
		}
	}
	if ( section == CONTROL_MOVEMENT ) {
		page.SetInt( slot + "_order", item.GetInt( "order" ) );
		if ( item.FindKey( "glow" ) ) {
			page.SetVec4( slot + "_glow", item.GetVec4( "glow" ) );
		} else if ( item.FindKey( "strip" ) ) {
			page.Set( slot + "_strip", item.GetString( "strip" ) );
		}
	}
	if ( !button && ( section == CONTROL_SETUP || section == CONTROL_VIDWARN ) ) {
		SetupActionFields( item, page, slot );
	}
	if ( !button && item.FindKey( "actionSound" ) ) {
		page.Set( slot + "_sound", item.GetString( "actionSound" ) );
	}
	const bool	background = slot == "about" || slot == "vote" || slot == "join" || slot == "callvote" ||
							 slot == "driver" || slot == "vidwarn";
	const idStr rect = slot + ( !button ? "_rect" : background ? "_background" : "_button" );
	if ( !page.FindKey( "rect" ) || !item.FindKey( "rect" ) || page.FindKey( rect ) ) {
		return false;
	}
	const float parentBorder = page.GetInt( "border" ) ? page.GetFloat( "bordersize", "1" ) : 0;
	const float itemBorder	 = item.GetInt( "border" ) ? item.GetFloat( "bordersize", "1" ) : 0;
	page.SetVec4( rect, MenuScreenRect( page.GetVec4( "rect" ), item.GetVec4( "rect" ), parentBorder, itemBorder ) );
	if ( button ) {
		return true;
	}
	if ( section == CONTROL_CALLVOTE || section == CONTROL_SAVE || section == CONTROL_LOAD ) {
		const char *fields[] = { "elementwidth", "elementheight", "elementtype", "feeder",	 "ownerdraw",
								 "columns",		 "column0",		  "column1",	 "maxchars", "cvar",
								 "flag",		 "cvartest",	  "enablecvar",	 "border",	 "bordercolor",
								 "backcolor",	 "outlinecolor",  "style" };
		for ( const char *field : fields ) {
			if ( item.FindKey( field ) ) {
				page.Set( slot + "_" + field, item.GetString( field ) );
			}
		}
		if ( slot == "callvote_panel" ) {
			page.Set( slot, page.GetString( rect ) );
			return true;
		}
	}
	if ( section != CONTROL_MOVEMENT ) {
		page.SetInt( slot + "_textstyle", item.GetInt( "textstyle" ) );
	}
	const char *layout[] = { "font", "textscale", "textalign", "textalignx", "textaligny", "forecolor" };
	for ( const char *key : layout ) {
		page.Set( slot + "_" + key, item.GetString( key, "0" ) );
	}
	if ( slot == "setup64" || slot == "driver_info" || slot == "status" || slot == "save2" || slot == "save3" ||
		 slot == "load2" || slot == "load3" ) {
		return true;
	}
	for ( int i = 0; i < 2; ++i ) {
		idStr token = item.GetString( i ? "desctext" : "text" );
		if ( token.IsEmpty( ) && ( i || slot == "callvote10" || slot == "callvote13" ) ) {
			continue;
		}
		if ( !token.StripLeadingOnce( "@" ) ) {
			return false;
		}
		const int index = controlsBankSize * bank + labels[ bank ].AddUnique( token );
		page.Set( slot + ( i ? "_desc" : "_text" ), va( "#str_%d", ControlsLabelBase( title ) + index ) );
	}
	return true;
}

static bool ControlsPage( assetSet_t &assets, const idStr &title, const char *source, idDict &page, idStrList *labels,
						  bool multiplayer, controlsBank_t section ) {
	assetReference_t ref;
	idList<byte>	 bytes;
	if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 128 * 1024 ) ) {
		return false;
	}
	bytes.Append( 0 );
	idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source ) ) {
		return false;
	}
	idToken token;
	while ( lexer.ReadToken( &token ) && token.Icmp( "menuDef" ) ) {
	}
	if ( !lexer.CheckTokenString( "{" ) ) {
		return false;
	}
	int		   depth  = 1;
	bool	   inItem = false;
	idStr	   soundEvent;
	bool	   mouseEnter = false;
	int		   order	  = 0;
	idDict	   item;
	while ( depth && lexer.ReadToken( &token ) ) {
		token.ToLower( );
		if ( token == "{" ) {
			++depth;
			continue;
		}
		if ( token == "}" ) {
			if ( depth == ( inItem ? 3 : 2 ) ) {
				soundEvent.Clear( );
				mouseEnter = false;
			}
			if ( depth == 2 && inItem ) {
				if ( !ControlsItem( title, item, page, labels, section, multiplayer ) ) {
					common->Warning( "jkxQ3Convert: invalid controls item in %s at line %d", source,
									 lexer.GetLineNum( ) );
					return false;
				}
				inItem = false;
			}
			--depth;
			continue;
		}
		if ( depth == 1 && ( section == CONTROL_SETUP || section == CONTROL_MOVEMENT ) &&
			 ( token == "outofboundsclick" || token == "popup" ) ) {
			page.SetBool( token, true );
			continue;
		}
		if ( section == CONTROL_VIDWARN && depth == 1 && token == "fullscreen" ) {
			idToken value;
			if ( !lexer.ReadToken( &value ) ) {
				return false;
			}
			page.SetBool( "fullscreen", value == "1" );
			continue;
		}
		if ( depth == 1 && token == "itemdef" ) {
			if ( section == CONTROL_VIDWARN && page.GetBool( "fullscreen" ) ) {
				page.Set( "rect", "0 0 640 480" );
			}
			if ( !lexer.CheckTokenString( "{" ) ) {
				return false;
			}
			item.Clear( );
			item.SetInt( "order", order++ );
			inItem = true;
			++depth;
			continue;
		}
		if ( ( section == CONTROL_SETUP || section == CONTROL_VIDWARN ) && !soundEvent.IsEmpty( ) &&
			 depth == ( inItem ? 3 : 2 ) &&
			 !SetupAction( lexer, token, inItem ? item : page, inItem ? idStr( "" ) : soundEvent + "_",
						   section == CONTROL_VIDWARN ) ) {
			return false;
		}
		// Retain the cue on its owning event. A play inside a hidden
		// focus or rollover script is not a button activation.
		if ( inItem && depth == 2 && token == "action" ) {
			soundEvent = "actionSound";
		} else if ( section == CONTROL_SETUP && depth == 1 && token == "onopen" ) {
			soundEvent = token;
		} else if ( depth == 1 && ( token == "onesc" || token == "onclose" ) ) {
			soundEvent = token;
			if ( section == CONTROL_MOVEMENT ) {
				soundEvent = "controls_" + soundEvent;
			}
		} else if ( !soundEvent.IsEmpty( ) && token == "play" && depth == ( inItem ? 3 : 2 ) ) {
			idToken file;
			if ( !lexer.ReadToken( &file ) ) {
				return false;
			}
			idStr cue = file;
			cue.StripTrailing( ';' );
			cue.StripFileExtension( );
			cue.ToLower( );
			if ( cue.StripLeadingOnce( "sound/interface/" ) ) {
				const idStr shader =
					cue == "sub_select" ? title + "/hud_select" : "sound/" + title + "/interface/" + cue;
				( inItem ? item : page ).Set( soundEvent, shader );
			} else if ( cue == "sound/weapons/saber/saberoff" ) {
				( inItem ? item : page ).Set( soundEvent, "sound/" + title + "/weapons/saber/saberoff" );
			}
			continue;
		}
		if ( section == CONTROL_JOIN && depth == 3 && inItem && token == "exec" ) {
			idToken command;
			if ( !lexer.ReadToken( &command ) || command.Icmpn( "cmd ", 4 ) ) {
				return false;
			}
			item.Set( "command", command.c_str( ) + 4 );
			continue;
		}
		if ( ( section == CONTROL_SETUP || section == CONTROL_MOVEMENT || section == CONTROL_JOIN ) && inItem &&
			 depth == 2 && token == "mouseenter" ) {
			mouseEnter = true;
		}
		if ( mouseEnter && depth == 3 && token == "show" ) {
			idToken target;
			if ( !lexer.ReadToken( &target ) ) {
				return false;
			}
			target.ToLower( );
			if ( section == CONTROL_JOIN && !target.Cmpn( "button", 6 ) ) {
				item.SetInt( "strip", atoi( target.c_str( ) + 6 ) - 1 );
			}
			if ( ( !target.Cmpn( "highlight", 9 ) && idStr::IsNumeric( target.c_str( ) + 9 ) ) ||
				 ( section == CONTROL_MOVEMENT && target.Find( "controlbutton", false ) >= 0 &&
				   target.Right( 5 ) == "_glow" ) ) {
				item.Set( "strip", target );
			}
			continue;
		}
		if ( ( section == CONTROL_SETUP || ( section == CONTROL_MOVEMENT && mouseEnter ) ) && depth == 3 && inItem &&
			 token == "setitemrect" && !SetupGlow( lexer, item ) ) {
			return false;
		}
		if ( depth > 2 || ( depth == 2 && !inItem ) ) {
			continue;
		}
		if ( section == CONTROL_DRIVER && depth == 2 && token != "name" ) {
			// MP's Video 2 launcher belongs to the front end, not the pause
			// overlay. Do not import its unrelated cvars or choice lists.
			idStr slot;
			bool  button;
			DriverSlot( item.GetString( "name" ), slot, button );
			if ( slot.IsEmpty( ) ) {
				continue;
			}
		}
		const bool storage = section == CONTROL_SAVE || section == CONTROL_LOAD;
		if ( depth == 2 && storage && token == "columns" ) {
			if ( !StorageColumns( lexer, item ) ) {
				return false;
			}
		} else if ( depth == 2 && token == "cvarfloat" ) {
			const char *fields[] = { "cvar", "default", "min", "max" };
			for ( int i = 0; i < 4; ++i ) {
				idToken value;
				if ( !lexer.ReadToken( &value ) || ( i && !value.IsNumeric( ) ) ) {
					return false;
				}
				item.Set( fields[ i ], value );
			}
		} else if ( depth == 2 && section == CONTROL_SETUP && ( token == "cvarfloatlist" || token == "cvarstrlist" ) ) {
			if ( !SetupChoices( lexer, item, token == "cvarstrlist" ) ) {
				return false;
			}
		} else if ( depth == 2 && section == CONTROL_ABOUT && token == "cvarfloatlist" ) {
			if ( !AboutGameTypes( lexer, title, page, labels[ CONTROL_ABOUT ] ) ) {
				return false;
			}
		} else if ( depth == 2 && token == "cvarfloatlist" ) {
			if ( !lexer.CheckTokenString( "{" ) ) {
				return false;
			}
			for ( int i = 0; i < 3; ++i ) {
				idToken choice;
				if ( !lexer.ReadToken( &choice ) || !lexer.CheckTokenString( va( "%d", i ) ) ) {
					return false;
				}
				item.Set( va( "choice%d", i ), choice );
			}
			if ( !lexer.CheckTokenString( "}" ) ) {
				return false;
			}
		} else if ( depth == 2 && section == CONTROL_SETUP &&
					( token == "text2" || token == "text2alignx" || token == "text2aligny" ) ) {
			idToken value;
			if ( !lexer.ReadToken( &value ) || ( token != "text2" && !value.IsNumeric( ) ) ) {
				return false;
			}
			item.Set( token, value );
		} else if ( depth == 2 && ( token == "name" || token == "group" || token == "type" || token == "cvar" ||
									token == "text" || token == "desctext" ) ) {
			idToken value;
			if ( !lexer.ReadToken( &value ) ) {
				return false;
			}
			item.Set( token, value );
		} else if ( token == "rect" || token == "border" || token == "bordersize" ||
					( depth == 2 && section == CONTROL_DRIVER && token == "ownerdraw" ) ||
					( depth == 2 && section == CONTROL_SETUP &&
					  ( token == "cvartest" || token == "showcvar" || token == "hidecvar" || token == "disablecvar" ||
						token == "enablecvar" ) ) ||
					( depth == 2 && storage &&
					  ( token == "maxchars" || token == "flag" || token == "cvartest" || token == "enablecvar" ||
						token == "showcvar" ) ) ||
					( depth == 2 && ( section == CONTROL_CALLVOTE || storage || section == CONTROL_SETUP ) &&
					  ( token == "elementwidth" || token == "elementheight" || token == "elementtype" ||
						token == "feeder" || token == "ownerdraw" || token == "bordercolor" || token == "backcolor" ||
						token == "outlinecolor" || token == "style" ) ) ||
					( depth == 2 && ( section == CONTROL_ABOUT || section == CONTROL_JOIN ) &&
					  ( token == "maxpaintchars" || token == "showcvar" || token == "hidecvar" ) ) ||
					( depth == 1 && ( token == "descx" || token == "descy" || token == "descscale" ||
									  token == "desccolor" || token == "descalignment" || token == "focuscolor" ) ) ||
					( depth == 2 && ( token == "font" || token == "textscale" || token == "textalign" ||
									  ( section != CONTROL_MOVEMENT && token == "textstyle" ) ||
									  token == "textalignx" || token == "textaligny" || token == "forecolor" ) ) ) {
			if ( !PlayerSetupFieldMP( lexer, title, token, depth == 1 ? page : item, labels[ CONTROL_MOVEMENT ] ) ) {
				common->Warning( "jkxQ3Convert: invalid controls layout in %s at line %d", source,
								 lexer.GetLineNum( ) );
				return false;
			}
		}
	}
	if ( section == CONTROL_VIDWARN ) {
		return !depth && !lexer.HadError( ) && page.FindKey( "vidwarn_background" ) &&
			   page.FindKey( "vidwarn_title_text" ) && page.FindKey( "vidwarn_text1_text" ) &&
			   page.FindKey( "vidwarn_text2_text" ) && page.FindKey( "vidwarn_yes_button" ) &&
			   page.FindKey( "vidwarn_no_button" ) && page.FindKey( "vidwarn_yes_apply" ) &&
			   page.FindKey( "vidwarn_yes_text" ) && page.FindKey( "vidwarn_no_text" ) &&
			   ( page.GetBool( "vidwarn_no_runDeferred" ) || page.GetBool( "vidwarn_no_reset" ) );
	}
	if ( section == CONTROL_DRIVER ) {
		const bool launcher = page.FindKey( "driver_open_text" ) && page.FindKey( "driver_open_button" );
		const bool popup	= page.FindKey( "driver_background" ) && page.FindKey( "driver_done_text" ) &&
							  page.FindKey( "driver_done_button" ) && page.FindKey( "driver_info_rect" );
		return !depth && !lexer.HadError( ) && ( launcher || popup );
	}
	if ( section == CONTROL_SETUP ) {
		return !depth && !lexer.HadError( ) && SetupComplete( title, source, page, multiplayer );
	}
	if ( section == CONTROL_SAVE || section == CONTROL_LOAD ) {
		const bool	save	= section == CONTROL_SAVE;
		const bool	academy = title == "jk3";
		const idStr prefix	= save ? "save" : "load";
		const int	count	= academy ? 9 : save ? 6 : 7;
		for ( int i = 0; i < count; ++i ) {
			if ( ( i == 1 && academy && !save ) || ( i == 6 && save ) || ( i == 7 && !save ) ) {
				continue;
			}
			const idStr slot = prefix + va( "%d", i );
			if ( !page.FindKey( slot + "_rect" ) || ( i >= 4 && i != 7 && !page.FindKey( slot + "_button" ) ) ) {
				common->Warning( "jkxQ3Convert: missing item %d in %s", i, source );
				return false;
			}
		}
		page.SetInt( prefix + "_count", count );
		return !depth && !lexer.HadError( ) && page.GetInt( prefix + "2_columns" ) == 2 &&
			   page.GetInt( prefix + "2_elementheight" ) > 0 &&
			   !idStr::Icmp( page.GetString( prefix + "2_feeder" ), "FEEDER_SAVEGAMES" ) &&
			   page.GetInt( prefix + "3_ownerdraw" ) == 236;
	}
	if ( section == CONTROL_CALLVOTE ) {
		// All three OK actions display the same doneButton highlight.
		page.Set( "callvote11_button", page.GetString( "callvote8_button" ) );
		page.Set( "callvote14_button", page.GetString( "callvote8_button" ) );
		for ( int i = 0; i < 16; ++i ) {
			const idStr slot   = va( "callvote%d", i );
			const bool	list   = i == 10 || i == 13;
			const bool	button = i < 4 || i == 8 || i == 11 || i == 14;
			if ( !page.FindKey( slot + "_rect" ) || ( !list && !page.FindKey( slot + "_text" ) ) ||
				 ( button && !*page.GetString( slot + "_button" ) ) ||
				 ( list && ( page.GetInt( slot + "_elementheight" ) <= 0 ||
							 idStr::Icmp( page.GetString( slot + "_feeder" ),
										  i == 10 ? "FEEDER_ALLMAPS" : "FEEDER_PLAYER_LIST" ) ) ) ) {
				common->Warning( "jkxQ3Convert: missing call vote item %d in %s", i, source );
				return false;
			}
		}
		page.SetInt( "callvote_count", 16 );
		return !depth && !lexer.HadError( ) && page.FindKey( "callvote_background" );
	}
	if ( section == CONTROL_JOIN ) {
		const int count = title == "jk3" ? 8 : 6;
		for ( int i = 0; i < count; ++i ) {
			const idStr slot  = va( "join%d", i );
			const int	strip = page.GetInt( slot + "_strip", "-1" );
			if ( strip < 0 || strip > 3 || !page.FindKey( va( "join%d_button", strip ) ) ||
				 !page.FindKey( slot + "_text" ) || !*page.GetString( slot + "_command" ) ||
				 !page.FindKey( slot + "_sound" ) ) {
				return false;
			}
		}
		return !depth && !lexer.HadError( ) && page.GetInt( "join_count" ) == count &&
			   page.FindKey( "join_background" );
	}
	if ( section == CONTROL_ABOUT || section == CONTROL_VOTE ) {
		const bool	about  = section == CONTROL_ABOUT;
		const idStr prefix = about ? "about" : "vote";
		const int	count  = about ? 11 : 2;
		for ( int i = 0; i < count; ++i ) {
			const idStr slot = va( "%s%d", prefix.c_str( ), i );
			if ( !page.FindKey( slot + "_text" ) || ( !about && !page.FindKey( slot + "_button" ) ) ) {
				common->Warning( "jkxQ3Convert: missing item %d in %s", i, source );
				return false;
			}
		}
		page.SetInt( prefix + "_count", count );
		return !depth && !lexer.HadError( ) && page.FindKey( prefix + "_background" ) &&
			   ( !about || page.FindKey( "about_type0_text" ) );
	}
	if ( section == CONTROL_QUIT ) {
		const int count = multiplayer ? 12 : 9;
		for ( int i = 0; i < count; ++i ) {
			const idStr slot = va( "quit%d", i );
			if ( multiplayer && i >= 3 ) {
				page.Set( slot + "_button", page.GetString( va( "quit%d_button", i % 3 ) ) );
			}
			// SP's two static confirmation captions and title have no hover area.
			if ( !page.FindKey( slot + "_text" ) ||
				 ( ( multiplayer || i < 6 ) && !*page.GetString( slot + "_button" ) ) ) {
				common->Warning( "jkxQ3Convert: missing exit item %d in %s", i, source );
				return false;
			}
		}
		page.SetInt( "quit_count", count );
		return !depth && !lexer.HadError( );
	}
	if ( section == CONTROL_PAUSE ) {
		const int count = multiplayer ? ( title == "jk3" ? 12 : 9 ) : 6;
		if ( count == 12 ) {
			// Class shares the join button's mouse-over highlight.
			page.Set( "pause9_button", page.GetString( "pause1_button" ) );
		}
		for ( int i = 0; i < count; ++i ) {
			if ( !page.FindKey( va( "pause%d_text", i ) ) || !*page.GetString( va( "pause%d_button", i ) ) ) {
				common->Warning( "jkxQ3Convert: missing pause button %d in %s", i, source );
				return false;
			}
		}
		page.SetInt( "pause_count", count );
		return !depth && !lexer.HadError( );
	}
	const int variant = ( title == "jk3" ? 2 : 0 ) + int( multiplayer );
	// Outcast's SP patch adds the force feedback toggle between mouse and joystick.
	const int joyCount = page.GetInt( "joy_count" );
	if ( ( joyCount != 8 && !( variant == 0 && joyCount == 9 ) ) || page.GetInt( "prefs_count" ) != 2 ||
		 !page.FindKey( "joy_text" ) || !page.FindKey( "other_text" ) || !page.FindKey( "autoswitch2_text" ) ) {
		return false;
	}
	const int base = ControlsLabelBase( title ) + controlsBankSize * CONTROL_PREFERENCES;
	const int yes  = labels[ CONTROL_PREFERENCES ].AddUnique( title == "jk3" ? "MENUS_YES" : "MENUS0_YES" );
	const int no   = labels[ CONTROL_PREFERENCES ].AddUnique( title == "jk3" ? "MENUS_NO" : "MENUS0_NO" );
	page.Set( "yes_text", va( "#str_%d", base + yes ) );
	page.Set( "no_text", va( "#str_%d", base + no ) );
	for ( const controlsGroup_t &entry : controlsGroups ) {
		const int count = page.GetInt( entry.count );
		if ( count != entry.rows[ variant ] || ( count && !page.FindKey( va( "%s_text", entry.tab ) ) ) ) {
			common->Warning( "jkxQ3Convert: expected %d %s binds in %s, parsed %d", entry.rows[ variant ], entry.group,
							 source, count );
			return false;
		}
		page.SetInt( entry.count, count );
	}
	page.Set( "heading", page.GetString( "heading_text" ) );
	return !depth && !lexer.HadError( ) && page.FindKey( "heading_text" ) && page.FindKey( "status_rect" );
}

static bool ControlsOverlay( assetSet_t &assets, const idStr &title, const char *source, idDict &page,
							 idStrList *labels, bool multiplayer, controlsBank_t section ) {
	idDict overlay;
	if ( !ControlsPage( assets, title, source, overlay, labels, multiplayer, section ) ) {
		common->Warning( "jkxQ3Convert: incomplete %s overlay in %s", title.c_str( ), source );
		return false;
	}
	const idStr prefix = section == CONTROL_VIDWARN	   ? "vidwarn"
						 : section == CONTROL_DRIVER   ? "driver"
						 : section == CONTROL_SETUP	   ? "setup"
						 : section == CONTROL_SAVE	   ? "save"
						 : section == CONTROL_LOAD	   ? "load"
						 : section == CONTROL_CALLVOTE ? "callvote"
						 : section == CONTROL_PAUSE	   ? "pause"
						 : section == CONTROL_ABOUT	   ? "about"
						 : section == CONTROL_VOTE	   ? "vote"
						 : section == CONTROL_JOIN	   ? "join"
													   : "quit";
	for ( int i = 0; i < overlay.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = overlay.GetKeyVal( i );
		const idStr		 &key	= entry->GetKey( );
		page.Set( !key.Cmpn( prefix, prefix.Length( ) ) ? key : prefix + "_" + key, entry->GetValue( ) );
	}
	return true;
}

static bool DriverPages( assetSet_t &assets, const idStr &title, const idStr &arena, idDict *pages,
						 idStrList *labels ) {
	idDict front;
	if ( !ControlsOverlay( assets, title, "ui/videodriver.menu", pages[ 0 ], labels, false, CONTROL_DRIVER ) ||
		 !ControlsOverlay( assets, title, arena + "videodriver.menu", pages[ 1 ], labels, true, CONTROL_DRIVER ) ||
		 !ControlsPage( assets, title, arena + "setup.menu", front, labels, true, CONTROL_DRIVER ) ) {
		return false;
	}
	// Both SP games already supply the launch button on the in-game Video 2 page.
	for ( int i = 0; i < front.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = front.GetKeyVal( i );
		const idStr		 &key	= entry->GetKey( );
		if ( !key.Cmpn( "driver_open_", 12 ) ) {
			pages[ 1 ].Set( key, entry->GetValue( ) );
			const idStr source = idStr( "setup41_" ) + ( key.c_str( ) + 12 );
			if ( pages[ 0 ].FindKey( source ) ) {
				pages[ 0 ].Set( key, pages[ 0 ].GetString( source ) );
			}
		}
	}
	return pages[ 0 ].FindKey( "driver_open_text" ) && pages[ 1 ].FindKey( "driver_open_text" );
}

#include "Q3RulesMenu.inl"

// Outcast Item_Model_Paint uses frame zero bounds even though ui.shader
// supplies the lighting. Keep both surfaces on the same reflected material.
static bool ExportOutcastLogo( assetSet_t &assets, idDict *pages, idStr &materials ) {
	const char			 *source = "models/map_objects/bespin/jk2logo.md3";
	assetReference_t	  ref;
	idList<byte>		  bytes;
	idList<surfaceMesh_t> meshes;
	lwoSettings_t		  settings;
	if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 8u * 1024u * 1024u ) ||
		 !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), settings.geometry.limits, meshes ) || !meshes.Num( ) ) {
		return false;
	}
	const byte			*frame = bytes.Ptr( ) + ReadLittleUInt32( bytes.Ptr( ) + 92 );
	const float			 low   = ReadLittleFloat32( frame + 8 );
	const float			 high  = ReadLittleFloat32( frame + 20 );
	const idVec3		 origin( .5f * ( high - low ) / .268f,
								 .5f * ( ReadLittleFloat32( frame + 4 ) + ReadLittleFloat32( frame + 16 ) ),
								 -.5f * ( high + low ) );
	idList<const char *> shaders;
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		idStr shader = meshes[ i ].shader.name;
		shader.StripFileExtension( );
		if ( shader.Icmp( "models/map_objects/bespin/jk2logo" ) ) {
			return false;
		}
		shaders.Append( "jk2/controls/jk2logo" );
	}
	settings.materialNames	   = shaders.Ptr( );
	settings.materialNameCount = shaders.Num( );
	idFile_Memory model( "menu logo" );
	lwoReport_t	  report;
	idStr		  path = outputNamespace.Assets( "models" ) + ( source + 7 );
	path.SetFileExtension( "lwo" );
	if ( !WriteLwoStaticMeshes( meshes, model, settings, report ) ||
		 !WriteAsset( path, model.GetDataPtr( ), model.Length( ) ) ) {
		return false;
	}
	idStr		 image;
	idStrList	 owned;
	uint64_t	 work	= bspSettings_t( ).maximumReferences;
	uint64_t	 output = 8u * 1024u * 1024u;
	flybyMedia_t media	= { assets, work, output, owned, "", "", "", "" };
	const idStr	 cube	= "textures/jk2/gfx/menus/jk2logo";
	if ( !BindRetailArt( assets, owned, "models/map_objects/bespin/jk2logo.jpg", image, output ) ||
		 !ExportArenaCube( media, "q3campaign/" + cube, "gfx/menus/jk2logo" ) ) {
		return false;
	}
	materials += "jk2/controls/jk2logo\n{\nnoShadows\n{\nmap " + image + "\n}\n{\nblend add\ntexgen reflect\ncubeMap " +
				 cube + "\n}\n}\n";
	for ( int i = 0; i < 2; ++i ) {
		pages[ i ].Set( "logo_model", path );
		pages[ i ].Set( "logo_origin", origin.ToString( 6 ) );
	}
	return true;
}

static bool ExportControls( assetSet_t &assets, const idStr &title, idStr &materials ) {
	const bool	academy = title == "jk3";
	idStrList	labels[ CONTROL_BANKS ];
	idDict		pages[ 2 ];
	const char *sources[]	   = { "ui/ingamecontrols.menu",
								   academy ? "ui/jamp/ingame_controls.menu" : "ui/jk2mp/ingame_controls.menu" };
	const char *quitSources[]  = { "ui/ingamequit.menu",
								   academy ? "ui/jamp/ingame_leave.menu" : "ui/jk2mp/ingame_leave.menu" };
	const char *pauseSources[] = { "ui/ingame.menu", academy ? "ui/jamp/ingame.menu" : "ui/jk2mp/ingame.menu" };
	const char *setupSources[] = { "ui/ingamesetup.menu",
								   academy ? "ui/jamp/ingame_setup.menu" : "ui/jk2mp/ingame_setup.menu" };
	for ( int i = 0; i < 2; ++i ) {
		if ( !ControlsPage( assets, title, sources[ i ], pages[ i ], labels, i != 0, CONTROL_MOVEMENT ) ) {
			common->Warning( "jkxQ3Convert: incomplete %s controls in %s", title.c_str( ), sources[ i ] );
			return false;
		}
		if ( !ControlsOverlay( assets, title, pauseSources[ i ], pages[ i ], labels, i != 0, CONTROL_PAUSE ) ||
			 !ControlsOverlay( assets, title, quitSources[ i ], pages[ i ], labels, i != 0, CONTROL_QUIT ) ||
			 !ControlsOverlay( assets, title, setupSources[ i ], pages[ i ], labels, i != 0, CONTROL_SETUP ) ) {
			return false;
		}
	}
	if ( !ControlsOverlay( assets, title, "ui/ingamesave.menu", pages[ 0 ], labels, false, CONTROL_SAVE ) ||
		 !ControlsOverlay( assets, title, "ui/ingameload.menu", pages[ 0 ], labels, false, CONTROL_LOAD ) ) {
		return false;
	}
	const idStr arena = academy ? "ui/jamp/" : "ui/jk2mp/";
	if ( !ControlsOverlay( assets, title, arena + "ingame_about.menu", pages[ 1 ], labels, true, CONTROL_ABOUT ) ||
		 !ControlsOverlay( assets, title, arena + "ingame_join.menu", pages[ 1 ], labels, true, CONTROL_JOIN ) ||
		 !ControlsOverlay( assets, title, arena + "ingame_vote.menu", pages[ 1 ], labels, true, CONTROL_VOTE ) ||
		 !ControlsOverlay( assets, title, arena + "ingame_callvote.menu", pages[ 1 ], labels, true,
						   CONTROL_CALLVOTE ) ) {
		return false;
	}
	for ( int i = 0; i < 2; ++i ) {
		const bool	inGame = !idStr::Icmp( pages[ i ].GetString( "setup_onesc_defer" ), "ingamevideowarningMenu" );
		const idStr source =
			( i ? arena : idStr( "ui/" ) ) + ( inGame ? "ingamevid_warning.menu" : "vid_warning.menu" );
		if ( !ControlsOverlay( assets, title, source, pages[ i ], labels, i != 0, CONTROL_VIDWARN ) ) {
			return false;
		}
	}
	if ( !DriverPages( assets, title, arena, pages, labels ) ) {
		common->Warning( "jkxQ3Convert: incomplete %s video driver page", title.c_str( ) );
		return false;
	}
	idDict		rules, images;
	const char *menus[] = { "rules", "rules_games", "rules_force", "rules_weapons", "rules_items", "rules_moves" };
	for ( int i = 0; i < ( academy ? 6 : 5 ); ++i ) {
		const idStr source = arena + menus[ i ] + ".menu";
		if ( !RulesPageMP( assets, title, source, i, rules, labels, images, materials ) ) {
			common->Warning( "jkxQ3Convert: incomplete rules menu %s", source.c_str( ) );
			return false;
		}
	}
	// Keep the front-end question separate from the in-game abandon prompt.
	if ( labels[ CONTROL_QUIT ].AddUnique( academy ? "MENUS_QUIT_JEDI_KNIGHT_II" : "MENUS1_QUIT_JEDI_KNIGHT_II" ) !=
		 16 ) {
		common->Warning( "jkxQ3Convert: unexpected %s quit menu label order", title.c_str( ) );
		return false;
	}
	// Front-end item descriptions are not the pause menu's Save/Resume prompts.
	// Keep their fixed order independent of in-game binding and driver tabs.
	const char *front[] = { academy ? "MENUS_NEW" : "MENUS1_NEW",
							academy ? "MENUS_START_A_NEW_GAME" : "MENUS1_START_A_NEW_GAME",
							academy ? "MENUS_EASY_GAME_SETTINGS" : "MENUS1_EASY_GAME_SETTINGS",
							academy ? "MENUS_NORMAL_GAME_SETTINGS" : "MENUS1_NORMAL_GAME_SETTINGS",
							academy ? "MENUS_DIFFICULT_GAME_SETTINGS" : "MENUS1_DIFFICULT_GAME_SETTINGS",
							academy ? "MENUS_EXTREMELY_DIFFICULT_GAME" : "MENUS1_EXTREMELY_DIFFICULT_GAME",
							academy ? "MENUS_NEXT_DESC" : "MENUS1_START_JEDI_KNIGHT_II",
							academy ? "MENUS_SELECT_SKILL" : "MENUS2_NEW_GAME" };
	for ( const char *key : front ) {
		labels[ CONTROL_FRONT ].Append( key );
	}
	if ( academy ) {
		labels[ CONTROL_FRONT ].Append( "MENUS_BACKTOMAIN" );
		labels[ CONTROL_FRONT ].Append( "MENUS_BOTS" );
		labels[ CONTROL_FRONT ].Append( "MENUS_SELECT_BOTS" );
		labels[ CONTROL_FRONT ].Append( "MENUS_SELECT_BOTS_DESC" );
		labels[ CONTROL_FRONT ].Append( "MENUS_CLICK_FOR_HUMAN_BOTS" );
		labels[ CONTROL_FRONT ].Append( "MENUS_BEGIN_GAME" );
		labels[ CONTROL_FRONT ].Append( "MENUS_START_JEDI_KNIGHT_III" );
		labels[ CONTROL_FRONT ].Append( "MENUS_TEAM_SWITCHING" );
		labels[ CONTROL_FRONT ].Append( "MENUS_TEAM_SWITCHING_DESC" );
	}
	// Outcast keeps these under Create Server. Academy moves the two
	// switches to Advanced and has no selectable Holocron limit.
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_ALLOW_SABER_CHALLENGE" : "MENUS2_ALLOW_SABER_CHALLENGE" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_SABER_CHALLENGE_INFO" : "MENUS3_SABER_CHALLENGE_INFO" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_LIGHT_DARK_TEAMS" : "MENUS2_LIGHT_DARK_TEAMS" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_LIGHT_DARK_INFO" : "MENUS3_LIGHT_DARK_INFO" );
	if ( !academy ) {
		labels[ CONTROL_FRONT ].Append( "MENUS2_MAXIMUM_HOLOCRONS" );
		labels[ CONTROL_FRONT ].Append( "MENUS3_MAX_HOLO_INFO" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_UNLIMITED" );
	}
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_EVEN_TEAMS" : "MENUS0_EVEN_TEAMS" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_THIS_OPTION_RE_BALANCES" : "MENUS0_THIS_OPTION_RE_BALANCES" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_AUTO_MAP_CYCLE" : "MENUS3_AUTO_MAP_CYCLE" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_AUTO_MAP_CYCLE_DESC" : "MENUS3_AUTO_MAP_CYCLE_DESC" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_FORCE_MASTERY" : "MENUS0_FORCE_MASTERY" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_FORCE_MASTERY_INFO" : "MENUS3_FORCE_MASTERY_INFO" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_DISABLE_FORCE" : "MENUS2_DISABLE_FORCE" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_DISABLE_FORCE_INFO" : "MENUS3_DISABLE_FORCE_INFO" );
	if ( academy ) {
		labels[ CONTROL_FRONT ].Append( "MENUS_FORCE_POWERS_TITLE" );
		labels[ CONTROL_FRONT ].Append( "MENUS_FORCE_POWERS_TITLE_DESC" );
		labels[ CONTROL_FRONT ].Append( "MENUS_LIMITED" );
		// advancedcreateserver.menu uses the same CONTROL_FRONT bank as its opener.
		labels[ CONTROL_FRONT ].Append( "MENUS_ADVANCED" );
		labels[ CONTROL_FRONT ].Append( "MENUS_UPDATE_ADVANCED_SERVER" );
		labels[ CONTROL_FRONT ].Append( "MENUS_DONE" );
		labels[ CONTROL_FRONT ].Append( "MENUS_GO_BACK_TO_STANDARD_SETTINGS" );
		labels[ CONTROL_FRONT ].Append( "MENUS_SERVER_RULES" );
		labels[ CONTROL_FRONT ].Append( "MENUS_COMBAT_RULES" );
		labels[ CONTROL_FRONT ].Append( "MENUS_ADV_GAME_RULES" );
		labels[ CONTROL_FRONT ].Append( "MENUS_CONNECTION_RULES" );
		labels[ CONTROL_FRONT ].Append( "MENUS_FRIENDLY_FIRE" );
		labels[ CONTROL_FRONT ].Append( "MENUS_WHEN_ON_IT_MEANS_TEAMMATES" );
		labels[ CONTROL_FRONT ].Append( "MENUS_LIGHTSABER_ONLY" );
		labels[ CONTROL_FRONT ].Append( "MENUS_SABER_ONLY_INFO" );
		labels[ CONTROL_FRONT ].Append( "MENUS_SABERLOCKING" );
		labels[ CONTROL_FRONT ].Append( "MENUS_SABERLOCKING_DESC" );
		labels[ CONTROL_FRONT ].Append( "MENUS_AUTO_JOIN" );
		labels[ CONTROL_FRONT ].Append( "MENUS_SET_TO_ON_TO_HAVE_PLAYERS" );
		labels[ CONTROL_FRONT ].Append( "MENUS_ENABLE_VOTING" );
		labels[ CONTROL_FRONT ].Append( "MENUS_THIS_ALLOWS_PLAYERS_TO" );
		labels[ CONTROL_FRONT ].Append( "MENUS_DEDICATED_SERVER" );
		labels[ CONTROL_FRONT ].Append( "MENUS_A_DEDICATED_SERVER_IS" );
		labels[ CONTROL_FRONT ].Append( "MENUS_PASSWORD_1" );
		labels[ CONTROL_FRONT ].Append( "MENUS_SETS_PASSWORD_FOR_YOUR" );
		labels[ CONTROL_FRONT ].Append( "MENUS_PURE_SERVER" );
		labels[ CONTROL_FRONT ].Append( "MENUS_CLIENT_MUST_HAVE_EXACT" );
		labels[ CONTROL_FRONT ].Append( "MENUS_AUTO_DOWNLOAD" );
		labels[ CONTROL_FRONT ].Append( "MENUS_CLIENTS_CAN_DOWNLOAD" );
		labels[ CONTROL_FRONT ].Append( "MENUS_MINIMUM_PING" );
		labels[ CONTROL_FRONT ].Append( "MENUS_FASTEST_CLIENT_ALLOWED" );
		labels[ CONTROL_FRONT ].Append( "MENUS_MAXIMUM_PING" );
		labels[ CONTROL_FRONT ].Append( "MENUS_SLOWEST_CLIENT_ALLOWED" );
		labels[ CONTROL_FRONT ].Append( "MENUS_MAX_RATE" );
		labels[ CONTROL_FRONT ].Append( "MENUS_DATA_TRANSFER_RATE_TO" );
		labels[ CONTROL_FRONT ].Append( "MENUS_RECONNECT_LIMIT" );
		labels[ CONTROL_FRONT ].Append( "MENUS_MINIMUM_TIME_ALLOWED" );
	} else {
		labels[ CONTROL_FRONT ].Append( "MENUS0_FRIENDLY_FIRE" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_WHEN_ON_IT_MEANS_TEAMMATES" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_LIGHTSABER_ONLY" );
		labels[ CONTROL_FRONT ].Append( "MENUS3_SABER_ONLY_INFO" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_ENABLE_VOTING" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_THIS_ALLOWS_PLAYERS_TO" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_ADVANCED" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_UPDATE_ADVANCED_SERVER" );
		labels[ CONTROL_FRONT ].Append( "MENUS1_DONE" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_GO_BACK_TO_STANDARD_SETTINGS" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_ADVANCED_SERVER_OPTIONS" );
		labels[ CONTROL_FRONT ].Append( "MENUS3_SABERLOCKING" );
		labels[ CONTROL_FRONT ].Append( "MENUS3_SABERLOCKING_DESC" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_AUTO_JOIN" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_SET_TO_ON_TO_HAVE_PLAYERS" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_DEDICATED_SERVER" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_A_DEDICATED_SERVER_IS" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_PASSWORD_1" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_SETS_PASSWORD_FOR_YOUR" );
		labels[ CONTROL_FRONT ].Append( "MENUS1_PURE_SERVER" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_CLIENT_MUST_HAVE_EXACT" );
		labels[ CONTROL_FRONT ].Append( "MENUS1_AUTO_DOWNLOAD" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_CLIENTS_CAN_DOWNLOAD" );
		labels[ CONTROL_FRONT ].Append( "MENUS1_MINIMUM_PING" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_FASTEST_CLIENT_ALLOWED" );
		labels[ CONTROL_FRONT ].Append( "MENUS1_MAXIMUM_PING" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_SLOWEST_CLIENT_ALLOWED" );
		labels[ CONTROL_FRONT ].Append( "MENUS1_MAX_RATE" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_DATA_TRANSFER_RATE_TO" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_FRIENDLY_SABER" );
		labels[ CONTROL_FRONT ].Append( "MENUS2_IDLE_SABER_CAN_DAMAGE" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_DO_WARMUP" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_ENABLES_A_COUNTDOWN_BEFORE" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_WARMUP_TIME" );
		labels[ CONTROL_FRONT ].Append( "MENUS0_SETS_THE_AMOUNT_OF_TIME" );
	}
	// serverinfo_popmenu shares the join browser, but each game ships its
	// own button labels and focus descriptions in the campaign menu bank.
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_SERVER_INFORMATION" : "MENUS1_SERVER_INFORMATION" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_REFRESH_LIST" : "MENUS0_REFRESH_LIST" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_REFRESH_SERVER_LIST" : "MENUS0_REFRESH_SERVER_LIST" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_DONE_CAPS" : "MENUS3_DONE_CAPS" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_DONE_DESC" : "MENUS3_DONE_DESC" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_PASSWORD" : "MENUS0_PASSWORD" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_ENTER_PASSWORD" : "MENUS1_ENTER_PASSWORD" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_INPUT_PASSWORD_1" : "MENUS1_INPUT_PASSWORD_1" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_FINISHED_INPUTTING_INFO" : "MENUS1_FINISHED_INPUTTING_INFO" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_NEW_FAVORITE" : "MENUS0_NEW_FAVORITE" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_FAVORITE_SERVER_INFO" : "MENUS1_FAVORITE_SERVER_INFO" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_ENTER_IP_ADDRESS" : "MENUS2_ENTER_IP_ADDRESS" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_INPUT_IP_ADDRESS_OF_SERVER"
											: "MENUS1_INPUT_IP_ADDRESS_OF_SERVER" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_ADD_FAVORITE" : "MENUS0_ADD_FAVORITE" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_DEL_FAVORITE" : "MENUS0_DEL_FAVORITE" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_GET_SERVER_INFO" : "MENUS0_GET_SERVER_INFO" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_FIND_PLAYER" : "MENUS0_FIND_PLAYER" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_NAME1" : "MENUS0_NAME" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_INPUT_PLAYER_NAME" : "MENUS1_INPUT_PLAYER_NAME" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_SEARCH_CAPS" : "MENUS3_SEARCH_CAPS" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_SEARCH_DESC" : "MENUS3_SEARCH_DESC" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_JOIN_CAPS" : "MENUS3_JOIN_CAPS" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_JOIN_PLAYER_DESC" : "MENUS3_JOIN_PLAYER_DESC" );
	labels[ CONTROL_FRONT ].Append( academy ? "MENUS_SERVERS_FOUNDWITH" : "MENUS3_SERVERS_FOUNDWITH" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_JOIN_A_GAME_IN_PROGRESS" : "MENUS2_JOIN_A_GAME_IN_PROGRESS" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_GET_NEW_LIST" : "MENUS0_GET_NEW_LIST" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_GAME_TYPE" : "MENUS0_GAME_TYPE" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_VIEW_EMPTY" : "MENUS0_VIEW_EMPTY" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_VIEW_FULL" : "MENUS0_VIEW_FULL" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_DATA_RATE" : "MENUS3_DATA_RATE" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_56K" : "MENUS3_56K" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_ISDN" : "MENUS3_ISDN" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_LAN/CABLE" : "MENUS3_LAN/CABLE" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_SERVER_NAME" : "MENUS0_SERVER_NAME" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_MAP_NAME_1" : "MENUS0_MAP_NAME_1" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_PLYRS" : "MENUS0_PLYRS" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_SORT_TYPE" : "MENUS0_SORT_TYPE" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_PING" : "MENUS0_PING" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_BACK" : "MENUS0_BACK" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_JOIN" : "MENUS0_JOIN" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_YES" : "MENUS0_YES" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_NO" : "MENUS0_NO" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_GET_UPDATED_SERVER_LIST" : "MENUS0_GET_UPDATED_SERVER_LIST" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_CHOOSE_SOURCE_OF_SERVERS" : "MENUS0_CHOOSE_SOURCE_OF_SERVERS" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_SET_FILTER_FOR_SPECIFIC" : "MENUS0_SET_FILTER_FOR_SPECIFIC" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_FILTER_FOR_SPECIFIC_GAME" : "MENUS0_FILTER_FOR_SPECIFIC_GAME" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_INCLUDE_EMPTY_SERVERS" : "MENUS0_INCLUDE_EMPTY_SERVERS" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_INCLUDE_FULL_SERVERS" : "MENUS0_INCLUDE_FULL_SERVERS" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_DATA_RATE_DESC" : "MENUS3_DATA_RATE_DESC" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_SORT_BY_SERVER_NAME" : "MENUS0_SORT_BY_SERVER_NAME" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_SORT_BY_MAP_NAME" : "MENUS0_SORT_BY_MAP_NAME" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_SORT_BY_NUMBER_OF_PLAYERS"
											  : "MENUS0_SORT_BY_NUMBER_OF_PLAYERS" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_SORT_BY_GAME_TYPE" : "MENUS0_SORT_BY_GAME_TYPE" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_SORT_BY_PING_TIME" : "MENUS0_SORT_BY_PING_TIME" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_INPUT_PASSWORD" : "MENUS0_INPUT_PASSWORD" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_ENTER_IP_ADDRESS_OF_FAVORITE"
											  : "MENUS0_ENTER_IP_ADDRESS_OF_FAVORITE" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_ADD_SELECTED_SERVER_TO" : "MENUS0_ADD_SELECTED_SERVER_TO" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_DELETE_SELECTED_SERVER" : "MENUS0_DELETE_SELECTED_SERVER" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_DISPLAY_SERVER_INFORMATION"
											  : "MENUS0_DISPLAY_SERVER_INFORMATION" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_SEARCH_CURRENT_SERVER" : "MENUS0_SEARCH_CURRENT_SERVER" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_BACKUP_ONE_MENU" : "MENUS0_BACKUP_ONE_MENU" );
	labels[ CONTROL_BROWSER ].Append( academy ? "MENUS_JOIN_CHOSEN_SERVER" : "MENUS0_JOIN_CHOSEN_SERVER" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_CREATE_A_NEW_MULTIPLAYER" : "MENUS2_CREATE_A_NEW_MULTIPLAYER" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_GAME_TYPE" : "MENUS0_GAME_TYPE" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_SERVER_NAME_1" : "MENUS2_SERVER_NAME_1" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_BACK" : "MENUS0_BACK" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_ADVANCED" : "MENUS0_ADVANCED" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_BEGIN" : "MENUS0_BEGIN" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_ALLOWS_YOU_TO_SELECT" : "MENUS0_ALLOWS_YOU_TO_SELECT" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_ENTER_THE_NAME_FOR_YOUR" : "MENUS0_ENTER_THE_NAME_FOR_YOUR" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_EXIT_TO_MAIN_MENU" : "MENUS0_EXIT_TO_MAIN_MENU" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_UPDATE_ADVANCED_SERVER" : "MENUS0_UPDATE_ADVANCED_SERVER" );
	labels[ CONTROL_HOST ].Append( academy ? "MENUS_START_SERVER" : "MENUS0_START_SERVER" );
	if ( academy ) {
		labels[ CONTROL_HOST ].Append( "MENUS_GENERAL_RULES" );
		labels[ CONTROL_HOST ].Append( "MENUS_ENDGAME_RULES" );
	}

	// The PC front end returns to the main menu. The in-game prompt
	// uses a different second line even though the dialog is shared.
	if ( academy ) {
		labels[ CONTROL_SETUP ].AddUnique( "MENUS_AND_RETURN_TO_THE_MAIN" );
	}
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_PLAY" : "MENUS2_PLAY" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_START_PLAYING_NOW" : "MENUS2_START_PLAYING_NOW" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_RULES" : "MENUS0_RULES" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_RULES_DESC" : "MENUS0_GAME_DESCRIPTIONS" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_CONTROLS2" : "MENUS0_CONTROLS2" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_CONFIGURE_GAME_CONTROLS" : "MENUS0_CONFIGURE_GAME_CONTROLS" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_SETUP" : "MENUS0_SETUP" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_CONFIGURE_GAME_SETTINGS" : "MENUS0_CONFIGURE_GAME_SETTINGS" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_EXIT" : "MENUS0_EXIT" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_LEAVE_JEDI_KNIGHT_II" : "MENUS0_LEAVE_JEDI_KNIGHT_II" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_START_PLAYING" : "MENUS2_START_PLAYING" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_JOIN_SERVER_CAPS" : "MENUS3_JOIN_SERVER_CAPS" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_SEARCH_FOR_SERVERS_TO" : "MENUS1_SEARCH_FOR_SERVERS_TO" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_CREATE_SERVER_CAPS" : "MENUS3_CREATE_SERVER_CAPS" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_CREATE_YOUR_OWN_SERVER" : "MENUS1_CREATE_YOUR_OWN_SERVER" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_PLAY_DEMO_CAPS" : "MENUS3_PLAY_DEMO_CAPS" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_PLAY_BACK_A_RECORDED" : "MENUS2_PLAY_BACK_A_RECORDED" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_LEAVING_JEDI_KNIGHT_2" : "MENUS2_LEAVING_JEDI_KNIGHT_2" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_QUIT_JEDI_KNIGHT_II" : "MENUS1_QUIT_JEDI_KNIGHT_II" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_NO" : "MENUS0_NO" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_DO_NOT_LEAVE_JEDI_KNIGHT" : "MENUS1_DO_NOT_LEAVE_JEDI_KNIGHT" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_YES" : "MENUS0_YES" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_JEDI_KNIGHT_II" : "MENUS1_JEDI_KNIGHT_II" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_BACK" : "MENUS0_BACK" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_DEMOS" : "MENUS2_DEMOS" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_PLAY_DEMO" : "MENUS2_PLAY_DEMO" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_BEGIN_PLAYING_THE_DEMO" : "MENUS2_BEGIN_PLAYING_THE_DEMO" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_ALLOW_DOWNLOADS" : "MENUS3_ALLOW_DOWNLOADS" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_ALLOW_DOWNLOADS_INFO" : "MENUS3_ALLOW_DOWNLOADS_INFO" );
	if ( !academy ) {
		labels[ CONTROL_PLAY ].Append( "MENUS0_PLAYER2" );
		labels[ CONTROL_PLAY ].Append( "MENUS2_CONFIGURE_PLAYER_SETTINGS" );
	}
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_MODS" : "MENUS1_MODS" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_LOAD_MOD" : "MENUS1_LOAD_MOD" );
	labels[ CONTROL_PLAY ].Append( academy ? "MENUS_LOAD_CHOSEN_MOD" : "MENUS1_LOAD_CHOSEN_MOD" );
	if ( academy ) {
		labels[ CONTROL_SOLO ].Append( "MENUS_SOLO_GAME" );
		labels[ CONTROL_SOLO ].Append( "MENUS_MAP_LISTING" );
		labels[ CONTROL_SOLO ].Append( "MENUS_NEXT" );
		labels[ CONTROL_SOLO ].Append( "MENUS_EXIT" );
		labels[ CONTROL_SOLO ].Append( "MENUS_GENERAL_RULES" );
		labels[ CONTROL_SOLO ].Append( "MENUS_ENDGAME_RULES" );
		labels[ CONTROL_SOLO ].Append( "MENUS_BOTS" );
		labels[ CONTROL_SOLO ].Append( "MENUS_SKILL" );
		labels[ CONTROL_SOLO ].Append( "MENUS_QUICKSTART_DESC" );
		labels[ CONTROL_SOLO ].Append( "MENUS_PROFILE" );
		labels[ CONTROL_SOLO ].Append( "MENUS_PROFILE_DESC" );
		labels[ CONTROL_SOLO ].Append( "MENUS_BACKTOMAIN" );
	}
	labels[ CONTROL_NOTICE ].Append( academy ? "MENUS_ERROR" : "MENUS1_ERROR" );
	for ( const char *entry : { "STARTING_UP", "CONNECTING_TO", "AWAITING_CONNECTION", "AWAITING_CHALLENGE",
								"AWAITING_GAMESTATE", "LOADING_MAPNAME" } ) {
		labels[ CONTROL_NOTICE ].Append( idStr( academy ? "MENUS_" : "MENUS3_" ) + entry );
	}
	const int join = labels[ CONTROL_MOVEMENT ].AddUnique( academy ? "MENUS_KEYBIND_OR" : "MENUS3_KEYBIND_OR" );
	idStr	  tables[ jk2ObjectiveLanguageCount ];
	for ( int bank = 0; bank < CONTROL_BANKS; ++bank ) {
		if ( ( bank == CONTROL_MODS || bank == CONTROL_RULES_MOVES || bank == CONTROL_SOLO ||
			   bank == CONTROL_JOIN_ROLE ) &&
			 !academy ) {
			continue;
		}
		if ( !ControlsLabels( assets, title, labels[ bank ], bank, tables ) ) {
			return false;
		}
	}
	for ( int lang = 0; lang < jk2ObjectiveLanguageCount; ++lang ) {
		idStr &output = tables[ lang ];
		if ( !output.IsEmpty( ) ) {
			output += "}\n";
			if ( !WriteAsset( idStr( "strings/" ) + jk2ObjectiveLanguages[ lang ].language + "_" + title +
								  "_controls.lang",
							  output.c_str( ), output.Length( ) ) ) {
				return false;
			}
		}
	}
	if ( !academy && !ExportOutcastLogo( assets, pages, materials ) ) {
		common->Warning( "jkxQ3Convert: incomplete Outcast menu logo" );
		return false;
	}
	idStr defs;
	for ( int i = 0; i < 2; ++i ) {
		pages[ i ].Set( "join_text", va( "#str_%d", ControlsLabelBase( title ) + join ) );
		pages[ i ].Set( "status_text",
						va( "#str_%d", ControlsLabelBase( title ) + labels[ CONTROL_MOVEMENT ].Num( ) ) );
		WriteSetupPageMP( defs, title + ( i ? "/hud/controls_mp" : "/hud/controls_sp" ), pages[ i ] );
	}
	WriteSetupPageMP( defs, title + "/hud/rules", rules );
	const idStr off = "sound/" + title + "/weapons/saber/saberoff";
	if ( off == pages[ 0 ].GetString( "controls_pause4_sound" ) ) {
		assetReference_t sample;
		idStr			 shaders;
		if ( !assets.Find( "sound/weapons/saber/saberoff.mp3", sample ) ||
			 !InterfaceCue( assets, sample, off, shaders ) ||
			 !WriteAsset( "sound/" + title + "_controls.sndshd", shaders.c_str( ), shaders.Length( ) ) ) {
			return false;
		}
	}
	return WriteAsset( "def/" + title + "/controls.def", defs.c_str( ), defs.Length( ) );
}
