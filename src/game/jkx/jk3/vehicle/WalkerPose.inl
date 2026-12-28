// Copyright (C) 2026 JKX
#include "WalkerPose.h"

namespace jkx {
void WalkerGaitJK3( idAnimator &animator, float speed, float maximum, bool walking, bool occupied ) {
	const walkerGait_t stride = WalkerStrideJK3( speed, maximum, walking, occupied );
	const char		  *pose;
	switch ( stride ) {
		case walkerGait_t::OPEN:
			pose = "BOTH_STAND2";
			break;
		case walkerGait_t::STAND:
			pose = "BOTH_STAND1";
			break;
		case walkerGait_t::REVERSE:
			pose = "BOTH_WALKBACK1";
			break;
		case walkerGait_t::WALK:
			pose = "BOTH_WALK1";
			break;
		case walkerGait_t::RUN:
			pose = "BOTH_RUN1";
			break;
		default:
			return;
	}
	const int clip = animator.GetAnim( pose );
	if ( !clip || animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) == clip ) {
		return;
	}
	// These are whole-body MD5 clips. Running a second torso channel
	// would duplicate the foot-contact sounds authored on the legs.
	if ( stride == walkerGait_t::OPEN || stride == walkerGait_t::STAND ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, WalkerBlendJK3( stride ) );
	} else {
		animator.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, WalkerBlendJK3( stride ) );
	}
}
} // namespace jkx
