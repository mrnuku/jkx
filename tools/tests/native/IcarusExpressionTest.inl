// Copyright (C) 2026 JKX
static void TestIcarusEnemyCondition( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = 8;
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_IF, 5 );
		offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
		offset = AddCameraFixtureText( bytes, offset, "SET_ENEMY" );
		offset = AddCameraFixtureTypedFloat( bytes, offset, i ? TK_NOT : TK_EQUALS, 0.0f );
		offset = AddCameraFixtureText( bytes, offset, "relay" );
		offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "matched" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	}
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
				   ( mode != 2 || ArenaUseScript( view, result ) ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "sender", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ),
			   "Runner enemy comparison rejected" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "owner.jkxTestTextVar( \"SET_ENEMY\", 1, \"relay\" ) == 1" ) &&
				   strstr( script, "owner.jkxTestTextVar( \"SET_ENEMY\", 1, \"relay\" ) == 0" ),
			   "Missing enemy must fail both comparisons" );
	}
}

static void TestIcarusMapBehaviorSources( const unsigned char *reader, int length, int mode ) {
	using namespace ravenIcarus;
	unsigned char writer[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end			= AddIcarusLoopFixtureBlock( writer, 8, ID_SET, 2 );
	end							= AddCameraFixtureText( writer, end, "SET_PARM2" );
	end							= AddCameraFixtureText( writer, end, "scenes/unrelated" );
	end							= AddIcarusLoopFixtureBlock( writer, end, ID_SET, 2 );
	end							= AddCameraFixtureText( writer, end, "Set_Parm1" );
	end							= AddCameraFixtureText( writer, end, "Scenes/Arrival" );

	icarusBehaviorSources_t sources = { };
	idDict					programs;
	icarusView_t			view;
	icarusTranslation_t		result;
	icarusRunFixture_t		child = { };
	char					failure[ 512 ];
	char					path[ 512 ];
	uint64_t				work = 100000;
	testFile_t				file;
	Check( view.Open( writer, end, bspSettings_t( ), mode != 0 ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/writer", "writer", &file, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2, NULL,
										  &programs, &sources ) &&
			   sources.values.Num( ) == 2 && !sources.getters.Num( ) && NextBehaviorProgram( sources, path, work ) &&
			   !*path,
		   "Writer-only root failed to retain assignments for later map scripts" );

	// A failing sink must leave the prior map scan intact even though both
	// GET expressions were parsed and their script body was emitted in memory.
	testFile_t failed;
	failed.quota = 0;
	Check( view.Open( reader, length, bspSettings_t( ), mode != 0 ) &&
			   !WriteIcarusScriptWithRuns( view, "scenes/failed", "failed", &failed, result, failure, work,
										   LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2, NULL,
										   &programs, &sources ) &&
			   result.writeFailed && programs.GetNumKeyVals( ) == 1 && sources.values.Num( ) == 2 &&
			   !sources.getters.Num( ),
		   "Failed script published map bindings or dynamic sources" );
	Check( WriteIcarusScriptWithRuns( view, "scenes/reader", "reader", &file, result, failure, work,
									  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2, NULL,
									  &programs, &sources ) &&
			   !child.loads && sources.getters.Num( ) == 2 && sources.values.Num( ) == 3 &&
			   programs.FindKey( "__dynamic" ) && !programs.FindKey( "scripts/scenes/end.ibi" ),
		   "Map-level GET invoked the eager child linker or omitted an assignment" );
	icarusBehaviorSources_t limited	  = sources;
	uint64_t				exhausted = 0;
	Check( !NextBehaviorProgram( limited, path, exhausted ), "Map-level GET ignored the work limit" );
	bool arrival = false;
	bool finish	 = false;
	for ( int i = 0; i < 2; ++i ) {
		Check( NextBehaviorProgram( sources, path, work ), "Map-level GET scan exhausted its budget" );
		arrival |= !strcmp( path, "scripts/scenes/arrival.ibi" );
		finish |= !strcmp( path, "scripts/scenes/end.ibi" );
	}
	Check( arrival && finish && NextBehaviorProgram( sources, path, work ) && !*path,
		   "A later GET missed a prior root assignment or linked an unrelated script" );

	// A separate writer can copy an earlier parm into an already scanned
	// register. A cycle is a finite set of possible values, not a RUN loop.
	unsigned char copies[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	end							 = 8;
	auto copy					 = [ & ]( const char *destination, int type, const char *source ) {
		end = AddIcarusLoopFixtureBlock( copies, end, ID_SET, 4 );
		end = AddCameraFixtureText( copies, end, destination );
		end = AddCameraFixtureTypedFloat( copies, end, ID_GET, float( ID_GET ) );
		end = AddIcarusLoopFixtureNumber( copies, end, float( type ) );
		end = AddCameraFixtureText( copies, end, source );
	};
	copy( "UseProgram", TK_STRING, "SET_PARM9" );
	copy( "set_parm9", TK_STRING, "Alias" );
	copy( "Alias", TK_STRING, "UseProgram" );
	copy( "Alias", TK_STRING, "Set_Parm2" );
	copy( "alias", TK_STRING, "SET_PARM4" );
	copy( "SET_PARM10", TK_FLOAT, "Count" );
	copy( "Where", TK_VECTOR, "SET_ORIGIN" );
	testFile_t copyFile;
	Check( view.Open( copies, end, bspSettings_t( ), mode != 0 ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/copies", "copies", &copyFile, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2, NULL,
										  &programs, &sources ),
		   "Typed register copies rejected" );
	copyFile.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( copyFile.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxTextVar( \"UseProgram\", 5, \"SET_PARM9\" )" ) &&
			   strstr( script, "owner.jkxTextVar( \"set_parm9\", 5, \"Alias\" )" ) &&
			   strstr( script, "owner.jkxTextVar( \"SET_PARM10\", 4, \"Count\" )" ) &&
			   strstr( script, "owner.jkxTextVar( \"Where\", 6, \"SET_ORIGIN\" )" ),
		   "Copied operand lost the GET type or source name" );
	Check( NextBehaviorProgram( sources, path, work ) && !strcmp( path, "scripts/scenes/unrelated.ibi" ) &&
			   NextBehaviorProgram( sources, path, work ) && !*path && sources.getters.Num( ) == 5,
		   "Transitive callback lookup repeated a cycle, folded register case or missed a prior root" );

	// Target strings may originate outside the script graph. A delayed
	// callback consumes the receiver's current target at SET time.
	const char text[] =
		"{ classname worldspawn }\n"
		"{ classname target_scriptrunner target Scenes/Late targetname Scenes/Arrival target2 Scenes/Extra }\n";
	idList<unsigned char>	bytes = EntityFixture( text, sizeof( text ) );
	bspView_t				bsp;
	entityView_t			entities;
	icarusBehaviorSources_t external = { };
	testFile_t				externalFile;
	end = 8;
	copy( "SET_DELAYEDSCRIPT", TK_STRING, "set_target" );
	copy( "SET_USESCRIPT", TK_STRING, "nameRegister" );
	copy( "nameRegister", TK_STRING, "SET_TARGETNAME" );
	if ( mode != 2 ) {
		copy( "SET_USESCRIPT", TK_STRING, "SET_TARGET2" );
	}
	work = 100000;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ) &&
			   CollectBehaviorParameters( entities, external.values, work ) &&
			   view.Open( copies, end, bspSettings_t( ), mode != 0 ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/external", "external", &externalFile, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2, NULL,
										  &programs, &external ),
		   "Target-fed delayed callback rejected" );
	externalFile.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( externalFile.bytes.Ptr( ) ),
				   "owner.jkxSetScriptField( \"SET_DELAYEDSCRIPT\", \"GET:set_target\" )" ) &&
			   NextBehaviorProgram( external, path, work ) && !strcmp( path, "scripts/scenes/late.ibi" ) &&
			   ( mode == 2 ||
				 ( NextBehaviorProgram( external, path, work ) && !strcmp( path, "scripts/scenes/extra.ibi" ) ) ) &&
			   NextBehaviorProgram( external, path, work ) && !strcmp( path, "scripts/scenes/arrival.ibi" ) &&
			   NextBehaviorProgram( external, path, work ) && !*path,
		   "External callback lookup lost a target edge or followed an unreadable target" );
}

static void TestBehaviorParameters( ) {
	const char text[]			  = "{ classname worldspawn }\n"
									"{ classname target_scriptrunner PARM16 Scenes/Finish parm16 ignored parm17 no "
									"parm1 \"\" parm3 abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789ab }\n";
	idList<unsigned char>	bytes = EntityFixture( text, sizeof( text ) );
	bspView_t				bsp;
	entityView_t			entities;
	icarusBehaviorSources_t sources;
	uint64_t				work = 10000;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ) &&
			   CollectBehaviorParameters( entities, sources.values, work ) && sources.values.Num( ) == 2 &&
			   strlen( sources.values[ 0 ].value ) == 63,
		   "Map behavior parameter bounds or duplicate precedence changed" );
	char path[ 512 ];
	sources.getters.Append( "set_parm16" );
	Check( NextBehaviorProgram( sources, path, work ) && !strcmp( path, "scripts/scenes/finish.ibi" ) &&
			   NextBehaviorProgram( sources, path, work ) && !*path,
		   "Sparse map parameter did not resolve exactly once" );
	icarusBehaviorValue_t &late = sources.values.Alloc( );
	late.name					= "SET_PARM16";
	late.value					= "scenes/late";
	Check( NextBehaviorProgram( sources, path, work ) && !strcmp( path, "scripts/scenes/late.ibi" ) &&
			   NextBehaviorProgram( sources, path, work ) && !*path,
		   "New handler assignment replayed old map parameters" );
}

static void TestIcarusDynamicUseScript( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ]	  = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset		  = AddIcarusLoopFixtureBlock( bytes, 8, ID_DECLARE, 2 );
	offset						  = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
	offset						  = AddCameraFixtureText( bytes, offset, "UseProgram" );
	offset						  = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						  = AddCameraFixtureText( bytes, offset, "UseProgram" );
	offset						  = AddCameraFixtureText( bytes, offset, "Scenes/End" );
	unsigned char callback[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const int	  length		  = AddIcarusRunFixtureText( callback, 8, ID_USE, "done" );
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 4 );
		offset = AddCameraFixtureText( bytes, offset, "SET_USESCRIPT" );
		offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
		offset = AddCameraFixtureText( bytes, offset, i ? "UseProgram" : "SET_PARM1" );
	}
	// Complete IBI framing, but the GET lacks the name of the source field.
	unsigned char bad[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  malformed	 = AddIcarusLoopFixtureBlock( bad, 8, ID_SET, 3 );
	malformed				 = AddCameraFixtureText( bad, malformed, "SET_USESCRIPT" );
	malformed				 = AddCameraFixtureTypedFloat( bad, malformed, ID_GET, float( ID_GET ) );
	malformed				 = AddIcarusLoopFixtureNumber( bad, malformed, float( TK_STRING ) );
	for ( int mode = 0; mode < 3; ++mode ) {
		TestIcarusMapBehaviorSources( bytes, offset, mode );
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { callback, length, 0 };
		idDict				programs;
		Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
				   ( mode != 2 || ArenaUseScript( view, result ) ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "dispatch", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2, NULL,
											  &programs ),
			   "Dynamic use-script GET rejected" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "owner.jkxSetScriptField( \"SET_USESCRIPT\", \"GET:SET_PARM1\" )" ) &&
				   strstr( script, "owner.jkxSetScriptField( \"SET_USESCRIPT\", \"GET:UseProgram\" )" ) &&
				   programs.FindKey( "__dynamic" ) && child.loads == 1 &&
				   !strcmp( programs.GetString( "scripts/scenes/end.ibi" ),
							mode ? "jk3::icarus_dispatch_run_1" : "icarus_dispatch_run_1" ) &&
				   !strcmp( programs.GetString( "scripts/scenes/start.ibi" ),
							mode ? "jk3::icarus_dispatch" : "icarus_dispatch" ),
			   "Dynamic use-script GET lost the source variable or canonical program binding" );
		testFile_t invalid;
		work = 100000;
		idDict rejectedPrograms;
		Check( view.Open( bad, malformed, bspSettings_t( ), mode != 0 ) &&
				   !WriteIcarusScriptWithRuns( view, "scenes/start", "invalid", &invalid, result, failure, work,
											   LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2, NULL,
											   &rejectedPrograms ),
			   "Malformed use-script GET accepted" );
	}
}

