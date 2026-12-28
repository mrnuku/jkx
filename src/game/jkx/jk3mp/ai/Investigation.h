// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/Investigation.h"

namespace jkx {

constexpr bool SleepTargetJK3MP( alertLevel_t level, bool look, int clientZeroHealth ) {
	return level == alertLevel_t::DISCOVERED && look && clientZeroHealth > 0;
}

constexpr bool InvestigateWalkJK3MP( alertLevel_t level, int count, bool chase ) {
	return level > alertLevel_t::MINOR && count > 1 && chase;
}

constexpr int InvestigationDurationJK3MP( alertLevel_t level, int count, bool pursue, int dangerDraw ) {
	// The longer timer depends on intent, even if the hull or floor trace failed.
	return level >= alertLevel_t::DANGER ? 500 + dangerDraw : count * ( pursue ? 5000 : 1000 );
}

constexpr bool InvestigationExpiredJK3MP( int deadline, int now ) {
	return deadline < now;
}

constexpr bool SightLightJK3MP( float addLight, int threshold ) {
	// G_GetLightLevel is a constant on the game server.
	return 255.0f + addLight >= threshold;
}

} // namespace jkx
