// Copyright (C) 2026 JKX
#include "src/game/jkx/script/Wait.h"

static_assert( !jkx::IcarusElapsed( 500, 0.0f, 500 ) );
static_assert( jkx::IcarusElapsed( 500, -0.5f, 500 ) );
static_assert( jkx::IcarusWakeTime( 500, 0.0f, 2147483647 ) == 501 );
static_assert( jkx::IcarusWakeTime( 500, 1.99f, 2147483647 ) == 502 );
static_assert( jkx::IcarusWakeTime( 500, 2.0f, 2147483647 ) == 503 );
static_assert( jkx::IcarusWakeTime( 16777216, 0.0f, 2147483647 ) == 16777218 );
static_assert( jkx::IcarusWakeTime( 2147483520, 1000.0f, 2147483647 ) == 2147483647 );
static_assert( !jkx::IcarusElapsed( 100, 200.0f, 300 ) && jkx::IcarusElapsed( 100, 199.0f, 300 ) );
static_assert( jkx::FlushIcarusSequence( 42, 42, true, false ) );
static_assert( !jkx::FlushIcarusSequence( 42, 42, true, true ) );
static_assert( !jkx::FlushIcarusSequence( 42, 42, false, false ) );
static_assert( !jkx::FlushIcarusSequence( 42, 43, true, false ) );
static_assert( !jkx::FlushIcarusSequence( 0, 0, true, false ) );

static void TestIcarusWait( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, ID_WAIT, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 15000.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_FLUSH, 0 );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "resume" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "resume", &output, result ),
		   "Outcast post-wait FLUSH rejected" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *wait   = strstr( script, "sys.jkxWaitMS( 15000.000000000 )" );
	const char *flush  = wait ? strstr( wait, "owner.jkxFlushActor();" ) : NULL;
	Check( flush && strstr( flush, "owner.useNamedTarget( \"resume\"" ),
		   "FLUSH bypassed its wait or discarded the continuation" );

	for ( int variant = 0; variant < 2; ++variant ) {
		offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_SOUND, 2 );
		offset = AddCameraFixtureText( bytes, offset, "CHAN_VOICE" );
		offset = AddCameraFixtureText( bytes, offset, variant ? "sound/effects/null.wav" : "sound/null.wav" );
		testFile_t silence;
		Check( view.Open( bytes, offset, bspSettings_t( ), variant != 0 ) &&
				   WriteIcarusScript( view, "silence", &silence, result ),
			   "campaign voice cancellation required a separate sound dependency" );
		silence.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( silence.bytes.Ptr( ) ), "owner.stopSound( 1, 0 );" ),
			   "silent voice did not replace the active line" );
	}

	// Academy skip scripts insert a voice stop before severing the prior
	// return chain. The outer actor still waits for the fade and ends the level.
	offset = AddIcarusLoopFixtureBlock( bytes, 8, ID_AFFECT, 2 );
	offset = AddCameraFixtureText( bytes, offset, "director" );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_AFFECT, 2 );
	offset = AddCameraFixtureText( bytes, offset, "speaker" );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_INSERT ) );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SOUND, 2 );
	offset = AddCameraFixtureText( bytes, offset, "CHAN_VOICE" );
	offset = AddCameraFixtureText( bytes, offset, "sound/null.wav" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_FLUSH, 0 );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 250.0f );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_USE, "end_level" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	testFile_t skip;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "intro_skip", &skip, result ),
		   "Academy skip INSERT with FLUSH rejected" );
	skip.bytes.Append( 0 );
	script			   = reinterpret_cast<const char *>( skip.bytes.Ptr( ) );
	const char *stop   = strstr( script, "owner.stopSound( 1, 0 );" );
	flush			   = stop ? strstr( stop, "owner.jkxFlushActor();" ) : NULL;
	const char *insert = strstr( script, "owner.jkxInsertAffect( \"speaker\"" );
	wait			   = insert ? strstr( insert, "sys.jkxWaitMS( 250.000000000 )" ) : NULL;
	Check( flush && wait && strstr( wait, "owner.useNamedTarget( \"end_level\"" ),
		   "Inserted voice cleanup lost FLUSH or the outer receiver continuation" );
}
