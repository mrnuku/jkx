// Copyright (C) 2026 JKX
#include "SiegeMenu.h"
#include "../../../../idlib/LangDict.h"
#include "../Siege.h"
#include "../SiegeClass.h"

static int					 siegePageSide;
static int					 siegePageClass;
static int					 siegePageGoal;
static int					 siegeGoalSide;
static int					 siegePageSlot;
static bool					 siegeDescriptionVisible;
static int					 siegeFirstLine;
static int					 siegeScrollLimit;
static jkx::teamRequestMP_t	 siegeAction	 = jkx::teamRequestMP_t::COUNT;
static const char *const	 siegeFeedKeys[] = { "weapon", "inventory", "force" };
static jkx::siegeFeedJK3MP_t siegeFeeds[ 3 ];
static jkx::listCapture_t	 siegeFeedCapture;
static int					 siegeItemFeed = -1;

static void FocusSiegeActionJK3MP( jkx::teamRequestMP_t next ) {
	if ( next != siegeAction && next != jkx::teamRequestMP_t::COUNT ) {
		ArenaMenuSoundMP( "menuroam" );
	}
	siegeAction = next;
}

static void ResetSiegeScrollJK3MP( ) {
	for ( jkx::siegeFeedJK3MP_t &feed : siegeFeeds ) {
		feed = { };
	}
	siegeCapturedFeed		= -1;
	siegeItemFeed			= -1;
	siegeDescriptionVisible = false;
	siegeFirstLine			= 0;
	siegeScrollLimit		= 0;
	siegeCapture.active		= false;
}

static void DragSiegeFeedJK3MP( int index ) {
	jkx::siegeFeedJK3MP_t	  &feed	  = siegeFeeds[ index ];
	const jkx::setupScrollMP_t scroll = feed.Scroll( index );
	if ( !siegeFeedCapture.step ) {
		siegeFeedCapture.Drag( voiceMouseX - jkx::SiegeFeedLeftJK3MP( index ), scroll.extent, scroll.Limit( ),
							   feed.first );
	}
}

static bool SiegeFeedInputJK3MP( int key ) {
	const int index = voicePointer ? jkx::SiegeFeedHitJK3MP( voiceMouseX, voiceMouseY ) : -1;
	if ( index < 0 || !siegeFeeds[ index ].count ) {
		return false;
	}
	jkx::siegeFeedJK3MP_t	  &feed	  = siegeFeeds[ index ];
	const jkx::setupScrollMP_t scroll = feed.Scroll( index );
	const int				   x	  = voiceMouseX - jkx::SiegeFeedLeftJK3MP( index );
	const int				   y	  = voiceMouseY - jkx::SiegeFeedTopJK3MP( index );
	switch ( key ) {
		case K_MOUSE1:
		case K_MOUSE2:
		case K_MOUSE3: {
			if ( y > 36 && scroll.Limit( ) ) {
				const int step = scroll.Step( x );
				if ( ( key != K_MOUSE3 && ( step == 1 || step == -1 ) ) ||
					 ( x > scroll.Thumb( ) && x < scroll.Thumb( ) + 16 ) ) {
					siegeCapturedFeed = index;
					siegeFeedCapture.Begin( step, x, gameLocal.realClientTime );
				}
				if ( key == K_MOUSE3 ) {
					return true;
				}
				feed.first = scroll.Clamp( feed.first + step );
			} else {
				const int hit = feed.Hit( index, x, y );
				if ( hit < 0 || key == K_MOUSE3 ) {
					return true;
				}
				feed.choice = feed.cursor = hit;
			}
			break;
		}
		case K_HOME:
		case K_KP_HOME:
			feed.first = 0;
			break;
		case K_END:
		case K_KP_END:
			feed.first = scroll.Limit( );
			break;
		case K_LEFTARROW:
		case K_KP_LEFTARROW:
		case K_RIGHTARROW:
		case K_KP_RIGHTARROW:
		case K_PGUP:
		case K_KP_PGUP:
		case K_PGDN:
		case K_KP_PGDN: {
			const bool up		= key == K_PGUP || key == K_KP_PGUP;
			const bool page		= up || key == K_PGDN || key == K_KP_PGDN;
			const bool previous = up || key == K_LEFTARROW || key == K_KP_LEFTARROW;
			if ( !feed.Navigate( index, previous ? -1 : 1, page ) ) {
				return true;
			}
			break;
		}
		case K_ENTER:
		case K_KP_ENTER:
			break;
		default:
			return false;
	}
	// All three list actions show itemdescription and reset its startPos.
	// Hover updates only the list cursor and the footer's short description.
	siegeItemFeed  = index;
	siegeFirstLine = siegeScrollLimit = 0;
	return true;
}

static bool SiegeScrollKeyJK3MP( int key, bool control ) {
	if ( !siegeDescriptionVisible || !voicePointer || !jkx::SiegeScrollHitJK3MP( voiceMouseX, voiceMouseY ) ) {
		return false;
	}
	int first = siegeFirstLine;
	switch ( key ) {
		case K_UPARROW:
		case K_KP_UPARROW:
			--first;
			break;
		case K_DOWNARROW:
		case K_KP_DOWNARROW:
			++first;
			break;
		case K_MWHEELUP:
		case K_MWHEELDOWN:
			first += ( key == K_MWHEELUP ? -1 : 1 ) * ( control ? 5 : 1 );
			break;
		case K_HOME:
		case K_KP_HOME:
			first = 0;
			break;
		case K_END:
		case K_KP_END:
			first = siegeScrollLimit;
			break;
		case K_PGUP:
		case K_KP_PGUP:
			first -= jkx::siegeDescriptionRows;
			break;
		case K_PGDN:
		case K_KP_PGDN:
			first += jkx::siegeDescriptionRows;
			break;
		case K_MOUSE1:
		case K_MOUSE2:
		case K_MOUSE3: {
			const int					  thumb = jkx::SiegeThumbJK3MP( first, siegeScrollLimit );
			const jkx::siegeScrollClick_t hit	= jkx::SiegeScrollClickJK3MP( voiceMouseX, voiceMouseY, thumb );
			// Item_StartCapture also accepts middle-button drags, while
			// Item_TextScroll_HandleKey steps only on primary or secondary.
			if ( key != K_MOUSE3 || hit.drag ) {
				first += hit.delta;
				siegeCapture.Begin( hit, voiceMouseY, gameLocal.realClientTime );
			}
			break;
		}
		default:
			return false;
	}
	siegeFirstLine = jkx::SiegeScrollPositionJK3MP( first, siegeScrollLimit );
	return true;
}

