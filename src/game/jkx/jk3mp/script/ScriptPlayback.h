#pragma once

#include "../ScriptAnimation.h"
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

inline bool PlayScriptJK3MP( idActor &actor, const char *clip, bool torso, bool legs, bool rage, bool speed ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != gameVariant_t::JK3MP || actor.GetGameTitle( ) != GAME_JK3 ||
		 actor.health <= 0 || !actor.GetAnimator( )->ModelDef( ) ) {
		return false;
	}
	idAnimator &animator  = *actor.GetAnimator( );
	int			animation = animator.GetAnim( clip );
	// BG_SetAnim substitutes the droid walk for three missing gait clips.
	if ( !animation && ( !idStr::Icmp( clip, "BOTH_RUNBACK1" ) || !idStr::Icmp( clip, "BOTH_WALKBACK1" ) ||
						 !idStr::Icmp( clip, "BOTH_RUN1" ) ) ) {
		animation = animator.GetAnim( "BOTH_WALK2" );
	}
	if ( !animation || !animator.GetAnim( animation ) || animator.AnimLength( animation ) <= 0 ) {
		gameLocal.Warning( "JKX_ANIMATION_UNAVAILABLE on '%s' (clip '%s')", actor.GetName( ), clip );
		return false;
	}
	const bool gait	  = RunningAnim( clip, gameVariant_t::JK3MP ) || WalkingAnim( clip, gameVariant_t::JK3MP );
	bool	   played = false;
	for ( int part = 0; part < 2; ++part ) {
		const int channel = ScriptChannelJK3MP( part );
		if ( !( part ? legs : torso ) || !animator.ModelDef( )->NumJointsOnChannel( channel ) ) {
			continue;
		}
		const int duration = ScriptDurationJK3MP( animator.AnimLength( animation ), !part, gait, rage, speed );
		ApplyScriptChannelJK3MP( actor, part, { animation, gameLocal.time, gameLocal.time + duration } );
		played = true;
	}
	if ( played && torso && legs && animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) == animation ) {
		animator.CurrentAnim( ANIMCHANNEL_TORSO )->AllowFrameCommands( false );
	}
	if ( played ) {
		AssignAnimationTaskJK3MP( actor.spawnArgs, torso, legs );
	}
	return played;
}

inline void ClearScriptAnimationJK3MP( idDict &args ) {
	args.Delete( "anim_hold_until" );
	args.Delete( "anim_hold_legs_until" );
	args.Delete( "anim_hold_upper" );
}
} // namespace jkx
