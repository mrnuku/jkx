#pragma once

namespace jkx {
// Raven's MAX_SOUNDBUFFER uses matching input/output cursors for empty,
// leaving nineteen usable entries. Discard the oldest before reusing a slot.
constexpr int bufferedLimitMP = 19;

struct localAnnouncementsMP_t {
	int next	= 0;
	int minutes = 0;
	int frags	= 0;
	int viewer	= -1;
	int team	= -1;

	// Positive numbers are the 40MOM suffixes in both announcer banks.
	constexpr int Check( int now, bool academy, int previousRank, bool wasTied, int rank, bool tied, int score,
						 int length, int elapsed, int limit, int highScore ) {
		if ( now <= next ) {
			return 0;
		}
		// Academy comments out personal lead changes. Outcast keeps ties
		// silent and avoids a loss taunt when a player has just joined.
		int cue = 0;
		if ( !academy && rank >= 0 && previousRank >= 0 ) {
			if ( rank == 0 && !tied && ( previousRank != 0 || wasTied ) ) {
				cue = 51;
			} else if ( rank > 0 && previousRank == 0 && score > 0 ) {
				cue = 52;
			}
		}
		if ( !cue && length > 0 ) {
			const int remaining = length - elapsed;
			if ( remaining < -2000 ) {
				minutes = 7;
			} else if ( minutes < 3 && remaining < 60000 ) {
				minutes = 3;
				cue		= 4;
			} else if ( !minutes && length > 300000 && remaining < 300000 ) {
				minutes = 1;
				cue		= 5;
			}
		}
		if ( !cue && limit > 0 ) {
			const int remaining = limit - highScore;
			if ( frags < 7 && remaining == 1 ) {
				frags = 7;
				cue	  = 1;
			} else if ( frags < 3 && limit > 2 && remaining == 2 ) {
				frags = 3;
				cue	  = 2;
			} else if ( !frags && limit > 3 && remaining == 3 ) {
				frags = 1;
				cue	  = 3;
			}
		}
		if ( cue ) {
			next = now + 3000;
		}
		return cue;
	}
};
}
