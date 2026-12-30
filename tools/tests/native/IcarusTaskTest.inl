// Copyright (C) 2026 JKX
static void TestIcarusBehaviorAndRoffTasks( ) {
	using namespace ravenIcarus;
	for ( int mode = 0; mode < 3; ++mode ) {
		const bool arena = mode == 2;
		for ( int scenario = 0; scenario < 3; ++scenario ) {
			const bool	  roff		   = scenario == 2;
			const bool	  delayed	   = scenario != 0;
			unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
			int			  offset	   = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "advance" );
			if ( roff ) {
				offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_PLAY, 2 );
				offset = AddCameraFixtureText( bytes, offset, "PLAY_ROFF" );
				offset =
					AddCameraFixtureText( bytes, offset, arena ? "tracks/test" : "roff/cinematic3_crystal_rotate" );
				offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "track_started" );
			} else {
				offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
				offset = AddCameraFixtureText( bytes, offset, "SET_BEHAVIOR_STATE" );
				offset = AddCameraFixtureText( bytes, offset, "BS_ADVANCE_FIGHT" );
				offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
				offset = AddCameraFixtureText( bytes, offset, "SET_ANIM_UPPER" );
				offset = AddCameraFixtureText( bytes, offset, "BOTH_CONSOLE1" );
			}
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
			offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "advance" );
			if ( delayed ) {
				offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "between" );
			}
			offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "advance" );
			icarusView_t		view;
			icarusTranslation_t result;
			icarusRunFixture_t	child = { };
			char				failure[ 512 ];
			uint64_t			work = 100000;
			testFile_t			file;
			idList<icarusRoffRequest_t> motions;
			Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
					   WriteIcarusScriptWithRuns( view, "scenes/start", "advance", &file, result, failure, work,
												  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena,
												  &motions ),
				   "Mixed behavior or ROFF task failed to translate" );
			if ( roff && !arena ) {
				Check( motions.Num( ) == 1 && !motions[ 0 ].receiver[ 0 ] &&
						   !strcmp( motions[ 0 ].path, "roff/cinematic3_crystal_rotate" ),
					   "Root PLAY must retain the script owner as its receiver" );
			}
			file.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const char *first =
				roff ? ( arena ? "owner.jkxStartNamedRoff( \"tracks/test\" )"
							   : "owner.jkxStartNamedRoff( \"roff/cinematic3_crystal_rotate\" )" )
					 : ( arena ? "owner.jkxSetScriptField( \"SET_BEHAVIOR_STATE\", \"BS_ADVANCE_FIGHT\" )"
							   : "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 12 )" );
			const char *second =
				roff ? "owner.useNamedTarget( \"track_started\"" : "owner.jkxPlayUpperAnim( \"BOTH_CONSOLE1\" )";
			const char *slot   = roff ? "\"script_roff_advance_8\"" : "\"script_behavior_advance_8\"";
			const char *serial = roff ? "\"roff_token\"" : "\"advanceFightSerial\"";
			const char *pending =
				roff ? ( arena ? "\"roff_assignment\"" : "\"roff_active\"" ) : "\"advanceFightPending\"";
			const char *issued	   = strstr( script, first );
			const char *token	   = issued ? strstr( issued, slot ) : NULL;
			const char *assignment = issued ? strstr( issued, serial ) : NULL;
			const char *next	   = issued ? strstr( issued, second ) : NULL;
			const char *call	   = "icarus_advance_task_8( owner, 0 )";
			const char *dispatch   = next ? strstr( next, call ) : NULL;
			const char *join = delayed && dispatch ? strstr( dispatch, "owner.useNamedTarget( \"between\"" ) : dispatch;
			const char *wait = issued ? strstr( issued, "sys.waitFrame()" ) : NULL;
			Check( join && token && token < next && assignment && assignment < next && wait && wait > join &&
					   !IcarusBodyContains( dispatch + 1, call ) && !strstr( issued + 1, first ),
				   "Mixed task blocked before issuing all commands or WAIT reissued an order" );
			// Arena playback can finish while its task assignment is still pending.
			Check( join && strstr( join, slot ) && strstr( join, serial ) && strstr( join, pending ) &&
					   ( !roff || !arena || !strstr( join, "\"roff_active\"" ) ) &&
					   ( roff ||
						 ( strstr( join, "\"script_upper_advance_8\"" ) && strstr( join, "\"anim_task_upper\"" ) ) ),
				   "Named WAIT lost the original behavior, animation or ROFF assignment" );
		}
	}
}

static void TestIcarusFacingTask( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "turn" );
	const char	 *fields[]	   = { "SET_LOCATION", "SET_DYAW", "SET_DPITCH", "SET_VIEWTARGET", "SET_ANIM_UPPER" };
	const char	 *values[]	   = { "courtyard", NULL, NULL, "beacon", "BOTH_CONSOLE1" };
	for ( int i = 0; i < 5; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, fields[ i ] );
		offset = values[ i ] ? AddCameraFixtureText( bytes, offset, values[ i ] )
							 : AddIcarusLoopFixtureNumber( bytes, offset, i == 1 ? 90 : 15 );
	}
	offset			  = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	const int afterDo = AddIcarusRunFixtureText( bytes, offset, ID_DO, "turn" );
	for ( int delayed = 0; delayed < 2; ++delayed ) {
		offset = afterDo;
		if ( delayed ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 25 );
		}
		offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "turn" );
		for ( int mode = 0; mode < 3; ++mode ) {
			const bool			arena = mode == 2;
			icarusView_t		view;
			icarusTranslation_t result;
			icarusRunFixture_t	child = { };
			char				failure[ 512 ];
			uint64_t			work = 100000;
			testFile_t			file;
			Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
					   WriteIcarusScriptWithRuns( view, "scenes/start", "turn", &file, result, failure, work,
												  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
				   "Mixed location, facing and animation task failed to translate" );
			file.bytes.Append( 0 );
			const char *script	 = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const char *location = strstr( script, arena ? "JKX_ICARUS_SERVER_UNSUPPORTED SET_LOCATION"
														 : "jkxIcarusStartLocation( owner, \"courtyard\" )" );
			const char *yaw		 = location ? strstr( location, arena ? "JKX_ICARUS_SERVER_UNSUPPORTED SET_DYAW"
																	  : "owner.jkxSetActor( \"SET_DYAW\", 90 )" )
											: NULL;
			const char *pitch	 = yaw ? strstr( yaw, arena ? "JKX_ICARUS_SERVER_UNSUPPORTED SET_DPITCH"
															: "owner.jkxSetActor( \"SET_DPITCH\", 15 )" )
									   : NULL;
			const char *target	 = pitch ? strstr( pitch, arena ? "JKX_ICARUS_SERVER_UNSUPPORTED SET_VIEWTARGET"
																: "owner.jkxViewTarget( \"beacon\" )" )
										 : NULL;
			const char *anim	 = target ? strstr( target, "owner.jkxPlayUpperAnim( \"BOTH_CONSOLE1\" )" ) : NULL;
			const char *call	 = "icarus_turn_task_8( owner, 0 )";
			const char *dispatch = anim ? strstr( anim, call ) : NULL;
			const char *join	 = delayed && dispatch ? strstr( dispatch, "sys.jkxWaitMS( 25." ) : dispatch;
			const char *wait	 = location ? strstr( location, "sys.waitFrame()" ) : NULL;
			Check( join && wait && wait > join && !IcarusBodyContains( dispatch + 1, call ) &&
					   !strstr( location, "jkxIcarusWaitFacing( owner )" ) &&
					   strstr( join, "\"script_upper_turn_8\"" ) && strstr( join, "\"script_facing_turn_8\"" ),
				   "Location or facing blocked a parallel order or failed to join its assigned channel" );
			if ( arena ) {
				// Retail MP still assigns TID_ANGLE_FACE after its warning.
				// Q3_SetLocation returns true and issues no TID_LOCATION.
				Check( !strstr( script, "\"script_location_turn_8\"" ) &&
						   !strstr( script, "owner.jkxViewTarget( \"beacon\"" ) &&
						   !strstr( script, "owner.jkxSetActor( \"SET_DYAW\"" ) &&
						   !strstr( script, "owner.jkxSetActor( \"SET_DPITCH\"" ),
					   "Arena dispatched campaign actor orders" );
			} else {
				const char *worker =
					location
						? strstr( location, "sys.waitForThread( owner.getFloatKey( \"script_location_turn_8\" ) )" )
						: NULL;
				const char *facing = location ? strstr( location, "jkxIcarusJoinFacing( owner," ) : NULL;
				Check( join && worker && worker > join && facing && facing > join,
					   "Campaign task did not defer location and facing completion to WAIT" );
			}
		}
	}
}

