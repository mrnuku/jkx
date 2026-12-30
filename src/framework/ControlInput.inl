// Copyright (C) 2026 JKX
#include "ControlCapture.h"
#include "../sys/KeyEventMetadata.h"

// Do not dispatch another Escape. It would reopen the Classic parent.
static void Session_ClassicHost( const idCmdArgs &args ) {
	if ( !game || !sessLocal.IsMapSpawned( ) || sessLocal.GetActiveGUI( ) ||
		 !cvarSystem->GetCVarBool( "ui_retained" ) ) {
		return;
	}
#ifndef ID_DEDICATED
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "settings" ) ) {
		sessLocal.OpenClassicPauseSettings( atoi( args.Argv( 2 ) ) );
		return;
	}
#endif
	if ( sessLocal.IsMultiplayer( ) ) {
		sessLocal.SetGUI( game->StartMenu( ), NULL );
		return;
	}
	sessLocal.StartMenu( false );
	if ( !idStr::Icmp( args.Argv( 1 ), "settings" ) ) {
		sessLocal.UpdateRetainedHome( );
		sessLocal.BeginRetainedPage( "settings" );
	}
}

// The campaign owns permission to open a save or load page. The session
// owns the pause host and must refresh it before requesting a child page.
static void Session_CampaignStorage( const idCmdArgs &args ) {
	if ( args.Argc( ) != 2 || !sessLocal.IsMapSpawned( ) || sessLocal.IsMultiplayer( ) ||
		 !cvarSystem->GetCVarBool( "ui_retained" ) ) {
		return;
	}
	const bool saving = !idStr::Icmp( args.Argv( 1 ), "save" );
	if ( !saving && idStr::Icmp( args.Argv( 1 ), "load" ) ) {
		return;
	}
	sessLocal.StartMenu( );
	sessLocal.UpdateRetainedHome( );
	sessLocal.BeginRetainedPage( saving ? "saveGame" : "loadGame" );
}

static jkx::controlPair_t Session_ControlPair( const char *binding, bool controller ) {
	jkx::controlPair_t pair;
	for ( int k = 1; k < K_LAST_KEY && pair.count < 2; ++k ) {
		if ( idKeyInput::IsControllerKey( k ) == controller && idKeyInput::KeyIsBoundTo( k, binding ) ) {
			pair.Add( k );
		}
	}
	return pair;
}

// Keep key names tokenized. A name containing a delimiter must remain
// display data when crossing from the engine to the game DLL.
static void Session_ControlNames( const idCmdArgs & ) {
	if ( !cvarSystem->GetCVarInteger( "ui_classicControls" ) ) {
		return;
	}
	for ( int row = 0; row < jkx::ControlSlots; ++row ) {
		if ( !jkx::ControlCommand( row ) ) {
			continue;
		}
		idCmdArgs reply;
		reply.AppendArg( "classicControls" );
		reply.AppendArg( "names" );
		reply.AppendArg( va( "%d", row ) );
		for ( int family = 0; family < 2; ++family ) {
			const jkx::controlPair_t pair = Session_ControlPair( jkx::ControlCommand( row ), family != 0 );
			for ( int i = 0; i < pair.count; ++i ) {
				reply.AppendArg( idKeyInput::KeyNumToString( pair.keys[ i ], true ) );
			}
		}
		cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, reply );
	}
}

