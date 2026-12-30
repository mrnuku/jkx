// Copyright (C) 2026 JKX
static const char *ArenaSlotName( int slot ) {
	return va( slot & 1 ? "ui_blueteam%d" : "ui_redteam%d", ( slot + 1 ) / 2 );
}

static const idDict *ArenaBotRoster( bool academy ) {
	const idDeclEntityDef *roster = static_cast<const idDeclEntityDef *>(
		declManager->FindType( DECL_ENTITYDEF, academy ? "jk3mp_roster" : "jk2mp_roster", false, true ) );
	return roster ? &roster->dict : NULL;
}

// Use the selected arena's title even before a game module has a world.
// A signed one-based slot carries only direction and row, never a cvar name.
static void CheckServerNameJK3( ) {
	idStr host	  = cvarSystem->GetCVarString( "si_name" );
	bool  changed = false;
	for ( int i = 0; i < host.Length( ); ++i ) {
		if ( host[ i ] == '\\' || host[ i ] == ';' || host[ i ] == '"' ) {
			host[ i ] = '.';
			changed	  = true;
		}
	}
	if ( changed ) {
		cvarSystem->SetCVarString( "si_name", host );
	}
}

// Publish and resolve the same ordered feeder. The GUI sends a row, never a
// raw game type. Only the join filter prepends All and Solo excludes Siege.
static int ArenaModeChoices( idUserInterface *gui, bool academy, bool browser, int requested = -1 ) {
	const bool		solo	= !browser && gui->State( ).GetBool( "create.solo" );
	const char	   *prefix	= browser ? "join.jkMode" : "create.jkMode";
	const int		current = gui->State( ).GetInt( browser ? "join.arenaMode" : "create.host.mode" );
	jkx::hostMode_t mode	= browser ? jkx::hostMode_t::Automatic : jkx::hostMode_t::Free;
	int				index	= 0;
	do {
		if ( index == requested ) {
			return static_cast<int>( mode );
		}
		if ( requested < 0 ) {
			const int key =
				mode == jkx::hostMode_t::Automatic ? ( academy ? 41502 : 231299 ) : jkx::HostModeLabel( academy, mode );
			const idStr label = common->GetLanguageDict( )->GetString( va( "#str_%d", key ) );
			gui->SetStateString( va( "%s%d", prefix, index ), label );
			if ( current == static_cast<int>( mode ) ) {
				gui->SetStateInt( va( "%sIndex", prefix ), index );
			}
		}
		++index;
		mode = jkx::NextHostMode( mode, academy, solo, false );
	} while ( mode != jkx::hostMode_t::Free || ( browser && index == 1 ) );
	if ( requested < 0 ) {
		gui->SetStateInt( va( "%sCount", prefix ), index );
	}
	return -1;
}

static void PublishHostMode( idUserInterface *gui, bool academy, jkx::hostMode_t mode ) {
	gui->SetStateInt( "create.host.mode", static_cast<int>( mode ) );
	ArenaModeChoices( gui, academy, false );
	const idStr token = va( "#str_%d", jkx::HostModeLabel( academy, mode ) );
	const idStr label = common->GetLanguageDict( )->GetString( token );
	if ( !label.IsEmpty( ) && label != token ) {
		gui->SetStateString( "create.host.modeLabel", label );
	}
}

