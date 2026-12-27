#include "Controls.h"
#include "MenuRect.h"

namespace jkx {
static idCVar	  ui_classicControls( "ui_classicControls", "0", CVAR_GAME | CVAR_ROM | CVAR_INTEGER,
									  "Movement bindings: 0 closed, -1 browsing, positive capture slot" );
static controls_t controls;

void CloseControls( ) {
	if ( !controls.document ) {
		return;
	}
	ui_classicControls.SetInteger( 0 );
	uiManager->DeAlloc( controls.document );
	controls = controls_t{ };
	// A loadout opened over this page inherits the same editor capture.
	if ( usercmdGen && !cvarSystem->GetCVarBool( "ui_forceMenu" ) ) {
		usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, false );
	}
}

static bool ControlsAvailable( ) {
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	return usercmdGen && player && player->health > 0 && !player->objectiveSystemOpen &&
		   gameLocal.gameTitle != TITLE_UNSET && cvarSystem->GetCVarBool( "ui_retained" ) && !gameLocal.inCinematic &&
		   !gameLocal.GetCamera( ) && !CurrentForceMenuMP( ) && !cvarSystem->GetCVarBool( "ui_voiceMenu" ) &&
		   !cvarSystem->GetCVarBool( "ui_campaignMenu" ) && ( !gameLocal.isMultiplayer || ArenaMenuAvailableMP( ) );
}

const controls_t *CurrentControls( ) {
	if ( controls.document && !ControlsAvailable( ) ) {
		CloseControls( );
	}
	return controls.document ? &controls : NULL;
}

static void BrowseControls( ) {
	controls.waiting = false;
	ui_classicControls.SetInteger( -1 );
	cmdSystem->BufferCommandText( CMD_EXEC_NOW, "classicKeyNames" );
}

static void OpenControls( ) {
	if ( controls.document || !ControlsAvailable( ) ) {
		return;
	}
	const bool	  academy = gameLocal.gameTitle == GAME_JK3;
	const char	 *title	  = academy ? "jk3" : "jk2";
	const idDict *page =
		gameLocal.FindEntityDefDict( va( "%s/hud/controls_%s", title, gameLocal.isMultiplayer ? "mp" : "sp" ), false );
	if ( !page || page->GetInt( "count" ) != ControlRows ) {
		return;
	}
	// A stale export must never redirect a physical key to another action.
	for ( int i = 0; i < ControlRows; ++i ) {
		if ( ControlRow( page->GetString( va( "row%d_command", i ) ) ) != i ) {
			return;
		}
	}
	idUserInterface *document = uiManager->FindGui( "guis/hud/classic_controls.rui", true, true );
	if ( !document ) {
		return;
	}
	static const char *const commonArt[]  = { "menu_box_ingame", "menu_blendbox", "menu_buttonback2", NULL };
	static const char *const outcastArt[] = { "menu1", "menu3", "menu4", "menu_box1", "menu_line", NULL };
	static const char *const academyArt[] = { "jediacademy",		  "main_background",  "main_centerblue",
											  "menu_boxes_left",	  "menu_boxes_right", "menu_side_text",
											  "menu_side_text_right", "menu_side_text_b", NULL };
	for ( int group = 0; group < 2; ++group ) {
		const char *const *images = group == 0 ? commonArt : academy ? academyArt : outcastArt;
		for ( int i = 0; images[ i ]; ++i ) {
			const idMaterial *image = declManager->FindMaterial( va( "%s/controls/%s", title, images[ i ] ), false );
			if ( !image || image->GetState( ) == DS_DEFAULTED || !image->ImageName( ) || !*image->ImageName( ) ) {
				common->Warning( "Missing %s controls image %s", title, images[ i ] );
				uiManager->DeAlloc( document );
				return;
			}
			document->SetStateString( images[ i ], image->ImageName( ) );
		}
	}
	controls.page		 = page;
	controls.document	 = document;
	controls.academy	 = academy;
	controls.multiplayer = gameLocal.isMultiplayer;
	controls.x			 = 320;
	controls.y			 = 240;
	document->SetStateBool( "academy", academy );
	document->SetStateBool( "multiplayer", controls.multiplayer );
	usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, true );
	BrowseControls( );
}

static int ControlHit( ) {
	for ( int i = -4; i < ControlRows; ++i ) {
		if ( i == -2 ) {
			continue;
		}
		const char	*key  = i == -4	  ? "back_rect"
							: i == -3 ? "resume_rect"
							: i == -1 ? "movement_rect"
									  : va( "row%d_rect", i );
		const idVec4 rect = controls.page->GetVec4( key, "0 0 0 0" );
		if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
			return i;
		}
	}
	return -2;
}

void ControlsCommand( const idCmdArgs &args ) {
	const char *op = args.Argv( 1 );
	if ( args.Argc( ) == 1 || !idStr::Icmp( op, "open" ) ) {
		OpenControls( );
		return;
	}
	if ( !CurrentControls( ) ) {
		return;
	}
	if ( !idStr::Icmp( op, "close" ) ) {
		CloseControls( );
		return;
	}
	if ( !idStr::Icmp( op, "release" ) ) {
		BrowseControls( );
		return;
	}
	if ( controls.waiting ) {
		return;
	}
	if ( !idStr::Icmp( op, "names" ) && args.Argc( ) >= 3 ) {
		const int row = atoi( args.Argv( 2 ) );
		if ( row >= 0 && row < ControlRows ) {
			idStr &names = controls.keys[ row ];
			names.Clear( );
			for ( int i = 3; i < args.Argc( ); ++i ) {
				if ( i > 3 ) {
					names += " ";
					names += common->GetLocalizedString( controls.page->GetString( "join_text" ) );
					names += " ";
				}
				names += args.Argv( i );
			}
			if ( names.IsEmpty( ) ) {
				names = "???";
			}
		}
		return;
	}
	if ( !idStr::Icmp( op, "move" ) ) {
		controls.pointer = true;
		controls.x		 = MenuCursor( controls.x, atoi( args.Argv( 2 ) ), 640 );
		controls.y		 = MenuCursor( controls.y, atoi( args.Argv( 3 ) ), 480 );
		controls.row	 = ControlHit( );
		return;
	}
	const bool up = !idStr::Icmp( op, "up" );
	if ( up || !idStr::Icmp( op, "down" ) ) {
		controls.pointer = false;
		controls.row	 = StepControl( controls.row, up ? -1 : 1 );
		return;
	}
	const bool click = !idStr::Icmp( op, "click" );
	if ( click ) {
		controls.row	  = ControlHit( );
		const idVec4 rect = controls.page->GetVec4( "rect" );
		if ( controls.row <= -3 ||
			 ( controls.multiplayer && !MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) ) {
			CloseControls( );
			return;
		}
	} else if ( idStr::Icmp( op, "enter" ) ) {
		return;
	}
	if ( controls.row >= 0 &&
		 ControlBinding( false, click ? controlKey_t::CLICK : controlKey_t::ENTER ) == controlAction_t::CAPTURE ) {
		controls.waiting = true;
		ui_classicControls.SetInteger( controls.row + 1 );
	}
}
}