static const idDict *SiegePageJK3MP( ) {
	rvGameState *state = gameLocal.mpGame.GetGameState( );
	if ( !jkx::SiegeJK3MP( ) || !ArenaMenuAvailableMP( ) || jkx::CurrentForceMenuMP( ) || !state ||
		 state->GetMPGameState( ) == GAMEREVIEW || state->GetMPGameState( ) == NEXTGAME ) {
		return NULL;
	}
	idStr stem = gameLocal.serverInfo.GetString( "si_map" );
	stem.StripPath( );
	stem.StripFileExtension( );
	return gameLocal.FindEntityDefDict( "jk3/hud/" + stem, false );
}

static int SiegeMenuSlotJK3MP( const idDict &map, int side, int button, int after ) {
	// BG_GetUIPortraitFile counts within the requested base class. The
	// class buttons in siege_class.menu are not in the enum's order.
	const int count = map.GetInt( va( "siege%d_classCount", side ) );
	if ( count < 1 || count > 16 || button < 0 || button >= 6 ) {
		return 0;
	}
	for ( int n = 0; n < count; ++n ) {
		const int slot = ( after + n ) % count + 1;
		if ( map.GetInt( va( "siege%d_class%d_playerClass", side, slot ), "-1" ) ==
			 jkx::SiegeButtonClassJK3MP( button ) ) {
			return slot;
		}
	}
	return 0;
}

// Only materialized controls participate in Item_SetFocus. Pointer exit
// restores the authored colors without discarding the last keyboard focus.
static int siegeFocus;
static bool siegeObjectivesOnly;
static bool siegeBriefing;
static int	siegePrimary;

static bool SecondaryGoalJK3MP( const idDict &menu, int goal ) {
	return goal > 0 && goal <= 7 && *menu.GetString( va( "team%d_obj%d_desc", siegePageSide, goal ) ) &&
		   !menu.GetBool( va( "team%d_obj%d_primary", siegePageSide, goal ) );
}

static bool SiegeDoneHitJK3MP( ) {
	return voiceMouseX >= 105 && voiceMouseX < 255 && voiceMouseY >= 456;
}

static void FocusSiegePointerJK3MP( const idDict &menu ) {
	const int x = voiceMouseX;
	const int y = voiceMouseY;
	if ( siegeBriefing ) {
		const int hit	= jkx::BriefingHitJK3MP( x, y );
		const int focus = hit < 0 || SecondaryGoalJK3MP( menu, hit ) ? hit : 0;
		if ( focus && focus != siegeFocus ) {
			ArenaMenuSoundMP( "menuroam" );
		}
		siegeFocus = focus;
		return;
	}
	if ( siegeObjectivesOnly ) {
		const int side	= x < 46 ? 1 : 2;
		const int goal	= jkx::SiegeObjectiveHitJK3MP( side, x, y );
		const int focus = goal && menu.FindKey( va( "team%d_obj%d_desc", side, goal ) ) ? side * 10 + goal
																						: int( SiegeDoneHitJK3MP( ) );
		if ( focus && focus != siegeFocus ) {
			ArenaMenuSoundMP( "menuroam" );
		}
		siegeFocus = focus;
		return;
	}
	FocusSiegeActionJK3MP( jkx::SiegeTeamHitJK3MP( x, y ) );
	if ( siegeAction != jkx::teamRequestMP_t::COUNT ) {
		siegeFocus = 0;
		return;
	}
	const int	  side		   = x < 46 ? 1 : 2;
	const int	  goal		   = jkx::SiegeObjectiveHitJK3MP( side, x, y );
	const int	  button	   = jkx::SiegeClassHitJK3MP( x, y );
	const int	  footer	   = jkx::SiegeFooterJK3MP( x, y );
	constexpr int teamCount	   = 2;
	constexpr int goalsPerTeam = 8;
	constexpr int classCount   = 6;
	constexpr int lastGoal	   = teamCount + teamCount * goalsPerTeam;
	int			  focus		   = jkx::SiegeSideHitJK3MP( x, y );
	if ( goal && menu.FindKey( va( "team%d_obj%d_desc", side, goal ) ) ) {
		focus = teamCount + ( side - 1 ) * goalsPerTeam + goal;
	} else if ( button >= 0 ) {
		const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
		if ( map && SiegeMenuSlotJK3MP( *map, siegePageSide, button, 0 ) ) {
			focus = lastGoal + button + 1;
		}
	} else if ( footer ) {
		focus = lastGoal + classCount + footer;
	} else if ( siegeDescriptionVisible && jkx::SiegeScrollHitJK3MP( x, y ) ) {
		// The class description is a focusable item after the two footer buttons.
		focus = lastGoal + classCount + 3;
	} else {
		const int index = jkx::SiegeFeedHitJK3MP( x, y );
		if ( index >= 0 && siegeFeeds[ index ].count ) {
			focus		  = lastGoal + classCount + 4 + index;
			const int hit = siegeFeeds[ index ].Hit( index, x - jkx::SiegeFeedLeftJK3MP( index ),
													 y - jkx::SiegeFeedTopJK3MP( index ) );
			if ( hit >= 0 ) {
				siegeFeeds[ index ].cursor = hit;
			}
		}
	}
	if ( focus && focus != siegeFocus ) {
		siegeFocus = focus;
		ArenaMenuSoundMP( "menuroam" );
	}
}

