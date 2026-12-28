// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/Mark.h"

static_assert( jkx::MarkMaskJK3MP( false, 511 ) == 255 );
static_assert( jkx::MarkMaskJK3MP( true, 255 ) == 7 );
static_assert( !jkx::MarkBrokenJK3MP( true, 8, 0 ) && jkx::MarkBrokenJK3MP( true, 4, 1 ) );
static_assert( !jkx::MarkBrokenJK3MP( false, 253, 1 ) && jkx::MarkBrokenJK3MP( false, 3, 0 ) );
static_assert( jkx::MarkBrokenJK3MP( true, 0, 1 ) && !jkx::MarkBrokenJK3MP( true, 7, -1 ) );
static_assert( jkx::MarkCorpseShotJK3MP( true, 1, 1 ) && !jkx::MarkCorpseShotJK3MP( false, 1, 1 ) );
static_assert( !jkx::MarkCorpseShotJK3MP( true, 2, 1 ) && !jkx::MarkCorpseShotJK3MP( false, 2, 2 ) );
static_assert( !jkx::MarkAdvance( 128 * 128, false ) && jkx::MarkAdvance( 128 * 128 + 1, false ) );
static_assert( !jkx::MarkAdvance( 320 * 320, true ) );
static_assert( !jkx::MarkPartDestroyed( false, 40 ) && jkx::MarkPartDestroyed( false, 41 ) );
static_assert( !jkx::MarkPartDestroyed( true, 1 ) && jkx::MarkPartDestroyed( true, 2 ) );
static_assert( jkx::MarkRocket( true, false, 1 ) && !jkx::MarkRocket( false, true, 321 * 321 ) );
static_assert( jkx::MarkAttack( jkx::markStance_t::DOWN, false, 0, false, true ) == jkx::markAction_t::HOLD );
static_assert( jkx::MarkAttack( jkx::markStance_t::DOWN, true, 625, true, false ) == jkx::markAction_t::GET_UP );
static_assert( jkx::MarkDamage( 7, false, true, false ) == 35 && jkx::MarkDamage( 7, true, true, false ) == 35 );
