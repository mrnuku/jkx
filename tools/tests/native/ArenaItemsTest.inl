constexpr bool CheckArenaItems( bool academy ) {
	bool seen[ 51 ] = {};
	const int last = academy ? 50 : 41;
	int total = 0;
	for ( const jkx::arenaItemDef_t &item : jkx::arenaItems ) {
		const int index = item.index[ academy ];
		if ( !index ) {
			continue;
		}
		if ( index > last || seen[ index ] ) {
			return false;
		}
		seen[ index ] = true;
		++total;
		const int tag = item.tag[ academy ];
		if ( item.type == jkx::arenaItemType_t::WEAPON && item.slot[ academy ] >= 0 &&
			jkx::ArenaWeaponTag( item.slot[ academy ], academy ) != tag ) {
			return false;
		}
		const int expected = item.type == jkx::arenaItemType_t::TEAM && !tag ? last - 1 : index;
		if ( jkx::ItemIndexByTagMP( item.type, tag, academy ) != expected ) {
			return false;
		}
	}
	return total == last;
}

static_assert( CheckArenaItems( false ) && CheckArenaItems( true ) );
static_assert( jkx::ItemIndexByTagMP( jkx::arenaItemType_t::AMMO, -1, false ) == 0 );
static_assert( jkx::ItemIndexByTagMP( jkx::arenaItemType_t::AMMO, -1, true ) == 45 );
static_assert( jkx::ItemIndexByTagMP( jkx::arenaItemType_t::HOLDABLE, 10, true ) == 13 );
static_assert( jkx::FindItemForPowerupMP( 4, false )->index[ 0 ] == 37 );
static_assert( jkx::FindItemForPowerupMP( 14, true )->index[ 1 ] == 17 );
static_assert( jkx::ArenaWeaponTag( 0, false ) == 3 && jkx::ArenaWeaponTag( 0, true ) == 4 );
static_assert( jkx::ArenaWeaponDisabled( 1 << 1, 12, false ) && !jkx::ArenaWeaponDisabled( 1, -1, false ) );
static_assert( jkx::ArenaPickupQuantity( 14, true ) == 50 && jkx::ArenaPickupQuantity( 14, false ) == 0 );
static_assert( jkx::ArenaComparisonSlot( 0, false ) == 4 && jkx::ArenaComparisonSlot( 0, true ) == 5 );
