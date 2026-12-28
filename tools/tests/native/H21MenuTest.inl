// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/hud/SiegeMenu.h"
#include <string_view>
static_assert( std::string_view( jkx::SiegeObjectiveImageJK3MP( false, false ) ) == "icon" );
static_assert( std::string_view( jkx::SiegeObjectiveImageJK3MP( false, true ) ) == "lit" );
static_assert( std::string_view( jkx::SiegeObjectiveImageJK3MP( true, false ) ) == "done" );
static_assert( std::string_view( jkx::SiegeObjectiveImageJK3MP( true, true ) ) == "done" );
static_assert( jkx::SiegeButtonClassJK3MP( 0 ) == 0 && jkx::SiegeButtonClassJK3MP( 1 ) == 5 );
static_assert( jkx::SiegeButtonClassJK3MP( 2 ) == 4 && jkx::SiegeButtonClassJK3MP( 3 ) == 1 );
static_assert( jkx::SiegeButtonClassJK3MP( 4 ) == 2 && jkx::SiegeButtonClassJK3MP( 5 ) == 3 );
static_assert( jkx::SiegeButtonClassJK3MP( 6 ) == -1 && jkx::SiegeButtonClassJK3MP( -1 ) == -1 );
