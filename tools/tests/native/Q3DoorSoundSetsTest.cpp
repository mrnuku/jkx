// Copyright (C) 2026 JKX
#include "../../../src/tools/q3converter/Q3DoorSoundSets.h"

#include <stdio.h>
#include <stdlib.h>

using namespace q3converter;

static void CheckDoorSoundSets( bool passed, const char *message ) {
	if ( !passed ) {
		fprintf( stderr, "Raven door soundset test failed: %s\n", message );
		abort( );
	}
}

void TestRavenDoorSoundSets( ) {
	const char		   source[] = "; bmodelSet comment_only\n"
								  "ambientSet ambience\n"
								  "subWaves unrelated ignored ignored ignored\n"
								  "bmodelSet Gate; comment attached to the name\r\n"
								  "subWaves movers/doors start NULL stop fourth; ignored tail\r\n"
								  "bmodelSet gate\n"
								  "subWaves other replacement replacement replacement\n"
								  "bmodelSet incomplete\n"
								  "subWaves movers/doors start stop; no third cue\n"
								  "bmodelSet incomplete\n"
								  "subWaves other replacement replacement replacement\n"
								  "bmodelSet missing\n"
								  "bmodelSet valid\n"
								  "subWaves movers $ unexpanded null\n"
								  "bmodelSet extra header\n"
								  "subWaves other ignored ignored ignored\n"
								  "bmodelSet extra\n"
								  "subWaves other expected null stop";
	doorSoundLibrary_t library;
	CheckDoorSoundSets( library.Open( source, sizeof( source ) - 1 ), "could not read bounded text" );

	const doorSoundSet_t *gate = library.Find( "GATE" );
	CheckDoorSoundSets( gate != NULL && gate->samples[ 0 ] == "sound/movers/doors/start" &&
							gate->samples[ 1 ].IsEmpty( ) && gate->samples[ 2 ] == "sound/movers/doors/stop",
						"comments, cue order, or first case-insensitive definition changed" );
	CheckDoorSoundSets( library.Find( "incomplete" ) == NULL && library.Find( "missing" ) == NULL &&
							library.Find( "ambience" ) == NULL && library.Find( "comment_only" ) == NULL,
						"malformed, duplicate, or unrelated definitions became usable" );
	const doorSoundSet_t *literal = library.Find( "valid" );
	CheckDoorSoundSets( literal != NULL && literal->samples[ 0 ] == "sound/movers/$" &&
							literal->samples[ 1 ] == "sound/movers/unexpanded" && literal->samples[ 2 ].IsEmpty( ),
						"retail text was expanded like a console command" );
	const doorSoundSet_t *extra = library.Find( "extra" );
	CheckDoorSoundSets( extra != NULL && extra->samples[ 0 ] == "sound/other/expected",
						"a malformed header prevented the first valid header at EOF" );

	const char runner[] = "bmodelSet reactor_beam\nsubWaves movers green null stop\n"
						  "bmodelSet reactor_beam\nsubWaves effects start beam null\n";
	CheckDoorSoundSets( library.Open( runner, sizeof( runner ) - 1, true ), "could not load runner sound sets" );
	const doorSoundSet_t *beam = library.Find( "reactor_beam" );
	CheckDoorSoundSets( beam && beam->samples[ 0 ] == "sound/effects/start" &&
							beam->samples[ 1 ] == "sound/effects/beam" && beam->samples[ 2 ].IsEmpty( ),
						"campaign runner retained the obsolete reactor beam definition" );

	CheckDoorSoundSets( !library.Open( source, MAX_DOOR_SOUND_FILE_BYTES + 1 ) && library.Find( "gate" ) == NULL,
						"oversized input was accepted or an old definition survived reopen" );
}
