// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/Hull.h"

static_assert( jkx::GroundHullJK3MP( false, 128, 32, 32 ).radius == 16 );
static_assert( jkx::GroundHullJK3MP( false, 80, 80, 272 ).radius == 40 );
static_assert( jkx::GroundHullJK3MP( false, 80, 80, 272 ).height == 272 );
static_assert( jkx::GroundHullJK3MP( false, 128, 33, 32 ).radius == 16.5f );
static_assert( jkx::GroundHullJK3MP( false, 0, 32, 32 ).radius == 0 );
static_assert( jkx::GroundHullJK3MP( false, 128, 0, 32 ).radius == 0 );
static_assert( jkx::GroundHullJK3MP( false, 128, 32, 0 ).radius == 0 );
static_assert( jkx::GroundHullJK3MP( true, 128, 32, 32 ).radius == 0 );
