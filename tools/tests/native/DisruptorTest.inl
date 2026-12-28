// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/Disruptor.h"

namespace {
constexpr bool CheckDisruptorTargets( jkx::gameVariant_t variant, bool mover, bool model ) {
	using target = jkx::disruptorTarget_t;
	return jkx::DisruptorThrough( variant, target::ACTOR, true ) &&
		   !jkx::DisruptorThrough( variant, target::ACTOR, false ) &&
		   !jkx::DisruptorThrough( variant, target::SOLID, false ) &&
		   !jkx::DisruptorThrough( variant, target::GALAK_MECH, true ) &&
		   jkx::DisruptorThrough( variant, target::MOVER, true ) == mover &&
		   jkx::DisruptorThrough( variant, target::MOVER, false ) == mover &&
		   jkx::DisruptorThrough( variant, target::MODEL, true ) == model &&
		   jkx::DisruptorThrough( variant, target::MODEL, false ) == model &&
		   jkx::DisruptorThrough( variant, target::SOLID, true ) == model;
}

static_assert( CheckDisruptorTargets( jkx::gameVariant_t::JK2SP, true, true ) );
static_assert( CheckDisruptorTargets( jkx::gameVariant_t::JK3SP, false, true ) );
static_assert( CheckDisruptorTargets( jkx::gameVariant_t::JK2MP, false, false ) );
static_assert( CheckDisruptorTargets( jkx::gameVariant_t::JK3MP, false, false ) );

static_assert( jkx::DisruptorDamageMP( false, 1, false ) == 30 );
static_assert( jkx::DisruptorDamageMP( false, 1, true ) == 50 );
static_assert( jkx::DisruptorDamageMP( true, 1, false ) == 71 );
static_assert( jkx::DisruptorDamageMP( true, 10, true ) == 80 );
static_assert( jkx::DisruptorDamageMP( true, 60, false ) == 130 );
static_assert( jkx::DisruptorDamageMP( true, 200, true ) == 270 );

static_assert( jkx::DisruptorSegmented( jkx::gameVariant_t::JK2SP ) );
static_assert( !jkx::DisruptorSegmented( jkx::gameVariant_t::JK3SP ) );
static_assert( jkx::DisruptorSegmented( jkx::gameVariant_t::JK2MP ) );
static_assert( jkx::DisruptorSegmented( jkx::gameVariant_t::JK3MP ) );
} // namespace
