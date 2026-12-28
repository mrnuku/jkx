// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/vehicle/Impact.h"
#include "src/game/jkx/jk3mp/vehicle/Impact.h"

static_assert( !jkx::ImpactEffectJK3SP( 10, 101 ) );
static_assert( !jkx::ImpactEffectJK3SP( 11, 100 ) );
static_assert( jkx::ImpactEffectJK3SP( 11, 101 ) );
static_assert( !jkx::WalkerPainJK3MP( true, 1 ) );
static_assert( jkx::WalkerPainJK3MP( true, 2 ) );
static_assert( jkx::WalkerPainJK3MP( false, 1 ) );
static_assert( !jkx::WalkerPainJK3MP( false, 0 ) );
static_assert( !jkx::ImpactDamageJK3MP( false, true, 3 ) );
static_assert( jkx::ImpactDamageJK3MP( false, true, 2 ) );
static_assert( jkx::ImpactDamageJK3MP( true, true, 1 ) );
static_assert( jkx::ImpactDamageJK3MP( false, false, 1 ) );

// A stationary landing check and a low-speed strike against another NPC
// vehicle share the same approach but produce different damage.
static_assert(
	!jkx::VehicleImpactJK3MP( 50, 0, 50, 1000, 10, false, false, false, false, 1, 0, true, 1.5f ).selfDamage );
static_assert( jkx::VehicleImpactJK3MP( 50, 0, 50, 1000, 10, false, false, false, false, 1, 0, true, 1.5f, true )
				   .targetDamage == 3 );
