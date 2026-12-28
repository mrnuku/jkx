// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ItemActivation.h"

static_assert( jkx::ItemSpawnDelaySP( false ) == 250 );
static_assert( jkx::ItemSpawnDelaySP( true ) == 50 );
static_assert( jkx::ItemUseSP( jkx::itemStageSP_t::WAITING, 32 ) == jkx::itemUseSP_t::SPAWN );
static_assert( jkx::ItemUseSP( jkx::itemStageSP_t::FINISHING, 32 ) == jkx::itemUseSP_t::NONE );
static_assert( jkx::ItemUseSP( jkx::itemStageSP_t::ACTIVE, 32 | 8 ) == jkx::itemUseSP_t::REVEAL );
static_assert( jkx::ItemUseSP( jkx::itemStageSP_t::ACTIVE, 128 ) == jkx::itemUseSP_t::BEHAVIOR );
static_assert( jkx::ItemUseSP( jkx::itemStageSP_t::TAKEN, 0 ) == jkx::itemUseSP_t::NONE );
static_assert( !jkx::ItemHasTriggerSP( 8 ) && !jkx::ItemHasTriggerSP( 32 ) );
static_assert( jkx::ItemHasTriggerSP( 1 | 128 | 2048 ) );
static_assert( jkx::ItemDropsSP( 8 | 32 | 128 | 2048, false, false ) );
static_assert( !jkx::ItemDropsSP( 1, false, false ) );
static_assert( !jkx::ItemDropsSP( 0, true, false ) );
static_assert( !jkx::ItemDropsSP( 0, false, true ) );
static_assert( jkx::ItemFloorStepSP( 4096, 4095 ) == 1 );
static_assert( jkx::ItemFloorStepSP( -65000, 4095 ) == -65536 );
static_assert( jkx::ItemFloorStepSP( -72000, 4095 ) == -67905 );
static_assert( jkx::ItemFloorStepSP( -65536, 4095 ) == -65536 );