static bool Session_ControlInput( const sysEvent_t &event ) {
	const int state = cvarSystem->GetCVarInteger( "ui_classicControls" );
	if ( !state ) {
		return false;
	}
	const bool editing = state == -2 && !sessLocal.IsMultiplayer( );
	if ( editing && event.evType == SE_CHAR ) {
		// Editing shortcuts are handled on key down. Some layouts also
		// send the corresponding control character (or a printable H).
		if ( event.evValue != 8 && event.evValue != 127 &&
			 !( ( event.evValue == 'h' || event.evValue == 'H' ) && idKeyInput::IsDown( K_CTRL ) ) ) {
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "classicControls character %d", event.evValue ) );
		}
		return true;
	}
	if ( event.evType == SE_MOUSE && state < 0 ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "classicControls move %d %d", event.evValue, event.evValue2 ) );
		return true;
	}
	if ( state < 0 && event.evType == SE_KEY && !event.evValue2 &&
		 ( event.evValue == K_MOUSE1 || event.evValue == K_MOUSE2 || event.evValue == K_MOUSE3 ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, "classicControls enddrag" );
		return true;
	}
	if ( event.evType != SE_KEY || !event.evValue2 ) {
		return event.evType == SE_CHAR || event.evType == SE_MOUSE;
	}
	openq4::KeyEventMetadata metadata;
	if ( event.evPtrLength > 0 && openq4::DecodeKeyEventMetadata( event.evPtr, event.evPtrLength, metadata ) &&
		 metadata.repeated ) {
		return true;
	}
	const int  key	  = event.evValue;
	const bool escape = key == K_ESCAPE || key == K_JOY7 || key == K_JOY8;
	if ( openq4::Console_IsConsoleKey( key ) ) {
		return state > 0;
	}
	if ( state > 0 ) {
		const char *binding				  = jkx::ControlCommand( state - 1 );
		using input						  = jkx::controlKey_t;
		const jkx::controlAction_t action = jkx::ControlBinding( true, escape				? input::ESC
																	   : key == K_BACKSPACE ? input::BACKSPACE
																							: input::OTHER );
		if ( binding && action != jkx::controlAction_t::CANCEL && key > 0 && key < K_LAST_KEY ) {
			// Keep Q4's separate controller assignments. Backspace is
			// a keyboard edit, so it only clears keyboard and mouse slots.
			const jkx::controlPair_t pair = Session_ControlPair( binding, idKeyInput::IsControllerKey( key ) );
			if ( action == jkx::controlAction_t::CLEAR || pair.Replace( key ) ) {
				for ( int i = 0; i < pair.count; ++i ) {
					idKeyInput::SetBinding( pair.keys[ i ], "" );
				}
			}
			if ( action == jkx::controlAction_t::BIND ) {
				idKeyInput::SetBinding( key, binding );
			}
		}
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, "classicControls release" );
		return true;
	}
	const char *action = NULL;
	if ( editing && ( key == K_BACKSPACE || ( key == 'h' && idKeyInput::IsDown( K_CTRL ) ) ) ) {
		action = "erase";
	} else if ( editing && ( key == K_DEL || key == K_KP_DEL ) ) {
		action = "delete";
	} else if ( editing && ( key == K_INS || key == K_KP_INS ) ) {
		action = "insert";
	} else if ( escape || key == K_JOY4 ) {
		action = "close";
	} else if ( key == K_MOUSE2 || key == K_MOUSE3 ) {
		action = key == K_MOUSE2 ? "rightclick" : "middleclick";
	} else if ( key == K_MWHEELUP || key == K_MWHEELDOWN ) {
		action = key == K_MWHEELUP ? "wheelup" : "wheeldown";
	} else if ( key == K_HOME || key == K_KP_HOME ) {
		action = "home";
	} else if ( key == K_END || key == K_KP_END ) {
		action = "end";
	} else if ( key == K_PGUP || key == K_KP_PGUP ) {
		action = "pageup";
	} else if ( key == K_PGDN || key == K_KP_PGDN ) {
		action = "pagedown";
	} else if ( key == K_TAB ) {
		action = "tab";
	} else if ( key == K_LEFTARROW || key == K_KP_LEFTARROW || key == K_JOY11 ) {
		action = "previous";
	} else if ( key == K_RIGHTARROW || key == K_KP_RIGHTARROW || key == K_JOY12 ) {
		action = "next";
	} else if ( key == K_UPARROW || key == K_KP_UPARROW || key == K_JOY9 ) {
		action = "up";
	} else if ( key == K_DOWNARROW || key == K_KP_DOWNARROW || key == K_JOY10 ) {
		action = "down";
	} else if ( key == K_MOUSE1 ) {
		action = "click";
	} else if ( key == K_ENTER || key == K_KP_ENTER || key == K_JOY3 ) {
		action = "enter";
	}
	if ( action ) {
		const bool wheel	   = key == K_MWHEELUP || key == K_MWHEELDOWN;
		const bool accelerated = wheel && idKeyInput::IsDown( K_CTRL );
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "classicControls %s%s", action, accelerated ? " ctrl" : "" ) );
	}
	return true;
}
