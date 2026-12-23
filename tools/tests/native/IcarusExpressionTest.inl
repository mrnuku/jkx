static void TestIcarusExpressions( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 2048 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset		= AddIcarusLoopFixtureBlock( bytes, 8, ID_DECLARE, 2 );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset						= AddCameraFixtureText( bytes, offset, "CountA" );
	const int loop				= offset;
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_LOOP, 1 );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, 2.0f );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "CountA" );
	offset						= AddCameraFixtureText( bytes, offset, "+1" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_IF, 5 );
	offset						= AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset						= AddCameraFixtureText( bytes, offset, "CountA" );
	offset						= AddCameraFixtureTypedFloat( bytes, offset, TK_EQUALS, 0.0f );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, 2.0f );
	const int set				= offset;
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "SET_PARM1" );
	offset						= AddCameraFixtureText( bytes, offset, "250" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 3 );
	offset						= AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset						= AddCameraFixtureText( bytes, offset, "SET_PARM1" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_ELSE, 0 );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "CountA" );
	offset						= AddCameraFixtureText( bytes, offset, "-1" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset						= AddIcarusRunFixtureText( bytes, offset, ID_FREE, "CountA" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_DECLARE, 2 );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
	offset						= AddCameraFixtureText( bytes, offset, "GateName" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "GateName" );
	offset						= AddCameraFixtureText( bytes, offset, "arena_gate" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_USE, 3 );
	offset						= AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
	offset						= AddCameraFixtureText( bytes, offset, "GateName" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_DECLARE, 2 );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, float( TK_VECTOR ) );
	offset						= AddCameraFixtureText( bytes, offset, "GatePoint" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "GatePoint" );
	offset						= AddCameraFixtureText( bytes, offset, "1 2 3" );

	const int types[] = { TK_STRING, TK_VECTOR };
	for ( int type : types ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_IF, type == TK_STRING ? 5 : 8 );
		offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, float( type ) );
		offset = AddCameraFixtureText( bytes, offset, type == TK_STRING ? "GateName" : "GatePoint" );
		offset = AddCameraFixtureTypedFloat( bytes, offset, TK_EQUALS, 0.0f );
		if ( type == TK_STRING ) {
			offset = AddCameraFixtureText( bytes, offset, "DOOR" );
		} else {
			offset = AddCameraFixtureTypedFloat( bytes, offset, TK_VECTOR, float( TK_VECTOR ) );
			for ( int i = 1; i <= 3; ++i ) {
				offset = AddIcarusLoopFixtureNumber( bytes, offset, float( i ) );
			}
		}
		offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "match" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	}
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	char				failure[ 512 ];
	uint64_t			work  = 100000;
	icarusRunFixture_t	child = { };
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "arena_expr", &file, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ),
		   "Academy arena rejected a bounded counter loop and parameter wait" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	char		bounded[ 80 ];
	idStr::snPrintf( bounded, sizeof( bounded ), "while ( !!owner && jkxLoop%d < 2 )", loop );
	const char *const steps[] = { "owner.jkxFloatVar( \"CountA\", 0, 0 )",
								  bounded,
								  "owner.jkxTextVar( \"CountA\", 3, \"+1\" )",
								  "owner.jkxTestFloatVar( \"CountA\", 17, 2 )",
								  "owner.jkxSetScriptParm( 1, \"250\" )",
								  "owner.jkxWaitForParm( 1 )",
								  "else {",
								  "owner.jkxTextVar( \"CountA\", 3, \"-1\" )",
								  "owner.jkxFloatVar( \"CountA\", 3, 0 )",
								  "owner.jkxTextVar( \"GateName\", 1, \"\" )",
								  "owner.jkxTextVar( \"GateName\", 3, \"arena_gate\" )",
								  "owner.jkxGetTextVar( \"GateName\", 1 )",
								  "owner.jkxTextVar( \"GatePoint\", 2, \"\" )",
								  "owner.jkxTextVar( \"GatePoint\", 3, \"1 2 3\" )",
								  "owner.jkxTestTextVar( \"GateName\", 1, \"DOOR\" ) == 1",
								  "owner.jkxTestTextVar( \"GatePoint\", 2, \"1 2 3\" ) == 1" };
	for ( const char *step : steps ) {
		script = strstr( script, step );
		Check( script != NULL, step );
		if ( !script ) {
			return;
		}
		script += strlen( step );
	}

	// A numeric campaign property inside a valid IF must not fall through
	// to the user variable setter when validating a server callback.
	const char *const rejected[] = { "SET_FOLLOWDIST", "set_objective_lightside", "SET_MUSIC_STATE", "SET_PARM17" };
	for ( const char *field : rejected ) {
		int end = AddIcarusLoopFixtureBlock( bytes, set, ID_SET, 2 );
		end		= AddCameraFixtureText( bytes, end, field );
		end		= AddCameraFixtureText( bytes, end, !strcmp( field, "SET_MUSIC_STATE" ) ? "action" : "250" );
		end		= AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
		Check( view.Open( bytes, end, bspSettings_t( ), true ) && !ArenaUseScript( view, result ) &&
				   result.offset == set && result.opcode == ID_SET,
			   "Arena accepted a reserved property as a float or parameter" );
	}
}