static void TestIcarusBehaviorNames( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 1536 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const char	 *fields[]		= { "SET_DELAYEDSCRIPT", "SET_USESCRIPT" };
	const char	 *literals[]	= { "BS_DEFAULT", "NULL", "default", "NONE" };
	int			  offset		= 8;
	for ( const char *field : fields ) {
		for ( const char *literal : literals ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
			offset = AddCameraFixtureText( bytes, offset, field );
			offset = AddCameraFixtureText( bytes, offset, literal );
		}
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 4 );
	offset = AddCameraFixtureText( bytes, offset, "SET_USESCRIPT" );
	offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
	offset = AddCameraFixtureText( bytes, offset, "SET_DELAYEDSCRIPT" );
	for ( const char *field : fields ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_IF, 5 );
		offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
		offset = AddCameraFixtureText( bytes, offset, field );
		offset = AddCameraFixtureTypedFloat( bytes, offset, TK_EQUALS, 0.0f );
		offset = AddCameraFixtureText( bytes, offset, "NONE" );
		offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "matched" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	}
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
				   ( mode != 2 || ArenaUseScript( view, result ) ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "names", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ) &&
				   !child.loads,
			   "Behavior name assignment or getter treated as a script dependency" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "owner.jkxSetScriptField( \"SET_USESCRIPT\", \"GET:SET_DELAYEDSCRIPT\" )" ) &&
				   strstr( script, "owner.jkxTestTextVar( \"SET_USESCRIPT\", 1, \"NONE\" ) == 1" ) &&
				   strstr( script, "owner.jkxTestTextVar( \"SET_DELAYEDSCRIPT\", 1, \"NONE\" ) == 1" ),
			   "Behavior source-name GET did not reach the runtime receiver" );
		for ( const char *field : fields ) {
			char expected[ 128 ];
			idStr::snPrintf( expected, sizeof( expected ), "owner.jkxSetScriptField( \"%s\", \"\" )", field );
			Check( strstr( script, expected ) != NULL, "NULL behavior did not clear the callback" );
			for ( const char *literal : literals ) {
				idStr::snPrintf( expected, sizeof( expected ), "owner.setKey( \"scriptName_%s\", \"%s\" )", field,
								 literal );
				Check( ( strstr( script, expected ) != NULL ) == ( strcmp( literal, "NULL" ) != 0 ),
					   "Behavior getter lost the original spelling or retained a NULL name" );
			}
		}
	}
}

static void TestIcarusRetarget( ) {
	using namespace ravenIcarus;
	const char *const pairs[][ 2 ]	= { { "SET_TARGET", "SET_PARM1" },			 { "SET_TARGET2", "SET_TARGET" },
										{ "SET_PAINTARGET", "alias" },			 { "SET_REMOVE_TARGET", "SET_CAPTURE" },
										{ "SET_TARGETNAME", "SET_WATCHTARGET" }, { "SET_TARGET", "SET_ENEMY" },
										{ "SET_TARGET", "SET_USESCRIPT" } };
	unsigned char	  bytes[ 2048 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int				  offset		= 8;
	for ( const auto &pair : pairs ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 4 );
		offset = AddCameraFixtureText( bytes, offset, pair[ 0 ] );
		offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
		offset = AddCameraFixtureText( bytes, offset, pair[ 1 ] );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset = AddCameraFixtureText( bytes, offset, "SET_TARGET" );
	offset = AddCameraFixtureText( bytes, offset, "GET:SET_PARM1" );
	for ( bool academy : { false, true } ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy ) &&
				   WriteIcarusScript( view, "retarget", &file, result ),
			   "campaign retarget GET" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		for ( const auto &pair : pairs ) {
			char expected[ 96 ];
			idStr::snPrintf( expected, sizeof( expected ), "owner.jkxSetScriptField( \"GET:%s\", \"%s\" )", pair[ 0 ],
							 pair[ 1 ] );
			Check( strstr( script, expected ) != NULL, "campaign GET must evaluate on executing receiver" );
		}
		Check( strstr( script, "owner.jkxSetScriptField( \"SET_TARGET\", \"GET:SET_PARM1\" )" ) != NULL,
			   "literal target must not become GET" );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_SET, 4 );
	offset = AddCameraFixtureText( bytes, offset, "SET_TARGET" );
	offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset = AddCameraFixtureText( bytes, offset, "SET_TARGETNAME" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && !WriteIcarusScript( view, "retarget", &file, result ),
		   "retarget rejected non-string GET" );
}

static void TestIcarusSceneComparison( ) {
	using namespace ravenIcarus;
	const char *const targets[]		= { "SET_TARGET",		 "SET_TARGET2",		"SET_TARGETNAME",
										"SET_REMOVE_TARGET", "SET_PAINTARGET",	"SET_CAMERA_GROUP",
										"SET_CAPTURE",		 "SET_WATCHTARGET", "SET_LOOK_TARGET" };
	const char *const fields[]		= { "SET_STARTFRAME",
										"SET_ENDFRAME",
										"SET_ANIMFRAME",
										"SET_LOOP_ANIM",
										"SET_INVISIBLE",
										"SET_WAIT",
										"SET_DELAYSCRIPTTIME",
										"SET_DONTSHOOT",
										"SET_DONTFIRE",
										"SET_ALT_FIRE",
										"SET_USE_CP_NEAREST",
										"SET_SHADER_ANIM",
										"SET_DISABLE_SHADER_ANIM",
										"SET_FOLLOWDIST",
										"SET_PLAYER_USABLE",
										"SET_MISSIONSTATUSTIME" };
	unsigned char	  bytes[ 4096 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int				  offset		= 8;
	offset							= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset							= AddCameraFixtureText( bytes, offset, "SET_MISSIONSTATUSTIME" );
	offset							= AddIcarusLoopFixtureNumber( bytes, offset, -250.0f );
	for ( const char *target : targets ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_IF, 5 );
		offset = AddCameraFixtureText( bytes, offset, "relay" );
		offset = AddCameraFixtureTypedFloat( bytes, offset, TK_NOT, 0.0f );
		offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
		offset = AddCameraFixtureText( bytes, offset, target );
		offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "matched" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	}
	for ( const char *field : fields ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_IF, 7 );
		for ( const char *operand : { field, "SET_COUNT" } ) {
			if ( operand != field ) {
				offset = AddCameraFixtureTypedFloat( bytes, offset, TK_EQUALS, 0.0f );
			}
			offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
			offset = AddCameraFixtureText( bytes, offset, operand );
		}
		offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "matched" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	}
	for ( bool academy : { false, true } ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy ) &&
				   WriteIcarusScript( view, "scene_query", &file, result ),
			   "campaign scene GET pair" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "owner.jkxSetScriptField( \"SET_MISSIONSTATUSTIME\", \"-250.000000\" )" ) != NULL,
			   "campaign mission status timer preserves signed milliseconds" );
		for ( const char *target : targets ) {
			char expected[ 96 ];
			idStr::snPrintf( expected, sizeof( expected ), "owner.jkxTestTextVar( \"%s\", 1, \"relay\" ) == 0",
							 target );
			Check( strstr( script, expected ) != NULL, "campaign target comparison lost receiver or failed GET" );
		}
		for ( const char *field : fields ) {
			char expected[ 96 ];
			idStr::snPrintf( expected, sizeof( expected ), "owner.jkxCompareActorValues( \"%s\", 17, \"SET_COUNT\" )",
							 field );
			Check( strstr( script, expected ) != NULL, "scene GET compared as a map variable" );
		}
	}
}

// A retained group installed by an earlier callback may FLUSH the task's
// return chain. A normal return must still run both tails in source order.
static void TestIcarusInsertedRunReturn( ) {
	using namespace ravenIcarus;
	unsigned char root[ 256 ]  = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end		   = AddIcarusLoopFixtureBlock( root, 8, ID_AFFECT, 2 );
	end						   = AddCameraFixtureText( root, end, "guard" );
	end						   = AddIcarusLoopFixtureNumber( root, end, float( TYPE_INSERT ) );
	end						   = AddIcarusRunFixtureText( root, end, ID_RUN, "scenes/end" );
	end						   = AddIcarusRunFixtureText( root, end, ID_USE, "callerTail" );
	end						   = AddIcarusLoopFixtureBlock( root, end, ID_BLOCK_END, 0 );
	unsigned char child[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  length	   = AddIcarusRunFixtureText( child, 8, ID_DO, "retained" );
	length					   = AddIcarusRunFixtureText( child, length, ID_USE, "childTail" );
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		char				failure[ 512 ];
		uint64_t			work   = 100000;
		icarusRunFixture_t	source = { child, length, 0 };
		Check( view.Open( root, end, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "inserted", &file, result, failure, work,
											  LoadIcarusRunFixture, &source, NULL, NULL, false, false, mode == 2 ),
			   "Inserted RUN with a retained DO was rejected" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *body   = strstr( script, "void icarus_inserted_affect_8( entity owner ) {" );
		const char *stop   = body ? strstr( body, "if ( !owner.jkxCallTask( \"retained\", 0 ) ) { return; }" ) : NULL;
		const char *first  = stop ? strstr( stop, "owner.useNamedTarget( \"childTail\"" ) : NULL;
		const char *second = first ? strstr( first, "owner.useNamedTarget( \"callerTail\"" ) : NULL;
		Check( second && IcarusBodyContains( body, "owner.useNamedTarget( \"callerTail\"" ),
			   "RUN swallowed the receiver's task failure or FLUSH before returning to the caller" );
	}
}

static void TestIcarusReceiverWait( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end		   = 8;
	for ( const char *name : { "SET_WAIT", "SET_COUNT", "SET_PARM4" } ) {
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_WAIT, 3 );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
		end = AddIcarusLoopFixtureNumber( bytes, end, float( TK_FLOAT ) );
		end = AddCameraFixtureText( bytes, end, name );
	}
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		char				failure[ 512 ];
		uint64_t			work   = 100000;
		icarusRunFixture_t	source = { };
		Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "receiver_wait", &file, result, failure, work,
											  LoadIcarusRunFixture, &source, NULL, NULL, false, false, mode == 2 ),
			   "Receiver WAIT GET rejected" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "owner.jkxWaitForVariable( \"SET_WAIT\" )" ) &&
				   strstr( script, "owner.jkxWaitForVariable( \"SET_COUNT\" )" ) &&
				   strstr( script, "owner.jkxWaitForParm( 4 )" ),
			   "WAIT lost live receiver reads or sparse parameter handling" );
	}
}

static void TestIcarusActorBehaviorNames( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 4096 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end			= 8;
	for ( const char *name : { "BS_DEFAULT", "NONE", "default", "NULL", "Scenes/End" } ) {
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 2 );
		end = AddCameraFixtureText( bytes, end, "SET_PARM2" );
		end = AddCameraFixtureText( bytes, end, name );
	}
	for ( const char *name : { "Scenes/End", "NULL" } ) {
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 2 );
		end = AddCameraFixtureText( bytes, end, "SET_PAINSCRIPT" );
		end = AddCameraFixtureText( bytes, end, name );
	}
	end							   = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 2 );
	end							   = AddCameraFixtureText( bytes, end, "SET_SPAWNSCRIPT" );
	end							   = AddCameraFixtureText( bytes, end, "Scenes/End" );
	const char *const pairs[][ 2 ] = { { "SET_PAINSCRIPT", "SET_PARM2" },
									   { "SET_USESCRIPT", "SET_PAINSCRIPT" },
									   { "SET_DEATHSCRIPT", "SET_USESCRIPT" },
									   { "SET_MINDTRICKSCRIPT", "SET_DEATHSCRIPT" } };
	for ( const auto &pair : pairs ) {
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
		end = AddCameraFixtureText( bytes, end, pair[ 0 ] );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
		end = AddIcarusLoopFixtureNumber( bytes, end, float( TK_STRING ) );
		end = AddCameraFixtureText( bytes, end, pair[ 1 ] );
	}
	end							  = AddIcarusLoopFixtureBlock( bytes, end, ID_IF, 5 );
	end							  = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
	end							  = AddIcarusLoopFixtureNumber( bytes, end, float( TK_STRING ) );
	end							  = AddCameraFixtureText( bytes, end, "SET_DEATHSCRIPT" );
	end							  = AddCameraFixtureTypedFloat( bytes, end, TK_EQUALS, 0.0f );
	end							  = AddCameraFixtureText( bytes, end, "Scenes/End" );
	end							  = AddIcarusRunFixtureText( bytes, end, ID_USE, "matched" );
	end							  = AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
	unsigned char callback[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const int	  length		  = AddIcarusRunFixtureText( callback, 8, ID_USE, "finished" );
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		char				failure[ 512 ];
		uint64_t			work   = 100000;
		icarusRunFixture_t	source = { callback, length, 0 };
		idDict				programs;
		Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) &&
				   ( mode != 2 || ArenaUseScript( view, result ) ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "callbacks", &file, result, failure, work,
											  LoadIcarusRunFixture, &source, NULL, NULL, false, false, mode == 2, NULL,
											  &programs ) &&
				   source.loads == 1 && programs.FindKey( "__dynamic" ) && programs.FindKey( "scripts/scenes/end.ibi" ),
			   "Actor BSET treated an order as an IBI or lost the dynamic handler" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, mode == 2 ? "owner.setKey( \"spawnscript\", \"jk3::icarus_callbacks_run_1\" )"
										 : "owner.setKey( \"spawn_function\", \"" ) &&
				   strstr( script, "owner.setKey( \"scriptName_SET_PAINSCRIPT\", \"Scenes/End\" )" ) &&
				   strstr( script, "owner.setKey( \"scriptName_SET_PAINSCRIPT\", \"\" )" ) &&
				   strstr( script, "owner.jkxTestTextVar( \"SET_DEATHSCRIPT\", 1, \"Scenes/End\" )" ),
			   "Actor BSET did not retain authored names independently of compiled callbacks" );
		for ( const auto &pair : pairs ) {
			char expected[ 112 ];
			idStr::snPrintf( expected, sizeof( expected ), "owner.jkxSetScriptField( \"%s\", \"GET:%s\" )", pair[ 0 ],
							 pair[ 1 ] );
			Check( strstr( script, expected ) != NULL, "Actor behavior copy lost its live source" );
		}
	}
}

