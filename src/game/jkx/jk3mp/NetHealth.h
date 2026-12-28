// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

struct netHealthJK3MP_t {
	int health;
	int maximum;
};

// G_ScaleNetHealth fit each value into Raven's health bits. Q4 already
// transports the unscaled hit points, so quantize only for presentation.
constexpr netHealthJK3MP_t ScaleNetHealthJK3MP( int health, int maximum ) {
	if ( maximum < 1000 ) {
		return { health > 0 ? health : 0, maximum };
	}
	// A damaged but live objective must never look destroyed.
	return { health <= 0 ? 0 : health < 100 ? 1 : health / 100, maximum / 100 };
}

constexpr float HealthBarWidthJK3MP( netHealthJK3MP_t value ) {
	// CG_DrawHealthBar drops stale values during death and respawn.
	return value.health > 0 && value.health <= value.maximum ? float( value.health ) / value.maximum * 50.0f : 0.0f;
}

constexpr int HealthBarSideJK3MP( bool teamGame, int owner, int viewer ) {
	return !teamGame || !owner ? 0 : owner == viewer ? 1 : -1;
}

// CG_DrawHaqrBar counts down. Hide stale intervals and the final sub-unit sliver.
constexpr float HackingWidthJK3MP( int until, int now, int duration ) {
	const float width = duration > 0 ? ( float( until ) - float( now ) ) / float( duration ) * 50.f : 0.f;
	return width >= 1.f && width <= 50.f ? width : 0.f;
}

} // namespace jkx
