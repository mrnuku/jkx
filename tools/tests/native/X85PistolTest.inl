// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Attack.h"

static_assert( jkx::SecondPistolJK3( true, jk2::RANK_LT_COMM, false, true ) );
static_assert( !jkx::SecondPistolJK3( false, jk2::RANK_LT_COMM, false, true ) );
static_assert( !jkx::SecondPistolJK3( true, jk2::RANK_LT_COMM - 1, false, true ) );
static_assert( !jkx::SecondPistolJK3( true, jk2::RANK_LT_COMM, true, true ) );
static_assert( jkx::ShotSpacingSP( jkx::weapon_t::WP_BLASTER_PISTOL, true, false, 0, false, true ) == 600 );
static_assert( jkx::ShotSpacingSP( jkx::weapon_t::WP_BLASTER_PISTOL, true, false, 1, false, true ) == 400 );
static_assert( jkx::ShotSpacingSP( jkx::weapon_t::WP_BLASTER_PISTOL, true, false, 2, false, true ) == 250 );
static_assert( jkx::ShotSpacingSP( jkx::weapon_t::WP_BLASTER_PISTOL, true, false, 2, false, false ) == 500 );