static void TestIcarusMixedActorTask( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ]	= { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset		= AddIcarusRunFixtureText( bytes, 8, ID_TASK, "mix" );
	const char	 *orders[][ 2 ] = {
		{ "SET_NAVGOAL", "post" }, { "SET_ANIM_UPPER", "BOTH_CONSOLE1" }, { "SET_ANIM_LOWER", "BOTH_RUN1" } };
	for ( const char *( &order )[ 2 ] : orders ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, order[ 0 ] );
		offset = AddCameraFixtureText( bytes, offset, order[ 1 ] );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	// The first WAIT on a fresh script invocation cannot inherit prior orders.
	offset			  = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "mix" );
	const int afterDo = AddIcarusRunFixtureText( bytes, offset, ID_DO, "mix" );
	for ( int delayed = 0; delayed < 2; ++delayed ) {
		offset = afterDo;
		if ( delayed ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 25 );
		}
		offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "mix" );
		for ( int mode = 0; mode < 3; ++mode ) {
			const bool			arena = mode == 2;
			icarusView_t		view;
			icarusTranslation_t result;
			icarusRunFixture_t	child = { };
			char				failure[ 512 ];
			uint64_t			work = 100000;
			testFile_t			file;
			Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
					   WriteIcarusScriptWithRuns( view, "scenes/start", "mix", &file, result, failure, work,
												  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
				   "Mixed navigation and animation task failed to translate" );
			file.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const char *nav	   = strstr( script, arena ? "JKX_ICARUS_SERVER_UNSUPPORTED SET_NAVGOAL"
													   : "owner.jkxStartNavGoal( \"post\" )" );
			const char *upper  = nav ? strstr( nav, "owner.jkxPlayUpperAnim( \"BOTH_CONSOLE1\" )" ) : NULL;
			const char *upperKey =
				upper ? strstr( upper, "owner.setKey( \"script_upper_mix_8\", owner.getKey( \"anim_task_serial\" )" )
					  : NULL;
			const char *lower = upperKey ? strstr( upperKey, "owner.jkxPlayLowerAnim( \"BOTH_RUN1\" )" ) : NULL;
			const char *lowerKey =
				lower ? strstr( lower, "owner.setKey( \"script_lower_mix_8\", owner.getKey( \"anim_task_serial\" )" )
					  : NULL;
			const char *call	 = "icarus_mix_task_8( owner, 0 )";
			const char *dispatch   = lowerKey ? strstr( lowerKey, call ) : NULL;
			const char *join	   = delayed && dispatch ? strstr( dispatch, "sys.jkxWaitMS( 25." ) : dispatch;
			const char *entry		 = lowerKey ? strstr( lowerKey, "void icarus_mix( entity owner ) {" ) : NULL;
			const char *registration =
				strstr( script, "icarus_register_mix( entity owner, entity keeper, string group ) {" );
			const char *end = registration ? strstr( registration, "\n}" ) : NULL;
			const char *upperReset =
				registration ? strstr( registration, "owner.setKey( \"script_upper_mix_8\", \"\" )" ) : NULL;
			const char *lowerReset =
				registration ? strstr( registration, "owner.setKey( \"script_lower_mix_8\", \"\" )" ) : NULL;
			const char *route	  = entry ? strstr( entry, "icarus_register_mix( owner, owner, \"\" );" ) : NULL;
			const char *firstWait = entry ? strstr( entry, "owner.getKey( \"script_upper_mix_8\" )" ) : NULL;
			const char *wait	  = nav ? strstr( nav, "sys.waitFrame()" ) : NULL;
			Check( upperReset && lowerReset && end && upperReset < end && lowerReset < end && route && firstWait &&
					   dispatch && route < firstWait && firstWait < dispatch,
				   "Mixed receiver retained prior invocation tokens before the first WAIT" );
			Check( join && wait && entry && wait > entry && strstr( join, "sys.waitFrame()" ) &&
					   !IcarusBodyContains( dispatch + 1, call ),
				   "Mixed DO waited before dispatching all channels or WAIT restarted the task" );
			Check( join && strstr( join, "\"script_upper_mix_8\"" ) && strstr( join, "\"anim_task_upper\"" ) &&
					   strstr( join, "\"script_lower_mix_8\"" ) && strstr( join, "\"anim_task_lower\"" ),
				   "Mixed WAIT lost an animation channel or its assigned serial" );
			if ( arena ) {
				Check( !strstr( script, "owner.jkxStartNavGoal( \"post\"" ) && join &&
						   !strstr( join, "jkxIcarusJoinNavGoal(" ) && !strstr( join, "\"anim_hold_until\"" ) &&
						   !strstr( join, "\"anim_hold_legs_until\"" ),
					   "Arena task waited for a campaign navigation or animation hold" );
			} else {
				Check( join && strstr( join, "\"anim_hold_until\"" ) && strstr( join, "\"anim_hold_legs_until\"" ) &&
						   ( strstr( join, "jkxIcarusJoinNavGoal(" ) || strstr( join, "owner.jkxNavGoalStatus(" ) ),
					   "Campaign task did not join the navigation and both animation holds" );
			}
		}
	}
}

static void TestIcarusParallelTask( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "parallel" );
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, i ? ID_ROTATE : ID_MOVE, 5 );
		offset = AddCameraFixtureTypedFloat( bytes, offset, TK_VECTOR, float( TK_VECTOR ) );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, i ? 0 : 32 );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, i ? 90 : 0 );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 0 );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, i ? 500 : 250 );
	}
	offset			  = AddIcarusLoopFixtureBlock( bytes, offset, ID_SOUND, 2 );
	offset			  = AddCameraFixtureText( bytes, offset, "CHAN_VOICE" );
	offset			  = AddCameraFixtureText( bytes, offset, "sound/jan.wav" );
	offset			  = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	const int afterDo = AddIcarusRunFixtureText( bytes, offset, ID_DO, "parallel" );
	for ( int delayed = 0; delayed < 2; ++delayed ) {
		offset = afterDo;
		if ( delayed ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 25 );
		}
		offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "parallel" );
		for ( int mode = 0; mode < 3; ++mode ) {
			const bool			 arena = mode == 2;
			icarusVoiceFixture_t cue   = { arena ? ICARUS_SOUND_ARENA : ICARUS_SOUND_DEFAULT, 0, false };
			icarusView_t		 view;
			icarusTranslation_t	 result;
			icarusRunFixture_t	 child = { };
			char				 failure[ 512 ];
			uint64_t			 work = 100000;
			testFile_t			 file;
			Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
					   WriteIcarusScriptWithRuns( view, "scenes/start", "parallel", &file, result, failure, work,
												  LoadIcarusRunFixture, &child, TestIcarusVoiceSample, &cue, false,
												  false, arena ) &&
					   cue.calls == 1,
				   "Parallel ICARUS task failed to translate" );
			file.bytes.Append( 0 );
			const char *script	 = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const char *move	 = strstr( script, "owner.jkxLerpMover(" );
			const char *rotate	 = move ? strstr( move, "owner.jkxRotateMover(" ) : NULL;
			const char *voice	 = rotate ? strstr( rotate, arena ? "owner.jkxArenaSound(" : "owner.jkxVoice(" ) : NULL;
			const char *call	 = "icarus_parallel_task_8( owner, 0 )";
			const char *dispatch = voice ? strstr( voice, call ) : NULL;
			const char *token	 = move ? strstr( move, "\"script_voice_parallel_8\"" ) : NULL;
			Check( dispatch && token && token < dispatch && !IcarusBodyContains( dispatch + 1, call ) &&
					   !strstr( move, "sys.waitFor(" ) && !strstr( move, "return jkxCue" ) &&
					   strstr( move, "owner.setKey( \"script_move_task\"" ) &&
					   strstr( move, "owner.setKey( \"script_rotate_task\"" ),
				   "Parallel DO must issue all three operations in order without waiting or returning the cue" );
			const char *join = delayed && dispatch ? strstr( dispatch, "sys.jkxWaitMS( 25." ) : dispatch;
			Check( join && strstr( join, "owner.getKey( \"script_move_task\" )" ) &&
					   strstr( join, "owner.getKey( \"script_rotate_task\" )" ) &&
					   strstr( join, "owner.jkxVoicePlaying( owner.getFloatKey( \"script_voice_parallel_8\" ) )" ),
				   "Parallel WAIT lost a pending motion or voice channel" );
		}
	}
	// A nested group owns the combined MOVE. A later turn replaces that
	// command but must not take over the inner group's named wait.
	offset = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "child" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_MOVE, 9 );
	for ( int i = 0; i < 2; ++i ) {
		offset = AddCameraFixtureTypedFloat( bytes, offset, TK_VECTOR, float( TK_VECTOR ) );
		for ( int axis = 0; axis < 3; ++axis ) {
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 16.0f );
		}
	}
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 500.0f );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "parent" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "child" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_ROTATE, 5 );
	offset = AddCameraFixtureTypedFloat( bytes, offset, TK_VECTOR, float( TK_VECTOR ) );
	for ( int axis = 0; axis < 3; ++axis ) {
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 24.0f );
	}
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 250.0f );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "child" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "parent" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "parent" );
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		testFile_t			file;
		Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "replace", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ),
			   "Nested replacement task rejected" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *invoke = strstr( script, "icarus_replace_task_8( owner, 0 )" );
		const char *turn   = invoke ? strstr( invoke, "owner.jkxRotateMover(" ) : NULL;
		const char *join   = turn ? strstr( turn, "owner.getKey( \"script_move_task\" ) == \"replace_8\"" ) : NULL;
		Check( join && strstr( join, "while ( !!owner && owner.getKey( \"script_rotate_task\" )" ) &&
				   !strstr( script, "\"script_rotate_task\", \"replace_8\"" ),
			   "Combined MOVE acquired two group IDs or joined the replacement turn" );
	}
}

