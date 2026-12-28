// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ScoreFeedback.h"

static constexpr bool ProjectileNoticesXL( ) {
	for ( int method = 0; method <= 16; ++method ) {
		const int notice = jkx::ObituaryMethodMP( method, jkx::obituaryCause_t::HomingRocket );
		if ( notice > 255 || jkx::ScoringMethodMP( notice ) != method ||
			 jkx::ObituaryCauseMP( notice ) != jkx::obituaryCause_t::HomingRocket ) {
			return false;
		}
	}
	return true;
}

static_assert( ProjectileNoticesXL( ) );
static_assert( jkx::ProjectileCauseMP( false, true, true ) == jkx::obituaryCause_t::HomingRocket );
static_assert( jkx::ProjectileCauseMP( false, true, false ) == jkx::obituaryCause_t::Weapon );
static_assert( jkx::ProjectileCauseMP( false, false, true ) == jkx::obituaryCause_t::Weapon );
static_assert( jkx::ProjectileCauseMP( true, false, true ) == jkx::obituaryCause_t::Vehicle );
static_assert( jkx::ObituaryMethodMP( 16, jkx::obituaryCause_t::Vehicle ) == jkx::vehicleObituaryMP );
static_assert( jkx::ScoringMethodMP( jkx::vehicleObituaryMP ) == 16 );
static_assert( jkx::ObituaryCauseMP( jkx::vehicleObituaryMP ) == jkx::obituaryCause_t::Vehicle );
static_assert( jkx::ObituaryMethodMP( 17, jkx::obituaryCause_t::HomingRocket ) == 17 );
static_assert( jkx::ScoringMethodMP( 255 ) == 255 );
static_assert( jkx::ObituaryKeyMP( jkx::obituaryCause_t::HomingRocket, false )[ 14 ] == 'H' );
static_assert( jkx::ObituaryKeyMP( jkx::obituaryCause_t::Vehicle, true )[ 8 ] == 'E' );
static_assert( jkx::KillKeyMP( false, 10 )[ 15 ] == '\0' && jkx::KillKeyMP( true, 10 )[ 15 ] == '\0' );
