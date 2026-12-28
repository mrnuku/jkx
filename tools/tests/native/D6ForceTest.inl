// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SpecialForce.h"
#include "src/game/jkx/jk2mp/ForceRegen.h"
#include "src/game/jkx/jk3mp/ForceRegen.h"

constexpr bool SpecialForceTestMP( ) {
	using fp = jkx::forceLoadout_t;
	for ( int i = 0; i < fp::Count; ++i ) {
		if ( jkx::HolocronRankMP( i, 1 << i, false ) != 3 ||
			 jkx::HolocronRankMP( i, 0, false ) != int( i == fp::Levitation || i == fp::SaberOffense ) ||
			 jkx::MasterRankMP( i, false ) != int( i == fp::Levitation ) ) {
			return false;
		}
	}
	int energy = 0;
	int next   = 0;
	return jkx::RegenerateForceJK2MP( 1, 200, false, false, next, energy, 4 ) == 4 &&
		   jkx::RegenerateForceJK3MP( 402, 200, false, false, next, energy, 4 ) == 8 &&
		   jkx::RegenerateForceJK2MP( 602, 200, false, true, next, energy, 4 ) == 6 && energy == 18;
}

static_assert( SpecialForceTestMP( ) );
static_assert( jkx::HolocronRankMP( jkx::forceLoadout_t::SaberDefense, 0, true ) == 1 );
static_assert( jkx::HolocronPulseMP( 0 ) == 1 );
static_assert( jkx::HolocronPulseMP( ( 1 << 17 ) | 5 ) == 3 );
static_assert( jkx::MasterRankMP( jkx::forceLoadout_t::Telepathy, true ) == 2 );
static_assert( jkx::MasterRankMP( jkx::forceLoadout_t::SaberOffense, true ) == 3 );
static_assert( jkx::MasterRankMP( jkx::forceLoadout_t::TeamHeal, true ) == 0 );
static_assert( jkx::MasterRankMP( jkx::forceLoadout_t::TeamForce, true ) == 0 );
static_assert( jkx::MasterRankMP( jkx::forceLoadout_t::Absorb, true ) == 0 );
static_assert( jkx::MasterRankMP( jkx::forceLoadout_t::Drain, true ) == 0 );
static_assert( !jkx::SelectHolocronMP( jkx::forceLoadout_t::Levitation, false ) );
static_assert( !jkx::SelectHolocronMP( jkx::forceLoadout_t::SaberOffense, false ) );
static_assert( !jkx::SelectHolocronMP( jkx::forceLoadout_t::Speed, true ) );
static_assert( jkx::SelectHolocronMP( jkx::forceLoadout_t::Speed, false ) );
