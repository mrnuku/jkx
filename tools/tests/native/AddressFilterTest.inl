// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/AddressFilter.h"

constexpr bool CheckAddressFiltersMP( ) {
	jkx::addressListMP_t list;
	jkx::addressFilterMP_t subnet;
	jkx::addressFilterMP_t host;
	jkx::addressFilterMP_t expanded;
	if ( list.Denies( "192.0.2.3:1234", true ) || !list.Denies( "192.0.2.3:1234", false ) ||
		 !jkx::StringToFilterMP( "192.0.2", subnet ) || subnet.mask != 0xff00ff00u ||
		 !jkx::StringToFilterMP( "192.0.2.0", expanded ) || !jkx::StringToFilterMP( "192.1.2.3", host ) ) {
		return false;
	}
	if ( !list.Add( subnet ) || !list.Denies( "192.51.2.4:29070", true ) ||
		 list.Denies( "192.1.2.3", false ) || list.Denies( "192.1.3.4", true ) ||
		 !list.Denies( "[2001:db8::1]:28004", false ) || list.Remove( host ) ) {
		return false;
	}
	// Removing a single duplicate leaves its twin active. The next add
	// reuses the vacancy, keeping the other archive positions stable.
	if ( !list.Add( subnet ) || !list.Remove( expanded ) || !list.Denies( "192.1.2.9", true ) ||
		 !list.Add( host ) || list.count != 2 || !list.Remove( subnet ) || list.Denies( "192.1.2.9", true ) ||
		 !list.Denies( "192.1.2.3:27960", true ) || list.Denies( "localhost", true ) ) {
		return false;
	}
	jkx::addressFilterMP_t any;
	return jkx::StringToFilterMP( "0", any ) && list.Add( any ) && list.Denies( "localhost:28004", true ) &&
		   !jkx::StringToFilterMP( "192.*.2.3", host ) && !jkx::StringToFilterMP( "256.1.2.3", host ) &&
		   !jkx::StringToFilterMP( "1.2.3.4.5", host ) && !jkx::StringToFilterMP( "1.2.3.4:123", host ) &&
		   !jkx::StringToFilterMP( "1..3", host ) && !jkx::StringToFilterMP( "", host );
}

static_assert( CheckAddressFiltersMP( ) );
static_assert( jkx::addressListMP_t::capacity == 1024 );
