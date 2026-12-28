// Copyright (C) 2026 JKX
#include "ArenaGear.h"
// The existing player snapshot has no holdable extension bits. Send changes
// through the same reliable entity channel as arm injuries and button holds.
// Spawn identity routes the event, life and sequence fence command replay.
int jkxMultiplayerPlayer::EquipmentFlagsMP( ) const {
	return int( portableShield ) | ( int( seeker ) << 1 ) | ( int( predicted.medpacBig ) << 2 ) |
		   ( int( hasHealthDispenser ) << 3 ) | ( int( hasAmmoDispenser ) << 4 ) |
		   ( int( spawnArgs.GetBool( "has_eweb" ) ) << 5 ) | ( int( predicted.jetpack.carried ) << 6 ) |
		   ( int( predicted.jetpack.active ) << 7 ) | ( int( predicted.cloak.carried ) << 8 ) |
		   ( int( predicted.cloak.active ) << 9 ) | ( int( spawnArgs.GetBool( "siege_fast_regen" ) ) << 10 ) |
		   ( invulnerableTimer > gameLocal.time ? jkx::invulnerableGearMP : 0 );
}

void jkxMultiplayerPlayer::WriteEquipmentMP( idBitMsg &msg ) const {
	msg.WriteLong( predicted.life );
	msg.WriteLong( predicted.impulseSequence );
	msg.WriteShort( EquipmentFlagsMP( ) );
	msg.WriteLong( droneUntil );
	msg.WriteLong( boonUntil );
	msg.WriteLong( selectionSerial );
	msg.WriteLong( ysalamiriUntil );
	msg.WriteLong( darkUntil );
	msg.WriteLong( lightUntil );
	msg.WriteByte( selectedHoldable );
	if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		const jkx::jetpack_t &pack	= predicted.jetpack;
		const jkx::cloak_t	 &cloak = predicted.cloak;
		msg.WriteByte( pack.fuel );
		msg.WriteLong( pack.reduce );
		msg.WriteLong( pack.recharge );
		msg.WriteLong( pack.toggle );
		msg.WriteLong( pack.started );
		msg.WriteByte( cloak.fuel );
		msg.WriteLong( cloak.reduce );
		msg.WriteLong( cloak.recharge );
		msg.WriteLong( cloak.toggle );
	}
}

bool jkxMultiplayerPlayer::WriteInitialEquipmentMP( idBitMsg &msg ) const {
	if ( !EquipmentFlagsMP( ) && !droneUntil && !boonUntil && !lightUntil && !darkUntil && !ysalamiriUntil ) {
		return false;
	}
	byte	 buffer[ MAX_EVENT_PARAM_SIZE ];
	idBitMsg state;
	state.Init( buffer, sizeof( buffer ) );
	state.BeginWriting( );
	WriteEquipmentMP( state );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_EQUIPMENT );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( state.GetSize( ), idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteData( state.GetData( ), state.GetSize( ) );
	return true;
}