static void PublishArenaSlots( idUserInterface *gui, int change = 0, int direct = -1 ) {
	if ( idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ) {
		return;
	}
	gui->SetStateString( "create.host.modeLabel", "" );
	gui->SetStateBool( "create.draft", false );
	gui->SetStateInt( "create.botCount", 0 );
	gui->SetStateBool( "create.draft.numeric", false );
	gui->SetStateBool( "create.draft.duelChoice", false );
	gui->SetStateBool( "create.draft.quick", false );
	gui->SetStateBool( "create.draft.advanced", false );
	gui->SetStateBool( "create.draft.duel", false );
	gui->SetStateBool( "create.draft.siege", false );
	gui->SetStateBool( "create.draft.switchAvailable", false );
	const char *fieldsMP[] = { "challenge", "alignment",  "holocrons", "balance",		"rotation",	 "mastery",
							   "disable",	"dualpowers", "friendly",  "saberonly",		"saberlock", "jointeam",
							   "allowvote", "dedicated",  "password",  "pure",			"download",	 "minping",
							   "maxping",	"maxrate",	  "reconnect", "friendlysaber", "dowarmup",	 "warmuptime" };
	for ( const char *name : fieldsMP ) {
		gui->SetStateBool( va( "create.draft.%sAvailable", name ), false );
	}
	const idStr map = cvarSystem->GetCVarString( "si_map" );
	for ( int i = 0; i < fileSystem->GetNumMaps( ); ++i ) {
		const idDict *decl = fileSystem->GetMapDecl( i );
		if ( !decl || map.Icmp( decl->GetString( "path" ) ) || !decl->FindKey( "arenaOrder" ) ) {
			continue;
		}
		const bool	  academy = !idStr::Icmp( decl->GetString( "title" ), "jk3" );
		const bool	  siege	  = academy && decl->GetBool( "Siege" );
		const bool	  humans  = siege || !cvarSystem->GetCVarBool( "bot_enable" );
		const idDict *roster  = humans ? NULL : ArenaBotRoster( academy );
		const int	  count	  = roster ? roster->GetInt( "count" ) : 0;
		const int	  limit	  = cvarSystem->GetCVarInteger( "si_maxPlayers" );
		gui->SetStateBool( "create.draft", true );
		gui->SetStateString( "create.draft.art", academy ? "q4-decl/jk3/hud/player/menu_blendbox"
														 : "q4-decl/jk2/hud/player/menu_blendbox" );
		gui->SetStateBool( "create.draft.academy", academy );
		// createserver.menu uses numeric fields. The bot minimum is a fill
		// target, independent of the minimum human count needed for warmup.
		const char *fields[]		= { "maxplayers", "timelimit", "fraglimit", "capturelimit", "bots" };
		const char *outcastLabels[] = { "#str_90069612", "#str_90069613", "#str_90069614", "#str_90069615",
										"#str_90069617" };
		const char *academyLabels[] = { "#str_91209613", "#str_91209614", "#str_91209615", "#str_91209616",
										"#str_91209618" };
		bool		numeric			= !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" );
		for ( int index = 0; numeric && index < 5; ++index ) {
			const char *key	 = academy ? academyLabels[ index ] : outcastLabels[ index ];
			const idStr text = common->GetLanguageDict( )->GetString( key );
			numeric			 = !text.IsEmpty( ) && text != key;
			gui->SetStateString( va( "create.draft.%sLabel", fields[ index ] ), text );
		}
		gui->SetStateBool( "create.draft.numeric", numeric );
		if ( numeric ) {
			const int bank = academy ? 91211100 : 90071100;
			for ( int i = 0; i < ( academy ? 13 : 11 ); ++i ) {
				const idStr token = va( "#str_%d", bank + i );
				const idStr value = common->GetLanguageDict( )->GetString( token );
				gui->SetStateString( va( "create.host.label%d", i ), value == token ? "" : value.c_str( ) );
			}
		}
		// In both createserver menus a duel counts wins. The one frag
		// that ends each round is set by StartMenuServer, independently.
		// A disconnected SP session leaves si_gameType at singleplayer. Use
		// the same retained selection as the map list until createStart
		// commits the multiplayer type. Opening the page must not change it.
		const idStr type	  = cvarSystem->GetCVarString( "si_gameType" );
		const bool	retained  = type.IsEmpty( ) || !type.Icmp( "singleplayer" );
		const int	selection = gui->State( ).GetInt( "create.gametype" );
		const bool	freeMode  = retained ? selection == jkx::HostGameType( jkx::hostMode_t::Free ) : !type.Icmp( "DM" );
		const bool	teamMode =
			retained ? selection == jkx::HostGameType( jkx::hostMode_t::Team ) : !type.Icmp( "Team DM" );
		const bool captureMode =
			retained ? selection == jkx::HostGameType( jkx::hostMode_t::Capture ) : !type.Icmp( "CTF" );
		const bool duelMode = retained ? selection == jkx::HostGameType( jkx::hostMode_t::Duel ) : !type.Icmp( "Duel" );
		const char *profile = cvarSystem->GetCVarString( "g_matchProfile" );
		if ( numeric && ( !*profile || !idStr::Icmp( profile, "casual" ) ) ) {
			// ui_netGameType is the retail list index. Academy's Advanced
			// page shows the challenge switch in Team FFA too, even though
			// Cmd_EngageDuel_f refuses challenges during team games.
			const bool	ffa		  = !siege && freeMode && decl->GetBool( "DM" );
			const bool	team	  = !siege && teamMode && decl->GetBool( "DM" );
			const bool	capture	  = !siege && captureMode && decl->GetBool( "CTF" );
			const bool	duel	  = !siege && duelMode && decl->GetBool( "Duel" );
			const bool	force	  = ( ffa && !cvarSystem->GetCVarInteger( "si_jkRules" ) ) || team || capture || duel;
			const int	rules	  = cvarSystem->GetCVarInteger( "si_jkRules" );
			const bool	holocrons = !academy && ffa && rules == 1;
			// Advanced has no dependency on the optional bot roster. A partial
			// menu import leaves the existing inline host controls in place.
			const bool arena   = ffa || team || capture || duel || siege;
			const bool outcast = !academy && arena;
			// Captions and focus glows are retained geometry. Only Outcast's
			// advanced dialog needs a separate image for the frame.
			bool advanced = arena && ( academy || declManager->FindType( DECL_MATERIAL, "jk2/controls/menu_box_ingame",
																		 false, true ) );
			for ( int n = 0; advanced && n < ( academy ? 8 : 5 ); ++n ) {
				const idStr token = va( "#str_%d", ( academy ? 91210932 : 90070929 ) + n );
				const idStr text  = common->GetLanguageDict( )->GetString( token );
				advanced		  = !text.IsEmpty( ) && text != token;
				gui->SetStateString( va( "create.draft.advanced%d", n ), text );
			}
			gui->SetStateBool( "create.draft.advanced", advanced );
			const bool	visible[] = { ( ffa && !rules ) || holocrons || ( academy && team ),
									  team || capture,
									  holocrons,
									  team || capture || siege,
									  ffa || team || capture || duel || siege,
									  force,
									  force && ( gui->State( ).GetBool( "create.solo" ) || !( academy && duel ) ),
									  academy && duel,
									  ( advanced || !academy ) &&
										  ( team || capture || siege ||
											( duel && cvarSystem->GetCVarBool( "si_powerDuel" ) ) ||
											( !academy && ffa && rules == 2 ) ),
									  ( advanced && academy && !siege ) ||
										  ( !academy && ( team || capture || duel || ( ffa && rules != 2 ) ) ),
									  advanced,
									  advanced,
									  advanced || outcast,
									  advanced || outcast,
									  advanced || outcast,
									  advanced,
									  advanced,
									  advanced,
									  advanced,
									  advanced,
									  advanced && academy, // Outcast's reconnect row is authored invisible.
									  advanced && outcast,
									  outcast,
									  outcast && cvarSystem->GetCVarBool( "si_warmup" ) };
			const char *options[] = { "g_privateDuel",
									  "g_forceBasedTeams",
									  "g_maxHolocronCarry",
									  "g_teamForceBalance",
									  "g_autoMapCycle",
									  "g_maxForceRank",
									  "g_forcePowerDisable",
									  "g_forcePowerDisable",
									  "si_teamDamage",
									  duel ? "g_duelWeaponDisable" : "g_weaponDisable",
									  "g_saberLocking",
									  "g_teamAutoJoin",
									  "g_allowVote",
									  "net_serverMenuDedicated",
									  NULL,
									  "si_pure",
									  NULL,
									  "sv_minPing",
									  "sv_maxPing",
									  NULL,
									  "sv_reconnectlimit",
									  "g_friendlySaber",
									  "si_warmup",
									  "si_countDown" };
			static_assert( sizeof( visible ) / sizeof( visible[ 0 ] ) == sizeof( fieldsMP ) / sizeof( fieldsMP[ 0 ] ) );
			static_assert( sizeof( fieldsMP ) == sizeof( options ) );
			for ( int row = 0; row < int( sizeof( fieldsMP ) / sizeof( fieldsMP[ 0 ] ) ); ++row ) {
				if ( !visible[ row ] ) {
					continue;
				}
				// The front-end language banks follow each title's authored page
				// order. Zero marks an absent control, never a fallback label.
				static const int jo[] = { 908, 910, 912, 915, 917, 919, 921, 0,	  923, 925, 934, 936,
										  927, 938, 940, 942, 944, 946, 948, 950, 0,   952, 954, 956 };
				static const int ja[] = { 917, 919, 0,	 921, 923, 925, 927, 929, 940, 942, 944, 946,
										  948, 950, 952, 954, 956, 958, 960, 962, 964, 0,	0,	 0 };
				static_assert( sizeof( ja ) == sizeof( jo ) &&
							   sizeof( ja ) / sizeof( ja[ 0 ] ) == sizeof( visible ) / sizeof( visible[ 0 ] ) );
				const int	first	= academy ? 91210000 + ja[ row ] : 90070000 + jo[ row ];
				const idStr caption = va( "#str_%d", first );
				const idStr help	= va( "#str_%d", first + 1 );
				const idStr label	= common->GetLanguageDict( )->GetString( caption );
				const idStr hint	= common->GetLanguageDict( )->GetString( help );
				if ( label.IsEmpty( ) || label == caption || hint.IsEmpty( ) || hint == help ) {
					continue;
				}
				const char *key	 = options[ row ];
				const int	slot = 21 + row;
				idStr		value;
				if ( row == 17 || row == 18 || row == 20 ) {
					const idStr state	= va( "create.draft.%s", fieldsMP[ row ] );
					const int	minimum = row == 20 ? 2 : 0;
					if ( change == slot ) {
						const int request = gui->State( ).GetInt( state, "-1" );
						if ( request >= minimum && request <= 9999 ) {
							cvarSystem->SetCVarInteger( key, request );
						}
					}
					gui->SetStateInt( state, cvarSystem->GetCVarInteger( key ) );
				} else if ( row == 23 ) {
					// Outcast hides the countdown field while warmup is off.
					// Keep the native match rule's 4..3600 second limits.
					if ( change == slot ) {
						const int seconds = gui->State( ).GetInt( "create.draft.seconds" );
						if ( seconds >= 4 && seconds <= 3600 ) {
							cvarSystem->SetCVarInteger( key, seconds, CVAR_ARCHIVE );
						}
					}
					gui->SetStateInt( "create.draft.seconds", cvarSystem->GetCVarInteger( key ) );
				} else if ( row == 19 ) {
					if ( change == slot ) {
						const int rate = gui->State( ).GetInt( "create.draft.rate", "-1" );
						if ( rate > 0 && rate <= 999999 ) {
							// A manual maximum must survive the preset calculation at launch.
							cvarSystem->SetCVarInteger( "gui_configServerRate", 0 );
							cvarSystem->SetCVarInteger( "net_serverMaxClientRate", rate );
						}
					}
					gui->SetStateInt( "create.draft.rate", cvarSystem->GetCVarInteger( "net_serverMaxClientRate" ) );
				} else if ( !key ) {
					// Password and rate use native fields. Do not copy credentials
					// into a display string or synthesize missing network settings.
					value = "";
				} else if ( row == 9 ) {
					// uiScript weaponDisable fills every bit except WP_SABER.
					bool enabled = *cvarSystem->GetCVarString( key ) ? cvarSystem->GetCVarInteger( key ) != 0 : duel;
					if ( change == slot ) {
						enabled			  = !enabled;
						const int weapons = ( 1 << ( academy ? 19 : 16 ) ) - 1;
						const int saber	  = 1 << ( academy ? 3 : 2 );
						cvarSystem->SetCVarInteger( key, enabled ? weapons & ~saber : 0, CVAR_ARCHIVE );
					}
					value = common->GetLanguageDict( )->GetString( enabled ? "#str_42501" : "#str_42502" );
				} else if ( row == 12 ) {
					// AllowVoteMP also checks Q4's master switch. Keep a custom
					// OpenJK ballot mask across an off/on cycle.
					const int mask	  = *cvarSystem->GetCVarString( key ) ? cvarSystem->GetCVarInteger( key ) : -1;
					bool	  enabled = mask && cvarSystem->GetCVarBool( "si_allowVoting" );
					if ( change == slot ) {
						enabled = !enabled;
						if ( enabled && !mask ) {
							cvarSystem->SetCVarInteger( key, -1, CVAR_ARCHIVE );
						}
						cvarSystem->SetCVarBool( "si_allowVoting", enabled, CVAR_ARCHIVE );
					}
					value = common->GetLanguageDict( )->GetString( enabled ? "#str_42501" : "#str_42502" );
				} else if ( row == 2 ) {
					const idStr unlimited = common->GetLanguageDict( )->GetString( "#str_90070914" );
					if ( unlimited.IsEmpty( ) || unlimited == "#str_90070914" ) {
						continue;
					}
					int count = *cvarSystem->GetCVarString( key ) ? cvarSystem->GetCVarInteger( key ) : 3;
					if ( change == slot || change == -slot ) {
						if ( count < 0 || count > 5 ) {
							count = 0;
						}
						count = ( count + ( change < 0 ? 5 : 1 ) ) % 6;
						cvarSystem->SetCVarInteger( key, count );
					}
					value = count ? va( "%d", count ) : unlimited.c_str( );
				} else if ( row == 5 ) {
					int rank = *cvarSystem->GetCVarString( key )
								   ? idMath::ClampInt( 0, 7, cvarSystem->GetCVarInteger( key ) )
								   : 6;
					if ( change == slot || change == -slot ) {
						rank = jkx::CycleArenaMastery( rank, change < 0 );
					}
					const idStr mastery = va( "#str_%d", ( academy ? 91205154 : 90000581 ) + rank );
					value				= common->GetLanguageDict( )->GetString( mastery );
					if ( value.IsEmpty( ) || value == mastery ) {
						continue;
					}
					if ( change == slot || change == -slot ) {
						cvarSystem->SetCVarInteger( key, rank, CVAR_ARCHIVE );
					}
				} else if ( row == 6 || row == 7 ) {
					const bool choices = row == 7;
					const int  mask	   = cvarSystem->GetCVarInteger( key );
					int		   choice  = choices ? jkx::ArenaForceChoice( mask ) : int( mask != 0 );
					const bool edit	   = change == slot || change == -slot;
					if ( edit ) {
						choice = choices ? ( choice + ( change < 0 ? 2 : 1 ) ) % 3 : !choice;
					}
					// The ordinary switch asks "Disable Force". The Duel
					// multi asks the opposite question and adds Limited.
					const bool	yes	   = choices ? !choice : choice != 0;
					const char *answer = choice == 2 ? "#str_91210931" : yes ? "#str_42501" : "#str_42502";
					value			   = common->GetLanguageDict( )->GetString( answer );
					if ( choice == 2 && ( value.IsEmpty( ) || value == answer ) ) {
						continue;
					}
					if ( edit ) {
						cvarSystem->SetCVarInteger( key, jkx::ArenaForceMask( academy, duel, choice ), CVAR_ARCHIVE );
					}
				} else {
					bool enabled =
						*cvarSystem->GetCVarString( key ) ? cvarSystem->GetCVarBool( key ) : ( row == 0 || row == 10 );
					if ( change == slot ) {
						enabled = !enabled;
						cvarSystem->SetCVarBool( key, enabled, CVAR_ARCHIVE );
					}
					value = common->GetLanguageDict( )->GetString( enabled ? "#str_42501" : "#str_42502" );
				}
				gui->SetStateBool( va( "create.draft.%sAvailable", fieldsMP[ row ] ), true );
				gui->SetStateString( va( "create.draft.%sLabel", fieldsMP[ row ] ), label );
				gui->SetStateString( va( "create.draft.%sValue", fieldsMP[ row ] ), value );
				gui->SetStateString( va( "create.draft.%sHint", fieldsMP[ row ] ), hint );
			}
		}
		if ( !siege && ( !*profile || !idStr::Icmp( profile, "casual" ) ) && duelMode && decl->GetBool( "Duel" ) ) {
			const char *key	  = academy ? "#str_91209617" : "#str_90069616";
			const idStr label = common->GetLanguageDict( )->GetString( key );
			if ( !label.IsEmpty( ) && label != key ) {
				int wins = *cvarSystem->GetCVarString( "duel_fraglimit" )
							   ? cvarSystem->GetCVarInteger( "duel_fraglimit" )
							   : 10;
				if ( change == 18 ) {
					const int request = gui->State( ).GetInt( "create.draft.wins", "-1" );
					if ( request >= 0 && request <= 100 ) { // MP_PLAYER_MAXWINS
						wins = request;
						cvarSystem->SetCVarInteger( "duel_fraglimit", wins, CVAR_ARCHIVE );
					}
				}
				gui->SetStateBool( "create.draft.duel", true );
				// G_GetMapTypeBits grants both modes to every Academy Duel arena.
				// Keep Q4's game type and let the existing server rule select teams.
				if ( academy && numeric ) {
					const idStr single = common->GetLanguageDict( )->GetString( "#str_91209606" );
					const idStr power  = common->GetLanguageDict( )->GetString( "#str_91209607" );
					const idStr prompt = common->GetLanguageDict( )->GetString( "#str_91209612" );
					if ( !single.IsEmpty( ) && single != "#str_91209606" && !power.IsEmpty( ) &&
						 power != "#str_91209607" && !prompt.IsEmpty( ) && prompt != "#str_91209612" ) {
						bool paired = cvarSystem->GetCVarBool( "si_powerDuel" );
						if ( change == 20 ) {
							paired = !paired;
							cvarSystem->SetCVarBool( "si_powerDuel", paired );
							// UI_ClampMaxPlayers reserves a place for each combatant.
							const int minimum = paired ? 3 : 2;
							if ( limit < minimum ) {
								cvarSystem->SetCVarInteger( "si_maxPlayers", minimum, CVAR_ARCHIVE );
							}
						}
						gui->SetStateBool( "create.draft.duelChoice", true );
						gui->SetStateString( "create.draft.duelPrompt", prompt );
						gui->SetStateString( "create.draft.duelMode", paired ? power.c_str( ) : single.c_str( ) );
					}
				}
				gui->SetStateString( "create.draft.winLabel", label );
				gui->SetStateInt( "create.draft.wins", idMath::ClampInt( 0, 100, wins ) );
			}
		}
		if ( numeric ) {
			jkx::hostMode_t mode = jkx::hostMode_t::Free;
			if ( siege ) {
				mode = jkx::hostMode_t::Siege;
			} else if ( teamMode ) {
				mode = jkx::hostMode_t::Team;
			} else if ( duelMode ) {
				mode = academy && cvarSystem->GetCVarBool( "si_powerDuel" ) ? jkx::hostMode_t::PowerDuel
																			: jkx::hostMode_t::Duel;
			} else if ( captureMode ) {
				mode = !academy && decl->GetBool( "CTY" ) && cvarSystem->GetCVarBool( "si_jkCTY" )
						   ? jkx::hostMode_t::Ysalamiri
						   : jkx::hostMode_t::Capture;
			} else if ( !academy && freeMode ) {
				const int rules = cvarSystem->GetCVarInteger( "si_jkRules" );
				mode			= rules == 1   ? jkx::hostMode_t::Holocron
								  : rules == 2 ? jkx::hostMode_t::Master
											   : jkx::hostMode_t::Free;
			}
			PublishHostMode( gui, academy, mode );
		}
		if ( siege ) {
			gui->SetStateBool( "create.draft.siege", true );
			const idStr label = common->GetLanguageDict( )->GetString( "#str_91210915" );
			const idStr hint  = common->GetLanguageDict( )->GetString( "#str_91210916" );
			if ( !label.IsEmpty( ) && label != "#str_91210915" && !hint.IsEmpty( ) && hint != "#str_91210916" ) {
				bool swap = !*cvarSystem->GetCVarString( "g_siegeTeamSwitch" ) ||
							cvarSystem->GetCVarBool( "g_siegeTeamSwitch" );
				if ( change == 19 ) {
					swap = !swap;
					cvarSystem->SetCVarBool( "g_siegeTeamSwitch", swap, CVAR_ARCHIVE );
				}
				gui->SetStateBool( "create.draft.switchAvailable", true );
				gui->SetStateString( "create.draft.switchLabel", label );
				gui->SetStateString( "create.draft.switchValue",
									 common->GetLanguageDict( )->GetString( swap ? "#str_42501" : "#str_42502" ) );
				gui->SetStateString( "create.draft.switchHint", hint );
			}
		}
		// Academy's quickgame2 opens quickbots on the same ui_blueteamN
		// and ui_redteamN values. An incomplete import retains the inline list.
		if ( academy && count > 0 && limit > 0 &&
			 declManager->FindType( DECL_MATERIAL, "jk3/controls/menu_box_ingame", false, true ) ) {
			const idStr title = common->GetLanguageDict( )->GetString( "#str_91210909" );
			const idStr open  = common->GetLanguageDict( )->GetString( "#str_91210910" );
			if ( !title.IsEmpty( ) && !open.IsEmpty( ) && title != "#str_91210909" && open != "#str_91210910" ) {
				gui->SetStateString( "create.draft.quickTitle", title );
				gui->SetStateString( "create.draft.quickOpen", open );
				// Keep optional Academy help out of the stock document's string table.
				const char *hints[] = { "#str_91210911", "#str_91210912", "#str_91208052" };
				for ( int n = 0; n < 3; ++n ) {
					const char *text = common->GetLanguageDict( )->GetString( hints[ n ] );
					gui->SetStateString( va( "create.draft.quickHint%d", n ),
										 idStr::Cmp( text, hints[ n ] ) ? text : "" );
				}
				gui->SetStateBool( "create.draft.quick", true );
			}
		}
		// Both arena UIs archive g_spSkill and default to level two. Before
		// game registration, an absent preference is distinct from a bad
		// saved value. Never change the native bot_skill on menu entry.
		const bool difficulty = !siege;
		int		   skill = *cvarSystem->GetCVarString( "g_spSkill" ) ? cvarSystem->GetCVarInteger( "g_spSkill" ) : 2;
		if ( difficulty && ( change == 17 || change == -17 ) ) {
			const long long step = static_cast<long long>( skill ) + ( change > 0 ? 1 : -1 );
			skill				 = step < 1 ? 5 : step > 5 ? 1 : static_cast<int>( step );
			cvarSystem->SetCVarInteger( "g_spSkill", skill, CVAR_ARCHIVE );
		} else if ( skill < 1 || skill > 5 ) {
			// UI_DrawSkill displays the first level for an invalid value.
			skill = 1;
		}
		gui->SetStateBool( "create.draft.skill", difficulty );
		const char *level =
			common->GetLanguageDict( )->GetString( va( "#str_%d", ( academy ? 91205138 : 90000565 ) + skill - 1 ) );
		idStr difficultyText = common->GetLanguageDict( )->GetString( "#str_981212" );
		difficultyText += "  ";
		difficultyText += level;
		gui->SetStateString( "create.draft.level", difficultyText );
		// Share a single picker across the two slot lists. Extended mod rosters
		// beyond its capacity keep the existing unbounded cycle operation.
		if ( count > 0 && count <= 64 ) {
			gui->SetStateInt( "create.botCount", count + 1 );
			gui->SetStateString( "create.bot1", common->GetLanguageDict( )->GetString( "#str_989926" ) );
			for ( int i = 0; i < count; ++i ) {
				idStr bot = roster->GetString( va( "bot%d", i ) );
				bot.RemoveColors( );
				gui->SetStateString( va( "create.bot%d", i + 2 ), bot );
			}
		}
		for ( int slot = 1; slot <= 16; ++slot ) {
			const bool	enabled = slot <= limit && count > 0;
			const idStr key		= ArenaSlotName( slot );
			int			value	= cvarSystem->GetCVarInteger( key );
			if ( enabled && ( change == slot || change == -slot ) ) {
				if ( direct < 0 || direct == 1 || jkx::ArenaBotIndex( direct, count ) >= 0 ) {
					value = direct < 0 ? jkx::CycleArenaSlot( value, count, change < 0 ) : direct;
					cvarSystem->SetCVarInteger( key, value, CVAR_ARCHIVE );
				}
			}
			const int	index = jkx::ArenaBotIndex( value, count );
			const char *label = common->GetLanguageDict( )->GetString( slot > limit ? "#str_989927" : "#str_989926" );
			if ( enabled && index >= 0 ) {
				label = roster->GetString( va( "bot%d", index ), label );
			}
			// UI_DrawTeamMember dims the ownerdraw only. The numbered menu label stays bright.
			idStr caption = label;
			gui->SetStateString( va( "create.draft%d.number", slot ), va( "%d.", slot ) );
			caption.RemoveColors( );
			gui->SetStateString( va( "create.draft%d", slot ), caption );
			gui->SetStateInt( va( "create.draft%d.index", slot ), index >= 0 ? value : 1 );
			gui->SetStateBool( va( "create.draft%d.enabled", slot ), enabled );
		}
		return;
	}
	// A partial installation may have no arena for a mode. Keep the
	// selector alive without advertising the previous map or its roster.
	const jkx::hostMode_t filter = static_cast<jkx::hostMode_t>( gui->State( ).GetInt( "create.host.filter" ) );
	if ( filter != jkx::hostMode_t::Automatic && map.IsEmpty( ) && !gui->State( ).GetBool( "create.extended" ) &&
		 !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		gui->SetStateBool( "create.draft.numeric", true );
		PublishHostMode( gui, !gui->State( ).GetBool( "create.host.outcast" ), filter );
		gui->SetStateBool( "create.draft.skill", false );
		gui->SetStateString( "create.draft.level", "" );
		for ( int slot = 1; slot <= 16; ++slot ) {
			gui->SetStateBool( va( "create.draft%d.enabled", slot ), false );
			gui->SetStateString( va( "create.draft%d", slot ), "" );
		}
	}
}

