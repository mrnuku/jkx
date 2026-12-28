// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/RelicPolicy.h"
static_assert( jkx::RelicReturnTimeMP( -1, 200 ) == 20200 );
static_assert( jkx::RelicReturnTimeMP( 0, 200 ) == 30200 );
static_assert( !jkx::CanTakeHolocronMP( 2, 1, false, 0, 50 ) );
static_assert( !jkx::CanTakeHolocronMP( 0, 18, false, 0, 50 ) );
static_assert( !jkx::CanTakeHolocronMP( 0, 17, true, 5020, 5019 ) );
static_assert( jkx::CanTakeHolocronMP( 0, 17, true, 5020, 5020 ) );
static_assert( jkx::OlderHolocronMP( 80, 2, 80, 7 ) );
static_assert( !jkx::OlderHolocronMP( 81, 2, 80, 7 ) );

constexpr bool TestHolocronReplacement( ) {
	jkx::holocronTouchMP_t first;
	jkx::holocronTouchMP_t second;
	first.Replaced( 7, 100 );
	second.Replaced( 7, 200 );
	first.Replaced( 9, 300 );
	return first.spawnId == 9 && first.until == 5300 && second.spawnId == 7 && second.until == 5200;
}

static_assert( TestHolocronReplacement( ) );
static_assert( jkx::ReturnHolocronMP( 0, true, true ) );
static_assert( !jkx::ReturnHolocronMP( 0, true, false ) );
static_assert( !jkx::ReturnHolocronMP( 0, false, true ) );
static_assert( !jkx::ReturnHolocronMP( -1, true, true ) );
