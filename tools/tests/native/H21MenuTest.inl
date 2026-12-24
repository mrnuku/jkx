#include "../../../src/game/jkx/jk3mp/hud/SiegeMenu.h"
static_assert( jkx::SiegeButtonClassJK3MP( 0 ) == 0 && jkx::SiegeButtonClassJK3MP( 1 ) == 5 );
static_assert( jkx::SiegeButtonClassJK3MP( 2 ) == 4 && jkx::SiegeButtonClassJK3MP( 3 ) == 1 );
static_assert( jkx::SiegeButtonClassJK3MP( 4 ) == 2 && jkx::SiegeButtonClassJK3MP( 5 ) == 3 );
static_assert( jkx::SiegeButtonClassJK3MP( 6 ) == -1 && jkx::SiegeButtonClassJK3MP( -1 ) == -1 );
