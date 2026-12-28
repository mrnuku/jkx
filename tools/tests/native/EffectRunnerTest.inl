// Copyright (C) 2026 JKX
#include "src/game/jkx/common/entity/EffectPresentation.h"

namespace {
// A -> A keeps phase, A -> B replaces the channel, clearing or going
// stale stops it and a later activation starts without a preceding stop.
static_assert( !jkx::RunnerLoopChange( true, true, true, true ).stop &&
			   !jkx::RunnerLoopChange( true, true, true, true ).start );
static_assert( jkx::RunnerLoopChange( true, true, true, false ).stop &&
			   jkx::RunnerLoopChange( true, true, true, false ).start );
static_assert( jkx::RunnerLoopChange( true, true, false, false ).stop &&
			   !jkx::RunnerLoopChange( true, true, false, false ).start );
static_assert( jkx::RunnerLoopChange( true, false, true, true ).stop &&
			   !jkx::RunnerLoopChange( true, false, true, true ).start );
static_assert( !jkx::RunnerLoopChange( false, true, true, true ).stop &&
			   jkx::RunnerLoopChange( false, true, true, true ).start );

static_assert( jkx::EffectTraceDistance( false ) == 65536.0f - ( -65536.0f ) );
static_assert( jkx::EffectTraceDistance( true ) == 16384.0f );

// Default upward runners have opposite up axes in SP and MP even
// though both start with the same forward direction.
static_assert( jkx::EffectSide( 0, 0, 1, false ).x == 1 );
static_assert( jkx::EffectSide( 0, 0, 1, true ).x == -1 );
static_assert( jkx::EffectSide( 1, 0, 0, false ).y == -1 );
static_assert( jkx::EffectSide( 1, 0, 0, true ).y == 1 );
static_assert( jkx::EffectSide( 0, 1, 0, false ).z == 1 );
static_assert( jkx::EffectSide( 0, 1, 0, true ).z == -1 );
constexpr jkx::effectRunnerPolicy_t outcastRunner = jkx::EffectRunnerPolicy( jkx::gameVariant_t::JK2MP );
constexpr jkx::effectRunnerPolicy_t academyRunner = jkx::EffectRunnerPolicy( jkx::gameVariant_t::JK3MP );
static_assert( outcastRunner.link + outcastRunner.first == 400 && outcastRunner.delay == 400 &&
			   outcastRunner.radius == 8 );
static_assert( academyRunner.link + academyRunner.first == 600 && academyRunner.delay == 200 &&
			   academyRunner.radius == 32 );
constexpr jkx::effectRunnerPolicy_t campaign2 = jkx::EffectRunnerPolicy( jkx::gameVariant_t::JK2SP );
static_assert( campaign2.link == 400 && campaign2.first == 200 && campaign2.delay == 200 && campaign2.radius == 32 );
static_assert( !jkx::EffectUseReady( jkx::gameVariant_t::JK2SP, true, false ) &&
			   jkx::EffectUseReady( jkx::gameVariant_t::JK2SP, true, true ) &&
			   !jkx::EffectUseReady( jkx::gameVariant_t::JK2SP, false, true ) );
static_assert( jkx::EffectDamage( jkx::gameVariant_t::JK2SP, 4 ) &&
			   !jkx::EffectDamage( jkx::gameVariant_t::JK2SP, 2 ) );
constexpr jkx::effectRunnerPolicy_t campaign3 = jkx::EffectRunnerPolicy( jkx::gameVariant_t::JK3SP );
static_assert( campaign3.link == 400 && campaign3.first == 200 && campaign3.delay == 200 && campaign3.radius == 32 );
static_assert( !jkx::EffectUseReady( jkx::gameVariant_t::JK3SP, true, false ) &&
			   jkx::EffectUseReady( jkx::gameVariant_t::JK3SP, true, true ) &&
			   !jkx::EffectUseReady( jkx::gameVariant_t::JK3SP, false, true ) );
static_assert( jkx::EffectDamage( jkx::gameVariant_t::JK3SP, 4 ) &&
			   !jkx::EffectDamage( jkx::gameVariant_t::JK3SP, 2 ) );
static_assert( jkx::EffectStarts( 0 ) && jkx::EffectStarts( 4 ) );
static_assert( !jkx::EffectStarts( 1 ) && !jkx::EffectStarts( 2 ) && !jkx::EffectStarts( 7 ) );
static_assert( jkx::EffectUseReady( jkx::gameVariant_t::JK2MP, true, false ) );
static_assert( !jkx::EffectUseReady( jkx::gameVariant_t::JK3MP, true, false ) );
static_assert( !jkx::EffectUseReady( jkx::gameVariant_t::JK2MP, false, true ) );
static_assert( jkx::EffectUseReady( jkx::gameVariant_t::JK3MP, true, true ) );
static_assert( !jkx::EffectDamage( jkx::gameVariant_t::JK2MP, 4 ) );
static_assert( !jkx::EffectDamage( jkx::gameVariant_t::JK3MP, 2 ) );
static_assert( jkx::EffectDamage( jkx::gameVariant_t::JK3MP, 6 ) );
static_assert( jkx::EffectDeadline( 100, 200, 125, 0.5f ) == 362 );
static_assert( jkx::EffectDeadline( 100, 200, 125, 1.0f ) == 425 );
static_assert( jkx::EffectDeadline( 100, 400, -125, 0.5f ) == 437 );
static_assert( jkx::EffectShotState( 0 ) == 1 && jkx::EffectShotState( 9 ) == 10 && jkx::EffectShotState( 10 ) == 1 );
static_assert( jkx::EffectFrameDue( 10, 10, 100, 100 ) );
static_assert( !jkx::EffectFrameDue( 9, 9, 100, 100 ) );
static_assert( !jkx::EffectFrameDue( 20, 0, 101, 100 ) );
static_assert( !jkx::EffectFrameDue( 0, 0, 100, 100 ) );
static_assert( jkx::EffectFrameDue( 20, 20, 100, 100 ) );
}
