#include "src/game/jkx/mp/RelicPolicy.h"
static_assert( jkx::RelicReturnTimeMP( -1, 200 ) == 20200 );
static_assert( jkx::RelicReturnTimeMP( 0, 200 ) == 30200 );
static_assert( !jkx::CanTakeHolocronMP( 2, 1, false, 0, 50 ) );
static_assert( !jkx::CanTakeHolocronMP( 0, 18, false, 0, 50 ) );
static_assert( !jkx::CanTakeHolocronMP( 0, 17, true, 5020, 5019 ) );
static_assert( jkx::CanTakeHolocronMP( 0, 17, true, 5020, 5020 ) );
static_assert( jkx::OlderHolocronMP( 80, 2, 80, 7 ) );
static_assert( !jkx::OlderHolocronMP( 81, 2, 80, 7 ) );
