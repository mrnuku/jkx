// Copyright (C) 2026 JKX
#include "SplitAnimation.h"

static idCVar g_synchSplitAnims( "g_synchSplitAnims", "1", CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT,
								 "Match the opposite campaign body channel when resuming an animation" );

void jkx::AlignSplitSP( const idActor &actor, idAnimator &rig, int channel, bool restart, bool both ) {
	if ( gameLocal.isMultiplayer || ( channel != ANIMCHANNEL_TORSO && channel != ANIMCHANNEL_LEGS ) ) {
		return;
	}
	const gameTitle_t title = actor.GetGameTitle( );
	if ( title != GAME_JK2 && title != GAME_JK3 ) {
		return;
	}
	const int		   opposite = channel == ANIMCHANNEL_TORSO ? ANIMCHANNEL_LEGS : ANIMCHANNEL_TORSO;
	const idAnimBlend &source	= *rig.CurrentAnim( opposite );
	idAnimBlend		  &dest		= *rig.CurrentAnim( channel );
	const int		   now		= gameLocal.time;
	if ( !source.Anim( ) || !dest.Anim( ) || source.IsDone( now ) || dest.IsDone( now ) ) {
		return;
	}
	const float rate		  = dest.GetPlaybackRate( );
	const bool	sameAnimation = source.AnimNum( ) == dest.AnimNum( );
	const bool	sameRange	  = sameAnimation || source.Anim( )->MD5Anim( 0 ) == dest.Anim( )->MD5Anim( 0 );
	if ( rate <= 0.0f || !MatchSplitSP( g_synchSplitAnims.GetInteger( ) != 0, title == GAME_JK3, restart, both,
										sameRange, sameAnimation, rate == source.GetPlaybackRate( ) ) ) {
		return;
	}
	if ( title == GAME_JK3 && channel == ANIMCHANNEL_TORSO &&
		 !idStr::Icmp( actor.spawnArgs.GetString( "npc_class" ), "rancor" ) ) {
		return;
	}
	// Copy phase only. SyncAnimChannels would also replace the requested
	// speed, cycle count and frame command ownership. Speed changes can
	// leave a time offset even when the start times are identical.
	const int delta = source.AnimTime( now ) - dest.AnimTime( now );
	if ( delta && ( dest.GetStartTime( ) == now || source.GetFrameNumber( now ) != dest.GetFrameNumber( now ) ) ) {
		dest.SetStartTime( dest.GetStartTime( ) - idMath::Ftoi( delta / rate ) );
	}
}
