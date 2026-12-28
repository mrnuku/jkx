// Copyright (C) 2026 JKX
#pragma once

#include "../../combat/HitRegion.h"

namespace jkx {
constexpr int DodgeChoicesJK3( hitLoc_t hit ) {
	return hit == HL_HEAD ? 4 : hit == HL_BACK || hit == HL_CHEST ? 6 : 0;
}

// Jedi_DodgeEvasion never forces a player to jump over a low shot.
constexpr const char *DodgeDirectionJK3( hitLoc_t hit, int choice ) {
	switch ( hit ) {
		case HL_BACK_RT:
			return "FL";
		case HL_BACK_LT:
			return "FR";
		case HL_CHEST_RT:
			return "BL";
		case HL_CHEST_LT:
			return "BR";
		case HL_HAND_RT:
		case HL_ARM_RT:
			return "L";
		case HL_HAND_LT:
		case HL_ARM_LT:
			return "R";
		case HL_BACK:
		case HL_CHEST:
		case HL_HEAD:
			return choice == 0	 ? "FL"
				   : choice == 1 ? "FR"
				   : choice == 2 ? "BL"
				   : choice == 3 ? "BR"
				   : choice == 4 ? "L"
								 : "R";
		default:
			return nullptr;
	}
}
} // namespace jkx