static void TestIcarusTaskCamera( ) {
	using namespace ravenIcarus;
	// A repeated RUN may load the same leaf once, but both occurrences must
	// execute inside the issuing group. CAMERA returns before the mover joins.
	unsigned char root[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	unsigned char middle[ 128 ];
	unsigned char leaf[ 512 ];
	memcpy( middle, root, 8 );
	memcpy( leaf, root, 8 );
	const int middleEnd = AddIcarusRunFixtureText( middle, 8, ID_RUN, "scenes/end" );
	int		  leafEnd	= AddIcarusLoopFixtureBlock( leaf, 8, ID_MOVE, 5 );
	leafEnd				= AddCameraFixtureTypedFloat( leaf, leafEnd, TK_VECTOR, float( TK_VECTOR ) );
	for ( int value : { 64, 0, 0, 500 } ) {
		leafEnd = AddIcarusLoopFixtureNumber( leaf, leafEnd, float( value ) );
	}
	const int camera = leafEnd;
	leafEnd			 = AddIcarusLoopFixtureBlock( leaf, leafEnd, ID_SET, 2 );
	leafEnd			 = AddCameraFixtureText( leaf, leafEnd, "SET_CAMERA_GROUP" );
	leafEnd			 = AddCameraFixtureText( leaf, leafEnd, "squad" );
	leafEnd			 = AddIcarusLoopFixtureBlock( leaf, leafEnd, ID_CAMERA, 3 );
	leafEnd			 = AddIcarusLoopFixtureNumber( leaf, leafEnd, float( TYPE_ZOOM ) );
	leafEnd			 = AddIcarusLoopFixtureNumber( leaf, leafEnd, 80 );
	leafEnd			 = AddIcarusLoopFixtureNumber( leaf, leafEnd, 750 );
	auto load		 = []( const char *path, idList<unsigned char> &bytes, int maximumBytes, void *context ) {
		auto *files = static_cast<icarusRunFixture_t *>( context );
		if ( strcmp( path, "scripts/scenes/middle.ibi" ) ) {
			return LoadIcarusRunFixture( path, bytes, maximumBytes, &files[ 1 ] );
		}
		if ( files[ 0 ].length > maximumBytes ) {
			return false;
		}
		++files[ 0 ].loads;
		bytes.SetNum( files[ 0 ].length );
		memcpy( bytes.Ptr( ), files[ 0 ].bytes, files[ 0 ].length );
		return true;
	};
	for ( int mode = 0; mode < 3; ++mode ) {
		for ( bool mixed : { false, true } ) {
			int end = AddIcarusRunFixtureText( root, 8, ID_TASK, "take" );
			if ( mixed ) {
				end = AddIcarusRunFixtureText( root, end, ID_RUN, "scenes/middle" );
				end = AddIcarusRunFixtureText( root, end, ID_RUN, "scenes/middle" );
			} else {
				memcpy( root + end, leaf + camera, leafEnd - camera );
				end += leafEnd - camera;
			}
			end = AddIcarusLoopFixtureBlock( root, end, ID_BLOCK_END, 0 );
			end = AddIcarusRunFixtureText( root, end, ID_DO, "take" );
			end = AddIcarusRunFixtureText( root, end, ID_USE, "bell" );
			end = AddIcarusRunFixtureText( root, end, ID_WAIT, "take" );
			end = AddIcarusRunFixtureText( root, end, ID_USE, "done" );
			icarusView_t		view;
			icarusTranslation_t result;
			testFile_t			file;
			char				failure[ 512 ];
			uint64_t			work	= 100000;
			icarusRunFixture_t	files[] = { { middle, middleEnd, 0 }, { leaf, leafEnd, 0 } };
			Check( view.Open( root, end, bspSettings_t( ), mode != 0 ) &&
					   WriteIcarusScriptWithRuns( view, "scenes/start", "camera", &file, result, failure, work, load,
												  files, NULL, NULL, false, false, mode == 2 ) &&
					   files[ 0 ].loads == int( mixed ) && files[ 1 ].loads == int( mixed ),
				   "CAMERA or nested RUN rejected inside a task" );
			file.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const char *move   = "owner.setKey( \"script_move_task\", \"camera_8\" )";
			const char *group =
				mode == 2 ? "SERVER_UNSUPPORTED SET_CAMERA_GROUP" : "sys.jkxCameraGroup( owner, \"squad\" )";
			const char *zoom = mode == 2 ? "SERVER_UNSUPPORTED CAMERA" : "sys.jkxCameraZoom( 80.000, 0.750 )";
			const char *at	 = script;
			for ( int i = 0; i < ( mixed ? 2 : 1 ); ++i ) {
				if ( mixed && at ) {
					at = strstr( at, move );
				}
				at = at ? strstr( at, group ) : NULL;
				at = at ? strstr( at, zoom ) : NULL;
			}
			const char *bell = at ? strstr( at, "owner.useNamedTarget( \"bell\"" ) : NULL;
			const char *join = bell ? strstr( bell, "owner.getKey( \"script_move_task\" ) == \"camera_8\"" ) : NULL;
			const char *done = bell ? strstr( bell, "owner.useNamedTarget( \"done\"" ) : NULL;
			Check( done && ( mixed ? join && join < done : !join ) &&
					   ( mode != 2 ||
						 ( !strstr( script, "sys.jkxCameraGroup(" ) && !strstr( script, "sys.jkxCameraZoom(" ) ) ),
				   "CAMERA lost a child assignment, delayed the task, or started a server camera" );
		}
	}
}

static void TestIcarusArenaCamera( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end		   = AddIcarusLoopFixtureBlock( bytes, 8, ID_CAMERA, 7 );
	end						   = AddIcarusLoopFixtureNumber( bytes, end, float( TYPE_SHAKE ) );
	for ( int i = 0; i < 2; ++i ) {
		end = AddCameraFixtureTypedFloat( bytes, end, ID_RANDOM, 16777216.0f );
		end = AddIcarusLoopFixtureNumber( bytes, end, 1 );
		end = AddIcarusLoopFixtureNumber( bytes, end, 2 );
	}
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_CAMERA, 2 );
	end = AddIcarusLoopFixtureNumber( bytes, end, float( TYPE_PATH ) );
	end = AddCameraFixtureText( bytes, end, "scenes/camera" );
	end = AddIcarusRunFixtureText( bytes, end, ID_USE, "continue_arena" );
	icarusView_t		view;
	icarusTranslation_t result;
	icarusRunFixture_t	child = { };
	testFile_t			file;
	char				failure[ 512 ];
	uint64_t			work = 100000;
	Check( view.Open( bytes, end, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "shake", &file, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ) &&
			   !child.loads,
		   "Server camera required a campaign path" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	const char *draws  = strstr( script, "sys.random( 1 );\n\tsys.random( 1 );" );
	const char *shake  = draws ? strstr( draws, "SERVER_UNSUPPORTED CAMERA" ) : NULL;
	const char *path   = shake ? strstr( shake + 1, "SERVER_UNSUPPORTED CAMERA" ) : NULL;
	Check( path && strstr( path, "owner.useNamedTarget( \"continue_arena\"" ) &&
			   !strstr( script, "sys.jkxCameraShake(" ) && !strstr( script, "sys.jkxCameraSample(" ),
		   "Server camera lost RANDOM draws, played a campaign camera, or blocked continuation" );
}

static void TestIcarusVoiceLoopJoin( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end		   = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "cue" );
	end						   = AddIcarusLoopFixtureBlock( bytes, end, ID_SOUND, 2 );
	end						   = AddCameraFixtureText( bytes, end, "CHAN_VOICE" );
	end						   = AddCameraFixtureText( bytes, end, "sound/jan.wav" );
	end						   = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 2 );
	end						   = AddCameraFixtureText( bytes, end, "SET_LOOPSOUND" );
	end						   = AddCameraFixtureText( bytes, end, "sound/hum.wav" );
	end						   = AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
	end						   = AddIcarusRunFixtureText( bytes, end, ID_DO, "cue" );
	end						   = AddIcarusRunFixtureText( bytes, end, ID_USE, "bell" );
	end						   = AddIcarusRunFixtureText( bytes, end, ID_WAIT, "cue" );
	auto sample = []( const char *name, int offset, icarusSoundMode_t mode, char ( &path )[ 128 ], void *context ) {
		if ( mode != ICARUS_SOUND_LOOP ) {
			return TestIcarusVoiceSample( name, offset, mode, path, context );
		}
		idStr::Copynz( path, "sound/hum", sizeof( path ) );
		return !strcmp( name, "sound/hum.wav" );
	};
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusVoiceFixture_t cue = { mode == 2 ? ICARUS_SOUND_ARENA : ICARUS_SOUND_DEFAULT, 0, false };
		icarusView_t		 view;
		icarusTranslation_t	 result;
		testFile_t			 file;
		char				 failure[ 512 ];
		uint64_t			 work = 100000;
		Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "talk", &file, result, failure, work,
											  LoadIcarusRunFixture, NULL, sample, &cue, false, false, mode == 2 ) &&
				   cue.calls == 1,
			   "Detached voice and ambient loop task failed" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *voice =
			strstr( script, "owner.setKey( \"script_voice_talk_8\", owner.getKey( \"voiceTaskToken\" )" );
		const char *loop = voice ? strstr( voice, "owner.jkxLoopSound( \"sound/hum\" )" ) : NULL;
		const char *bell = loop ? strstr( loop, "owner.useNamedTarget( \"bell\"" ) : NULL;
		Check( bell && !strstr( script, "thread icarus_talk_task_8" ) &&
				   strstr( bell, "owner.jkxVoicePlaying( owner.getFloatKey( \"script_voice_talk_8\" )" ),
			   "SET_LOOPSOUND blocked voice dispatch or lost its delayed join" );
	}
}

static void AddTaskProperty( unsigned char *bytes, int &end, const char *name, const char *value ) {
	end = AddIcarusLoopFixtureBlock( bytes, end, ravenIcarus::ID_SET, 2 );
	end = AddCameraFixtureText( bytes, end, name );
	end = AddCameraFixtureText( bytes, end, value );
}

