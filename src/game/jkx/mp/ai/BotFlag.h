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
}
