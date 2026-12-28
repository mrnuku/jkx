// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/Hazards.h"

static_assert( jkx::GasJetDelay( true, 0 ) == 6000 && jkx::GasJetDelay( true, 1 ) == 18000 );
static_assert( jkx::GasJetDelay( false, 0 ) == 12000 && jkx::GasJetDelay( false, 1 ) == 28000 );
static_assert( jkx::GasJetDelay( true, 0.5f ) == 12000 && jkx::GasJetDelay( false, 0.5f ) == 20000 );
static_assert( jkx::PlantedBombUseJK3( 2 ) == 1 && jkx::PlantedBombUseJK3( 1 ) == 0 &&
			   jkx::PlantedBombUseJK3( 0 ) == 0 );
static_assert( jkx::MapMineStarts( false, 0 ) && jkx::MapMineStarts( true, 1 ) && !jkx::MapMineStarts( true, 4 ) );
static_assert( !jkx::ConcealedTripMine( jkx::gameVariant_t::JK2SP, true, 4 ) );
static_assert( !jkx::ConcealedTripMine( jkx::gameVariant_t::JK3SP, false, 4 ) );
static_assert( !jkx::ConcealedTripMine( jkx::gameVariant_t::JK3SP, true, 2 ) );
static_assert( jkx::ConcealedTripMine( jkx::gameVariant_t::JK3SP, true, 4 ) &&
			   jkx::ConcealedTripMine( jkx::gameVariant_t::JK3SP, true, 5 ) );
