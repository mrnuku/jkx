// Copyright (C) 2026 JKX
#include "../../../src/game/client/EffectLifetime.h"
#include "../../../src/game/jkx/entity/MoverEffects.h"

namespace effectLifetimeTest {
using openq4::EffectStep;
using openq4::effectStep_t;

// Hiding just the brush model leaves the glow submitted. A withdrawn
// brush or an omitted bind owner has no continuous effects to submit.
static_assert( jkx::BrushLightVisible( true, false, false, 1 ) );
static_assert( !jkx::BrushLightVisible( false, false, false, 1 ) );
static_assert( !jkx::BrushLightVisible( true, true, false, 1 ) );
static_assert( !jkx::BrushLightVisible( true, false, true, 1 ) );
static_assert( !jkx::BrushLightVisible( true, false, false, 0 ) );
static_assert( jkx::BrushLoopVisible( false, true, false ) );
static_assert( !jkx::BrushLoopVisible( true, true, false ) );
static_assert( jkx::BrushLoopVisible( true, false, false ) );
static_assert( !jkx::BrushLoopVisible( false, true, true ) );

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
