#include "ControlCapture.h"
#include "../sys/KeyEventMetadata.h"

// Do not dispatch another Escape. It would reopen the Classic parent.
static void Session_ClassicHost( const idCmdArgs &args ) {
	if ( !game || !sessLocal.IsMapSpawned( ) || sessLocal.GetActiveGUI( ) ||
		 !cvarSystem->GetCVarBool( "ui_retained" ) ) {
		return;
	}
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
			int found = 0;
			for ( int k = 1; k < K_LAST_KEY && found < 2; ++k ) {
				if ( idKeyInput::IsControllerKey( k ) == ( family != 0 ) &&
					 idKeyInput::KeyIsBoundTo( k, jkx::ControlCommand( row ) ) ) {
					reply.AppendArg( idKeyInput::KeyNumToString( k, true ) );
					++found;
				}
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
	if ( state == -2 && event.evType == SE_CHAR ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "classicControls character %d", event.evValue ) );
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
		if ( binding && action == jkx::controlAction_t::CLEAR ) {
			idKeyInput::UnbindBinding( binding );
		} else if ( binding && action == jkx::controlAction_t::BIND && key > 0 && key < K_LAST_KEY ) {
			// Native two-key replacement keeps controller assignments independent.
			idKeyInput::BindForMenu( key, binding );
		}
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, "classicControls release" );
		return true;
	}
	const char *action = NULL;
	if ( state == -2 && key == K_BACKSPACE ) {
		action = "erase";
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
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "classicControls %s", action ) );
	}
	return true;
}
