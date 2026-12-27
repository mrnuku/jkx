#include "../../../src/game/jkx/jk3mp/ScriptAnimation.h"
#include "../../../src/game/jkx/jk3mp/ai/ActorState.h"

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
