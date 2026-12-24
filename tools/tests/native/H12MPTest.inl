#include "../../../src/game/jkx/mp/ArenaGear.h"

static_assert( ( jkx::invulnerableGearMP & 0x7ff ) == 0 && jkx::invulnerableGearMP <= 0x7fff );
static_assert( jkx::ArenaShellsMP( true, true, true, true, true ) == 27 );
static_assert( jkx::ArenaShellsMP( false, false, true, false, false ) == 4 );
static_assert( jkx::ArenaShellScaleMP( jkx::shellProtection, true ) == 1.0f );
static_assert( jkx::ArenaShellScaleMP( jkx::shellProtection, false ) == 1.4f );
static_assert( jkx::ArenaShellScaleMP( jkx::shellLizard, true ) == 1.4f );
static_assert( jkx::ArenaShellScaleMP( jkx::shellBoon, false ) == 2.0f );
