// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// G_Damage tests commanded speed, not the magnitude of the world velocity.
// Q_irand(0,30) includes both endpoints for an airborne saber.
constexpr bool CanCutSpeeder( float speed, bool uncontrolled, bool thrown, int roll ) {
	return speed > 30.0f && !uncontrolled && ( !thrown || roll == 0 );
}

constexpr bool BoostBrokenSpeeder( float speed, float maximum, float vertical ) {
	return speed < maximum && vertical > -0.25f && vertical < 0.25f;
}

}
