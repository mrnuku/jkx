// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/Disruptor.h"

namespace jkx {
constexpr int ConcussionRecoilTimeJK3MP( bool crouched ) {
	return crouched ? 100 : 250;
}

// WP_FireConcussionAlt spends one of three traces on each contact,
// including an accidental hit on the shooter. Damageable movers still
// stop the beam. A model breakable can pass it even without takedamage.
constexpr bool ConcussionThroughJK3MP( int traces, disruptorTarget_t target, bool damageable, bool shooter ) {
	return traces < 3 && target != disruptorTarget_t::GALAK_MECH &&
		   ( shooter || target == disruptorTarget_t::MODEL || ( damageable && target != disruptorTarget_t::MOVER ) );
}
} // namespace jkx
