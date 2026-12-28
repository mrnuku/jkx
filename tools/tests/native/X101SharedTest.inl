// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/WalkerOrder.h"
#include "src/game/jkx/jk3sp/vehicle/Animal.h"

static_assert( jkx::WalkerFollowsMarkerSP( jkx::walkerOrder_t::Hunt, 0 ) );
static_assert( !jkx::WalkerFollowsMarkerSP( jkx::walkerOrder_t::Hold, 0 ) );
static_assert( !jkx::WalkerFollowsMarkerSP( jkx::walkerOrder_t::Hunt, 1 ) );
static_assert( !jkx::WalkerFollowsMarkerSP( jkx::walkerOrder_t::Hunt, -1 ) );
static_assert( jkx::NearerAnimalPack( 100, 8, 0, -1 ) );
static_assert( jkx::NearerAnimalPack( 100, 1, 100, 2 ) );
static_assert( !jkx::NearerAnimalPack( 100, 2, 100, 1 ) );
static_assert( jkx::NearerAnimalPack( 99, 2, 100, 1 ) );
static_assert( jkx::AnimalNeighboringPoint( true, false, 160000 ) );
static_assert( jkx::AnimalNeighboringPoint( false, true, 159999 ) );
static_assert( !jkx::AnimalNeighboringPoint( false, true, 160000 ) );
static_assert( !jkx::AnimalNeighboringPoint( false, false, 1 ) );
static_assert( jkx::AnimalRoam( 7 ) == jkx::animalRoam_t::Route );
static_assert( jkx::AnimalRoam( 8 ) == jkx::animalRoam_t::Wander );
static_assert( jkx::AnimalRoam( 9 ) == jkx::animalRoam_t::Stand );
static_assert( !jkx::AnimalChooseRoam( true, 1001, 1000 ) );
static_assert( !jkx::AnimalChooseRoam( false, 1000, 1000 ) );
static_assert( jkx::AnimalChooseRoam( false, 1001, 1000 ) );
