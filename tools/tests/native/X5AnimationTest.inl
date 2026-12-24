#include "../../../src/game/jkx/jk3mp/ScriptAnimation.h"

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
