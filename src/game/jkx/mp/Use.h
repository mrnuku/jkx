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

struct buttonHoldJK3MP_t {
	int	 life	 = 0;
	int	 until	 = 0;
	bool console = false;

	constexpr bool Active( int actorLife, int now ) const {
		return actorLife == life && life > 0 && until > now;
	}

	constexpr bool Receive( int actorLife, int incomingLife, int now, int remaining ) {
		if ( incomingLife <= 0 || incomingLife < actorLife || incomingLife < life || now < 0 || !remaining ||
			 remaining < -500 || remaining > 500 ) {
			return false;
		}
		const int deadline = now + ( remaining < 0 ? -remaining : remaining );
		if ( incomingLife == life && deadline <= until ) {
			return false;
		}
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
