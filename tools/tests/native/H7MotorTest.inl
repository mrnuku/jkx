#include "../../../src/game/jkx/ai/Motor.h"
static_assert( jkx::MovingLoop( true, true, false, false ) );
static_assert( !jkx::MovingLoop( true, false, false, true ) );
static_assert( jkx::MovingLoop( true, false, true, true ) );
static_assert( !jkx::MovingLoop( false, true, true, true ) );
