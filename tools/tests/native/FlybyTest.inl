// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/FlybyPolicy.h"
#include "src/game/jkx/jk3sp/entity/TieBombPolicy.h"

static_assert( jkx::FlybyMode( jkx::GAME_JK2, false, false ) == jkx::flyby_t::FIGHTER );
static_assert( jkx::FlybyMode( jkx::GAME_JK3, false, false ) == jkx::flyby_t::INACTIVE );
static_assert( jkx::FlybyMode( jkx::GAME_JK3, false, true ) == jkx::flyby_t::PAIRED );
static_assert( jkx::FlybyMode( jkx::GAME_JK3, true, false ) == jkx::flyby_t::BOMBER );
static_assert( jkx::FlybyMode( jkx::TITLE_UNSET, true, true ) == jkx::flyby_t::INACTIVE );
static_assert( jkx::FlybyEngineLoop( jkx::flyby_t::BOMBER, false, false ) );
static_assert( jkx::FlybyEngineLoop( jkx::flyby_t::PAIRED, false, false ) );
static_assert( !jkx::FlybyEngineLoop( jkx::flyby_t::FIGHTER, false, false ) );
static_assert( !jkx::FlybyEngineLoop( jkx::flyby_t::BOMBER, true, false ) );
static_assert( !jkx::FlybyEngineLoop( jkx::flyby_t::PAIRED, false, true ) );
static_assert( jkx::FighterBank( 500, -0.5f ) == 5 );
static_assert( jkx::FighterBank( 8, 0.25f ) == -2 );
static_assert( jkx::FighterAttack( 1023, 0.01f, 0.71f, 900, 901 ) );
static_assert( !jkx::FighterAttack( 1024, 1, 1, 900, 901 ) );
static_assert( !jkx::FighterAttack( 100, 1, 0.7f, 900, 901 ) );
static_assert( !jkx::FighterAttack( 100, 0, 1, 900, 901 ) );
static_assert( !jkx::FighterAttack( 100, 1, 1, 900, 900 ) );
static_assert( jkx::FighterPass( 800, 1, 0, 8000 ) == 2000 );
static_assert( jkx::FighterPass( 800, 1, 2000, 8100 ) == -1 );
static_assert( jkx::FighterPass( 800, -1, -1, 8200 ) == -1 );
static_assert( jkx::FighterPass( 1024, -1, -1, 8300 ) == 0 );
static_assert( jkx::FighterPass( 1100, 0, 2000, 2000 ) == 2000 );
static_assert( jkx::BomberAttack( 1, 1599, 1000, 1001 ) );
static_assert( !jkx::BomberAttack( 0, 1599, 1000, 1001 ) );
static_assert( !jkx::BomberAttack( 100, 1600, 1000, 1001 ) );
static_assert( !jkx::BomberAttack( 100, 1000, 1000, 1000 ) );