static void TestIcarusNestedTasks( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const int	  inner		   = icarusView_t::FIRST_INSTRUCTION;
	int			  offset	   = AddIcarusRunFixtureText( bytes, inner, ID_TASK, "inner" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_FLUSH, 0 );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_SIGNAL, "finished" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	const int outer			   = offset;
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "outer" );
	const int invoke		   = offset;
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "inner" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "outer_tail" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "inner" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "outer" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "caller_tail" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "outer" );

	// A retained group can call an earlier group in the same receiver.
	// FLUSH cuts both returns after the inner group's remaining commands.
	for ( int variant = 0; variant < 3; ++variant ) {
		const bool			arena = variant == 2;
		icarusView_t		view;
		icarusTranslation_t result;
		icarusRunFixture_t	child = { };
		char				failure[ 512 ];
		uint64_t			work = 100000;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), variant != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "nested", &output, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "Nested ICARUS DO with delayed joins failed to translate" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		const char *flush  = strstr( script, "owner.jkxFlushActor()" );
		const char *signal = flush ? strstr( flush, "owner.jkxScriptSignal( \"finished\", 1 )" ) : NULL;
		const char *stop   = signal ? strstr( signal, "return 0;" ) : NULL;
		const char *end	   = signal ? strchr( signal, '}' ) : NULL;
		Check( stop && end && stop < end, "FLUSH must complete the inner task then cut its return" );
		char innerCall[ 96 ];
		char outerCall[ 96 ];
		idStr::snPrintf( innerCall, sizeof( innerCall ), "if ( !icarus_nested_task_%d( owner, 0 ) ) { return 0; }",
						 inner );
		idStr::snPrintf( outerCall, sizeof( outerCall ), "if ( !icarus_nested_task_%d( owner, 0 ) ) { return; }",
						 outer );
		const char *nested = strstr( script, innerCall );
		const char *caller = strstr( script, outerCall );
		Check( nested && caller && strstr( nested, "owner.useNamedTarget( \"outer_tail\"" ) &&
				   strstr( caller, "owner.useNamedTarget( \"caller_tail\"" ) &&
				   !IcarusBodyContains( nested + 1, innerCall ) && !IcarusBodyContains( caller + 1, outerCall ),
			   "Nested FLUSH lost a return guard or a delayed WAIT restarted a group" );

		// Replace only the callee name, retaining the same bytecode offsets.
		AddIcarusRunFixtureText( bytes, invoke, ID_DO, "outer" );
		testFile_t invalid;
		Check( view.Open( bytes, offset, bspSettings_t( ), variant != 0 ) &&
				   !WriteIcarusScriptWithRuns( view, "scenes/start", "nested", &invalid, result, failure, work,
											   LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ) &&
				   !invalid.bytes.Num( ),
			   "Recursive ICARUS DO emitted executable code" );
		AddIcarusRunFixtureText( bytes, invoke, ID_DO, "inner" );
	}
	// Routing registers a nested declaration before calling either group.
	// The imported child loses its return link, even across a timed wait.
	offset = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "parent" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "nested" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "nested" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_RUN, "scenes/end" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "discard" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "parent" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "parent" );
	unsigned char callee[ 160 ];
	memcpy( callee, bytes, 8 );
	int length = AddIcarusLoopFixtureBlock( callee, 8, ID_FLUSH, 0 );
	length	   = AddIcarusLoopFixtureBlock( callee, length, ID_WAIT, 1 );
	length	   = AddIcarusLoopFixtureNumber( callee, length, 250.0f );
	length	   = AddIcarusRunFixtureText( callee, length, ID_USE, "finish" );
	for ( int variant = 0; variant < 3; ++variant ) {
		icarusView_t		view;
		icarusTranslation_t result;
		icarusRunFixture_t	child = { callee, length, 0 };
		char				failure[ 512 ];
		uint64_t			work = 100000;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), variant != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "imported", &output, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, variant == 2 ),
			   "Child FLUSH in a nested ICARUS task failed to translate" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		const char *flush  = strstr( script, "owner.jkxFlushActor()" );
		const char *wait   = flush ? strstr( flush, "sys.jkxWaitMS( 250.000000000 )" ) : NULL;
		const char *finish = wait ? strstr( wait, "\"finish\"" ) : NULL;
		Check( finish && strstr( finish, "\n\treturn 0;\n}" ) && !strstr( script, "\"discard\"" ),
			   "Child FLUSH in TASK lost its wait or resumed the caller" );
	}
}

// AFFECT starts a new native thread, but the actor retains the named group.
// The second AFFECT must only read the token issued by the first one.
static void TestIcarusSingleChannelTasks( ) {
	using namespace ravenIcarus;
	for ( int mode = 0; mode < 3; ++mode ) {
		const bool arena = mode == 2;
		for ( int kind = 0; kind < ( arena ? 4 : 2 ); ++kind ) {
			const bool	  voice		   = kind == 0;
			unsigned char bytes[ 768 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
			int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, ID_AFFECT, 2 );
			offset					   = AddCameraFixtureText( bytes, offset, "guard" );
			const int task			   = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
			offset					   = AddIcarusRunFixtureText( bytes, task, ID_TASK, "action" );
			offset = AddIcarusLoopFixtureBlock( bytes, offset, voice ? ID_SOUND : ID_SET, kind >= 2 ? 4 : 2 );
			offset = AddCameraFixtureText( bytes, offset,
										   voice	   ? "CHAN_VOICE"
										   : kind == 2 ? "SET_ANIM_LOWER"
										   : arena	   ? "SET_ANIM_UPPER"
													   : "SET_NAVGOAL" );
			if ( kind >= 2 ) {
				offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
				offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
				offset = AddCameraFixtureText( bytes, offset, "SET_PARM16" );
			} else {
				offset = AddCameraFixtureText( bytes, offset,
											   voice   ? "sound/jan.wav"
											   : arena ? "BOTH_CONSOLE1"
													   : "post" );
			}
			const int end = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
			for ( int nested = 0; nested < 2; ++nested ) {
				offset = end;
				if ( nested ) {
					offset = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "outer" );
					offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "action" );
					offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
				}
				offset					 = AddIcarusRunFixtureText( bytes, offset, ID_DO, nested ? "outer" : "action" );
				offset					 = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
				offset					 = AddIcarusLoopFixtureBlock( bytes, offset, ID_AFFECT, 2 );
				offset					 = AddCameraFixtureText( bytes, offset, "guard" );
				offset					 = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
				offset					 = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
				offset					 = AddIcarusLoopFixtureNumber( bytes, offset, 25.0f );
				offset					 = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "action" );
				offset					 = AddIcarusRunFixtureText( bytes, offset, ID_USE, "between" );
				offset					 = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "action" );
				offset					 = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
				icarusVoiceFixture_t cue = { arena ? ICARUS_SOUND_ARENA : ICARUS_SOUND_DEFAULT, 0, false };
				icarusView_t		 view;
				icarusTranslation_t	 result;
				icarusRunFixture_t	 child = { };
				char				 failure[ 512 ];
				uint64_t			 work = 100000;
				testFile_t			 file;
				Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
						   WriteIcarusScriptWithRuns( view, "scenes/start", "single", &file, result, failure, work,
													  LoadIcarusRunFixture, &child, TestIcarusVoiceSample, &cue, false,
													  false, arena ) &&
						   cue.calls == ( voice ? 1 : 0 ),
					   "Single-channel task lost across AFFECT threads" );
				file.bytes.Append( 0 );
				const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
				const char *key	   = voice		 ? "script_voice"
									 : kind == 2 ? "script_lower"
									 : arena	 ? "script_upper"
												 : "navtask";
				if ( kind >= 2 ) {
					Check( strstr( script, kind == 2
											   ? "owner.jkxPlayLowerAnim( owner.getKey( \"source_parm16\" ) )"
											   : "owner.jkxPlayUpperAnim( owner.getKey( \"source_parm16\" ) )" ) &&
							   !strstr( script, "anim_hold_" ),
						   "Arena GET must join the selected assignment independently of its visual deadline" );
				}
				char		call[ 96 ];
				char		store[ 128 ];
				char		read[ 128 ];
				idStr::snPrintf( call, sizeof( call ), "icarus_single_task_%d( owner, 0 )", task );
				idStr::snPrintf( store, sizeof( store ), "owner.setKey( \"%s_single_%d\", owner.getKey( \"%s\" )", key,
								 task,
								 voice	 ? "voiceTaskToken"
								 : arena ? "anim_task_serial"
										 : "navgoal_serial" );
				if ( !voice && !arena ) {
					idStr::snPrintf(
						read, sizeof( read ),
						"jkxIcarusJoinNavGoal( owner, owner.getKey( \"navgoal_task\" ), 0, \"navtask_single_%d\" )",
						task );
				} else {
					idStr::snPrintf( read, sizeof( read ), "owner.%s( \"%s_single_%d\" )",
									 voice ? "getFloatKey" : "getKey", key, task );
				}
				const char *dispatch = strstr( script, call );
				const char *delay	 = strstr( script, "sys.jkxWaitMS( 25." );
				const char *first	 = delay ? strstr( delay, read ) : NULL;
				const char *between	 = delay ? strstr( delay, "owner.useNamedTarget( \"between\"" ) : NULL;
				Check( dispatch && !IcarusBodyContains( dispatch + 1, call ) && strstr( script, store ) && first &&
						   between && first < between && strstr( between, read ) &&
						   !strstr( script, "jkxVoiceToken" ) && !strstr( script, "jkxNavStatus" ) &&
						   !strstr( script, "jkxAnimToken" ),
					   "Repeated WAIT reissued the command or used a thread-local token" );
			}
		}
	}
}

