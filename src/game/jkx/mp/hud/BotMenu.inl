// Copyright (C) 2026 JKX
#include "BotMenu.h"
#include "../ai/Bot.h"

static jkx::botMenu_t botChoice;
static idCVar		  g_spSkill( "g_spSkill", "2", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT, "arena bot skill", 1, 5 );

static const idDict *BotRosterMP( bool menu = true ) {
	if ( gameLocal.isClient || !gameLocal.isServer || !jkxBot::UsesRoster( ) || jkx::SiegeJK3MP( ) ||
		 ( menu && ( !ArenaMenuAvailableMP( ) || jkx::CurrentForceMenuMP( ) ) ) || gameLocal.mpGame.IsManagedMatch( ) ||
		 !cvarSystem->GetCVarBool( "bot_enable" ) ) {
		return NULL;
	}
	const bool	  academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const idDict *roster  = gameLocal.FindEntityDefDict( academy ? "jk3mp_roster" : "jk2mp_roster", false );
	return roster && roster->GetInt( "count" ) > 0 ? roster : NULL;
}

static const char *BotNameMP( const idDict &roster, int number ) {
	if ( number < 0 || number >= roster.GetInt( "count" ) ) {
		return "";
	}
	return roster.GetString( va( "bot%d", number ) );
}

static int BotNumberMP( const idDict &roster, const char *name ) {
	const int count = roster.GetInt( "count" );
	for ( int i = 0; i < count; ++i ) {
		if ( !idStr::Icmp( BotNameMP( roster, i ), name ) || !idStr::Cmp( va( "%d", i ), name ) ) {
			return i;
		}
	}
	return -1;
}

static void AddMenuBotMP( const idStr &name, float skill, int team ) {
	if ( !name.IsEmpty( ) && botManager.AddBot( name, skill, false, 0, team, NULL ) ) {
		jkxMultiplayerPlayer::LoadDeferredAfterAddBot( name );
	}
}

static void Cmd_QuickBotsMP( const idCmdArgs &args ) {
	const idDict *roster = BotRosterMP( false );
	if ( !roster ) {
		return;
	}
	int limit = gameLocal.serverInfo.GetInt( "si_maxPlayers" );
	if ( args.Argc( ) > 1 ) {
		limit = idMath::ClampInt( 0, limit, atoi( args.Argv( 1 ) ) );
	}
	const int	count = roster->GetInt( "count" );
	// The host supplies the original slot limit when it reserves a seat.
	// Both this launch and an explicit ui_quickBots use the arena preference.
	const float skill = g_spSkill.GetFloat( );
	for ( int row = 1; row <= 8; ++row ) {
		for ( int side = 0; side < 2; ++side ) {
			const bool blue = side == 0;
			if ( !jkx::botMenu_t::Slot( row, blue, limit ) ) {
				return;
			}
			const int value = cvarSystem->GetCVarInteger( va( blue ? "ui_blueteam%d" : "ui_redteam%d", row ) );
			const int index = jkx::botMenu_t::RosterIndex( value, count );
			if ( index >= 0 ) {
				const int team = !gameLocal.IsTeamGame( ) ? TEAM_NONE : blue ? TEAM_STROGG : TEAM_MARINE;
				AddMenuBotMP( BotNameMP( *roster, index ), skill, team );
			}
		}
	}
}

static void Cmd_BotMenu_f( const idCmdArgs &args ) {
	if ( ui_voiceMenu.GetBool( ) ) {
		return;
	}
	const idDict *roster = BotRosterMP( );
	if ( !roster ) {
		return;
	}
	if ( args.Argc( ) > 1 ) {
		const int selected = BotNumberMP( *roster, args.Args( 1 ) );
		if ( selected < 0 ) {
			return;
		}
		botChoice.name = selected;
	} else if ( botChoice.name >= roster->GetInt( "count" ) ) {
		botChoice.name = 0;
	}
	botPicking	   = true;
	voiceSelection = 0;
	voiceMouseX	   = 225;
	voiceMouseY	   = 59;
	voicePointer   = false;
	ui_voiceMenu.SetBool( true );
	usercmdGen->InhibitUsercmd( INHIBIT_VOICE_MENU, true );
	ArenaMenuSoundMP( "menuroam" );
}

