// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Outcast counts a tournament round as a restart, so a valid request does
// not raise the menu there. OpenJK restores the invalid-build warning in
// Academy. Explicit Q4 auto-join skips the initial allocation offer.
constexpr bool PromptForceRankMP( bool valid, bool covered, bool demo, bool first = false, bool academy = false,
								  bool duel = false, bool autoJoin = false, bool special = false ) {
	const bool offer = first && !autoJoin && ( academy || !duel );
	return !covered && !demo && !special && ( offer || !valid );
}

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

	int	 side			= 1;
	int	 level[ Count ] = { };
	bool valid			= true;
};

constexpr char defaultForcePowers[] = "7-1-032330000000001333";
// Both servers default to rank six even though the client requests
// rank seven. An explicit server value of zero is a separate case.
constexpr char defaultMaxForceRankMP[] = "6";

// Both releases resolve zero to Jedi Master in WP_InitForcePowers. OpenJK
// also writes back the correction. Keep it local so a respawn cannot replace
// the operator's pending rank while the current map still advertises zero.
constexpr int MasteryRankMP( int rank ) {
	return rank <= 0 || rank > 7 ? 7 : rank;
}

constexpr int forceMasteryPoints[]						   = { 0, 5, 10, 20, 30, 50, 75, 100 };
constexpr int forcePowerCost[ forceLoadout_t::Count ][ 4 ] = {
	{ 0, 2, 4, 6 }, { 0, 0, 2, 6 }, { 0, 2, 4, 6 }, { 0, 1, 3, 6 }, { 0, 1, 3, 6 }, { 0, 4, 6, 8 },
	{ 0, 1, 3, 6 }, { 0, 2, 5, 8 }, { 0, 4, 6, 8 }, { 0, 2, 5, 8 }, { 0, 1, 3, 6 }, { 0, 1, 3, 6 },
	{ 0, 1, 3, 6 }, { 0, 2, 4, 6 }, { 0, 2, 5, 8 }, { 0, 1, 5, 8 }, { 0, 1, 5, 8 }, { 0, 4, 6, 8 } };
constexpr int forcePowerSide[] = { 1, 0, 0, 0, 0, 1, 2, 2, 2, 1, 1, 1, 2, 2, 0, 0, 0, 0 };

// UI_TrueJediEnabled and ClientSpawn agree on the special-mode and
// server restrictions. The UI and server classify individual ranks differently.
constexpr bool JediMercEnabledJK3MP( bool enabled, bool special, bool saberOnly, int disabled ) {
	const int all = ( 1 << forceLoadout_t::Count ) - 1;
	return enabled && !special && !saberOnly && ( disabled & all ) != all;
}

constexpr int FreeForceLevel( int power, bool freeSaber ) {
	return power == forceLoadout_t::Levitation ||
				   ( freeSaber && ( power == forceLoadout_t::SaberOffense || power == forceLoadout_t::SaberDefense ) )
			   ? 1
			   : 0;
}

constexpr forceLoadout_t LegalizedForcePowers( const char *request, int maxRank, bool freeSaber, int teamForce,
											   bool teamGame, int disabled, bool academy = true ) {
	using power = forceLoadout_t;
	forceLoadout_t result;
	int			   length = 0;
	while ( request && length < 128 && request[ length ] ) {
		length++;
	}
	if ( length >= 128 ) {
		request		 = defaultForcePowers;
		result.valid = false;
	} else if ( length != power::Count + 4 || request[ 1 ] != '-' || request[ 3 ] != '-' ) {
		// Use OpenJK's bounded fallback rather than reading a partial rank array.
		request		 = "5-1-000000000000000000";
		result.valid = false;
	}
	if ( request[ 2 ] != '1' && request[ 2 ] != '2' ) {
		result.valid = false;
	}
	result.side		 = teamForce ? teamForce : ( request[ 2 ] == '1' ? 1 : 2 );
	const int budget = forceMasteryPoints[ maxRank < 0 ? 0 : ( maxRank > 7 ? 7 : maxRank ) ];
	int		  used	 = 0;
	for ( int i = 0; i < power::Count; ++i ) {
		const int rank = request[ i + 4 ] - '0';
		if ( rank < 0 || rank > 3 ) {
			// Never index the four-entry cost row with an untrusted level.
			result.valid = false;
			continue;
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
	if ( used > budget ) {
		result.valid = false;
	}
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
	// Outcast checks proficiency before the free saber grant. Academy
	// instead applies the prerequisite after disabled-power overrides.
	if ( !academy && !result.level[ power::SaberOffense ] ) {
		result.level[ power::SaberDefense ] = 0;
		result.level[ power::SaberThrow ]	= 0;
	}
	for ( int i = 0; i < power::Count; ++i ) {
		if ( used > budget || result.level[ i ] < FreeForceLevel( i, freeSaber ) ) {
			result.level[ i ] = FreeForceLevel( i, freeSaber );
		}
	}
	if ( !academy ) {
		// Outcast treats ANY disable mask as the no-Force saber kit.
		if ( disabled ) {
			result.level[ power::Levitation ]	= 1;
			result.level[ power::SaberOffense ] = 3;
			result.level[ power::SaberDefense ] = 3;
			result.level[ power::SaberThrow ]	= 0;
		}
		return result;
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
