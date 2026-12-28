// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {

// WPN_* rejects an out-of-range assignment before touching the previous
// value. The upper bounds are parser limits, independent of weapon balance.
inline int WeaponFieldLimit( const char *name, bool academy ) {
	if ( !idStr::Icmp( name, "firetime" ) || !idStr::Icmp( name, "altfiretime" ) || !idStr::Icmp( name, "range" ) ||
		 !idStr::Icmp( name, "altrange" ) ) {
		return 10000;
	}
	if ( !idStr::Icmp( name, "ammomax" ) || !idStr::Icmp( name, "energypershot" ) ||
		 !idStr::Icmp( name, "altenergypershot" ) ) {
		return 1000;
	}
	if ( !idStr::Icmp( name, "ammolowcount" ) ) {
		return academy ? 200 : 100;
	}
	if ( !idStr::Icmp( name, "ammotype" ) ) {
		return 9;
	}
	if ( !idStr::Icmp( name, "barrelcount" ) ) {
		return 4;
	}
	return -1;
}

inline bool AcceptWeaponField( const char *name, const char *value, bool academy ) {
	const int limit = WeaponFieldLimit( name, academy );
	if ( limit < 0 ) {
		return true;
	}
	// COM_ParseInt uses decimal atoi, including the legacy AMMO_NONE token.
	const int number = atoi( value );
	return number >= 0 && number <= limit;
}
}