// The menu may close and release its GUI before SpawnServer is queued.
struct arenaLaunch_t {
	idStr map;
	bool  arena		 = false;
	bool  academy	 = false;
	bool  siege		 = false;
	bool  solo		 = false;
	int	  draftLimit = 0;

	bool Prepare( idUserInterface *guiActive, idUserInterface *guiRetainedCreate ) {
		map = cvarSystem->GetCVarString( "si_map" );
		if ( !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ) {
			if ( map.IsEmpty( ) ) {
				return false;
			}
			for ( int i = 0; i < fileSystem->GetNumMaps( ); ++i ) {
				const idDict *decl = fileSystem->GetMapDecl( i );
				if ( !decl || map.Icmp( decl->GetString( "path" ) ) || !decl->FindKey( "arenaOrder" ) ) {
					continue;
				}
				if ( !MapSupportsStartServerGameType( decl, cvarSystem->GetCVarString( "si_gameType" ) ) ) {
					common->Warning( "Create Server: unsupported arena mode on %s", map.c_str( ) );
					return false;
				}
				arena	= true;
				academy = !idStr::Icmp( decl->GetString( "title" ), "jk3" );
				siege	= academy && decl->GetBool( "Siege" );
				break;
			}
		}
		solo = guiActive && guiActive == guiRetainedCreate && guiActive->State( ).GetBool( "create.solo" );
		if ( solo && ( !arena || !academy || siege ) ) {
			return false;
		}
		return true;
	}

