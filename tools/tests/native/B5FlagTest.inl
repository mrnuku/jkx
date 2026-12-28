// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotFlag.h"

static constexpr bool CheckFlagSquadOrders( ) {
	using role = jkx::ctfState_t;
	int order  = 0;
	return jkx::FlagSquadOrder( role::none, order, true, true, 5, 1 ) == role::retrieval &&
		   jkx::FlagSquadOrder( role::getFlagHome, order, true, true, 5, 1 ) == role::getFlagHome &&
		   jkx::FlagSquadOrder( role::none, order, true, true, 5, 1 ) == role::defender &&
		   jkx::FlagSquadOrder( role::none, order, true, true, 5, 1 ) == role::attacker &&
		   jkx::FlagSquadOrder( role::none, order, true, true, 5, 1 ) == role::guardCarrier && order == 4;
}

static_assert( CheckFlagSquadOrders( ) );
static_assert( jkx::FlagRole( jkx::ctfState_t::attacker, true, 1, 1, true, 0 ) == jkx::ctfState_t::retrieval );
static_assert( jkx::FlagRole( jkx::ctfState_t::defender, true, 2, 1, true, 0 ) == jkx::ctfState_t::getFlagHome );
static_assert( jkx::FlagRole( jkx::ctfState_t::getFlagHome, false, 2, 1, true, 0 ) == jkx::ctfState_t::none );
static_assert( jkx::FlagRole( jkx::ctfState_t::attacker, true, 2, 1, true, 2 ) == jkx::ctfState_t::defender );
static_assert( jkx::TrackFlagCarrier( jkx::ctfState_t::retrieval ) &&
			   jkx::TrackFlagCarrier( jkx::ctfState_t::guardCarrier ) );
static_assert( jkx::GatherFlagWeapon( 0, 999 ) && !jkx::GatherFlagWeapon( 0, 1000 ) );
static_assert( jkx::ChaseFlagWeapon( 0, 1000, true ) && !jkx::ChaseFlagWeapon( 0, 5000, true ) );
static_assert( !jkx::ChaseFlagWeapon( 0, 1000, false ) && !jkx::ChaseFlagWeapon( 1, 1000, true ) );
static_assert( jkx::KeepDroppedFlagPoint( 128 ) && !jkx::KeepDroppedFlagPoint( 129 ) );
static_assert( jkx::ReachDroppedFlag( 256 ) && !jkx::ReachDroppedFlag( 257 ) );
