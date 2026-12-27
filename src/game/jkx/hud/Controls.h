#pragma once
#include "ControlBinding.h"
#include "Quit.h"
#include "../mp/hud/About.h"

namespace jkx {
struct controls_t {
	pausePopup_t	 popup;
	const idDict	*page;
	idUserInterface *document;
	int				 quit;
	int				 group;
	int				 actions[ ControlGroups ][ ControlLimit ];
	int				 row;
	int				 x;
	int				 y;
	bool			 pause;
	bool			 siege;
	bool			 parent;
	bool			 pointer;
	bool			 dragging;
	bool			 waiting;
	bool			 academy;
	bool			 multiplayer;
	idStr			 keys[ ControlSlots ];

	int Count( ) const {
		return group == 8 ? page->GetInt( "joy_count" ) : ControlCount( group, academy, multiplayer );
	}

	static const char *Prefix( int groupIndex ) {
		static const char *const prefixes[ ControlGroups ] = { "row",		"attack", "weapon", "force", "forceAlt",
															   "inventory", "quick",  "other",	"joy" };
		return prefixes[ groupIndex ];
	}

	const char *Slot( int index ) const {
		if ( index >= 0 ) {
			if ( group == 7 ) {
				return index < 2 ? va( "prefs%d", index ) : va( "other%d", index - 2 );
			}
			return va( "%s%d", Prefix( group ), index );
		}
		switch ( index ) {
			case -7:
				return "weapons";
			case -5:
				return "heading";
			case -4:
				return "back";
			case -3:
				return "resume";
			case -2:
				return "status";
			case -1:
				return "movement";
			default:
				return Prefix( ControlTab( index ) );
		}
	}
};

bool OpenPause( );
bool PauseAvailable( int row );
const controls_t *CurrentControls( );
bool ReadControlOption( const char *command, float &value );
void CloseControls( );
void DrawControls( );
void ControlsCommand( const idCmdArgs &args );
}
