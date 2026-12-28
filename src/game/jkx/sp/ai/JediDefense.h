// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// g_weapon checks the current weapon and two Academy classes. Lightning
// and Drain have their own Levitation check before entering the dodge.
constexpr bool JediShotTargetSP( bool academy, bool saber, bool boba, bool reborn ) {
	return saber || ( academy && ( boba || reborn ) );
}

constexpr bool JediDodgeReadySP( int now, int dodgeEnd, int damageEnd, int launchEnd ) {
	return now >= dodgeEnd && now >= damageEnd && now >= launchEnd;
}

constexpr bool JediSwingContinuousSP( bool sameActor, bool sameBlade, int frame, int previousFrame ) {
	return sameActor && sameBlade && frame > 0 && previousFrame == frame - 1;
}

// Jedi_CheckFlipEvasions excludes recovery strictly after now. The
// preceding low jump instead needs recovery to be strictly in the past.
constexpr bool JediCanFlipSP( bool academy, bool raging, int recovery, int now ) {
	return !academy || ( !raging && recovery <= now );
}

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
