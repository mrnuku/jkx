#pragma once
#include "../../idlib/Str.h"

namespace q3converter {
struct siegeObjective_t {
	int	  final = 0;
	idStr target;
	bool  present = false;
};

struct siegeSide_t {
	idStr			 name;
	idStr			 theme;
	idStr			 roundTarget;
	int				 timed	  = 0;
	int				 required = 0;
	bool			 present  = false;
	siegeObjective_t objectives[ 16 ];
};

struct arenaNotice_t {
	idStr file;
	idStr text;
};

struct arena_t {
	arenaNotice_t notices[ 4 ];
	siegeSide_t sides[ 2 ];
	idStr longName;
	idStr		  loadingName;
	bool  deathmatch = false;
	bool  duel		 = false;
	bool  siege		 = false;
	bool  ctf		 = false;
	bool  team		 = false;
	int	  levelFlags = -1;
	int	  pointCount = 0;
	idStr entities;

	// CG_DrawInformation uses the BSP message independently of the
	// arena longname shown in the menu and server browser.
	idStr MapNames( ) const {
		idStr names = idStr( "\"name\" \"" ) + longName + "\"\n";
		if ( !loadingName.IsEmpty( ) ) {
			names += idStr( "\"loading_name\" \"" ) + loadingName + "\"\n";
		}
		return names;
	}
};

// Raven g_bot.c arena blocks and ai_wpnav.c LoadPathData, independent of the runtime bot manager.
bool ReadSiege( const char *text, int length, arena_t &arena );
bool ReadArena( const char *text, int length, const char *stem, arena_t &arena );
bool ReadBotRoute( const char *text, int length, arena_t &arena );
} // namespace q3converter
