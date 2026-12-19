#pragma once
#include "../gamesys/Taunt.h"
#include "ForcePowers.h"

namespace jkx {
// Outcast PM_Animate checks BUTTON_GESTURE each frame, so the next
// gesture can start as soon as the torso timer expires while still held.
constexpr bool HeldGestureJK2MP( bool held, bool newFrame, int now, int handUntil, int retry ) {
	return held && newFrame && now >= handUntil && now >= retry;
}

// PM_Animate accepts the Outcast gesture while running. Academy's
// G_SetTauntAnim checks input before any hilt or sound changes.
constexpr bool AdmitTauntMP( bool academy, taunt_t taunt, bool duel, bool moving, bool busy ) {
	return !busy && ( !academy || !moving ) && ( taunt == TAUNT_TAUNT || ( academy && duel ) );
}

// Academy CG_EntityEvent, EV_TAUNT. Retry only after a missing
// numbered slot, with a fresh number for each attempt. Returning NULL
// leaves the ordinary unnumbered taunt to the caller.
constexpr const char *DuelTauntBankJK3( taunt_t taunt, bool first, int attempt ) {
	switch ( taunt ) {
		case TAUNT_TAUNT:
			if ( !attempt ) {
				return first ? "anger" : "taunt";
			}
			return !first && attempt == 1 ? "anger" : nullptr;
		case TAUNT_FLOURISH:
			if ( !attempt ) {
				return first ? "deflect" : "gloat";
			}
			if ( attempt == 1 ) {
				return first ? "gloat" : "deflect";
			}
			return attempt == 2 ? "anger" : nullptr;
		case TAUNT_GLOAT:
			return !attempt ? "victory" : nullptr;
		default:
			return nullptr;
	}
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

// PmoveSingle clears HANDEXTEND_TAUNT on an interruption. Only the
// meditation exit retains a timer for both channels after the hand is free.
// Spawn, knockdown recovery and other cancellations clear both fields.
constexpr bool MeditationExitMP( bool academy, handExtend_t hand, int until, int now ) {
	return academy && hand == handExtend_t::None && until > 0 && until > now;
}

constexpr void InterruptTauntMP( handExtend_t &hand, int &until, int now, int exitLength ) {
	until = hand == handExtend_t::Meditate && exitLength > 0 ? now + exitLength : 0;
	hand  = handExtend_t::None;
}

inline tauntAnim_t TauntAnimMP( bool academy, taunt_t taunt, bool saber, int style ) {
	return academy ? TauntAnimJK3( taunt, saber, style ) : tauntAnim_t{ "BOTH_ENGAGETAUNT", 0 };
}
} // namespace jkx
