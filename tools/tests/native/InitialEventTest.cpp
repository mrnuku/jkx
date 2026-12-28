// Copyright (C) 2026 JKX
// Run via tools/tests/jkx_initial_event_contract.py.
#include <cassert>
#include <cstdint>
#include <cstring>
#include <vector>
#include "game/jkx/GameVariant.h"
#include "game/jkx/mp/DrainNetwork.h"
#include "game/jkx/mp/EnhancementNetwork.h"

using byte	  = unsigned char;
using bytes_t = std::vector<byte>;
#define ID_INLINE inline
#undef INT_MAX

namespace idMath {
constexpr int INT_MAX = 0x7fffffff;

int ILog2( float value ) {
	assert( value == 128 );
	return 7;
}

int BitsForInteger( int );
}

namespace idLib {
struct errors_t {
	void Error( const char *, ... ) {
		assert( false );
	}

	void FatalError( const char *, ... ) {
		assert( false );
	}

	void Warning( const char *, ... ) {
		assert( false );
	}
} errors, *common = &errors;
}

struct idBitMsg {
	byte	   *writeData;
	const byte *readData;
	int			maxSize, curSize, writeBit;
	bool		overflowed;
	void Init( byte *, int );
	const byte *GetData( ) const;
	int GetSize( ) const;
	void BeginWriting( );
	void WriteByteAlign( );
	void WriteByte( int );
	void WriteLong( int );
	void WriteBits( int, int );
	byte *GetByteSpace( int );
	void WriteData( const void *, int );

	bool CheckOverflow( int n ) const {
		assert( curSize * 8 + n <= maxSize * 8 );
		return false;
	}
};

struct delivery_t {
	int		viewer, event;
	bytes_t bytes;
};

static std::vector<delivery_t> sent;

struct idEntity {
	int entityNumber = 0;
	int spawnId		 = -12345678;

	void ServerSendInstanceEvent( int event, const idBitMsg *msg, bool save, int exclude ) const {
		assert( !save && exclude == -1 );
		sent.push_back( { -1, event, bytes_t( msg->GetData( ), msg->GetData( ) + msg->GetSize( ) ) } );
	}
};

struct {
	void ServerSendReliableMessage( int viewer, const idBitMsg &msg ) {
		sent.push_back( { viewer, -1, bytes_t( msg.GetData( ), msg.GetData( ) + msg.GetSize( ) ) } );
	}
} network, *networkSystem = &network;

struct {
	int				   time			  = 0x123456;
	bool			   isListenServer = false;
	idEntity		   local;
	jkx::gameVariant_t variant;

	idEntity *GetLocalPlayer( ) {
		return &local;
	}

	int GetSpawnId( const idEntity *actor ) const {
		return actor->spawnId;
	}

	jkx::gameVariant_t GameVariant( ) const {
		return variant;
	}
} gameLocal;

namespace jkx {
struct predictionState_t {
	int				life = 7, seeingUntil = 0, drainUntil = 0, drainHandUntil = 0, drainReady = 0, drainPass = 0;
	enhancementMP_t enhancement;
};
}

constexpr int MAX_INSTANCES = 8;

struct jkxMultiplayerPlayer : idEntity {
	// Distinct sentinel IDs, independent of SDK class event numbering.
	enum {
		EVENT_DRAIN		  = 172,
		EVENT_ENHANCEMENT = 193
	};

	jkx::predictionState_t predicted;

	int ForceRank( const char *name ) const {
		assert( !strcmp( name, "force_drain_level" ) );
		return 2;
	}

	int GetInstance( ) const {
		return 3;
	}

	bool WriteInitialEnhancementMP( idBitMsg & ) const;
	bool WriteInitialDrainMP( idBitMsg & ) const;
};

struct jkxMount : idEntity {
	void SendInstrumentJK3MP( int, int, const idBitMsg & );
};

struct jkxCorpse : idEntity {
	void SendBodyEventMP( int, int, const idBitMsg & ) const;
};

#include "Producers.inl"

// Independent wire oracle for the four writers before 15d13bdbd5.
static void Long( bytes_t &result, uint32_t v ) {
	for ( int shift = 0; shift < 32; shift += 8 ) {
		result.push_back( byte( v >> shift ) );
	}
}

static bytes_t Packet( const idEntity &source, byte event, int time, const bytes_t &payload ) {
	bytes_t result{ GAME_RELIABLE_MESSAGE_EVENT };
	Long( result, source.spawnId );
	result.push_back( event );
	Long( result, time );
	result.push_back( byte( payload.size( ) ) );
	result.insert( result.end( ), payload.begin( ), payload.end( ) );
	return result;
}

