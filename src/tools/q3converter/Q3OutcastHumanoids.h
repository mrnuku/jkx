// Copyright (C) 2026 JKX
#pragma once
#include "Q3Entities.h"
#include "Q3Infantry.h"

namespace q3converter {
// The first randomCount profiles follow Raven's Q_irand result at spawner
// initialization, including Prisoner2 and Gran2 on a zero draw.
inline constexpr const char *const outcastRodians[]		= { "rodian", "rodian2" };
inline constexpr const char *const outcastWeequay[]		= { "weequay", "weequay2", "weequay3", "weequay4" };
inline constexpr const char *const outcastPrisoners[]	= { "prisoner2", "prisoner" };
inline constexpr const char *const outcastGran[]		= { "gran2", "gran", "granshooter", "granboxer" };
inline constexpr const char *const outcastTrandoshans[] = { "trandoshan" };

struct outcastHumanoidFamily_t {
	const char		  *classname;
	const char		  *group;
	const char *const *profiles;
	int				   count;
	int				   randomCount;
};

inline constexpr outcastHumanoidFamily_t outcastHumanoids[] = {
	{ "NPC_Rodian", NULL, outcastRodians, 2, 0 },
	{ "NPC_Weequay", "weequay_group", outcastWeequay, 4, 4 },
	{ "NPC_Prisoner", "prisoner_pair", outcastPrisoners, 2, 2 },
	{ "NPC_Gran", "gran_pair", outcastGran, 4, 2 },
	{ "NPC_Trandoshan", NULL, outcastTrandoshans, 1, 0 } };

inline const char *OutcastHumanoidSpawner( const entityView_t &entities, int index, const entityString_t &type,
										   bool &unsupported ) {
	unsupported							   = false;
	const bool					   generic = entities.Equal( type, "NPC_spawner" );
	const outcastHumanoidFamily_t *family  = NULL;
	for ( const outcastHumanoidFamily_t &entry : outcastHumanoids ) {
		if ( entities.Equal( type, entry.classname ) ) {
			family = &entry;
			break;
		}
	}
	if ( !generic && !family ) {
		return NULL;
	}
	// All these named spawners preserve an authored NPC_type. Other generic
	// spawners, including duelists and droids, retain their own dispatch.
	const entityString_t *authored = entities.LastField( index, "NPC_type" );
	if ( authored && authored->length ) {
		for ( const outcastHumanoidFamily_t &entry : outcastHumanoids ) {
			for ( int i = 0; i < entry.count; ++i ) {
				if ( entities.Equal( *authored, entry.profiles[ i ] ) ) {
					return entry.profiles[ i ];
				}
			}
		}
		for ( const char *profile : outcastInfantry ) {
			if ( entities.Equal( *authored, profile ) ) {
				return profile;
			}
		}
		unsupported = family != NULL;
		return NULL;
	}
	if ( !family ) {
		return NULL;
	}
	if ( family->count == 1 ) {
		return family->profiles[ 0 ];
	}
	if ( family->randomCount == family->count ) {
		return family->group;
	}
	float flags = 0;
	bool  found;
	if ( !entities.Scalar( index, "spawnflags", flags, found ) || !( flags >= 0 && flags <= 65535 ) ||
		 flags != int( flags ) ) {
		unsupported = true;
		return NULL;
	}
	// SP_NPC_Gran checks SHOOTER before BOXER, then picks a grenadier.
	if ( family->profiles == outcastGran ) {
		return ( int( flags ) & 1 ) ? outcastGran[ 2 ] : ( int( flags ) & 2 ) ? outcastGran[ 3 ] : family->group;
	}
	// SP_NPC_Rodian gives BLASTER precedence over the default sniper.
	return outcastRodians[ int( flags ) & 1 ];
}

} // namespace q3converter
