// Copyright (C) 2026 JKX
#include "src/game/jkx/common/weapon/PickupSelection.h"
#include "src/game/jkx/mp/Enlightenment.h"

static_assert( jkx::AutoSelectPickup( 0, 7, 1, false, false ) );
static_assert( !jkx::AutoSelectPickup( 2, 1, 10, false, true ) );
static_assert( !jkx::AutoSelectPickup( 1, 2, 9, false, false ) );
static_assert( !jkx::AutoSelectPickup( 1, 2, 13, false, true ) );
static_assert( jkx::AutoSelectPickup( 2, 2, 13, false, true ) );
static_assert( jkx::AutoSelectPickup( 1, 4, 15, true, true ) );
static_assert( !jkx::AutoSelectPickup( 1, 4, 14, true, true ) );
static_assert( !jkx::AutoSelectPickup( 2, 3, 5, true, true ) );
static_assert( !jkx::AutoSelectPickup( 2, 2, 5, true, false ) );
static_assert( !jkx::AutoSelectPickup( 1, 3, 10, true, false ) );
static_assert( jkx::AutoSelectPickup( 1, 3, 9, true, false ) );
static_assert( !jkx::AutoSelectPickup( 0, 3, 9, true, false ) );
static_assert( !jkx::GreyEnlightenmentMP( false, 0 ) && !jkx::GreyEnlightenmentMP( true, 0 ) );
static_assert( jkx::GreyEnlightenmentMP( false, 2 ) && jkx::GreyEnlightenmentMP( true, 1 ) );
static_assert( !jkx::GreyEnlightenmentMP( false, 1 ) && !jkx::GreyEnlightenmentMP( true, 2 ) );
static_assert( jkx::ItemProjectorMP( true, false, false, false ) == jkx::itemProjector_t::LIT );
static_assert( jkx::ItemProjectorMP( true, false, false, true ) == jkx::itemProjector_t::GREY );
static_assert( jkx::ItemProjectorMP( true, true, false, false ) == jkx::itemProjector_t::NONE );
static_assert( jkx::ItemProjectorMP( true, false, true, true ) == jkx::itemProjector_t::NONE );
static_assert( jkx::ItemProjectorMP( false, false, false, false ) == jkx::itemProjector_t::NONE );
