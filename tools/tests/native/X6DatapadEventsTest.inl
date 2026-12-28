// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/hud/DatapadEvents.h"
#include "../../../src/game/jkx/sp/hud/MenuStack.h"
#include "../../../src/game/jkx/sp/hud/MenuFocus.h"

constexpr int movesItemsJK3[] = { jkx::PAD_CATEGORY, jkx::PAD_LIST, 0, 1, 3, jkx::PAD_RESUME };
static_assert( jkx::DatapadFocusSP( movesItemsJK3, 6, jkx::PAD_NONE, 1 ) == jkx::PAD_CATEGORY );
static_assert( jkx::DatapadFocusSP( movesItemsJK3, 6, jkx::PAD_CATEGORY, -1 ) == jkx::PAD_RESUME );
static_assert( jkx::DatapadFocusSP( movesItemsJK3, 6, jkx::PAD_RESUME, 1 ) == jkx::PAD_CATEGORY );
static_assert( jkx::DatapadFocusSP( movesItemsJK3, 6, 1, 1 ) == 3 );
static_assert( jkx::DatapadFocusSP( movesItemsJK3, 0, 1, 1 ) == jkx::PAD_NONE );
static_assert( !jkx::DatapadClickSP( jkx::PAD_NONE, jkx::PAD_NONE ) );
static_assert( !jkx::DatapadClickSP( jkx::PAD_NEXT, jkx::PAD_PREV ) );
static_assert( jkx::DatapadClickSP( jkx::PAD_PREV, jkx::PAD_PREV ) );
static_assert( jkx::MovesRowJK3SP( 1, 1, 253, 250, 16, 5 ) == 0 );
static_assert( jkx::MovesRowJK3SP( 2, 17, 253, 250, 16, 5 ) == 0 );
static_assert( jkx::MovesRowJK3SP( 2, 18, 253, 250, 16, 5 ) == 1 );
static_assert( jkx::MovesRowJK3SP( 237, 18, 253, 250, 16, 5 ) == -1 );
static_assert( jkx::MovesRowJK3SP( 2, 82, 253, 250, 16, 5 ) == -1 );

static_assert( jkx::DatapadPowerCountSP( false ) == 11 );
static_assert( jkx::DatapadPowerCountSP( true ) == 16 );
static_assert( jkx::DatapadPowerSP( false, 0 ) == jkx::PAD_HEAL );
static_assert( jkx::DatapadPowerSP( false, 10 ) == jkx::PAD_OFFENSE );
static_assert( jkx::DatapadPowerSP( true, 0 ) == jkx::PAD_ABSORB );
static_assert( jkx::DatapadPowerSP( true, 2 ) == jkx::PAD_PROTECT );
static_assert( jkx::DatapadPowerSP( true, 11 ) == jkx::PAD_SENSE );
static_assert( jkx::DatapadPowerSP( true, 12 ) == jkx::PAD_DRAIN );
static_assert( jkx::DatapadPowerSP( true, 14 ) == jkx::PAD_RAGE );
static_assert( jkx::DatapadPowerSP( true, 15 ) == jkx::PAD_GRIP );
static_assert( jkx::DatapadIndexSP( true, 0, jkx::NextDatapadIndexSP( 2, 5, 1, -1 ), -1, 3 ) == 1 );
static_assert( jkx::DatapadIndexSP( true, 0, -1, -1, 3 ) == 0 );
static_assert( jkx::DatapadIndexSP( true, 0, 1, 2, 3 ) == 2 );
static_assert( jkx::DatapadIndexSP( false, -1, 1, -1, 3 ) == 2 );
static_assert( jkx::DatapadIndexSP( false, 2, -1, -1, 0 ) == 0 );
static_assert( jkx::DatapadButtonSP( false, 2, 2 ) );
static_assert( !jkx::DatapadButtonSP( true, 2, 2 ) );
static_assert( jkx::DatapadButtonSP( true, 2, 3 ) );
