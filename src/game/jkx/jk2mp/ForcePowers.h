// Copyright (C) 2026 JKX
#pragma once
#include "../mp/ForcePowers.h"
#include "../mp/DeathDrops.h"

namespace jkx {
// WP_ForcePowersUpdate keeps the recovery in HANDEXTEND_KNOCKDOWN through its deadline.
inline int UpdateKnockdown( handExtend_t &hand, int &until, int now, int upmove, int rank ) {
	if ( !KnockedDown( hand ) || now <= until ) {
		return 0;
	}
	if ( hand == handExtend_t::Knockdown || hand == handExtend_t::QuickKnockdown ) {
		if ( upmove && rank > 1 ) {
			hand  = handExtend_t::ForceGetup;
			until = now + 800;
			return 300;
		}
		if ( hand == handExtend_t::QuickKnockdown ) {
			hand  = handExtend_t::QuickGetup;
			until = now + 600;
			return 200;
		}
		hand  = handExtend_t::Getup;
		until = now + 1000;
	} else {
		hand  = handExtend_t::None;
		until = 0;
	}
	return 0;
}

constexpr bool ThrowKnockdown( int rank, int defense, float distance ) {
	return rank == 3 && defense < rank && distance <= 128;
}

constexpr bool MindTrickTarget( int rank, bool aimed, bool inBox, bool inPVS ) {
	return ( rank == 1 && aimed ) || ( rank == 2 && inBox ) || ( rank == 3 && inPVS );
}
}
