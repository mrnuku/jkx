// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/WelderPolicy.h"

static_assert( jkx::WelderAvailable( jkx::gameVariant_t::JK2SP ) );
static_assert( jkx::WelderAvailable( jkx::gameVariant_t::JK3SP ) );
static_assert( !jkx::WelderAvailable( jkx::gameVariant_t::JK2MP ) );
static_assert( !jkx::WelderAvailable( jkx::gameVariant_t::JK3MP ) );
static_assert( !jkx::WelderAvailable( jkx::gameVariant_t::NONE ) );
static_assert( jkx::WelderDelay( 0, true ) == 1000 );
static_assert( jkx::WelderDelay( 1, true ) == -1 );
static_assert( jkx::WelderDelay( 5 ^ 1, false ) == 100 );
static_assert( jkx::WelderDelay( 4 ^ 1, false ) == -1 );
static_assert( jkx::WELDER_INTERVAL == 200 );
