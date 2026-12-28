// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/entity/BeaconPolicy.h"

static_assert( jkx::BeaconSpawnCount( "deploy" ) == 0 && jkx::BeaconSpawnCount( "" ) == 1 );
static_assert( jkx::BeaconNextFrame( 0 ) == 1 );
static_assert( !jkx::BeaconStartSignal( 29 ) && jkx::BeaconStartSignal( 30 ) );
static_assert( jkx::BeaconNextFrame( 30 ) == 31 && !jkx::BeaconStartSignal( 31 ) );
static_assert( jkx::BeaconNextFrame( 59 ) == 60 && jkx::BeaconNextFrame( 60 ) == 31 );
static_assert( jkx::BeaconNextTick( 1450 ) == 1500 );

constexpr bool BeaconFrameCycle( ) {
	int frame	 = 0;
	int deadline = 0;
	int signals	 = 0;
	for ( int i = 0; i < 90; ++i ) {
		frame	 = jkx::BeaconNextFrame( frame );
		deadline = jkx::BeaconNextTick( deadline );
		if ( jkx::BeaconStartSignal( frame ) ) {
			++signals;
			if ( deadline != 1500 ) {
				return false;
			}
		}
	}
	return signals == 1 && deadline == 4500 && frame == 60;
}

static_assert( BeaconFrameCycle( ) );
