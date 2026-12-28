// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "SaberMoveData.h"

namespace jkx {
// OpenJK BG_FixSaberMoveData corrects the clip only. Keep the original
// move's quadrants, counter and return, even in a mixed-title session.
constexpr saberMoveName_t SaberClipSource( gameVariant_t variant, saberMoveName_t move, bool fix ) {
	if ( variant == gameVariant_t::JK3MP && fix ) {
		switch ( move ) {
			case LS_H1_BR:
				return LS_H1_BL;
			case LS_H1_BL:
				return LS_H1_BR;
			case LS_K1_BR:
				return LS_K1_BL;
			case LS_K1_BL:
				return LS_K1_BR;
			case LS_PARRY_LR:
				return LS_PARRY_LL;
			case LS_PARRY_LL:
				return LS_PARRY_LR;
			default:
				break;
		}
	}
	return move;
}

// Outcast MP starts editAnimSpeed at zero. Multiplying it in
// BG_SaberStartTransAnim has no effect, and cgame never calls the helper.
constexpr float SaberTransitionRate( saberMoveName_t move, int style, gameVariant_t variant ) {
	if ( move < LS_T1_BR__R || move > LS_T1_BL__L || variant == gameVariant_t::JK2MP ) {
		return 1.0f;
	}
	if ( style == 1 || ( variant != gameVariant_t::JK3MP && style == 5 ) ) {
		return 1.5f;
	}
	return style == 3 ? 0.75f : 1.0f;
}

// PM_SetAnimFinal and BG_SetAnimFinal zero the blend time before computing
// torsoTimer. This deadline can precede or outlive the displayed animation.
constexpr int SaberHoldMP( bool academy, int nominal, int frame, bool holdLess, float speed, bool rage ) {
	int duration = nominal;
	if ( holdLess ) {
		if ( academy ) {
			// Raven subtracts half a frame for the torso. OpenJK later
			// changed this to a full frame, as already used for the legs.
			duration			 = int( nominal - frame * 0.5f );
			const int difference = int( duration - duration * speed );
			duration += difference;
		} else {
			duration -= 2 * frame;
		}
		duration = duration > 1 ? duration - 1 : frame;
	}
	return rage ? int( duration / 1.7 ) : duration;
}

// The held move snapshot carries the torso rate. CG_PlayerAnimation
// applies Rage differently on the legs and Speed to the legs alone.
constexpr float SaberLegRateMP( float torsoRate, bool rage, bool speed ) {
	return rage ? torsoRate / 1.7f * 1.3f : speed ? torsoRate * 1.7f : torsoRate;
}
} // namespace jkx
