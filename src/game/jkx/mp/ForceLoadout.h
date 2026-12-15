#pragma once

namespace jkx {
// Retail MP forcepowers order, separate from the SP indices and action impulses.
struct forceLoadout_t {
	enum power_t {
		Heal,
		Levitation,
		Speed,
		Push,
		Pull,
		Telepathy,
		Grip,
		Lightning,
		Rage,
		Protect,
		Absorb,
		TeamHeal,
		TeamForce,
		Drain,
		See,
		SaberOffense,
		SaberDefense,
		SaberThrow,
		Count
	};

	int side		   = 1;
	int level[ Count ] = { };
};

constexpr int forceMasteryPoints[]						   = { 0, 5, 10, 20, 30, 50, 75, 100 };
constexpr int forcePowerCost[ forceLoadout_t::Count ][ 4 ] = {
	{ 0, 2, 4, 6 }, { 0, 0, 2, 6 }, { 0, 2, 4, 6 }, { 0, 1, 3, 6 }, { 0, 1, 3, 6 }, { 0, 4, 6, 8 },
	{ 0, 1, 3, 6 }, { 0, 2, 5, 8 }, { 0, 4, 6, 8 }, { 0, 2, 5, 8 }, { 0, 1, 3, 6 }, { 0, 1, 3, 6 },
	{ 0, 1, 3, 6 }, { 0, 2, 4, 6 }, { 0, 2, 5, 8 }, { 0, 1, 5, 8 }, { 0, 1, 5, 8 }, { 0, 4, 6, 8 } };
constexpr int forcePowerSide[] = { 1, 0, 0, 0, 0, 1, 2, 2, 2, 1, 1, 1, 2, 2, 0, 0, 0, 0 };

constexpr int FreeForceLevel( int power, bool freeSaber ) {
	return power == forceLoadout_t::Levitation ||
				   ( freeSaber && ( power == forceLoadout_t::SaberOffense || power == forceLoadout_t::SaberDefense ) )
			   ? 1
			   : 0;
}

constexpr forceLoadout_t LegalizedForcePowers( const char *request, int maxRank, bool freeSaber, int teamForce,
											   bool teamGame, int disabled ) {
	using power = forceLoadout_t;
	forceLoadout_t result;
	int			   length = 0;
	while ( request && request[ length ] && length <= power::Count + 4 ) {
		length++;
	}
	if ( length != power::Count + 4 || request[ 1 ] != '-' || request[ 3 ] != '-' ) {
		request = "5-1-000000000000000000";
	}
	result.side		 = teamForce ? teamForce : ( request[ 2 ] == '1' ? 1 : 2 );
	const int budget = forceMasteryPoints[ maxRank < 0 ? 0 : ( maxRank > 7 ? 7 : maxRank ) ];
	int		  used	 = 0;
	for ( int i = 0; i < power::Count; ++i ) {
		const int rank = request[ i + 4 ] - '0';
		if ( rank < 0 || rank > 3 ) {
			break;
		}
		if ( ( forcePowerSide[ i ] && forcePowerSide[ i ] != result.side ) || ( disabled & ( 1 << i ) ) ||
			 ( !teamGame && ( i == power::TeamHeal || i == power::TeamForce ) ) ) {
			continue;
		}
		result.level[ i ] = rank;
		for ( int level = rank; level > FreeForceLevel( i, freeSaber ); --level ) {
			used += forcePowerCost[ i ][ level ];
		}
	}
	// Remove low ranks first. Throw and defense depend on offense and must be drained before it.
	for ( int cycle = 2; used > budget && cycle <= power::Count + 2; ++cycle ) {
		for ( int i = 0; i < power::Count && used > budget; ++i ) {
			if ( !result.level[ i ] || result.level[ i ] >= cycle ) {
				continue;
			}
			int index = i;
			if ( i == power::SaberOffense ) {
				if ( result.level[ power::SaberThrow ] ) {
					index = power::SaberThrow;
				} else if ( result.level[ power::SaberDefense ] > int( freeSaber ) ) {
					index = power::SaberDefense;
				}
			}
			while ( result.level[ index ] > FreeForceLevel( index, freeSaber ) && used > budget ) {
				used -= forcePowerCost[ index ][ result.level[ index ] ];
				result.level[ index ]--;
			}
		}
	}
	for ( int i = 0; i < power::Count; ++i ) {
		if ( used > budget || result.level[ i ] < FreeForceLevel( i, freeSaber ) ) {
			result.level[ i ] = FreeForceLevel( i, freeSaber );
		}
	}
	if ( disabled & ( 1 << power::SaberOffense ) ) {
		result.level[ power::SaberOffense ] = 3;
	}
	if ( disabled & ( 1 << power::SaberDefense ) ) {
		result.level[ power::SaberDefense ] = 3;
	}
	if ( !result.level[ power::SaberOffense ] ) {
		result.level[ power::SaberDefense ] = 0;
		result.level[ power::SaberThrow ]	= 0;
	}
	return result;
}
} // namespace jkx
