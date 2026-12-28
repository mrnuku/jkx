// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

enum class chargeUpdate_t {
	Ignore,
	Cancel,
	Accept
};

// A snapshot can acknowledge an earlier command than the local trigger.
// Only an acknowledged local charge may be cancelled or retimed.
constexpr chargeUpdate_t ChargeUpdate( int localStart, int start, int commandTime ) {
	if ( localStart < 0 || commandTime < localStart ) {
		return chargeUpdate_t::Ignore;
	}
	return start < 0 ? chargeUpdate_t::Cancel : chargeUpdate_t::Accept;
}

enum class chargeButton_t {
	NONE,
	PRIMARY,
	ALT_FIRE
};

// PM_DoChargedWeapons checks the bowcaster's primary button first. Thermal
// detonators check alternate first and can switch throws while still held.
constexpr chargeButton_t BowcasterButton( bool primary, bool alternate ) {
	return primary ? chargeButton_t::PRIMARY : alternate ? chargeButton_t::ALT_FIRE : chargeButton_t::NONE;
}

constexpr chargeButton_t ThermalButton( bool primary, bool alternate, bool expired, bool chargingAlt ) {
	// Outcast MP clears only the button whose charge expired.
	if ( alternate && !( expired && chargingAlt ) ) {
		return chargeButton_t::ALT_FIRE;
	}
	if ( primary && !( expired && !chargingAlt ) ) {
		return chargeButton_t::PRIMARY;
	}
	return chargeButton_t::NONE;
}

// The Academy starter pistol has no charge drain but still obeys
// PM_Weapon's maximum hold time, just like the old Bryar.
constexpr bool FreePistolHeldJK3MP( int elapsed ) {
	return elapsed <= 5000;
}

}
