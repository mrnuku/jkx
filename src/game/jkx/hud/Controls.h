#pragma once
#include "ControlBinding.h"

namespace jkx {
struct controls_t {
	const idDict	*page;
	idUserInterface *document;
	int				 group;
	int				 actions[ ControlGroups ][ ControlLimit ];
	int				 row;
	int				 x;
	int				 y;
	bool			 pointer;
	bool			 waiting;
	bool			 academy;
	bool			 multiplayer;
	idStr			 keys[ ControlSlots ];

	int Count( ) const {
		return ControlCount( group, academy, multiplayer );
	}

	static const char *Prefix( int groupIndex ) {
		static const char *const prefixes[ ControlGroups ] = { "row",	   "attack",	"weapon", "force",
															   "forceAlt", "inventory", "quick",  "other" };
		return prefixes[ groupIndex ];
	}

	const char *Slot( int index ) const {
		if ( index >= 0 ) {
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

const controls_t *CurrentControls( );
void CloseControls( );
void DrawControls( );
void ControlsCommand( const idCmdArgs &args );
}
