// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/vehicle/Impact.h"

// A ram may register before an ordinary collision can hurt either party.
static_assert( !jkx::VehicleContactJK3SP( 4.99f, 200 ) );
static_assert( jkx::VehicleContactJK3SP( 5, 200 ) );
static_assert( jkx::VehicleMagnitudeJK3SP( 900, 200, 100, true ) == 0 );
static_assert( jkx::VehicleMagnitudeJK3SP( 900, 200, 101, false ) == 3600 );
static_assert( jkx::VehicleMagnitudeJK3SP( 900, 200, 101, true ) == 7200 );
static_assert( jkx::VehicleResistanceJK3SP( 80, false, true, false ) == 120 );
static_assert( jkx::VehicleResistanceJK3SP( 80, false, true, true ) == 1800 );
static_assert( jkx::VehicleResistanceJK3SP( 100, true, true, true ) == 1 );
static_assert( !jkx::TerminalImpactJK3SP( true, false, 1, 1000, 0, 0 ) );
static_assert( jkx::TerminalImpactJK3SP( true, false, 1, 1001, 0, 0 ) );
static_assert( !jkx::TerminalImpactJK3SP( true, true, 0.5f, 900, 0.5f, -50 ) );
static_assert( jkx::TerminalImpactJK3SP( true, true, 0.5f, 900, 0.5f, -51 ) );
static_assert( jkx::VehicleInjuryJK3SP( 80000, 8000, 1, true, false ) == 1 );
static_assert( jkx::VehicleInjuryJK3SP( 80000, 0, 1, false, true ) == 2 );
static_assert( jkx::VehicleInjuryJK3SP( 80000, 0, 1, false, false ) == 0.2f );
