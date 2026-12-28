// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/DeathDrops.h"

namespace {
using jkx::DeathDropCount;
using jkx::ReserveSaberForCut;
using jkx::weapon_t;

constexpr bool CampaignDropCounts( bool academy ) {
	return DeathDropCount( weapon_t::WP_BLASTER_PISTOL, academy, false ) == -1 &&
		   DeathDropCount( weapon_t::WP_STUN_BATON, academy, false ) == ( academy ? -1 : 20 ) &&
		   DeathDropCount( weapon_t::WP_MELEE, academy, false ) == -1 &&
		   DeathDropCount( weapon_t::WP_BRYAR_PISTOL, academy, false ) == ( academy ? -1 : 20 ) &&
		   DeathDropCount( weapon_t::WP_BLASTER, academy, false ) == 15 &&
		   DeathDropCount( weapon_t::WP_DISRUPTOR, academy, false ) == 20 &&
		   DeathDropCount( weapon_t::WP_BOWCASTER, academy, false ) == 5 &&
		   DeathDropCount( weapon_t::WP_REPEATER, academy, false ) == 20 &&
		   DeathDropCount( weapon_t::WP_DEMP2, academy, false ) == 10 &&
		   DeathDropCount( weapon_t::WP_FLECHETTE, academy, false ) == 30 &&
		   DeathDropCount( weapon_t::WP_ROCKET_LAUNCHER, academy, false ) == 3 &&
		   DeathDropCount( weapon_t::WP_THERMAL, academy, false ) == 4 &&
		   DeathDropCount( weapon_t::WP_TRIP_MINE, academy, false ) == 3 &&
		   DeathDropCount( weapon_t::WP_DET_PACK, academy, false ) == 1 &&
		   DeathDropCount( weapon_t::WP_CONCUSSION, academy, false ) == ( academy ? 200 : -1 ) &&
		   DeathDropCount( weapon_t::WP_THERMAL, academy, true ) == 0 &&
		   DeathDropCount( weapon_t::WP_ROCKET_LAUNCHER, academy, true ) == 0;
}

static_assert( CampaignDropCounts( false ) && CampaignDropCounts( true ) );
static_assert( ReserveSaberForCut( false, jkx::HL_HAND_RT ) && !ReserveSaberForCut( false, jkx::HL_ARM_RT ) );
static_assert( ReserveSaberForCut( true, jkx::HL_ARM_RT ) && ReserveSaberForCut( true, jkx::HL_BACK_LT ) &&
			   ReserveSaberForCut( true, jkx::HL_CHEST_RT ) && !ReserveSaberForCut( true, jkx::HL_HAND_LT ) );
}
