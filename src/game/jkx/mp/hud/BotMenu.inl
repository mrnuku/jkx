#include "BotMenu.h"
#include "../ai/Bot.h"

static jkx::botMenu_t botChoice;

static const idDict *BotRosterMP( ) {
	if ( gameLocal.isClient || !gameLocal.isServer || !jkxBot::UsesRoster( ) || jkx::SiegeJK3MP( ) ||
		 !ArenaMenuAvailableMP( ) || jkx::CurrentForceMenuMP( ) || gameLocal.mpGame.IsManagedMatch( ) ||
		 !cvarSystem->GetCVarBool( "bot_enable" ) ) {
		return NULL;
	}
	const bool	  academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const idDict *roster  = gameLocal.FindEntityDefDict( academy ? "jk3mp_roster" : "jk2mp_roster", false );
	return roster && roster->GetInt( "count" ) > 0 ? roster : NULL;
}

static void Cmd_BotMenu_f( const idCmdArgs &args ) {
	if ( ui_voiceMenu.GetBool( ) ) {
		return;
	}
	const idDict *roster = BotRosterMP( );
	if ( !roster ) {
		return;
	}
	if ( botChoice.name >= roster->GetInt( "count" ) ) {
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
		if ( !name.IsEmpty( ) && botManager.AddBot( name, botChoice.skill + 1, false, 0, team, NULL ) ) {
			jkxMultiplayerPlayer::LoadDeferredAfterAddBot( name );
		}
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
	renderSystem->DrawStretchPic(
		105, 40, 240, 128, 0, 0, 1, 1,
		declManager->FindMaterial( academy ? "jk3/hud/menu_box_ingame" : "jk2/hud/menu_box_ingame" ) );
	const idVec4 gold( 1, .682f, 0, 1 );
	const idVec4 muted( .5f, .5f, .5f, 1 );
	const int	 x = academy ? 187 : 167;
	for ( int i = 0; i < 3; ++i ) {
		const idVec4 &color = i == 1 && !gameLocal.IsTeamGame( ) ? muted
							  : i == voiceSelection || !academy	 ? colorWhite
																 : gold;
		const int	  y		= 59 + 30 * i;
		const char	 *value =
			i == 0 ? roster->GetString( va( "bot%d", botChoice.name ) )
			: i == 1
				? common->GetLocalizedString( botChoice.blue ? "#str_981140" : "#str_981139" )
				: common->GetLocalizedString( va( "#str_%d", ( academy ? 91205138 : 90000565 ) + botChoice.skill ) );
		jkxClassicMatchHud::Text( common->GetLocalizedString( va( "#str_%d", 981210 + i ) ), x, y, x - 107, color, 1.2f,
								  true );
		jkxClassicMatchHud::Text( value, x + 8, y, 335 - x, color, 1.2f, false, true );
	}
	if ( voiceSelection == 3 ) {
		renderSystem->SetColor( colorWhite );
		renderSystem->DrawStretchPic(
			125, 134, 200, 30, 0, 0, 1, 1,
			declManager->FindMaterial( academy ? "jk3/classic/menu_buttonback" : "jk2/classic/menu_buttonback" ) );
	}
	jkxClassicMatchHud::Text( common->GetLocalizedString( "#str_981213" ), academy ? 205 : 225, 151, 160,
							  voiceSelection == 3 ? colorWhite
							  : academy			  ? gold
												  : idVec4( .65f, .65f, 1, 1 ),
							  1.3f );
	if ( voicePointer ) {
		renderSystem->SetColor( colorWhite );
		renderSystem->DrawStretchPic( voiceMouseX - 2, voiceMouseY - 2, 4, 4, 0, 0, 1, 1,
									  declManager->FindMaterial( "_white" ) );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
