// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/script/Guilt.h"
#include "../../../src/game/jkx/sp/Inventory.h"

static_assert( jkx::ExpireKeySP( true, false ) && !jkx::ExpireKeySP( false, false ) );
static_assert( !jkx::ExpireKeySP( true, true ) && !jkx::ExpireKeySP( false, true ) );

static_assert( jkx::GUILT_DELAY_MS == 10001 && jkx::GUILT_RESPAWN_MS == 2000 );
static_assert( jkx::ArmGuiltSP( 1, false, false ) && !jkx::ArmGuiltSP( 0, false, false ) );
static_assert( !jkx::ArmGuiltSP( 1, false, true ) && !jkx::ArmGuiltSP( 1, true, false ) );
static_assert( jkx::GuiltPoseSP( 0, false ) && !jkx::GuiltPoseSP( 0, true ) );
static_assert( !jkx::GuiltPoseSP( -1, false ) && jkx::GuiltPoseSP( 1, true ) );
static_assert( jkx::VulnerableAllySP( true, true, false ) && jkx::VulnerableAllySP( true, false, true ) );
static_assert( !jkx::VulnerableAllySP( false, true, true ) && !jkx::VulnerableAllySP( true, false, false ) );
