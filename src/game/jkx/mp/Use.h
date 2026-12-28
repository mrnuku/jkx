// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both ClientThink_real implementations ignore PM_Use's event. The
// authoritative command repeats only after the previous deadline, even
// if the previous TryUse trace missed.
constexpr bool UseReadyMP( int now, int useDelay, bool held ) {
	return held && useDelay < now;
}

// Raven TryUse checks weaponTime. BOTH_BUTTON_HOLD and BOTH_CONSOLE1
// may continue through the timer they set themselves.
constexpr bool UseWeaponReadyJK3MP( bool holding, bool attacking, bool changing, bool reloading ) {
	return holding || ( !attacking && !changing && !reloading );
}

// TryUse and multi_trigger share the same upper-body timer. Only the
// first press starts a new clip. Repeated presses can also extend CONSOLE1.
constexpr int ButtonHoldTimeJK3MP( bool holding, int nominal ) {
	return holding ? 500 : nominal;
}

// Touch_Multi stores a millisecond deadline, limited by Raven's 16-bit
// player state. Equality is still a hacking tick, not a completed use.
constexpr int HackDurationJK3MP( int duration ) {
	return duration > 60000 ? 60000 : duration;
}

constexpr bool KeepHackingJK3MP( bool use, bool live, bool inside, float viewDeltaSquared ) {
	return use && live && inside && viewDeltaSquared <= 100.0f;
}

constexpr bool HackCompleteJK3MP( int until, int now ) {
	return until < now;
}

// Both fields come from the same authoritative player state. Never
// reconstruct the base duration from time remaining on first observation.
struct hackIntervalJK3MP_t {
	int until	 = 0;
	int duration = 0;

	constexpr bool Active( int now ) const {
		return duration > 0 && duration == HackDurationJK3MP( duration ) && now >= 0 &&
			   !HackCompleteJK3MP( until, now ) && until - now <= duration;
	}
};

struct buttonHoldJK3MP_t {
	int	 life	 = 0;
	int	 until	 = 0;
	bool console = false;
	int	 received = -1;

	constexpr bool Active( int actorLife, int now ) const {
		return actorLife == life && life > 0 && until > now;
	}

	constexpr bool Receive( int actorLife, int incomingLife, int now, int remaining ) {
		if ( incomingLife <= 0 || incomingLife < actorLife || incomingLife < life || now < 0 || !remaining ||
			 remaining < -4000 || remaining > 500 ) {
			return false;
		}
		const int length = remaining < 0 ? -remaining : remaining;
		if ( now > 0x7fffffff - length ) {
			return false;
		}
		const int deadline = now + length;
		// The first console animation lasts four seconds. The next held
		// tick replaces it with 500 ms, so compare the command, not the expiry.
		if ( incomingLife == life &&
			 ( now < received || ( now == received && console == ( remaining < 0 ) && deadline <= until ) ) ) {
			return false;
		}
		received = now;
		life	= incomingLife;
		console = remaining < 0;
		until	= deadline;
		return true;
	}
};

constexpr bool ValidUseTargetMP( bool academy, bool usable, bool inactive, bool siege, int alliedTeam, int side,
								 bool friendlyObjectives ) {
	return usable &&
		   ( !academy || ( !inactive && ( !siege || !alliedTeam || alliedTeam != side || friendlyObjectives ) ) );
}
} // namespace jkx
