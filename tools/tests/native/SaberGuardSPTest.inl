// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/SaberGuard.h"

namespace jkx {
static_assert( GuardPowerJK3SP( 1, true, true, false, false, true, 2, false, 8 ) == 4 );
static_assert( GuardPowerJK3SP( 1, false, false, true, true, true, 1, true, 2 ) == 6 );
static_assert( GuardPowerJK3SP( 1, false, false, true, false, true, -1, false, 0 ) == 1 );
static_assert( GuardPowerJK3SP( 1, false, false, false, true, true, 8, true, 9 ) == 1 );
static_assert( DisarmBonusJK3SP( true, 2, true, 1 ) == 4 );
static_assert( DisarmBonusJK3SP( false, 3, true, 1 ) == 2 );
static_assert( !StrongGuardBreakSP( true, 3, 3 ) && StrongGuardBreakSP( true, 4, 3 ) );
static_assert( StrongGuardBreakSP( false, 3, 3 ) );
static_assert( !CanKnockAwaySP( false, 5, 2, 3, 3, 1 ) && CanKnockAwaySP( true, 5, 2, 3, 3, 1 ) );
static_assert( !CanKnockAwaySP( true, 1, 3, 4, 3, 1 ) && !CanKnockAwaySP( true, 1, 2, 2, 3, 0 ) );
static_assert( !ClearBlockSP( true, true, false, false, 200, 200 ) );
static_assert( ClearBlockSP( false, true, false, false, 201, 200 ) );
static_assert( ClearBlockSP( true, true, false, true, 199, 200 ) );
static_assert( ClearBlockSP( true, false, true, true, 199, 200 ) &&
			   !ClearBlockSP( false, false, true, true, 199, 200 ) );
}
