#include "../../Game_local.h"
#include "Player.h"

CLASS_DECLARATION( idPlayer, jkxMultiplayerPlayer )
END_CLASS

void jkx::predictionState_t::Write( idBitMsgDelta &msg ) const {
	msg.WriteLong( life );
	msg.WriteBits( forcePower, 7 );
	msg.WriteLong( forceRegenTime );
	msg.WriteLong( jumpDrainTime );
	msg.WriteFloat( jumpStart );
	msg.WriteBits( jumping, 1 );
	msg.WriteBits( levitating, 1 );
	msg.WriteBits( impulseSequence, 1 );
}

void jkx::predictionState_t::Read( const idBitMsgDelta &msg ) {
	life			= msg.ReadLong( );
	forcePower		= msg.ReadBits( 7 );
	forceRegenTime	= msg.ReadLong( );
	jumpDrainTime	= msg.ReadLong( );
	jumpStart		= msg.ReadFloat( );
	jumping			= msg.ReadBits( 1 ) != 0;
	levitating		= msg.ReadBits( 1 ) != 0;
	impulseSequence = msg.ReadBits( 1 );
}

void jkxMultiplayerPlayer::SpawnToPoint( const idVec3 &origin, const idAngles &angles ) {
	const int nextLife		  = predicted.life + 1;
	predicted				  = jkx::predictionState_t( );
	predicted.life			  = nextLife;
	predicted.impulseSequence = ( gameLocal.usercmds[ entityNumber ].flags & UCF_IMPULSE_SEQUENCE ) != 0;
	idPlayer::SpawnToPoint( origin, angles );
}

void jkxMultiplayerPlayer::WriteToSnapshot( idBitMsgDelta &msg ) const {
	idPlayer::WriteToSnapshot( msg );
	predicted.Write( msg );
}

void jkxMultiplayerPlayer::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	idPlayer::ReadFromSnapshot( msg );
	predicted.Read( msg );
}
