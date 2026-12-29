// Copyright (C) 2026 JKX
// CG_RoffNotetrackCallback allows a cut and a lens command on one frame.
struct cameraNote_t {
	bool  cut		  = false;
	bool  accelerated = false;
	float values[ 4 ] = { };
};

static bool ReadCameraNote( const char *text, cameraNote_t &note ) {
	if ( !strcmp( text, "cut" ) ) {
		note.cut = true;
		return true;
	}
	if ( strstr( text, "cut " ) == text ) {
		note.cut = true;
		text += 4;
	}
	int fields;
	if ( strstr( text, "fov " ) == text ) {
		fields = 1;
		text += 4;
	} else if ( strstr( text, "fovzoom " ) == text ) {
		fields = 3;
		text += 8;
	} else if ( strstr( text, "fovaccel " ) == text ) {
		note.accelerated = true;
		fields			 = 4;
		text += 9;
	} else {
		return false;
	}
	for ( int i = 0; i < fields; ++i ) {
		char	   *end;
		const float value = strtof( text, &end );
		if ( end == text || !( value >= -600000 && value <= 600000 ) || ( *end && *end != ' ' && *end != '\t' ) ) {
			return false;
		}
		note.values[ i ] = value;
		text			 = end + strspn( end, " \t" );
	}
	if ( fields == 1 ) {
		note.values[ 1 ] = note.values[ 0 ];
	} else if ( fields == 3 ) {
		note.values[ 3 ] = note.values[ 2 ];
		note.values[ 2 ] = 0;
	}
	return !*text && note.values[ 0 ] >= 1 && note.values[ 0 ] <= 179 && note.values[ 3 ] >= 0 &&
		   ( note.accelerated || ( note.values[ 1 ] >= 1 && note.values[ 1 ] <= 179 ) );
}

static bool WriteCameraPath( const icarusView_t &script, const icarusInstruction_t &instruction,
							 const runBinding_t &root, idFile *file, icarusTranslation_t &result, bool taskBody ) {
	icarusMember_t name;
	char		   path[ 512 ];
	if ( root.arenaUse || !root.load || !root.work || instruction.memberCount != 2 ||
		 !script.ReadMember( instruction, 1, name ) || !CanonicalIcarusPath( name.Text( ), path ) ) {
		return false;
	}
	// Use the same portable relative path checks as RUN, then select the ROFF.
	const size_t length = strlen( path ) - 4;
	if ( !strcmp( path + length - 4, ".rof.ibi" ) ) {
		path[ length ] = '\0';
	} else {
		memcpy( path + length, ".rof", 5 );
	}
	const int			  limit = 20 + ROFF_FLIGHT_LIMIT * 32 + ROFF_NOTE_BYTES;
	idList<unsigned char> bytes;
	flightClip_t		  clip;
	if ( !root.load( path, bytes, limit, root.loadContext ) || uint64_t( bytes.Num( ) ) > *root.work ||
		 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip, true ) ) {
		return false;
	}
	*root.work -= bytes.Num( );
	int next = 0;
	for ( int i = 0; i < clip.frameCount; ++i ) {
		cameraNote_t note;
		if ( script.AcademySource( ) && next < clip.notes.Num( ) && clip.notes[ next ].frame == i ) {
			// CGCam_Roff reads only mStartNote. A cut and lens change share
			// one command string, unlike G_Roff's per-frame list of prop cues.
			if ( !ReadCameraNote( clip.notes[ next++ ].text, note ) ) {
				return false;
			}
			while ( next < clip.notes.Num( ) && clip.notes[ next ].frame == i ) {
				++next;
			}
		}
		// Both CGCam_Roff implementations reverse roll. Outcast also
		// negates pitch. The native camera consumes cumulative offsets.
		const float *p = clip.samples[ i + 1 ];
		char		 line[ 384 ];
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( !sys.jkxCameraSample( '%.9f %.9f %.9f', '%.9f %.9f %.9f', %d, %d, '%.9f %.9f %.9f', "
						 "%.9f, %d ) ) { return%s; }\n",
						 p[ 0 ], p[ 1 ], p[ 2 ], script.AcademySource( ) ? p[ 3 ] : -p[ 3 ], p[ 4 ], -p[ 5 ],
						 i ? 0 : clip.milliseconds, int( note.cut ), note.values[ 0 ], note.values[ 1 ],
						 note.values[ 2 ], note.values[ 3 ], int( note.accelerated ), taskBody ? " 0" : "" );
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	return true;
}