void jkxMultiplayerPlayer::SendEquipmentMP( ) {
	if ( !gameLocal.isServer || !gameLocal.isNewFrame ) {
		return;
	}
	const int  flags   = EquipmentFlagsMP( );
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool powered = academy && ( predicted.jetpack.carried || predicted.cloak.carried );
	const bool cycling = powered && ( predicted.jetpack.active || predicted.cloak.active ||
									  predicted.jetpack.fuel < 100 || predicted.cloak.fuel < 100 );
	if ( equipment.life == predicted.life && flags == equipment.flags && droneUntil == equipment.drone &&
		 boonUntil == equipment.boon && selectionSerial == equipment.serial && ysalamiriUntil == equipment.lizard &&
		 darkUntil == equipment.dark && lightUntil == equipment.light &&
		 ( !powered || predicted.impulseSequence == equipment.sequence ) &&
		 ( !cycling || equipment.time + 200 > gameLocal.time ) &&
		 ( cycling ||
		   ( equipment.pack.fuel == predicted.jetpack.fuel && equipment.cloak.fuel == predicted.cloak.fuel ) ) ) {
		return;
	}
	if ( academy && predicted.jetpack.active && ( !equipment.pack.active || equipment.life != predicted.life ) ) {
		StartSoundShader( declManager->FindSound( "sound/jk3/deployables/jeton", false ), SND_CHANNEL_ITEM, 0, true,
						  NULL );
	}
	equipment.life	   = predicted.life;
	equipment.sequence = predicted.impulseSequence;
	equipment.time	   = gameLocal.time;
	equipment.flags	   = flags;
	equipment.drone	   = droneUntil;
	equipment.boon	   = boonUntil;
	equipment.serial   = selectionSerial;
	equipment.lizard   = ysalamiriUntil;
	equipment.dark	   = darkUntil;
	equipment.light	   = lightUntil;
	equipment.pack	   = predicted.jetpack;
	equipment.cloak	   = predicted.cloak;
	byte	 buffer[ MAX_EVENT_PARAM_SIZE ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	WriteEquipmentMP( msg );
	ServerSendEvent( EVENT_EQUIPMENT, &msg, false, -1 );
}

void jkxMultiplayerPlayer::ReceiveEquipmentMP( const idBitMsg &msg, int time ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( msg.GetRemainingReadBits( ) != ( academy ? 65 : 35 ) * 8 ) {
		return;
	}
	const int life = msg.ReadLong( );
	if ( life < predicted.life || life < equipment.life || ( life == equipment.life && time < equipment.time ) ) {
		return;
	}
	equipment.life	   = life;
	equipment.time	   = time;
	equipment.sequence = msg.ReadLong( );
	equipment.flags	   = msg.ReadShort( );
	equipment.drone	   = msg.ReadLong( );
	equipment.boon	   = msg.ReadLong( );
	equipment.serial   = msg.ReadLong( );
	equipment.lizard   = msg.ReadLong( );
	equipment.dark	   = msg.ReadLong( );
	equipment.light	   = msg.ReadLong( );
	equipment.selected = msg.ReadByte( );
	if ( academy ) {
		jkx::jetpack_t &pack  = equipment.pack;
		jkx::cloak_t   &cloak = equipment.cloak;
		pack.carried		  = ( equipment.flags & 64 ) != 0;
		pack.active			  = ( equipment.flags & 128 ) != 0;
		pack.fuel			  = msg.ReadByte( );
		pack.reduce			  = msg.ReadLong( );
		pack.recharge		  = msg.ReadLong( );
		pack.toggle			  = msg.ReadLong( );
		pack.started		  = msg.ReadLong( );
		cloak.carried		  = ( equipment.flags & 256 ) != 0;
		cloak.active		  = ( equipment.flags & 512 ) != 0;
		cloak.fuel			  = msg.ReadByte( );
		cloak.reduce		  = msg.ReadLong( );
		cloak.recharge		  = msg.ReadLong( );
		cloak.toggle		  = msg.ReadLong( );
	}
	RestoreEquipmentMP( );
}

void jkxMultiplayerPlayer::RestoreEquipmentMP( ) {
	if ( !gameLocal.isClient ) {
		return;
	}
	const bool current = equipment.life == predicted.life && health > 0 && !spectating;
	if ( !current ) {
		selectionSerial				= 0;
		classicSelector.item		= 0;
		classicSelector.itemEndTime = 0;
	}
	if ( current && IsLocalClient( ) && equipment.sequence > predicted.impulseSequence ) {
		return;
	}
	const int flags = current ? equipment.flags : 0;
	portableShield	= ( flags & 1 ) != 0;
	seeker			= ( flags & 2 ) != 0;
	droneUntil		= current ? equipment.drone : 0;
	boonUntil		= current ? equipment.boon : 0;
	// A fuel correction must never undo a later manual selection.
	if ( current && selectionSerial != equipment.serial ) {
		selectionSerial		 = equipment.serial;
		classicSelector.item = equipment.selected;
	}
	ysalamiriUntil = current ? equipment.lizard : 0;
	darkUntil	   = current ? equipment.dark : 0;
	lightUntil	   = current ? equipment.light : 0;
	if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		predicted.medpacBig = ( flags & 4 ) != 0;
		hasHealthDispenser	= ( flags & 8 ) != 0;
		hasAmmoDispenser	= ( flags & 16 ) != 0;
		hasDispenser		= hasHealthDispenser || hasAmmoDispenser;
		spawnArgs.SetBool( "has_eweb", ( flags & 32 ) != 0 );
		// Once the class snapshot arrives its map profile owns regeneration.
		// An older equipment event may still be waiting for this life.
		if ( spawnArgs.GetInt( "siege_class_index", "-1" ) < 0 ) {
			spawnArgs.SetBool( "siege_fast_regen", ( flags & 1024 ) != 0 );
		}
		predicted.jetpack	= current ? equipment.pack : jkx::jetpack_t( );
		const bool previous = predicted.cloak.active;
		predicted.cloak		= current ? equipment.cloak : jkx::cloak_t( );
		if ( previous != predicted.cloak.active ) {
			const bool active	   = predicted.cloak.active;
			predicted.cloak.active = previous;
			ApplyCloakJK3MP( active, false );
		}
	}
}
