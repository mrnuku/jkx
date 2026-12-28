// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ArenaPrecache.h"

constexpr bool ArenaPrecacheMP( ) {
	jkx::arenaPrecache_t items;
	items.ClearRegisteredItems( jkx::gameVariant_t::JK2MP, false );
	for ( int i = 0; i <= 41; ++i ) {
		if ( items.registered[ i ] != ( i == 14 || i == 15 || i == 16 ) ) {
			return false;
		}
	}
	items.RegisterSiegeClass( 1 << 5, 1 << 6 );
	if ( items.registered[ 9 ] || items.registered[ 18 ] ) {
		return false;
	}
	items.RegisterItem( jkx::FindWeaponForSlotMP( 1, false ) );
	items.RegisterItem( jkx::FindWeaponForSlotMP( 1, false ) );
	if ( !items.registered[ 17 ] ) {
		return false;
	}
	items.ClearRegisteredItems( jkx::gameVariant_t::JK3MP, false );
	for ( int i = 0; i <= 50; ++i ) {
		if ( items.registered[ i ] != ( i >= 19 && i <= 22 ) ) {
			return false;
		}
	}
	items.ClearRegisteredItems( jkx::gameVariant_t::JK3MP, true );
	if ( !items.registered[ 3 ] || !items.registered[ 45 ] || !items.registered[ 39 ] ||
		 items.registered[ 11 ] || items.registered[ 12 ] ) {
		return false;
	}
	items.RegisterSiegeClass( 1 << 15, ( 1 << 1 ) | ( 1 << 6 ) );
	items.RegisterSiegeClass( ( 1 << 15 ) | ( 1 << 16 ), 1 << 10 );
	if ( !items.registered[ 23 ] || !items.registered[ 24 ] || items.registered[ 25 ] ||
		 !items.registered[ 4 ] || !items.registered[ 9 ] || !items.registered[ 13 ] || items.registered[ 5 ] ) {
		return false;
	}
	items.ClearRegisteredItems( jkx::gameVariant_t::JK3SP, true );
	for ( bool registered : items.registered ) {
		if ( registered ) {
			return false;
		}
	}
	return true;
}

static_assert( ArenaPrecacheMP( ) );
