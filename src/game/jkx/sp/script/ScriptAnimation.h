// Copyright (C) 2026 JKX
#pragma once

#include "AnimationHold.h"
#include "../../GameVariant.h"
#include "../../script/AnimationState.h"

namespace jkx {
inline bool AssignAnimationTaskSP( idDict &args, bool accepted, bool torso, bool legs, bool replaceBoth ) {
	if ( !accepted || gameLocal.isMultiplayer ) {
		return accepted;
	}
	animationTasksSP_t tasks = { args.GetInt( "anim_task_serial" ), args.GetInt( "anim_task_upper" ),
								 args.GetInt( "anim_task_lower" ) };
	tasks.AssignSP( ReadAnimationHold( args ).Pending( gameLocal.time ), torso, legs, replaceBoth );
	args.SetInt( "anim_task_serial", tasks.serial );
	args.SetInt( "anim_task_upper", tasks.upper );
	args.SetInt( "anim_task_lower", tasks.lower );
	return true;
}

// Academy PM_LockedAnim. These are the actors' paired poses, scepter
// sequences and Wampa captures. Entry attempts such as BOTH_KYLE_GRAB
// can still miss and are intentionally interruptible.
inline bool LockedAnimationJK3( const char *clip ) {
	static const char *const locked[] = {
		"BOTH_KYLE_PA_1",		  "BOTH_KYLE_PA_2",		"BOTH_KYLE_PA_3",		"BOTH_PLAYER_PA_1",
		"BOTH_PLAYER_PA_2",		  "BOTH_PLAYER_PA_3",	"BOTH_PLAYER_PA_3_FLY", "BOTH_TAVION_SCEPTERGROUND",
		"BOTH_TAVION_SWORDPOWER", "BOTH_SCEPTER_START", "BOTH_SCEPTER_HOLD",	"BOTH_SCEPTER_STOP",
		"BOTH_GRABBED",			  "BOTH_RELEASED",		"BOTH_HANG_IDLE",		"BOTH_HANG_ATTACK",
		"BOTH_HANG_PAIN" };
	for ( const char *name : locked ) {
		if ( !idStr::Icmp( name, clip ) ) {
			return true;
		}
	}
	return false;
}

inline bool AnimationTimedJK3( const idAnimBlend &current, int deadline ) {
	return deadline ? AnimationHoldActive( gameLocal.time, deadline ) : !current.IsDone( gameLocal.time );
}

inline bool TimedLockedChannelJK3( idActor &actor, int channel ) {
	if ( GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) != gameVariant_t::JK3SP ) {
		return false;
	}
	const idAnimBlend &pose = *actor.GetAnimator( )->CurrentAnim( channel );
	if ( !LockedAnimationJK3( pose.AnimFullName( ) ) ) {
		return false;
	}
	const animationHold_t hold = ReadAnimationHold( actor.spawnArgs );
	return AnimationTimedJK3( pose, channel == ANIMCHANNEL_TORSO ? hold.upper : hold.lower );
}

inline bool ScriptMayReplaceJK3( bool alive, const idAnimBlend &current, int deadline, const char *clip ) {
	const bool timed = AnimationTimedJK3( current, deadline );
	return CanReplaceLockedAnimation( alive, timed, LockedAnimationJK3( current.AnimFullName( ) ),
									  LockedAnimationJK3( clip ) );
}

inline void ReleaseScriptLock( idAnimator &animator, int channel ) {
	// Posting an idle state does not replace the live blend until next tick.
	// A zero Raven timer unlocks this part for the very next SET, even when
	// both instructions execute in one script frame.
	if ( LockedAnimationJK3( animator.CurrentAnim( channel )->AnimFullName( ) ) ) {
		animator.Clear( channel, gameLocal.time, 0 );
	}
}
} // namespace jkx
