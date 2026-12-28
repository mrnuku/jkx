// Copyright (C) 2026 JKX
#include "FighterPose.h"

void jkxMount::SetFlightPose( int pose ) {
	const int previous = pose < 0 ? -1 : spawnArgs.GetInt( "fighterPose" );
	if ( pose < 0 ) {
		pose = jkx::InitialFighterPoseJK3( gameLocal.isMultiplayer );
	}
	const jkx::fighterClip_t change = jkx::FighterClipJK3( previous, pose );
	if ( change == jkx::fighterClip_t::Unchanged ) {
		return;
	}
	// TIEs have only ROOT, and the Z-95 has gears without folding wings.
	// The flight flags still advance when the model omits the matching clip.
	spawnArgs.SetInt( "fighterPose", pose );
	const char *const names[] = { "BOTH_VS_IDLE", "BOTH_WINGS_OPEN", "BOTH_WINGS_CLOSE", "BOTH_GEARS_OPEN",
								  "BOTH_GEARS_CLOSE" };
	const int		  clip	  = animator.GetAnim( names[ static_cast<int>( change ) ] );
	if ( clip ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 300 );
	}
	if ( change == jkx::fighterClip_t::GearOpen && gameLocal.isMultiplayer && !gameLocal.isClient ) {
		StartSound( "snd_soundLand", SND_CHANNEL_ANY, 0, true, NULL );
	}
}
