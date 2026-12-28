// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int MindTrickDurationSP( bool academy, int rank ) {
	return rank > 3 ? 30000 : academy ? ( rank == 1 ? 10000 : rank == 2 ? 15000 : 30000 ) : rank * 5000;
}

constexpr bool MindTrickActorSP( bool academy, int health, bool machine, bool excludedAcademy ) {
	// Outcast omits the life check here. Academy treats dead actors as
	// distractions, together with Boba, mutant rancors and the extra droids.
	return !machine && ( !academy || ( health > 0 && !excludedAcademy ) );
}

enum class trickEnemy_t {
	Blocked,
	Control,
	Resist,
	Charm,
	Confuse
};

constexpr trickEnemy_t MindTrickEnemySP( bool academy, int rank, bool blocked, bool saber, bool reborn, bool armed,
										 bool noCharm, bool vehicles ) {
	if ( blocked ) {
		return trickEnemy_t::Blocked;
	}
	if ( rank > 3 ) {
		return trickEnemy_t::Control;
	}
	if ( saber || ( academy && reborn ) ) {
		return trickEnemy_t::Resist;
	}
	// In Outcast the 50 point override precedes the armed check. Academy
	// merely confuses noncombatants, Tuskens and Noghri, and potential pilots.
	if ( rank > 2 && ( !academy || ( armed && !noCharm && !vehicles ) ) ) {
		return trickEnemy_t::Charm;
	}
	return trickEnemy_t::Confuse;
}

constexpr bool ReleaseRemoteSP( int now, int deadline, bool recast, bool jump ) {
	// ClientThink handles the timed view before the droid jump-to-exit branch.
	// At equality control has neither expired nor met WP_CheckBreakControl.
	return deadline ? now > deadline || ( recast && now < deadline ) : jump;
}

} // namespace jkx