static void TestIcarusBodyTaskHold( ) {
	using namespace ravenIcarus;
	for ( int academy = 0; academy < 2; ++academy ) {
		unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, ID_AFFECT, 2 );
		offset					   = AddCameraFixtureText( bytes, offset, "guard" );
		const int task			   = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
		offset					   = AddIcarusRunFixtureText( bytes, task, ID_TASK, "gesture" );
		offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset					   = AddCameraFixtureText( bytes, offset, "SET_ANIM_BOTH" );
		offset					   = AddCameraFixtureText( bytes, offset, "BOTH_CONSOLE1" );
		offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
		offset					   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "gesture" );
		offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset					   = AddCameraFixtureText( bytes, offset, "SET_ANIM_HOLDTIME_BOTH" );
		offset =
			academy ? AddIcarusLoopFixtureNumber( bytes, offset, -1.0f ) : AddCameraFixtureText( bytes, offset, "-1" );
		offset			= AddIcarusRunFixtureText( bytes, offset, ID_USE, "continue" );
		const int later = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
		offset			= AddIcarusLoopFixtureBlock( bytes, later, ID_AFFECT, 2 );
		offset			= AddCameraFixtureText( bytes, offset, "guard" );
		offset			= AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
		offset			= AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "gesture" );
		offset			= AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "body", &file, result ),
			   "Single-body task lost its later AFFECT join" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		char		expected[ 128 ];
		idStr::snPrintf( expected, sizeof( expected ), "icarus_body_task_%d( owner, 0 )", task );
		const char *guard	 = strstr( script, "owner.jkxTaskBound( \"gesture\"" );
		const char *fallback = guard ? strstr( guard, "owner.jkxCallTask( \"gesture\", 0 )" ) : NULL;
		const char *local	 = fallback ? strstr( fallback, expected ) : NULL;
		const char *end		 = local ? strstr( local, "\n\t}\n" ) : NULL;
		const char *hold	 = strstr( script, "owner.jkxHoldAnim()" );
		const char *next	 = local ? strstr( local, "owner.useNamedTarget( \"continue\"" ) : NULL;
		Check( end && hold && next && end < hold && hold < next && !strstr( hold + 1, "owner.jkxHoldAnim()" ) &&
				   !strstr( script, "thread icarus_body_task_" ) && !strstr( script, "thread jkxIcarusPlayAndHold" ) &&
				   !strstr( script, "script_anim_body_" ) && !strstr( script, "jkxAnimThread" ),
			   "The independent hold must follow both local and displaced DO without a delayed worker" );
		idStr::snPrintf( expected, sizeof( expected ), "void icarus_body_affect_%d( entity owner ) {", later );
		const char *join		= strstr( script, expected );
		const char *stop		= join ? strstr( join, "\n}" ) : NULL;
		const char *play		= strstr( script, "owner.playBodyAnim( \"BOTH_CONSOLE1\" )" );
		const char *replacement = join ? strstr( join, "jkxIcarusJoinGroup( owner, \"gesture\" )" ) : NULL;
		Check( play && !strstr( play + 1, "owner.playBodyAnim(" ) && stop && replacement && replacement < stop,
			   "Later AFFECT restarted the clip or lost the replacement group" );
		const char *parts[] = { "upper", "lower" };
		for ( const char *part : parts ) {
			idStr::snPrintf( expected, sizeof( expected ),
							 "owner.setKey( \"script_%s_body_%d\", owner.getKey( \"anim_task_serial\" )", part, task );
			const char *store = play ? strstr( play, expected ) : NULL;
			idStr::snPrintf( expected, sizeof( expected ),
							 "owner.getKey( \"script_%s_body_%d\" ) == owner.getKey( \"anim_task_%s\" )", part, task,
							 part );
			const char *read = join ? strstr( join, expected ) : NULL;
			Check( store && read && stop && read < stop, "Body task lost a receiver-owned animation assignment" );
		}
	}
}