static void TestIcarusTaskProperties( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	for ( int mode = 0; mode < 3; ++mode ) {
		const bool arena = mode == 2;
		for ( bool mixed : { false, true } ) {
			int end = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "equip" );
			if ( mixed ) {
				end = AddIcarusLoopFixtureBlock( bytes, end, ID_MOVE, 5 );
				end = AddCameraFixtureTypedFloat( bytes, end, TK_VECTOR, float( TK_VECTOR ) );
				for ( int value : { 0, 64, 0, 500 } ) {
					end = AddIcarusLoopFixtureNumber( bytes, end, float( value ) );
				}
			}
			const int property = end;
			AddTaskProperty( bytes, end, "SET_WEAPON", "WP_SABER" );
			AddTaskProperty( bytes, end, "SET_ITEM", "INV_SEEKER" );
			AddTaskProperty( bytes, end, "SET_REMOVELHANDBOLT_MODEL", "NULL" );
			AddTaskProperty( bytes, end, "SET_CAPTURE", "rally" );
			if ( !arena ) {
				AddTaskProperty( bytes, end, "SET_OBJECTIVE_CLEARALL", "NULL" );
			}
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
			end = AddIcarusRunFixtureText( bytes, end, ID_DO, "equip" );
			end = AddIcarusRunFixtureText( bytes, end, ID_USE, "bell" );
			end = AddIcarusRunFixtureText( bytes, end, ID_WAIT, "equip" );
			end = AddIcarusRunFixtureText( bytes, end, ID_USE, "done" );
			icarusView_t		view;
			icarusTranslation_t result;
			char				failure[ 512 ];
			uint64_t			work = 100000;
			testFile_t			file;
			icarusRunFixture_t	child = { };
			Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) &&
					   WriteIcarusScriptWithRuns( view, "scenes/start", "gear", &file, result, failure, work,
												  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
				   "Immediate SET discarded a TASK" );
			file.bytes.Append( 0 );
			const char *script	= reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const char *at		= mixed ? strstr( script, "owner.setKey( \"script_move_task\", \"gear_8\" )" ) : script;
			const char *steps[] = {
				arena ? "SERVER_UNSUPPORTED SET_WEAPON" : "owner.jkxSetActor( \"SET_WEAPON\", 101 )",
				arena ? "SERVER_UNSUPPORTED SET_ITEM" : "owner.jkxSetActor( \"SET_ITEM\", 2 )",
				arena ? "SERVER_UNSUPPORTED SET_REMOVELHANDBOLT_MODEL" : "owner.jkxCinematicHandProp( 0, \"none\" )",
				"setActorCaptureGoal( owner, \"rally\" )",
				arena ? "" : "owner.jkxObjective( \"\", 4 )",
				"owner.useNamedTarget( \"bell\"",
				mixed ? "owner.getKey( \"script_move_task\" ) == \"gear_8\"" : "",
				"owner.useNamedTarget( \"done\"" };
			for ( const char *step : steps ) {
				at = at ? strstr( at, step ) : NULL;
			}
			Check( at && !strstr( script, "sys.waitFor( owner )" ), "TASK lost property order or waited before USE" );
			// A zero-channel SET still requires a recognized property and operands.
			end = property;
			AddTaskProperty( bytes, end, "SET_BADKEY", "WP_SABER" );
			testFile_t rejected;
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
			end = AddIcarusRunFixtureText( bytes, end, ID_DO, "equip" );
			Check( !( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) &&
					  WriteIcarusScriptWithRuns( view, "scenes/start", "gear", &rejected, result, failure, work,
												 LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ) ) &&
					   result.opcode == ID_SET && result.offset == property && !rejected.bytes.Num( ),
				   "Unknown SET escaped validation in TASK" );
		}
	}
}

static void TestIcarusRunTaskChannels( ) {
	using namespace ravenIcarus;
	unsigned char root[ 768 ]  = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end		   = AddIcarusRunFixtureText( root, 8, ID_TASK, "door" );
	end						   = AddIcarusLoopFixtureBlock( root, end, ID_DECLARE, 2 );
	end						   = AddIcarusLoopFixtureNumber( root, end, float( TK_STRING ) );
	end						   = AddCameraFixtureText( root, end, "alias" );
	end						   = AddIcarusLoopFixtureBlock( root, end, ID_SET, 2 );
	end						   = AddCameraFixtureText( root, end, "alias" );
	end						   = AddCameraFixtureText( root, end, "open" );
	end						   = AddIcarusRunFixtureText( root, end, ID_RUN, "scenes/end" );
	end						   = AddIcarusLoopFixtureBlock( root, end, ID_SET, 2 );
	end						   = AddCameraFixtureText( root, end, "SET_USESCRIPT" );
	end						   = AddCameraFixtureText( root, end, "NULL" );
	end						   = AddIcarusLoopFixtureBlock( root, end, ID_WAIT, 1 );
	end						   = AddIcarusLoopFixtureNumber( root, end, 50 );
	end						   = AddIcarusLoopFixtureBlock( root, end, ID_BLOCK_END, 0 );
	end						   = AddIcarusRunFixtureText( root, end, ID_DO, "door" );
	end						   = AddIcarusRunFixtureText( root, end, ID_USE, "bell" );
	end						   = AddIcarusRunFixtureText( root, end, ID_WAIT, "door" );
	unsigned char child[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  length	   = AddIcarusLoopFixtureBlock( child, 8, ID_MOVE, 5 );
	length					   = AddCameraFixtureTypedFloat( child, length, TK_VECTOR, float( TK_VECTOR ) );
	for ( int value : { 32, 0, 0, 250 } ) {
		length = AddIcarusLoopFixtureNumber( child, length, float( value ) );
	}
	length = AddIcarusLoopFixtureBlock( child, length, ID_SET, 2 );
	length = AddCameraFixtureText( child, length, "SET_ENDFRAME" );
	length = AddIcarusLoopFixtureNumber( child, length, 7 );
	length = AddIcarusLoopFixtureBlock( child, length, ID_SET, 2 );
	length = AddCameraFixtureText( child, length, "SET_ANIMFRAME" );
	length = AddIcarusLoopFixtureNumber( child, length, 2 );
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		char				failure[ 512 ];
		uint64_t			work   = 100000;
		icarusRunFixture_t	source = { child, length, 0 };
		Check( view.Open( root, end, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "grouped", &file, result, failure, work,
											  LoadIcarusRunFixture, &source, NULL, NULL, false, false, mode == 2 ) &&
				   source.loads == 1,
			   "RUN inside a retained task lost the current group" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *move   = strstr( script, "owner.setKey( \"script_move_task\", \"grouped_8\" )" );
		const char *clear  = move ? strstr( move, "owner.jkxSetScriptField( \"SET_USESCRIPT\", \"\" )" ) : NULL;
		const char *wait   = clear ? strstr( clear, "sys.jkxWaitMS( 50.000000000 )" ) : NULL;
		const char *bell   = wait ? strstr( wait, "owner.useNamedTarget( \"bell\"" ) : NULL;
		Check( bell && strstr( bell, "owner.getKey( \"script_move_task\" ) == \"grouped_8\"" ),
			   "Register and BSET writes dropped a concurrent child move" );
		Check( strstr( script, "owner.setKey( \"script_animframe_grouped_8\", \"\" )" ) &&
				   strstr( script, "owner.setKey( \"script_animframe_grouped_8\", \"1\" )" ) && bell &&
				   strstr( bell, "while ( !!owner && owner.getKey( \"script_animframe_grouped_8\" ) != \"\" )" ),
			   "SET_ANIMFRAME must not synthesize a Completed callback or borrow the ENDFRAME token" );
		if ( mode != 2 ) {
			const char *assigned =
				move ? strstr( move, "owner.setKey( \"script_frame_grouped_8\", owner.getKey( \"anim_serial\" ) )" )
					 : NULL;
			Check( assigned && clear && assigned < clear && bell &&
					   strstr( bell, "owner.getKey( \"anim_serial\" ) == owner.getKey( \"script_frame_grouped_8\" )" ),
				   "Frame token was captured after yielding or lost before the delayed WAIT" );
		} else {
			const char *issued = move ? strstr( move, "owner.jkxSetScriptActorValue( \"SET_ENDFRAME\", 0 )" ) : NULL;
			const char *token =
				issued
					? strstr( issued, "owner.setKey( \"script_frame_grouped_8\", owner.getKey( \"anim_task_frame\" )" )
					: NULL;
			Check(
				strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_ENDFRAME" ) && !strstr( script, "anim_pending" ) &&
					token && clear && token < clear && bell &&
					strstr( bell, "owner.getKey( \"anim_task_frame\" ) == owner.getKey( \"script_frame_grouped_8\" )" ),
				"Server frame assignment needs a replacement join without campaign playback" );
		}
	}
}

static void TestIcarusComputedField( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 2048 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end			= 8;
	auto		  get			= [ & ]( int type, const char *name ) {
		end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
		end = AddIcarusLoopFixtureNumber( bytes, end, float( type ) );
		end = AddCameraFixtureText( bytes, end, name );
	};
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
	get( TK_STRING, "SET_PARM2" );
	end = AddCameraFixtureText( bytes, end, "GET:literal" );
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
	get( TK_STRING, "SET_PARM4" );
	end = AddCameraFixtureText( bytes, end, "Scenes/Arrival" );
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
	end = AddCameraFixtureText( bytes, end, "SET_LOOPSOUND" );
	get( TK_STRING, "SET_PARM5" );
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
	get( TK_STRING, "SET_PARM6" );
	end = AddCameraFixtureText( bytes, end, "sound/door/idle.wav" );
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
	get( TK_STRING, "field" );
	end = AddIcarusLoopFixtureNumber( bytes, end, -5.25f );
	end = AddIcarusRunFixtureText( bytes, end, ID_TASK, "update" );
	for ( int type : { TK_STRING, TK_FLOAT, TK_VECTOR } ) {
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 6 );
		get( TK_STRING, "field" );
		get( type, "source" );
	}
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 7 );
	get( TK_STRING, "field" );
	end = AddCameraFixtureTypedFloat( bytes, end, TK_VECTOR, float( TK_VECTOR ) );
	for ( float component : { 1.25f, -2.5f, 3.75f } ) {
		end = AddIcarusLoopFixtureNumber( bytes, end, component );
	}
	for ( int selector : { TYPE_ORIGIN, TYPE_ANGLES } ) {
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 6 );
		get( TK_STRING, "field" );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_TAG, float( ID_TAG ) );
		end = AddCameraFixtureText( bytes, end, "landing" );
		end = AddIcarusLoopFixtureNumber( bytes, end, float( selector ) );
	}
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 6 );
	get( TK_STRING, "field" );
	end = AddCameraFixtureTypedFloat( bytes, end, ID_RANDOM, 0 );
	end = AddIcarusLoopFixtureNumber( bytes, end, -5 );
	end = AddIcarusLoopFixtureNumber( bytes, end, 3.5f );
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 11 );
	get( TK_STRING, "field" );
	end = AddCameraFixtureTypedFloat( bytes, end, TK_VECTOR, float( TK_VECTOR ) );
	get( TK_FLOAT, "SET_PARM2" );
	end			   = AddCameraFixtureTypedFloat( bytes, end, ID_RANDOM, 0 );
	end			   = AddIcarusLoopFixtureNumber( bytes, end, -2 );
	end			   = AddIcarusLoopFixtureNumber( bytes, end, 8 );
	end			   = AddIcarusLoopFixtureNumber( bytes, end, 6 );
	end			   = AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
	end			   = AddIcarusRunFixtureText( bytes, end, ID_DO, "update" );
	end			   = AddIcarusRunFixtureText( bytes, end, ID_USE, "bell" );
	end			   = AddIcarusRunFixtureText( bytes, end, ID_WAIT, "update" );
	const int good = end;
	end			   = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
	get( TK_FLOAT, "SET_PARM1" );
	end = AddCameraFixtureText( bytes, end, "invalid" );
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file, rejected;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		icarusBehaviorSources_t sources;
		idDict					programs;
		Check( view.Open( bytes, good, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "fields", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2, NULL,
											  &programs, &sources ),
			   "Computed SET field did not translate" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "\"FIELD:L:SET_PARM2\", \"GET:literal\"" ) &&
				   strstr( script, "\"FIELD:L:field\", \"-5.250000\"" ) &&
				   strstr( script, "\"FIELD:S:field\", \"source\"" ) &&
				   strstr( script, "\"FIELD:V:field\", \"source\"" ) &&
				   strstr( script, "\"FIELD:F:field\", \"source\"" ),
			   "Computed SET lost a source type or interpreted a literal as GET" );
		const char *issued = strstr( script, "\"FIELD:S:field\", \"source\"" );
		const char *used   = issued ? strstr( issued, "owner.useNamedTarget( \"bell\"" ) : NULL;
		Check( issued && used && strstr( issued, "== 2 ) { owner.setKey( \"script_frame_fields_" ) &&
				   strstr( issued, "== 3 ) { owner.setKey( \"script_animframe_fields_" ) &&
				   strstr( issued, "== 4 ) {\n\tif ( !jkxIcarusPlace( owner, \"script_solid_fields_" ) &&
				   strstr( issued, "== 5 ) {\n\towner.setKey( \"script_behavior_fields_" ) &&
				   strstr( used, "owner.getFloatKey( \"advanceFightPending\" )" ) &&
				   strstr( script, "owner.jkxRetrySolid()" ) &&
				   strstr( used, "sys.waitForThread( owner.getFloatKey( \"script_solid_fields_" ) &&
				   strstr( used, "owner.getKey( \"script_animframe_fields_" ) &&
				   strstr( used, mode == 2
									 ? "owner.getKey( \"anim_task_frame\" ) == owner.getKey( \"script_frame_fields_"
									 : "owner.getKey( \"anim_serial\" ) == owner.getKey( \"script_frame_fields_" ),
			   "Computed SET lost conditional frame or blocked solid ownership at delayed WAIT" );
		Check( issued && used && strstr( issued, "== 7 ) {" ) &&
				   strstr( issued, "owner.setKey( \"script_facing_fields_" ) &&
				   strstr( issued, "== 8 ) {\n\t\tif ( owner.getKey( \"anim_task_upper\" )" ) &&
				   strstr( issued, "owner.setKey( \"script_upper_fields_" ) &&
				   strstr( issued, "owner.setKey( \"script_lower_fields_" ) &&
				   strstr( used, "owner.getKey( \"script_upper_fields_" ) &&
				   strstr( used, "owner.getKey( \"script_lower_fields_" ) &&
				   !strstr( issued, "owner.jkxStartNavGoal(" ) &&
				   ( mode == 2
						 ? !strstr( script, "navtask_fields_" ) && strstr( issued, "jkxIcarusArenaFacing( owner );" ) &&
							   strstr( used, "jkxIcarusJoinArenaFacing( owner, owner.getKey( \"script_facing_fields_" )
						 : strstr( issued, "== 6 ) { owner.setKey( \"navtask_fields_" ) &&
							   strstr( used, "jkxIcarusJoinNavGoal( owner, owner.getKey( \"navgoal_task\" )" ) &&
							   strstr( used, "jkxIcarusJoinFacing( owner, owner.getKey( \"script_facing_fields_" ) ),
			   "Computed SET lost receiver-owned navigation, facing or animation channels" );
		const char *sample = issued ? strstr( issued, "owner.jkxGetScriptVector( \"source\", \"\", \"\" )" ) : NULL;
		Check( sample && used && sample < used && !strstr( sample + 1, "owner.jkxGetScriptVector( \"source\"" ) &&
				   strstr( sample, "jkxIcarusPlace( owner, \"script_teleport_fields_" ) &&
				   strstr( sample, "= '1.250000 -2.500000 3.750000';" ) &&
				   strstr( used, "sys.waitForThread( owner.getFloatKey( \"script_teleport_fields_" ) &&
				   ( mode == 2
						 ? !strstr( script, "script_location_fields_" )
						 : strstr( issued, "owner.jkxGetTextVar( \"source\", 3 )" ) &&
							   strstr( issued, "jkxIcarusStartLocation( owner, jkxLabel" ) &&
							   strstr( used, "sys.waitForThread( owner.getFloatKey( \"script_location_fields_" ) ),
			   "Computed placement or location lost its single operand sample or delayed worker join" );
		Check( issued && strstr( issued, "\"FIELD:R:field\", \"RANDOM:-5 3.5\"" ) &&
				   strstr( issued, "\"FIELD:O:field\", \"landing\"" ) &&
				   strstr( issued, "\"FIELD:A:field\", \"landing\"" ) &&
				   strstr( issued, "\"FIELD:X:field\", \"GET:SET_PARM2|RANDOM:-2 8|6\"" ) &&
				   strstr( issued, "owner.jkxGetScriptVector( \"landing\", \"O\", \"\" )" ) &&
				   strstr( issued, "owner.jkxGetScriptVector( \"landing\", \"A\", \"\" )" ) &&
				   strstr( issued, "owner.jkxGetScriptVector( \"GET:SET_PARM2|RANDOM:-2 8|6\", \"X\", \"\" )" ) &&
				   strstr( issued, "owner.jkxGetScriptVector( \"source\", \"S\", \"\" )" ) &&
				   strstr( script, "owner.jkxGetScriptVector( \"GET:literal\", \"L\", \"\" )" ),
			   "Computed random, tag, textual or mixed vector operand lost its dispatch mode" );
		char path[ 512 ];
		sources.values.Append( { "field", "alias", true } );
		sources.values.Append( { "alias", "field", true } );
		sources.values.Append( { "source", "scenes/end" } );
		sources.values.Append( { "SET_PARM4", "SET_TARGET" } );
		Check( programs.FindKey( "__dynamic" ) && NextBehaviorProgram( sources, path, work ) && !*path,
			   "A cycle or ordinary computed property linked an unrelated script" );
		sources.values.Append( { "set_parm4", "SET_USESCRIPT" } );
		Check( NextBehaviorProgram( sources, path, work ) && !strcmp( path, "scripts/scenes/arrival.ibi" ) &&
				   NextBehaviorProgram( sources, path, work ) && !*path,
			   "Late computed USE destination did not bind its literal IBI" );
		sources.values.Append( { "alias", mode == 2 ? "SET_DELAYEDSCRIPT" : "SET_ATTACKSCRIPT" } );
		Check( NextBehaviorProgram( sources, path, work ) && !strcmp( path, "scripts/scenes/end.ibi" ) &&
				   NextBehaviorProgram( sources, path, work ) && !*path,
			   "Computed behavior destination did not resolve its string copy" );
		sources.values.Append( { "set_parm5", "sample", true } );
		sources.values.Append( { "sample", "SET_PARM5", true } );
		sources.values.Append( { "sample", "NONE" } );
		sources.values.Append( { "sample", "sound/door/start.mp3" } );
		sources.values.Append( { "unused", "sound/unrelated.wav" } );
		sources.values.Append( { "set_parm6", "SET_LOOPSOUND" } );
		sources.values.Append( { "alias", "SET_LOOPSOUND" } );
		sources.values.Append( { "source", "sound/door/end.wav" } );
		idList<idStr> samples;
		uint64_t	  exhausted = 0;
		Check( strstr( script, "owner.jkxSetScriptField( \"GET:SET_LOOPSOUND\", \"SET_PARM5\" )" ) &&
				   !CollectIcarusLoops( sources, samples, exhausted ) && CollectIcarusLoops( sources, samples, work ) &&
				   samples.Num( ) == 3 && !strcmp( samples[ 0 ], "sound/door/idle.wav" ) &&
				   !strcmp( samples[ 1 ], "sound/door/end.wav" ) && !strcmp( samples[ 2 ], "sound/door/start.mp3" ),
			   "Late loop sound lookup lost a live getter, reused destination or bounded cycle" );
		Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) &&
				   !WriteIcarusScriptWithRuns( view, "scenes/start", "invalid", &rejected, result, failure, work,
											   LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ),
			   "Computed SET accepted a numeric property name" );
	}
}

