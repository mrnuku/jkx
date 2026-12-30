// Copyright (C) 2026 JKX
#include "SiegeMenu.h"
#include "../../hud/ControlTypeface.h"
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

// A class can only be offered when its server slot and local presentation
// agree. A filtered or incomplete roster must not leave a blank button
// accepting a different kit than the one the player previewed.
static bool SiegeClassAvailableJK3MP( const idDict &map, const idDict &menu, int side, int slot ) {
	if ( slot < 1 || slot > 16 || map.GetInt( va( "siege%d_class%d_index", side, slot ), "-1" ) < 0 ) {
		return false;
	}
	const char *name = map.GetString( va( "siege%d_class%d_name", side, slot ) );
	return *name && !idStr::Icmp( name, menu.GetString( va( "team%d_class%d_name", side, slot ) ) );
}

static int SiegeMenuSlotJK3MP( const idDict &map, const idDict &menu, int side, int button, int after ) {
	// BG_GetUIPortraitFile counts within the requested base class. The
	// class buttons in siege_class.menu are not in the enum's order.
	const int count = map.GetInt( va( "siege%d_classCount", side ) );
	if ( count < 1 || count > 16 || button < 0 || button >= 6 ) {
		return 0;
	}
	for ( int n = 0; n < count; ++n ) {
		const int slot = ( after + n ) % count + 1;
		if ( map.GetInt( va( "siege%d_class%d_playerClass", side, slot ), "-1" ) ==
				 jkx::SiegeButtonClassJK3MP( button ) &&
			 SiegeClassAvailableJK3MP( map, menu, side, slot ) ) {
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
	return jkx::MenuRect( voiceMouseX, voiceMouseY, 80, 456, 150, 24 );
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
		if ( map && SiegeMenuSlotJK3MP( *map, menu, siegePageSide, button, 0 ) ) {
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

static void SelectSiegeSideJK3MP( const idDict &map, const idDict &menu, int side ) {
	ResetSiegeScrollJK3MP( );
	siegePageSide		   = side;
	siegeGoalSide		   = side;
	siegePageGoal		   = 1;
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	const char	   *choice = player && !player->spectating && player->spawnArgs.GetInt( "siege_class_side" ) == side
								 ? player->spawnArgs.GetString( "siege_class" )
								 : cvarSystem->GetCVarString( "siegeclass" );
	int				slot   = jkx::FindSiegeClassJK3MP( map, side, choice );
	if ( !SiegeClassAvailableJK3MP( map, menu, side, slot ) ) {
		slot = 0;
	}
	siegePageClass = -1;
	siegePageSlot  = 0;
	for ( int i = 0; i < 6; ++i ) {
		const int first = SiegeMenuSlotJK3MP( map, menu, side, i, 0 );
		if ( first && !siegePageSlot ) {
			siegePageClass = i;
			siegePageSlot  = first;
		}
		if ( slot &&
			 map.GetInt( va( "siege%d_class%d_playerClass", side, slot ), "-1" ) == jkx::SiegeButtonClassJK3MP( i ) ) {
			siegePageClass = i;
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
	static const char *const keys[] = { "backdrop", "mappic", "scrollbar_thumb" };
	for ( int i = 0; i < ( objectives ? 2 : 3 ); ++i ) {
		const char		 *material = i == 0		? "jk3/hud/menu_box_ingame"
									 : i == 1	? page->GetString( "map" )
									 : briefing ? "jk3/hud/player/menu_blendbox"
												: "jk3/saber_menu/scrollbar_thumb";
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
	const idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !map || !local ) {
		CloseVoiceJK3MP( );
		return;
	}
	SelectSiegeSideJK3MP( *map, *page, local->team == TEAM_STROGG ? 2 : 1 );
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

// The objective lists are sparse and numbered separately for each team.
// The read-only page exposes both columns. A class preview only scrolls
// the selected column and must never change the pending team or class.
static void StepSiegeObjectiveJK3MP( const idDict &menu, bool previous, bool switchColumn ) {
	const int count = siegeObjectivesOnly && !switchColumn ? 16 : 8;
	const int start = ( count == 16 ? ( siegeGoalSide - 1 ) * 8 : 0 ) + siegePageGoal - 1;
	for ( int i = 0; i < count; ++i ) {
		const int distance = switchColumn ? i : i + 1;
		const int row	   = ( start + count + ( previous ? -distance : distance ) ) % count;
		const int side	   = count == 16 ? row / 8 + 1 : switchColumn ? 3 - siegeGoalSide : siegeGoalSide;
		const int goal	   = row % 8 + 1;
		if ( menu.FindKey( va( "team%d_obj%d_desc", side, goal ) ) ) {
			if ( side != siegeGoalSide || goal != siegePageGoal ) {
				ArenaMenuSoundMP( "menuroam" );
			}
			siegeGoalSide = side;
			siegePageGoal = goal;
			return;
		}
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
	const bool wheel = key == K_MWHEELUP || key == K_MWHEELDOWN;
	const bool left	 = key == K_LEFTARROW || key == K_KP_LEFTARROW || key == K_JOY11;
	const bool right = key == K_RIGHTARROW || key == K_KP_RIGHTARROW || key == K_JOY12;
	const bool up	 = key == K_UPARROW || key == K_KP_UPARROW || key == K_JOY9;
	const bool down	 = key == K_DOWNARROW || key == K_KP_DOWNARROW || key == K_JOY10;
	if ( siegeBriefing ) {
		const int hit = jkx::BriefingHitJK3MP( voiceMouseX, voiceMouseY );
		if ( enter || key == K_MOUSE2 || ( click && hit < 0 ) ) {
			CloseVoiceJK3MP( );
		} else if ( click && SecondaryGoalJK3MP( *menu, hit ) ) {
			siegePageGoal = hit;
		} else if ( key == K_TAB || wheel || left || right || up || down ) {
			const bool previous = left || up || key == K_MWHEELUP;
			if ( !wheel ) {
				voicePointer = false;
			}
			const int start = siegePageGoal ? siegePageGoal - 1 : previous ? 0 : 6;
			for ( int i = 1; i <= 7; ++i ) {
				const int goal = ( start + 7 + ( previous ? -i : i ) ) % 7 + 1;
				if ( SecondaryGoalJK3MP( *menu, goal ) ) {
					if ( goal != siegePageGoal ) {
						ArenaMenuSoundMP( "menuroam" );
					}
					siegePageGoal = goal;
					break;
				}
			}
		}
		return;
	}
	if ( siegeObjectivesOnly ) {
		// ingame_objectives is read-only. Never pass input to the class pickers behind it.
		if ( enter || key == K_MOUSE2 || ( click && ( SiegeDoneHitJK3MP( ) || voiceMouseX >= 322 ) ) ) {
			ArenaMenuSoundMP( "button1" );
			CloseVoiceJK3MP( );
		} else if ( key == K_TAB || wheel || left || right || up || down ) {
			if ( !wheel ) {
				voicePointer = false;
			}
			if ( !( ( left && siegeGoalSide == 1 ) || ( right && siegeGoalSide == 2 ) ) ) {
				StepSiegeObjectiveJK3MP( *menu, up || key == K_MWHEELUP, left || right );
			}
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
	const idDict *mapDecl = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	if ( !mapDecl ) {
		CloseVoiceJK3MP( );
		return;
	}
	const idDict &map	 = *mapDecl;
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
			SelectSiegeSideJK3MP( map, *menu, targetSide );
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
	} else if ( key == K_TAB || up || down ) {
		voicePointer = false;
		ArenaMenuSoundMP( "menuroam" );
		SelectSiegeSideJK3MP( map, *menu, 3 - siegePageSide );
		return;
	} else if ( key >= '1' && key <= '6' ) {
		button = key - '1';
	} else if ( left || right ) {
		const int step = left ? 5 : 1;
		for ( int n = 1; n <= 6; ++n ) {
			button = ( siegePageClass + step * n ) % 6;
			if ( SiegeMenuSlotJK3MP( map, *menu, siegePageSide, button, 0 ) ) {
				break;
			}
		}
	} else if ( wheel ) {
		StepSiegeObjectiveJK3MP( *menu, key == K_MWHEELUP, false );
		return;
	}
	if ( button >= 0 ) {
		const int slot =
			SiegeMenuSlotJK3MP( map, *menu, siegePageSide, button, button == siegePageClass ? siegePageSlot : 0 );
		if ( slot ) {
			ArenaMenuSoundMP( key == K_MOUSE1 ? "button1" : "menuroam" );
			ResetSiegeScrollJK3MP( );
			voicePointer   = key == K_MOUSE1;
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

static void BindSiegeImageJK3MP( const idStr &key, const char *name ) {
	const idMaterial *image = name && *name ? declManager->FindMaterial( name, false ) : nullptr;
	siegeDocument->SetStateString( key, image && image->GetState( ) != DS_DEFAULTED ? va( "q4-decl/%s", name ) : "" );
}

static void BindSiegeMarkerJK3MP( const idStr &key, const idDict &menu, const idStr &goal, const char *image ) {
	const idVec4 rect = menu.GetVec4( goal + "rect", "0 0 0 0" );
	BindSiegeImageJK3MP( key, rect.z > 0 && rect.w > 0 ? menu.GetString( goal + image ) : "" );
	siegeDocument->SetStateFloat( key + "X", rect.x );
	siegeDocument->SetStateFloat( key + "Y", rect.y );
	siegeDocument->SetStateFloat( key + "W", rect.z );
	siegeDocument->SetStateFloat( key + "H", rect.w );
}

struct siegeCaptionsJK3MP_t {
	const controlTypeface_t title{ true };
	const controlTypeface_t body{ true, "profont" };
	const float				scale	 = idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	const char			   *language = cvarSystem->GetCVarString( "sys_lang" );
	const bool				unspaced = !idStr::Icmp( language, "japanese" ) || !idStr::Icmp( language, "chinese" ) ||
									   !idStr::Icmp( language, "taiwanese" ) || !idStr::Icmp( language, "thai" );

	float Size( const controlTypeface_t &font, float height ) const {
		// Adjacent rows share their edges. User scaling must not consume the next row.
		return Min( height * scale, height / font.ratio );
	}

	void Bind( const idStr &key, const char *text, float width, float height = 15, bool menu = false ) const {
		const controlTypeface_t &font = menu ? body : title;
		siegeDocument->SetStateString( key, text );
		siegeDocument->SetStateFloat( key + "Size", font.Fit( text, width, Size( font, height ) ) );
	}

	jkx::scrollLineMP_t Line( const idStr &text, int &cursor, int width, bool menu ) const {
		const controlTypeface_t &font	 = menu ? body : title;
		const float				 pixels	 = font.Pixels( Size( font, menu ? 13.f : 14.25f ) );
		float					 advance = 0;
		return jkx::ScrollLineJK3MP( text, cursor, unspaced, width, [ & ]( int, int &at, unsigned int &ch ) {
			const int before = at;
			at += Max( 1, LangDict_DecodeUtf8( text.c_str( ) + at, text.Length( ) - at, ch ) );
			advance += Max( 0.f, font.Advance( idStr( text, before, at ) ) );
			return ( advance * pixels + 2 ) / font.px;
		} );
	}
};

static void SiegeDescriptionJK3MP( const siegeCaptionsJK3MP_t &captions, const idStr &key, const char *token,
								   int width ) {
	idStr text = *token ? common->GetLocalizedString( token ) : "";
	text.RemoveColors( );
	int cursor = 0;
	for ( int row = 0; row < 5; ++row ) {
		// These are fixed captions, unlike the scrolling class description. Fit
		// the remaining text on the last line even if the translation is long.
		const jkx::scrollLineMP_t line = captions.Line( text, cursor, width, false );
		idStr					  value( text, line.start, row == 4 ? text.Length( ) : line.end );
		value.Replace( "\n", " " );
		value.Replace( "\r", " " );
		captions.Bind( key + va( "%d", row ), value, width, 14.25f );
	}
}

// siege_class.menu uses the fourth menu face (arialnb), scale 1, line height 13.
// Cache byte ranges only, never pointers into a translated string or a font declaration.
static void SiegeClassDescriptionJK3MP( const siegeCaptionsJK3MP_t &captions, const char *token ) {
	if ( !uiManager || !renderSystem ) {
		return;
	}
	// siege_class.menu shows the scroll furniture with the class description,
	// including a short description that does not need to scroll.
	siegeDescriptionVisible = *token != 0;
	siegeDocument->SetStateBool( "description", siegeDescriptionVisible );
	idStr text = *token ? common->GetLocalizedString( token ) : "";
	text.RemoveColors( );
	static jkx::scrollLineMP_t lines[ 256 ];
	static idStr			   previous;
	static idStr			   previousPath;
	static int				   count;
	static float			   previousScale;
	static bool				   previousUnspaced;
	const float				   scale = captions.body.Pixels( captions.Size( captions.body, 13 ) ) / captions.body.px;
	if ( previous != text || previousScale != scale || previousUnspaced != captions.unspaced ||
		 previousPath != captions.body.path ) {
		previous		 = text;
		previousScale	 = scale;
		previousUnspaced = captions.unspaced;
		previousPath	 = captions.body.path;
		count			 = 0;
		for ( int cursor = 0; cursor < text.Length( ) && count < 256; ) {
			lines[ count++ ] = captions.Line( text, cursor, jkx::siegeDescriptionWidth, true );
		}
	}
	siegeScrollLimit = jkx::SiegeScrollLimitJK3MP( count );
	siegeFirstLine	 = jkx::SiegeScrollPositionJK3MP( siegeFirstLine, siegeScrollLimit );
	// Position the retained thumb after wrapping so a class change and its
	// first paint agree even if the previous description occupied several pages.
	siegeCapture.Repeat( gameLocal.realClientTime, voiceMouseX, voiceMouseY, siegeScrollLimit, siegeFirstLine );
	siegeDocument->SetStateFloat( "thumb", siegeCapture.DrawThumb( voiceMouseY, siegeFirstLine, siegeScrollLimit ) );
	for ( int row = 0; row < jkx::siegeDescriptionRows; ++row ) {
		idStr value;
		if ( siegeFirstLine + row < count ) {
			const jkx::scrollLineMP_t &line = lines[ siegeFirstLine + row ];
			value							= idStr( text, line.start, line.end );
		}
		captions.Bind( va( "description%d", row ), value, jkx::siegeDescriptionWidth, 13, true );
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

static void BindSiegeFeedLabelsJK3MP( const siegeCaptionsJK3MP_t &captions, const idDict &menu,
									  const idStr &selected ) {
	// UI_FeederItemImage maps power ranks to the visible slots after horizontal scrolling.
	const jkx::siegeFeedJK3MP_t &powers = siegeFeeds[ 2 ];
	for ( int slot = 0; slot < 9; ++slot ) {
		const int index = powers.first + slot;
		const int level = index < powers.count ? menu.GetInt( selected + va( "force%d_level", index ) ) : 0;
		captions.Bind( va( "rank%d", slot ), level > 0 ? va( "%d", level ) : "", 10, 6.5f, true );
	}
	const int hover = voicePointer ? jkx::SiegeFeedHitJK3MP( voiceMouseX, voiceMouseY ) : -1;
	const char *token =
		hover >= 0 && siegeFeeds[ hover ].count ? menu.GetString( va( "%sLabel", siegeFeedKeys[ hover ] ) ) : "";
	captions.Bind( "feedHint", *token ? common->GetLocalizedString( token ) : "", 312, 13, true );
}

static void BindSiegeBriefingJK3MP( const siegeCaptionsJK3MP_t &captions, const idDict &menu ) {
	siegeDocument->SetStateInt( "briefHover", voicePointer ? jkx::BriefingHitJK3MP( voiceMouseX, voiceMouseY ) : 0 );
	siegeDocument->SetStateInt( "briefSelected", siegePageGoal );
	for ( int goal = 1; goal <= 7; ++goal ) {
		const bool secondary = SecondaryGoalJK3MP( menu, goal );
		siegeDocument->SetStateBool( va( "secondary%d", goal ), secondary );
		captions.Bind( va( "secondaryLabel%d", goal ), secondary ? va( "%d", goal ) : "", 22, 16.5f );
	}
	const int slots[] = { siegePrimary, siegePageGoal };
	for ( int i = 0; i < 2; ++i ) {
		const idStr goal = va( "team%d_obj%d_", siegePageSide, slots[ i ] );
		const char *label = common->GetLocalizedString( i ? "#str_91206818" : "#str_91206816" );
		captions.Bind( va( "briefTitle%d", i ), label, 194, 16 );
		captions.Bind( va( "caption%d", i ), slots[ i ] ? label : "", 192, 12 );
		const char *pic = slots[ i ] ? menu.GetString( goal + "pic" ) : "";
		siegeDocument->SetStateBool( va( "pic%d", i ), *pic != 0 );
		BindSiegeImageJK3MP( va( "photo%d", i ), pic );
		SiegeDescriptionJK3MP( captions, va( "brief%d_", i ), slots[ i ] ? menu.GetString( goal + "desc" ) : "", 402 );
		BindSiegeMarkerJK3MP( va( "pin%d", i ), menu, goal, "icon" );
	}
	captions.Bind( "accept", common->GetLocalizedString( "#str_91206810" ), 295, 18 );
}

static void BindSiegeObjectivesJK3MP( const siegeCaptionsJK3MP_t &captions, const idDict &menu ) {
	const idStr selected = va( "team%d_obj%d_", siegeGoalSide, siegePageGoal );
	SiegeDescriptionJK3MP( captions, "goalLine", menu.GetString( selected + "desc" ), 190 );
	BindSiegeImageJK3MP( "goalPhoto", menu.GetString( selected + "pic" ) );
	siegeDocument->SetStateInt( "goalSide", siegeGoalSide );
	siegeDocument->SetStateInt( "goalNumber", siegePageGoal );
	bool complete = false;
	for ( int side = 1; side <= 2; ++side ) {
		const idStr prefix	  = va( "team%d_", side );
		const int	completed = cvarSystem->GetCVarInteger( va( "g_siegeObjectives%d", side ) );
		BindSiegeImageJK3MP( prefix + "icon", menu.GetString( prefix + "icon" ) );
		siegeDocument->SetStateInt( prefix + "hover",
									voicePointer ? jkx::SiegeObjectiveHitJK3MP( side, voiceMouseX, voiceMouseY ) : 0 );
		for ( int n = 1; n <= 8; ++n ) {
			const idStr goal = prefix + va( "obj%d_", n );
			const bool	exists = menu.FindKey( goal + "desc" ) != nullptr;
			const bool	done   = exists && ( completed & ( 1 << ( n - 1 ) ) ) != 0;
			siegeDocument->SetStateBool( goal + "exists", exists );
			siegeDocument->SetStateBool( goal + "done", done );
			captions.Bind( goal + "label", exists ? va( "%d", n ) : "", 23, 21 );
			if ( side == siegeGoalSide ) {
				const bool	highlighted = siegePageGoal == n;
				const idStr key			= va( "pin%d", n );
				if ( exists ) {
					BindSiegeMarkerJK3MP( key, menu, goal, jkx::SiegeObjectiveImageJK3MP( done, highlighted ) );
				} else {
					BindSiegeImageJK3MP( key, "" );
				}
				complete |= highlighted && done;
			}
		}
	}
	// Both menus set obj_minidesc on open and on selection. Even the
	// first objective replaces the initial Primary Mission Objective text.
	captions.Bind( "goalTitle", common->GetLocalizedString( va( "#str_%d", 91206910 + siegePageGoal - 1 ) ), 300, 14 );
	if ( siegeObjectivesOnly ) {
		captions.Bind( "complete", complete ? common->GetLocalizedString( "#str_91206817" ) : "", 106, 13.5f );
		captions.Bind( "accept", common->GetLocalizedString( "#str_91210700" ), 150 );
		siegeDocument->SetStateBool( "acceptHover", voicePointer && SiegeDoneHitJK3MP( ) );
	}
}

static void BindSiegeClassesJK3MP( const siegeCaptionsJK3MP_t &captions, const idDict &menu, const idDict &map ) {
	const idStr	  selected = va( "team%d_class%d_", siegePageSide, siegePageSlot );
	const bool	  valid	   = SiegeClassAvailableJK3MP( map, menu, siegePageSide, siegePageSlot );
	siegeDocument->SetStateBool( "acceptEnabled", valid );
	BindSiegeFeedsJK3MP( menu, selected, valid );
	const char *description = valid ? menu.GetString( selected + "desc" ) : "";
	if ( siegeItemFeed >= 0 && siegeFeeds[ siegeItemFeed ].count ) {
		description = menu.GetString(
			selected + va( "%s%d_desc", siegeFeedKeys[ siegeItemFeed ], siegeFeeds[ siegeItemFeed ].choice ) );
	}
	SiegeClassDescriptionJK3MP( captions, description );
	BindSiegeFeedLabelsJK3MP( captions, menu, selected );
	captions.Bind( "joinTitle", common->GetLocalizedString( "#str_91206801" ), 300, 11.9f );
	captions.Bind( "classTitle", common->GetLocalizedString( "#str_91206802" ), 300, 11.9f );
	for ( int i = 0; i < 2; ++i ) {
		const bool focus = siegeAction == ( i ? jkx::teamRequestMP_t::AUTO : jkx::teamRequestMP_t::SPECTATOR );
		siegeDocument->SetStateBool( va( "action%dFocus", i ), focus );
		captions.Bind( va( "action%d", i ), common->GetLocalizedString( i ? "#str_91206812" : "#str_91206811" ), 112,
					   12.75f );
		captions.Bind( va( "team%d_name", i + 1 ),
					   common->GetLocalizedString( menu.GetString( va( "team%d_name", i + 1 ) ) ), 96, 14.7f );
	}
	siegeDocument->SetStateInt( "side", siegePageSide );
	siegeDocument->SetStateInt( "sideHover", voicePointer ? jkx::SiegeSideHitJK3MP( voiceMouseX, voiceMouseY ) : 0 );
	siegeDocument->SetStateInt( "selectedClass", valid ? siegePageClass : -1 );
	siegeDocument->SetStateInt( "classHover", voicePointer ? jkx::SiegeClassHitJK3MP( voiceMouseX, voiceMouseY ) : -1 );
	const idStr prefix = va( "team%d_", siegePageSide );
	for ( int i = 0; i < 6; i++ ) {
		const bool active = i == siegePageClass;
		const int  slot = active ? ( valid ? siegePageSlot : 0 ) : SiegeMenuSlotJK3MP( map, menu, siegePageSide, i, 0 );
		siegeDocument->SetStateBool( va( "class%dEnabled", i ), slot != 0 );
		captions.Bind( va( "class%d", i ), common->GetLocalizedString( va( "#str_%d", 91206803 + i ) ), 49, 12.75f );
		const idStr key	 = prefix + va( "class%d_", slot );
		if ( !slot ) {
			BindSiegeImageJK3MP( va( "portrait%d", i ), "" );
			captions.Bind( va( "count%d", i ), "", 44 );
			continue;
		}
		BindSiegeImageJK3MP( va( "portrait%d", i ),
							 menu.GetString( key + ( active ? "portrait" : "icon" ), menu.GetString( key + "icon" ) ) );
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
		captions.Bind( va( "count%d", i ), va( "%d", count ), 44 );
	}
	const char *fields[] = { "maxHealth", "maxArmor", "speed" };
	for ( int stat = 0; stat < 3; ++stat ) {
		const char *value =
			stat == 2 ? menu.GetString( selected + fields[ stat ] )
					  : map.GetString( va( "siege%d_class%d_%s", siegePageSide, siegePageSlot, fields[ stat ] ) );
		captions.Bind(
			va( "stat%d", stat ),
			valid ? va( "%s %s", common->GetLocalizedString( va( "#str_%d", 91206900 + stat ) ), value ) : "", 100 );
	}
	siegeDocument->SetStateInt( "footer", voicePointer ? jkx::SiegeFooterJK3MP( voiceMouseX, voiceMouseY ) : 0 );
	captions.Bind( "cancel", common->GetLocalizedString( "#str_91206809" ), 145, 16.5f );
	captions.Bind( "accept", common->GetLocalizedString( "#str_91206810" ), 145, 16.5f );
}

static void RedrawSiegeJK3MP( bool viewport ) {
	siegeDocument->StateChanged( gameLocal.realClientTime );
	siegeDocument->Redraw( gameLocal.realClientTime );
	if ( voicePointer ) {
		renderSystem->SetUseUIViewportFor2D( false );
		jkx::DrawMenuCursor( true, true, voiceMouseX, voiceMouseY );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

bool jkx::OpenSiegeRoundJK3MP( const char *message ) {
	if ( gameLocal.GameVariant( ) != gameVariant_t::JK3MP || !jkxClassicHud::MultiplayerActive( ) ||
		 !ArenaMenuAvailableMP( ) ) {
		return false;
	}
	idUserInterface *page = uiManager->FindGui( "guis/hud/classic_round.rui", true, true );
	if ( !page ) {
		return false;
	}
	CloseForceMenuMP( );
	CloseVoiceJK3MP( );
	siegeDocument = page;
	siegeDocument->SetStateString( "title", common->GetLocalizedString( "#str_91130335" ) );
	siegeDocument->SetStateString( "message", message );
	siegeDocument->SetStateString( "okay", common->GetLocalizedString( "#str_91206810" ) );
	voiceMouseX	 = 318;
	voiceMouseY	 = 388;
	voicePointer = false;
	siegeRound	 = true;
	ui_voiceMenu.SetBool( true );
	usercmdGen->InhibitUsercmd( INHIBIT_VOICE_MENU, true );
	return true;
}

static bool SiegeRoundHitJK3MP( ) {
	return jkx::MenuRect( voiceMouseX, voiceMouseY, 276, 375, 85, 26 );
}

static void SiegeRoundInputJK3MP( int key ) {
	if ( key == K_ESCAPE || key == K_JOY4 || key == K_BACKSPACE ) {
		CloseVoiceJK3MP( );
	} else if ( key == K_ENTER || key == K_KP_ENTER || key == K_JOY3 || ( key == K_MOUSE1 && SiegeRoundHitJK3MP( ) ) ) {
		ArenaMenuSoundMP( "button1" );
		CloseVoiceJK3MP( );
	} else if ( key == K_TAB || key == K_DOWNARROW || key == K_UPARROW ) {
		voicePointer = false;
	}
}

static void DrawSiegeRoundJK3MP( ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	siegeDocument->SetStateBool( "focus", !voicePointer || SiegeRoundHitJK3MP( ) );
	RedrawSiegeJK3MP( viewport );
}

static void DrawSiegePageJK3MP( const idDict &menu ) {
	const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	if ( !map ) {
		CloseVoiceJK3MP( );
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const siegeCaptionsJK3MP_t captions;
	// UI registers the font by name. The actual point sizes from the
	// font data are 17 for anewhope (3) and 20 for ergoec (2).
	captions.Bind( "objectives", common->GetLocalizedString( "#str_91206800" ), siegeBriefing ? 390 : 296, 15.3f );
	if ( siegeBriefing ) {
		BindSiegeBriefingJK3MP( captions, menu );
	} else {
		BindSiegeObjectivesJK3MP( captions, menu );
		if ( !siegeObjectivesOnly ) {
			BindSiegeClassesJK3MP( captions, menu, *map );
		}
	}
	RedrawSiegeJK3MP( viewport );
}
