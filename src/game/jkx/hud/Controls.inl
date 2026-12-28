// Copyright (C) 2026 JKX
#include "Controls.h"
#include "MenuCursor.h"
#include "../../../idlib/LangDict.h"
#include "MenuRect.h"

namespace jkx {
static idCVar	  ui_classicControls( "ui_classicControls", "0", CVAR_GAME | CVAR_ROM | CVAR_INTEGER,
									  "Classic bindings: 0 closed, -1 browsing, -2 text entry, positive capture slot" );
static controls_t controls;
#include "ControlOptions.inl"
#include "SetupSound.inl"

bool ReadControlOption( const char *command, float &value ) {
	if ( !ControlOptionAvailable( command ) ) {
		return false;
	}
	value = ControlOptionValue( command );
	return true;
}

// controls.menu and ingamecontrols.menu describe the same input operations.
// Read the title's menu even at the front end, before a local player exists.
void CampaignControlOptions( idUserInterface &gui ) {
	const int title = gui.GetStateInt( "jk.bindTitle" );
	if ( title != 2 && title != 3 ) {
		return;
	}
	const bool	  academy = title == 3;
	const bool	  arena	  = gui.GetStateInt( "jk.arena" ) != 0;
	const idDict *page = gameLocal.FindEntityDefDict( va( "jk%d/hud/controls_%s", title, arena ? "mp" : "sp" ), false );
	if ( !page ) {
		return;
	}
	const int choice   = gui.GetStateInt( "jk.changeInput" );
	const int position = gui.GetStateInt( "jk.inputValue" );
	for ( int i = 0; i < 11; ++i ) {
		const idStr slot	  = i < 9 ? va( "joy%d", i ) : va( "prefs%d", i - 9 );
		const char *command	  = page->GetString( slot + "_command" );
		const char *type	  = page->GetString( slot + "_type" );
		float		value	  = 0.0f;
		const bool	available = ReadControlOption( command, value );
		gui.SetStateBool( va( "jk.available%d", i ), available );
		if ( !available ) {
			continue;
		}
		if ( choice == i + 1 || choice == -i - 1 ) {
			if ( MenuEqual( type, "slider" ) ) {
				const float scale = MenuEqual( command, "joy_threshold" ) ? 100.0f : 1.0f;
				if ( position >= page->GetFloat( slot + "_min" ) * scale &&
					 position <= page->GetFloat( slot + "_max" ) * scale ) {
					SetControlOption( command, position / scale );
				}
			} else if ( MenuEqual( type, "multi" ) ) {
				SetControlOption( command, ControlChoice( int( value ), academy, choice < 0 ) );
			} else if ( MenuEqual( type, "yesno" ) ) {
				SetControlOption( command, value == 0.0f ? 1.0f : 0.0f );
			}
			value = ControlOptionValue( command );
		}
		const float units = MenuEqual( command, "joy_threshold" ) ? value * 100.0f : value;
		gui.SetStateInt( va( "jk.input%d", i ), idMath::Ftoi( units + 0.5f ) );
	}
}

void CloseControls( ) {
	ReleaseMenuArt( );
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

static void StorageFrame( );
static void ProposalFrameMP( );
static void RulesFrameMP( );

const controls_t *CurrentControls( ) {
	if ( controls.document && !ControlsAvailable( ) ) {
		CloseControls( );
	}
	if ( controls.document && controls.storage.page ) {
		StorageFrame( );
	} else if ( controls.document && controls.popup == pausePopup_t::CALL_VOTE ) {
		ProposalFrameMP( );
	} else if ( controls.document && controls.rules.page ) {
		RulesFrameMP( );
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
	if ( !page || page->GetInt( "prefs_count" ) != 2 ) {
		return;
	}
	// Academy inserts the concussion rifle before rockets. Bind by the
	// exported command rather than applying a visual row number as an impulse.
	bool		seen[ ControlSlots ] = { };
	for ( int group = 0; group < ControlGroups; ++group ) {
		int count = ControlCount( group, academy, gameLocal.isMultiplayer );
		if ( group == 8 && count == 9 && page->GetInt( "joy_count" ) == 8 ) {
			count = 8;
		}
		if ( count > ControlLimit || page->GetInt( group ? va( "%s_count", controls_t::Prefix( group ) ) : "count" ) !=
										 count - ( group == 7 ? 2 : 0 ) ) {
			common->Warning( "Incomplete %s Classic controls group %d", title, group );
			return;
		}
		controls.group = group;
		for ( int i = 0; i < count; ++i ) {
			const idStr slot   = controls.Slot( i );
			if ( ControlPreference( group, i ) ) {
				if ( !page->FindKey( slot + "_command" ) || !page->FindKey( slot + "_type" ) ) {
					return;
				}
				controls.actions[ group ][ i ] = -1;
				continue;
			}
			const int action = ControlRow( page->GetString( slot + "_command" ) );
			if ( action < 0 || seen[ action ] || ( group == 0 && action != i ) ) {
				common->Warning( "Invalid %s binding at %s", title, slot.c_str( ) );
				return;
			}
			seen[ action ]				   = true;
			controls.actions[ group ][ i ] = action;
		}
	}
	controls.group			  = InitialControlTab( academy );
	idUserInterface *document = uiManager->FindGui( "guis/hud/classic_controls.rui", true, true );
	if ( !document ) {
		return;
	}
	static const char *const commonArt[]  = { "menu_box_ingame", "menu_blendbox", "menu_buttonback2", "menu_blendbox2",
											  "menu_buttonback", "slider",		  "sliderthumb",	  NULL };
	static const char *const outcastArt[] = { "menu1", "menu3", "menu4", "menu_box1", "menu_line", NULL };
	static const char *const academyArt[] = { "jediacademy",		  "main_background",  "main_centerblue",
											  "menu_boxes_left",	  "menu_boxes_right", "menu_side_text",
											  "menu_side_text_right", "menu_side_text_b", NULL };
	for ( int group = 0; group < 2; ++group ) {
		const char *const *images = group == 0 ? commonArt : academy ? academyArt : outcastArt;
		for ( int i = 0; images[ i ]; ++i ) {
			const bool panel =
				!idStr::Cmp( images[ i ], "menu_buttonback" ) || !idStr::Cmp( images[ i ], "menu_blendbox" );
			const idStr		  material = va( "%s/%s/%s", title, panel ? "hud/player" : "controls", images[ i ] );
			const idMaterial *image	   = declManager->FindMaterial( material, false );
			if ( !image || image->GetState( ) == DS_DEFAULTED || !image->ImageName( ) || !*image->ImageName( ) ) {
				common->Warning( "Missing %s controls image %s", title, images[ i ] );
				uiManager->DeAlloc( document );
				return;
			}
			document->SetStateString( images[ i ], image->GetNumStages( ) > 1 || !idStr::Cmp( images[ i ], "menu_line" )
													   ? va( "q4-decl/%s", material.c_str( ) )
													   : image->ImageName( ) );
		}
	}
	if ( !academy ) {
		static const char *const sweeps[] = { "menu2", "menu2b", "menu2r", "menu2br", NULL };
		for ( int i = 0; sweeps[ i ]; ++i ) {
			document->SetStateString( sweeps[ i ], va( "q4-decl/jk2/controls/%s", sweeps[ i ] ) );
		}
		const idVec3 origin = page->GetVector( "logo_origin" );
		const char	*model	= page->GetString( "logo_model" );
		document->SetStateBool( "hasLogo", *model != '\0' );
		document->SetStateString( "logoModel", model );
		document->SetStateFloat( "logoX", origin.x );
		document->SetStateFloat( "logoY", origin.y );
		document->SetStateFloat( "logoZ", origin.z );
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

// Both menus use the right edge of their right-aligned caption plus
// eight units. An Enter over the bar sets its value without a capture.
static bool ControlSlider( const idStr &slot, float &fraction, bool press ) {
	const idVec4 rect = controls.page->GetVec4( slot + "_rect" );
	const float	 left = rect.x + controls.page->GetFloat( slot + "_textalignx" ) + 8;
	if ( !ControlSliderHit( controls.x - left, controls.y - rect.y, fraction, controls.multiplayer, press,
							controls.dragging ) ) {
		return false;
	}
	fraction = ControlFraction( controls.x, left, left + ControlTrack( controls.multiplayer ) );
	return true;
}

#include "../mp/hud/Proposal.inl"
#include "../mp/hud/PauseArena.inl"

// Menus_HandleOOBClick runs onClose, never onESC or its deferred video
// action. A popup retains input even when its painted bounds are smaller.
static bool OutsideControls( const char *op, bool setup ) {
	if ( !MenuEqual( op, "click" ) && !MenuEqual( op, "rightclick" ) && !MenuEqual( op, "middleclick" ) ) {
		return false;
	}
	const idDict &page = *controls.page;
	const idVec4  rect = page.GetVec4( setup ? "setup_rect" : "rect" );
	return MenuDismiss( page.GetBool( setup ? "setup_outofboundsclick" : "outofboundsclick" ),
						page.GetBool( setup ? "setup_popup" : "popup" ), controls.x, controls.y, rect.x, rect.y, rect.z,
						rect.w );
}

// Item_SetFocus emits a local menu sound only on acquiring a new,
// selectable item. No simulation frame is required while SP is paused.
static void ControlFocusCue( int previous, int current, int none = -1 ) {
	if ( current == previous || current == none ) {
		return;
	}
	const idSoundShader *sound = declManager->FindSound(
		controls.academy ? "sound/jk3/interface/menuroam" : "sound/jk2/interface/menuroam", false );
	if ( sound ) {
		soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, sound->GetName( ) );
	}
}

#include "Pause.inl"
#include "../mp/hud/Rules.inl"

static void ControlsEscape( ) {
	if ( controls.pause && !controls.setup.page && controls.popup == pausePopup_t::CLOSED &&
		 !controls.storage.confirm ) {
		SetupCue( controls.storage.page ? va( "%s_onesc", controls.storage.Prefix( ) )
				  : controls.quit		? "quit_onesc"
										: "pause_onesc" );
	} else if ( !controls.pause && !controls.rules.page ) {
		SetupCue( "controls_onesc" );
		SetupCue( "controls_onclose" );
	}
	BackControls( );
}

static bool ControlEnabled( int row ) {
	const int button = ControlToolbarButtonSP( row );
	if ( button >= 0 ) {
		return !controls.multiplayer && ( button != 2 || controls.academy ) && PauseAvailable( button );
	}
	if ( row == -2 || row == -5 ) {
		return false;
	}
	const int tab = ControlTab( row );
	if ( tab >= 0 ) {
		return ControlCount( tab, controls.academy, controls.multiplayer ) > 0;
	}
	if ( row < 0 ) {
		return controls.page->FindKey( va( "%s_rect", controls.Slot( row ) ) ) != NULL;
	}
	if ( row >= controls.Count( ) ) {
		return false;
	}
	if ( ControlPreference( controls.group, row ) ) {
		const idStr slot = controls.Slot( row );
		return ControlOptionAvailable( controls.page->GetString( slot + "_command" ) );
	}
	return ControlCommand( controls.actions[ controls.group ][ row ] ) != NULL;
}

// Menu_SetNextCursorItem follows itemDef order, including the toolbar
// and enabled tabs. The action index is independent of that order.
static int NextControlFocus( int step ) {
	constexpr int first = ControlToolbarFocusSP( 4 );
	int			  order[ ControlLimit - first ];
	const int	  count = controls.Count( ) - first;
	for ( int i = first; i < controls.Count( ); ++i ) {
		const int	button = ControlToolbarButtonSP( i );
		const idStr slot   = button < 0 ? controls.Slot( i ) : va( "controls_pause%d", button );
		order[ i - first ] = ControlEnabled( i ) ? controls.page->GetInt( slot + "_order", "-1" ) : -1;
	}
	const int next = SetupFocusStep( order, count, controls.row - first, step );
	return next < 0 ? -2 : next + first;
}

static int ControlHit( ) {
	if ( !controls.multiplayer ) {
		const int button = PauseHit( );
		if ( button >= 0 && button < 5 && ControlEnabled( ControlToolbarFocusSP( button ) ) ) {
			return ControlToolbarFocusSP( button );
		}
	}
	for ( int i = FirstControlTab; i < controls.Count( ); ++i ) {
		if ( !ControlEnabled( i ) ) {
			continue;
		}
		const idStr	 slot = controls.Slot( i );
		const idVec4 rect = controls.page->GetVec4( slot + "_rect", "0 0 0 0" );
		if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
			return i;
		}
	}
	return -2;
}

static void ChangeControlOption( bool reverse, bool mouse, bool press = false ) {
	const idDict &page	  = *controls.page;
	const idStr	  slot	  = controls.Slot( controls.row );
	const char	 *command = page.GetString( slot + "_command" );
	float		  current = 0;
	if ( !ReadControlOption( command, current ) ) {
		return;
	}
	const char *type = page.GetString( slot + "_type" );
	if ( MenuEqual( type, "slider" ) ) {
		const float low	  = page.GetFloat( slot + "_min" );
		const float high  = page.GetFloat( slot + "_max" );
		float		fraction = ControlFraction( current, low, high );
		if ( mouse ) {
			if ( !ControlSlider( slot, fraction, press ) ) {
				return;
			}
		} else {
			fraction += ( reverse ? -1.f : 1.f ) / ControlTrack( controls.multiplayer );
		}
		SetControlOption( command, low + ( high - low ) * idMath::ClampFloat( 0, 1, fraction ) );
	} else if ( MenuEqual( type, "multi" ) ) {
		SetControlOption( command, ControlChoice( int( current ), controls.academy, reverse ) );
	} else if ( MenuEqual( type, "yesno" ) ) {
		SetControlOption( command, current == 0 ? 1 : 0 );
	}
}

void ControlsCommand( const idCmdArgs &args ) {
	const char *op = args.Argv( 1 );
	if ( MenuEqual( op, "rules" ) && gameLocal.isMultiplayer ) {
		if ( !controls.document && jkxClassicHud::ClassicHudActive( ) ) {
			OpenControls( );
			if ( controls.document && ( !BindPauseArt( true ) || !OpenRulesMP( ) ) ) {
				CloseControls( );
			}
		}
		return;
	}
	if ( MenuEqual( op, "driver" ) ) {
		if ( OpenPause( ) && OpenSetup( ) ) {
			controls.setup.page = 2;
			SetupCue( "driver_open_sound" );
			OpenDriver( );
		}
		return;
	}
	if ( MenuEqual( op, "setup" ) ) {
		if ( OpenPause( ) ) {
			OpenSetup( );
		}
		return;
	}
	if ( args.Argc( ) == 1 || !idStr::Icmp( op, "open" ) ) {
		OpenControls( );
		return;
	}
	if ( !gameLocal.isMultiplayer && ( MenuEqual( op, "save" ) || MenuEqual( op, "load" ) ) ) {
		if ( OpenPause( ) ) {
			OpenStorage( MenuEqual( op, "save" ) ? 1 : 2 );
		}
		return;
	}
	if ( !CurrentControls( ) ) {
		return;
	}
	if ( controls.rules.page ) {
		if ( MenuEqual( op, "move" ) ) {
			controls.pointer = true;
			controls.x		 = MenuCursor( controls.x, atoi( args.Argv( 2 ) ), 640 );
			controls.y		 = MenuCursor( controls.y, atoi( args.Argv( 3 ) ), 480 );
		}
		RulesInputMP( op, args.Argc( ) == 3 && MenuEqual( args.Argv( 2 ), "ctrl" ) );
		return;
	}
	// Tab leaves a focused list. The arrow key scrolls its contents.
	if ( MenuEqual( op, "tab" ) && !controls.storage.page && controls.setup.focus != SetupModsList &&
		 controls.popup != pausePopup_t::CALL_VOTE ) {
		op = "down";
	}
	if ( controls.storage.page && StorageCommand( args ) ) {
		return;
	}
	if ( !idStr::Icmp( op, "close" ) ) {
		ControlsEscape( );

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
		if ( row >= 0 && row < ControlSlots ) {
			idStr &names = controls.keys[ row ];
			names.Clear( );
			for ( int i = 3; i < args.Argc( ); ++i ) {
				if ( i > 3 ) {
					names += " ";
					names += common->GetLocalizedString( controls.page->GetString( "join_text" ) );
					names += " ";
				}
				for ( const char *c = args.Argv( i ); *c; ++c ) {
					names += ControlKeyLetter( *c, controls.academy );
				}
			}
			if ( names.IsEmpty( ) ) {
				names = "???";
			}
		}
		return;
	}
	if ( controls.pause ) {
		if ( MenuEqual( op, "move" ) ) {
			controls.x = MenuCursor( controls.x, atoi( args.Argv( 2 ) ), 640 );
			controls.y = MenuCursor( controls.y, atoi( args.Argv( 3 ) ), 480 );
		}
		PauseInput( op, args.Argc( ) == 3 && MenuEqual( args.Argv( 2 ), "ctrl" ) );
		return;
	}
	if ( OutsideControls( op, false ) ) {
		SetupCue( "controls_onclose" );
		BackControls( );
		if ( controls.pause && controls.page && MenuEqual( op, "click" ) ) {
			PauseInput( op, false );
		}
		return;
	}
	if ( !idStr::Icmp( op, "move" ) ) {
		controls.pointer = true;
		controls.x		 = MenuCursor( controls.x, atoi( args.Argv( 2 ) ), 640 );
		controls.y		 = MenuCursor( controls.y, atoi( args.Argv( 3 ) ), 480 );
		if ( controls.dragging ) {
			ChangeControlOption( false, true );
			return;
		}
		const int hit = ControlHit( );
		ControlFocusCue( controls.row, hit, -2 );
		controls.row = hit;
		return;
	}
	controls.dragging = false;
	if ( !idStr::Icmp( op, "enddrag" ) ) {
		return;
	}
	const bool right	 = !idStr::Icmp( op, "rightclick" );
	const bool middle	 = !idStr::Icmp( op, "middleclick" );
	const bool wheelUp	 = !idStr::Icmp( op, "wheelup" );
	const bool wheelDown = !idStr::Icmp( op, "wheeldown" );
	if ( right || middle ) {
		controls.row = ControlHit( );
		if ( ControlPreference( controls.group, controls.row ) ) {
			ChangeControlOption( right, true, true );
		} else if ( right ) {
			ControlsEscape( );
		}
		return;
	}
	if ( ( wheelUp || wheelDown ) && controls.academy && controls.pointer && controls.group == 7 &&
		 controls.row == 1 ) {
		ChangeControlOption( wheelDown, false );
		return;
	}
	const bool previous = !idStr::Icmp( op, "previous" );
	if ( previous || !idStr::Icmp( op, "next" ) ) {
		if ( ControlPreference( controls.group, controls.row ) && ControlEnabled( controls.row ) ) {
			ChangeControlOption( previous, false );
			return;
		}
		controls.group	 = StepControlTab( controls.group, previous ? -1 : 1, controls.academy, controls.multiplayer );
		SetupCue( va( "%s_sound", controls.Slot( controls.group ? -controls.group - 5 : -1 ) ) );
		controls.row	 = 0;
		controls.pointer = false;
		return;
	}
	const bool up = wheelUp || !idStr::Icmp( op, "up" );
	if ( up || wheelDown || !idStr::Icmp( op, "down" ) ) {
		controls.pointer = false;
		const int next	 = NextControlFocus( up ? -1 : 1 );
		ControlFocusCue( controls.row, next, -2 );
		controls.row = next;
		return;
	}
	const bool click = !idStr::Icmp( op, "click" );
	if ( click ) {
		controls.row	  = ControlHit( );
		const idVec4 rect = controls.page->GetVec4( "rect" );
		if ( ( controls.multiplayer && !MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) ) {
			BackControls( );
			return;
		}
	} else if ( idStr::Icmp( op, "enter" ) ) {
		return;
	}
	if ( !ControlEnabled( controls.row ) ) {
		return;
	}
	if ( controls.row == -3 ) {
		SetupCue( "resume_sound" );
		SetupCue( "controls_onclose" );
		CloseControls( );
		return;
	}
	if ( controls.row == -4 ) {
		SetupCue( "back_sound" );
		SetupCue( "controls_onclose" );
		BackControls( );
		return;
	}
	const int button = ControlToolbarButtonSP( controls.row );
	if ( !controls.multiplayer && button >= 0 ) {
		if ( button != 2 && PauseAvailable( button ) ) {
			SetupCue( va( "controls_pause%d_sound", button ) );
			SetupCue( "controls_onclose" );
			controls.parent = true;
			controls.pause	= true;
			controls.row	= button;
			ActivatePause( button );
		}
		return;
	}
	const int tab = ControlTab( controls.row );
	if ( tab >= 0 ) {
		SetupCue( va( "%s_sound", controls.Slot( controls.row ) ) );
		controls.group = tab;
		if ( !click ) {
			controls.row	 = 0;
			controls.pointer = false;
		}
		return;
	}
	if ( ControlPreference( controls.group, controls.row ) ) {
		ChangeControlOption( false, click || controls.pointer, click );
		return;
	}
	if ( controls.row >= 0 &&
		 ControlBinding( false, click ? controlKey_t::CLICK : controlKey_t::ENTER ) == controlAction_t::CAPTURE ) {
		const int action = controls.actions[ controls.group ][ controls.row ];
		if ( !ControlCommand( action ) ) {
			return;
		}
		SetupCue( va( "%s_sound", controls.Slot( controls.row ) ) );
		controls.waiting = true;
		ui_classicControls.SetInteger( action + 1 );
	}
}
}
