static void TestIcarusTasks( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const int	  task		   = AddIcarusLoopFixtureBlock( bytes, 8, ID_FLUSH, 0 );
	int			  offset	   = AddIcarusRunFixtureText( bytes, task, ID_TASK, "prepare" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 100.0f );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_SIGNAL, "Gate Ready" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "prepare" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "prepare" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_WAITSIGNAL, "Gate Ready" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "open_gate" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	char				failure[ 512 ];
	uint64_t			work  = 100000;
	icarusRunFixture_t	child = { };
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "arena_tasks", &file, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ),
		   "Academy arena rejected a receiver flush and a joined signaling task" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	char		joined[ 96 ];
	idStr::snPrintf( joined, sizeof( joined ), "icarus_arena_tasks_task_%d( owner, 1 )", task );
	const char *wait	= strstr( script, "sys.jkxWaitMS( 100.000000000 )" );
	const char *signal	= wait ? strstr( wait, "owner.jkxScriptSignal( \"Gate Ready\", 1 )" ) : NULL;
	const char *flush	= signal ? strstr( signal, "owner.jkxFlushActor()" ) : NULL;
	const char *join	= flush ? strstr( flush, joined ) : NULL;
	const char *consume = join ? strstr( join, "!owner.jkxScriptSignal( \"Gate Ready\", 0 )" ) : NULL;
	Check( consume && strstr( consume, "owner.useNamedTarget( \"open_gate\"" ) && !strstr( join + 1, joined ),
		   "Arena task lost its wait, event order, single join or owner continuation" );

	// A child FLUSH would sever the caller's return path. An ordinary
	// synchronous function call cannot implement that transfer.
	unsigned char root[ 64 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const int	  end		 = AddIcarusRunFixtureText( root, 8, ID_RUN, "scenes/end" );
	child.bytes				 = bytes;
	child.length			 = offset;
	testFile_t rejected;
	Check( view.Open( root, end, bspSettings_t( ), true ) &&
			   !WriteIcarusScriptWithRuns( view, "scenes/start", "arena_tasks", &rejected, result, failure, work,
										   LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ) &&
			   !strcmp( failure, "scripts/scenes/end.ibi" ) && result.opcode == ID_FLUSH && !rejected.bytes.Num( ),
		   "Arena RUN published a child that cannot flush its caller" );

	offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_WAIT, 1 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, -1.0f );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 600001.5f );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 3 );
	offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset = AddCameraFixtureText( bytes, offset, "Delay" );
	testFile_t durations;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScript( view, "durations", &durations, result ),
		   "Rejected valid millisecond and register waits" );
	durations.bytes.Append( 0 );
	script = reinterpret_cast<const char *>( durations.bytes.Ptr( ) );
	Check( strstr( script, "sys.jkxWaitMS( -1.000000000 )" ) && strstr( script, "sys.jkxWaitMS( 600001.500000000 )" ) &&
			   strstr( script, "owner.jkxWaitForVariable( \"Delay\" )" ),
		   "Wait units or late register lookup changed" );
	offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_WAIT, 1 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 1e30f );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && !ArenaUseScript( view, result ),
		   "Accepted a wait outside the native clock range" );
}
