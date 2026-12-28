// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/ExplosionTrail.h"

static_assert( jkx::ExplosionTrail( jkx::gameVariant_t::JK2SP, true ) );
static_assert( jkx::ExplosionTrail( jkx::gameVariant_t::JK3SP, true ) );
static_assert( !jkx::ExplosionTrail( jkx::gameVariant_t::JK3SP, false ) );
static_assert( !jkx::ExplosionTrail( jkx::gameVariant_t::JK2MP, true ) );
static_assert( !jkx::ExplosionTrail( jkx::gameVariant_t::JK3MP, true ) );
static_assert( jkx::TRAIL_LINK_DELAY == 500 && jkx::TRAIL_PULSE_INTERVAL == 50 );
static_assert( jkx::TrailDrop( 0, 800.0f, 0.5f ) == 0.0f );
static_assert( jkx::TrailDrop( 1, 800.0f, 0.5f ) == 100.0f );
static_assert( jkx::TrailDrop( 3, 800.0f, 1.0f ) == 400.0f );
static_assert( jkx::TrailBlast( false, 24, 64 ) );
static_assert( !jkx::TrailBlast( true, 24, 64 ) );
static_assert( !jkx::TrailBlast( false, 24, 0 ) );
static_assert( !jkx::TrailBlast( false, 0, 64 ) );
