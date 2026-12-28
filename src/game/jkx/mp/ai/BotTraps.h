// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// BotSelectChoiceWeapon uses a strict comparison, unlike ideal weapon
// selection. Both deployments cost one round in both releases.
constexpr bool BotHasTrapMP( int weapons, int slot, int reserve ) {
	return ( slot == 10 || slot == 11 ) && ( weapons & ( 1 << slot ) ) && reserve > 1;
}

constexpr bool BotPlantNearMP( int now, int decided, float distance, float moved ) {
	return decided > now || ( distance < 512.0f && moved < 256.0f );
}

constexpr bool BotGuessPackMP( bool visible, int now, int plantContinue ) {
	return visible || now - plantContinue < 5000;
}

constexpr bool BotPackRangeMP( float enemy, float self ) {
	return enemy <= self && enemy < 256.0f;
}
} // namespace jkx
