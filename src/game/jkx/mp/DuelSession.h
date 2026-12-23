#pragma once
#include "SaberStyle.h"
#include "../jk3mp/PowerDuel.h"

namespace jkx {
// G_WriteSessionData saves only connected clients. The server owns the
// handoff and consumes it once, whether the next rules match or not.
struct duelSession_t {
	saberSession_t identity;
	int			   wins	   = 0;
	int			   losses  = 0;
	duelTeam_t	   role	   = duelTeam_t::UNASSIGNED;
	bool		   pending = false;
	int			   seat		= -1;
	int			   position = 0;

	constexpr bool Take( int run, gameVariant_t title, int mode, bool powerDuel ) {
		const bool restore = pending && identity.Matches( run, title, mode, powerDuel );
		pending			   = false;
		return restore;
	}
};
}
