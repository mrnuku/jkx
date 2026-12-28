// Copyright (C) 2026 JKX
#pragma once

#include "BotFlag.h"

namespace jkx {
constexpr bool BotCTFGuardDuty( bool ctf, ctfState_t role ) {
	return ctf && role == ctfState_t::defender;
}

constexpr bool BotCanStartCamp( int now, int until, bool enabled, bool visible, bool touching ) {
	return enabled && !visible && touching && until < now;
}

// StandardBotAI refreshes both short deadlines independently of the
// longer waypoint assignment. A visible enemy cancels only the latter.
constexpr int BotCampHoldUntil( int now, float distance ) {
	return distance < 64 ? now + 1000 : 0;
}

constexpr bool BotCampStill( int now, int until ) {
	return until > 0 && now <= until;
}

constexpr bool BotCampDuck( int now, int until ) {
	return now < until;
}
}
