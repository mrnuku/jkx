// Copyright (C) 2026 JKX
#pragma once

#include "../gamesys/ForceInput.h"
#include "Enhancement.h"
#include "ForcePowers.h"
#include "TeamForce.h"

namespace jkx {

// WP_DoSpecificPower only latches a one-shot after WP_ForcePowerAvailable.
// Holding the button with an empty reserve therefore retries after recharge.
// Active powers can still be switched off without another activation cost.
constexpr bool SpecificPowerAvailableMP( bool academy, int power, int rank, int reserve, bool active ) {
	using fp = forceLoadout_t;
	if ( active ) {
		return true;
	}
	if ( rank < 1 || rank > 3 ) {
		return false;
	}
	switch ( power ) {
		case fp::Heal:
			return reserve >= ForceHealCost( academy, rank );
		case fp::Speed:
			return reserve >= 50;
		case fp::Push:
		case fp::Pull:
		case fp::Telepathy:
		case fp::See:
			return reserve >= 20;
		case fp::Rage:
		case fp::Protect:
		case fp::Absorb:
			return reserve >= EnhancementCostMP( power, rank );
		case fp::TeamHeal:
		case fp::TeamForce:
			return reserve >= TeamPowerCost( rank );
		default:
			// Levitation and the three dedicated channels own their holds.
			return false;
	}
}

constexpr bool ForceCommandMatchesMP( int frame, int life, int arena, int savedFrame, int savedLife, int savedArena ) {
	return frame == savedFrame && life == savedLife && arena == savedArena;
}

constexpr bool ReplayImpulseMP( bool admitted, bool same, int sequence, int acknowledged ) {
	return admitted && same && sequence > acknowledged;
}

constexpr bool SpecificPowerPressMP( bool academy, bool bot, int power, bool available, bool &needRelease ) {
	// Only Academy bots can repeat Push through the shared button latch.
	const bool repeat = academy && bot && power == forceLoadout_t::Push && available;
	return ForcePressMP( true, power >= 0, available, needRelease ) || repeat;
}

constexpr bool ForcePoseActiveMP( int deadline, int now ) {
	return deadline != 0 && deadline >= now;
}

// G_InGetUpAnim applies while the knockdown hand is still reserved.
// The roll recovery has already released it and needs no exception.
constexpr bool GetupThrowMP( bool academy, handExtend_t hand ) {
	return academy &&
		   ( hand == handExtend_t::Getup || hand == handExtend_t::ForceGetup || hand == handExtend_t::QuickGetup );
}

constexpr bool ThrowWithSaberMP( bool academy, bool counter, bool inFlight, bool useWhileThrowing ) {
	return !academy || counter || !inFlight || useWhileThrowing;
}

constexpr int GetupThrowReadyJK3MP( bool pull, int now, int handUntil ) {
	return pull ? handUntil + 200 : now + 1100;
}
}
