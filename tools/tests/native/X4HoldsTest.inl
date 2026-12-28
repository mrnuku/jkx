// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/Capture.h"
#include "../../../src/game/jkx/sp/script/AnimationHold.h"

static_assert( jkx::WampaHoldEndJK3SP( 200, 250, true, false ) == 300 );
static_assert( jkx::WampaHoldEndJK3SP( 200, 600, true, false ) == 600 );
static_assert( jkx::WampaHoldEndJK3SP( 200, 250, false, false ) == 250 );
static_assert( jkx::WampaHoldEndJK3SP( 200, 450, false, true ) == 950 );
static_assert( !jkx::CanReplaceLockedAnimation( true, jkx::AnimationHoldActive( 949, 950 ), true, false ) );
static_assert( jkx::CanReplaceLockedAnimation( true, jkx::AnimationHoldActive( 950, 950 ), true, false ) );
static_assert( jkx::CanReplaceLockedAnimation( true, true, true, true ) );
static_assert( jkx::CanReplaceLockedAnimation( false, true, true, false ) );

static constexpr bool TestAnimationReplacementSP( ) {
	jkx::animationTasksSP_t	   tasks = { };
	const jkx::animationHold_t hold	 = { 500, 500 };
	tasks.AssignSP( hold, true, true, false );
	tasks.AssignSP( hold, true, false, false );
	if ( tasks.upper != 2 || tasks.lower != 1 ) {
		return false;
	}
	tasks.AssignSP( hold, true, true, false );
	tasks.AssignSP( hold, false, true, true );
	if ( tasks.upper || tasks.lower != 4 ) {
		return false;
	}
	tasks.AssignSP( hold, true, true, false );
	tasks.AssignSP( { 0, 500 }, true, false, false );
	if ( tasks.upper || tasks.lower != 5 ) {
		return false;
	}
	tasks = { 0x7fffffff, 1, 2 };
	tasks.AssignSP( hold, true, false, false );
	return tasks.serial == 3 && tasks.upper == 3 && tasks.lower == 2;
}

static_assert( TestAnimationReplacementSP( ) );
