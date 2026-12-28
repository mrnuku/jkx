// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

enum class castGlow_t {
	None,
	Push,
	Dark,
	Grip
};

constexpr castGlow_t HandGlowMP( int now, int throwReady, int gripUntil, bool firstPerson ) {
	// PW_DISINT_4 is held for Grip too. The gripping hand has its own
	// third-person effect and must never fall back to a blue push.
	if ( gripUntil > now ) {
		return firstPerson ? castGlow_t::None : castGlow_t::Grip;
	}
	return throwReady > now ? castGlow_t::Push : castGlow_t::None;
}

constexpr bool BodyGlowMP( bool academy, int now, int pushEffectTime, bool mindTricked ) {
	return academy && pushEffectTime > now && !mindTricked;
}

constexpr castGlow_t HandGlowSP( bool academy, bool pushing, bool gripping, bool draining ) {
	if ( academy && ( gripping || draining ) ) {
		return castGlow_t::Dark;
	}
	return pushing || gripping ? castGlow_t::Push : castGlow_t::None;
}

constexpr float ForceRefractionScaleJK3MP( int age, bool pull ) {
	const float scale = ( pull ? age : 500 - age ) * 0.003f;
	return scale < 0.2f ? 0.2f : scale > 1 ? 1 : scale;
}

constexpr int ForceRefractionAlphaJK3MP( int age ) {
	const float alpha = ( 500 - age ) * 0.488f;
	return alpha < 10 ? 10 : alpha > 244 ? 244 : int( alpha );
}

constexpr int forcePuffDuration = 120;

constexpr float ForcePuffLife( int age ) {
	return age < 0 || age >= forcePuffDuration ? 0.0f : 1.0f - age / float( forcePuffDuration );
}

constexpr float ForcePuffOffset( int age ) {
	return 55.0f * age / 1000.0f;
}

} // namespace jkx
