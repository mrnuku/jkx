// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/hud/Text.h"

static_assert( jkx::TextBaseline( 50, 19, 18, .5f, true ) == 59.5f );
static_assert( jkx::TextBaseline( 50, 19, 18, .5f, false ) == 55 );
static_assert( jkx::ShowProportionalText( 127, false, true ) );
static_assert( !jkx::ShowProportionalText( 128, false, true ) );
static_assert( jkx::ShowProportionalText( 128, true, true ) );
static_assert( jkx::ShowProportionalText( 256, false, true ) );
static_assert( jkx::gridGlyph_t( 'A' ).s == 1.f / 16 && jkx::gridGlyph_t( 'A' ).t == .25f );
static_assert( jkx::gridGlyph_t( 'A' ).s2 == 3.f / 32 && jkx::gridGlyph_t( 'A' ).t2 == 5.f / 16 );
static_assert( jkx::gridGlyph_t( 255 ).s2 == 31.f / 32 && jkx::gridGlyph_t( 255 ).t2 == 1 );
