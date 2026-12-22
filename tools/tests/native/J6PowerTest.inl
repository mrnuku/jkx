#include "../../../src/game/jkx/jk3mp/ai/JediPower.h"
#include "../../../src/game/jkx/mp/Drain.h"

static_assert( jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Drain, 2, 20, 20, 0 ) );
static_assert( jkx::DrainActionMP( 2, true, false, 1, 20, 0, 0, 0 ) == jkx::drainActionMP_t::Idle );
static_assert( !jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Grip, 3, 59, 0, 0 ) );
static_assert( jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Grip, 2, 30, 0, 0 ) );
static_assert( !jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Grip, 0, 100, 1, 0 ) );
static_assert( !jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Pull, 1, 100, 0, 1 << jkx::forceLoadout_t::Pull ) );
static_assert( !jkx::JediContinueGripJK3MP( 3, true, 99, 100, 256, 1, false ) );
static_assert( !jkx::JediContinueGripJK3MP( 3, false, 99, 100, 256, 1, true ) );
static_assert( jkx::JediContinueGripJK3MP( 3, true, 100, 100, 256, -1, true ) );
static_assert( !jkx::JediContinueGripJK3MP( 3, true, 101, 100, 256, 1, true ) );
