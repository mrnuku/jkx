// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// WP_SaberApplyDamage applies these skill limits after the ordinary
// location and weapon clamps. A subboss gets only the outgoing limit.
constexpr float SaberDamageCapJK3SP( float damage, int skill, bool playerVictim, bool npcAttacker, bool boss,
									 bool duelist ) {
	int limit;
	if ( playerVictim ) {
		if ( !npcAttacker || ( !boss && skill >= 3 ) ) {
			return damage;
		}
		limit = boss ? ( skill + 1 ) * 4 + 3 : ( skill + 1 ) * 10 + 20;
	} else {
		if ( !boss && !duelist ) {
			return damage;
		}
		limit = boss ? ( 3 - skill ) * 5 + 10 : ( 3 - skill ) * 15 + 30;
	}
	return damage > limit ? float( limit ) : damage;
}
} // namespace jkx
