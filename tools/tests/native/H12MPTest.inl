// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaGear.h"
#include <string_view>

static_assert( std::string_view( jkx::YsalamiriShellMP( true, true, true ) ) == "ysalired" );
static_assert( std::string_view( jkx::YsalamiriShellMP( true, false, true ) ) == "ysaliblue" );
static_assert( std::string_view( jkx::YsalamiriShellMP( true, false, false ) ) == "ysalamiri" );
static_assert( std::string_view( jkx::YsalamiriShellMP( false, true, false ) ) == "ysalamiri" );
static_assert( std::string_view( jkx::FlagModelMP( false, true, true ) ) == "models/jk2/deployables/r_flag_ysal.md3" );
static_assert( std::string_view( jkx::FlagModelMP( false, true, false ) ) == "models/jk2/deployables/b_flag_ysal.md3" );
static_assert( std::string_view( jkx::FlagModelMP( false, false, false ) ) == "models/jk2/deployables/b_flag.md3" );
static_assert( std::string_view( jkx::FlagModelMP( true, true, false ) ) == "models/jk3/deployables/b_flag.md3" );

static_assert( ( jkx::invulnerableGearMP & 0x7ff ) == 0 && jkx::invulnerableGearMP <= 0x7fff );
static_assert( jkx::ArenaShellsMP( true, true, true, true, true ) == 27 );
static_assert( jkx::ArenaShellsMP( false, false, true, false, false ) == 4 );
static_assert( jkx::ArenaShellScaleMP( jkx::shellProtection, true ) == 1.0f );
static_assert( jkx::ArenaShellScaleMP( jkx::shellProtection, false ) == 1.4f );
static_assert( jkx::ArenaShellScaleMP( jkx::shellLizard, true ) == 1.4f );
static_assert( jkx::ArenaShellScaleMP( jkx::shellBoon, false ) == 2.0f );