static void BotInputMP( const idCmdArgs &args, bool move ) {
	const idDict *roster = BotRosterMP( );
	const int	  key	 = move ? 0 : atoi( args.Argv( 2 ) );
	if ( !roster || key == K_ESCAPE || key == K_JOY4 || key == K_BACKSPACE ) {
		CloseVoiceJK3MP( );
		return;
	}
	const bool teams = gameLocal.IsTeamGame( );
	const bool click = key == K_MOUSE1 || key == K_MOUSE2;
	voicePointer	 = move || click;
	if ( voicePointer ) {
		const int hit = jkx::botMenu_t::Hit( voiceMouseX, voiceMouseY, teams );
		if ( hit < 0 ) {
			if ( hit == -2 && click ) {
				CloseVoiceJK3MP( );
			}
			return;
		}
		if ( hit != voiceSelection ) {
			voiceSelection = hit;
			ArenaMenuSoundMP( "menuroam" );
		}
		if ( move ) {
			return;
		}
	}
	const bool up = key == K_UPARROW || key == K_KP_UPARROW || key == K_JOY9 || key == K_MWHEELUP;
	if ( up || key == K_DOWNARROW || key == K_KP_DOWNARROW || key == K_JOY10 || key == K_MWHEELDOWN || key == K_TAB ) {
		voiceSelection = jkx::botMenu_t::Focus( voiceSelection, up ? -1 : 1, teams );
		ArenaMenuSoundMP( "menuroam" );
		return;
	}
	const bool activate = click || key == K_ENTER || key == K_KP_ENTER || key == K_JOY3;
	if ( voiceSelection == 3 ) {
		if ( !activate ) {
			return;
		}
		const idStr name = roster->GetString( va( "bot%d", botChoice.name ) );
		const int	team = !teams ? TEAM_NONE : botChoice.blue ? TEAM_STROGG : TEAM_MARINE;
		// Owner-draw skill is zero based. Only addBot converts it to the
		// server's one-based level. Keep names with spaces as a single value.
		ArenaMenuSoundMP( "button1" );
		CloseVoiceJK3MP( );
		AddMenuBotMP( name, botChoice.skill + 1, team );
		return;
	}
	const bool previous = key == K_MOUSE2 || key == K_LEFTARROW || key == K_JOY11;
	if ( activate || previous || key == K_RIGHTARROW || key == K_JOY12 ) {
		botChoice.Cycle( voiceSelection, previous ? -1 : 1, roster->GetInt( "count" ), teams );
		ArenaMenuSoundMP( "button1" );
	}
}

static void DrawBotMenuMP( ) {
	const idDict *roster = BotRosterMP( );
	if ( !roster ) {
		CloseVoiceJK3MP( );
		return;
	}
	const bool academy	= gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
	// Both ingame_addbot pages hide okButton on mouseExit even when
	// keyboard focus stays on OK after the pointer moves into a gap.
	const bool overButton = voicePointer ? jkx::botMenu_t::Hit( voiceMouseX, voiceMouseY, gameLocal.IsTeamGame( ) ) == 3
										 : voiceSelection == 3;
	DrawArenaPopupMP( true, overButton );
	const idVec4 pulse = colorWhite * jkx::MenuFocusPulse( gameLocal.realClientTime );
	const idVec4 gold( 1, .682f, 0, 1 );
	const idVec4 muted( .5f, .5f, .5f, 1 );
	const int	 x = jkx::botMenu_t::LabelEnd( academy );
	for ( int i = 0; i < 3; ++i ) {
		const idVec4 &color	  = i == 1 && !gameLocal.IsTeamGame( ) ? muted
								: i == voiceSelection			   ? pulse
								: !academy						   ? colorWhite
																   : gold;
		const int	  y		  = jkx::botMenu_t::RowTop( i );
		const char	 *caption = common->GetLocalizedString( va( "#str_%d", 981210 + i ) );
		const int	  left	  = jkx::botMenu_t::ValueLeft( academy, *caption != 0 );
		jkxClassicMatchHud::MenuLabel( caption, x, y, x - 108, color, 2, .9f, 30, 2 );
		const char *value =
			i == 0 ? roster->GetString( va( "bot%d", botChoice.name ) )
			: i == 1
				? common->GetLocalizedString( botChoice.blue ? "#str_981140" : "#str_981139" )
				: common->GetLocalizedString( va( "#str_%d", ( academy ? 91205138 : 90000565 ) + botChoice.skill ) );
		jkxClassicMatchHud::MenuLabel( value, left, y, 344 - left, color, 2, .9f, 30 );
	}
	jkxClassicMatchHud::MenuLabel( common->GetLocalizedString( "#str_981213" ), academy ? 206 : 226,
								   jkx::botMenu_t::RowTop( 3 ) + 2, academy ? 160 : 200,
								   voiceSelection == 3 ? pulse
								   : academy		   ? gold
													   : idVec4( .65f, .65f, 1, 1 ),
								   2, academy ? 1.f : .9f, 28, 1 );
	if ( voicePointer ) {
		renderSystem->SetColor( colorWhite );
		jkx::DrawMenuCursor( academy, true, voiceMouseX, voiceMouseY );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
