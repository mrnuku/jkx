#pragma once

namespace jkx {
constexpr int ScriptTravelTime( float seconds ) {
	return seconds < 0.001f ? 1 : int( seconds * 1000.0f + 0.5f );
}

constexpr int RoffNoteCount( int count, bool outcast ) {
	return outcast && count > 1 ? 1 : count;
}

constexpr bool RoffTranslate( bool academyArena, bool looped ) {
	return academyArena && !looped;
}

// G_Roff clears the last delta at the start of the final sample.
// The arena ROFF system stops on the following tick instead.
constexpr int RoffEndSample( int frames, bool arena ) {
	return arena ? frames : frames - 1;
}

constexpr bool RoffTrackValid( int frames, int interval ) {
	return frames >= 2 && frames <= 512 && interval >= 50 && interval <= 1000;
}

constexpr int RoffLoop( const char *note ) {
	if ( note[ 0 ] != 'l' || note[ 1 ] != 'o' || note[ 2 ] != 'o' || note[ 3 ] != 'p' ) {
		return 0;
	}
	if ( note[ 4 ] == ' ' ) {
		return 2;
	}
	return note[ 4 ] == '\0' ? 1 : 0;
}
} // namespace jkx