	void ApplyLimits( int dedicated ) {
		if ( arena ) {
			const bool duel	 = !idStr::Icmp( cvarSystem->GetCVarString( "si_gameType" ), "Duel" );
			int		   limit = cvarSystem->GetCVarInteger( "si_maxPlayers" );
			if ( duel ) {
				cvarSystem->SetCVarInteger( "si_fragLimit", 1 );
				if ( academy ) {
					cvarSystem->SetCVarInteger( "si_timeLimit", 0 );
					const int minimum = cvarSystem->GetCVarBool( "si_powerDuel" ) ? 3 : 2;
					if ( limit < minimum ) {
						limit = minimum;
					}
				}
			}
			if ( academy ) {
				CheckServerNameJK3( );
			}
			// Both games make room for the host if every slot names a bot.
			int			  bots	 = 0;
			const idDict *roster = !siege && cvarSystem->GetCVarBool( "bot_enable" ) ? ArenaBotRoster( academy ) : NULL;
			const int	  count	 = roster ? roster->GetInt( "count" ) : 0;
			draftLimit			 = count > 0 ? limit : 0;
			for ( int slot = 1; slot <= limit && slot <= 16; ++slot ) {
				if ( jkx::ArenaBotIndex( cvarSystem->GetCVarInteger( ArenaSlotName( slot ) ), count ) >= 0 ) {
					++bots;
				}
			}
			cvarSystem->SetCVarInteger( "si_maxPlayers",
										bots == limit && limit < 16 && !dedicated ? limit + 1 : limit );
		}
	}

	bool Queue( ) const {
		if ( arena ) {
			idCmdArgs launch;
			launch.AppendArg( "SpawnServer" );
			launch.AppendArg( map );
			if ( draftLimit ) {
				launch.AppendArg( "quickBots" );
				launch.AppendArg( va( "%d", draftLimit ) );
			}
			if ( solo ) {
				launch.AppendArg( "solo" );
			}
			cmdSystem->BufferCommandArgs( CMD_EXEC_APPEND, launch );
			return true;
		}
		return false;
	}
};
