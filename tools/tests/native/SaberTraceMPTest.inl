// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SaberTrace.h"

namespace {
using namespace jkx;

static_assert( SaberLeadJK3MP( 0, 0, 0, 20 ) == 0 );
static_assert( SaberLeadJK3MP( -150, 50, -50, 20 ) == 20 );
static_assert( SaberLeadJK3MP( 150, -50, 50, 40 ) == 10 );
static_assert( SaberLeadJK3MP( 250, 0, 0, 0 ) == 40 );
static_assert( SaberLeadJK3MP( 500, -500, 300, 20 ) == 70 );
static_assert( SaberReverseReachMP( 0 ) == 8 && SaberReverseReachMP( 1 ) == 9 );
static_assert( SaberReverseReachMP( 2 ) == 17 && SaberReverseReachMP( 4 ) == 33 );
static_assert( !SaberFirstJK3MP( 0, 1, true ) && !SaberFirstJK3MP( 2, 1, true ) );
static_assert( SaberFirstJK3MP( 1, 1, false ) && !SaberFirstJK3MP( 1, 2, false ) && SaberFirstJK3MP( 1, 2, true ) );
static_assert( !SaberMidpointJK3MP( 1, true, 0, 0 ) && !SaberMidpointJK3MP( 1, true, 180, 0 ) );
static_assert( SaberMidpointJK3MP( 1, true, 0, -30 ) && !SaberMidpointJK3MP( 1, false, 0, -30 ) );
static_assert( SaberFirstHitMP( 0.1f, 0.2f, 0.3f ) );
static_assert( !SaberFirstHitMP( 0.3f, 0.2f, 0.5f ) );
static_assert( !SaberFirstHitMP( 0.3f, 0.5f, 0.3f ) );
static_assert( SaberRepeatMP( true, true, false ) && !SaberRepeatMP( false, true, false ) );
static_assert( !SaberRepeatMP( true, false, true ) && SaberRepeatMP( false, false, false ) );
static_assert( SiegeSaberDamageMP( 1, true ) == 1 && SiegeSaberDamageMP( 2, true ) == 4 );
static_assert( SiegeSaberDamageMP( 2, false ) == 2 );
static_assert( SaberObjectDamageMP( 3 + 3 + 3, 0.4f ) == 3 && SaberObjectDamageMP( 1, 0.4f ) == 1 );
static_assert( StabDownWindowMP( true, false, false, false, 800, 200 ) );
static_assert( StabDownWindowMP( false, true, false, false, 499, 200 ) );
static_assert( !StabDownWindowMP( false, true, false, false, 500, 200 ) );
static_assert( !StabDownWindowMP( false, false, true, false, 500, 1000 ) );
static_assert( StabDownWindowMP( false, false, false, true, 500, 299 ) );

constexpr bool CheckSaberVictimsMP( ) {
	saberVictimsMP_t victims;
	for ( int i = 0; i < 15; ++i ) {
		if ( victims.Add( 10 + i ) != i ) {
			return false;
		}
	}
	bool extend = true;
	return victims.Add( 25 ) == -1 && victims.Add( 10 ) == 0 && victims.Add( 24 ) == 14 && victims.count == 15 &&
		   SaberExtrapolateMP( true, 24, 40, extend ) && !SaberExtrapolateMP( true, 32, 40, extend ) &&
		   !SaberExtrapolateMP( true, 8, 40, extend );
}

static_assert( CheckSaberVictimsMP( ) );
} // namespace
