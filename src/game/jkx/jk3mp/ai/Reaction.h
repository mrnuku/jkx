#pragma once

namespace jkx {

constexpr bool TrooperPainJK3MP( bool saber, bool stormtrooper, bool swamptrooper ) {
	return !saber && ( stormtrooper || swamptrooper );
}

constexpr bool RetaliateJK3MP( bool rancor, int blockedMoves, bool closer, int wampaDraw ) {
	return closer && ( rancor ? blockedMoves >= 10 : wampaDraw == 0 );
}

constexpr bool BeastFlinchJK3MP( bool infighting, int health, bool attacking ) {
	return !attacking && ( infighting || health > 100 );
}

enum class droidPain_t {
	None,
	Spin,
	Head
};

constexpr droidPain_t DroidPainJK3MP( bool demp, bool passed, int health, int flags, bool spinning ) {
	if ( !demp && !passed ) {
		return droidPain_t::None;
	}
	if ( !demp && health >= 30 ) {
		return droidPain_t::Spin;
	}
	// ALWAYSDIE suppresses the head loss without falling through to
	// ordinary pain. The later generic NPC_Pain call still happens.
	return ( flags & 2 ) || spinning ? droidPain_t::None : droidPain_t::Head;
}

constexpr int TrickCostJK3MP( bool hostile, bool ally, bool respond ) {
	return hostile ? 20 : ally && respond ? 1 : 0;
}

constexpr bool ConfusionVoiceJK3MP( bool enemy, int lastVisible, bool lookingAtZero, int now ) {
	return enemy || lastVisible >= now || lookingAtZero;
}
}
