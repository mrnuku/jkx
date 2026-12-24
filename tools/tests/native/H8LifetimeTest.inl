#include "../../../src/game/client/EffectLifetime.h"

namespace effectLifetimeTest {
using openq4::EffectStep;
using openq4::effectStep_t;

// A stopped loop draining before save has no live renderer slot after load.
static_assert( EffectStep( true, true, -1.0f, false, true ) == effectStep_t::Advance );
static_assert( EffectStep( false, true, -1.0f, false, true ) == effectStep_t::Retire );
static_assert( EffectStep( false, true, -1.0f, true, true ) == effectStep_t::Retire );
static_assert( EffectStep( false, false, 0.0f, true, true ) == effectStep_t::Retire );
static_assert( EffectStep( false, true, 0.0f, true, true ) == effectStep_t::Wait );
static_assert( EffectStep( false, true, 0.0f, false, true ) == effectStep_t::Start );
static_assert( EffectStep( true, true, 0.0f, false, true ) == effectStep_t::Advance );
static_assert( EffectStep( true, true, 0.0f, true, false ) == effectStep_t::Stop );
static_assert( EffectStep( false, true, 0.0f, true, false ) == effectStep_t::Stop );
}
