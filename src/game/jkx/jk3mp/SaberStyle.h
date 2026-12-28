// Copyright (C) 2026 JKX
#pragma once
#include "../mp/SaberLoadout.h"

namespace jkx {
struct saberStylesJK3MP_t {
	int paired;
	int learned;
	int forbidden;
	int otherLearned;
	int otherForbidden;
	int single;
	int siegeMask;

	// OpenJK WP_UseFirstValidSaberStyle removes only the styles of a
	// hilt which vetoed the requested style. No valid replacement means
	// leaving the requested style unchanged.
	constexpr int FirstValid( int requested, bool lit, bool partial ) const {
		if ( !lit || requested < 1 || requested > 7 ) {
			return requested;
		}
		const int bit	  = 1 << requested;
		int		  blocked = ( forbidden & bit ) ? forbidden : 0;
		if ( paired == 6 && !partial && ( otherForbidden & bit ) ) {
			blocked |= otherForbidden;
		}
		return ClassSaberStyleJK3MP( 0xfe & ~blocked, requested, false );
	}

	constexpr int Correct( int current, bool lit, bool partial ) const {
		// ClientThink_real: a class mask has precedence over hilt rules.
		// A partly holstered pair may use a stance outside the class mask.
		if ( siegeMask ) {
			const int allowed = ClassSaberStyleJK3MP( siegeMask, current, false );
			if ( current != allowed && partial ) {
				if ( allowed == 6 ) {
					return 1;
				}
				if ( allowed == 7 && single ) {
					return single;
				}
			}
			return allowed;
		}
		if ( paired == 6 ) {
			if ( partial ) {
				return 1;
			}
			// WP_SaberStyleValidForSaber also accepts Tavion with two
			// active hilts, but only when both grant it and neither vetoes.
			const int tavion = 1 << 5;
			if ( !lit || ( current == 5 && ( learned & otherLearned & tavion ) &&
						   !( ( forbidden | otherForbidden ) & tavion ) ) ) {
				return current;
			}
			return 6;
		}
		if ( learned == ( 1 << 7 ) || current == 7 ) {
			return partial && single ? single : 7;
		}
		return current;
	}

	constexpr int Initial( int previous, int offense, bool siege ) const {
		// ClientSpawn clamps even the previous staff/dual style into the
		// ordinary range when the new equipment is a single hilt.
		int preferred = previous < 1 ? 1 : previous > 3 ? 3 : previous;
		if ( !siege && offense > 0 && preferred > offense ) {
			preferred = offense;
		}
		const int selected = paired ? paired : FirstValid( preferred, true, false );
		return Correct( selected, true, false );
	}
};
}
