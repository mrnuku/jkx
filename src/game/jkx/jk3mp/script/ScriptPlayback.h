// Copyright (C) 2026 JKX
#pragma once

#include "../ScriptAnimation.h"
#include "ScriptClips.h"
#include "../../movement/Gait.h"
#include "../../script/AnimationState.h"

namespace jkx {
inline int ScriptChannelJK3MP( int part ) {
	return part ? ANIMCHANNEL_LEGS : ANIMCHANNEL_TORSO;
}

inline void ApplyScriptChannelJK3MP( idActor &actor, int part, const scriptChannelJK3MP_t &pose ) {
	idAnimator	&animator = *actor.GetAnimator( );
	const int	 channel  = ScriptChannelJK3MP( part );
	idAnimBlend *current  = animator.CurrentAnim( channel );
	if ( current->AnimNum( ) != pose.animation || current->GetStartTime( ) != pose.start ) {
		animator.PlayAnim( channel, pose.animation, gameLocal.time, 0 );
		current = animator.CurrentAnim( channel );
		current->SetStartTime( pose.start );
	}
	animationHold_t hold			   = ReadAnimationHold( actor.spawnArgs );
	( part ? hold.lower : hold.upper ) = pose.end;
	WriteAnimationHold( actor.spawnArgs, hold );
}

inline void AssignAnimationTaskJK3MP( idDict &args, bool torso, bool legs ) {
	animationTasksJK3MP_t tasks = { args.GetInt( "anim_task_serial" ), args.GetInt( "anim_task_upper" ),
									args.GetInt( "anim_task_lower" ) };
	tasks.Assign( torso, legs );
	// A single-channel request clears TID_ANIM_BOTH. A paired request
	// replaces it. Neither owns the old server frame assignment.
	args.Delete( "anim_task_frame" );
	args.SetInt( "anim_task_serial", tasks.serial );
	args.SetInt( "anim_task_upper", tasks.upper );
	args.SetInt( "anim_task_lower", tasks.lower );
}

inline bool ScriptHoldTaskJK3MP( idActor &actor, const char *field ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != gameVariant_t::JK3MP ||
		 actor.GetGameTitle( ) != GAME_JK3 ) {
		return false;
	}
	const bool torso = !idStr::Icmp( field, "SET_ANIM_HOLDTIME_UPPER" );
	const bool legs	 = !idStr::Icmp( field, "SET_ANIM_HOLDTIME_LOWER" );
	if ( !torso && !legs && idStr::Icmp( field, "SET_ANIM_HOLDTIME_BOTH" ) ) {
		return false;
	}
	// The shipped server warns without changing either animation timer,
	// but Q3_Set still replaces the task. Expiry is not a task callback.
	gameLocal.Warning( "JKX_ICARUS_SERVER_UNSUPPORTED %s", field );
	AssignAnimationTaskJK3MP( actor.spawnArgs, !legs, !torso );
	return true;
}

inline bool PlayScriptJK3MP( idActor &actor, const char *clip, bool torso, bool legs, bool rage, bool speed,
							 bool *poseChanged = nullptr ) {
	if ( poseChanged ) {
		*poseChanged = false;
	}
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != gameVariant_t::JK3MP || actor.GetGameTitle( ) != GAME_JK3 ||
		 actor.health <= 0 || ( !torso && !legs ) ) {
		return false;
	}
	idAnimator				  &animator = *actor.GetAnimator( );
	const scriptRequestJK3MP_t request	= ScriptRequestJK3MP( clip, animator.ModelDef( ) );
	if ( !request.clip ) {
		gameLocal.Warning( "JKX_ANIMATION_UNKNOWN on '%s' (clip '%s')", actor.GetName( ), clip ? clip : "" );
		return false;
	}
	// Q3_SetAnimUpper/Lower accept the global name even when BG_SetAnim
	// cannot play it. Replace the task without disturbing a held pose.
	AssignAnimationTaskJK3MP( actor.spawnArgs, torso, legs );
	const int animation = request.animation;
	if ( !animation || !animator.GetAnim( animation ) || animator.AnimLength( animation ) <= 0 ) {
		gameLocal.Warning( "JKX_ANIMATION_UNAVAILABLE on '%s' (clip '%s')", actor.GetName( ), clip );
		return true;
	}
	const bool gait =
		RunningAnim( request.clip, gameVariant_t::JK3MP ) || WalkingAnim( request.clip, gameVariant_t::JK3MP );
	int played = 0;
	for ( int part = 0; part < 2; ++part ) {
		const int channel = ScriptChannelJK3MP( part );
		if ( !( part ? legs : torso ) || !animator.ModelDef( )->NumJointsOnChannel( channel ) ) {
			continue;
		}
		const int duration = ScriptDurationJK3MP( animator.AnimLength( animation ), !part, gait, rage, speed );
		ApplyScriptChannelJK3MP( actor, part, { animation, gameLocal.time, gameLocal.time + duration } );
		++played;
	}
	if ( played == 2 ) {
		animator.CurrentAnim( ANIMCHANNEL_TORSO )->AllowFrameCommands( false );
	}
	if ( poseChanged ) {
		*poseChanged = played != 0;
	}
	return true;
}

inline void ClearScriptAnimationJK3MP( idDict &args ) {
	args.Delete( "anim_hold_until" );
	args.Delete( "anim_hold_legs_until" );
	args.Delete( "anim_hold_upper" );
}
} // namespace jkx
