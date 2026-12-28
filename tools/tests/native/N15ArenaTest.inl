// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Beast.h"

namespace {

static_assert( jkx::BeastRoarReadyJK3( true, 0, 1000 ) );
static_assert( !jkx::BeastRoarReadyJK3( true, 1, 20000 ) );
static_assert( !jkx::BeastRoarReadyJK3( false, 5000, 5000 ) );
static_assert( jkx::BeastRoarReadyJK3( false, 5000, 5001 ) );
static_assert( jkx::BeastChargeJK3MP( true, 170, -30, 30 ) );
static_assert( jkx::BeastChargeJK3MP( true, 330, 30, -30 ) );
static_assert( !jkx::BeastChargeJK3MP( true, 331, 0, 0 ) );
static_assert( jkx::BeastChargeJK3MP( false, 270, 20, -20 ) );
static_assert( jkx::BeastChargeJK3MP( false, 430, -20, 20 ) );
static_assert( !jkx::BeastChargeJK3MP( false, 350, 21, 0 ) );
static_assert( !jkx::BeastChargeJK3MP( false, 350, 0, -21 ) );
static_assert( jkx::RancorStrikeJK3MP( true, true, true, true ).delay == 450 );
static_assert( jkx::RancorStrikeJK3MP( true, false, true, false ).delay == 900 );
static_assert( jkx::RancorStrikeJK3MP( false, false, true, false ).delay == 1250 );
static_assert( jkx::RancorStrikeJK3MP( false, false, false, false ).attack == jkx::beastAttack_t::Swing );
static_assert( jkx::RancorStrikeJK3MP( false, false, false, true ).attack == jkx::beastAttack_t::Smash );
static_assert( jkx::WampaStrikeJK3MP( true, false, false ).delay == 750 );
static_assert( jkx::WampaStrikeJK3MP( true, true, false ).delay == 500 );
static_assert( jkx::WampaStrikeJK3MP( false, false, true ).delay == 500 );
static_assert( jkx::WampaStrikeJK3MP( false, false, false ).delay == 250 );

} // namespace
