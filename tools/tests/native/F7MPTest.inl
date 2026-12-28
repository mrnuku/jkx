// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/MindTrick.h"

static_assert( !jkx::TrickActiveMP( 0, 0 ) );
static_assert( jkx::TrickActiveMP( 10, 10 ) );
static_assert( !jkx::TrickActiveMP( 10, 11 ) );
static_assert( jkx::TrickAimMP( false, 3, true, false, 0.5f ) == jkx::trickAim_t::Players );
static_assert( jkx::TrickAimMP( true, 3, false, false, 0.5f ) == jkx::trickAim_t::Players );
static_assert( jkx::TrickAimMP( true, 3, true, false, 1 ) == jkx::trickAim_t::Players );
static_assert( jkx::TrickAimMP( true, 3, true, true, 0 ) == jkx::trickAim_t::Players );
static_assert( jkx::TrickAimMP( true, 1, true, false, 0.5f ) == jkx::trickAim_t::Gesture );
static_assert( jkx::TrickAimMP( true, 2, true, false, 8.0f / 256 ) == jkx::trickAim_t::Gesture );
static_assert( jkx::TrickAimMP( true, 2, true, false, 9.0f / 256 ) == jkx::trickAim_t::Diversion );

constexpr bool TrickFadeMPTest( ) {
	jkx::trickFade_t fade;
	return !fade.Update( 100, true ) && fade.alpha == 255 && !fade.Update( 201, true ) && fade.alpha == 204 &&
		   !fade.Update( 609, true ) && fade.alpha == 0 && fade.Update( 625, true ) && fade.alpha == 1 &&
		   !fade.Update( 725, false ) && fade.alpha == 101 && !fade.Update( 900, false ) && fade.alpha == 255 &&
		   !fade.Update( 1400, true ) && fade.alpha == 5 && !fade.Update( 2401, true ) && fade.alpha == 255;
}

static_assert( TrickFadeMPTest( ) );

static_assert( jkx::TrickAimMP( true, 3, true, false, 0.5f, true ) == jkx::trickAim_t::Players );
