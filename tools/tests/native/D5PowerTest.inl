#include "src/game/jkx/jk3mp/PowerDuel.h"

static_assert( jkx::PowerDuelDecided( 0, true ) );
static_assert( !jkx::PowerDuelDecided( 1, true ) );
static_assert( jkx::PowerDuelDecided( 2, false ) );
static_assert( !jkx::PowerDuelDecided( -1, false ) );
static_assert( jkx::PowerDuelActive( true, false, 1, false ) );
static_assert( !jkx::PowerDuelActive( false, false, 100, false ) );
static_assert( !jkx::PowerDuelActive( true, true, 100, false ) );
static_assert( !jkx::PowerDuelActive( true, false, 0, false ) );
static_assert( !jkx::PowerDuelActive( true, false, 100, true ) );
