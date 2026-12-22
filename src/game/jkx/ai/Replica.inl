#include "Replica.h"
#include "../../mp/HordeSnapshot.h"

bool jkxNPC::ClientStale( ) {
	if ( IsNetworkReplica( ) && GetGameTitle( ) == jkx::GAME_JK3 ) {
		// idEntity unlinks the movement hull only. Don't leave posed hit
		// surfaces behind when this actor leaves the viewer's arena.
		UnlinkCombat( );
		arenaHilts[ 0 ].reset( );
		arenaHilts[ 1 ].reset( );
	}
	return idAI::ClientStale( );
}

void jkxNPC::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	const bool replica = IsNetworkReplica( ) && GetGameTitle( ) == jkx::GAME_JK3;
	if ( replica && netSnapPose && !af.IsActive( ) ) {
		// Reinstall even unchanged channels on PVS entry. Their local
		// playback phase can predate the pause or the last rate change.
		for ( int i = 0; i < NET_ANIM_CHANNELS; ++i ) {
			appliedNetAnims[ i ].anim = -1;
		}
	}
	idAI::ReadFromSnapshot( msg );
	if ( replica &&
		 jkx::RevealCorpseJK3MP( IsHidden( ), ( netFlags & horde::AI_NET_FLAG_HIDDEN_BIT ) != 0, aifl.dead ) ) {
		// Spawning and dying can share one snapshot interval. Reveal the
		// corpse without restoring a live actor's collision or ambient loop.
		idEntity::Show( );
	}
}

void jkxNPC::ReplayDroidHeadJK3MP( int clientNum ) const {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || !spawnArgs.GetBool( "headOff" ) ||
		 !jkx::ArenaAstromech( spawnArgs.GetString( "npc_class" ) ) ) {
		return;
	}
	ReplayActorEventJK3MP( clientNum, EVENT_DROID_HEAD_OFF );
}

void jkxNPC::ReplayEquipmentJK3MP( int clientNum ) const {
	if ( GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.FindKey( "saber" ) ) {
		ReplayActorEventJK3MP( clientNum, spawnArgs.GetBool( "saber_active" ) ? EVENT_SABER_ON : EVENT_SABER_OFF );
	}
}

void jkxNPC::ReplayActorEventJK3MP( int clientNum, int event ) const {
	byte	 buffer[ 16 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( event );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 0, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	networkSystem->ServerSendReliableMessage( clientNum, msg );
}
