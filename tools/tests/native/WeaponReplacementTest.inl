// Copyright (C) 2026 JKX
// CG_OutOfAmmoChange searches campaign and arena inventories in different orders.
static constexpr bool CheckReplacements( bool academy ) {
	using namespace jkx;
	for ( int i = 0; i < 9; ++i ) {
		if ( ReplacementNumberSP( i, academy, true ) != 9 - i ||
			 ReplacementNumberSP( i, academy, false ) != 9 - i ) {
			return false;
		}
	}
	const int baton = academy ? 17 : 13;
	if ( ReplacementNumberSP( 9, academy, true ) != baton || ReplacementNumberSP( 10, academy, true ) != 0 ||
		 ReplacementNumberSP( 9, academy, false ) != 10 || ReplacementNumberSP( 10, academy, false ) != 11 ||
		 ReplacementNumberSP( 11, academy, false ) != 12 || ReplacementNumberSP( 12, academy, false ) != baton ||
		 ReplacementNumberSP( 13, academy, false ) != 0 ) {
		return false;
	}
	const weapon_t order[] = {
		weapon_t::WP_SABER, academy ? weapon_t::WP_BLASTER_PISTOL : weapon_t::WP_BRYAR_PISTOL,
		weapon_t::WP_BLASTER, weapon_t::WP_DISRUPTOR, weapon_t::WP_BOWCASTER, weapon_t::WP_REPEATER,
		weapon_t::WP_DEMP2, weapon_t::WP_FLECHETTE, weapon_t::WP_ROCKET_LAUNCHER, weapon_t::WP_THERMAL,
		weapon_t::WP_TRIP_MINE, weapon_t::WP_DET_PACK };
	for ( int i = 0; i < 12; ++i ) {
		const weapon_t candidate = AutoSwitchWeaponMP( academy, i + ( academy ? 3 : 2 ) );
		if ( candidate != order[ i ] || AutoSwitchCandidate( candidate, candidate, false ) ||
			 AutoSwitchCandidate( candidate, weapon_t::WP_NONE, true ) != ( i < 8 ) ) {
			return false;
		}
	}
	return AutoSwitchWeaponMP( academy, 1 ) == weapon_t::WP_STUN_BATON &&
		   ( !academy || ( AutoSwitchWeaponMP( true, 2 ) == weapon_t::WP_MELEE &&
						   AutoSwitchWeaponMP( true, 15 ) == weapon_t::WP_CONCUSSION &&
						   AutoSwitchWeaponMP( true, 16 ) == weapon_t::WP_BRYAR_PISTOL ) ) &&
		   WeaponSelectable( weapon_t::WP_DET_PACK, 0, true, academy ) &&
		   !WeaponSelectable( weapon_t::WP_DET_PACK, 0, false, academy ) &&
		   WeaponSelectable( weapon_t::WP_DET_PACK, 1, false, academy );
}

static_assert( CheckReplacements( false ) && CheckReplacements( true ) );
static_assert( !jkx::ReplacementAllowedSP( 12, 3, 0 ) && jkx::ReplacementAllowedSP( 12, 3, 1 ) );
static_assert( !jkx::ReplacementAllowedSP( 10, 10, 1 ) && !jkx::ReplacementAllowedSP( 11, 11, 1 ) );
