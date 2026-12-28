// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/Heal.h"
#include "src/game/jkx/jk3sp/force/Policy.h"

static_assert( jkx::HealBusySP( false, false, true, 0, 100 ) );
static_assert( !jkx::HealBusySP( true, false, true, 100, 100 ) );
static_assert( jkx::HealBusySP( true, true, true, 100, 100 ) );
static_assert( jkx::HealBusySP( true, false, false, 101, 100 ) );
static_assert( jkx::HealStepSP( 1, false, true, 101, 100, true ) == jkx::healStepSP_t::Stop );
static_assert( jkx::HealStepSP( 2, true, true, 101, 100, true ) == jkx::healStepSP_t::Stop );
static_assert( jkx::HealStepSP( 2, false, true, 100, 100, false ) == jkx::healStepSP_t::Wait );
static_assert( jkx::HealStepSP( 2, false, true, 101, 100, false ) == jkx::healStepSP_t::Stop );
static_assert( jkx::HealStepSP( 2, false, true, 101, 100, true ) == jkx::healStepSP_t::Heal );
static_assert( jkx::HealStepSP( 3, true, true, 101, 100, true ) == jkx::healStepSP_t::Heal );
static_assert( jkx::HealIntervalSP( 2 ) == 200 && jkx::HealIntervalSP( 3 ) == 50 );
static_assert( jkx::AbsorbBalanceJK3( 120, 100, 0, 2 ) == 100 );
static_assert( jkx::AbsorbBalanceJK3( 119, 130, 1, 3 ) == 120 );
static_assert( jkx::AbsorbBalanceJK3( 119, 130, 15, 3 ) == 130 );
static_assert( !jkx::RageReadyJK3( true, 25, 100, 100 ) && jkx::RageReadyJK3( true, 25, 100, 101 ) );
static_assert( !jkx::RageReadyJK3( true, 24, 0, 101 ) && jkx::RageReadyJK3( false, 10, 0, 101 ) );
static_assert( !jkx::RageReadyJK3( false, 9, 0, 101 ) );
static_assert( jkx::ForceGestureLegsJK3( jkx::campaignPower_t::Protect, 2 ) );
static_assert( !jkx::ForceGestureLegsJK3( jkx::campaignPower_t::Absorb, 2 ) );
static_assert( jkx::SightVisible( 1, false, true, 5000.0f, -1.0f ) );
static_assert( !jkx::SightVisible( 1, false, false, 80.0f, 1.0f ) );
static_assert( jkx::SightVisible( 2, false, false, 127.0f, -1.0f ) );
static_assert( !jkx::SightVisible( 2, false, false, 128.0f, -1.0f ) );
