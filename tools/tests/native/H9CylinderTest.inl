// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/ThermalCylinder.h"

static_assert( jkx::ThermalRadius( 1, 110, 40, 0 ) == 1 );
static_assert( jkx::ThermalRadius( 8, 125, 40, 0.4f ) > 31.39f && jkx::ThermalRadius( 8, 125, 40, 0.4f ) < 31.41f );
static_assert( jkx::ThermalRadius( 20, 140, 80, 0.5f ) == 50 );
static_assert( jkx::ThermalRadius( 20, 140, 80, 0.9f ) > 103.99f && jkx::ThermalRadius( 20, 140, 80, 0.9f ) < 104.01f );
static_assert( jkx::ThermalRadius( 1, 120, 80, 1 ) == 120 );
static_assert( jkx::ThermalSides( false, 1024, 90 ) == 20 );
static_assert( jkx::ThermalSides( true, 1024, 90 ) == 8 );
static_assert( jkx::ThermalSides( true, 1024, 45 ) == 16 );

#include "../../../src/game/jkx/common/weapon/DisruptorRing.h"
static_assert( jkx::ThermalRadius( 2, 12, 0, 0.5f ) == 7 );

namespace {
constexpr bool CheckImpactRings( jkx::gameVariant_t variant, bool arena ) {
	using namespace jkx;
	return DisruptorRing( variant, disruptorTarget_t::SOLID, false, false ) == impactRing_t::WALL &&
		   DisruptorRing( variant, disruptorTarget_t::SOLID, false, true ) == impactRing_t::MISS &&
		   DisruptorRing( variant, disruptorTarget_t::ACTOR, true, false ) == impactRing_t::NONE &&
		   DisruptorRing( variant, disruptorTarget_t::ACTOR, true, true ) ==
			   ( arena ? impactRing_t::NONE : impactRing_t::HIT ) &&
		   DisruptorRing( variant, disruptorTarget_t::MOVER, true, true ) ==
			   ( arena ? impactRing_t::WALL : impactRing_t::HIT );
}

static_assert( CheckImpactRings( jkx::gameVariant_t::JK2SP, false ) );
static_assert( CheckImpactRings( jkx::gameVariant_t::JK3SP, false ) );
static_assert( CheckImpactRings( jkx::gameVariant_t::JK2MP, true ) );
static_assert( CheckImpactRings( jkx::gameVariant_t::JK3MP, true ) );
}
