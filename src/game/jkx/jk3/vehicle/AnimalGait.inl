// Copyright (C) 2026 JKX
#include "AnimalGait.h"

void jkx::AnimalGaitJK3( idAnimator &animator, float speed, float maximum, bool walking, bool turbo ) {
	const jkx::animalGait_t gait = jkx::AnimalStrideJK3( speed, maximum, walking, turbo, false );
	const int				clip = animator.GetAnim( jkx::AnimalClipJK3( gait ) );
	if ( clip && animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ) {
		animator.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, jkx::AnimalBlendJK3( gait ) );
	}
}
