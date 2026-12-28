// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/SaberMissile.h"

namespace jkx {
// WP_SaberStartMissileBlockCheck prepares a pose only. Neither the
// impact rank test nor the defender's narrower impact cone belongs here.
constexpr bool MissilePoseJK3MP( bool activeBlocking, bool lit, bool busy, bool hand, bool attack, bool special,
								 bool transition ) {
	return activeBlocking && lit && !busy && !hand && !attack && !special && !transition;
}

constexpr bool MissileCandidateJK3MP( bool own, bool moving, bool thermal, bool splash ) {
	return !own && moving && !thermal && !splash;
}
} // namespace jkx
