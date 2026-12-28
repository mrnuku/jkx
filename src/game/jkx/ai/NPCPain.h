// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/JK2CombatPolicy.h"

namespace jk2 {
enum class painSource_t {
	ORDINARY,
	MELEE,
	ELECTROCUTION,
	CRUSH
};

// NPC_ChoosePainAnimation and NPC_GetPainChance use health after damage.
inline float NPCPainChance( painSource_t source, bool saber, bool alliedPlayer, bool desann, bool surprised, int rank,
							int skill, int health, int maximum, int damage ) {
	if ( alliedPlayer ) {
		return 1.1f;
	}
	float chance = 1.0f;
	if ( !saber && source == painSource_t::MELEE ) {
		chance = 1.0f - ( RANK_CAPTAIN - rank ) / static_cast<float>( RANK_CAPTAIN );
	} else if ( !saber && source == painSource_t::ORDINARY && !surprised && damage <= maximum / 2.0f && maximum > 0 ) {
		chance = ( maximum - health ) / ( maximum * 2.0f ) + damage / ( maximum / 2.0f );
		if ( skill == 1 ) {
			chance *= 0.5f;
		} else if ( skill != 0 ) {
			chance *= 0.1f;
		}
	}
	return desann ? chance * 0.5f : chance;
}

}
