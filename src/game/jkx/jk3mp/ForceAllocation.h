// Copyright (C) 2026 JKX
#pragma once

#include "../mp/ForceLoadout.h"

namespace jkx {
// A class replaces the entire personal allocation, including alignment
// and the otherwise free jump. Never inherit a previous class on bad data.
constexpr bool ClassForceRanksJK3MP( const char *levels, forceLoadout_t &powers ) {
	powers		= { };
	powers.side = 0;
	if ( !levels ) {
		return false;
	}
	for ( int i = 0; i < forceLoadout_t::Count; ++i ) {
		if ( levels[ i ] < '0' || levels[ i ] > '3' ) {
			return false;
		}
	}
	if ( levels[ forceLoadout_t::Count ] ) {
		return false;
	}
	for ( int i = 0; i < forceLoadout_t::Count; ++i ) {
		powers.level[ i ] = levels[ i ] - '0';
	}
	return true;
}

// Raven deliberately gives non-Siege bots extra ranks after legalization.
// Those ranks are not charged to the budget or filtered through it again.
constexpr void BotForceRanksJK3MP( float skill, forceLoadout_t &powers ) {
	using power = forceLoadout_t;
	if ( skill < 1 ) {
		return;
	}
	powers.level[ power::Push ] = 3;
	powers.level[ power::Pull ] = 3;
	if ( powers.side == 1 ) {
		powers.level[ power::Absorb ] = 3;
		if ( skill >= 4 ) {
			powers.level[ power::Heal ]	   = 3;
			powers.level[ power::Protect ] = 3;
		}
	} else if ( powers.side == 2 && skill >= 4 ) {
		powers.level[ power::Grip ]		 = 3;
		powers.level[ power::Lightning ] = 3;
		powers.level[ power::Rage ]		 = 3;
		powers.level[ power::Drain ]	 = 3;
	}
}
}
