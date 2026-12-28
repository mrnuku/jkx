// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class saberSwitch_t {
	Reject,
	KnockDown,
	Ignite,
	Extinguish
};

// Cmd_ToggleSaber_f checks the thrown entity before weaponTime or the
// extended hand. Once disowned it cannot be knocked down a second time.
constexpr saberSwitch_t SaberSwitchMP( bool academy, bool active, bool partial, bool gripped, bool airborne, bool hand,
									   bool busy, bool locked, int duelUntil, int now ) {
	if ( academy && gripped && ( !active || partial ) ) {
		return saberSwitch_t::Reject;
	}
	if ( airborne ) {
		return academy && active ? saberSwitch_t::KnockDown : saberSwitch_t::Reject;
	}
	if ( hand || busy || ( academy && locked ) || duelUntil >= now ) {
		return saberSwitch_t::Reject;
	}
	return active ? saberSwitch_t::Extinguish : saberSwitch_t::Ignite;
}

constexpr int SABER_RETRIEVE_DELAY = 3000;

// A detached hilt retains saberInFlight but clears saberEntityNum until
// retrieval begins. Passing the deadline alone does not recall the hilt.
constexpr bool HasThrownSaberJK3MP( bool flying, int retrieveAfter ) {
	return flying && !retrieveAfter;
}

constexpr bool RetrieveSaberJK3MP( int now, int retrieveAfter, bool attack ) {
	// MAX_LEAVE_TIME starts after the three-second vulnerable window.
	return now > retrieveAfter && ( attack || now - retrieveAfter > 20000 );
}
}
