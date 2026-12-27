static void TestIcarusSequence( ) {
	using namespace ravenIcarus;
	unsigned char		bytes[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	icarusView_t		view;
	icarusTranslation_t result;
	int					offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_LOOP, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, -1.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 250.0f );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "pulse" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	testFile_t cycle;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "pulse", &cycle, result ),
		   "Outcast timed loop failed" );
	cycle.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( cycle.bytes.Ptr( ) );
	const char *entry  = strstr( script, "void icarus_pulse( entity owner )" );
	const char *head   = entry ? strstr( entry, "while ( !!owner ) {" ) : NULL;
	const char *wait   = head ? strstr( head, "sys.jkxWaitMS( 250.000000000 )" ) : NULL;
	Check( wait && !strstr( head, "sys.waitFrame();" ) && strstr( wait, "if ( !owner )" ) &&
			   strstr( wait, "owner.useNamedTarget( \"pulse\"" ),
		   "Timed cycle yielded twice or lost cancellation" );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ),
		   "Arena rejected a timed root loop" );
	unsigned char late[ 1024 ];
	memcpy( late, bytes, 29 );
	int tail = AddIcarusRunFixtureText( late, 29, ID_USE, "pulse" );
	tail	 = AddIcarusLoopFixtureBlock( late, tail, ID_WAIT, 1 );
	tail	 = AddIcarusLoopFixtureNumber( late, tail, 250.0f );
	tail	 = AddIcarusLoopFixtureBlock( late, tail, ID_BLOCK_END, 0 );
	testFile_t delayed;
	Check( view.Open( late, tail, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScript( view, "late", &delayed, result ),
		   "Late sleep in polling loop rejected" );
	delayed.bytes.Append( 0 );
	const char *guard = strstr( reinterpret_cast<const char *>( delayed.bytes.Ptr( ) ), "float jkxLoopFrame8 = -1;" );
	guard			  = guard ? strstr( guard, "if ( jkxLoopFrame8 == sys.jkxScriptFrame() )" ) : NULL;
	guard			  = guard ? strstr( guard, "sys.waitFrame();" ) : NULL;
	guard			  = guard ? strstr( guard, "jkxLoopFrame8 = sys.jkxScriptFrame();" ) : NULL;
	guard			  = guard ? strstr( guard, "owner.useNamedTarget(" ) : NULL;
	Check( guard && strstr( guard, "sys.jkxWaitMS(" ), "Late WAIT lost immediate entry or guarded back edge" );
	PutFloat( late + tail - 13, 0.0f );
	Check( view.Open( late, tail, bspSettings_t( ), true ) && !ArenaUseScript( view, result ) &&
			   !WriteIcarusScript( view, "hot", NULL, result ),
		   "Busy arena loop accepted" );
	PutFloat( bytes + 25, 1200.0f );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "longpoll", NULL, result ),
		   "Rejected Academy 1200-iteration poll" );

	offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_IF, 7 );
	offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset = AddCameraFixtureText( bytes, offset, "SET_COUNT" );
	offset = AddCameraFixtureTypedFloat( bytes, offset, TK_LESS_THAN, 0.0f );
	offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset = AddCameraFixtureText( bytes, offset, "SET_PARM16" );
	// A false condition skips the only sleep. Only the repeated tick should yield.
	memcpy( late + 29, bytes + 8, offset - 8 );
	tail = 29 + offset - 8;
	tail = AddIcarusLoopFixtureBlock( late, tail, ID_WAIT, 1 );
	tail = AddIcarusLoopFixtureNumber( late, tail, 125.0f );
	tail = AddIcarusLoopFixtureBlock( late, tail, ID_BLOCK_END, 0 );
	tail = AddIcarusLoopFixtureBlock( late, tail, ID_BLOCK_END, 0 );
	testFile_t polling;
	Check( view.Open( late, tail, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScript( view, "conditional", &polling, result ),
		   "Conditional WAIT rejected" );
	polling.bytes.Append( 0 );
	const char *tick = strstr( reinterpret_cast<const char *>( polling.bytes.Ptr( ) ),
							   "if ( jkxLoopFrame8 == sys.jkxScriptFrame() )" );
	tick			 = tick ? strstr( tick, "sys.waitFrame();" ) : NULL;
	tick			 = tick ? strstr( tick, "owner.jkxCompareActorValues(" ) : NULL;
	Check( tick && strstr( tick, "sys.jkxWaitMS(" ), "Conditional wait lost guarded back edge" );

	offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "next" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	testFile_t condition;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScript( view, "test_count", &condition, result ),
		   "Rejected count against actor parameter" );
	condition.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( condition.bytes.Ptr( ) ),
				   "owner.jkxCompareActorValues( \"SET_COUNT\", 16, \"SET_PARM16\" ) > 0" ) != NULL,
		   "Dynamic comparison lost operand order or failed GET protection" );

	// Routing registers both declarations before the DO. The last body
	// supplies the gait and the outstanding ID joined after the delay.
	offset = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "patrol" );
	for ( int i = 0; i < 2; ++i ) {
		if ( i ) {
			offset = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "patrol" );
		}
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, "SET_WALKING" );
		offset = AddCameraFixtureText( bytes, offset, i ? "false" : "true" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, "SET_RUNNING" );
		offset = AddCameraFixtureText( bytes, offset, i ? "true" : "false" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, "SET_NAVGOAL" );
		offset = AddCameraFixtureText( bytes, offset, i ? "second" : "first" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	}
	offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "patrol" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 300.0f );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "patrol" );
	testFile_t route;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "patrol", &route, result ),
		   "Redefined gait and navigation task failed" );
	route.bytes.Append( 0 );
	script			 = reinterpret_cast<const char *>( route.bytes.Ptr( ) );
	const char *walk = strstr( script, "jkxSetActor( \"SET_WALKING\", 0 )" );
	const char *run	 = walk ? strstr( walk, "jkxSetActor( \"SET_RUNNING\", 1 )" ) : NULL;
	const char *move = run ? strstr( run, "jkxStartNavGoal( \"second\" )" ) : NULL;
	wait			 = move ? strstr( move, "sys.jkxWaitMS( 300.000000000 )" ) : NULL;
	Check( wait && strstr( wait, "jkxIcarusJoinNavGoal( owner, \"second\"" ) &&
			   !strstr( script, "jkxStartNavGoal( \"first\" )" ),
		   "Named task lost last binding, gait order or delayed join" );

	offset						   = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "scene" );
	offset						   = AddIcarusRunFixtureText( bytes, offset, ID_RUN, "scenes/end" );
	offset						   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset						   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "scene" );
	offset						   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "continue" );
	offset						   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "scene" );
	unsigned char	   child[ 64 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	icarusRunFixture_t fixture	   = { child, AddIcarusRunFixtureText( child, 8, ID_USE, "end" ), 0 };
	testFile_t		   linked;
	char			   failure[ 512 ];
	uint64_t		   work = 100000;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "cut", &linked, result, failure, work,
										  LoadIcarusRunFixture, &fixture ) &&
			   fixture.loads == 1,
		   "Detached task containing linked RUN failed" );
	linked.bytes.Append( 0 );
	script			 = reinterpret_cast<const char *>( linked.bytes.Ptr( ) );
	const char *call = strstr( script, "icarus_cut_task_8( owner, 0 )" );
	Check( call && strstr( script, "icarus_cut_run_1( owner );" ) &&
			   strstr( call, "owner.useNamedTarget( \"continue\"" ) && !strstr( call + 1, "icarus_cut_task_8(" ),
		   "Named RUN changed receiver or was issued again at WAIT" );
}
