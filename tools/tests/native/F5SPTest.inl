// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/Channels.h"

static_assert( jkx::lightningStartCostSP + jkx::LightningPulseCostSP( false ) == 2 );
static_assert( jkx::LightningPulseCostSP( false ) == 1 && jkx::LightningPulseCostSP( true ) == 2 );
static_assert( jkx::LightningConeDamageSP( 99, 1.0f, false, false ) == 5 );
static_assert( jkx::LightningConeDamageSP( 100, 0.9f, false, false ) == 3 );
static_assert( jkx::LightningConeDamageSP( 200, 0.7f, false, true ) == 2 );
static_assert( jkx::LightningConeDamageSP( 99, 1.0f, false, true ) == 10 );
static_assert( jkx::LightningConeDamageSP( 99, 1.0f, true, true ) == 2 );
static_assert( jkx::GripDamageSP( 9, -1 ) == 9 && jkx::GripDamageSP( 9, 0 ) == 0 );
static_assert( jkx::GripDamageSP( 9, 1 ) == 3 && jkx::GripDamageSP( 9, 2 ) == 6 );
static_assert( jkx::GripDamageSP( 6, 1 ) == 2 );
static_assert( jkx::JetEscapeChoicesJK3( false, 100, 100 ) == 0 );
static_assert( jkx::JetEscapeChoicesJK3( false, 101, 100 ) == 4 );
static_assert( jkx::JetEscapeChoicesJK3( true, 101, 100 ) == 11 );
static_assert( jkx::BossGripTossJK3( true, 3 ) && !jkx::BossGripTossJK3( false, 1 ) );
static_assert( !jkx::BossGripTossJK3( true, 2 ) );
static_assert( jkx::GripTossSpeedJK3( true ) == -1500 && jkx::GripTossSpeedJK3( false ) == 1500 );
static_assert( jkx::DrainStartCostJK3( 1, true ) == 10 && jkx::DrainStartCostJK3( 2, true ) == 1 );
static_assert( jkx::DrainStartCostJK3( 3, false ) == 1 );
static_assert( !jkx::DrainPulseDueJK3( true, 500, 500 ) && jkx::DrainPulseDueJK3( true, 501, 500 ) );
static_assert( jkx::DrainPulseDueJK3( false, 500, 500 ) && !jkx::DrainPulseDueJK3( false, 499, 500 ) );
static_assert( jkx::DrainHealthJK3( 99, 100, 2, 6 ) == 100 );
static_assert( jkx::DrainHealthJK3( 99, 100, 3, 7 ) == 106 );
static_assert( jkx::DrainHealthJK3( 124, 101, 3, 7 ) == 126 );
static_assert( jkx::DrainHealthJK3( 130, 100, 3, 7 ) == 130 );
static_assert( jkx::DrainHealthJK3( 0, 100, 3, 7 ) == 0 );
