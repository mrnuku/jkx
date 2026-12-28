// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Native impulses 13 through 15 already reload and cycle. Reserve three
// reliable event values beyond the _impulse0 through _impulse63 bindings.
constexpr int ArenaWeaponImpulse( int slot ) {
	return slot >= 13 && slot <= 15 ? 64 + slot - 13 : slot;
}

constexpr int ExtendedArenaSlot( int impulse, bool academy ) {
	return academy && impulse >= 64 && impulse <= 66 ? 13 + impulse - 64 : -1;
}
}
