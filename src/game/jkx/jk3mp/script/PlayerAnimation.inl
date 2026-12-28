// Copyright (C) 2026 JKX
#include "ScriptPlayback.h"

// One life and two (animation, start, end) tuples. Like native AI snapshots,
// animation numbers refer to the current model, not to global clip indices.
static constexpr int scriptAnimationBytes = 7 * 4;
static_assert( scriptAnimationBytes <= MAX_EVENT_PARAM_SIZE );

bool jkxMultiplayerPlayer::WriteScriptAnimationJK3MP( idBitMsg &msg, bool initial ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || spectating || health <= 0 || !predicted.life ||
		 !spawnArgs.FindKey( "anim_hold_until" ) ) {
		return false;
	}
	const jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time );
	if ( hold.Done( ) ) {
		return false;
	}
	msg.BeginWriting( );
	if ( initial ) {
		msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
		msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
		msg.WriteByte( EVENT_SCRIPT_ANIMATION );
		msg.WriteLong( gameLocal.time );
		msg.WriteBits( scriptAnimationBytes, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
		msg.WriteByteAlign( );
	}
	msg.WriteLong( predicted.life );
	for ( int part = 0; part < 2; ++part ) {
		const int		   deadline = part ? hold.lower : hold.upper;
		const idAnimBlend *blend	= animator.CurrentAnim( jkx::ScriptChannelJK3MP( part ) );
		msg.WriteLong( deadline ? blend->AnimNum( ) : 0 );
		msg.WriteLong( deadline ? blend->GetStartTime( ) : 0 );
		msg.WriteLong( deadline );
	}
	return true;
}

bool jkxMultiplayerPlayer::WriteInitialScriptAnimationJK3MP( idBitMsg &msg ) {
	return WriteScriptAnimationJK3MP( msg, true );
}

void jkxMultiplayerPlayer::SendScriptAnimationJK3MP( ) {
	byte	 data[ scriptAnimationBytes ];
	idBitMsg msg;
	msg.Init( data, sizeof( data ) );
	if ( WriteScriptAnimationJK3MP( msg, false ) ) {
		ServerSendInstanceEvent( EVENT_SCRIPT_ANIMATION, &msg, false, -1 );
	}
}

void jkxMultiplayerPlayer::UpdateScriptAnimationJK3MP( ) {
	if ( gameLocal.isClient && scriptPose.life && scriptPose.life <= predicted.life ) {
		if ( scriptPose.life == predicted.life && health > 0 && !spectating && animator.ModelDef( ) ) {
			jkx::ClearScriptAnimationJK3MP( spawnArgs );
			for ( int part = 0; part < 2; ++part ) {
				const jkx::scriptChannelJK3MP_t &channel = scriptPose.channels[ part ];
				if ( channel.end > gameLocal.time && animator.GetAnim( channel.animation ) &&
					 animator.ModelDef( )->NumJointsOnChannel( jkx::ScriptChannelJK3MP( part ) ) ) {
					jkx::ApplyScriptChannelJK3MP( *this, part, channel );
				}
			}
			const jkx::scriptChannelJK3MP_t &upper = scriptPose.channels[ 0 ];
			const jkx::scriptChannelJK3MP_t &lower = scriptPose.channels[ 1 ];
			if ( upper.animation == lower.animation && upper.start == lower.start && upper.end > gameLocal.time &&
				 lower.end > gameLocal.time &&
				 animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == upper.animation &&
				 animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) == lower.animation ) {
				animator.CurrentAnim( ANIMCHANNEL_TORSO )->AllowFrameCommands( false );
			}
		}
		scriptPose = { };
	}
	if ( spawnArgs.FindKey( "anim_hold_until" ) ) {
		const jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time );
		if ( hold.Done( ) || health <= 0 || spectating ) {
			jkx::ClearScriptAnimationJK3MP( spawnArgs );
		} else {
			jkx::WriteAnimationHold( spawnArgs, hold );
		}
	}
}
