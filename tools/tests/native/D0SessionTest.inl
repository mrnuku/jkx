#include "../../../src/game/jkx/mp/DuelSession.h"

constexpr bool CheckDuelSession( jkx::gameVariant_t variant, jkx::gameVariant_t other, bool power ) {
	const jkx::duelSession_t saved = { { 3, variant, 1, power, 2 }, 5, 6, jkx::duelTeam_t::LONE, true };
	jkx::duelSession_t		 slot  = saved;
	if ( !slot.Take( 3, variant, 1, power ) || slot.Take( 3, variant, 1, power ) || slot.wins != 5 ||
		 slot.losses != 6 || slot.role != jkx::duelTeam_t::LONE ) {
		return false;
	}
	slot = saved;
	if ( slot.Take( 4, variant, 1, power ) || slot.Take( 3, variant, 1, power ) ) {
		return false;
	}
	slot = saved;
	if ( slot.Take( 3, other, 1, power ) ) {
		return false;
	}
	slot = saved;
	if ( slot.Take( 3, variant, 2, power ) ) {
		return false;
	}
	slot = saved;
	return !slot.Take( 3, variant, 1, !power );
}

static_assert( CheckDuelSession( jkx::gameVariant_t::JK2MP, jkx::gameVariant_t::JK3MP, false ) );
static_assert( CheckDuelSession( jkx::gameVariant_t::JK3MP, jkx::gameVariant_t::JK2MP, false ) );
static_assert( CheckDuelSession( jkx::gameVariant_t::JK3MP, jkx::gameVariant_t::JK2MP, true ) );
