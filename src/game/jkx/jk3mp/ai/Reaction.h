// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/DroidPain.h"
#include "../../jk3/ai/BeastTiming.h"

namespace jkx {

enum class friendlyPain_t {
	Normal,
	Accident,
	Warn,
	Charmed
};

// codemp only decrements ffireCount. A direct, unprovoked shot from
// client zero therefore stays below the retaliation threshold.
constexpr friendlyPain_t FriendlyPainJK3MP( bool allied, bool enemies, bool engaged, bool slotZero, bool charmed ) {
	if ( !allied || enemies ) {
		return friendlyPain_t::Normal;
	}
	if ( engaged ) {
		return friendlyPain_t::Accident;
	}
	if ( slotZero ) {
		return charmed ? friendlyPain_t::Charmed : friendlyPain_t::Warn;
	}
	return friendlyPain_t::Normal;
}

constexpr bool ChoosePainJK3MP( bool thermalBusy, bool melee, int now, int debounce, int damage ) {
	return !thermalBusy && damage != -1 && ( melee || now >= debounce );
}

constexpr bool ProtectPainPoseJK3MP( bool knockedDown, bool spinFlipRoll, bool cartwheel, bool special ) {
	return knockedDown || special || ( spinFlipRoll && !cartwheel );
}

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
