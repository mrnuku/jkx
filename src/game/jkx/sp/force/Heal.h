// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Academy ignores weaponTime while unarmed. Neither release uses the raw
// attack buttons until WP_ForcePowerRun, after a fresh request was accepted.
constexpr bool HealBusySP( bool academy, bool armed, bool weaponTime, int painUntil, int now ) {
	return painUntil > now || ( weaponTime && ( !academy || armed ) );
}

enum class healStepSP_t {
	Stop,
	Wait,
	Heal
};

constexpr healStepSP_t HealStepSP( int rank, bool combat, bool moving, int now, int deadline, bool affordable ) {
	if ( rank <= 0 || ( rank < 3 && combat ) || ( rank < 2 && moving ) ) {
		return healStepSP_t::Stop;
	}
	// Reserve is checked only when the next point is due. Cancellation
	// and a fresh cast do not clear the last pulse's debounce.
	if ( now <= deadline ) {
		return healStepSP_t::Wait;
	}
	return affordable ? healStepSP_t::Heal : healStepSP_t::Stop;
}

constexpr int HealIntervalSP( int rank ) {
	return rank > 2 ? 50 : 200;
}

} // namespace jkx
