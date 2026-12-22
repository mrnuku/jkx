#pragma once

namespace jkx {

// Jedi_SaberBlockGo in Academy leaves the old QuickReactions bypass disabled.
constexpr bool JediBusyBypassSP( bool academy, bool quick ) {
	return !academy && quick;
}

constexpr bool JediEvadeRollJK3( bool noAcrobatics, bool stabbing, float distanceSquared ) {
	return noAcrobatics || ( !stabbing && distanceSquared >= 3000.0f );
}

constexpr bool JediCanAcrobatSP( bool academy, bool raging, int recovery, int now ) {
	return !academy || ( !raging && recovery < now );
}

constexpr bool JediShortDodgeSP( int rank, bool desann ) {
	return rank > jk2::RANK_LT_COMM && !desann;
}

} // namespace jkx
