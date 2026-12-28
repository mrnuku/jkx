// Copyright (C) 2026 JKX
#pragma once

#include "../ForceLoadout.h"
#include "../TeamForce.h"

namespace jkx {
// PrimFiring and AltFiring invert the meaning of an input during a charge.
constexpr bool BotFiringMP( bool pressed, bool charging ) {
	return pressed != charging;
}

// StandardBotAI saves the last point of energy even when the cast itself would be legal.
constexpr int BotTeamPowerMP( int health, int force, int energy, int healRank, int forceRank ) {
	if ( health <= 50 && healRank > 0 && energy > TeamPowerCost( healRank ) ) {
		return forceLoadout_t::TeamHeal;
	}
	if ( force <= 50 && forceRank > 0 && energy > TeamPowerCost( forceRank ) ) {
		return forceLoadout_t::TeamForce;
	}
	return -1;
}
}
