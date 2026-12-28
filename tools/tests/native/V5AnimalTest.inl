// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/vehicle/Animal.h"

static_assert( jkx::AnimalStrideJK3( -5, 500, false, false, false ) == jkx::animalGait_t::IDLE );
static_assert( jkx::AnimalStrideJK3( -6, 500, false, false, false ) == jkx::animalGait_t::REVERSE );
static_assert( jkx::AnimalStrideJK3( -6, 500, false, false, true ) == jkx::animalGait_t::IDLE );
static_assert( jkx::AnimalStrideJK3( 0, 500, true, true, false ) == jkx::animalGait_t::IDLE );
static_assert( jkx::AnimalStrideJK3( 275, 1000, false, false, false ) == jkx::animalGait_t::WALK );
static_assert( jkx::AnimalStrideJK3( 276, 1000, false, false, true ) == jkx::animalGait_t::RUN );
static_assert( jkx::AnimalStrideJK3( 276, 1000, true, false, true ) == jkx::animalGait_t::WALK );
static_assert( jkx::AnimalStrideJK3( 1, 500, true, true, true ) == jkx::animalGait_t::TURBO );
static_assert( jkx::AnimalBlendJK3( jkx::animalGait_t::REVERSE ) == 600 );
static_assert( jkx::AnimalBlendJK3( jkx::animalGait_t::TURBO ) == 50 );
static_assert( jkx::AnimalBlendJK3( jkx::animalGait_t::IDLE ) == 300 );
static_assert( jkx::AnimalSpeedJK3SP( 0, 127, 9.6f, 19.2f, 0, -50, 500, 800, 1, 0, false ) == 9 );
static_assert( jkx::AnimalSpeedJK3SP( 0, -127, 9.6f, 19.2f, 0, -50, 500, 800, 1, 0, false ) == -19 );
static_assert( jkx::AnimalSpeedJK3SP( 800, 127, 10, 20, 0, -50, 500, 800, 99, 100, true ) == 800 );
static_assert( jkx::AnimalSpeedJK3SP( 800, 127, 10, 20, 0, -50, 500, 800, 100, 100, true ) == 500 );
static_assert( jkx::AnimalSpeedJK3SP( 500, 127, 10, 20, 0, -50, 500, 800, 101, 100, true ) == 137 );