static void SelectSiegeSideJK3MP( const idDict &map, int side ) {
	ResetSiegeScrollJK3MP( );
	siegePageSide		   = side;
	siegeGoalSide		   = side;
	siegePageGoal		   = 1;
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	const char	   *choice = player && !player->spectating && player->spawnArgs.GetInt( "siege_class_side" ) == side
								 ? player->spawnArgs.GetString( "siege_class" )
								 : cvarSystem->GetCVarString( "siegeclass" );
	const int		slot   = jkx::FindSiegeClassJK3MP( map, side, choice );
	for ( int i = 0; i < 6; ++i ) {
		siegePageClass = i;
		siegePageSlot  = SiegeMenuSlotJK3MP( map, side, i, 0 );
		if ( slot &&
			 map.GetInt( va( "siege%d_class%d_playerClass", side, slot ), "-1" ) == jkx::SiegeButtonClassJK3MP( i ) ) {
			siegePageSlot = slot;
			return;
		}
		if ( !slot && siegePageSlot ) {
			return;
		}
	}
}

static void OpenSiegePageJK3MP( bool objectives = false, bool briefing = false ) {
	const idDict *page = SiegePageJK3MP( );
	if ( !page || !uiManager || !renderSystem || siegeDocument ) {
		return;
	}
	siegeDocument = uiManager->FindGui( briefing	 ? "guis/hud/classic_briefing.rui"
										: objectives ? "guis/hud/classic_objectives.rui"
													 : "guis/hud/classic_siege.rui",
										true, true );
	if ( !siegeDocument ) {
		return;
	}
	static const char *const keys[] = { "backdrop",
										"mappic",
										"scrollbar_arrow_up_a",
										"scrollbar",
										"scrollbar_arrow_dwn_a",
										"scrollbar_thumb",
										"scrollbar_arrow_left",
										"scrollbar_arrow_right" };
	for ( int i = 0; i < ( briefing ? 3 : objectives ? 2 : 8 ); ++i ) {
		const char		 *material = i == 0		? "jk3/hud/menu_box_ingame"
									 : i == 1	? page->GetString( "map" )
									 : briefing ? "jk3/hud/player/menu_blendbox"
									 : i >= 6	? va( "jk3/player_setup/%s", keys[ i ] )
												: va( "jk3/saber_menu/%s", keys[ i ] );
		const idMaterial *image	   = *material ? declManager->FindMaterial( material, false ) : NULL;
		const bool present = image && image->GetState( ) != DS_DEFAULTED && image->ImageName( ) && *image->ImageName( );
		// *siege_mapgraphic is resolved at open. Missing art must not close
		// the class and objectives pages or display a previous map's image.
		if ( i == 1 ) {
			siegeDocument->SetStateBool( "hasMap", present );
			if ( !present ) {
				continue;
			}
		}
		if ( !present ) {
			common->Warning( "Missing Siege menu image %s", keys[ i ] );
			CloseVoiceJK3MP( );
			return;
		}
		if ( briefing && i == 2 ) {
			siegeDocument->SetStateString( "blend", va( "q4-decl/%s", material ) );
		} else {
			siegeDocument->SetStateString( keys[ i ], image->ImageName( ) );
		}
	}
	const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	SelectSiegeSideJK3MP( *map, gameLocal.GetLocalPlayer( )->team == TEAM_STROGG ? 2 : 1 );
	// siege_class.menu always starts with the first team's first objective.
	siegeObjectivesOnly = objectives;
	siegeGoalSide		= 1;
	siegeBriefing		= briefing;
	if ( briefing ) {
		siegePageGoal = 0;
		siegePrimary  = 0;
		for ( int goal = 1; goal <= 8; ++goal ) {
			if ( page->GetBool( va( "team%d_obj%d_primary", siegePageSide, goal ) ) ) {
				siegePrimary = goal;
			}
		}
	} else if ( !objectives ) {
		siegeClassShown = true;
	}
	siegeFocus		= 0;
	siegeAction		= jkx::teamRequestMP_t::COUNT;
	voicePointer	= false;
	voiceMouseX		= 350;
	voiceMouseY		= 180;
	siegePicking	= true;
	ui_voiceMenu.SetBool( true );
	usercmdGen->InhibitUsercmd( INHIBIT_VOICE_MENU, true );
}

static void Cmd_SiegeBriefingJK3MP( const idCmdArgs & ) {
	const idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local || local->spectating || ui_voiceMenu.GetBool( ) ||
		 ( local->team != TEAM_MARINE && local->team != TEAM_STROGG ) ) {
		return;
	}
	const idDict *page = SiegePageJK3MP( );
	if ( page && page->GetBool( local->team == TEAM_STROGG ? "team2_briefing" : "team1_briefing" ) ) {
		OpenSiegePageJK3MP( false, true );
	}
}

static void Cmd_OpenSiegeMenuJK3MP( const idCmdArgs &args ) {
	const bool objectives = !idStr::Icmp( args.Argv( 1 ), "ingame_objectives" );
	if ( !ui_voiceMenu.GetBool( ) && SiegePageJK3MP( ) &&
		 ( objectives || args.Argc( ) == 1 || !idStr::Icmp( args.Argv( 1 ), "ingame_siegeclass" ) ) ) {
		OpenSiegePageJK3MP( objectives );
	}
}

