// Copyright (C) 2026 JKX
#pragma once
#include "../Holdable.h"
#include "../../jk2mp/ai/BotTactics.h"

namespace jkx {
// Both ai_main.c versions try items in inventory order. A running bot
// faces its pursuer so the shield can go between them.
constexpr int BotHoldableMP( bool academy, int health, bool medpac, bool large, bool visible, bool seeker, bool sentry,
							 bool shield, bool retreat ) {
	if ( medpac && health <= ( academy ? 75 : 50 ) ) {
		return useBactaImpulse;
	}
	if ( academy && large && health <= 50 ) {
		return useBactaBigImpulse;
	}
	if ( !visible ) {
		return 0;
	}
	if ( seeker ) {
		return useSeekerImpulse;
	}
	if ( sentry ) {
		return useSentryImpulse;
	}
	return shield && retreat ? useShieldImpulse : 0;
}

constexpr bool BotMeleeMP( int weapon ) {
	return weapon == 12 || weapon == 15;
}

constexpr int BotSeparationMP( int weapon ) {
	return BotMeleeMP( weapon ) || weapon == 2 ? 1 : weapon == 4 || ( weapon >= 6 && weapon <= 11 ) ? 300 : 128;
}

// Raven returns 2 to keep the previous direction instead of oscillating
// between adjacent waypoints. Rage suppresses a new decision after this test.
constexpr int BotRetreatMP( bool academy, bool forbidden, bool carrier, bool huntMaster, bool strongMaster,
							bool holding, bool rage, int shockAge, bool afraid ) {
	if ( forbidden || ( academy && carrier ) || ( !academy && huntMaster && !strongMaster ) ) {
		return 0;
	}
	if ( holding ) {
		return 2;
	}
	if ( academy && rage ) {
		return 0;
	}
	return afraid || ( academy ? shockAge < 16000 : huntMaster ) ? 1 : 0;
}

constexpr bool BotMeleeFootingMP( int mine, int middle, int theirs ) {
	return mine == theirs && middle == mine;
}
}
