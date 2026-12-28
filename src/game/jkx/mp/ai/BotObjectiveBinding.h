// Copyright (C) 2026 JKX
#pragma once

#include "BotOrders.h"

namespace jkx {
// CalculateSagaGoals and CalculateSiegeGoals walk backwards from the marker
// to the actual brush or trigger. Reaching the safety limit aborts the whole
// scan, even if the last link would otherwise terminate the chain.
template<class Links> constexpr bool BotObjectiveTerminalMP( const Links &links, int marker, int &terminal ) {
	terminal = marker;
	for ( int i = 0; i < 2048; ++i ) {
		const int next = links[ terminal ];
		if ( next < 0 ) {
			return true;
		}
		terminal = next;
	}
	return false;
}
}