static void TestIcarusCallbackTasks( ) {
	using namespace ravenIcarus;
	unsigned char declare[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end			 = AddIcarusRunFixtureText( declare, 8, ID_TASK, "StandBy" );
	end							 = AddIcarusLoopFixtureBlock( declare, end, ID_SET, 2 );
	end							 = AddCameraFixtureText( declare, end, "SET_ANIM_UPPER" );
	end							 = AddCameraFixtureText( declare, end, "BOTH_CONSOLE1" );
	end							 = AddIcarusLoopFixtureBlock( declare, end, ID_BLOCK_END, 0 );
	end							 = AddIcarusRunFixtureText( declare, end, ID_DO, "StandBy" );
	end							 = AddIcarusRunFixtureText( declare, end, ID_WAIT, "StandBy" );
	unsigned char invoke[ 256 ]	 = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  size			 = AddIcarusRunFixtureText( invoke, 8, ID_DO, "StandBy" );
	size						 = AddIcarusRunFixtureText( invoke, size, ID_WAIT, "StandBy" );
	size						 = AddIcarusRunFixtureText( invoke, size, ID_DO, "standby" );
	size						 = AddIcarusRunFixtureText( invoke, size, ID_USE, "after" );
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		icarusRunFixture_t	child = { };
		char				failure[ 512 ];
		uint64_t			work = 100000;
		testFile_t			install, use;
		Check( view.Open( declare, end, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/spawn", "install", &install, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ) &&
				   view.Open( invoke, size, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/use", "invoke", &use, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ),
			   "Independent script callbacks could not share receiver task names" );
		install.bytes.Append( 0 );
		use.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( install.bytes.Ptr( ) );
		const char *bind   = strstr( script, mode ? "owner.jkxBindTask( \"StandBy\", \"jk3::icarus_group_install_8\" )"
												  : "owner.jkxBindTask( \"StandBy\", \"icarus_group_install_8\" )" );
		const char *guard  = bind ? strstr( bind, "owner.jkxTaskBound(" ) : NULL;
		Check( guard && IcarusBodyContains( guard, "icarus_install_task_8( owner, 0 )" ) &&
				   IcarusBodyContains( guard, "owner.jkxCallTask( \"StandBy\", 0 )" ) &&
				   strstr( script, "float icarus_group_install_8_do( entity owner )" ) &&
				   strstr( script, "float icarus_group_install_8_wait( entity owner )" ),
			   "Local task lost the receiver binding, replacement guard or callable entry points" );
		const char *caller	= reinterpret_cast<const char *>( use.bytes.Ptr( ) );
		const char *call	= strstr( caller, "if ( !owner.jkxCallTask( \"StandBy\", 0 ) )" );
		const char *join	= call ? strstr( call, "jkxIcarusJoinGroup( owner, \"StandBy\" )" ) : NULL;
		const char *missing = join ? strstr( join, "if ( !owner.jkxCallTask( \"standby\", 0 ) )" ) : NULL;
		const char *stop	= missing ? strstr( missing, "return;" ) : NULL;
		Check( stop && strstr( stop, "owner.useNamedTarget( \"after\"" ) &&
				   !strstr( caller, "float jkxIcarusJoinGroup(" ) && !strstr( caller, "owner.jkxBindTask(" ) &&
				   !strstr( caller, "icarus_install_task_" ) && !strstr( caller, "icarus_group_install_" ),
			   "Unbound callback lost task name case, runtime join, or missing-group return" );
	}
}

// ParseAffect routes declarations before either callback runs. The first
// callback can therefore start a group declared in the later AFFECT.
static void TestIcarusForwardAffectTask( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, ID_AFFECT, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "Guard" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "Ready" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "Ready" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
	const int later			   = AddIcarusLoopFixtureNumber( bytes, offset, 250.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, later, ID_AFFECT, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "guard" );
	const int task			   = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
	offset					   = AddIcarusRunFixtureText( bytes, task, ID_TASK, "Ready" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "ready_gate" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		icarusRunFixture_t	child = { };
		char				failure[ 512 ];
		uint64_t			work = 100000;
		testFile_t			file;
		Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
				   ( mode != 2 || ArenaUseScript( view, result ) ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "forward", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ),
			   "Forward receiver task failed to translate" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *entry  = strstr( script, "void icarus_forward( entity owner ) {" );
		const char *route  = entry ? strstr( entry, "icarus_register_forward( owner, owner, \"\" );" ) : NULL;
		const char *first  = entry ? strstr( entry, "owner.jkxAffect( \"Guard\"" ) : NULL;
		const char *second = first ? strstr( first, "owner.jkxAffect( \"guard\"" ) : NULL;
		Check( route && second && route < first && !IcarusBodyContains( entry, "owner.jkxBindTask(" ),
			   "AFFECT task registration must precede both dispatches and leave the caller untouched" );
		char		expected[ 128 ];
		const char *registration =
			strstr( script, "icarus_register_forward( entity owner, entity keeper, string group ) {" );
		idStr::snPrintf( expected, sizeof( expected ),
						 "owner.jkxRouteAffect( \"guard\", \"forward:%d\", keeper, group )", later );
		const char *receiver = registration ? strstr( registration, expected ) : NULL;
		const char *end		 = registration ? strstr( registration, "\n}" ) : NULL;
		idStr::snPrintf( expected, sizeof( expected ), "owner.jkxBindTask( \"Ready\", \"%sicarus_group_forward_%d\" )",
						 mode ? "jk3::" : "", task );
		const char *bind = strstr( script, expected );
		Check( receiver && end && receiver < end && bind && ( bind < registration || bind > end ) &&
				   !strstr( bind + 1, expected ),
			   "Task must bind once on the selected receiver" );
		const int callbacks[] = { 8, later };
		for ( int at : callbacks ) {
			idStr::snPrintf( expected, sizeof( expected ), "void icarus_forward_affect_%d( entity owner ) {", at );
			const char *body   = strstr( script, expected );
			const char *stop   = body ? strstr( body, "\n}" ) : NULL;
			const char *rebind = body ? strstr( body, "owner.jkxBindTask(" ) : NULL;
			Check( stop && ( !rebind || rebind > stop ), "AFFECT execution overwrote a previously registered group" );
			if ( at == 8 ) {
				const char *start = body ? strstr( body, "owner.jkxCallTask( \"Ready\", 0 )" ) : NULL;
				const char *join  = start ? strstr( start, "jkxIcarusJoinGroup( owner, \"Ready\" )" ) : NULL;
				Check( join && stop && join < stop, "Earlier AFFECT could not dispatch and join its receiver's group" );
			}
		}
	}
}

// A private task in a RUN child does not require command inlining. Its
// declarations still belong to the enclosing AFFECT at parse time.
static void TestIcarusRoutedChildTask( ) {
	using namespace ravenIcarus;
	unsigned char root[ 256 ]  = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end		   = AddIcarusLoopFixtureBlock( root, 8, ID_AFFECT, 2 );
	end						   = AddCameraFixtureText( root, end, "guard" );
	end						   = AddIcarusLoopFixtureNumber( root, end, float( TYPE_FLUSH ) );
	end						   = AddIcarusRunFixtureText( root, end, ID_RUN, "scenes/end" );
	end						   = AddIcarusRunFixtureText( root, end, ID_RUN, "scenes/end" );
	end						   = AddIcarusLoopFixtureBlock( root, end, ID_BLOCK_END, 0 );
	unsigned char child[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  length	   = AddIcarusRunFixtureText( child, 8, ID_TASK, "private" );
	length					   = AddIcarusRunFixtureText( child, length, ID_USE, "gate" );
	length					   = AddIcarusLoopFixtureBlock( child, length, ID_BLOCK_END, 0 );
	for ( int mode = 0; mode < 3; ++mode ) {
		icarusView_t		view;
		icarusTranslation_t result;
		icarusRunFixture_t	source = { child, length, 0 };
		char				failure[ 512 ];
		uint64_t			work = 100000;
		testFile_t			file;
		Check( view.Open( root, end, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "route", &file, result, failure, work,
											  LoadIcarusRunFixture, &source, NULL, NULL, false, false, mode == 2 ) &&
				   source.loads == 1,
			   "Task-only RUN dependency did not link once" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *route =
			strstr( script, "void icarus_register_route_affect_8( entity owner, entity keeper, string group ) {" );
		const char *body = strstr( script, "void icarus_route_affect_8( entity owner ) {" );
		Check( route &&
				   IcarusBodyContains( route, "icarus_register_route_run_1( owner, keeper, group "
											  ");\n\ticarus_register_route_run_1( owner, keeper, group );" ) &&
				   body && IcarusBodyContains( body, "icarus_routed_route_run_1( owner );" ) &&
				   !IcarusBodyContains( body, "icarus_route_run_1( owner );" ),
			   "RUN must register every occurrence without rebinding tasks during playback" );
	}
}

// A leaf has no child declaration to register, but its identity must still
// be captured. A retained task can run after its registering thread exits.
static void TestIcarusLeafRoutes( ) {
	using namespace ravenIcarus;

	const struct {
		bool		retained;
		bool		insert;
		const char *getter;
	} cases[] = { { false, false, NULL },	   { true, false, NULL },	 { true, false, "SET_PARM1" },
				  { true, true, "SET_PARM1" }, { true, false, "alias" }, { true, true, "alias" } };

	for ( int mode = 0; mode < 3; ++mode ) {
		for ( const auto &scenario : cases ) {
			const bool retained = scenario.retained;
			const bool variable = scenario.getter && !strcmp( scenario.getter, "alias" );
			if ( variable && mode == 2 ) {
				continue;
			}
			unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
			const int	  leaf		   = retained ? AddIcarusRunFixtureText( bytes, 8, ID_TASK, "notify" ) : 8;
			int			  offset	   = AddIcarusLoopFixtureBlock( bytes, leaf, ID_AFFECT, scenario.getter ? 4 : 2 );
			int			  typeOffset   = 0;
			if ( scenario.getter ) {
				offset	   = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
				typeOffset = offset + 8;
				offset	   = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_STRING ) );
			}
			const int nameOffset = offset + 8;
			offset				 = AddCameraFixtureText( bytes, offset, scenario.getter ? scenario.getter : "guard" );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, float( scenario.insert ? TYPE_INSERT : TYPE_FLUSH ) );
			if ( scenario.insert ) {
				offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
				offset = AddCameraFixtureText( bytes, offset, "SET_ANIM_UPPER" );
				offset = AddCameraFixtureText( bytes, offset, "BOTH_CONSOLE1" );
			} else {
				offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "gate" );
			}
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
			if ( retained ) {
				offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
				offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "notify" );
			}
			icarusView_t		view;
			icarusTranslation_t result;
			icarusRunFixture_t	child = { };
			char				failure[ 512 ];
			uint64_t			work = 100000;
			testFile_t			file;
			Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
					   ( mode != 2 || ArenaUseScript( view, result ) ) &&
					   WriteIcarusScriptWithRuns( view, "scenes/start", "leaf", &file, result, failure, work,
												  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ),
				   "Leaf AFFECT registration failed" );
			file.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const char *entry  = strstr( script, "void icarus_leaf( entity owner ) {" );
			const char *route  = entry ? strstr( entry, "icarus_register_leaf( owner, owner, \"\" );" ) : NULL;
			const char *registration =
				strstr( script, "icarus_register_leaf( entity owner, entity keeper, string group ) {" );
			const char *target = variable		   ? "owner.jkxGetTextVar( \"alias\", 1 )"
								 : scenario.getter ? "owner.getKey( \"source_parm1\" )"
												   : "\"guard\"";
			char		expected[ 128 ];
			idStr::snPrintf( expected, sizeof( expected ), "owner.jkxRouteAffect( %s, \"leaf:%d\", %s )", target, leaf,
							 retained ? "owner, \"leaf_8\"" : "keeper, group" );
			const char *capture = registration ? strstr( registration, expected ) : NULL;
			const char *stop	= registration ? strstr( registration, "\n}" ) : NULL;
			Check( route && capture && stop && capture < stop, "Leaf AFFECT lost its route or retained task owner" );
			const char *body =
				retained ? strstr( script, "float icarus_leaf_task_8( entity owner, float jkxWaitVoice ) {" ) : entry;
			const char *load = retained && body ? strstr( body, "owner.jkxTaskRoutes( \"leaf_8\" )" ) : route;
			idStr::snPrintf( expected, sizeof( expected ), "owner.%s( %s, \"%sicarus_leaf_affect_%d\", \"leaf:%d\" )",
							 scenario.insert ? "jkxInsertAffect" : "jkxAffect", target, mode ? "jk3::" : "", leaf,
							 leaf );
			const char *dispatch = body ? strstr( body, expected ) : NULL;
			const char *end		 = body ? strstr( body, "\n}" ) : NULL;
			Check( load && dispatch && end && load < dispatch && dispatch < end,
				   "AFFECT execution did not load the route captured for its source instruction" );
			if ( scenario.getter ) {
				PutFloat( bytes + typeOffset, float( TK_FLOAT ) );
				testFile_t invalid;
				work = 100000;
				Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
						   !WriteIcarusScriptWithRuns( view, "scenes/start", "leaf", &invalid, result, failure, work,
													   LoadIcarusRunFixture, &child, NULL, NULL, false, false,
													   mode == 2 ) &&
						   !invalid.bytes.Num( ),
					   "Retained AFFECT accepted a non-string receiver GET" );
				if ( !variable ) {
					PutFloat( bytes + typeOffset, float( TK_STRING ) );
					memcpy( bytes + nameOffset, "SET_FAKE1", sizeof( "SET_FAKE1" ) );
					work = 100000;
					Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
							   !WriteIcarusScriptWithRuns( view, "scenes/start", "leaf", &invalid, result, failure,
														   work, LoadIcarusRunFixture, &child, NULL, NULL, false, false,
														   mode == 2 ) &&
							   !invalid.bytes.Num( ),
						   "Reserved SET_* receiver was treated as a string variable" );
				}
			}
		}
	}
}

static void TestIcarusTimedTaskLoops( ) {
	using namespace ravenIcarus;
	for ( int mode = 0; mode < 3; ++mode ) {
		for ( int count : { -1, 1200 } ) {
			unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
			int			  offset	   = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "poll" );
			offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_LOOP, 1 );
			offset					   = AddIcarusLoopFixtureNumber( bytes, offset, float( count ) );
			offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "begin_tick" );
			offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
			offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 50 );
			offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "end_tick" );
			offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
			offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
			offset					   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "poll" );
			icarusView_t		view;
			icarusTranslation_t result;
			icarusRunFixture_t	child = { };
			char				failure[ 512 ];
			uint64_t			work = 100000;
			testFile_t			file;
			Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ) &&
					   ( mode != 2 || ArenaUseScript( view, result ) ) &&
					   WriteIcarusScriptWithRuns( view, "scenes/start", "poll", &file, result, failure, work,
												  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ),
				   "ICARUS rejected a timed loop inside a retained task" );
			file.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const char *loop   = strstr( script, count < 0 ? "while ( !!owner ) {" : " < 1200 ) {" );
			const char *begin  = loop ? strstr( loop, "owner.useNamedTarget( \"begin_tick\"" ) : NULL;
			const char *wait   = begin ? strstr( begin, "sys.jkxWaitMS( 50.000000000 );" ) : NULL;
			const char *end	   = wait ? strstr( wait, "owner.useNamedTarget( \"end_tick\"" ) : NULL;
			const char *lost   = wait ? strstr( wait, "if ( !owner ) { return 0; }" ) : NULL;
			Check( end && lost && lost < end && strstr( end, "icarus_poll_task_8( owner, 0 )" ),
				   "Timed task loop lost its count, dispatch or owner check after WAIT" );
			const char *guard = loop ? strstr( loop, "sys.waitFrame();" ) : NULL;
			const char *stop  = guard ? strstr( guard, "if ( !owner ) { return 0; }" ) : NULL;
			Check( count < 0 ? stop && begin && stop < begin : !guard || ( begin && guard > begin ),
				   "Task back edge failed to return a float after yielding or throttled a finite loop" );
		}
	}
}

