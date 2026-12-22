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
	if ( GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "shadowtrooper" ) ) {
		ReplayActorEventJK3MP( clientNum, spawnArgs.GetBool( "cloaked" ) ? EVENT_CLOAK_ON : EVENT_CLOAK_OFF );
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.FindKey( "saber" ) ) {
		ReplayActorEventJK3MP( clientNum, spawnArgs.GetBool( "saber_active" ) ? EVENT_SABER_ON : EVENT_SABER_OFF );
		// A catch may have happened outside this client's instance or PVS.
		SendJediFlightJK3MP( clientNum );
	}
}

static void ReplayNPCEventJK3MP( const jkxNPC &actor, int clientNum, int event, const idBitMsg *payload ) {
	byte	 buffer[ 16 + MAX_EVENT_PARAM_SIZE ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( &actor ), 32 );
	msg.WriteByte( event );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( payload ? payload->GetSize( ) : 0, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	if ( payload ) {
		msg.WriteData( payload->GetData( ), payload->GetSize( ) );
	}
	networkSystem->ServerSendReliableMessage( clientNum, msg );
}

void jkxNPC::ReplayActorEventJK3MP( int clientNum, int event ) const {
	ReplayNPCEventJK3MP( *this, clientNum, event, NULL );
}

// Rank and return flag, launch timestamp, yaw and two world vectors. The
// replica extrapolates only the visual pose. All impacts remain server-side.
static constexpr int flightBytesJK3MP  = 1 + 4 + 7 * 4;
static constexpr int flightReturnJK3MP = 4;

static constexpr bool ValidFlightEventJK3MP( int state, int bytes ) {
	return state == 0 ? bytes == 1 : state > 0 && state < 8 && state != flightReturnJK3MP && bytes == flightBytesJK3MP;
}

static_assert( flightBytesJK3MP <= MAX_EVENT_PARAM_SIZE );
static_assert( ValidFlightEventJK3MP( 0, 1 ) && ValidFlightEventJK3MP( 7, 33 ) );
static_assert( !ValidFlightEventJK3MP( 4, 33 ) && !ValidFlightEventJK3MP( 1, 1 ) && !ValidFlightEventJK3MP( 0, 33 ) );

void jkxNPC::SendJediFlightJK3MP( int client ) const {
	const jkx::saberFlight_t &flight = jediFlightJK3MP;
	byte					  buffer[ flightBytesJK3MP ];
	idBitMsg				  msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( flight.rank | ( flight.rank && flight.returning ? flightReturnJK3MP : 0 ) );
	if ( flight.rank ) {
		msg.WriteLong( flight.launchTime );
		msg.WriteFloat( flight.yaw );
		for ( int i = 0; i < 3; ++i ) {
			msg.WriteFloat( flight.position[ i ] );
			msg.WriteFloat( flight.velocity[ i ] );
		}
	}
	if ( client < 0 ) {
		ServerSendInstanceEvent( EVENT_HILT_FLIGHT, &msg, false, -1 );
	} else {
		ReplayNPCEventJK3MP( *this, client, EVENT_HILT_FLIGHT, &msg );
	}
}

bool jkxNPC::ReceiveJediFlightJK3MP( int time, const idBitMsg &msg ) {
	// Preserve delivery order for turns and catches in the same server frame.
	const int bytes = msg.GetRemainingData( );
	if ( time < jediFlightSyncTime || bytes < 1 ) {
		return true;
	}
	const int state = msg.ReadByte( );
	if ( !ValidFlightEventJK3MP( state, bytes ) ) {
		return true;
	}
	jkx::saberFlight_t flight;
	flight.rank = state & 3;
	if ( flight.rank ) {
		flight.returning  = ( state & flightReturnJK3MP ) != 0;
		flight.launchTime = msg.ReadLong( );
		flight.yaw		  = msg.ReadFloat( );
		if ( FLOAT_IS_NAN( flight.yaw ) ) {
			return true;
		}
		for ( int i = 0; i < 3; ++i ) {
			flight.position[ i ] = msg.ReadFloat( );
			flight.velocity[ i ] = msg.ReadFloat( );
			if ( FLOAT_IS_NAN( flight.position[ i ] ) || FLOAT_IS_NAN( flight.velocity[ i ] ) ) {
				return true;
			}
		}
	}
	jediFlightJK3MP	   = flight;
	jediFlightSyncTime = time;
	spawnArgs.SetBool( "saberInFlight", flight.rank != 0 );
	spawnArgs.SetBool( "saberLeaving", flight.rank && !flight.returning );
	return true;
}
