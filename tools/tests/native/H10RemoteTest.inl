// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/RepeaterOrb.h"

static_assert( !jkx::RepeaterCaptureJK3MP( false, true, 30 ) );
static_assert( !jkx::RepeaterCaptureJK3MP( true, false, 30 ) );
static_assert( !jkx::RepeaterCaptureJK3MP( true, true, 0.1f ) );
static_assert( jkx::RepeaterCaptureJK3MP( true, true, 127.9f ) == 256 );
static_assert( jkx::RepeaterCaptureJK3MP( true, true, 128 ) == 128 );
static_assert( jkx::RepeaterCaptureJK3MP( true, true, 256 ) == 64 );
static_assert( jkx::RepeaterCaptureJK3MP( true, true, 512 ) == 32 );
static_assert( jkx::RepeaterCornerJK3MP( 1280, 256, 640.8f ) == 512 );
static_assert( jkx::RepeaterCornerJK3MP( 720, 128, -1 ) == 592 );
static_assert( jkx::RepeaterCornerJK3MP( 720, 128, 719 ) == 0 );

#include "src/game/jkx/mp/WeaponPair.h"

namespace {
struct weaponPairRef_t {
	int id = 0;

	constexpr bool SetSpawnId( int value ) {
		if ( value < 0 ) {
			return false;
		}
		id = value;
		return true;
	}

	constexpr bool GetEntity( ) const {
		return id > 0;
	}

	constexpr void operator=( void * ) {
		id = 0;
	}
};

constexpr bool WeaponPairTransitions( ) {
	weaponPairRef_t world = { 12 };
	weaponPairRef_t view  = { 13 };
	if ( jkx::InstallWeaponPairMP( world, view, 14, -1 ) || world.id || view.id ) {
		return false;
	}
	if ( !jkx::InstallWeaponPairMP( world, view, 14, 15 ) || world.id != 14 || view.id != 15 ) {
		return false;
	}
	if ( jkx::InstallWeaponPairMP( world, view, -1, 16 ) || world.id || view.id ) {
		return false;
	}
	return !jkx::InstallWeaponPairMP( world, view, 0, 0 ) && !world.id && !view.id;
}

static_assert( WeaponPairTransitions( ) );
static_assert( jkx::RemoteChargeMP( 0, 4, 4, true, 1, false ) == 0 );
static_assert( jkx::RemoteChargeMP( 80, 4, 5, true, 1, false ) == -1 );
static_assert( jkx::RemoteChargeMP( 80, 4, 4, false, 1, false ) == -1 );
static_assert( jkx::RemoteChargeMP( 80, 4, 4, true, 0, false ) == -1 );
static_assert( jkx::RemoteChargeMP( 80, 4, 4, true, 1, true ) == -1 );
}
