// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/FlybyAttackPolicy.h"
#include "src/game/jkx/jk3sp/entity/TieBombPolicy.h"

static_assert( jkx::FlybyAttackEnabled( jkx::gameVariant_t::JK2SP, false ) );
static_assert( !jkx::FlybyAttackEnabled( jkx::gameVariant_t::JK2SP, true ) );
static_assert( !jkx::FlybyAttackEnabled( jkx::gameVariant_t::JK3SP, false ) );
static_assert( jkx::FlybyAttackEnabled( jkx::gameVariant_t::JK3SP, true ) );
static_assert( !jkx::FlybyAttackEnabled( jkx::gameVariant_t::JK2MP, false ) );
static_assert( !jkx::FlybyAttackEnabled( jkx::gameVariant_t::JK3MP, true ) );
static_assert( jkx::FlybyFireSound( false, 1 ) && jkx::FlybyFireSound( false, 3 ) );
static_assert( !jkx::FlybyFireSound( true, 1 ) && !jkx::FlybyFireSound( false, 0 ) );
static_assert( jkx::TieBombTick( 125 ) == 225 );
static_assert( !jkx::TieBombTouch( 1.0f, false ) && jkx::TieBombTouch( 0.0f, false ) );
static_assert( jkx::TieBombTouch( 0.5f, false ) && !jkx::TieBombTouch( 0.5f, true ) );
static_assert( jkx::TieBombSettle( 800, 0.7f ) && !jkx::TieBombSettle( 800, 0.69f ) );
static_assert( !jkx::TieBombSettle( 0, 1.0f ) );
static_assert( jkx::TIE_BOMB_DAMAGE == 900 && jkx::TIE_BOMB_RADIUS == 500 && jkx::TIE_BOMB_TRAIL_MS == 1000 );
static_assert( jkx::TieBombNextPulse( 0, 1000, 300 ) == 301 );
static_assert( jkx::TieBombNextPulse( 903, 1000, 300 ) == 301 );
static_assert( jkx::TieBombNextPulse( 1000, 1000, 300 ) == 301 );
static_assert( jkx::TieBombNextPulse( 1001, 1000, 300 ) == 0 );
static_assert( jkx::TieBombNextPulse( 1204, 1000, 300 ) == 0 );
static_assert( jkx::TieBombNextPulse( 0, 1000, 0 ) == 0 );