static void TestIcarusReceiverDepth( ) {
	using namespace ravenIcarus;
	// Each nested AFFECT is dispatched separately. Retain a hard bound
	// on source nesting, independent of the recursive task call guard.
	for ( int depth : { 29, 32, 33 } ) {
		unsigned char bytes[ 4096 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  end			= 8;
		for ( int i = 0; i < depth; ++i ) {
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_AFFECT, 2 );
			end = AddCameraFixtureText( bytes, end, i & 1 ? "speaker" : "listener" );
			end = AddIcarusLoopFixtureNumber( bytes, end, float( TYPE_FLUSH ) );
		}
		end = AddIcarusRunFixtureText( bytes, end, ID_USE, "finished" );
		for ( int i = 0; i < depth; ++i ) {
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
		}
		icarusView_t		view;
		icarusTranslation_t result;
		Check( view.Open( bytes, end ) && WriteIcarusScript( view, "conversation", NULL, result ) == ( depth <= 32 ),
			   "nested AFFECT parser bound" );
	}
}

static void TestIcarusCampaignRunnerOperands( ) {
	using namespace ravenIcarus;
	for ( bool academy : { false, true } ) {
		unsigned char bytes[ 4096 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  end			= 8;
		auto		  get			= [ & ]( const char *name ) {
			end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
			end = AddIcarusLoopFixtureNumber( bytes, end, float( TK_STRING ) );
			end = AddCameraFixtureText( bytes, end, name );
		};
		auto tag = [ & ]( int type ) {
			end = AddCameraFixtureTypedFloat( bytes, end, ID_TAG, float( ID_TAG ) );
			end = AddCameraFixtureText( bytes, end, "pillar" );
			end = AddIcarusLoopFixtureNumber( bytes, end, float( type ) );
		};
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_MOVE, 10 );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_TAG, float( ID_TAG ) );
		get( "SET_PARM2" );
		end				= AddIcarusLoopFixtureNumber( bytes, end, float( TYPE_ORIGIN ) );
		end				= AddCameraFixtureTypedFloat( bytes, end, TK_VECTOR, float( TK_VECTOR ) );
		const int angle = end;
		for ( float value : { 0.0f, 0.0f, 0.0f, 4000.0f } ) {
			end = AddIcarusLoopFixtureNumber( bytes, end, value );
		}
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_MOVE, 7 );
		tag( TYPE_ORIGIN );
		tag( TYPE_ANGLES );
		end = AddIcarusLoopFixtureNumber( bytes, end, 1400 );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_MOVE, 9 );
		tag( TYPE_ORIGIN );
		tag( TYPE_ANGLES );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
		end = AddIcarusLoopFixtureNumber( bytes, end, float( TK_FLOAT ) );
		end = AddCameraFixtureText( bytes, end, "motion_duration" );
		for ( bool pan : { false, true } ) {
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_CAMERA, pan ? 11 : 7 );
			end = AddIcarusLoopFixtureNumber( bytes, end, float( pan ? TYPE_PAN : TYPE_MOVE ) );
			end = AddCameraFixtureTypedFloat( bytes, end, ID_TAG, float( ID_TAG ) );
			get( "SET_PARM1" );
			end = AddIcarusLoopFixtureNumber( bytes, end, float( pan ? TYPE_ANGLES : TYPE_ORIGIN ) );
			if ( pan ) {
				end = AddCameraFixtureTypedFloat( bytes, end, TK_VECTOR, float( TK_VECTOR ) );
				for ( int i = 0; i < 3; ++i ) {
					end = AddIcarusLoopFixtureNumber( bytes, end, 0 );
				}
			}
			end = AddIcarusLoopFixtureNumber( bytes, end, 0 );
		}
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_IF, 5 );
		get( "switch_state" );
		end = AddCameraFixtureTypedFloat( bytes, end, TK_EQUALS, 0.0f );
		end = AddIcarusLoopFixtureNumber( bytes, end, 0 );
		end = AddIcarusRunFixtureText( bytes, end, ID_USE, "never" );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 2 );
		end = AddCameraFixtureText( bytes, end, "slider" );
		end = AddIcarusLoopFixtureNumber( bytes, end, 1 );
		AddTaskProperty( bytes, end, "SET_HUD", "false" );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_MOVE, 8 );
		tag( TYPE_ORIGIN );
		end = AddCameraFixtureTypedFloat( bytes, end, TK_VECTOR, float( TK_VECTOR ) );
		for ( float value : { 50.0f, -40.0f, -165.0f, 800.0f } ) {
			end = AddIcarusLoopFixtureNumber( bytes, end, value );
		}
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_WAITSIGNAL, 3 );
		get( "SET_PARM3" );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 6 );
		end = AddCameraFixtureText( bytes, end, "orientation" );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_TAG, float( ID_TAG ) );
		get( "SET_PARM1" );
		end = AddIcarusLoopFixtureNumber( bytes, end, float( TYPE_ANGLES ) );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
		end = AddCameraFixtureText( bytes, end, "SET_NAVGOAL" );
		get( "destination" );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_MOVE, 4 );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
		end = AddIcarusLoopFixtureNumber( bytes, end, float( TK_VECTOR ) );
		end = AddCameraFixtureText( bytes, end, "whereami" );
		end = AddIcarusLoopFixtureNumber( bytes, end, 0.0f );
		for ( const char *target : { "SET_ENEMY", "SET_VIEWTARGET" } ) {
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
			end = AddCameraFixtureText( bytes, end, target );
			get( "SET_PARM7" );
		}
		AddTaskProperty( bytes, end, "SET_YAWSPEED", "200" );
		AddTaskProperty( bytes, end, "SET_DYAW", "335" );
		AddTaskProperty( bytes, end, "SET_NOTARGET", "DEFAULT" );
		AddTaskProperty( bytes, end, "SET_BEHAVIOR_STATE", "BS_RUN_AND_SHOOT" );
		for ( const char *channel : { "CHAN_ITEM", "CHAN_WEAPON", "CHAN_AMBIENT", "CHAN_LESS_ATTEN" } ) {
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_SOUND, 2 );
			end = AddCameraFixtureText( bytes, end, channel );
			end = AddCameraFixtureText( bytes, end, "sound/jan.wav" );
		}
		if ( academy ) {
			AddTaskProperty( bytes, end, "SET_DEFAULT_BSTATE", "BS_CINEMATIC" );
			AddTaskProperty( bytes, end, "SET_ANIM_HOLDTIME_BOTH", "1000000" );
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 2 );
			end = AddCameraFixtureText( bytes, end, "SET_SABER2BLADEOFF" );
			end = AddIcarusLoopFixtureNumber( bytes, end, 0 );
			AddTaskProperty( bytes, end, "SET_FORCE_HEAL", "true" );
			AddTaskProperty( bytes, end, "SET_DISMEMBER_LIMB", "HL_ARM_LT" );
		}
		testFile_t			 file;
		icarusVoiceFixture_t cue = { ICARUS_SOUND_DEFAULT, 0, false };
		icarusView_t		 view;
		icarusTranslation_t	 result;
		Check( view.Open( bytes, end, bspSettings_t( ), academy ) &&
				   WriteIcarusScript( view, "campaign", &file, result, TestIcarusVoiceSample, &cue ) && cue.calls == 4,
			   "SP campaign runner operands did not translate" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "'50000 -40000 -165000', 1, 0.800" ) &&
				   strstr( script, "jkxMoveToTagZeroAngles( owner.getKey( \"source_parm2\" ), 4.000 )" ) &&
				   strstr( script, "jkxGetScriptVector( \"pillar\", \"A\"" ) &&
				   strstr( script, "jkxScriptSignal( owner.jkxGetTextVar( \"SET_PARM3\", 3 ), 0 )" ) &&
				   strstr( script, "\"TAG:A:orientation\", \"SET_PARM1\"" ) &&
				   strstr( script, "jkxGetTextVar( \"destination\", 1 )" ),
			   "SP campaign runner lost a dynamic receiver operand or facing" );
		Check( strstr( script, "owner.jkxGetFloatVar( \"motion_duration\" ) * 0.001" ) &&
				   strstr( script, "sys.jkxCameraMove( owner.jkxGetTextVar( \"SET_PARM1\", 3 )" ) &&
				   strstr( script, "sys.jkxCameraPan( owner.jkxGetTextVar( \"SET_PARM1\", 3 )" ) &&
				   strstr( script, "if ( 0 ) {" ) && strstr( script, "jkxTextVar( \"slider\", 3, \"1.000000\" )" ) &&
				   strstr( script, "jkxSetDisplayText( \"SET_HUD\", \"false\" )" ),
			   "SP campaign runner lost a camera, mover, register or HUD command" );
		Check( strstr( script, "jkxGetScriptVector( \"whereami\", \"\", \"\" )" ) &&
				   strstr( script, "setNamedEnemy( owner.jkxGetTextVar( \"SET_PARM7\", 3 ) )" ) &&
				   strstr( script, "jkxViewTarget( owner.jkxGetTextVar( \"SET_PARM7\", 3 ) )" ) &&
				   strstr( script, "\"SET_YAWSPEED\", 200 )" ) && strstr( script, "\"SET_DYAW\", 335 )" ) &&
				   strstr( script, "\"SET_BEHAVIOR_STATE\", -1 )" ) && !strstr( script, "\"SET_NOTARGET\"" ),
			   "SP campaign runner lost an actor target, angle, or retail behavior-state lookup" );
		if ( academy ) {
			Check( strstr( script, "jkxSetActor( \"SET_DEFAULT_BSTATE\", 7 )" ) &&
					   strstr( script, "jkxSetActor( \"SET_ANIM_HOLDTIME_BOTH\", 1000000 )" ) &&
					   strstr( script, "jkxSetActor( \"SET_SABER2BLADEOFF\", 0 )" ) &&
					   strstr( script, "jkxSetActor( \"SET_FORCE_HEAL\", 1 )" ) &&
					   strstr( script, "jkxSetActor( \"SET_DISMEMBER_LIMB\", 13 )" ),
				   "Academy campaign runner lost a combat order" );
		}
		PutFloat( bytes + angle + 8, 90 );
		Check( view.Open( bytes, end, bspSettings_t( ), academy ) &&
				   !WriteIcarusScript( view, "campaign", NULL, result, TestIcarusVoiceSample, &cue ) &&
				   result.opcode == ID_MOVE,
			   "A non-zero orientation was silently treated as a zero-angle move" );
	}
}