static void SiegeInputJK3MP( int key, bool control ) {
	const idDict *menu = SiegePageJK3MP( );
	if ( !menu || key == K_ESCAPE || key == K_JOY4 || key == K_BACKSPACE ) {
		CloseVoiceJK3MP( );
		return;
	}
	const bool click = key == K_MOUSE1 || key == K_MOUSE2;
	const bool enter = key == K_ENTER || key == K_KP_ENTER || key == K_JOY3;
	if ( siegeBriefing ) {
		const int hit = jkx::BriefingHitJK3MP( voiceMouseX, voiceMouseY );
		if ( enter || key == K_MOUSE2 || ( click && hit < 0 ) ) {
			CloseVoiceJK3MP( );
		} else if ( click && SecondaryGoalJK3MP( *menu, hit ) ) {
			siegePageGoal = hit;
		} else if ( key == K_TAB || key == K_MWHEELDOWN || key == K_MWHEELUP ) {
			for ( int i = 1; i <= 7; ++i ) {
				const int goal = ( ( siegePageGoal		 ? siegePageGoal - 1
									 : key == K_MWHEELUP ? 0
														 : 6 ) +
								   ( key == K_MWHEELUP ? 7 - i : i ) ) %
									 7 +
								 1;
				if ( SecondaryGoalJK3MP( *menu, goal ) ) {
					siegePageGoal = goal;
					break;
				}
			}
		}
		return;
	}
	if ( siegeObjectivesOnly && key != K_MWHEELUP && key != K_MWHEELDOWN ) {
		// ingame_objectives is read-only. Never pass input to the class pickers behind it.
		if ( enter || key == K_MOUSE2 || ( click && ( SiegeDoneHitJK3MP( ) || voiceMouseX >= 322 ) ) ) {
			ArenaMenuSoundMP( "button1" );
			CloseVoiceJK3MP( );
		} else if ( click ) {
			const int side = voiceMouseX < 46 ? 1 : 2;
			const int goal = jkx::SiegeObjectiveHitJK3MP( side, voiceMouseX, voiceMouseY );
			if ( goal && menu->FindKey( va( "team%d_obj%d_desc", side, goal ) ) ) {
				siegeGoalSide = side;
				siegePageGoal = goal;
				ArenaMenuSoundMP( "button1" );
			}
		}
		return;
	}
	if ( key == K_TAB ) {
		voicePointer = false;
		FocusSiegeActionJK3MP( jkx::NextSiegeActionJK3MP( siegePageSide, siegeAction ) );
		if ( siegeAction != jkx::teamRequestMP_t::COUNT ) {
			return;
		}
	} else if ( click ) {
		FocusSiegeActionJK3MP( jkx::SiegeTeamHitJK3MP( voiceMouseX, voiceMouseY ) );
	}
	if ( ( click || enter ) && siegeAction != jkx::teamRequestMP_t::COUNT ) {
		// The two buttons send "team s" and "team free" directly, without
		// applying the pending class. The server still owns admission.
		idPlayer *local	  = gameLocal.GetLocalPlayer( );
		const int request = int( siegeAction );
		siegeAction		  = jkx::teamRequestMP_t::COUNT;
		ArenaMenuSoundMP( "button1" );
		CloseVoiceJK3MP( );
		if ( local && local->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( local )->TeamCommandMP( request );
		}
		return;
	}
	if ( !siegeObjectivesOnly && ( SiegeFeedInputJK3MP( key ) || SiegeScrollKeyJK3MP( key, control ) ) ) {
		return;
	}
	if ( key == K_MOUSE2 ) {
		CloseVoiceJK3MP( );
		return;
	}
	siegeAction			 = jkx::teamRequestMP_t::COUNT;
	const idDict &map	 = *MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	int			  button = -1;
	if ( key == K_MOUSE1 ) {
		const int x			 = voiceMouseX;
		const int y			 = voiceMouseY;
		const int footer	 = jkx::SiegeFooterJK3MP( x, y );
		const int targetSide = jkx::SiegeSideHitJK3MP( x, y );
		if ( footer == 1 ) {
			ArenaMenuSoundMP( "button1" );
			CloseVoiceJK3MP( );
			return;
		}
		if ( footer == 2 ) {
			key = K_ENTER;
		} else if ( targetSide ) {
			ArenaMenuSoundMP( "button1" );
			SelectSiegeSideJK3MP( map, targetSide );
			return;
		} else if ( jkx::SiegeClassHitJK3MP( x, y ) >= 0 ) {
			button = jkx::SiegeClassHitJK3MP( x, y );
		} else {
			const int side = x < 46 ? 1 : 2;
			const int goal = jkx::SiegeObjectiveHitJK3MP( side, x, y );
			if ( goal && menu->FindKey( va( "team%d_obj%d_desc", side, goal ) ) ) {
				siegeGoalSide = side;
				siegePageGoal = goal;
			}
			return;
		}
	} else if ( key == K_TAB || key == K_JOY9 || key == K_UPARROW || key == K_DOWNARROW || key == K_JOY10 ) {
		voicePointer = false;
		ArenaMenuSoundMP( "menuroam" );
		SelectSiegeSideJK3MP( map, 3 - siegePageSide );
		return;
	} else if ( key >= '1' && key <= '6' ) {
		button = key - '1';
	} else if ( key == K_LEFTARROW || key == K_RIGHTARROW || key == K_JOY11 || key == K_JOY12 ) {
		const int step = key == K_LEFTARROW || key == K_JOY11 ? 5 : 1;
		for ( int n = 1; n <= 6; ++n ) {
			button = ( siegePageClass + step * n ) % 6;
			if ( SiegeMenuSlotJK3MP( map, siegePageSide, button, 0 ) ) {
				break;
			}
		}
	} else if ( key == K_MWHEELUP || key == K_MWHEELDOWN ) {
		for ( int i = 0; i < 8; i++ ) {
			siegePageGoal = 1 + ( siegePageGoal + ( key == K_MWHEELUP ? 6 : 0 ) ) % 8;
			if ( menu->FindKey( va( "team%d_obj%d_desc", siegeGoalSide, siegePageGoal ) ) ) {
				break;
			}
		}
		return;
	}
	if ( button >= 0 ) {
		const int slot = SiegeMenuSlotJK3MP( map, siegePageSide, button, button == siegePageClass ? siegePageSlot : 0 );
		if ( slot ) {
			ArenaMenuSoundMP( key == K_MOUSE1 ? "button1" : "menuroam" );
			ResetSiegeScrollJK3MP( );
			siegePageClass = button;
			siegePageSlot  = slot;
		}
		return;
	}
	if ( ( key == K_ENTER || key == K_KP_ENTER || key == K_JOY3 ) && siegePageSlot ) {
		const idStr name = map.GetString( va( "siege%d_class%d_name", siegePageSide, siegePageSlot ) );
		if ( jkx::FindSiegeClassJK3MP( map, siegePageSide, name ) == siegePageSlot &&
			 !name.Icmp( menu->GetString( va( "team%d_class%d_name", siegePageSide, siegePageSlot ) ) ) ) {
			ArenaMenuSoundMP( "button1" );
			CloseVoiceJK3MP( );
			// setsiegeclassandteam leaves the current life alone when the
			// selection matches, even after a server-assigned class change.
			const idPlayer *player = gameLocal.GetLocalPlayer( );
			if ( player && jkx::CurrentSiegeChoiceJK3MP(
							   player->spectating, player->spawnArgs.GetInt( "siege_class_side" ),
							   player->spawnArgs.GetInt( "siege_class_slot" ), siegePageSide, siegePageSlot ) ) {
				return;
			}
			// A repeated class choice carries no changed class key. Submit the
			// team and play request too, for ordinary server-side admission.
			const int side = siegePageSide == 1 ? TEAM_MARINE : TEAM_STROGG;
			cvarSystem->SetCVarBool( "ui_joined", true );
			cvarSystem->SetCVarString( "ui_spectate", "Play" );
			cvarSystem->SetCVarString( "ui_team", gameLocal.mpGame.teamNames[ side ] );
			cvarSystem->SetCVarString( "siegeclass", name );
		}
	}
}

