#include "src/game/jkx/jk3mp/ai/HiltState.h"

static_assert( jkx::ShowHiltsJK3MP( true, false, false, false, true ) );
static_assert( !jkx::ShowHiltsJK3MP( false, false, false, false, true ) );
static_assert( !jkx::ShowHiltsJK3MP( true, true, false, false, true ) );
static_assert( !jkx::ShowHiltsJK3MP( true, false, true, false, true ) );
static_assert( !jkx::ShowHiltsJK3MP( true, false, false, true, true ) );
static_assert( !jkx::ShowHiltsJK3MP( true, false, false, false, false ) );
