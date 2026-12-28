// Copyright (C) 2026 JKX
#pragma once

class idEntity;

namespace jkx {
constexpr int ScriptTravelTime( float seconds ) {
	return seconds < 0.001f ? 1 : int( seconds * 1000.0f + 0.5f );
}

// Blocked_Mover is installed only for a damaging translation. Campaign
// scripts keep ownership of a running prop. The arena protects all pickups.
constexpr bool RemoveMoverBlocker( bool arena, bool player, bool actor, bool corpse, bool item, bool key,
								   bool running ) {
	return !player && ( !actor || corpse ) && !( item && ( arena || key ) ) && ( arena || !running );
}

void BlockedMover( idEntity &mover, idEntity *obstacle, float damage );

// Reversing back towards pos2 while returning to pos1 keeps the portal
// open. Only departure from a stationary pos1 opens it.
constexpr bool OpenScriptPortal( bool arena, bool toSecond, bool moving, bool adjust ) {
	return !arena && toSecond && !moving && adjust;
}

constexpr int RoffNoteCount( int count, bool outcast ) {
	return outcast && count > 1 ? 1 : count;
}

// Only Outcast multi_trigger issues EV_PLAY_ROFF. Server loop notes
// restart the trajectory without sending another client playback request.
constexpr bool RoffClientCues( bool arena, bool outcast, bool looped ) {
	return !arena || ( outcast && !looped );
}

constexpr bool RoffTranslate( bool academyArena, bool looped ) {
	return academyArena && !looped;
}

// G_Roff clears the last delta at the start of the final sample.
// The arena ROFF system stops on the following tick instead.
constexpr int RoffEndSample( int frames, bool arena ) {
	return arena ? frames : frames - 1;
}

constexpr bool RoffTrackValid( int frames, int interval, bool arena = false ) {
	return frames >= ( arena ? 1 : 2 ) && frames <= 512 && interval >= 50 && interval <= 1000;
}

// A train's ordinary path is autonomous, but a script can address it
// through the same ICARUS association as a dedicated script mover.
constexpr bool RoffMoverJK3MP( bool scripted, bool associated ) {
	return scripted || associated;
}

// G_ROFF_NotetrackCallback restarts the trajectory under the same PLAY task.
// Correct the remote clock when the server crosses a loop note. A loop at
// frame zero has no elapsed motion and must not send an event every tick.
constexpr bool BrushRoffChangedJK3MP( int token, int sent, bool playing, int start, int restart, int interval ) {
	return token > 0 && ( token != sent || !playing || ( interval > 0 && restart - start >= interval ) );
}

// An acknowledged brush can enter visibility after the last sample. In
// that case only the stopped pose is needed, including on interruption.
constexpr int BrushRoffBytesJK3MP( bool playing ) {
	return playing ? 3 * 4 + 1 + 4 * 12 : 2 * 12;
}

constexpr bool BrushRoffTrackJK3MP( int frames, int interval, int start, int now, int next, int looped ) {
	return RoffTrackValid( frames, interval, true ) && start >= 0 && start <= now && next >= 0 && next <= frames &&
		   ( looped == 0 || looped == 1 );
}

// Once origin2 and angles2 have been restored, another plain loop
// in the same frame starts from that restored pose too.
constexpr int RoffRestart( int pending, int request ) {
	return pending == 2 ? pending : request;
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