static void SiegePictureJK3MP( const char *name, float x, float y, float w, float h, const idVec4 &color ) {
	if ( name[ 0 ] ) {
		renderSystem->SetColor( color );
		renderSystem->DrawStretchPic( x, y, w, h, 0, 0, 1, 1, declManager->FindMaterial( name ) );
	}
}

static void SiegeDescriptionJK3MP( const char *token, float x, float y, float width, int lines ) {
	if ( !*token ) {
		return;
	}
	const idStr text = common->GetLocalizedString( token );
	for ( int start = 0; start < text.Length( ) && lines > 0; --lines ) {
		int end = start;
		do {
			const int split = text.Find( ' ', end + 1 );
			const int next	= split < 0 ? text.Length( ) : split;
			if ( end > start && lines > 1 &&
				 jkxClassicMatchHud::TextWidth( text.Mid( start, next - start ), .95f ) > width ) {
				break;
			}
			end = next;
		} while ( end < text.Length( ) );
		jkxClassicMatchHud::Text( text.Mid( start, end - start ), x, y, width, colorWhite, .95f, false, true );
		start = end + 1;
		y += 15;
	}
}

// siege_class.menu uses the fourth menu face (arialnb), scale 1, line height 13.
// Cache byte ranges only, never pointers into a translated string or a font declaration.
static void SiegeClassDescriptionJK3MP( const char *token ) {
	if ( !uiManager || !renderSystem ) {
		return;
	}
	// siege_class.menu shows the scroll furniture with the class description,
	// including a short description that does not need to scroll.
	siegeDescriptionVisible = *token != 0;
	siegeDocument->SetStateBool( "description", siegeDescriptionVisible );
	const char			   *text	 = *token ? common->GetLocalizedString( token ) : "";
	const char			   *language = cvarSystem->GetCVarString( "sys_lang" );
	const bool				unspaced = !idStr::Icmp( language, "japanese" ) || !idStr::Icmp( language, "chinese" ) ||
									   !idStr::Icmp( language, "taiwanese" ) || !idStr::Icmp( language, "thai" );
	static jkx::scrollLineMP_t lines[ 256 ];
	static idStr			previous;
	static int				count;
	static float			previousScale;
	static bool				previousUnspaced;
	const float				scale = jkxClassicMatchHud::MenuLabelWidth( "M", 4 );
	if ( previous != text || previousScale != scale || previousUnspaced != unspaced ) {
		previous		 = text;
		previousScale	 = scale;
		previousUnspaced = unspaced;
		count			 = 0;
		const int length = previous.Length( );
		for ( int cursor = 0; cursor < length && count < 256; ) {
			lines[ count++ ] = jkx::ScrollLineJK3MP(
				text, cursor, unspaced, jkx::siegeDescriptionWidth,
				[ text, length ]( int start, int &at, unsigned int &ch ) {
					const int escape = idStr::ColorEscapeLength( text + at );
					at += escape ? escape : Max( 1, LangDict_DecodeUtf8( text + at, length - at, ch ) );
					return jkxClassicMatchHud::MenuLabelWidth( idStr( text, start, at ), 4 );
				} );
		}
	}
	siegeScrollLimit = jkx::SiegeScrollLimitJK3MP( count );
	siegeFirstLine	 = jkx::SiegeScrollPositionJK3MP( siegeFirstLine, siegeScrollLimit );
	// Position the retained thumb after wrapping so a class change and its
	// first paint agree even if the previous description occupied several pages.
	siegeCapture.Repeat( gameLocal.realClientTime, voiceMouseX, voiceMouseY, siegeScrollLimit, siegeFirstLine );
	siegeDocument->SetStateFloat( "thumb", siegeCapture.DrawThumb( voiceMouseY, siegeFirstLine, siegeScrollLimit ) );
	siegeDocument->StateChanged( gameLocal.realClientTime );
	siegeDocument->Redraw( gameLocal.realClientTime );
	renderSystem->SetUseUIViewportFor2D( false );
	for ( int row = 0; row < jkx::siegeDescriptionRows && siegeFirstLine + row < count; ++row ) {
		const jkx::scrollLineMP_t &line = lines[ siegeFirstLine + row ];
		jkxClassicMatchHud::MenuLabel( idStr( text, line.start, line.end ), 332, 357 + row * 13,
									   jkx::siegeDescriptionWidth, colorWhite, 4, 1, 13 );
	}
}

