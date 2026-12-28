// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ScriptAnimation.h"
#include "../../../src/game/jkx/jk3mp/ai/ActorState.h"
#include "../../../src/game/jkx/jk3mp/script/ScriptClips.h"

struct scriptBankX5_t {
	constexpr int GetSpecificAnim( const char *name ) const {
		return !jkx::CompareScriptClipJK3MP( name, "BOTH_WALK2" )		  ? 7
			   : !jkx::CompareScriptClipJK3MP( name, "BOTH_KNEELATTACK" ) ? 8
																		  : 0;
	}
};

static constexpr bool TestScriptClipJK3MP( ) {
	const scriptBankX5_t bank = { };
	// LADDER_IDLE is in animTable but absent from every retail bank.
	// KNEELATTACK exists in a bank but does not name a server animation.
	const jkx::scriptRequestJK3MP_t missing = jkx::ScriptRequestJK3MP( "both_ladder_idle", &bank );
	const jkx::scriptRequestJK3MP_t unknown = jkx::ScriptRequestJK3MP( "BOTH_KNEELATTACK", &bank );
	const jkx::scriptRequestJK3MP_t droid	= jkx::ScriptRequestJK3MP( "Both_RunBack1", &bank );
	if ( !missing.clip || missing.clip[ 0 ] != 'B' || missing.animation || unknown.clip || unknown.animation ||
		 droid.animation != 7 || jkx::ScriptClipJK3MP( "" ) || jkx::ScriptClipJK3MP( "BOTH_WALK2x" ) ) {
		return false;
	}
	jkx::animationTasksJK3MP_t tasks = { 7, 7, 7 };
	tasks.Assign( false, true );
	return tasks.upper == 0 && tasks.lower == 8 && jkx::ScriptRequestJK3MP( "BOTH_WALK2", &bank ).animation == 7;
}

static_assert( sizeof( jkx::scriptClipsJK3MP ) / sizeof( jkx::scriptClipsJK3MP[ 0 ] ) == 1543 );
static_assert( TestScriptClipJK3MP( ) );

static constexpr bool TestFrameAssignmentJK3MP( ) {
	int		  upper	  = 2;
	int		  lower	  = 2;
	const int pending = jkx::AssignFrameTaskJK3MP( 2, upper, lower );
	if ( pending != 3 || upper || lower ) {
		return false;
	}
	const int replacement = jkx::AssignFrameTaskJK3MP( pending, upper, lower );
	upper				  = 1;
	lower				  = 2;
	return replacement != pending && jkx::AssignFrameTaskJK3MP( 0x7fffffff, upper, lower ) == 3 && upper == 1 &&
		   lower == 2;
}

static_assert( TestFrameAssignmentJK3MP( ) );

static constexpr bool TestAnimationReplacementJK3MP( ) {
	jkx::animationTasksJK3MP_t tasks = { };
	tasks.Assign( true, false );
	tasks.Assign( false, true );
	if ( tasks.upper != 1 || tasks.lower != 2 ) {
		return false;
	}
	tasks.Assign( true, false );
	if ( tasks.upper != 3 || tasks.lower != 2 ) {
		return false;
	}
	tasks.Assign( true, true );
	tasks.Assign( false, true );
	if ( tasks.upper || tasks.lower != 5 ) {
		return false;
	}
	tasks.Assign( true, true );
	tasks.Assign( true, false );
	return tasks.upper == 7 && !tasks.lower;
}

static_assert( TestAnimationReplacementJK3MP( ) );
