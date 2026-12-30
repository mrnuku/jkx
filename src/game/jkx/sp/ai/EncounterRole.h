// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Exact converted definitions only. The same trooper controller also drives
// named characters and officers. Reuse this check for replacement pools.
enum class encounterRole_t {
	Protected,
	Infantry,
	Swamp,
	Snow,
	Saboteur
};

inline encounterRole_t EncounterRole( const char *definition, bool academy ) {
	if ( !academy && !idStr::Icmp( definition, "stormtrooper" ) ) {
		return encounterRole_t::Infantry;
	}
	const char *prefix = academy ? "academy_" : "outcast_";
	if ( idStr::Icmpn( definition, prefix, 8 ) ) {
		return encounterRole_t::Protected;
	}
	const char *profile = definition + 8;
	if ( !idStr::Icmp( profile, "storm_pair" ) || !idStr::Icmp( profile, "stormtrooper" ) ||
		 !idStr::Icmp( profile, "stormtrooper2" ) ) {
		return encounterRole_t::Infantry;
	}
	if ( !idStr::Icmp( profile, "swamptrooper" ) || !idStr::Icmp( profile, "swamptrooper2" ) ) {
		return encounterRole_t::Swamp;
	}
	if ( academy && !idStr::Icmp( profile, "snowtrooper" ) ) {
		return encounterRole_t::Snow;
	}
	if ( academy && ( !idStr::Icmp( profile, "saboteur" ) || !idStr::Icmp( profile, "saboteurcommando" ) ) ) {
		return encounterRole_t::Saboteur;
	}
	return encounterRole_t::Protected;
}

}
