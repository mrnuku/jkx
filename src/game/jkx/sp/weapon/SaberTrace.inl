// Copyright (C) 2026 JKX
#include "SaberTrace.h"
#include "../../jk3sp/Movement.h"
#include "../../jk3sp/force/SaberPose.h"

namespace jkx {

template<class contactList_t> static void SortTraceContactsSP( contactList_t &victims, int first ) {
	OrderTraceRaySP( victims.Ptr( ), first, victims.Num( ) );
}

static float SaberTraceScaleSP( ) {
	return cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( );
}

static bool TraceDueSP( idActor &actor, int sampleTime ) {
	idDict	 &args = actor.spawnArgs;
	const int now  = gameLocal.time;
	const int deadline =
		args.FindKey( "saberDamageDebounceTime" ) ? args.GetInt( "saberDamageDebounceTime" ) : sampleTime + 50;
	if ( deadline - now > 50 ) {
		// Unpausing during Force Speed can leave the old clock far ahead.
		args.SetInt( "saberDamageDebounceTime", now + 50 );
		args.Delete( "saberTraceTime" );
		return false;
	}
	if ( !SaberTraceDueSP( now, args.GetInt( "saberTraceTime", "-1" ), deadline ) ) {
		return false;
	}
	// CG_Player alone skips kicks during Speed. PM_KickingAnim tests the
	// clip, including get-up rolls, without testing the animation timer.
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	const bool speed   = SpeedActive( now, args.GetInt( "force_speed_until" ) );
	if ( !academy || !speed ) {
		return true;
	}
	const char *pose	= actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const bool	kicking = pose && ( GroundKickJK3( pose ) || HoldAirKickJK3( pose, 1 ) );
	return SaberTraceKickSP( academy, speed, SaberTraceScaleSP( ), kicking,
							 pose && !idStr::Icmp( pose, "BOTH_A7_KICK_S" ) );
}

static void RecordTraceSP( idActor &actor ) {
	idDict	 &args = actor.spawnArgs;
	const int now  = gameLocal.time;
	if ( args.GetInt( "saberDamageDebounceTime" ) > now ) {
		return;
	}
	const bool speed = SpeedActive( now, args.GetInt( "force_speed_until" ) );
	args.SetInt( "saberTraceTime", now );
	args.SetInt( "saberDamageDebounceTime", now + SaberTraceIntervalSP( speed, SaberTraceScaleSP( ) ) );
}

static bool SuppressSaberEffectsSP( const idActor &actor ) {
	return !gameLocal.isMultiplayer &&
		   !SaberTraceEffectsSP( actor.GetGameTitle( ) == GAME_JK3,
								 SpeedActive( gameLocal.time, actor.spawnArgs.GetInt( "force_speed_until" ) ),
								 SaberTraceScaleSP( ) );
}

static bool LostSuperBreakSP( idActor &actor ) {
	if ( gameLocal.isMultiplayer || actor.GetGameTitle( ) != GAME_JK3 ) {
		return false;
	}
	const char *pose = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	return pose && ForceSuperBreakJK3( pose ) && !idStr::Icmp( pose + idStr::Length( pose ) - 2, "_L" );
}

static bool ParryFallSP( idActor &defender ) {
	const char *pose = defender.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	return SaberParryFallSP( defender.GetGameTitle( ) == GAME_JK3, pose && ForceSuperBreakJK3( pose ) );
}

}
