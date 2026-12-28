// Copyright (C) 2026 JKX
static int AddWaveReceiver( unsigned char *bytes, int offset, const char *name ) {
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ravenIcarus::ID_AFFECT, 2 );
	offset = AddCameraFixtureText( bytes, offset, name );
	return AddIcarusLoopFixtureNumber( bytes, offset, float( ravenIcarus::TYPE_FLUSH ) );
}

static int AddEmptyCountCondition( unsigned char *bytes, int offset ) {
	using namespace ravenIcarus;
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_IF, 5 );
	offset = AddCameraFixtureTypedFloat( bytes, offset, ID_GET, float( ID_GET ) );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset = AddCameraFixtureText( bytes, offset, "SET_COUNT" );
	offset = AddCameraFixtureTypedFloat( bytes, offset, TK_EQUALS, 0 );
	return AddIcarusLoopFixtureNumber( bytes, offset, 0 );
}

static bool WaveReceiverContains( const char *text, int offset, const char *command ) {
	char declaration[ 96 ];
	idStr::snPrintf( declaration, sizeof( declaration ), "void icarus_wave_affect_%d(", offset );
	const char *start = strstr( text, declaration );
	const char *next  = start ? strstr( start + strlen( declaration ), " icarus_wave_" ) : NULL;
	const char *found = start ? strstr( start, command ) : NULL;
	return found && ( !next || found < next );
}

static void TestIcarusWave( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 2048 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset		= AddIcarusLoopFixtureBlock( bytes, 8, ID_DECLARE, 2 );
	offset						= AddIcarusLoopFixtureNumber( bytes, offset, float( TK_FLOAT ) );
	offset						= AddCameraFixtureText( bytes, offset, "fNumDeadTies" );
	offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset						= AddCameraFixtureText( bytes, offset, "fNumDeadTies" );
	offset						= AddCameraFixtureText( bytes, offset, "0" );

	// Byss dispatches the counter check without waiting for the affected player's sequencer.
	const int task	  = offset;
	offset			  = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "breakme" );
	offset			  = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset			  = AddCameraFixtureText( bytes, offset, "fNumDeadTies" );
	offset			  = AddCameraFixtureText( bytes, offset, "+1" );
	const int counter = offset;
	offset			  = AddWaveReceiver( bytes, offset, "TieDeathCounter" );
	offset			  = AddEmptyCountCondition( bytes, offset );
	const int player  = offset;
	offset			  = AddWaveReceiver( bytes, offset, "player" );
	offset			  = AddIcarusLoopFixtureBlock( bytes, offset, ID_FLUSH, 0 );
	for ( int i = 0; i < 4; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	}

	// The separate damage task is declared but never run. Its receivers nest instead of being siblings.
	const int damageTask = offset;
	offset				 = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "DamageShip" );
	int receivers[ 5 ];
	for ( int i = 0; i < 5; ++i ) {
		char target[ 48 ];
		idStr::snPrintf( target, sizeof( target ), "script_HealthGunTurret%d", i + 1 );
		receivers[ i ] = offset;
		offset		   = AddWaveReceiver( bytes, offset, target );
		offset		   = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset		   = AddCameraFixtureText( bytes, offset, "SET_DAMAGEENTITY" );
		offset		   = AddIcarusLoopFixtureNumber( bytes, offset, 3 );
	}
	for ( int i = 0; i < 6; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	}
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_LOOP, 1 );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, -1 );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 3 );
	offset			   = AddCameraFixtureTypedFloat( bytes, offset, ID_RANDOM, 16777216.0f );
	const int duration = offset + 8;
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 2500 );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 3500 );
	offset			   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "breakme" );
	offset			   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "wave1_tie1" );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_CAMERA, 7 );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_SHAKE ) );
	offset			   = AddCameraFixtureTypedFloat( bytes, offset, ID_RANDOM, 16777216.0f );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 0.5f );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 1 );
	offset			   = AddCameraFixtureTypedFloat( bytes, offset, ID_RANDOM, 16777216.0f );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 1000 );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 1500 );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );

	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "wave", &output, result ),
		   "Academy wave dispatch did not translate" );
	output.bytes.Append( 0 );
	const char *text  = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *start = strstr( text, "void icarus_wave( entity owner )" );
	const char *loop  = start ? strstr( start, "while ( !!owner )" ) : NULL;
	Check( loop && strstr( loop, "sys.jkxCameraShake( 0.500000000 + sys.random( 0.500000000 ), 1000.000000000 + "
								 "sys.random( 500.000000000 )" ),
		   "Academy wave lost its individual shake ranges" );
	char call[ 80 ];
	idStr::snPrintf( call, sizeof( call ), "icarus_wave_task_%d( owner, 0 )", task );
	Check( loop && IcarusBodyContains( loop, call ) &&
			   strstr( text, "owner.jkxTextVar( \"fNumDeadTies\", 3, \"+1\" )" ) &&
			   strstr( text, "owner.jkxAffect( \"TieDeathCounter\"" ),
		   "Academy wave lost its unjoined task or counter increment" );
	idStr::snPrintf( call, sizeof( call ), "icarus_wave_task_%d(", damageTask );
	Check( start && !IcarusBodyContains( start, call ), "Academy wave executed a dormant damage task" );
	Check( WaveReceiverContains( text, counter, "owner.jkxGetCount() == 0" ) &&
			   WaveReceiverContains( text, counter, "owner.jkxAffect( \"player\"" ) &&
			   WaveReceiverContains( text, player, "owner.jkxFlushActor();" ),
		   "Academy wave checked or flushed the wrong receiver" );
	for ( int i = 0; i < 5; ++i ) {
		Check( WaveReceiverContains( text, receivers[ i ], "owner.jkxDamageEntity( 3" ),
			   "Academy wave did not damage the nested turret receiver" );
		if ( i < 4 ) {
			idStr::snPrintf( call, sizeof( call ), "owner.jkxAffect( \"script_HealthGunTurret%d\"", i + 2 );
			Check( WaveReceiverContains( text, receivers[ i ], call ), "Academy wave flattened nested receivers" );
		}
	}
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "wave", NULL, result ),
		   "Outcast accepted Academy wave dispatch" );
	PutFloat( bytes + duration, 0 );
	PutFloat( bytes + duration + 12, 0 );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "wave", NULL, result ),
		   "Academy wave rejected a zero-duration random wait" );
	PutFloat( bytes + duration, -1 );
	PutFloat( bytes + duration + 12, -1 );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && !WriteIcarusScript( view, "wave", NULL, result ),
		   "Academy wave admitted an infinite task dispatch with only a negative wait" );

	offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_SET, 2 );
	offset = AddCameraFixtureText( bytes, offset, "SET_DAMAGEENTITY" );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 3 );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "wave", NULL, result ),
		   "Outcast accepted Academy SET_DAMAGEENTITY" );

	// Both Q3_GetFloat tables expose the current receiver's count.
	offset = AddEmptyCountCondition( bytes, 8 );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "finished" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	testFile_t outcast;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "counter", &outcast, result ),
		   "Outcast lost its count condition" );
	outcast.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( outcast.bytes.Ptr( ) ), "owner.jkxGetCount() == 0" ) != NULL,
		   "Outcast checked a different receiver's count" );
}