static void BindSiegeFeedsJK3MP( const idDict &menu, const idStr &selected, bool valid ) {
	for ( int i = 0; i < 3; ++i ) {
		jkx::siegeFeedJK3MP_t &feed	  = siegeFeeds[ i ];
		const idStr			   prefix = selected + siegeFeedKeys[ i ];
		feed.count					  = valid ? idMath::ClampInt( 0, 32, menu.GetInt( prefix + "Count" ) ) : 0;
		const bool			 captured = siegeCapturedFeed == i;
		const int			 x		  = jkx::SiegeFeedLeftJK3MP( i );
		jkx::setupScrollMP_t scroll	  = feed.Scroll( i );
		if ( captured && siegeFeedCapture.step && siegeFeedCapture.Repeat( gameLocal.realClientTime ) &&
			 jkx::SiegeFeedHitJK3MP( voiceMouseX, voiceMouseY ) == i ) {
			feed.first += siegeFeedCapture.step;
		}
		scroll.first = feed.first = scroll.Clamp( feed.first );
		feed.choice				  = idMath::ClampInt( 0, Max( 0, feed.count - 1 ), feed.choice );
		siegeDocument->SetStateBool( va( "feed%d_bar", i ), scroll.Limit( ) > 0 );
		siegeDocument->SetStateFloat( va( "feed%d_thumb", i ),
									  x + scroll.DrawThumb( voiceMouseX - x, captured && !siegeFeedCapture.step ) );
		for ( int slot = 0; slot < scroll.MaxPage( ); ++slot ) {
			const int		  index	   = feed.first + slot;
			const char		 *material = index < feed.count ? menu.GetString( prefix + va( "%d_icon", index ) ) : "";
			const idMaterial *image	   = *material ? declManager->FindMaterial( material, false ) : NULL;
			const bool		  visible =
				image && image->GetState( ) != DS_DEFAULTED && image->ImageName( ) && *image->ImageName( );
			const idStr state = va( "feed%d_%d", i, slot );
			siegeDocument->SetStateBool( state + "_visible", visible );
			siegeDocument->SetStateBool( state + "_selected", visible && index == feed.choice );
			siegeDocument->SetStateString( state, visible ? image->ImageName( ) : "" );
		}
	}
}

static void DrawSiegeFeedLabelsJK3MP( const idDict &menu, const idStr &selected ) {
	// UI_FeederItemImage maps power ranks to the visible slots after horizontal scrolling.
	const jkx::siegeFeedJK3MP_t &powers = siegeFeeds[ 2 ];
	for ( int slot = 0; slot < 9 && powers.first + slot < powers.count; ++slot ) {
		const int level = menu.GetInt( selected + va( "force%d_level", powers.first + slot ) );
		if ( level > 0 ) {
			jkxClassicMatchHud::MenuLabel( va( "%d", level ), slot == 8 ? 620 : 350 + 34 * slot, 322, 10, colorWhite, 4,
										   .5f, 10 );
		}
	}
	const int hover = voicePointer ? jkx::SiegeFeedHitJK3MP( voiceMouseX, voiceMouseY ) : -1;
	if ( hover >= 0 && siegeFeeds[ hover ].count ) {
		const char *token = menu.GetString( va( "%sLabel", siegeFeedKeys[ hover ] ) );
		if ( *token ) {
			const char *label = common->GetLocalizedString( token );
			const float width = Min( 312.f, jkxClassicMatchHud::MenuLabelWidth( label, 4 ) );
			jkxClassicMatchHud::MenuLabel( label, 480 - width / 2, 444, width, idVec4( 1, .682f, 0, .8f ), 4, 1, 13 );
		}
	}
}

