// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Announcements.h"

static constexpr bool CheckLocalWarningsMP( ) {
	jkx::localAnnouncementsMP_t warnings;
	// Outcast lead changes take priority and delay the frag warning. At
	// exactly three seconds it is still too early to issue another warning.
	if ( warnings.Check( 100, false, 1, false, 0, false, 2, 0, 0, 5, 2 ) != 51 ||
		 warnings.Check( 3100, false, 0, false, 0, false, 2, 0, 0, 5, 2 ) != 0 ||
		 warnings.Check( 3101, false, 0, false, 0, false, 2, 0, 0, 5, 2 ) != 3 ||
		 warnings.Check( 6200, false, 0, false, 1, false, 0, 0, 0, 5, 2 ) != 0 ||
		 warnings.Check( 6201, false, 0, true, 1, false, 2, 0, 0, 5, 3 ) != 52 ) {
		return false;
	}
	// Academy disables personal lead sounds. A skipped warning cannot be
	// replayed when a later penalty takes a point back off the leader.
	warnings = { };
	return warnings.Check( 10, true, 1, false, 0, false, 4, 0, 0, 5, 4 ) == 1 &&
		   warnings.Check( 3100, true, 0, false, 0, false, 3, 0, 0, 5, 3 ) == 0;
}

static constexpr bool CheckLocalClockMP( ) {
	jkx::localAnnouncementsMP_t warnings;
	return warnings.Check( 1, false, -1, false, -1, false, 0, 360000, 60000, 0, 0 ) == 0 &&
		   warnings.Check( 2, false, -1, false, -1, false, 0, 360000, 60001, 0, 0 ) == 5 &&
		   warnings.Check( 4000, false, -1, false, -1, false, 0, 360000, 300001, 5, 4 ) == 4 &&
		   warnings.Check( 8000, false, -1, false, -1, false, 0, 360000, 300002, 5, 4 ) == 1;
}

static_assert( jkx::bufferedLimitMP == 19 );
static_assert( CheckLocalWarningsMP( ) );
static_assert( CheckLocalClockMP( ) );