// A synchronous DO suspends its caller. A declaration or a detached AFFECT
// does not, even when the child body itself contains a timed WAIT.
static void TestIcarusLoopWaitOwners( ) {
	using namespace ravenIcarus;

	enum scenario_t {
		CALL_TASK,
		DECLARE_ONLY,
		DETACHED_WAIT,
		RECEIVER_LOOP
	};

	for ( scenario_t scenario : { CALL_TASK, DECLARE_ONLY, DETACHED_WAIT, RECEIVER_LOOP } ) {
		unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  offset	   = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "poll" );
		if ( scenario != RECEIVER_LOOP ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_LOOP, 1 );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, -1 );
		}
		const int childOffset = offset;
		if ( scenario == CALL_TASK || scenario == DECLARE_ONLY ) {
			offset = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "pause" );
		} else {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_AFFECT, 2 );
			offset = AddCameraFixtureText( bytes, offset, "guard" );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
		}
		if ( scenario == RECEIVER_LOOP ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_LOOP, 1 );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, -1 );
		}
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 75 );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
		if ( scenario == CALL_TASK ) {
			offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "pause" );
		}
		offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "tick" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
		offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "poll" );
		for ( int mode = 0; mode < 3; ++mode ) {
			icarusView_t		view;
			icarusTranslation_t result;
			icarusRunFixture_t	child = { };
			char				failure[ 512 ];
			uint64_t			work = 100000;
			testFile_t			file;
			Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ), "Invalid wait owner fixture" );
			const bool translated =
				WriteIcarusScriptWithRuns( view, "scenes/start", "pause", &file, result, failure, work,
										   LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 );
			if ( scenario == DECLARE_ONLY || scenario == DETACHED_WAIT ) {
				Check( !translated && !file.bytes.Num( ),
					   "An inactive or detached WAIT authorized a runaway task loop" );
				continue;
			}
			Check( translated && ( mode != 2 || ArenaUseScript( view, result ) ),
				   "Timed child loop failed to translate" );
			file.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const char *loop   = strstr( script, "while ( !!owner ) {" );
			const char *wait   = strstr( script, "sys.jkxWaitMS( 75.000000000 );" );
			if ( scenario == CALL_TASK ) {
				char call[ 96 ];
				idStr::snPrintf( call, sizeof( call ), "icarus_pause_task_%d( owner, 0 )", childOffset );
				const char *invoke = loop ? strstr( loop, call ) : NULL;
				Check( wait && invoke && strstr( invoke, "owner.useNamedTarget( \"tick\"" ),
					   "Timed DO was not dispatched inside the polling loop" );
			} else {
				Check( loop && wait && wait > loop && strstr( wait, "if ( !owner ) { return; }" ) &&
						   strstr( script, "owner.jkxAffect( \"guard\"" ),
					   "AFFECT lost its independent timed loop" );
			}
		}
	}
}

static void TestIcarusTasks( ) {
	TestIcarusLoopWaitOwners( );
	TestIcarusTimedTaskLoops( );
	TestIcarusLeafRoutes( );
	TestIcarusRoutedChildTask( );
	TestIcarusForwardAffectTask( );
	TestIcarusBodyTaskHold( );
	TestIcarusCallbackTasks( );
	TestIcarusSingleChannelTasks( );
	TestIcarusBehaviorAndRoffTasks( );
	TestIcarusFacingTask( );
	TestIcarusMixedActorTask( );
	TestIcarusParallelTask( );
	TestIcarusNestedTasks( );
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
	Check( consume && strstr( consume, "owner.useNamedTarget( \"open_gate\"" ) &&
			   !IcarusBodyContains( join + 1, joined ),
		   "Arena task lost its wait, event order, single join or owner continuation" );

	// FLUSH makes the reached sequence the root. Its task and remaining
	// commands still run, but control cannot return to the parent.
	unsigned char root[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end		  = AddIcarusRunFixtureText( root, 8, ID_USE, "enter_gate" );
	end						  = AddIcarusRunFixtureText( root, end, ID_RUN, "scenes/end" );
	end						  = AddIcarusRunFixtureText( root, end, ID_USE, "close_gate" );
	child.bytes				  = bytes;
	child.length			  = offset;
	testFile_t linked;
	Check( view.Open( root, end, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "arena_tasks", &linked, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ),
		   "Arena RUN rejected a child FLUSH" );
	linked.bytes.Append( 0 );
	script			  = reinterpret_cast<const char *>( linked.bytes.Ptr( ) );
	const char *enter = strstr( script, "owner.useNamedTarget( \"enter_gate\"" );
	flush			  = enter ? strstr( enter, "owner.jkxFlushActor()" ) : NULL;
	consume			  = flush ? strstr( flush, "!owner.jkxScriptSignal( \"Gate Ready\", 0 )" ) : NULL;
	Check( consume && strstr( consume, "owner.useNamedTarget( \"open_gate\"" ) && !strstr( script, "\"close_gate\"" ),
		   "Arena FLUSH discarded the reached sequence or resumed its caller" );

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

static void TestIcarusActivation( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset		= AddIcarusLoopFixtureBlock( bytes, 8, ID_AFFECT, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "original" );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_INSERT ) );
	const char *updates[][ 2 ]	= { { "SET_TARGETNAME", "new_name" },
									{ "SET_TARGET", "next" },
									{ "SET_WAIT", "0.75" },
									{ "SET_COUNT", "+2" },
									{ "SET_USESCRIPT", "NULL" } };
	for ( const char *( &pair )[ 2 ] : updates ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, pair[ 0 ] );
		offset = AddCameraFixtureText( bytes, offset, pair[ 1 ] );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "new_name" );
	icarusView_t		view;
	icarusTranslation_t result;
	char				failure[ 512 ];
	uint64_t			work  = 100000;
	icarusRunFixture_t	child = { };
	testFile_t			file;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "activation", &file, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ),
		   "Arena INSERT rejected activation fields" );
	file.bytes.Append( 0 );
	const char *script	= reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	const char *steps[] = { "jkxSetScriptField( \"SET_TARGETNAME\", \"new_name\" )",
							"jkxSetScriptField( \"SET_TARGET\", \"next\" )",
							"jkxSetScriptField( \"SET_WAIT\", \"0.75\" )",
							"jkxSetScriptField( \"SET_COUNT\", \"+2\" )",
							"jkxSetScriptField( \"SET_USESCRIPT\", \"\" )",
							"jkxInsertAffect( \"original\"",
							"useNamedTarget( \"new_name\"" };
	for ( const char *step : steps ) {
		script = script ? strstr( script, step ) : NULL;
		Check( script != NULL, "Activation lost its original alias, signed update or new USE name" );
	}
	offset			  = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset			  = AddCameraFixtureText( bytes, offset, "SET_DELAYSCRIPTTIME" );
	offset			  = AddIcarusLoopFixtureNumber( bytes, offset, 125.0f );
	// Q3_SetDelayScriptTime warns on the server, but the next USE still runs.
	testFile_t arena;
	int		   next = AddIcarusRunFixtureText( bytes, offset, ID_USE, "after_delay" );
	Check( view.Open( bytes, next, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "activation", &arena, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ),
		   "Arena rejected the delay warning path" );
	arena.bytes.Append( 0 );
	const char *timer = strstr( reinterpret_cast<const char *>( arena.bytes.Ptr( ) ),
								"jkxSetScriptField( \"SET_DELAYSCRIPTTIME\", \"125.000000\"" );
	Check( timer && strstr( timer, "useNamedTarget( \"after_delay\"" ), "Arena delay warning swallowed the next USE" );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ), "Cannot reopen campaign timer" );
	testFile_t campaign;
	Check( WriteIcarusScriptWithRuns( view, "scenes/start", "activation", &campaign, result, failure, work,
									  LoadIcarusRunFixture, &child ),
		   "Academy campaign rejected the NPC timer" );
	campaign.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( campaign.bytes.Ptr( ) ), "\"SET_DELAYSCRIPTTIME\", \"125.000000\"" ),
		   "NPC delay was converted to seconds" );
}

