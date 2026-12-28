// Copyright (C) 2026 JKX
static void TestForceOrders( ) {
	Check( jkx::FaceDownThrowSP( "BOTH_KNOCKDOWN3", "", 0 ) && !jkx::FaceDownThrowSP( "BOTH_KNOCKDOWN1", "", 900 ),
		   "front knockdown throw guard" );
	const char *const recovery[] = { "BOTH_FORCE_GETUP_F1", "BOTH_FORCE_GETUP_F2", "BOTH_GETUP3", "BOTH_GETUP4",
									 "BOTH_GETUP5" };
	const int		  cutoff[]	 = { 400, 900, 500, 300, 500 };
	for ( int i = 0; i < 5; ++i ) {
		Check( jkx::FaceDownThrowSP( "", recovery[ i ], cutoff[ i ] + 1 ) &&
				   !jkx::FaceDownThrowSP( "", recovery[ i ], cutoff[ i ] ),
			   "exact face-down get-up deadline" );
	}
	for ( int variant = 0; variant < 4; ++variant ) {
		const bool academy = ( variant & 1 ) != 0;
		const bool npc	   = ( variant & 2 ) != 0;
		idDict	   powers;
		powers.SetInt( "holocron_known", 1 );
		for ( int index = 0; index < 9; ++index ) {
			const char *field = jkx::holocronRanksSP[ index ][ 0 ];
			const char *key	  = jkx::ForceRankSP( field, 3, academy, npc );
			Check( key != NULL, "missing campaign rank key" );
			jkx::WriteForceRankSP( powers, field, key, 3 );
			Check( powers.GetInt( key ) == 3 && powers.GetInt( "holocron_known" ) == ( 1 << ( index + 1 ) ) - 1,
				   "scripted rank activation lost existing power" );
		}
		jkx::WriteForceRankSP( powers, "SET_FORCE_PULL_LEVEL", "force_pull_level", 0 );
		Check( powers.GetInt( "holocron_known" ) == 495 && powers.GetInt( "force_pull_level" ) == 0 &&
				   powers.GetInt( "force_push_level" ) == 3,
			   "revoking Pull also changed Push" );
		Check( powers.GetInt( npc ? "force_telepathy_level" : "force_mindtrick_level" ) == 3 &&
				   powers.GetInt( npc ? "force_saber_throw_level" : "saber_throw" ) == 3,
			   "wrong script receiver for Mind Trick or Saber Throw" );
	}
	Check( jkx::ScriptPowerFlagSP( "set_no_acrobatics" ) && jkx::ScriptPowerFlagSP( "SET_NO_FORCE" ) &&
			   jkx::ScriptPowerFlagSP( "SET_NO_MINDTRICK" ) && !jkx::ScriptPowerFlagSP( "SET_FORCE_PULL" ),
		   "NPC-only restrictions must not swallow a scripted cast" );

	idDict args;
	Check( jkx::SetHeldPowerRequestJK3( args, "SET_FORCE_GRIP", 1 ) &&
			   !jkx::SetHeldPowerRequestJK3( args, "SET_FORCE_GRIP", 2 ) && args.GetBool( "script_force_grip" ),
		   "scripted grip requires a valid held request" );
	Check( jkx::SetHeldPowerRequestJK3( args, "set_force_lightning", 1 ) &&
			   !jkx::SetHeldPowerRequestJK3( args, "SET_FORCE_LIGHTNING", -1 ) &&
			   args.GetBool( "script_force_lightning" ) && args.GetBool( "script_force_grip" ) &&
			   jkx::SetHeldPowerRequestJK3( args, "SET_FORCE_LIGHTNING", 0 ) &&
			   !args.FindKey( "script_force_lightning" ) && args.GetBool( "script_force_grip" ),
		   "Lightning and Grip requests have independent lifetimes" );
	int	   calls = 0;
	Check( jkx::SetThrowRequestJK3( args, "set_force_pull", 1 ) && jkx::SetThrowRequestJK3( args, "SET_FORCE_PULL", 0 ),
		   "cancel scripted Pull" );
	jkx::CheckForcedThrowsJK3( args, [ &calls ]( bool ) {
		++calls;
	} );
	Check( !calls, "cancelled Pull cast" );
	jkx::SetThrowRequestJK3( args, "SET_FORCE_PULL", 1 );
	jkx::SetThrowRequestJK3( args, "SET_FORCE_PUSH", 1 );
	jkx::CheckForcedThrowsJK3( args, [ &args, &calls ]( bool pull ) {
		Check( pull == ( calls == 1 ) && args.GetBool( jkx::ThrowRequestKey( pull ) ),
			   "forced order or request visibility during resistance" );
		++calls;
	} );
	jkx::CheckForcedThrowsJK3( args, [ &calls ]( bool ) {
		++calls;
	} );
	Check( calls == 2 && !args.FindKey( "script_force_pull" ) && !args.FindKey( "script_force_push" ),
		   "forced cast repeated after first attempt" );
	Check( args.GetBool( "script_force_grip" ) && jkx::SetHeldPowerRequestJK3( args, "SET_FORCE_GRIP", 0 ) &&
			   !args.FindKey( "script_force_grip" ), "Grip must persist through throw sampling until explicit release" );
}
