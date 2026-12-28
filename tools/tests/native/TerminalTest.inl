// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/Terminal.h"

static_assert( jkx::DempShellDuration( jkx::gameVariant_t::NONE ) == 0 );
static_assert( jkx::DempShellDuration( jkx::gameVariant_t::JK2SP ) == 1300 );
static_assert( jkx::DempShellDuration( jkx::gameVariant_t::JK3SP ) == 1300 );
static_assert( jkx::DempShellDuration( jkx::gameVariant_t::JK2MP ) == 800 );
static_assert( jkx::DempShellDuration( jkx::gameVariant_t::JK3MP ) == 800 );
static_assert( jkx::DempShellScale( 0 ) == 2 );
static_assert( jkx::DempShellScale( 1 ) == 2 );
static_assert( jkx::DempShellScale( 2 ) == 4 );
static_assert( jkx::DempShellScale( 3 ) == 6 );
static_assert( jkx::DempShellScale( 4 ) == 6 );
static_assert( jkx::PelletSoundInRange( 600 * 600 ) );
static_assert( !jkx::PelletSoundInRange( 600 * 600 + 1 ) );
static_assert( !jkx::PelletMarkMP( false, 1 ) );
static_assert( jkx::PelletMarkMP( true, 900 * 900 ) );
static_assert( !jkx::PelletMarkMP( true, 900 * 900 + 1 ) );

constexpr bool CheckDisruptorLine( jkx::gameVariant_t variant, jkx::disruptorLine_t mainLine ) {
	return jkx::DisruptorPath( variant, false, false ) == mainLine &&
		   jkx::DisruptorPath( variant, false, true ) == mainLine &&
		   jkx::DisruptorPath( variant, true, false ) == jkx::disruptorLine_t::ALT_SHOT &&
		   jkx::DisruptorPath( variant, true, true ) == jkx::disruptorLine_t::FULL_CHARGE;
}

static_assert( CheckDisruptorLine( jkx::gameVariant_t::JK2SP, jkx::disruptorLine_t::MAIN_SP ) );
static_assert( CheckDisruptorLine( jkx::gameVariant_t::JK3SP, jkx::disruptorLine_t::MAIN_SP ) );
static_assert( CheckDisruptorLine( jkx::gameVariant_t::JK2MP, jkx::disruptorLine_t::MAIN_MP ) );
static_assert( CheckDisruptorLine( jkx::gameVariant_t::JK3MP, jkx::disruptorLine_t::MAIN_MP ) );
