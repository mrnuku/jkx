// Copyright (C) 2026 JKX
namespace jkx {
// PM_InKnockDownOnGround counts the entire knockdown and the first
// half second of recovery, unlike the shorter window used by impacts.
static bool DownForCutSP( idActor &actor, bool academy ) {
	const idAnimBlend &legs = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *pose = legs.AnimFullName( );
	if ( academy ) {
		const int remaining = legs.GetEndTime( ) - gameLocal.time;
		if ( !idStr::Icmp( pose, "BOTH_RELEASED" ) ||
			 ( !idStr::Icmp( pose, "BOTH_LK_DL_ST_T_SB_1_L" ) && remaining < 1000 ) ||
			 ( !idStr::Icmp( pose, "BOTH_PLAYER_PA_3_FLY" ) && remaining < 300 ) ) {
			return true;
		}
	}
	return !idStr::Icmpn( pose, "BOTH_KNOCKDOWN", 14 ) ||
		   ( gameLocal.time - legs.GetStartTime( ) < 500 &&
			 ( !idStr::Icmpn( pose, "BOTH_GETUP", 10 ) || !idStr::Icmpn( pose, "BOTH_FORCE_GETUP", 16 ) ) );
}
}
