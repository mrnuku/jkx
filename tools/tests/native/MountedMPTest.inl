// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/vehicle/EmplacedPolicy.h"
#include "../../../src/game/jkx/jk3mp/vehicle/EWebPolicy.h"

static_assert( jkx::EmplacedFlashMP( false ) == 2 && jkx::EmplacedOffsetMP( false ) == -10.0f );
static_assert( jkx::EmplacedFlashMP( true ) == 1 && jkx::EmplacedOffsetMP( true ) == 10.0f );
static_assert( !jkx::EmplacedBlastDueMP( 0, 100 ) && !jkx::EmplacedBlastDueMP( -1, 100 ) );
static_assert( !jkx::EmplacedBlastDueMP( 3100, 3100 ) && jkx::EmplacedBlastDueMP( 3100, 3101 ) );
static_assert( jkx::EWebAttack( 1, 1 ) && jkx::EWebAttack( 3, 1 ) && !jkx::EWebAttack( 2, 1 ) );
static_assert( jkx::EWebBlastAllowed( 3 ) && !jkx::EWebBlastAllowed( 4 ) );
