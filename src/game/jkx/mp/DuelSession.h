// Copyright (C) 2026 JKX
#pragma once
#include "SaberStyle.h"
#include "../jk3mp/PowerDuel.h"

namespace jkx {
int SessionRulesMP( );
saberSession_t SessionIdentityMP( int slot );
saberSession_t SavedSessionIdentityMP( int slot );

// G_WriteSessionData saves only connected clients. The server owns the
// handoff and consumes it once, whether the next rules match or not.
struct duelSession_t {
	saberSession_t identity;
	int			   wins		= 0;
	int			   losses	= 0;
	duelTeam_t	   role		= duelTeam_t::UNASSIGNED;
	bool		   pending	= false;
	int			   seat		= -1;
	int			   position = 0;

	constexpr bool Take( const saberSession_t &current ) {
		const bool restore = pending && identity.Matches( current );
		pending			   = false;
		return restore;
	}
};
}
