// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Announcements.h"

static_assert( jkx::FlagClipMP( 39, true ) == 47 && jkx::FlagClipMP( 40, true ) == 48 );
static_assert( jkx::FlagClipMP( 41, true ) == 49 && jkx::FlagClipMP( 42, true ) == 50 );
static_assert( jkx::FlagClipMP( 40, false ) == 40 && jkx::FlagClipMP( 42, false ) == 42 );
static_assert( jkx::FlagClipMP( 38, true ) == 38 && jkx::FlagClipMP( 43, true ) == 43 );

static constexpr bool X7BufferedSoundMP( ) {
	jkx::bufferedAnnouncementsMP_t queue;
	if ( queue.Ready( 0, false ) || !queue.Ready( 1, false ) ) {
		return false;
	}
	queue.Played( 50 );
	return !queue.Ready( 800, false ) && queue.Ready( 801, false ) && !queue.Ready( 801, true );
}

static constexpr bool X7LocalAnnouncementMP( ) {
	jkx::localAnnouncementsMP_t local;
	// Cold baseline and a changed POV cannot inherit a lost-lead cue.
	if ( local.Observe( 1, 0, 100, false, 0, false, 5, 0, 0, 0, 5 ) ||
		 local.Observe( 2, 0, 120, false, 1, false, 4, 0, 0, 0, 5 ) ||
		 local.Observe( 2, 0, 140, false, 0, false, 6, 0, 0, 0, 6 ) != 51 ||
		 local.Observe( 2, 0, 3140, false, 1, false, 6, 0, 0, 0, 7 ) ||
		 local.Observe( 2, 0, 3141, false, 1, false, 6, 0, 0, 0, 7 ) ) {
		return false;
	}
	// A new limit can cross the minute threshold, but the edit cannot
	// replay the previous frag warning or bypass its strict cooldown.
	return local.Observe( 2, 0, 4000, true, 0, false, 7, 600000, 70000, 9, 7 ) == 2 &&
		   !local.Observe( 2, 0, 7000, true, 0, false, 7, 120000, 73000, 9, 7 ) &&
		   local.Observe( 2, 0, 7001, true, 0, false, 7, 120000, 73001, 9, 7 ) == 4 &&
		   !local.Observe( 2, 0, 10002, true, 0, false, 7, 120000, 76002, 9, 7 );
}

static_assert( X7BufferedSoundMP( ) );
static_assert( X7LocalAnnouncementMP( ) );
static_assert( jkx::BufferedClipMP( 1 ) && jkx::BufferedClipMP( 32 ) && jkx::BufferedClipMP( 42 ) );
static_assert( jkx::BufferedClipMP( 46 ) && jkx::BufferedClipMP( 52 ) );
static_assert( !jkx::BufferedClipMP( 4 ) && jkx::BufferedClipMP( 6 ) && jkx::BufferedClipMP( 10 ) &&
			   !jkx::BufferedClipMP( 38 ) );