static void TestIcarusLiveActorOperands( ) {
	using namespace ravenIcarus;
	for ( int mode = 0; mode < 3; ++mode ) {
		const bool	  arena			= mode == 2;
		unsigned char bytes[ 8192 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  end			= 8;
		auto		  assign		= [ & ]( const char *field, int type, const char *source ) {
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
			end = AddCameraFixtureText( bytes, end, field );
			end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
			end = AddIcarusLoopFixtureNumber( bytes, end, float( type ) );
			end = AddCameraFixtureText( bytes, end, source );
		};
		assign( "SET_XVELOCITY", TK_FLOAT, "SET_PARM2" );
		assign( "SET_ZVELOCITY", TK_FLOAT, "impulse" );
		assign( "SET_FORCE_PUSH_LEVEL", TK_FLOAT, "rank" );
		assign( "SET_NO_ACROBATICS", TK_STRING, "flag" );
		assign( "SET_OBJECTIVE_SHOW", TK_STRING, "objective" );
		assign( "SET_MISSIONSTATUSTEXT", TK_STRING, "SET_PARM2" );
		assign( "SET_CAMERA_GROUP", TK_STRING, "group" );
		assign( "SET_CAMERA_GROUP_TAG", TK_STRING, "SET_PARM3" );
		assign( "SET_CAMERA_GROUP_Z_OFS", TK_FLOAT, "offset" );
		assign( "SET_MUSIC_STATE", TK_STRING, "request" );
		assign( "SET_ADDLHANDBOLT_MODEL", TK_STRING, "prop" );
		assign( "SET_REMOVERHANDBOLT_MODEL", TK_STRING, "SET_PARM3" );
		assign( "SET_WEAPON", TK_STRING, "loadout" );
		assign( "SET_ITEM", TK_STRING, "gear" );
		if ( mode == 1 ) {
			assign( "SET_SECURITY_KEY", TK_STRING, "message" );
			assign( "SET_SABER2", TK_STRING, "offhand" );
			assign( "SET_VEHICLE", TK_STRING, "SET_TARGET" );
			AddTaskProperty( bytes, end, "SET_VEHICLE", "ride" );
			assign( "SET_OBJECTIVE_SUCCEEDED_NO_UPDATE", TK_STRING, "objective" );
			assign( "SET_FORCE_PUSH_FAKE", TK_STRING, "flag" );
			assign( "SET_FORCE_GRIP", TK_STRING, "flag" );
			assign( "SET_FORCE_RAGE_LEVEL", TK_FLOAT, "rank" );
			AddTaskProperty( bytes, end, "SET_SAFE_REMOVE", "true" );
			AddTaskProperty( bytes, end, "SET_BOBA_JET_PACK", "false" );
			assign( "SET_SAFE_REMOVE", TK_STRING, "SET_PARM2" );
			assign( "SET_BOBA_JET_PACK", TK_STRING, "jets" );
			assign( "SET_FIRE_WEAPON_NO_ANIM", TK_STRING, "flag" );
			AddTaskProperty( bytes, end, "SET_NO_ANGLES", "TRUE" );
			AddTaskProperty( bytes, end, "SET_NO_ANGLES", "default" );
			assign( "SET_NO_ANGLES", TK_STRING, "SET_PARM2" );
			AddTaskProperty( bytes, end, "SET_WINTER_GEAR", "TRUE" );
			AddTaskProperty( bytes, end, "SET_WINTER_GEAR", "default" );
			assign( "SET_WINTER_GEAR", TK_STRING, "SET_PARM2" );
			AddTaskProperty( bytes, end, "SET_SKIN", "models/players/tavion_new/model_possessed.skin" );
			assign( "SET_SKIN", TK_STRING, "appearance" );
		} else if ( arena ) {
			AddTaskProperty( bytes, end, "SET_OBJECTIVE_SHOW", "LIGHTSIDE_OBJ" );
		}
		assign( "SET_ARMOR", TK_FLOAT, "SET_HEALTH" );
		assign( "SET_NOTARGET", TK_STRING, "alias" );
		assign( "SET_NO_KNOCKBACK", TK_STRING, "SET_PARM2" );
		assign( "SET_SABERACTIVE", TK_STRING, "SET_PARM3" );
		assign( "SET_PLAYER_USABLE", TK_STRING, "SET_PARM4" );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
		end = AddCameraFixtureText( bytes, end, "SET_SCALE" );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_RANDOM, 0 );
		end = AddIcarusLoopFixtureNumber( bytes, end, 1 );
		end = AddIcarusLoopFixtureNumber( bytes, end, 2 );
		if ( mode != 1 ) {
			assign( "SET_FULLNAME", TK_STRING, "alias" );
		} else {
			assign( "SET_DAMAGEENTITY", TK_FLOAT, "SET_PARM3" );
			assign( "SET_RENDER_CULL_RADIUS", TK_FLOAT, "radius" );
			assign( "SET_NO_PVS_CULL", TK_STRING, "SET_PARM2" );
		}
		if ( !arena ) {
			assign( "SET_IGNOREPAIN", TK_STRING, "flag" );
			assign( "SET_FIRE_WEAPON", TK_STRING, "flag" );
			assign( "SET_DONTSHOOT", TK_STRING, "SET_PARM2" );
			assign( "SET_FORCED_MARCH", TK_STRING, "march" );
			assign( "SET_GREET_ALLIES", TK_STRING, "flag" );
			assign( "SET_NO_COMBAT_TALK", TK_STRING, "flag" );
			assign( "SET_NO_ALERT_TALK", TK_STRING, "flag" );
			assign( "SET_USE_SUBTITLES", TK_STRING, "flag" );
			assign( "SET_FACEBLINKFROWN", TK_FLOAT, "duration" );
			assign( "SET_FACEEYESOPENED", TK_STRING, "SET_PARM1" );
			AddTaskProperty( bytes, end, "SET_FACEAUX", "0.5" );
			assign( "SET_INVINCIBLE", TK_STRING, "flag" );
			assign( "SET_CLEAN_DAMAGING_ENTS", TK_FLOAT, "SET_COUNT" );
		}
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
		end = AddCameraFixtureText( bytes, end, "SET_YVELOCITY" );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_RANDOM, 0 );
		end = AddIcarusLoopFixtureNumber( bytes, end, -1.5f );
		end = AddIcarusLoopFixtureNumber( bytes, end, 2.5f );
		if ( arena ) {
			assign( "SET_RIGHTMOVE", TK_FLOAT, "SET_PARM2" );
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
			end = AddCameraFixtureText( bytes, end, "SET_FORWARDMOVE" );
			end = AddCameraFixtureTypedFloat( bytes, end, ID_RANDOM, 0 );
			end = AddIcarusLoopFixtureNumber( bytes, end, -127 );
			end = AddIcarusLoopFixtureNumber( bytes, end, 127 );
		} else {
			assign( "SET_RIGHTMOVE", TK_FLOAT, "SET_FORWARDMOVE" );
			assign( "SET_FORWARDMOVE", TK_FLOAT, "SET_COUNT" );
			assign( "SET_COUNT", TK_FLOAT, "SET_PARM2" );
			assign( "SET_WAIT", TK_FLOAT, "SET_COUNT" );
			assign( "SET_MISSIONSTATUSTIME", TK_FLOAT, "SET_DELAYSCRIPTTIME" );
			assign( "SET_STARTFRAME", TK_FLOAT, "SET_PARM1" );
			assign( "SET_ENDFRAME", TK_FLOAT, "SET_PARM1" );
			assign( "SET_ANIMFRAME", TK_FLOAT, "blue_state" );
			assign( "SET_DPITCH", TK_FLOAT, "pitch" );
			assign( "SET_DYAW", TK_FLOAT, "SET_PARM2" );
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
			end = AddCameraFixtureText( bytes, end, "SET_DELAYSCRIPTTIME" );
			end = AddCameraFixtureTypedFloat( bytes, end, ID_RANDOM, 16777216.0f );
			end = AddIcarusLoopFixtureNumber( bytes, end, 100 );
			end = AddIcarusLoopFixtureNumber( bytes, end, 1000 );
		}
		assign( "SET_ORIGIN", TK_VECTOR, "destination" );
		assign( "SET_ANGLES", TK_VECTOR, "SET_PARM3" );
		assign( "SET_COPY_ORIGIN", TK_STRING, "SET_TARGET" );
		assign( "SET_TARGET", TK_STRING, "SET_TARGETNAME" );
		assign( "SET_TARGETNAME", TK_STRING, "SET_PARM1" );
		assign( "SET_PAINTARGET", TK_STRING, "alias" );
		assign( "SET_TARGET2", TK_STRING, "SET_TARGET" );
		assign( "SET_ORIGIN", TK_VECTOR, "SET_ORIGIN" );
		assign( "SET_ANGLES", TK_VECTOR, "SET_ANGLES" );
		assign( "SET_TELEPORT_DEST", TK_VECTOR, "destination" );
		assign( "SET_TELEPORT_DEST", TK_STRING, "SET_PARM4" );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
		end = AddCameraFixtureText( bytes, end, "SET_TELEPORT_DEST" );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_TAG, float( ID_TAG ) );
		end = AddCameraFixtureText( bytes, end, "arrival" );
		end = AddIcarusLoopFixtureNumber( bytes, end, float( TYPE_ORIGIN ) );
		for ( const char *field : { "SET_ORIGIN", "SET_ANGLES", "SET_TELEPORT_DEST" } ) {
			end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 9 );
			end = AddCameraFixtureText( bytes, end, field );
			end = AddCameraFixtureTypedFloat( bytes, end, TK_VECTOR, float( TK_VECTOR ) );
			end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
			end = AddIcarusLoopFixtureNumber( bytes, end, float( TK_FLOAT ) );
			end = AddCameraFixtureText( bytes, end, "SET_PARM2" );
			end = AddCameraFixtureTypedFloat( bytes, end, ID_RANDOM, 0 );
			end = AddIcarusLoopFixtureNumber( bytes, end, -4.25f );
			end = AddIcarusLoopFixtureNumber( bytes, end, 3.5f );
			end = AddIcarusLoopFixtureNumber( bytes, end, 24 );
		}
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_IF, 8 );
		end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
		end = AddIcarusLoopFixtureNumber( bytes, end, float( TK_VECTOR ) );
		end = AddCameraFixtureText( bytes, end, "SET_ORIGIN" );
		end = AddCameraFixtureTypedFloat( bytes, end, TK_EQUALS, 0.0f );
		end = AddCameraFixtureTypedFloat( bytes, end, TK_VECTOR, float( TK_VECTOR ) );
		for ( int component : { 0, 0, 24 } ) {
			end = AddIcarusLoopFixtureNumber( bytes, end, float( component ) );
		}
		end = AddIcarusRunFixtureText( bytes, end, ID_USE, "matched" );
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
		testFile_t			file;
		icarusView_t		view;
		icarusTranslation_t result;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) && ( !arena || ArenaUseScript( view, result ) ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "live", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "Live actor operands rejected" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "owner.jkxSetScriptField( \"GET:SET_XVELOCITY\", \"SET_PARM2\" )" ) &&
				   strstr( script, "owner.jkxSetScriptField( \"GET:SET_ZVELOCITY\", \"impulse\" )" ) &&
				   strstr( script, "owner.jkxSetScriptField( \"GET:SET_ARMOR\", \"SET_HEALTH\" )" ) &&
				   strstr( script, "owner.jkxSetScriptActorValue( \"SET_YVELOCITY\", -1.5 + sys.random( 4 ) )" ),
			   "Velocity or stat GET lost its receiver or signed random range" );
		if ( !arena ) {
			Check( strstr( script, "\"VALUE:S:SET_FIRE_WEAPON\", \"flag\"" ) &&
					   strstr( script, "\"VALUE:S:SET_DONTSHOOT\", \"SET_PARM2\"" ) &&
					   strstr( script, "\"VALUE:S:SET_FORCED_MARCH\", \"march\"" ) &&
					   strstr( script, "\"VALUE:S:SET_GREET_ALLIES\", \"flag\"" ) &&
					   strstr( script, "\"VALUE:S:SET_NO_COMBAT_TALK\", \"flag\"" ) &&
					   strstr( script, "\"VALUE:S:SET_NO_ALERT_TALK\", \"flag\"" ) &&
					   strstr( script, "\"VALUE:S:SET_USE_SUBTITLES\", \"flag\"" ),
				   "Campaign order consumed its script flag before execution" );
			Check( strstr( script, "\"VALUE:F:SET_FACEBLINKFROWN\", \"duration\"" ) &&
					   strstr( script, "\"VALUE:S:SET_FACEEYESOPENED\", \"SET_PARM1\"" ) &&
					   strstr( script, "owner.jkxSetActor( \"SET_FACEAUX\", 0.5 )" ),
				   "Campaign facial expression dropped a hold or lost the live actor operand" );
		}
		if ( mode == 1 ) {
			Check( strstr( script, "owner.jkxSetActor( \"SET_SAFE_REMOVE\", 1 )" ) &&
					   strstr( script, "owner.jkxSetActor( \"SET_BOBA_JET_PACK\", 0 )" ) &&
					   strstr( script, "\"VALUE:S:SET_SAFE_REMOVE\", \"SET_PARM2\"" ) &&
					   strstr( script, "\"VALUE:S:SET_BOBA_JET_PACK\", \"jets\"" ) &&
					   strstr( script, "\"VALUE:S:SET_FIRE_WEAPON_NO_ANIM\", \"flag\"" ),
				   "Academy actor flag lost literal or computed dispatch" );
			Check( strstr( script, "\"VALUE:L:SET_NO_ANGLES\", \"true\"" ) &&
					   strstr( script, "\"VALUE:L:SET_NO_ANGLES\", \"false\"" ) &&
					   strstr( script, "\"VALUE:S:SET_NO_ANGLES\", \"SET_PARM2\"" ),
				   "Academy NO_ANGLES dropped the pose override, release or computed flag" );
			Check( strstr( script, "\"VALUE:L:SET_WINTER_GEAR\", \"true\"" ) &&
					   strstr( script, "\"VALUE:L:SET_WINTER_GEAR\", \"false\"" ) &&
					   strstr( script, "\"VALUE:S:SET_WINTER_GEAR\", \"SET_PARM2\"" ),
				   "Academy winter gear lost the costume change, restoration or a computed value" );
			Check( strstr( script, "\"VALUE:L:SET_SKIN\", \"models/players/tavion_new/model_possessed.skin\"" ) &&
					   strstr( script, "\"VALUE:S:SET_SKIN\", \"appearance\"" ),
				   "Academy SET_SKIN lost the authored member path or a computed appearance" );
		}
		Check( strstr( script, "\"VALUE:F:SET_FORCE_PUSH_LEVEL\", \"rank\"" ) &&
				   strstr( script, "\"VALUE:S:SET_NO_ACROBATICS\", \"flag\"" ) &&
				   strstr( script, "\"VALUE:S:SET_OBJECTIVE_SHOW\", \"objective\"" ) &&
				   strstr( script, "\"VALUE:S:SET_MISSIONSTATUSTEXT\", \"SET_PARM2\"" ),
			   "Late objective, status or Force operand lost its typed receiver" );
		Check( strstr( script, "\"VALUE:S:SET_CAMERA_GROUP\", \"group\"" ) &&
				   strstr( script, "\"VALUE:S:SET_CAMERA_GROUP_TAG\", \"SET_PARM3\"" ) &&
				   strstr( script, "\"VALUE:F:SET_CAMERA_GROUP_Z_OFS\", \"offset\"" ),
			   "Late camera group, tag or vertical offset lost its typed operand" );
		Check( strstr( script, "\"VALUE:S:SET_MUSIC_STATE\", \"request\"" ) &&
				   strstr( script, "\"VALUE:S:SET_ADDLHANDBOLT_MODEL\", \"prop\"" ) &&
				   strstr( script, "\"VALUE:S:SET_REMOVERHANDBOLT_MODEL\", \"SET_PARM3\"" ) &&
				   strstr( script, "\"VALUE:S:SET_WEAPON\", \"loadout\"" ) &&
				   strstr( script, "\"VALUE:S:SET_ITEM\", \"gear\"" ),
			   "Late music, hand prop or inventory command discarded its string operand" );
		Check( mode != 1 || ( strstr( script, "\"VALUE:S:SET_SECURITY_KEY\", \"message\"" ) &&
							  strstr( script, "\"VALUE:S:SET_SABER2\", \"offhand\"" ) &&
							  strstr( script, "\"VALUE:S:SET_VEHICLE\", \"SET_TARGET\"" ) &&
							  strstr( script, "owner.useNamedTarget( \"ride\", \"SET_VEHICLE\" )" ) ),
			   "Academy campaign lost a live key, offhand order or USE-based vehicle request" );
		Check( mode != 1 || ( strstr( script, "\"VALUE:S:SET_OBJECTIVE_SUCCEEDED_NO_UPDATE\", \"objective\"" ) &&
							  strstr( script, "\"VALUE:S:SET_FORCE_PUSH_FAKE\", \"flag\"" ) &&
							  strstr( script, "\"VALUE:S:SET_FORCE_GRIP\", \"flag\"" ) &&
							  strstr( script, "\"VALUE:F:SET_FORCE_RAGE_LEVEL\", \"rank\"" ) ),
			   "Academy campaign lost the silent, held, fake or additional rank order" );
		Check( !arena || ( strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_OBJECTIVE_SHOW" ) &&
						   !strstr( script, "owner.jkxObjective(" ) ),
			   "Arena objective reached the local campaign" );
		Check( strstr( script, "\"VALUE:S:SET_NOTARGET\", \"alias\"" ) &&
				   strstr( script, "\"VALUE:S:SET_NO_KNOCKBACK\", \"SET_PARM2\"" ) &&
				   strstr( script, "\"VALUE:S:SET_SABERACTIVE\", \"SET_PARM3\"" ) &&
				   strstr( script, "\"VALUE:S:SET_PLAYER_USABLE\", \"SET_PARM4\"" ) &&
				   strstr( script, "\"VALUE:R:SET_SCALE\", \"RANDOM:1 2\"" ),
			   "Synchronous actor SET lost its live flag, scale or source type" );
		Check( mode != 1 ? strstr( script, "\"VALUE:S:SET_FULLNAME\", \"alias\"" ) != NULL
						 : strstr( script, "\"VALUE:F:SET_DAMAGEENTITY\", \"SET_PARM3\"" ) &&
							   strstr( script, "\"VALUE:F:SET_RENDER_CULL_RADIUS\", \"radius\"" ) &&
							   strstr( script, "\"VALUE:S:SET_NO_PVS_CULL\", \"SET_PARM2\"" ),
			   "Actor expression crossed the FULLNAME or Academy-only setter boundary" );
		if ( !arena ) {
			Check( strstr( script, "\"VALUE:S:SET_IGNOREPAIN\", \"flag\"" ) &&
					   strstr( script, "\"VALUE:S:SET_INVINCIBLE\", \"flag\"" ) &&
					   strstr( script, "\"VALUE:F:SET_CLEAN_DAMAGING_ENTS\", \"SET_COUNT\"" ),
				   "Campaign inventory, damage guard or cleanup expression fell through" );
		}
		if ( !arena ) {
			Check( strstr( script, "\"GET:SET_COUNT\", \"SET_PARM2\"" ) &&
					   strstr( script, "\"GET:SET_WAIT\", \"SET_COUNT\"" ) &&
					   strstr( script, "\"GET:SET_MISSIONSTATUSTIME\", \"SET_DELAYSCRIPTTIME\"" ) &&
					   strstr( script,
							   "owner.jkxSetScriptActorValue( \"SET_DELAYSCRIPTTIME\", 100 + sys.random( 900 ) )" ),
				   "SP activation operands lost a runtime read or the authored random delay" );
			Check( strstr( script, "\"GET:SET_STARTFRAME\", \"SET_PARM1\"" ) &&
					   strstr( script, "\"GET:SET_ENDFRAME\", \"SET_PARM1\"" ) &&
					   strstr( script, "\"GET:SET_ANIMFRAME\", \"blue_state\"" ),
				   "Switch and panel frame reads must resolve on the active receiver" );
			Check( strstr( script, "\"GET:SET_DPITCH\", \"pitch\"" ) &&
					   strstr( script, "\"GET:SET_DYAW\", \"SET_PARM2\"" ) &&
					   strstr( script, "jkxIcarusWaitFacing( owner );" ),
				   "SP pitch and yaw GETs must resolve on the active actor and wait for facing" );
		}
		Check( strstr( script, "\"GET:SET_ORIGIN\", \"destination\"" ) &&
				   strstr( script, "\"GET:SET_ANGLES\", \"SET_PARM3\"" ) &&
				   strstr( script, "\"GET:SET_COPY_ORIGIN\", \"SET_TARGET\"" ) &&
				   strstr( script, "\"GET:SET_TARGET\", \"SET_TARGETNAME\"" ) &&
				   strstr( script, "\"GET:SET_TARGETNAME\", \"SET_PARM1\"" ) &&
				   strstr( script, "\"GET:SET_PAINTARGET\", \"alias\"" ) &&
				   strstr( script, "\"GET:SET_TARGET2\", \"SET_TARGET\"" ) &&
				   strstr( script, "\"GET:SET_ORIGIN\", \"SET_ORIGIN\"" ) &&
				   strstr( script, "\"GET:SET_ANGLES\", \"SET_ANGLES\"" ) &&
				   strstr( script, "owner.jkxTestTextVar( \"SET_ORIGIN\", 2," ),
			   "Spatial or target GET did not resolve on the active script receiver" );
		const char *mixed	 = "owner.jkxGetScriptVector( \"GET:SET_PARM2\", \"RANDOM:-4.25 3.5\", \"24\" )";
		const char *origin	 = strstr( script, "owner.jkxSetScriptOrigin( owner.jkxGetScriptVector(" );
		const char *angles	 = origin ? strstr( origin, "owner.jkxSetScriptAngles( owner.jkxGetScriptVector(" ) : NULL;
		const char *teleport = angles ? strstr( angles, "jkxIcarusTeleport( owner, owner.jkxGetScriptVector(" ) : NULL;
		Check(
			teleport && strstr( origin, mixed ) && strstr( origin, mixed ) < angles && strstr( angles, mixed ) &&
				strstr( angles, mixed ) < teleport && strstr( teleport, mixed ) &&
				strstr( script, "jkxIcarusTeleport( owner, owner.jkxGetScriptVector( \"destination\", \"\", \"\" )" ),
			"Spatial SET lost a component or re-evaluated a destination during retries" );
		Check( strstr( script, "jkxIcarusTeleport( owner, owner.jkxGetScriptVector( \"SET_PARM4\", \"S\", \"\" )" ) &&
				   strstr( script, "jkxIcarusTeleport( owner, owner.jkxGetScriptVector( \"arrival\", \"O\", \"\" )" ),
			   "Literal teleport destination lost its typed string or tag operand" );
		if ( arena ) {
			Check( strstr( script, "\"GET:SET_RIGHTMOVE\", \"SET_PARM2\"" ) &&
					   strstr( script,
							   "sys.random( 1 );\n\tsys.println( \"JKX_ICARUS_SERVER_UNSUPPORTED SET_FORWARDMOVE" ) &&
					   !strstr( script, "jkxSetScriptActorValue( \"SET_FORWARDMOVE\"" ) &&
					   !strstr( script, "jkxSetScriptActorValue( \"SET_RIGHTMOVE\"" ),
				   "Arena forced axis skipped operand evaluation or moved an actor" );
		} else {
			Check( strstr( script, "\"GET:SET_RIGHTMOVE\", \"SET_FORWARDMOVE\"" ) &&
					   strstr( script, "\"GET:SET_FORWARDMOVE\", \"SET_COUNT\"" ),
				   "Campaign forced command GET lost its source" );
		}
		end = 8;
		assign( "SET_LEAN", TK_STRING, "side" );
		assign( "SET_LOCKYAW", TK_STRING, "SET_PARM1" );
		assign( "SET_FACE_MOVE_DIR", TK_STRING, "flag" );
		for ( const char *field : { "SET_WALKSPEED", "SET_RUNSPEED", "SET_YAWSPEED", "SET_SHOT_SPACING",
									"SET_FOLLOWDIST", "SET_AIM", "SET_AGGRESSION", "SET_VIGILANCE", "SET_EARSHOT",
									"SET_SHOOTDIST", "SET_VISRANGE", "SET_HFOV", "SET_VFOV" } ) {
			assign( field, TK_FLOAT, "amount" );
		}
		AddTaskProperty( bytes, end, "SET_LEAN", "RiGhT" );
		testFile_t orders;
		Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) && ( !arena || ArenaUseScript( view, result ) ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "stance", &orders, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "Computed NPC stance and movement orders rejected" );
		orders.bytes.Append( 0 );
		const char *stance = reinterpret_cast<const char *>( orders.bytes.Ptr( ) );
		Check( strstr( stance, "\"VALUE:S:SET_LEAN\", \"side\"" ) &&
				   strstr( stance, "\"VALUE:S:SET_LOCKYAW\", \"SET_PARM1\"" ) &&
				   strstr( stance, "\"VALUE:S:SET_FACE_MOVE_DIR\", \"flag\"" ) &&
				   strstr( stance, "\"VALUE:F:SET_YAWSPEED\", \"amount\"" ) &&
				   strstr( stance, "\"VALUE:F:SET_SHOT_SPACING\", \"amount\"" ) &&
				   strstr( stance, "\"VALUE:F:SET_HFOV\", \"amount\"" ) &&
				   ( arena ? strstr( stance, "JKX_ICARUS_SERVER_UNSUPPORTED SET_LEAN" ) &&
								 !strstr( stance, "owner.jkxSetActor" )
						   : strstr( stance, "owner.jkxSetActor( \"SET_LEAN\", 1 )" ) != NULL ),
			   "NPC stance lost the current receiver, numeric source or arena warning" );
		end = 8;
		assign( "SET_XVELOCITY", TK_VECTOR, "SET_PARM2" );
		testFile_t bad;
		Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) &&
				   !WriteIcarusScriptWithRuns( view, "scenes/start", "bad", &bad, result, failure, work,
											   LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "Velocity accepted a vector GET" );
		end = 8;
		assign( "SET_TELEPORT_DEST", TK_FLOAT, "SET_PARM1" );
		testFile_t invalid;
		Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) &&
				   !WriteIcarusScriptWithRuns( view, "scenes/start", "bad", &invalid, result, failure, work,
											   LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "Teleport accepted a scalar GET" );
		if ( arena ) {
			end = 8;
			assign( "SET_TARGET", TK_STRING, "SET_TARGET2" );
			Check( view.Open( bytes, end, bspSettings_t( ), true ) && !ArenaUseScript( view, result ),
				   "Arena exposed a campaign-only target getter" );
		}
	}
}

