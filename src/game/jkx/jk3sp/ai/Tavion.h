// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Jedi_CombatDistance receives integer reach after subtracting saber length.
constexpr bool ScepterSlamJK3( int reach, int aggression ) {
	return reach <= -16 || ( reach <= 0 && aggression < 4 );
}

constexpr int ScepterBeamDamageJK3( int skill, int roll ) {
	return ( 10 + roll ) * ( skill + 1 );
}

// An impact still plays on a rejected trace. Only a damageable contact
// outside the wielder's own class (or her chosen enemy) ends the sweep.
constexpr bool ScepterBeamHitJK3( bool damageable, bool sameClass, bool enemy ) {
	return damageable && ( !sameClass || enemy );
}

constexpr float ScepterThrowJK3( float distance, int skill ) {
	const float impulse = 10.0f + ( 300.0f - distance ) / ( skill > 1 ? 2.0f : 4.0f );
	const float cap		= skill > 1 ? 150.0f : 85.0f;
	return impulse > cap ? cap : impulse;
}

// The inner shock hits airborne targets too. The outer ring shakes the ground.
constexpr bool ScepterKnockdownJK3( float distance, bool grounded ) {
	return distance < 150.0f || ( distance <= 300.0f && grounded );
}

constexpr int SwordRechargeHealthJK3( int health, int maximum, int roll ) {
	const int value = health + 1 + roll;
	return value > maximum ? maximum : value;
}

}
