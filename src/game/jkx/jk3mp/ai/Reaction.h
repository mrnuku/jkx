#pragma once

#include "../../ai/DroidPain.h"
#include "../../ai/BeastTiming.h"

namespace jkx {

constexpr bool TrooperPainJK3MP( bool saber, bool stormtrooper, bool swamptrooper ) {
	return !saber && ( stormtrooper || swamptrooper );
}

constexpr bool RetaliateJK3MP( bool rancor, int blockedMoves, bool closer, int wampaDraw ) {
	return closer && ( rancor ? blockedMoves >= 10 : wampaDraw == 0 );
}

constexpr bool BeastFlinchJK3MP( bool infighting, int health, bool attacking ) {
	return !attacking && BeastCanFlinchJK3( health, infighting );
}

constexpr int TrickCostJK3MP( bool hostile, bool ally, bool respond ) {
	return hostile ? 20 : ally && respond ? 1 : 0;
}

constexpr bool ConfusionVoiceJK3MP( bool enemy, int lastVisible, bool lookingAtZero, int now ) {
	return enemy || lastVisible >= now || lookingAtZero;
}
}