static void TestIcarusTaskPlacement( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 2048 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end			= AddIcarusRunFixtureText( bytes, 8, ID_TASK, "place" );
	auto		  set			= [ & ]( const char *field, const char *value ) {
		end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 2 );
		end = AddCameraFixtureText( bytes, end, field );
		end = AddCameraFixtureText( bytes, end, value );
	};
	set( "SET_SOLID", "true" );
	end = AddIcarusRunFixtureText( bytes, end, ID_KILL, "enemy" );
	set( "SET_TELEPORT_DEST", "128 0 24" );
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 4 );
	end = AddCameraFixtureText( bytes, end, "SET_TELEPORT_DEST" );
	end = AddCameraFixtureTypedFloat( bytes, end, ID_GET, float( ID_GET ) );
	end = AddIcarusLoopFixtureNumber( bytes, end, float( TK_VECTOR ) );
	end = AddCameraFixtureText( bytes, end, "SET_PARM3" );
	end = AddIcarusRunFixtureText( bytes, end, ID_REMOVE, "clearance" );
	set( "SET_INVISIBLE", "false" );
	end = AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
	end = AddIcarusRunFixtureText( bytes, end, ID_DO, "place" );
	end = AddIcarusRunFixtureText( bytes, end, ID_USE, "release" );
	end = AddIcarusRunFixtureText( bytes, end, ID_WAIT, "place" );
	end = AddIcarusRunFixtureText( bytes, end, ID_USE, "done" );
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		icarusRunFixture_t	child = { };
		testFile_t			file;
		char				failure[ 512 ];
		uint64_t			work = 100000;
		Check( view.Open( bytes, end, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "space", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ),
			   "Mixed placement task failed to translate" );
		file.bytes.Append( 0 );
		const char *script	 = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *solid	 = strstr( script, "jkxIcarusPlace( owner, \"script_solid_space_8\", 1" );
		const char *kill	 = solid ? strstr( solid, "owner.jkxKill( \"enemy\"" ) : NULL;
		const char *position = kill ? strstr( kill, "jkxIcarusPlace( owner, \"script_teleport_space_8\", 0" ) : NULL;
		const char *remove	 = position ? strstr( position, "owner.removeNamedTarget( \"clearance\"" ) : NULL;
		const char *use		 = remove ? strstr( remove, "owner.useNamedTarget( \"release\"" ) : NULL;
		const char *resize =
			use ? strstr( use, "sys.waitForThread( owner.getFloatKey( \"script_solid_space_8\"" ) : NULL;
		const char *move =
			resize ? strstr( resize, "sys.waitForThread( owner.getFloatKey( \"script_teleport_space_8\"" ) : NULL;
		Check( move && strstr( move, "owner.useNamedTarget( \"done\"" ) &&
				   strstr( position, "jkxIcarusPlace( owner, \"script_teleport_space_8\", 0, owner.jkxGetScriptVector( "
									 "\"SET_PARM3\", \"\", \"\" )" ) &&
				   strstr( script, "thread jkxIcarusRetryPlacement(" ) && strstr( script, "owner.jkxRetrySolid()" ) &&
				   strstr( script, "owner.getFloatKey( slot ) != request" ) &&
				   strstr( script, "slot = \"navgoal_serial\"; status = owner.jkxTryTeleport( dest )" ) &&
				   strstr( script, "else { request = jkxIcarusClaimTeleport( owner ); }" ) &&
				   strstr( script, "owner.setKey( \"script_move_task\", \"\" )" ) &&
				   strstr( script, "owner.setKey( \"roff_assignment\", \"\" )" ) &&
				   !strstr( solid, "jkxIcarusTeleport( owner," ),
			   "Deferred solidification or teleport lost its independent receiver join" );
	}
}