static void DrawSiegeBriefingJK3MP( const idDict &menu ) {
	const idVec4 gold( .79f, .64f, .22f, 1 );
	const int	 hover = voicePointer ? jkx::BriefingHitJK3MP( voiceMouseX, voiceMouseY ) : 0;
	for ( int goal = 1; goal <= 7; ++goal ) {
		siegeDocument->SetStateBool( va( "secondary%d", goal ), SecondaryGoalJK3MP( menu, goal ) );
	}
	const int slots[] = { siegePrimary, siegePageGoal };
	for ( int i = 0; i < 2; ++i ) {
		siegeDocument->SetStateBool(
			va( "pic%d", i ), slots[ i ] && *menu.GetString( va( "team%d_obj%d_pic", siegePageSide, slots[ i ] ) ) );
	}
	siegeDocument->StateChanged( gameLocal.realClientTime );
	siegeDocument->Redraw( gameLocal.realClientTime );
	renderSystem->SetUseUIViewportFor2D( false );
	jkxClassicMatchHud::Text( common->GetLocalizedString( "#str_91206800" ), 330, 59, 390, colorWhite, 1.3f );
	for ( int i = 0; i < 2; ++i ) {
		const char *label = common->GetLocalizedString( i ? "#str_91206818" : "#str_91206816" );
		jkxClassicMatchHud::Text( label, 125, i ? 202 : 94, 195, colorWhite, 1.f );
		if ( !slots[ i ] ) {
			continue;
		}
		const idStr goal = va( "team%d_obj%d_", siegePageSide, slots[ i ] );
		SiegeDescriptionJK3MP( menu.GetString( goal + "desc" ), 25, i ? 216 : 108, 402, 5 );
		const int x = i ? 227 : 25;
		SiegePictureJK3MP( menu.GetString( goal + "pic" ), x + 1, 295, 190, 126, colorWhite );
		jkxClassicMatchHud::Text( label, x + 96, 429, 192, gold, .8f );
		// Script_SetItemRectCvar adds the parent origin, even for the separate briefing screen.
		const idVec4 rect = menu.GetVec4( goal + "rect", "0 0 0 0" );
		if ( rect.z > 0 && rect.w > 0 ) {
			SiegePictureJK3MP( menu.GetString( goal + "icon" ), rect.x + 15, rect.y + 40, rect.z, rect.w, colorWhite );
		}
	}
	for ( int goal = 1; goal <= 7; ++goal ) {
		if ( SecondaryGoalJK3MP( menu, goal ) ) {
			jkxClassicMatchHud::Text( va( "%d", goal ), 242 + ( goal - 1 ) * 29, 202, 22,
									  goal == hover ? gold : colorWhite, 1.1f );
		}
	}
	jkxClassicMatchHud::Text( common->GetLocalizedString( "#str_91206810" ), 325, 445, 295,
							  hover < 0 ? colorWhite : gold, 1.2f );
	if ( voicePointer ) {
		jkx::DrawMenuCursor( true, true, voiceMouseX, voiceMouseY );
	}
}

