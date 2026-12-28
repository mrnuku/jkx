// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/SaberMoveData.h"

namespace jkx {
// PM_WeaponLightsaber consumes the start before another AI button press can
// choose a new cut. A replaced torso pose must never advance a stale strike.
constexpr saberMoveName_t NPCSaberNextJK3MP( saberMoveName_t move, bool interrupted, saberMoveName_t attack,
											 saberMoveName_t idle ) {
	const bool committed = ( move >= LS_S_TL2BR && move <= LS_S_T2B ) || ( move >= LS_T1_BR__R && move <= LS_T1_BL__L );
	return interrupted ? LS_READY : committed ? attack : idle;
}

constexpr saberMoveName_t NPCSaberIntentJK3MP( saberMoveName_t opener ) {
	return opener >= LS_S_TL2BR && opener <= LS_S_T2B
			   ? static_cast<saberMoveName_t>( LS_A_TL2BR + ( opener - LS_S_TL2BR ) )
			   : opener;
}

constexpr bool NPCSaberCanAttackJK3MP( int style, int holstered, bool inFlight ) {
	return holstered < 2 && ( !inFlight || ( style == 6 && !holstered ) );
}

constexpr bool NPCHeldBladeJK3MP( int index, int holstered, bool inFlight, bool dual ) {
	if ( holstered >= 2 || ( inFlight && index < 8 ) ) {
		return false;
	}
	// With one hilt the partial state retracts extra blades. With two
	// hilts it switches off the entire second saber instead.
	return !holstered || index == 0 || ( dual && index < 8 );
}

constexpr bool NPCMirrorOpeningJK3SP( saberMoveName_t move ) {
	return move == LS_S_L2R || move == LS_S_R2L || move == LS_S_T2B;
}

constexpr bool NPCSaberAcceptJK3MP( saberMoveName_t current, saberMoveName_t requested, bool recoil,
									saberMoveName_t next ) {
	return current == LS_READY || recoil || ( next > LS_READY && requested == next );
}
} // namespace jkx
