// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/vehicle/MinePolicy.h"

static_assert( jkx::vehicleMineGraceMS == 3000 );
static_assert( jkx::VehicleMineContactMP( false, false, false ) );
static_assert( !jkx::VehicleMineContactMP( false, true, false ) );
static_assert( !jkx::VehicleMineContactMP( false, false, true ) );
static_assert( jkx::VehicleMineContactMP( true, true, false ) );
static_assert( jkx::VehicleMineContactMP( true, false, true ) );
