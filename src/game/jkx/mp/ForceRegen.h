// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both games share forceAllowDeactivateTime across toggle powers. A
// rank-one player mind trick leaves the previous deadline untouched.
constexpr int ForceCancelTimeMP( int now, int previous, bool rankOneTrick ) {
	return rankOneTrick ? previous : now + 1500;
}

// WP_ForcePowersUpdate discounts the net cost after recovery, with at
// least one point spent. Separate PMove and generic commands pay in full.
constexpr int ForceBoonReserveMP( int before, int after ) {
	const int spent = before - after;
	return spent > 1 ? before - spent / 2 : after;
}

// WP_ForcePowerRegenerate. Boon overrides the ordinary one-point pulse.
// The title-specific update decides how many pulses a command owes.
constexpr int ForcePowerRegenerate( int pulses, bool boon, int &energy, int pulse = 1 ) {
	const int amount = ( pulses < 100 ? pulses : 100 ) * ( boon ? 6 : pulse );
	const int gained = amount < 100 - energy ? amount : 100 - energy;
	energy += gained;
	return gained;
}
}
