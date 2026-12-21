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
