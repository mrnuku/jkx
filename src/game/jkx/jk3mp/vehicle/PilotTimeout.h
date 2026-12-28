// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class pilotTimeout_t {
	WAIT,
	REFRESH,
	DESTROY
};

// G_VehicleUpdate keeps the first pilot's identity even after a transfer.
// An empty vehicle that has never been boarded has no expiration deadline.
constexpr pilotTimeout_t PilotTimeoutJK3MP( bool occupied, bool hadPilot, bool connected, float distance, float radius,
											int elapsed, int delay ) {
	if ( occupied || !hadPilot ) {
		return pilotTimeout_t::REFRESH;
	}
	if ( !connected ) {
		return pilotTimeout_t::DESTROY;
	}
	if ( distance < ( radius ? radius : 512.0f ) ) {
		return pilotTimeout_t::REFRESH;
	}
	return elapsed > ( delay ? delay : 10000 ) ? pilotTimeout_t::DESTROY : pilotTimeout_t::WAIT;
}
} // namespace jkx
