// Copyright (C) 2026 JKX
// Academy uses the same modal input owner as the arena Force editor.
// The two drafts are mutually exclusive. Escape and map shutdown discard both.
#include "SaberMenu.h"
#include "../weapon/SaberPreview.h"

static jkx::saberMenu_t saberDraft;
static bool				editingSabers;
static int				saberRow;
static bool				saberRejected;

const jkx::saberMenu_t *jkx::CurrentSaberMenuMP( int &row, bool &rejected ) {
	row		 = saberRow;
	rejected = saberRejected;
	return editingSabers ? &saberDraft : NULL;
}

static void OpenSaberEditorMP( const jkx::forceMenu_t *fromSetup = NULL ) {
	saberDraft.Open( );
	saberRow	  = 0;
	if ( fromSetup && fromSetup->pointer ) {
		saberDraft.pointer = true;
		saberDraft.mouseX  = fromSetup->mouseX;
		saberDraft.mouseY  = fromSetup->mouseY;
		int		  index;
		const int hit = saberDraft.Hit( index );
		if ( hit >= 0 ) {
			saberRow = hit;
			ArenaMenuSoundMP( "menuroam" );
		}
	}
	saberRejected = false;
	editingSabers = true;
	ui_forceMenu.SetBool( true );
	usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, true );
}

static void Cmd_SaberMenu_f( const idCmdArgs &args ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player && usercmdGen && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP ) {
		CampaignSaberCommand( *player, args );
		return;
	}
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !LoadoutAvailableMP( ) ) {
		if ( editingSabers ) {
			jkx::CloseForceMenuMP( );
		}
		return;
	}
	const char *action = args.Argv( 1 );
	if ( !editingSabers ) {
		if ( !jkx::CurrentForceMenuMP( ) && ( args.Argc( ) == 1 || !idStr::Icmp( action, "open" ) ) ) {
			OpenSaberEditorMP( );
		}
		return;
	}
	// Item_HandleKey stops the previous capture before dispatching a key.
	if ( idStr::Icmp( action, "move" ) ) {
		saberDraft.dragging = 0;
	}
	if ( !idStr::Icmp( action, "release" ) ) {
		return;
	}
	const bool click	 = !idStr::Icmp( action, "click" );
	const bool secondary = !idStr::Icmp( action, "secondary" );
	const bool move		 = !idStr::Icmp( action, "move" );
	const bool wheelUp	 = !idStr::Icmp( action, "wheelup" );
	const bool wheelDown = !idStr::Icmp( action, "wheeldown" );
	const bool up		 = !idStr::Icmp( action, "up" );
	const bool down		 = !idStr::Icmp( action, "down" );
	const bool pageUp	 = !idStr::Icmp( action, "pgup" );
	const bool pageDown	 = !idStr::Icmp( action, "pgdn" );
	bool	   cancel	 = args.Argc( ) == 1 || !idStr::Icmp( action, "cancel" ) || !idStr::Icmp( action, "escape" );
	bool	   selected	 = false;
	if ( move || click || secondary || wheelUp || wheelDown ) {
		if ( move ) {
			saberDraft.Move( atoi( args.Argv( 2 ) ), atoi( args.Argv( 3 ) ) );
			if ( saberDraft.dragging ) {
				return;
			}
		}
		int		  index;
		const int hit = saberDraft.Hit( index );
		if ( wheelUp || wheelDown ) {
			const int row  = saberDraft.pointer ? hit : saberRow;
			const int step = atoi( args.Argv( 2 ) ) ? 5 : 1;
			saberDraft.Scroll( row, wheelUp ? -step : step );
			return;
		}
		cancel = !move && jkx::SaberOutsideMP( saberDraft.mouseX, saberDraft.mouseY );
		if ( !cancel ) {
			if ( hit < 0 ) {
				return;
			}
			if ( saberRow != hit ) {
				ArenaMenuSoundMP( "menuroam" );
				saberRow = hit;
			}
			if ( move ) {
				return;
			}
			if ( ( hit == 1 || hit == 2 ) && saberDraft.mouseX > jkx::saberListMP_t::scrollbarX ) {
				const jkx::saberListMP_t list = saberDraft.List( hit );
				const int				 y	  = saberDraft.mouseY;
				if ( y < list.top + 16 ) {
					saberDraft.Scroll( hit, -1 );
				} else if ( y > list.top + list.height - 16 ) {
					saberDraft.Scroll( hit, 1 );
				} else if ( y < list.Thumb( ) || y >= list.Thumb( ) + 16 ) {
					saberDraft.Scroll( hit, y < list.Thumb( ) ? -list.Rows( ) : list.Rows( ) );
				} else if ( click && list.MaxScroll( ) ) {
					saberDraft.dragging = hit;
				}
				return;
			}
			if ( hit != 5 ) {
				selected = saberDraft.Select( hit, index );
				if ( !selected ) {
					return;
				}
			}
		}
	} else if ( !idStr::Icmp( action, "home" ) || !idStr::Icmp( action, "end" ) ) {
		saberDraft.NavigateHilt( saberRow, !idStr::Icmp( action, "home" ) ? jkx::saberListKey_t::Home
																		  : jkx::saberListKey_t::End );
		return;
	} else {
		if ( up || down || pageUp || pageDown ) {
			using key = jkx::saberListKey_t;
			selected  = saberDraft.NavigateHilt( saberRow, up		? key::Up
														   : down	? key::Down
														   : pageUp ? key::PageUp
																	: key::PageDown );
			if ( !selected && ( pageUp || pageDown ) ) {
				return;
			}
		}
		saberDraft.pointer = false;
	}
	const bool enter = !idStr::Icmp( action, "enter" );
	const bool apply =
		!cancel && ( !idStr::Icmp( action, "commit" ) || ( ( enter || click || secondary ) && saberRow == 5 ) );
	if ( apply || cancel ) {
		if ( apply && !saberDraft.Apply( ) ) {
			saberRejected = true;
			return;
		}
		if ( apply ) {
			ArenaMenuSoundMP( "button1" );
		}
		gameLocal.DPrintf( "Saber menu %s %s %s %d %d\n", apply ? "apply" : "cancel",
						   cvarSystem->GetCVarString( "saber1" ), cvarSystem->GetCVarString( "saber2" ),
						   cvarSystem->GetCVarInteger( "color1" ), cvarSystem->GetCVarInteger( "color2" ) );
		jkx::CloseForceMenuMP( );
	} else if ( !selected && ( up || down || !idStr::Icmp( action, "tab" ) ) ) {
		const int step = up ? 5 : 1;
		do {
			saberRow = ( saberRow + step ) % 6;
		} while ( saberDraft.Category( ) != 4 && ( saberRow == 2 || saberRow == 4 ) );
		ArenaMenuSoundMP( "menuroam" );
	} else if ( saberRow != 5 && ( enter || !idStr::Icmp( action, "left" ) || !idStr::Icmp( action, "right" ) ) ) {
		saberDraft.Cycle( saberRow, !idStr::Icmp( action, "left" ) ? -1 : 1 );
		selected = true;
	}
	if ( selected ) {
		saberRejected	= false;
		const char *cue = saberRow == 0 ? "choose_saber" : saberRow <= 2 ? "choose_hilt" : "choose_blade";
		soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, va( "jk3/saber_menu/%s", cue ) );
	}
}