static void Attachments( bool seat, int count ) {
	jkxMount  mount;
	jkxCorpse corpse;
	mount.spawnId	= 0x13572468;
	const int event = seat ? 76 : 42;
	byte	  data[ MAX_EVENT_PARAM_SIZE ];
	idBitMsg  msg;
	msg.Init( data, sizeof( data ) );
	msg.BeginWriting( );
	bytes_t payload;
	for ( int i = 0; i < count; ++i ) {
		payload.push_back( byte( i * 31 ) );
		msg.WriteByte( payload.back( ) );
	}
	for ( int client : { -1, 0, 5 } ) {
		sent.clear( );
		if ( seat ) {
			mount.SendInstrumentJK3MP( client, event, msg );
		} else {
			corpse.SendBodyEventMP( client, event, msg );
		}
		assert( sent.size( ) == 1 && sent.front( ).viewer == client );
		if ( client < 0 ) {
			assert( sent.front( ).event == event && sent.front( ).bytes == payload );
		} else {
			const idEntity &source = seat ? static_cast<const idEntity &>( mount ) : corpse;
			assert( sent.front( ).event == -1 &&
					sent.front( ).bytes == Packet( source, event, gameLocal.time, payload ) );
		}
	}
}

static void Replay( bool academy ) {
	gameLocal.variant = academy ? jkx::gameVariant_t::JK3MP : jkx::gameVariant_t::JK2MP;
	jkxMultiplayerPlayer actor;
	idEntity			 viewer;
	viewer.entityNumber = 6;
	byte	 data[ 256 ];
	idBitMsg msg;
	msg.Init( data, sizeof( data ) );
	for ( bool active : { true, false } ) {
		jkx::predictionState_t &state = actor.predicted;
		state						  = { };
		const int time				  = gameLocal.time;
		if ( active ) {
			state.drainUntil				   = time + 500;
			state.drainHandUntil			   = time + 1800;
			state.drainReady				   = time - 1;
			state.drainPass					   = 5;
			state.enhancement.protectUntil	   = time + 2100;
			state.enhancement.protectDrainTime = time + 300;
			state.enhancement.pushEffectTime   = academy ? time + 600 : 0;
			state.seeingUntil				   = time + 1500;
			state.enhancement.getupPush = state.enhancement.pullEffect = academy;
			state.enhancement.dodgeAnim								   = 3;
			state.enhancement.dodgeUntil							   = time + 250;
		}
		bytes_t enhancement;
		Long( enhancement, 7 );
		enhancement.push_back( 3 );
		for ( int offset : { 0, 2100, 0, 0, 0, 0, 300, 0, academy ? 600 : 1500 } ) {
			Long( enhancement, active && offset ? time + offset : 0 );
		}
		enhancement.push_back( active ? ( academy ? 43 : 3 ) : 0 );
		Long( enhancement, active ? time + 250 : 0 );
		bytes_t drain;
		Long( drain, 7 );
		drain.push_back( 3 );
		for ( int offset : { 500, 1800, -1 } ) {
			Long( drain, active ? time + offset : 0 );
		}
		drain.push_back( active ? 5 : 0 );
		drain.push_back( active ? 1 : 0 );
		assert( enhancement.size( ) == 46 && drain.size( ) == 19 );
		for ( bool transfer : { false, true } ) {
			sent.clear( );
			if ( transfer ) {
				Transfer( &actor, viewer, msg );
			} else {
				Join( &actor, viewer.entityNumber, msg );
			}
			assert( sent.size( ) == 2 && sent[ 0 ].viewer == 6 && sent[ 1 ].viewer == 6 );
			assert( sent[ 0 ].bytes == Packet( actor, 193, time, enhancement ) );
			assert( sent[ 1 ].bytes == Packet( actor, 172, time, drain ) );
		}
		gameLocal.time += 3000;
	}
	sent.clear( );
	gameLocal.isListenServer = true;
	Transfer( &actor, gameLocal.local, msg );
	gameLocal.isListenServer = false;
	actor.predicted.life	 = 0;
	Join( &actor, 6, msg );
	assert( sent.empty( ) );
}

// A sampled timestamp may precede the current simulation tick.
static void SampleTime( ) {
	idEntity actor;
	byte	 data[ 32 ];
	idBitMsg msg;
	msg.Init( data, sizeof( data ) );
	const int time = gameLocal.time - 250;
	jkx::BeginInitialEventMP( msg, actor, 73, time, 1 );
	msg.WriteByte( 19 );
	assert( bytes_t( data, data + msg.GetSize( ) ) == Packet( actor, 73, time, { 19 } ) );
}

int main( ) {
	SampleTime( );
	for ( int size : { 5, 40, MAX_EVENT_PARAM_SIZE } ) {
		Attachments( false, size );
	}
	for ( int size : { 18, 25 } ) {
		Attachments( true, size );
	}
	Replay( false );
	Replay( true );
}
