// Copyright (C) 2026 JKX
#pragma once

#include "SaberMoveData.h"

namespace jkx {
// PM_VelocityForBlockedMove uses right-positive quadrants. Only the five
// successful parry conversions produce LS_K1 moves in the contact pass.
constexpr int BlockedDisarmSideSP( saberMoveName_t move ) {
	return move == LS_K1_TR || move == LS_K1_BR ? 1 : move == LS_K1_TL || move == LS_K1_BL ? -1 : 0;
}

constexpr int BlockedDisarmHeightSP( saberMoveName_t move ) {
	return move == LS_K1_T_ ? 2 : move == LS_K1_BR || move == LS_K1_BL ? -1 : 1;
}

constexpr bool BreakableMoveJK3SP( saberMoveName_t move ) {
	return !( move >= LS_S_TL2BR && move <= LS_S_T2B ) && !( move >= LS_T1_BR__R && move <= LS_T1_BL__L ) &&
		   !( move >= LS_A_TL2BR && move <= LS_A_FLIP_SLASH ) &&
		   !( move >= LS_JUMPATTACK_CART_LEFT && move <= LS_HILT_BASH );
}

constexpr bool HiltBreakRollJK3SP( bool sword, int roll ) {
	return sword || roll == 0;
}

constexpr float FlightGuardExtentMP( bool academy, bool vertical ) {
	return academy ? 3.0f : vertical ? 8.0f : 24.0f;
}

constexpr bool ExtraDefenseJK3MP( saberMoveName_t move ) {
	return move == LS_SPINATTACK_DUAL || move == LS_SPINATTACK || move == LS_DUAL_SPIN_PROTECT ||
		   move == LS_STAFF_SOULCAL || ( move >= LS_A1_SPECIAL && move <= LS_A3_SPECIAL ) || move == LS_JUMPATTACK_DUAL;
}

// WP_SaberDamageTrace uses an inclusive draw. Only an attack or spin
// improves the defender's chance; the bonus also applies only then.
constexpr int FlightSwatLimitSP( bool attacking, int power, int bonus ) {
	return !attacking ? 5 : ( power > 2 ? 1 : 2 ) - bonus;
}
} // namespace jkx
