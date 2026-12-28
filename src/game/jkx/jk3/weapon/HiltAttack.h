// Copyright (C) 2026 JKX
#pragma once
#include "../../weapon/SaberMoveData.h"

namespace jkx {
// Both Academy loaders accept attack names only. Numeric retail indices
// are different from the controller indices, especially after the basic cuts.
inline int HiltMoveNameJK3( const char *name, int ( *compare )( const char *, const char * ) ) {
	if ( !name || !*name ) {
		return -1;
	}

	struct entry_t {
		const char	   *name;
		saberMoveName_t move;
	};

	static const entry_t moves[] = {
		{ "LS_NONE", LS_NONE },
		{ "LS_A_TL2BR", LS_A_TL2BR },
		{ "LS_A_L2R", LS_A_L2R },
		{ "LS_A_BL2TR", LS_A_BL2TR },
		{ "LS_A_BR2TL", LS_A_BR2TL },
		{ "LS_A_R2L", LS_A_R2L },
		{ "LS_A_TR2BL", LS_A_TR2BL },
		{ "LS_A_T2B", LS_A_T2B },
		{ "LS_A_BACKSTAB", LS_A_BACKSTAB },
		{ "LS_A_BACK", LS_A_BACK },
		{ "LS_A_BACK_CR", LS_A_BACK_CR },
		{ "LS_A_LUNGE", LS_A_LUNGE },
		{ "LS_A_JUMP_T__B_", LS_A_JUMP_T__B_ },
		{ "LS_A_FLIP_STAB", LS_A_FLIP_STAB },
		{ "LS_A_FLIP_SLASH", LS_A_FLIP_SLASH },
		{ "LS_JUMPATTACK_CART_LEFT", LS_JUMPATTACK_CART_LEFT },
		{ "LS_JUMPATTACK_ARIAL_RIGHT", LS_JUMPATTACK_ARIAL_RIGHT },
		{ "LS_LEAP_ATTACK", LS_LEAP_ATTACK },
		{ "LS_ROLL_STAB", LS_ROLL_STAB },
		{ "LS_JUMPATTACK_DUAL", LS_JUMPATTACK_DUAL },
		{ "LS_JUMPATTACK_ARIAL_LEFT", LS_JUMPATTACK_ARIAL_LEFT },
		{ "LS_JUMPATTACK_CART_RIGHT", LS_JUMPATTACK_CART_RIGHT },
		{ "LS_JUMPATTACK_STAFF_LEFT", LS_JUMPATTACK_STAFF_LEFT },
		{ "LS_JUMPATTACK_STAFF_RIGHT", LS_JUMPATTACK_STAFF_RIGHT },
		{ "LS_BUTTERFLY_LEFT", LS_BUTTERFLY_LEFT },
		{ "LS_BUTTERFLY_RIGHT", LS_BUTTERFLY_RIGHT },
		{ "LS_A_BACKFLIP_ATK", LS_A_BACKFLIP_ATK },
		{ "LS_SPINATTACK_DUAL", LS_SPINATTACK_DUAL },
		{ "LS_SPINATTACK", LS_SPINATTACK },
		{ "LS_SWOOP_ATTACK_RIGHT", LS_SWOOP_ATTACK_RIGHT },
		{ "LS_SWOOP_ATTACK_LEFT", LS_SWOOP_ATTACK_LEFT },
		{ "LS_TAUNTAUN_ATTACK_RIGHT", LS_TAUNTAUN_ATTACK_RIGHT },
		{ "LS_TAUNTAUN_ATTACK_LEFT", LS_TAUNTAUN_ATTACK_LEFT },
		{ "LS_KICK_F", LS_KICK_F },
		{ "LS_KICK_B", LS_KICK_B },
		{ "LS_KICK_R", LS_KICK_R },
		{ "LS_KICK_L", LS_KICK_L },
		{ "LS_KICK_S", LS_KICK_S },
		{ "LS_KICK_BF", LS_KICK_BF },
		{ "LS_KICK_RL", LS_KICK_RL },
		{ "LS_KICK_F_AIR", LS_KICK_F_AIR },
		{ "LS_KICK_B_AIR", LS_KICK_B_AIR },
		{ "LS_KICK_R_AIR", LS_KICK_R_AIR },
		{ "LS_KICK_L_AIR", LS_KICK_L_AIR },
		{ "LS_STABDOWN", LS_STABDOWN },
		{ "LS_STABDOWN_STAFF", LS_STABDOWN_STAFF },
		{ "LS_STABDOWN_DUAL", LS_STABDOWN_DUAL },
		{ "LS_DUAL_SPIN_PROTECT", LS_DUAL_SPIN_PROTECT },
		{ "LS_STAFF_SOULCAL", LS_STAFF_SOULCAL },
		{ "LS_A1_SPECIAL", LS_A1_SPECIAL },
		{ "LS_A2_SPECIAL", LS_A2_SPECIAL },
		{ "LS_A3_SPECIAL", LS_A3_SPECIAL },
		{ "LS_UPSIDE_DOWN_ATTACK", LS_UPSIDE_DOWN_ATTACK },
		{ "LS_PULL_ATTACK_STAB", LS_PULL_ATTACK_STAB },
		{ "LS_PULL_ATTACK_SWING", LS_PULL_ATTACK_SWING },
		{ "LS_SPINATTACK_ALORA", LS_SPINATTACK_ALORA },
		{ "LS_DUAL_FB", LS_DUAL_FB },
		{ "LS_DUAL_LR", LS_DUAL_LR },
		{ "LS_HILT_BASH", LS_HILT_BASH },
	};
	for ( const entry_t &entry : moves ) {
		if ( compare( name, entry.name ) == 0 ) {
			return entry.move;
		}
	}
	return -1;
}

// A concrete replacement on either hilt beats a veto on the other.
// An omitted field (-1) and explicit LS_NONE must remain distinguishable.
constexpr int HiltAttackChoiceJK3( int primary, int secondary ) {
	if ( primary > LS_NONE ) {
		return primary;
	}
	if ( secondary > LS_NONE ) {
		return secondary;
	}
	return primary == LS_NONE || secondary == LS_NONE ? LS_NONE : -1;
}
}
