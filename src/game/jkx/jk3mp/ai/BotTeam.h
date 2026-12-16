#pragma once

#include "../../mp/TeamForce.h"

namespace jkx {
// PrimFiring and AltFiring invert the meaning of an input during a charge.
constexpr bool BotFiringJK3( bool pressed, bool charging ) {
	return pressed != charging;
}

constexpr int BotTeamPowerJK3( int health, int force, int energy, int healRank, int forceRank ) {
	if ( health <= 50 && healRank > 0 && energy > TeamPowerCost( healRank ) ) {
		return teamHealImpulse;
	}
	if ( force <= 50 && forceRank > 0 && energy > TeamPowerCost( forceRank ) ) {
		return teamForceImpulse;
	}
	return 0;
}
}
