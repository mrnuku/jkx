// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct lagometer_t {
	static constexpr int count				= 128;
	int					 frames[ count ]	= { };
	int					 snapshots[ count ] = { };
	bool				 rateDelayed[ count ] = { };
	int					 delayedSequence	  = -1;
	unsigned			 frameHead			= 0;
	unsigned			 snapshotHead		= 0;
	int					 lastSequence		= -1;
	int					 lastFrame			= -1;
	int					 serverTime			= 0;

	constexpr void Delayed( int sequence ) {
		if ( sequence > lastSequence ) {
			delayedSequence = sequence;
		}
	}

	constexpr void Snapshot( int sequence, int time, int ping ) {
		if ( sequence <= lastSequence ) {
			return;
		}
		// CG_AddLagometerSnapshotInfo records a red column for each missed message.
		// Bound gap processing to the history still visible after a long interruption.
		if ( lastSequence >= 0 ) {
			for ( int i = 1; i < count && i < sequence - lastSequence; ++i ) {
				rateDelayed[ snapshotHead % count ] = false;
				snapshots[ snapshotHead++ % count ] = -1;
			}
		}
		// The unreliable rate marker arrives in this same snapshot, before
		// validation finishes. A rejected snapshot cannot color its successor.
		rateDelayed[ snapshotHead % count ] = sequence == delayedSequence;
		delayedSequence						= -1;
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
