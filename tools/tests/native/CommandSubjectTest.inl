// Copyright (C) 2026 JKX
#include "src/game/jkx/gamesys/CommandSubject.h"

static_assert( jkx::CommandSlotMP( "3PO", 4 ) == 3 );
static_assert( jkx::CommandSlotMP( "004", 4 ) == -1 );
static_assert( jkx::CommandSlotMP( "000", 1 ) == 0 );
static_assert( jkx::CommandSlotMP( "99999999999999999999", 32 ) == -1 );
static_assert( jkx::CommandSlotMP( "0", 0 ) == -1 );
static_assert( jkx::CommandSlotMP( "-2", 4 ) == -1 );
static_assert( jkx::CommandNameMatchesMP( "Lu\tKe", "\0331luke", false ) );
static_assert( jkx::CommandNameMatchesMP( "luke\033", "LUKE", false ) );
static_assert( !jkx::CommandNameMatchesMP( "luke", "\0331luke", true ) );
static_assert( jkx::CommandNameMatchesMP( "KYLE", "Kyle", true ) );
static_assert( !jkx::CommandNameMatchesMP( "Kyle", "Kyle Katarn", false ) );
static_assert( !jkx::CommandNameMatchesMP( "^1Kyle", "Kyle", false ) );
