// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both ai_main.c versions assign non-carriers in alternating attack and defense slots.
enum class ctfState_t {
	none,
	attacker,
	defender,
	retrieval,
	guardCarrier,
	getFlagHome
};

constexpr ctfState_t CommanderBotCTFAI( int order, bool weHaveEnemyFlag, bool enemyHasOurFlag ) {
	if ( order & 1 ) {
		return weHaveEnemyFlag && ( order & 2 ) ? ctfState_t::guardCarrier : ctfState_t::defender;
	}
	if ( enemyHasOurFlag && ( ( order & 2 ) != 0 ) != weHaveEnemyFlag ) {
		return ctfState_t::retrieval;
	}
	return ctfState_t::attacker;
}

constexpr ctfState_t FlagCarrierOrder( int numOnMyTeam, int numAttackers, bool enemyHasOurFlag ) {
	if ( enemyHasOurFlag && ( numOnMyTeam < 2 || !numAttackers ) ) {
		return ctfState_t::retrieval;
	}
	return ctfState_t::getFlagHome;
}

// A homebound carrier does not consume an alternating squad order.
constexpr ctfState_t FlagSquadOrder( ctfState_t current, int &order, bool ours, bool theirs, int teammates,
									 int attackers ) {
	if ( current == ctfState_t::getFlagHome ) {
		return FlagCarrierOrder( teammates, attackers, theirs );
	}
	return CommanderBotCTFAI( order++, ours, theirs );
}

constexpr ctfState_t FlagRole( ctfState_t current, bool carrying, int teammates, int attackers, bool stolen,
							   int forced ) {
	if ( current == ctfState_t::none ) {
		return current;
	}
	if ( forced > 0 && forced <= static_cast<int>( ctfState_t::getFlagHome ) ) {
		return static_cast<ctfState_t>( forced );
	}
	if ( carrying ) {
		return FlagCarrierOrder( teammates, attackers, stolen );
	}
	return current == ctfState_t::getFlagHome ? ctfState_t::none : current;
}

constexpr bool TrackFlagCarrier( ctfState_t role ) {
	return role == ctfState_t::retrieval || role == ctfState_t::guardCarrier;
}

constexpr bool GatherFlagWeapon( int weapon, int age ) {
	return weapon == 0 && age < 1000;
}

constexpr bool ChaseFlagWeapon( int weapon, int age, bool weighted ) {
	return weapon == 0 && age >= 1000 && age < 5000 && weighted;
}

constexpr bool KeepDroppedFlagPoint( float distance ) {
	return distance <= 128;
}

constexpr bool ReachDroppedFlag( float distance ) {
	return distance <= 256;
}
}
