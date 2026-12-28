// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Lagometer.h"

static constexpr bool LagHistoryMP( ) {
	jkx::lagometer_t samples;
	samples.Snapshot( 15, 100, 54 );
	samples.Frame( 1, 95 );
	samples.Frame( 1, 101 );
	samples.Snapshot( 18, 140, 55 );
	samples.Snapshot( 18, 200, 80 );
	samples.Frame( 2, 146 );
	if ( samples.frameHead != 2 || samples.frames[ 0 ] != -5 || samples.frames[ 1 ] != 6 || samples.snapshotHead != 4 ||
		 samples.snapshots[ 0 ] != 54 || samples.snapshots[ 1 ] != -1 || samples.snapshots[ 2 ] != -1 ||
		 samples.snapshots[ 3 ] != 55 ) {
		return false;
	}
	samples.Snapshot( 99999, 500, 300 );
	return samples.snapshotHead == 132 && samples.snapshots[ 3 ] == 300 && samples.snapshots[ 4 ] == -1;
}

static_assert( LagHistoryMP( ) );
