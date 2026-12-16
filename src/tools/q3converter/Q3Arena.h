#pragma once
#include "../../idlib/Str.h"

namespace q3converter {
struct arena_t {
	idStr longName;
	bool  deathmatch = false;
	bool  duel		 = false;
	bool  siege		 = false;
	bool  ctf		 = false;
	bool  team		 = false;
	int	  levelFlags = -1;
	int	  pointCount = 0;
	idStr entities;
};

// Raven g_bot.c arena blocks and ai_wpnav.c LoadPathData, independent of the runtime bot manager.
bool ReadArena( const char *text, int length, const char *stem, arena_t &arena );
bool ReadBotRoute( const char *text, int length, arena_t &arena );
} // namespace q3converter