static void TestIcarusActorFields( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset		= AddIcarusLoopFixtureBlock( bytes, 8, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "SET_HEALTH" );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, 0 );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "SET_COPY_ORIGIN" );
	offset						= AddCameraFixtureText( bytes, offset, "source" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_IF, 7 );
	for ( int i = 0; i < 2; ++i ) {
		if ( i ) {
			offset = AddCameraFixtureTypedFloat( bytes, offset, TK_NOT, 0.0f );
		}
		offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
		offset = AddCameraFixtureText( bytes, offset, i ? "SET_ARMOR" : "SET_HEALTH" );
	}
	offset				  = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset				  = AddCameraFixtureText( bytes, offset, "SET_HFOV" );
	offset				  = AddIcarusLoopFixtureNumber( bytes, offset, 90 );
	offset				  = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	const int campaignEnd = offset;
	offset				  = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset				  = AddCameraFixtureText( bytes, offset, "SET_FULLNAME" );
	offset				  = AddCameraFixtureText( bytes, offset, "Officer" );
	const int spEnd		  = offset;
	offset				  = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset				  = AddCameraFixtureText( bytes, offset, "SET_WALKSPEED" );
	offset				  = AddCameraFixtureText( bytes, offset, "250" );
	for ( int i = 0; i < 3; ++i ) {
		const bool			arena = i == 2;
		icarusView_t		view;
		icarusTranslation_t result;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		testFile_t			file;
		Check( view.Open( bytes,
						  i == 1  ? campaignEnd
						  : arena ? offset
								  : spEnd,
						  bspSettings_t( ), i != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "properties", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "actor property translation" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( ( !arena || ( strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_WALKSPEED" ) &&
							 !strstr( script, "jkxFloatVar( \"SET_WALKSPEED\"" ) ) ) &&
				   strstr( script, "owner.jkxSetScriptActorValue( \"SET_HEALTH\", 0 )" ) &&
				   strstr( script, "owner.jkxCopyScriptOrigin( \"source\" )" ) &&
				   strstr( script, "owner.jkxCompareActorValues( \"SET_HEALTH\", 18, \"SET_ARMOR\" ) > 0" ) &&
				   ( strstr( script, "owner.jkxSetScriptFullName( \"Officer\" )" ) != NULL ) == ( i != 1 ) &&
				   ( strstr( script, "owner.jkxSetActor( \"SET_HFOV\", 90 )" ) != NULL ) == !arena &&
				   ( strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_HFOV" ) != NULL ) == arena,
			   "actor property owner, failed GET guard or server stub" );
	}
}

static void TestIcarusMovementOrders( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset		= AddIcarusRunFixtureText( bytes, 8, ID_TASK, "arrival" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "SET_LOCATION" );
	offset						= AddCameraFixtureText( bytes, offset, "courtyard" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset						= AddIcarusRunFixtureText( bytes, offset, ID_DO, "arrival" );
	const int route				= offset;
	offset						= AddIcarusRunFixtureText( bytes, offset, ID_TASK, "route" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "SET_NAVGOAL" );
	offset						= AddCameraFixtureText( bytes, offset, "goal" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset						= AddIcarusRunFixtureText( bytes, offset, ID_DO, "route" );
	const char *const fields[]	= { "SET_RIGHTMOVE", "SET_ZVELOCITY", "SET_SHOT_SPACING", "SET_DPITCH" };
	const float		  values[]	= { -127, 120.5f, 600, 15 };
	for ( int i = 0; i < 4; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, fields[ i ] );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, values[ i ] );
	}
	offset			   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "arrival" );
	offset			   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "route" );
	const int arenaEnd = offset;
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset			   = AddCameraFixtureText( bytes, offset, "SET_LEAN" );
	offset			   = AddCameraFixtureText( bytes, offset, "left" );
	for ( int i = 0; i < 3; ++i ) {
		const bool			arena = i == 2;
		icarusView_t		view;
		icarusTranslation_t result;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		testFile_t			file;
		Check( view.Open( bytes, arena ? arenaEnd : offset, bspSettings_t( ), i != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "orders", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "movement order translation" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "owner.jkxSetScriptActorValue( \"SET_ZVELOCITY\", 120.5 )" ),
			   "fractional velocity lost" );
		if ( arena ) {
			Check( strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_NAVGOAL" ) &&
					   strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_LOCATION" ) &&
					   strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_SHOT_SPACING" ) &&
					   !strstr( script, "owner.jkxStartNavGoal( \"goal\"" ) &&
					   !strstr( script, "jkxIcarusWaitFacing( owner )" ),
				   "arena must complete stubbed orders without movement waits" );
		} else {
			const char *start = strstr( script, "icarus_orders_task_8( owner, 0 )" );
			char		call[ 80 ];
			idStr::snPrintf( call, sizeof( call ), "icarus_orders_task_%d( owner, 0 )", route );
			const char *move = start ? strstr( start, call ) : NULL;
			Check( move && strstr( script, "owner.jkxStartNavGoal( \"goal\" )" ) &&
					   strstr( move, "sys.waitForThread( owner.getFloatKey( \"script_location_orders_8\" ) )" ) &&
					   !strstr( script, "float jkxIcarusPollLocation(" ) &&
					   strstr( script, "jkxIcarusStartLocation( owner, \"courtyard\" )" ) &&
					   strstr( script, "owner.jkxSetActor( \"SET_SHOT_SPACING\", 600 )" ) &&
					   strstr( script, "owner.jkxSetScriptActorValue( \"SET_RIGHTMOVE\", -127 )" ) &&
					   strstr( script, "jkxIcarusWaitFacing( owner )" ) &&
					   strstr( script, "owner.jkxSetActor( \"SET_LEAN\", -1 )" ),
				   "movement order timing and ownership" );
		}
	}
}

