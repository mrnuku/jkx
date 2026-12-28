// Copyright (C) 2026 JKX
#pragma once

#include "../../movement/Movement.h"
#include "../../ai/NPC.h"
#include "../../mp/Player.h"

namespace jkx {
inline playerPosture_t PlayerPosture( idPlayer &actor ) {
	const gameVariant_t variant = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( MultiplayerBounds( variant ) ) {
		// In both MP games HANDEXTEND_KNOCKDOWN covers the whole recovery.
		// Read the replayed state, never the interpolated animation or a fake
		// down command (which would also push a swimmer under water).
		if ( actor.IsType( jkxMultiplayerPlayer::GetClassType( ) ) &&
			 static_cast<jkxMultiplayerPlayer &>( actor ).KnockedDown( ) ) {
			return playerPosture_t::Down;
		}
		if ( gameLocal.time < actor.spawnArgs.GetInt( "roll_until" ) ) {
			return playerPosture_t::Rolling;
		}
		return playerPosture_t::Free;
	}
	if ( variant == gameVariant_t::NONE || actor.IsInVehicle( ) ) {
		return playerPosture_t::Free;
	}

	const int now = gameLocal.time;
	if ( now < actor.spawnArgs.GetInt( "roll_until" ) ) {
		return playerPosture_t::Down;
	}
	const idAnimBlend &legs		 = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *clip		 = legs.AnimFullName( );
	const int		   remaining = legs.GetEndTime( ) - now;
	if ( variant == gameVariant_t::JK3SP ) {
		if ( !idStr::Icmp( clip, "BOTH_RELEASED" ) ||
			 SpecialKnockdownJK3( remaining, !idStr::Icmp( clip, "BOTH_LK_DL_ST_T_SB_1_L" ),
								  !idStr::Icmp( clip, "BOTH_PLAYER_PA_3_FLY" ) ) ) {
			return playerPosture_t::Down;
		}
		if ( remaining > 0 &&
			 ( !idStr::Icmpn( clip, "BOTH_GETUP_BROLL_", 17 ) || !idStr::Icmpn( clip, "BOTH_GETUP_FROLL_", 17 ) ) ) {
			// PM_CheckRollGetup returns before the standing clearance test.
			return playerPosture_t::Down;
		}
	}
	if ( jk2::InKnockdown( legs, now ) ) {
		return !idStr::Icmpn( clip, "BOTH_KNOCKDOWN", 14 ) || !idStr::Icmpn( clip, "BOTH_GETUP_CROUCH_", 18 )
				   ? playerPosture_t::Down
				   : playerPosture_t::Rising;
	}
	return playerPosture_t::Free;
}
} // namespace jkx
