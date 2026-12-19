#pragma once
#include "../gamesys/Taunt.h"
#include "ForcePowers.h"

namespace jkx {
// PM_Animate accepts the Outcast gesture while running. Academy's
// G_SetTauntAnim checks input before any hilt or sound changes.
constexpr bool AdmitTauntMP( bool academy, taunt_t taunt, bool duel, bool moving, bool busy ) {
	return !busy && ( !academy || !moving ) && ( taunt == TAUNT_TAUNT || ( academy && duel ) );
}

constexpr handExtend_t TauntHandMP( taunt_t taunt ) {
	switch ( taunt ) {
		case TAUNT_TAUNT:
			return handExtend_t::Taunt;
		case TAUNT_BOW:
			return handExtend_t::Bow;
		case TAUNT_MEDITATE:
			return handExtend_t::Meditate;
		case TAUNT_FLOURISH:
			return handExtend_t::Flourish;
		case TAUNT_GLOAT:
			return handExtend_t::Gloat;
	}
	return handExtend_t::None;
}

constexpr int TauntNumberMP( handExtend_t hand ) {
	switch ( hand ) {
		case handExtend_t::Taunt:
			return TAUNT_TAUNT;
		case handExtend_t::Bow:
			return TAUNT_BOW;
		case handExtend_t::Meditate:
			return TAUNT_MEDITATE;
		case handExtend_t::Flourish:
			return TAUNT_FLOURISH;
		case handExtend_t::Gloat:
			return TAUNT_GLOAT;
		default:
			return -1;
	}
}

inline tauntAnim_t TauntAnimMP( bool academy, taunt_t taunt, bool saber, int style ) {
	return academy ? TauntAnimJK3( taunt, saber, style ) : tauntAnim_t{ "BOTH_ENGAGETAUNT", 0 };
}
} // namespace jkx