static void TestIcarusCombatOrders( ) {
	using namespace ravenIcarus;
	unsigned char	  bytes[ 2048 ]		= { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	unsigned char	  childBytes[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int				  childEnd			= AddIcarusRunFixtureText( childBytes, 8, ID_USE, "shot" );
	int				  offset			= 8;
	const char *const fields[][ 2 ]		= { { "SET_ATTACKSCRIPT", "scenes/end" },
											{ "SET_LOCKED_ENEMY", "true" },
											{ "SET_INVINCIBLE", "true" },
											{ "SET_NOTARGET", "false" },
											{ "SET_DONTFIRE", "true" },
											{ "SET_CLEAN_DAMAGING_ENTS", "false" },
											{ "SET_ATTACKSCRIPT", "NULL" },
											{ "SET_VICTORYSCRIPT", "scenes/end" },
											{ "SET_VICTORYSCRIPT", "BS_DEFAULT" },
											{ "SET_VICTORYSCRIPT", "NULL" } };
	for ( const char *const( &pair )[ 2 ] : fields ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, pair[ 0 ] );
		offset = AddCameraFixtureText( bytes, offset, pair[ 1 ] );
	}
	offset			   = AddIcarusRunFixtureText( bytes, offset, ID_KILL, "enemy" );
	offset			   = AddIcarusRunFixtureText( bytes, offset, ID_REMOVE, "group" );
	const int arenaEnd = offset;
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset			   = AddCameraFixtureText( bytes, offset, "SET_SHIELDED" );
	offset			   = AddCameraFixtureText( bytes, offset, "true" );
	for ( int i = 0; i < 3; ++i ) {
		const bool			arena = i == 2;
		icarusView_t		view;
		icarusTranslation_t result;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { childBytes, childEnd, 0 };
		testFile_t			file;
		Check( view.Open( bytes, arena ? arenaEnd : offset, bspSettings_t( ), i != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "orders", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "combat order translation" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *bind   = strstr( script, "owner.setKey( \"attack_function\", \"" );
		const char *clear  = strstr( script, "owner.setKey( \"attack_function\", \"\" )" );
		const char *victory = strstr( script, "owner.setKey( \"victory_function\", \"" );
		const char *order	= strstr( script, "owner.setKey( \"victory_function\", \"BS_DEFAULT\" )" );
		const char *reset	= strstr( script, "owner.setKey( \"victory_function\", \"\" )" );
		Check( victory && order && reset && victory < order && order < reset, "victory script, behavior and clear" );
		const char *kill   = strstr( script, "owner.jkxKill( \"enemy\"" );
		const char *remove = strstr( script, "owner.removeNamedTarget( \"group\"" );
		Check( child.loads == 1 && bind && clear && kill && remove && bind < clear && clear < kill && kill < remove &&
				   strstr( script, "owner.jkxSetScriptActorValue( \"SET_NOTARGET\", 0 )" ),
			   "combat callback binding or victim order" );
		if ( arena ) {
			Check( strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_DONTFIRE" ) &&
					   strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_INVINCIBLE" ) &&
					   strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_CLEAN_DAMAGING_ENTS" ) &&
					   !strstr( script, "owner.jkxCleanDamagingEnts()" ),
				   "campaign combat mutations escaped to the arena" );
		} else {
			Check( strstr( script, "owner.jkxCleanDamagingEnts()" ) &&
					   strstr( script, "owner.jkxSetScriptActorValue( \"SET_SHIELDED\", 1 )" ) &&
					   strstr( script, "owner.jkxSetActor( \"SET_DONTFIRE\", 1 )" ),
				   "campaign combat setter lost" );
		}
	}
}

static void TestIcarusEquipmentOrders( ) {
	using namespace ravenIcarus;
	unsigned char	  bytes[ 2048 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const char *const fields[][ 2 ] = { { "SET_ITEM", "INV_SEEKER" },	 { "SET_ITEM", "inv_lightamp_goggles" },
										{ "SET_WEAPON", "wp_SABER" },	 { "SET_WEAPON", "drop" },
										{ "SET_SABERACTIVE", "false" },	 { "SET_NO_ACROBATICS", "true" },
										{ "SET_FORCE_JUMP_LEVEL", "2" }, { "SET_REMOVELHANDBOLT_MODEL", "NULL" } };
	int				  offset		= 8;
	for ( const char *const( &pair )[ 2 ] : fields ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, pair[ 0 ] );
		offset = AddCameraFixtureText( bytes, offset, pair[ 1 ] );
	}
	offset			  = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset			  = AddCameraFixtureText( bytes, offset, "SET_SCALE" );
	offset			  = AddIcarusLoopFixtureNumber( bytes, offset, 1.75f );
	const int academy = offset;
	offset			  = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset			  = AddCameraFixtureText( bytes, offset, "SET_WEAPON" );
	offset			  = AddCameraFixtureText( bytes, offset, "wP_blaster_pistol" );
	for ( int i = 0; i < 3; ++i ) {
		const bool			arena = i == 2;
		icarusView_t		view;
		icarusTranslation_t result;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		testFile_t			file;
		Check( view.Open( bytes, i ? offset : academy, bspSettings_t( ), i != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "equipment", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "equipment order translation" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		if ( arena ) {
			Check( strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_WEAPON" ) &&
					   strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_ITEM" ) &&
					   strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_FORCE_JUMP_LEVEL" ) &&
					   strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_REMOVELHANDBOLT_MODEL" ) &&
					   strstr( script, "owner.jkxSetScriptActorValue( \"SET_SCALE\", 1.75 )" ) &&
					   strstr( script, "owner.jkxSetScriptActorValue( \"SET_SABERACTIVE\", 0 )" ) &&
					   !strstr( script, "owner.jkxSetActor( \"SET_WEAPON\"" ),
				   "arena campaign equipment leak" );
		} else {
			Check( strstr( script, "owner.jkxSetActor( \"SET_ITEM\", 2 )" ) &&
					   strstr( script, "owner.jkxSetActor( \"SET_ITEM\", 3 )" ) &&
					   strstr( script, "owner.jkxSetActor( \"SET_WEAPON\", 101 )" ) &&
					   strstr( script, "owner.jkxSetActor( \"SET_WEAPON\", -1 )" ) &&
					   strstr( script, "owner.jkxCinematicHandProp( 0, \"none\" )" ) &&
					   strstr( script, "owner.jkxCrystalProperty( 0, 1 )" ) &&
					   ( !i || strstr( script, "owner.jkxSetActor( \"SET_WEAPON\", 2 )" ) ),
				   "campaign equipment codes" );
		}
	}
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			rejected;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "equipment", &rejected, result ) &&
			   result.offset == academy,
		   "Outcast accepted Academy pistol" );
}

static void TestIcarusWorldOrders( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const char	 *fields[][ 2 ] = { { "SET_SOLID", "false" },
									{ "SET_INVISIBLE", "true" },
									{ "SET_ADJUST_AREA_PORTALS", "true" },
									{ "SET_MORELIGHT", "true" },
									{ "SET_ANIM_LOWER", "BOTH_WALK1" } };
	int			  offset		= 8;
	for ( const char *( &pair )[ 2 ] : fields ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, pair[ 0 ] );
		offset = AddCameraFixtureText( bytes, offset, pair[ 1 ] );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_MOVE, 9 );
	for ( int index = 0; index < 2; ++index ) {
		PutInt( bytes + offset, TK_VECTOR );
		PutInt( bytes + offset + 4, 4 );
		PutFloat( bytes + offset + 8, float( TK_VECTOR ) );
		offset += 12;
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 1.25f );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, -2.0f );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 3.0f );
	}
	offset			 = AddIcarusLoopFixtureNumber( bytes, offset, 250 );
	const int server = offset;
	offset			 = AddIcarusLoopFixtureBlock( bytes, offset, ID_PLAY, 2 );
	offset			 = AddCameraFixtureText( bytes, offset, "PLAY_ROFF" );
	offset			 = AddCameraFixtureText( bytes, offset, "tracks/test" );
	for ( int i = 0; i < 3; ++i ) {
		const bool			arena = i == 2;
		icarusView_t		view;
		icarusTranslation_t result;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		testFile_t			file;
		Check( view.Open( bytes, arena ? offset : server, bspSettings_t( ), i != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "world", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, arena ),
			   "world order translation" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( strstr( script, "owner.jkxMakeNonSolid()" ) && strstr( script, "owner.jkxSetInvisible( 1 )" ) &&
				   strstr( script, "owner.jkxPlayLowerAnim( \"BOTH_WALK1\" )" ) &&
				   strstr( script, "owner.jkxLerpMover(" ) && strstr( script, "'1250 -2000 3000', 1, 0.250" ),
			   "world receiver or movement units" );
		if ( arena ) {
			Check( strstr( script, "owner.jkxStartNamedRoff( \"tracks/test\" )" ) &&
					   strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_ADJUST_AREA_PORTALS" ) &&
					   strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_MORELIGHT" ),
				   "server stubs or named ROFF" );
		} else {
			Check( strstr( script, "owner.setKey( \"adjust_area_portals\", \"1\" )" ) &&
					   strstr( script, "owner.jkxSetActor( \"SET_MORELIGHT\", 1 )" ),
				   "campaign portal or fill flags" );
		}
	}
}

static void TestIcarusFrameJoin( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusRunFixtureText( bytes, 8, ID_TASK, "range" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_ENDFRAME" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 7 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "range" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "bell" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "range" );
	for ( int i = 0; i < 3; ++i ) {
		icarusView_t		view;
		icarusTranslation_t result;
		char				failure[ 512 ];
		uint64_t			work  = 100000;
		icarusRunFixture_t	child = { };
		testFile_t			file;
		Check( view.Open( bytes, offset, bspSettings_t( ), i != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "frames", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, i == 2 ),
			   "frame task translation" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		if ( i == 2 ) {
			Check( strstr( script, "JKX_ICARUS_SERVER_UNSUPPORTED SET_ENDFRAME" ) &&
					   !strstr( script, "owner.jkxSetBrushFrame(" ) && !strstr( script, "anim_pending" ),
				   "arena entered campaign frame wait" );
		} else {
			const char *issued =
				strstr( script, "owner.setKey( \"script_frame_frames_8\", owner.getKey( \"anim_serial\" ) );" );
			const char *used = issued ? strstr( issued, "owner.useNamedTarget( \"bell\"" ) : NULL;
			Check( used &&
					   strstr( used, "owner.getKey( \"anim_serial\" ) == owner.getKey( \"script_frame_frames_8\" )" ) &&
					   strstr( used, "owner.getFloatKey( \"anim_pending\" )" ),
				   "frame wait blocked DO or lost its generation" );
		}
	}
}

static void TestScriptPresentation( ) {
	using namespace ravenIcarus;
	for ( int pass = 0; pass < 3; pass++ ) {
		unsigned char bytes[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  offset		= AddIcarusRunFixtureText( bytes, 8, ID_PRINT, "!Hello" );
		offset = AddIcarusRunFixtureText( bytes, offset, ID_PRINT, pass == 2 ? "@@@PLCONNECT" : "@MENUS_WRONG_WAY" );
		if ( pass != 2 ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
			offset = AddCameraFixtureText( bytes, offset, "SET_CENTERTEXTCOLOR" );
			offset = AddCameraFixtureText( bytes, offset, "CYAN" );
		}
		const char	 *fields[]		= { "SET_INTERFACE", "SET_GREET_ALLIES", "SET_LOOPSOUND", "SET_LOOPSOUND" };
		const char	 *values[]		= { "false", "true", "sound/jan.wav", "none" };
		for ( int i = 0; i < 4; ++i ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
			offset = AddCameraFixtureText( bytes, offset, fields[ i ] );
			offset = AddCameraFixtureText( bytes, offset, values[ i ] );
		}
		if ( pass == 0 ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
			offset = AddCameraFixtureText( bytes, offset, "SET_MISSION_STATUS_SCREEN" );
			offset = AddCameraFixtureText( bytes, offset, "false" );
		}
		icarusTranslation_t	 result;
		icarusView_t		 view;
		testFile_t			 file;
		char				 failure[ 512 ];
		uint64_t			 work	 = 100000;
		icarusRunFixture_t	 child	 = { };
		icarusVoiceFixture_t fixture = { ICARUS_SOUND_LOOP, 0, false };
		const bool			 arena	 = pass == 2;
		Check( view.Open( bytes, offset, bspSettings_t( ), pass != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "display", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, TestIcarusVoiceSample, &fixture, false,
											  false, arena ),
			   "Script presentation translation failed" );
		file.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		Check( ( strstr( script, "owner.jkxSetDisplayText( \"SET_MISSION_STATUS_SCREEN\", \"\" )" ) != NULL ) ==
				   ( pass == 0 ),
			   "Outcast mission screen setter must ignore its operand" );
		Check( arena ? strstr( script, "owner.jkxArenaPrint( \"@@@PLCONNECT\"" ) != NULL
					 : strstr( script, "owner.jkxSetDisplayText( \"ID_PRINT\", \"@MENUS_WRONG_WAY\"" ) &&
						   strstr( script, "owner.jkxSetDisplayText( \"SET_CENTERTEXTCOLOR\", \"CYAN\"" ),
			   "Script print lost a package prefix or campaign color request" );
		Check(
			fixture.calls == 1 && strstr( script, "owner.jkxLoopSound( \"sound/jk2/jan_cue\"" ) &&
				strstr( script, "owner.jkxLoopSound( \"\"" ) &&
				strstr( script, arena ? "owner.jkxArenaPrint( \"!Hello\""
									  : "owner.jkxSetDisplayText( \"ID_PRINT\", \"!Hello\"" ) &&
				strstr( script, arena ? "JKX_ICARUS_SERVER_UNSUPPORTED SET_INTERFACE" : "owner.jkxSetInterface( 0 )" ),
			"Script presentation lost loop or mode dispatch" );
	}
}
