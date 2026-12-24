#pragma once

namespace jkx {
struct lagometer_t {
	static constexpr int count				= 128;
	int					 frames[ count ]	= { };
	int					 snapshots[ count ] = { };
	unsigned			 frameHead			= 0;
	unsigned			 snapshotHead		= 0;
	int					 lastSequence		= -1;
	int					 lastFrame			= -1;
	int					 serverTime			= 0;

	constexpr void Snapshot( int sequence, int time, int ping ) {
		if ( sequence <= lastSequence ) {
			return;
		}
		// CG_AddLagometerSnapshotInfo records a red column for each missed message.
		// Bound gap processing to the history still visible after a long interruption.
		if ( lastSequence >= 0 ) {
			for ( int i = 1; i < count && i < sequence - lastSequence; ++i ) {
				snapshots[ snapshotHead++ % count ] = -1;
			}
		}
		snapshots[ snapshotHead++ % count ] = ping;
		lastSequence						= sequence;
		serverTime							= time;
	}

	constexpr void Frame( int frame, int time ) {
		if ( frame != lastFrame && lastSequence >= 0 ) {
			frames[ frameHead++ % count ] = time - serverTime;
			lastFrame					  = frame;
		}
	}
};

inline lagometer_t &LagometerMP( ) {
	static lagometer_t samples;
	return samples;
}
}
