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

constexpr int CheckArenaArmor( bool academy, int armor, int maxHealth, int tag ) {
	return jkx::ArenaArmorGain( academy, armor, maxHealth, *jkx::FindItemByTagMP( jkx::arenaItemType_t::ARMOR, tag, academy ) );
}
static_assert( CheckArenaArmor( false, 25, 100, 1 ) == 25 && CheckArenaArmor( true, 85, 100, 1 ) == 15 );
static_assert( CheckArenaArmor( false, 100, 100, 2 ) == 100 && CheckArenaArmor( true, 100, 100, 2 ) == 0 );
static_assert( CheckArenaArmor( true, 99, 100, 2 ) == 100 && CheckArenaArmor( false, 199, 100, 2 ) == 1 );
static_assert( CheckArenaArmor( true, 69, 70, 2 ) == 71 );
static_assert( jkx::ArenaAmmoLimit( 1, 0 ) == 300 && jkx::ArenaAmmoLimit( 13, 0 ) == 300 );
static_assert( jkx::ArenaAmmoLimit( 14, 0 ) == 300 && jkx::ArenaAmmoLimit( 15, 0 ) == 0 );
static_assert( jkx::ArenaAmmoAfterPickup( false, 310, 300, 10, false ) == 300 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 310, 300, 10, false ) == 310 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 290, 300, 100, true ) == 390 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 580, 300, 100, true ) == 600 );
static_assert( !jkx::CanGrabDroppedWeapon( true, 9, 10, 10 ) );
static_assert( jkx::ArenaAmmoAfterPickup( true, 9, 10, 4, true ) == 13 );
