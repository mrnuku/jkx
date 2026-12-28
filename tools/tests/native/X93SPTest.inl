// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/JediSpawn.h"
#include "../../../src/game/jkx/jk3sp/ai/EffectLoop.h"
#include "../../../src/game/jkx/jk3sp/ai/Tavion.h"
#include "../../../src/game/jkx/sp/Spawn.h"

constexpr bool StudentSpawnDrawsXL( ) {
	int		  draws	  = 0;
	const int student = jkx::SpawnVariantSP(
		[ & ]( ) {
			return draws++;
		},
		[]( int index ) {
			return index <= 2;
		} );
	if ( student != 3 || draws != 3 ) {
		return false;
	}
	draws		   = 0;
	const int last = jkx::SpawnVariantSP(
		[ & ]( ) {
			return draws++ % 12;
		},
		[]( int ) {
			return true;
		} );
	if ( draws != 20 || last != 8 ) {
		return false;
	}
	draws			= 0;
	const int first = jkx::SpawnVariantSP(
		[ & ]( ) {
			return draws++;
		},
		[]( int ) {
			return false;
		} );
	return first == 1 && draws == 1;
}

static_assert( StudentSpawnDrawsXL( ) );

static_assert( jkx::JediCloakedSP( false, false, false, false, 1, 0, 200, 99, 100 ) );
static_assert( !jkx::JediCloakedSP( true, true, false, false, 1, 0, 200, 99, 100 ) );
static_assert( jkx::JediCloakedSP( true, true, false, false, 1, 100, 100, 100, 100 ) );
static_assert( !jkx::JediCloakedSP( true, false, false, false, 1, 100, 100, 100, 100 ) );
static_assert( !jkx::JediCloakedSP( false, true, false, true, 1, 0, 0, 0, 100 ) );
static_assert( !jkx::JediCloakedSP( true, true, true, false, 1, 0, 0, 0, 100 ) );
static_assert( jkx::EffectPulseJK3SP( 100, 300, 0, 0 ).next == 400 );
static_assert( !jkx::EffectPulseJK3SP( 400, 300, 400, 0 ).play );
static_assert( jkx::EffectPulseJK3SP( 401, 200, 400, 400 ).next == 0 );
static_assert( jkx::EffectPulseJK3SP( 401, 200, 400, 10400 ).next == 601 );
static_assert( jkx::SwordRechargeHealthJK3( 99, 100, 1 ) == 100 );
