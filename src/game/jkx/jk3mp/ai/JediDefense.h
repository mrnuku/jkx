// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/JediTactics.h"

namespace jkx {

// Jedi_CheckFlipEvasions only releases off a hit on the wall side,
// away from the lead-in and landing frames of the run.
constexpr bool JediWallReleaseJK3MP( int wall, float side, int elapsed, int remaining ) {
	return wall * side > 0 && elapsed > 400 && remaining > 400;
}

constexpr jk2::jediDefense_t JediFlipResponseJK3MP( bool cartwheel ) {
	// Wall flips and runs use the ordinary rank delay plus 100 ms.
	return cartwheel ? jk2::jediDefense_t::CARTWHEEL : jk2::jediDefense_t::OTHER;
}

// SaberBlock checks the first blade again after a failed strafe or a
// 4..12 defense choice. An attack has already had its early projection.
constexpr bool JediLateBlockJK3MP( int choice, jk2::jediEvade_t action, bool flying, bool swing ) {
	return !flying && !swing && ( ( choice >= 4 && choice <= 12 ) || action == jk2::jediEvade_t::BLOCK );
}

constexpr bool JediBladeSampleJK3MP( bool sameOwner, int age, int maxAge, float travelSq, float maxStep ) {
	return sameOwner && age > 0 && age <= maxAge && travelSq <= maxStep * maxStep;
}

// WP_MissileBlockForBlock assigns the projectile animation, which must
// not arm the immediate Jedi_AttackDecide melee counter.
constexpr saberMoveName_t JediGuardMoveJK3MP( saberMoveName_t guard, bool missile ) {
	return missile && guard >= LS_PARRY_UP && guard <= LS_PARRY_LL
			   ? static_cast<saberMoveName_t>( LS_REFLECT_UP + ( guard - LS_PARRY_UP ) )
			   : guard;
}

constexpr bool JediQuickReactionsJK3MP( bool jedi, bool tavion, int rank, int defense, int skill ) {
	return ( jedi && rank == jk2::RANK_COMMANDER ) || tavion || ( defense > 1 && skill > 1 ) ||
		   ( defense > 2 && skill > 0 );
}

constexpr int JediDodgeTimeJK3MP( int duration, int rank, bool desann ) {
	return duration - ( rank > jk2::RANK_LT_COMM && !desann ? 200 : 0 );
}

constexpr int JediEvasionChanceJK3MP( bool attacking, bool lightning ) {
	return lightning ? 50 : ( attacking ? 90 : 30 );
}

constexpr saberMoveName_t JediGuardJK3MP( jk2::guardSide_t side ) {
	switch ( side ) {
		case jk2::guardSide_t::UPPER_LEFT:
			return LS_PARRY_UL;
		case jk2::guardSide_t::UPPER_RIGHT:
			return LS_PARRY_UR;
		case jk2::guardSide_t::LOWER_LEFT:
			return LS_PARRY_LL;
		case jk2::guardSide_t::LOWER_RIGHT:
			return LS_PARRY_LR;
		default:
			return LS_PARRY_UP;
	}
}

} // namespace jkx