static void TestIcarusExpressions( ) {
	TestIcarusTaskCamera( );
	TestIcarusTaskProperties( );
	TestIcarusArenaCamera( );
	TestIcarusVoiceLoopJoin( );
	TestIcarusTaskPlacement( );
	TestIcarusReceiverDepth( );
	TestIcarusCampaignRunnerOperands( );
	TestIcarusLiveActorOperands( );
	TestIcarusComputedField( );
	TestIcarusRunTaskChannels( );
	TestIcarusActorBehaviorNames( );
	TestIcarusReceiverWait( );
	TestIcarusInsertedRunReturn( );
	TestIcarusRetarget( );
	TestIcarusSceneComparison( );
	TestIcarusBehaviorNames( );
	TestBehaviorParameters( );
	TestIcarusDynamicUseScript( );
	TestIcarusEnemyCondition( );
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
	const char *const rejected[] = { "SET_MISSIONSTATUSTIME", "set_objective_lightside", "SET_PARM17" };
	for ( const char *field : rejected ) {
		int end = AddIcarusLoopFixtureBlock( bytes, set, ID_SET, 2 );
		end		= AddCameraFixtureText( bytes, end, field );
		end		= AddCameraFixtureText( bytes, end, "250" );
		end		= AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
		Check( view.Open( bytes, end, bspSettings_t( ), true ) && !ArenaUseScript( view, result ) &&
				   result.offset == set && result.opcode == ID_SET,
			   "Arena accepted a reserved property as a float or parameter" );
	}

	// These two setters have explicit server warning paths. Neither may
	// alter the score, install an SP skip script or discard the next USE.
	int end = AddIcarusLoopFixtureBlock( bytes, set, ID_SET, 2 );
	end		= AddCameraFixtureText( bytes, end, "SET_MUSIC_STATE" );
	end		= AddCameraFixtureText( bytes, end, "action" );
	end		= AddIcarusLoopFixtureBlock( bytes, end, ID_SET, 2 );
	end		= AddCameraFixtureText( bytes, end, "SET_CINEMATIC_SKIPSCRIPT" );
	end		= AddCameraFixtureText( bytes, end, "scenes/skip" );
	end		= AddIcarusRunFixtureText( bytes, end, ID_USE, "continue_arena" );
	end		= AddIcarusLoopFixtureBlock( bytes, end, ID_BLOCK_END, 0 );
	testFile_t warnings;
	work = 100000;
	Check( view.Open( bytes, end, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "arena_warnings", &warnings, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ),
		   "Academy server rejected cinematic warning stubs" );
	warnings.bytes.Append( 0 );
	const char *body  = reinterpret_cast<const char *>( warnings.bytes.Ptr( ) );
	const char *music = strstr( body, "JKX_ICARUS_SERVER_UNSUPPORTED SET_MUSIC_STATE" );
	const char *skip  = music ? strstr( music, "JKX_ICARUS_SERVER_UNSUPPORTED SET_CINEMATIC_SKIPSCRIPT" ) : NULL;
	Check( skip && strstr( skip, "owner.useNamedTarget( \"continue_arena\"" ) &&
			   !strstr( body, "sys.getEntity( \"music_controller\" )" ) &&
			   !strstr( body, "sys.jkxRegisterCinematicSkip(" ),
		   "Arena cinematic setters changed campaign state or lost the continuation" );
}
