// Copyright (C) 2026 JKX
static bool LoadCameraFixture( const char *path, idList<unsigned char> &bytes, int maximumBytes, void *context ) {
	if ( strcmp( path, "scripts/scenes/end.rof" ) ) {
		return false;
	}
	return LoadIcarusRunFixture( "scripts/scenes/end.ibi", bytes, maximumBytes, context );
}

static void TestCameraPath( ) {
	unsigned char bytes[ 128 ]					= { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset						= AddIcarusLoopFixtureBlock( bytes, 8, 35, 2 );
	offset										= AddIcarusLoopFixtureNumber( bytes, offset, 61 );
	offset										= AddCameraFixtureText( bytes, offset, "scenes/end" );
	const char	  notes[]						= "cut fov 60\0fovzoom 60 80 500\0fovaccel 70 -2 1 800";
	unsigned char data[ 116 + sizeof( notes ) ] = { 'R', 'O', 'F', 'F' };
	PutInt( data + 4, 2 );
	PutInt( data + 8, 3 );
	PutInt( data + 12, 50 );
	PutInt( data + 16, 3 );
	for ( int i = 0; i < 3; ++i ) {
		PutFloat( data + 32 + i * 32, 1 );
		PutFloat( data + 40 + i * 32, 2 );
		PutInt( data + 44 + i * 32, i );
		PutInt( data + 48 + i * 32, 1 );
	}
	memcpy( data + 116, notes, sizeof( notes ) );
	icarusRunFixture_t	fixture = { data, sizeof( data ), 0 };
	icarusView_t		view;
	icarusTranslation_t result;
	char				failure[ 512 ];
	uint64_t			work = 4096;
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "start", &output, result, failure, work,
										  LoadCameraFixture, &fixture ),
		   "Academy camera path with cut, timed and accelerated zoom" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( script, "jkxCameraSample(" ) && strstr( script, "50, 1, '60." ) &&
			   strstr( script, "'3.000000000 0.000000000 -6.000" ) && strstr( script, "500.000" ) &&
			   strstr( script, "800.000000000, 1" ),
		   "camera cue order and reversed cumulative roll" );
	// Frame zero also references the zoom note. Camera playback only takes
	// its first string, then reads the zoom normally on frame one.
	PutInt( data + 48, 2 );
	testFile_t multiple;
	work = 4096;
	Check( WriteIcarusScriptWithRuns( view, "scenes/start", "start", &multiple, result, failure, work,
									  LoadCameraFixture, &fixture ) &&
			   multiple.bytes.Num( ) + 1 == output.bytes.Num( ) &&
			   !memcmp( multiple.bytes.Ptr( ), output.bytes.Ptr( ), multiple.bytes.Num( ) ),
		   "Academy camera must take only the first indexed note of each frame" );
	work		= 4096;
	data[ 116 ] = '?';
	Check( !WriteIcarusScriptWithRuns( view, "scenes/start", "start", NULL, result, failure, work, LoadCameraFixture,
									   &fixture ),
		   "unknown camera cue rejects the whole track" );
	testFile_t outcast;
	work = 4096;
	Check( view.Open( bytes, offset, bspSettings_t( ), false ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "start", &outcast, result, failure, work,
										  LoadCameraFixture, &fixture ),
		   "Outcast camera path" );
	outcast.bytes.Append( 0 );
	script = reinterpret_cast<const char *>( outcast.bytes.Ptr( ) );
	Check( strstr( script, "'-3.000000000 0.000000000 -6.000" ) && strstr( script, "50, 0, '0." ) &&
			   !strstr( script, "500.000" ),
		   "Outcast camera must reverse pitch and roll without Academy lens notes" );
}

static int InspectCameraPath( const char *path ) {
	FILE *file = fopen( path, "rb" );
	if ( !file ) {
		return 1;
	}
	idList<unsigned char> data;
	data.SetNum( 65536 );
	const int  length	= int( fread( data.Ptr( ), 1, data.Num( ), file ) );
	const bool complete = feof( file ) && !ferror( file );
	fclose( file );
	unsigned char bytes[ 128 ]	= { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset		= AddIcarusLoopFixtureBlock( bytes, 8, 35, 2 );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, 61 );
	offset						= AddCameraFixtureText( bytes, offset, "scenes/end" );
	icarusRunFixture_t	fixture = { data.Ptr( ), length, 0 };
	icarusView_t		view;
	icarusTranslation_t result;
	char				failure[ 512 ];
	uint64_t			work = 1024 * 1024;
	testFile_t			output;
	if ( !complete || !view.Open( bytes, offset, bspSettings_t( ), true ) ||
		 !WriteIcarusScriptWithRuns( view, "scenes/start", "start", &output, result, failure, work, LoadCameraFixture,
									 &fixture ) ) {
		return 1;
	}
	return fwrite( output.bytes.Ptr( ), 1, output.bytes.Num( ), stdout ) == size_t( output.bytes.Num( ) ) ? 0 : 1;
}
