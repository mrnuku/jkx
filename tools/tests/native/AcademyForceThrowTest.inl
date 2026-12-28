// Copyright (C) 2026 JKX
static void TestAcademyForceThrow( ) {
	struct throwCase_t {
		const char *field;
		const char *text;
		int			value;
	};

	const throwCase_t rows[] = { { "SET_FORCE_PUSH", "TrUe", 1 },	   { "SET_FORCE_PUSH", "false", 0 },
								 { "SET_FORCE_PULL", "true", 1 },	   { "SET_FORCE_PULL", "1", 0 },
								 { "SET_FORCE_PUSH", NULL, 0 },		   { "SET_FORCE_PUSH_FAKE", "true", 1 },
								 { "SET_FORCE_PUSH_FAKE", "false", 1 }, { "SET_FORCE_GRIP", "true", 1 },
								 { "SET_FORCE_GRIP", "false", 0 }, { "SET_AGGRESSION", "5", 5 },
								 { "SET_FORCE_LIGHTNING", "true", 1 }, { "SET_FORCE_LIGHTNING", "false", 0 },
								 { "SET_SABER2", "none", 0 }, { "SET_SABER2", "REMOVE", 0 } };
	for ( const throwCase_t &row : rows ) {
		unsigned char bytes[ 192 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
		offset					   = AddCameraFixtureText( bytes, offset, row.field );
		offset					   = row.text ? AddCameraFixtureText( bytes, offset, row.text )
											  : AddCameraFixtureTypedFloat( bytes, offset, 6, 1.0f );
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
				   WriteIcarusScript( view, "forceThrow", &output, result ),
			   row.field );
		output.bytes.Append( 0 );
		char expected[ 96 ];
		idStr::snPrintf( expected, sizeof( expected ), "owner.jkxSetActor( \"%s\", %d )", row.field, row.value );
		Check( strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ), expected ) != NULL, row.field );
		// Academy MP already accepts aggression as a server stub.
		Check( ArenaUseScript( view, result ) == ( !strcmp( row.field, "SET_AGGRESSION" ) ),
			   "changed arena eligibility for an actor command" );
		testFile_t rejected;
		Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "forceThrow", &rejected, result ),
			   "Academy actor command admitted to Outcast scripts" );
	}
	// kor2/midboss_ls_2 assigns the Sith sword to a single receiver.
	// Keep both numbered assignments as literal names in the VM.
	for ( const char *field : { "SET_SABER1", "SET_SABER2" } ) {
		const char	 *name		   = !strcmp( field, "SET_SABER1" ) ? "sith_sword" : "single_1";
		unsigned char bytes[ 192 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, ravenIcarus::ID_SET, 2 );
		offset					   = AddCameraFixtureText( bytes, offset, field );
		offset					   = AddCameraFixtureText( bytes, offset, name );
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "hilt", &output, result ),
			   field );
		output.bytes.Append( 0 );
		char expected[ 96 ];
		idStr::snPrintf( expected, sizeof( expected ), "jkxSetScriptField( \"VALUE:L:%s\", \"%s\" )", field, name );
		Check( strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ), expected ) != NULL, field );
		Check( !ArenaUseScript( view, result ), "campaign hilt in arena" );
		testFile_t rejected;
		Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "hilt", &rejected, result ),
			   "campaign hilt in Outcast" );
	}
	const char *const invalidFields[] = { "SET_FORCE_GRIP", "SET_FORCE_LIGHTNING", "SET_AGGRESSION", "SET_SABER1",
										  "SET_SABER2" };
	for ( const char *field : invalidFields ) {
		unsigned char bytes[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int offset = AddIcarusLoopFixtureBlock( bytes, 8, ravenIcarus::ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, field );
		offset = AddCameraFixtureText( bytes, offset, "5x" );
		icarusView_t view;
		icarusTranslation_t result;
		testFile_t output;
		Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
				   !WriteIcarusScript( view, "badOrder", &output, result ), "malformed Academy actor operand" );
	}
	unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int offset = 8;
	const char *const callbacks[] = { "SET_PAINSCRIPT", "SET_DEATHSCRIPT" };
	for ( const char *field : callbacks ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ravenIcarus::ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, field );
		offset = AddCameraFixtureText( bytes, offset, "scenes/end" );
	}
	unsigned char child[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	icarusRunFixture_t fixture = { child, AddIcarusRunFixtureText( child, 8, 29, "reaction" ), 0 };
	icarusView_t view;
	icarusTranslation_t result;
	char failure[ 512 ];
	uint64_t work = 4096;
	testFile_t output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "start", &output, result, failure, work,
										  LoadIcarusRunFixture, &fixture ) && fixture.loads == 1,
		   "Academy pain and death handlers must bind a shared program once" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( script, "owner.setKey( \"actor_pain_function\", \"jk3::icarus_start_run_1\" )" ) &&
			   strstr( script, "owner.setKey( \"death_function\", \"jk3::icarus_start_run_1\" )" ) &&
			   !strstr( script, "icarus_start_run_1( owner );" ), "event handlers executed during binding" );
	fixture.bytes = NULL;
	work = 4096;
	testFile_t missing;
	Check( !WriteIcarusScriptWithRuns( view, "scenes/start", "start", &missing, result, failure, work,
									   LoadIcarusRunFixture, &fixture ), "missing pain callback accepted" );
}
