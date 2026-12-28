// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"
#include "../gamesys/Taunt.h"

namespace jkx {
// PM_GetSaberStance in Outcast MP falls back to fast. The campaigns
// and Academy MP instead share the medium/Desann and fast/Tavion pairs.
constexpr int ReadyStyle( gameVariant_t variant, int style ) {
	if ( variant == gameVariant_t::JK2MP ) {
		return style == 2 || style == 3 ? style : 1;
	}
	if ( style == 6 || style == 7 ) {
		return variant == gameVariant_t::JK2SP ? 2 : style;
	}
	return style == 1 || style == 5 ? 1 : style == 3 ? 3 : 2;
}

constexpr const char *ReadyStance( int style ) {
	return style == 1	? "BOTH_SABERFAST_STANCE"
		   : style == 3 ? "BOTH_SABERSLOW_STANCE"
		   : style == 6 ? "BOTH_SABERDUAL_STANCE"
		   : style == 7 ? "BOTH_SABERSTAFF_STANCE"
						: "BOTH_STAND2";
}

// PM_Footsteps selects the static WeaponReadyAnim in JK2MP, and the
// current anim level independently of custom torso clips in campaign.
constexpr const char *StandingSaberLegs( gameVariant_t variant, int style, const char *torso, bool guiding ) {
	if ( variant == gameVariant_t::JK2MP ) {
		return "BOTH_STAND2";
	}
	if ( variant == gameVariant_t::JK3MP ) {
		return torso;
	}
	return guiding ? "BOTH_SABERPULL" : ReadyStance( style );
}

constexpr const char *HiltGestureKey( taunt_t taunt, bool saber, bool multiplayer ) {
	if ( !saber && ( !multiplayer || taunt == TAUNT_TAUNT || taunt == TAUNT_FLOURISH ) ) {
		return nullptr;
	}
	switch ( taunt ) {
		case TAUNT_TAUNT:
			return "tauntAnim";
		case TAUNT_BOW:
			return "bowAnim";
		case TAUNT_MEDITATE:
			return "meditateAnim";
		case TAUNT_FLOURISH:
			return "flourishAnim";
		case TAUNT_GLOAT:
			return "gloatAnim";
	}
	return nullptr;
}

// In OpenJK the custom taunt and gloat skip the entire style switch,
// including its blade changes. The other three change blades separately.
constexpr tauntAnim_t HiltGesture( taunt_t taunt, const char *clip, tauntAnim_t fallback ) {
	if ( !clip ) {
		return fallback;
	}
	return { clip, taunt == TAUNT_BOW || taunt == TAUNT_MEDITATE ? -1 : taunt == TAUNT_FLOURISH ? 1 : 0 };
}
} // namespace jkx
