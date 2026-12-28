// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/weapon/RollStab.h"
#include "src/game/jkx/mp/Animation.h"
#include "src/game/jkx/jk3mp/SaberContact.h"

namespace rollStabTest {
using namespace jkx;
static_assert( KeepSaberJK2MP( jumpMove_t::RollLeft, false ) && KeepSaberJK2MP( jumpMove_t::None, true ) );
static_assert( KeepSaberJK2MP( jumpMove_t::WallRunLeft, false ) && !KeepSaberJK2MP( jumpMove_t::FlipForward, false ) );
static_assert( RollStabCost( gameVariant_t::JK2SP, false, true, 250, true, false, false, 100 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK2MP, false, true, 250, true, false, false, 100 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK3SP, false, true, 250, true, false, false, 0 ) == 0 );
static_assert( RollStabCost( gameVariant_t::JK3SP, true, true, 1, true, false, false, 24 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK3SP, true, true, 1, true, false, false, 25 ) == 25 );
static_assert( RollStabCost( gameVariant_t::JK3SP, false, true, 1, true, false, true, 100 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK3MP, false, true, 250, true, false, false, 25 ) == 25 );
static_assert( RollStabCost( gameVariant_t::JK3MP, false, true, 251, true, false, false, 25 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK3MP, false, true, 0, true, false, false, 25 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK3MP, false, false, 1, true, false, false, 25 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK3MP, false, true, 1, false, false, false, 25 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK3MP, false, true, 1, true, true, false, 25 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK3MP, false, true, 1, true, false, true, 25 ) == -1 );
static_assert( RollStabCost( gameVariant_t::JK3MP, false, true, 1, true, false, false, 24 ) == -1 );
static_assert( HeldMoveAllowedMP( LS_ROLL_STAB, 1, true ) && !HeldMoveAllowedMP( LS_ROLL_STAB, 1, false ) );
static_assert( SaberPowerJK3MP( LS_ROLL_STAB, 1, 400, 500 ) == 3 && SaberPowerJK3MP( LS_ROLL_STAB, 1, 401, 499 ) == 0 );
static_assert( SaberTraceDamageJK3MP( LS_ROLL_STAB, 6, 450, 0, 900, 0, 0 ) == 95 );
static_assert( SaberTraceDamageJK3MP( LS_ROLL_STAB, 3, 450, 0, 900, 0, 0 ) == 105 );
static_assert( SaberTraceDamageJK3MP( LS_ROLL_STAB, 2, 900, 0, 900, 0, 0 ) == 5 );
} // namespace rollStabTest
