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

enum class trickReactionJK3MP_t {
	None,
	Resist,
	Confuse,
	Charm
};

constexpr trickReactionJK3MP_t TrickReactionJK3MP( bool resistant, bool immune, bool armed, int rank ) {
	if ( immune ) {
		return trickReactionJK3MP_t::None;
	}
	if ( resistant ) {
		return trickReactionJK3MP_t::Resist;
	}
	if ( rank == 3 ) {
		return armed ? trickReactionJK3MP_t::Charm : trickReactionJK3MP_t::None;
	}
	return trickReactionJK3MP_t::Confuse;
}

constexpr bool CharmExpiredJK3MP( int deadline, int now, bool defaultTeam ) {
	return deadline > 0 && deadline < now && defaultTeam;
}

constexpr int TrickCostJK3MP( bool hostile, bool ally, bool respond ) {
	return hostile ? 20 : ally && respond ? 1 : 0;
}

constexpr bool ConfusionVoiceJK3MP( bool enemy, int lastVisible, bool lookingAtZero, int now ) {
	return enemy || lastVisible >= now || lookingAtZero;
}
}
