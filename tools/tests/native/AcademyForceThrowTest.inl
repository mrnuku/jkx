static void TestAcademyForceThrow( ) {
	struct throwCase_t {
		const char *field;
		const char *text;
		int			value;
	};

	const throwCase_t rows[] = { { "SET_FORCE_PUSH", "TrUe", 1 },	   { "SET_FORCE_PUSH", "false", 0 },
								 { "SET_FORCE_PULL", "true", 1 },	   { "SET_FORCE_PULL", "1", 0 },
								 { "SET_FORCE_PUSH", NULL, 0 },		   { "SET_FORCE_PUSH_FAKE", "true", 1 },
								 { "SET_FORCE_PUSH_FAKE", "false", 1 } };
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
		Check( !ArenaUseScript( view, result ), "campaign throw admitted to arena scripts" );
		testFile_t rejected;
		Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "forceThrow", &rejected, result ),
			   "Academy throw admitted to Outcast scripts" );
	}
}
