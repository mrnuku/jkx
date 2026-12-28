// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3ArenaNPC.h"

namespace {
constexpr bool ArenaDroidMatches( const char *actual, const char *expected ) {
	while ( *actual && *actual == *expected ) {
		++actual;
		++expected;
	}
	return *actual == *expected;
}

static_assert( ArenaDroidMatches( q3converter::arenaDroids[ 0 ].Role( 2 ), "r2d2" ) );
static_assert( ArenaDroidMatches( q3converter::arenaDroids[ 0 ].Role( 3 ), "r2d2_imp" ) );
static_assert( ArenaDroidMatches( q3converter::arenaDroids[ 1 ].Role( 1 ), "r5d2_imp" ) );
static_assert( ArenaDroidMatches( q3converter::arenaDroids[ 1 ].Role( 2 ), "r5d2" ) );
static_assert( ArenaDroidMatches( q3converter::arenaDroids[ 2 ].Role( 1 ), "gonk" ) );
static_assert( ArenaDroidMatches( q3converter::arenaDroids[ 3 ].Role( 1 ), "protocol_imp" ) );
static_assert( ArenaDroidMatches( q3converter::arenaDroids[ 3 ].Role( 0 ), "protocol" ) );
static_assert( ArenaDroidMatches( q3converter::arenaDroids[ 0 ].painExtension, ".wav" ) );
static_assert( q3converter::arenaDroids[ 0 ].count == 3 && q3converter::arenaDroids[ 1 ].count == 4 );
static_assert( q3converter::arenaDroids[ 2 ].count == 2 && !q3converter::arenaDroids[ 2 ].painExtension );
static_assert( !q3converter::arenaDroids[ 3 ].count );
static_assert( ArenaDroidMatches( q3converter::arenaDroids[ 4 ].Role( 1 ), "mouse" ) );
} // namespace
