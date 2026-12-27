#pragma once
#include "ControlBinding.h"

namespace jkx {
struct controls_t {
	const idDict	*page;
	idUserInterface *document;
	int				 row;
	int				 x;
	int				 y;
	bool			 pointer;
	bool			 waiting;
	bool			 academy;
	bool			 multiplayer;
	idStr			 keys[ ControlRows ];
};

const controls_t *CurrentControls( );
void CloseControls( );
void DrawControls( );
void ControlsCommand( const idCmdArgs &args );
}
