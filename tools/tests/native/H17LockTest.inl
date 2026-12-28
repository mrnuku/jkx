// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/RocketLock.h"

static_assert( jkx::rocketLock_t::Size( 0, 0 ) == 38 );
static_assert( jkx::rocketLock_t::Size( 512, 0 ) == 14 );
static_assert( jkx::rocketLock_t::Size( 2048, 0 ) == 6 );
static_assert( jkx::rocketLock_t::Size( 512, 40 ) == 38 );
static_assert( jkx::rocketLock_t::VehicleWedges( 0, 0 ) == 8 );
static_assert( jkx::rocketLock_t::VehicleWedges( 499, 1000 ) == 7 );
static_assert( jkx::rocketLock_t::VehicleWedges( 500, 1000 ) == 8 );
static_assert( jkx::rocketLock_t::NPCSide( true, 0, 1, 2, 1 ) == 0 );
static_assert( jkx::rocketLock_t::NPCSide( false, 0, 1, 2, 1 ) == 1 );
static_assert( jkx::rocketLock_t::NPCSide( false, 0, 0, 2, 1 ) == 2 );
static_assert( jkx::rocketLock_t::NPCSide( false, 0, 0, 0, 1 ) == 1 );
