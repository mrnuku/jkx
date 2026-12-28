// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum taunt_t {
	TAUNT_TAUNT,
	TAUNT_BOW,
	TAUNT_MEDITATE,
	TAUNT_FLOURISH,
	TAUNT_GLOAT
};

struct tauntAnim_t {
	const char *clip;
	int			blades; // -1 extinguish, 0 unchanged, 1 ignite
};

// G_TauntSound and Duel's EV_TAUNT agree on the first family.
// Only multiplayer retries another family when a sample is absent.
constexpr const char *TauntBankJK3( taunt_t taunt, bool first ) {
	switch ( taunt ) {
		case TAUNT_TAUNT:
			return first ? "anger" : "taunt";
		case TAUNT_FLOURISH:
			return first ? "deflect" : "gloat";
		case TAUNT_GLOAT:
			return "victory";
		default:
			return nullptr;
	}
}

// Raven G_SetTauntAnim chooses the same clip and blade intent in both Academy
// games. Movement admission, hand state and playback ownership differ.
inline tauntAnim_t TauntAnimJK3( taunt_t taunt, bool saber, int style ) {
	if ( taunt == TAUNT_BOW ) {
		return { "BOTH_BOW", -1 };
	}
	if ( taunt == TAUNT_MEDITATE ) {
		return { "BOTH_MEDITATE", -1 };
	}
	if ( taunt == TAUNT_TAUNT && !saber ) {
		return { "BOTH_ENGAGETAUNT", 0 };
	}
	// The original release gates flourish on the weapon, but not gloat.
	if ( style < 1 || style > 7 || ( taunt == TAUNT_FLOURISH && !saber ) ) {
		return { nullptr, 0 };
	}
	// SS_DESANN uses the strong set and SS_TAVION uses the fast set.
	const int group = style == 4 ? 3 : style == 5 ? 1 : style;
	if ( taunt == TAUNT_TAUNT ) {
		if ( group == 1 ) {
			return { "BOTH_GESTURE1", -1 };
		}
		if ( group == 6 || group == 7 ) {
			return { group == 6 ? "BOTH_DUAL_TAUNT" : "BOTH_STAFF_TAUNT", 1 };
		}
		return { "BOTH_ENGAGETAUNT", 0 };
	}
	const int index = group > 3 ? group - 3 : group - 1;
	if ( taunt == TAUNT_FLOURISH ) {
		static const char *const flourish[] = { "BOTH_SHOWOFF_FAST", "BOTH_SHOWOFF_MEDIUM", "BOTH_SHOWOFF_STRONG",
												"BOTH_SHOWOFF_DUAL", "BOTH_SHOWOFF_STAFF" };
		return { flourish[ index ], 1 };
	}
	if ( taunt == TAUNT_GLOAT ) {
		static const char *const gloat[] = { "BOTH_VICTORY_FAST", "BOTH_VICTORY_MEDIUM", "BOTH_VICTORY_STRONG",
											 "BOTH_VICTORY_DUAL", "BOTH_VICTORY_STAFF" };
		return { gloat[ index ], group >= 3 ? 1 : 0 };
	}
	return { nullptr, 0 };
}
} // namespace jkx