static void DrawSiegePageJK3MP( const idDict &menu ) {
	const idDict &map	   = *MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	const bool	  viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( siegeBriefing ) {
		DrawSiegeBriefingJK3MP( menu );
		renderSystem->SetUseUIViewportFor2D( viewport );
		return;
	}
	const idVec4 blue( .549f, .854f, 1, 1 );
	const idVec4 gold( 1, .682f, 0, 1 );
	const idVec4 dim( .5f, .5f, .5f, 1 );
	const idStr	 selected = va( "team%d_class%d_", siegePageSide, siegePageSlot );
	const char	*approved = map.GetString( va( "siege%d_class%d_name", siegePageSide, siegePageSlot ) );
	const bool	 valid	  = siegePageSlot && *approved && !idStr::Icmp( approved, menu.GetString( selected + "name" ) );
	if ( siegeObjectivesOnly ) {
		siegeDocument->StateChanged( gameLocal.realClientTime );
		siegeDocument->Redraw( gameLocal.realClientTime );
		renderSystem->SetUseUIViewportFor2D( false );
		jkxClassicMatchHud::Text( common->GetLocalizedString( "#str_91206800" ), 161, 17, 300, gold, 1.14f );
		jkxClassicMatchHud::Text( common->GetLocalizedString( "#str_91206816" ), 161, 388, 300, gold, 1.f );
	} else {
		BindSiegeFeedsJK3MP( menu, selected, valid );
		const char *description = valid ? menu.GetString( selected + "desc" ) : "";
		if ( siegeItemFeed >= 0 && siegeFeeds[ siegeItemFeed ].count ) {
			description = menu.GetString(
				selected + va( "%s%d_desc", siegeFeedKeys[ siegeItemFeed ], siegeFeeds[ siegeItemFeed ].choice ) );
		}
		SiegeClassDescriptionJK3MP( description );
		DrawSiegeFeedLabelsJK3MP( menu, selected );
		const char *titles[] = { "#str_91206800", "#str_91206801", "#str_91206802" };
		for ( int i = 0; i < 3; i++ ) {
			const float y[] = { 17, 37, 140 };
			jkxClassicMatchHud::Text( common->GetLocalizedString( titles[ i ] ), i ? 476 : 161, y[ i ], 300, gold,
									  1.14f );
		}
		for ( int i = 0; i < 2; ++i ) {
			const int  y	 = 45 + 40 * i;
			const bool focus = siegeAction == ( i ? jkx::teamRequestMP_t::AUTO : jkx::teamRequestMP_t::SPECTATOR );
			SiegePictureJK3MP( i ? "jk3/hud/mp_autoteam_symbol" : "jk3/hud/mp_spec_symbol", 556, y, 32, 32,
							   focus ? colorWhite : dim );
			jkxClassicMatchHud::Text( common->GetLocalizedString( i ? "#str_91206812" : "#str_91206811" ), 572, y + 36,
									  112, focus ? gold : idVec4( .8f, .48f, 0, 1 ), .85f );
		}
	}
	for ( int side = 1; side <= 2; ++side ) {
		const idStr prefix	  = va( "team%d_", side );
		const int	completed = cvarSystem->GetCVarInteger( va( "g_siegeObjectives%d", side ) );
		const int	x		  = side == 1 ? 22 : 273;
		const int	button	  = side == 1 ? 355 : 455;
		const char *icon	  = menu.GetString( prefix + "icon" );
		SiegePictureJK3MP( icon, x - 9, 60, 45, 45, colorWhite );
		if ( !siegeObjectivesOnly ) {
			const bool hover = voicePointer && jkx::SiegeSideHitJK3MP( voiceMouseX, voiceMouseY ) == side;
			SiegePictureJK3MP( icon, button, side == 1 ? 66 : 67, 45, 45,
							   side == siegePageSide || hover ? colorWhite : dim );
			jkxClassicMatchHud::Text( common->GetLocalizedString( menu.GetString( prefix + "name" ) ), button + 22, 55,
									  96,
									  hover					  ? colorWhite
									  : side == siegePageSide ? gold
															  : blue,
									  .98f );
		}
		for ( int n = 1; n <= 8; n++ ) {
			const idStr goal = prefix + va( "obj%d_", n );
			if ( !menu.FindKey( goal + "desc" ) ) {
				continue;
			}
			const bool	 done		 = ( completed & ( 1 << ( n - 1 ) ) ) != 0;
			const bool	 highlighted = siegeGoalSide == side && siegePageGoal == n;
			const int	 y			 = 120 + 30 * ( n - 1 );
			const bool	 over	   = voicePointer && jkx::SiegeObjectiveHitJK3MP( side, voiceMouseX, voiceMouseY ) == n;
			const float	 intensity	 = over || highlighted ? 1.f : .7f;
			const idVec4 teamColor = side == 1 ? idVec4( intensity, 0, 0, 1 ) : idVec4( 0, 0, intensity, 1 );
			SiegePictureJK3MP( "_white", x, y, 24, 24, teamColor );
			jkxClassicMatchHud::Text( va( "%d", n ), x + 12, y + 12, 23,
									  over			? colorWhite
									  : highlighted ? gold
													: idVec4( .75f, .75f, .75f, 1 ),
									  1.4f );
			if ( done ) {
				SiegePictureJK3MP( "jk3/hud/cross", x, y, 24, 24, colorWhite );
			}
			if ( side == siegeGoalSide ) {
				const idVec4 rect  = menu.GetVec4( goal + "rect", "0 0 0 0" );
				const char	*image = menu.GetString( goal + jkx::SiegeObjectiveImageJK3MP( done, highlighted ) );
				SiegePictureJK3MP( image, rect.x, rect.y, rect.z, rect.w, colorWhite );
			}
			if ( highlighted ) {
				SiegeDescriptionJK3MP( menu.GetString( goal + "desc" ), 10, 401, 190, 5 );
				SiegePictureJK3MP( menu.GetString( goal + "pic" ), 208, 398, 107, 78, colorWhite );
				if ( done && siegeObjectivesOnly ) {
					jkxClassicMatchHud::Text( common->GetLocalizedString( "#str_91206817" ), 262, 436, 106, colorWhite,
											  .9f );
				}
			}
		}
	}
	if ( siegeObjectivesOnly ) {
		jkxClassicMatchHud::Text( common->GetLocalizedString( "#str_91210700" ), 155, 467, 150,
								  voicePointer && SiegeDoneHitJK3MP( ) ? colorWhite : gold, 1.f );
		if ( voicePointer ) {
			jkx::DrawMenuCursor( true, true, voiceMouseX, voiceMouseY );
		}
		renderSystem->SetUseUIViewportFor2D( viewport );
		return;
	}
	const idStr prefix = va( "team%d_", siegePageSide );
	for ( int i = 0; i < 6; i++ ) {
		const bool active = i == siegePageClass;
		const int  slot	  = active ? siegePageSlot : SiegeMenuSlotJK3MP( map, siegePageSide, i, 0 );
		const int  x	  = 328 + i * 51;
		jkxClassicMatchHud::Text( common->GetLocalizedString( va( "#str_%d", 91206803 + i ) ), x + 22, 159, 49,
								  active ? gold : blue, .85f );
		if ( !slot ) {
			continue;
		}
		const idStr key	 = prefix + va( "class%d_", slot );
		const idStr base = va( "siege%d_class%d_", siegePageSide, slot );
		if ( idStr::Icmp( map.GetString( base + "name" ), menu.GetString( key + "name" ) ) ) {
			continue;
		}
		const bool hover = voicePointer && jkx::SiegeClassHitJK3MP( voiceMouseX, voiceMouseY ) == i;
		SiegePictureJK3MP( menu.GetString( key + ( active ? "portrait" : "icon" ), menu.GetString( key + "icon" ) ), x,
						   active ? 162 : 165, 45, 45, active || hover ? colorWhite : dim );
		int count = 0;
		for ( int client = 0; client < gameLocal.numClients; ++client ) {
			idPlayer *player = gameLocal.GetClientByNum( client );
			if ( !player ) {
				continue;
			}
			const int side	 = player->team == TEAM_MARINE ? 1 : player->team == TEAM_STROGG ? 2 : 0;
			const int chosen = jkx::SiegeRosterSlotJK3MP( player->spectating, side, siegePageSide,
														  player->spawnArgs.GetInt( "siege_class_side" ),
														  player->spawnArgs.GetInt( "siege_class_slot" ),
														  map.GetInt( va( "siege%d_classCount", siegePageSide ) ) );
			if ( chosen && map.GetInt( va( "siege%d_class%d_playerClass", siegePageSide, chosen ), "-1" ) ==
							   jkx::SiegeButtonClassJK3MP( i ) ) {
				++count;
			}
		}
		jkxClassicMatchHud::Text( va( "%d", count ), x + 22, 216, 44, colorWhite, 1 );
		if ( active ) {
			const char *fields[] = { "maxHealth", "maxArmor", "speed" };
			for ( int stat = 0; stat < 3; ++stat ) {
				const char *value =
					stat == 2 ? menu.GetString( key + fields[ stat ] ) : map.GetString( base + fields[ stat ] );
				jkxClassicMatchHud::Text(
					va( "%s %s", common->GetLocalizedString( va( "#str_%d", 91206900 + stat ) ), value ),
					377 + 104 * stat, 240, 100, blue, 1 );
			}
		}
	}
	const int footer = voicePointer ? jkx::SiegeFooterJK3MP( voiceMouseX, voiceMouseY ) : 0;
	jkxClassicMatchHud::Text( common->GetLocalizedString( "#str_91206809" ), 400, 467, 145,
							  footer == 1 ? colorWhite : gold, 1.1f );
	jkxClassicMatchHud::Text( common->GetLocalizedString( "#str_91206810" ), 555, 467, 145,
							  footer == 2 ? colorWhite : gold, 1.1f );
	if ( voicePointer ) {
		jkx::DrawMenuCursor( true, true, voiceMouseX, voiceMouseY );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
