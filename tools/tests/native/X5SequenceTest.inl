// Copyright (C) 2026 JKX
static void TestIcarusSequence( ) {
	using namespace ravenIcarus;
	unsigned char		bytes[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	icarusView_t		view;
	icarusTranslation_t result;
	int					offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_LOOP, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, -1.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 250.0f );
	const int waitValue		   = offset - 4;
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
	// Raven checks time strictly after the deadline, so even WAIT(0) advances a tick.
	for ( int academy = 0; academy < 2; ++academy ) {
		for ( int fraction = 0; fraction < 2; ++fraction ) {
			PutFloat( bytes + waitValue, fraction ? 0.25f : 0.0f );
			testFile_t shortPoll;
			Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
					   ( !academy || ArenaUseScript( view, result ) ) &&
					   WriteIcarusScript( view, "short_poll", &shortPoll, result ),
				   "Zero or sub-millisecond root poll rejected" );
			shortPoll.bytes.Append( 0 );
			const char *start = strstr( reinterpret_cast<const char *>( shortPoll.bytes.Ptr( ) ),
										"void icarus_short_poll( entity owner ) {" );
			const char *loop  = start ? strstr( start, "while ( !!owner ) {" ) : NULL;
			const char *delay =
				loop ? strstr( loop, fraction ? "sys.jkxWaitMS( 0.250000000 )" : "sys.jkxWaitMS( 0.000000000 )" )
					 : NULL;
			Check( delay && !strstr( loop, "sys.waitFrame();" ) && strstr( delay, "if ( !owner )" ) &&
					   strstr( delay, "owner.useNamedTarget( \"pulse\"" ),
				   "Short root poll lost its delay or yielded twice" );
		}
	}
	PutFloat( bytes + waitValue, 250.0f );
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
	Check( view.Open( late, tail, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScript( view, "late_zero", NULL, result ),
		   "Late WAIT(0) rejected" );
	PutFloat( late + tail - 13, -1.0f );
	for ( int academy = 0; academy < 2; ++academy ) {
		Check( view.Open( late, tail, bspSettings_t( ), academy != 0 ) &&
				   ( !academy || !ArenaUseScript( view, result ) ) && !WriteIcarusScript( view, "hot", NULL, result ),
			   "Negative WAIT accepted as a polling delay" );
	}
	PutFloat( bytes + 25, 1200.0f );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "longpoll", NULL, result ),
		   "Rejected Academy 1200-iteration poll" );
	PutFloat( bytes + 25, 4096.0f );
	testFile_t extended;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScript( view, "extended", &extended, result ),
		   "Rejected a long timed poll" );
	extended.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( extended.bytes.Ptr( ) ), "jkxLoop8 < 4096" ),
		   "Long polling count was clamped" );
	PutFloat( bytes + 25, 16777218.0f );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && !ArenaUseScript( view, result ) &&
			   !WriteIcarusScript( view, "overflow", NULL, result ),
		   "Admitted a loop whose float counter can stall" );
	PutFloat( late + 25, 4096.0f );
	Check( view.Open( late, tail, bspSettings_t( ), true ) && !ArenaUseScript( view, result ) &&
			   !WriteIcarusScript( view, "burst", NULL, result ),
		   "Admitted an oversized burst without a guaranteed sleep" );
	PutFloat( late + 25, -1.0f );

	offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_IF, 7 );
	offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset = AddCameraFixtureText( bytes, offset, "SET_COUNT" );
	offset = AddCameraFixtureTypedFloat( bytes, offset, TK_LESS_THAN, 0.0f );
	offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset = AddCameraFixtureText( bytes, offset, "SET_PARM16" );
	// CheckFlush clears only the reached sequence's return link. An untaken
	// IF must still reach the next command. A retained loop gets its back edge.
	for ( int loop = 0; loop < 2; ++loop ) {
		unsigned char branch[ 1024 ];
		memcpy( branch, bytes, offset );
		int cursor = offset;
		if ( loop ) {
			cursor = AddIcarusLoopFixtureBlock( branch, 8, ID_LOOP, 1 );
			cursor = AddIcarusLoopFixtureNumber( branch, cursor, 2.0f );
		}
		cursor = AddIcarusLoopFixtureBlock( branch, cursor, ID_FLUSH, 0 );
		cursor = AddIcarusRunFixtureText( branch, cursor, ID_USE, "inside" );
		cursor = AddIcarusLoopFixtureBlock( branch, cursor, ID_BLOCK_END, 0 );
		cursor = AddIcarusRunFixtureText( branch, cursor, ID_USE, "outside" );
		testFile_t flushed;
		Check( view.Open( branch, cursor, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
				   WriteIcarusScript( view, "flush", &flushed, result ),
			   "Nested FLUSH rejected" );
		flushed.bytes.Append( 0 );
		const char *command = strstr( reinterpret_cast<const char *>( flushed.bytes.Ptr( ) ), "owner.jkxFlushActor()" );
		command				= command ? strstr( command, "\"inside\"" ) : NULL;
		command				= command ? strstr( command, loop ? "\n}\n\treturn;\n" : "\n\treturn;\n}\n" ) : NULL;
		Check( command && strstr( command, "\"outside\"" ), "FLUSH detached at the wrong branch boundary" );
	}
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

	// An IF enclosing the loop must not move its poll outside the condition.
	unsigned char nested[ 1024 ];
	memcpy( nested, bytes, offset );
	int at = AddIcarusLoopFixtureBlock( nested, offset, ID_LOOP, 1 );
	at	   = AddIcarusLoopFixtureNumber( nested, at, -1.0f );
	at	   = AddIcarusLoopFixtureBlock( nested, at, ID_WAIT, 1 );
	at	   = AddIcarusLoopFixtureNumber( nested, at, 0.0f );
	at	   = AddIcarusRunFixtureText( nested, at, ID_USE, "pulse" );
	at	   = AddIcarusLoopFixtureBlock( nested, at, ID_BLOCK_END, 0 );
	at	   = AddIcarusLoopFixtureBlock( nested, at, ID_BLOCK_END, 0 );
	testFile_t nestedPoll;
	Check( view.Open( nested, at, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScript( view, "nested_poll", &nestedPoll, result ),
		   "Conditional nested polling loop rejected" );
	nestedPoll.bytes.Append( 0 );
	const char *inside =
		strstr( reinterpret_cast<const char *>( nestedPoll.bytes.Ptr( ) ), "owner.jkxCompareActorValues(" );
	inside = inside ? strstr( inside, "while ( !!owner ) {" ) : NULL;
	inside = inside ? strstr( inside, "sys.jkxWaitMS( 0.000000000 )" ) : NULL;
	Check( inside && strstr( inside, "owner.useNamedTarget( \"pulse\"" ) && !strstr( inside, "sys.waitFrame();" ),
		   "Conditional nested poll lost its tick or target" );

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
	int lastTask = 0;
	offset = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "patrol" );
	for ( int i = 0; i < 2; ++i ) {
		if ( i ) {
			lastTask = offset;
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
	char		lastCall[ 80 ];
	char		lastKey[ 80 ];
	idStr::snPrintf( lastCall, sizeof( lastCall ), "icarus_patrol_task_%d( owner, 0 )", lastTask );
	idStr::snPrintf( lastKey, sizeof( lastKey ), "\"navtask_patrol_%d\"", lastTask );
	const char *issue  = move ? strstr( move, lastCall ) : NULL;
	wait			   = issue ? strstr( issue, "sys.jkxWaitMS( 300.000000000 )" ) : NULL;
	const char *joined = wait ? strstr( wait, "jkxIcarusJoinNavGoal(" ) : NULL;
	Check( joined && strstr( joined, lastKey ) && !IcarusBodyContains( script, "icarus_patrol_task_8( owner, 0 )" ),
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
			   strstr( call, "owner.useNamedTarget( \"continue\"" ) &&
			   !IcarusBodyContains( call + 1, "icarus_cut_task_8(" ),
		   "Named RUN changed receiver or was issued again at WAIT" );

	// ParseRun registers in lexical order before the first DO. The last
	// occurrence must win even when it came from an already loaded file.
	unsigned char group[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  size		   = AddIcarusRunFixtureText( group, 8, ID_TASK, "raise" );
	size					   = AddIcarusRunFixtureText( group, size, ID_USE, "fromChild" );
	size					   = AddIcarusLoopFixtureBlock( group, size, ID_BLOCK_END, 0 );
	const int declarationSize  = size - 8;
	size					   = AddIcarusLoopFixtureBlock( group, size, ID_EOF, 0 );
	offset					   = AddIcarusRunFixtureText( bytes, 8, ID_DO, "raise" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "raise" );
	const int firstRun		   = offset;
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_RUN, "scenes/end" );
	const int parentGroup	   = offset;
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "raise" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "fromParent" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	const int lastGroup		   = firstRun + declarationSize + offset - parentGroup;
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_RUN, "scenes/end" );
	char expected[ 96 ];
	idStr::snPrintf( expected, sizeof( expected ), "if ( !icarus_route_task_%d( owner, 1 )", lastGroup );
	for ( int mode = 0; mode < 3; ++mode ) {
		testFile_t		   route;
		icarusRunFixture_t source = { group, size, 0 };
		work					  = 100000;
		Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "route", &route, result, failure, work,
											  LoadIcarusRunFixture, &source, NULL, NULL, false, false, mode == 2 ) &&
				   source.loads == 1,
			   "Repeated task import failed or reloaded a shared file" );
		route.bytes.Append( 0 );
		const char *program = reinterpret_cast<const char *>( route.bytes.Ptr( ) );
		Check( IcarusBodyContains( program, expected ) && !strstr( program, "icarus_route_run_1( owner );" ),
			   "Cross-file forward DO ignored the final declaration" );
	}

	// A callee with independent groups keeps its own native return path.
	offset						   = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "other" );
	offset						   = AddIcarusRunFixtureText( bytes, offset, ID_RUN, "scenes/end" );
	offset						   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset						   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "other" );
	icarusRunFixture_t independent = { group, size, 0 };
	testFile_t		   separate;
	work = 100000;
	Check( view.Open( bytes, offset ) && WriteIcarusScriptWithRuns( view, "scenes/start", "apart", &separate, result,
																	failure, work, LoadIcarusRunFixture, &independent ),
		   "Unrelated task groups interfered" );
	separate.bytes.Append( 0 );
	const char *program = reinterpret_cast<const char *>( separate.bytes.Ptr( ) );
	Check( strstr( program, "void icarus_apart_run_1( entity owner ) {" ) &&
			   strstr( program, "icarus_register_apart_run_1( owner, owner, \"\" );" ) &&
			   strstr( program, "icarus_register_apart_run_1( owner, owner, \"apart_8\" );" ) &&
			   strstr( program, "icarus_routed_apart_run_1( owner );" ) &&
			   !strstr( program, "icarus_apart_run_1( owner );" ),
		   "Independent RUN lost its public entry or registered again during playback" );

	// A deferred handler gets a fresh sequencer. Its names never enter
	// the installing receiver, even when both bodies are in one output.
	offset						= AddIcarusLoopFixtureBlock( bytes, 8, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "SET_PAINSCRIPT" );
	offset						= AddCameraFixtureText( bytes, offset, "scenes/end" );
	const int deferredEnd		= offset;
	offset						= AddIcarusRunFixtureText( bytes, offset, ID_DO, "raise" );
	icarusRunFixture_t deferred = { group, size, 0 };
	testFile_t		   installed;
	work = 100000;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "scope", &installed, result, failure, work,
										  LoadIcarusRunFixture, &deferred ),
		   "Caller could not invoke a receiver group after assigning pain behavior" );
	installed.bytes.Append( 0 );
	const char *caller =
		strstr( reinterpret_cast<const char *>( installed.bytes.Ptr( ) ), "void icarus_scope( entity owner ) {" );
	Check( caller && IcarusBodyContains( caller, "if ( !owner.jkxCallTask( \"raise\", 0 ) )" ) &&
			   !IcarusBodyContains( caller, "icarus_scope_run_1_task_" ) &&
			   !IcarusBodyContains( caller, "owner.jkxBindTask(" ),
		   "A deferred assignment exported its groups into the caller" );
	testFile_t isolated;
	offset = AddIcarusRunFixtureText( bytes, deferredEnd, ID_RUN, "scenes/end" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "raise" );
	work   = 100000;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "scope", &isolated, result, failure, work,
										  LoadIcarusRunFixture, &deferred ) &&
			   deferred.loads == 2,
		   "A deferred program could not also participate in RUN" );
	isolated.bytes.Append( 0 );
	const char *dual = reinterpret_cast<const char *>( isolated.bytes.Ptr( ) );
	Check( strstr( dual, "void icarus_scope_run_1( entity owner )" ) && strstr( dual, "if ( !icarus_scope_task_" ),
		   "Shared file lost its public entry or synchronous binding" );

	offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_AFFECT, 2 );
	offset = AddCameraFixtureText( bytes, offset, "receiver" );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_RUN, "scenes/end" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "raise" );
	work   = 100000;
	testFile_t affected;
	Check( view.Open( bytes, offset ) && WriteIcarusScriptWithRuns( view, "scenes/start", "scope", &affected, result,
																	failure, work, LoadIcarusRunFixture, &deferred ),
		   "Receiver lookup after an AFFECT failed to translate" );
	affected.bytes.Append( 0 );
	caller = strstr( reinterpret_cast<const char *>( affected.bytes.Ptr( ) ), "void icarus_scope( entity owner ) {" );
	Check( caller && IcarusBodyContains( caller, "if ( !owner.jkxCallTask( \"raise\", 0 ) )" ) &&
			   !IcarusBodyContains( caller, "icarus_scope_task_" ) &&
			   !IcarusBodyContains( caller, "owner.jkxBindTask(" ),
		   "AFFECT leaked an imported group" );

	// Child starts a move declared in the caller, which joins after RUN.
	offset = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "slide" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_MOVE, 5 );
	offset = AddCameraFixtureTypedFloat( bytes, offset, TK_VECTOR, float( TK_VECTOR ) );
	for ( int axis = 0; axis < 3; ++axis ) {
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 12.0f );
	}
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 350.0f );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_RUN, "scenes/end" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "after" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "slide" );
	size   = AddIcarusRunFixtureText( group, 8, ID_DO, "slide" );
	for ( int mode = 0; mode < 3; ++mode ) {
		testFile_t		   route;
		icarusRunFixture_t source = { group, size, 0 };
		work					  = 100000;
		Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "cross", &route, result, failure, work,
											  LoadIcarusRunFixture, &source, NULL, NULL, false, false, mode == 2 ),
			   "Child DO lost parent group" );
		route.bytes.Append( 0 );
		const char *start = strstr( reinterpret_cast<const char *>( route.bytes.Ptr( ) ),
									"owner.setKey( \"script_move_task\", \"cross_8\"" );
		const char *after = start ? strstr( start, "owner.useNamedTarget( \"after\"" ) : NULL;
		Check( after && strstr( after, "owner.getKey( \"script_move_task\" ) == \"cross_8\"" ),
			   "Parent did not join the child's movement" );
	}
	size					   = AddIcarusRunFixtureText( group, 8, ID_DO, "Slide" );
	icarusRunFixture_t missing = { group, size, 0 };
	testFile_t		   failed;
	work = 100000;
	Check( WriteIcarusScriptWithRuns( view, "scenes/start", "cross", &failed, result, failure, work,
									  LoadIcarusRunFixture, &missing ),
		   "Unknown child DO failed to translate" );
	failed.bytes.Append( 0 );
	const char *caseMismatch = reinterpret_cast<const char *>( failed.bytes.Ptr( ) );
	Check( strstr( caseMismatch, "if ( !owner.jkxCallTask( \"Slide\", 0 ) )" ) &&
			   !IcarusBodyContains( caseMismatch, "icarus_cross_task_8( owner," ),
		   "Case-mismatched child DO used the parent's local task" );
}
