#pragma once

#include "AnimationHold.h"
#include "../../jk3mp/ScriptAnimation.h"
#include "../../movement/Gait.h"

namespace jkx {
inline animationHold_t ReadAnimationHold( const idDict &args ) {
	const int upper = args.GetInt( "anim_hold_until" );
	const int lower = args.FindKey( "anim_hold_legs_until" ) ? args.GetInt( "anim_hold_legs_until" )
					  : args.GetBool( "anim_hold_upper" )	 ? 0
															 : upper;
	return { upper, lower };
}

inline void WriteAnimationHold( idDict &args, animationHold_t hold ) {
	args.SetInt( "anim_hold_until", hold.upper );
	args.SetInt( "anim_hold_legs_until", hold.lower );
	args.SetBool( "anim_hold_upper", hold.upper && !hold.lower );
}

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
