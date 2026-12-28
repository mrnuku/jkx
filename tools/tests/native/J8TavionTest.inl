// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/Tavion.h"

static_assert( jkx::ScepterSlamJK3( -16, 4 ) );
static_assert( !jkx::ScepterSlamJK3( -15, 4 ) );
static_assert( jkx::ScepterSlamJK3( 0, 3 ) );
static_assert( !jkx::ScepterSlamJK3( 1, 3 ) );
static_assert( jkx::ScepterBeamDamageJK3( 0, 0 ) == 10 );
static_assert( jkx::ScepterBeamDamageJK3( 2, 10 ) == 60 );
static_assert( !jkx::ScepterBeamHitJK3( false, false, true ) );
static_assert( !jkx::ScepterBeamHitJK3( true, true, false ) );
static_assert( jkx::ScepterBeamHitJK3( true, true, true ) );
static_assert( jkx::ScepterBeamHitJK3( true, false, false ) );
static_assert( jkx::ScepterThrowJK3( 0, 1 ) == 85.0f );
static_assert( jkx::ScepterThrowJK3( 0, 2 ) == 150.0f );
static_assert( jkx::ScepterThrowJK3( 150, 2 ) == 85.0f );
static_assert( jkx::ScepterThrowJK3( 300, 2 ) == 10.0f );
static_assert( jkx::ScepterKnockdownJK3( 149.9f, false ) );
static_assert( !jkx::ScepterKnockdownJK3( 150.0f, false ) );
static_assert( jkx::ScepterKnockdownJK3( 300, true ) );
static_assert( !jkx::ScepterKnockdownJK3( 301, true ) );
static_assert( jkx::SwordRechargeHealthJK3( 71, 100, 0 ) == 72 );
static_assert( jkx::SwordRechargeHealthJK3( 71, 100, 1 ) == 73 );
static_assert( jkx::SwordRechargeHealthJK3( 99, 100, 1 ) == 100 );
