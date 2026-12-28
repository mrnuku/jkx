// Copyright (C) 2026 JKX
#pragma once

#include "../../jk3/weapon/RollStab.h"

namespace jkx {

// A blocked NPC roll is legal against ordinary geometry, but never a
// bot clip. An unobstructed path instead requires ground at the far end.
constexpr bool RollClearanceJK3( bool blocked, bool botClip, bool floor ) {
	return blocked ? !botClip : floor;
}

// PM_NPCCheckAttackRoll draws before checking the enemy. Direct control
// permits a button press, but never supplies the automatic attack.
constexpr int AttackRollChoicesJK3( bool controlled, bool aboveCrewman, int skill ) {
	if ( controlled || !aboveCrewman ) {
		return 0;
	}
	return skill <= 0 ? 4 : ( skill >= 3 ? 1 : 4 - skill );
}

constexpr bool AttackRollTargetJK3( float vertical, float horizontalSquared, float yaw, float pitch ) {
	return vertical > -32.0f && vertical < 32.0f && horizontalSquared < 128.0f * 128.0f && yaw >= -30.0f &&
		   yaw <= 30.0f && pitch >= -90.0f && pitch <= 90.0f;
}

} // namespace jkx
