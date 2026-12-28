// Copyright (C) 2026 JKX
#include "Capture.h"

namespace jkx {

static void WampaPoseJK3SP( idActor &victim, int anim, const char *clip, bool release ) {
	idAnimator &rig	 = *victim.GetAnimator( );
	const int	now	 = gameLocal.time;
	const bool	idle = !idStr::Icmp( clip, "BOTH_HANG_IDLE" );
	const float rate = GetTimeScaleMod( victim );
	// PM_LockedAnim and the saber, staff and script paths inspect individual
	// parts. A permanent ALL blend would hide both parts even after release.
	rig.Clear( ANIMCHANNEL_ALL, now, 0 );
	rig.PlayAnim( ANIMCHANNEL_LEGS, anim, now, 0 );
	SetBodyPlaybackRate( rig, ANIMCHANNEL_LEGS, anim, rate );
	rig.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, now, 0 );
	const int end	   = rig.CurrentAnim( ANIMCHANNEL_LEGS )->GetEndTime( );
	const int deadline = WampaHoldEndJK3SP( now, end, idle, release );
	victim.spawnArgs.SetInt( "monsterPoseEnd", end );
	if ( victim.IsType( idPlayer::Type ) ) {
		victim.spawnArgs.Set( "anim_hold_torso_clip", clip );
		victim.spawnArgs.Set( "anim_hold_legs_clip", clip );
	}
	WriteAnimationHold( victim.spawnArgs, { deadline, deadline } );
}

} // namespace jkx
