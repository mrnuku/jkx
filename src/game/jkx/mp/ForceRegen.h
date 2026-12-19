#pragma once

namespace jkx {
// WP_ForcePowerRegenerate. Boon overrides the ordinary one-point pulse.
// The title-specific update decides how many pulses a command owes.
constexpr int ForcePowerRegenerate( int pulses, bool boon, int &energy ) {
	const int amount = ( pulses < 100 ? pulses : 100 ) * ( boon ? 6 : 1 );
	const int gained = amount < 100 - energy ? amount : 100 - energy;
	energy += gained;
	return gained;
}
}
