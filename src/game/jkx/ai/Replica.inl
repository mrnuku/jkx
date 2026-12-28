// Copyright (C) 2026 JKX
#include "Replica.h"
#include "../jk3mp/ai/HiltState.h"
#include "../mp/SaberFeedback.h"
#include "../../mp/HordeSnapshot.h"

void jkxNPC::SaberClash( const idVec3 &point, jkxNPC &other ) {
	const int now = gameLocal.time;
	// Both sweeps can resolve the same crossing. The first attacker owns
	// its reliable event, including follow-up rays and the opposite sweep.
	if ( !gameLocal.isServer || !gameLocal.isNewFrame ||
		 !jkx::SaberClashDueMP( now, jediClashTime, other.jediClashTime, other.jediClashPeer == entityNumber ) ) {
		return;
	}
	jediClashPeer = other.entityNumber;
	byte	 buffer[ 12 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( point[ i ] );
	}
	ServerSendInstanceEvent( EVENT_SABER_CLASH, &msg, false, -1 );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_NPC_CLASH_SENT entity=%d peer=%d contact=%d point=%s\n", entityNumber,
						  other.entityNumber, now, point.ToString( 2 ) );
	}
	PresentClashJK3MP( point, now );
}

void jkxNPC::PresentClashJK3MP( const idVec3 &point, int time ) {
	if ( time <= jediClashTime || !jkx::SaberFeedbackFreshMP( gameLocal.time - time ) ) {
		return;
	}
	jediClashTime		   = time;
	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer || viewer->GetInstance( ) != GetInstance( ) ) {
		return;
	}
	const int now = gameLocal.isClient ? gameLocal.realClientTime : gameLocal.time;
	jkx::PresentSaberClashMP( *this, point, idVec3( 0, 1, 0 ), now );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_NPC_CLASH entity=%d contact=%d point=%s present=%d\n", entityNumber, time,
						  point.ToString( 2 ), now );
	}
}

bool jkxNPC::ClientStale( ) {
	shieldShell.Clear( );
	if ( IsNetworkReplica( ) && GetGameTitle( ) == jkx::GAME_JK3 ) {
		ClearForceGlow( );
		// Avoid showing the previous side between re-entry and acknowledgement.
		spawnArgs.Delete( "teamowner" );
		spawnArgs.Delete( "seekerOwnerId" );
		spawnArgs.Delete( "maxhealth" );
		spawnArgs.Delete( "showhealth" );
		// If we leave before the death snapshot, only restore the cut on
		// re-entry. Never launch a stale piece from the previous arena.
		if ( beastLimbPendingJK3MP ) {
			spawnArgs.Delete( "beastLimbPoint" );
			spawnArgs.Delete( "beastLimbVelocity" );
		}
		if ( spawnArgs.FindKey( "snd_motor" ) || spawnArgs.FindKey( "snd_probe_hover" ) ) {
			StopSound( SND_CHANNEL_BODY2, false );
		}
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
	if ( replica && beastLimbPendingJK3MP ) {
		PresentBeastLimbJK3MP( );
	}
	if ( replica &&
		 jkx::RevealCorpseJK3MP( IsHidden( ), ( netFlags & horde::AI_NET_FLAG_HIDDEN_BIT ) != 0, aifl.dead ) ) {
		// Spawning and dying can share one snapshot interval. Reveal the
		// corpse without restoring a live actor's collision or ambient loop.
		idEntity::Show( );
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

void jkxNPC::ReplayDroidHeadJK3MP( int clientNum ) const {
	if ( GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	// A client first seeing a moving droid may have missed the edge
	// that started its loop. Use the existing ordered sound channel.
	if ( health > 0 && !IsHidden( ) && ( spawnArgs.GetBool( "probe_motor" ) || spawnArgs.GetBool( "motorPlaying" ) ) ) {
		const char			*key	= spawnArgs.GetBool( "probe_motor" ) ? "snd_probe_hover" : "snd_motor";
		const idSoundShader *shader = declManager->FindSound( spawnArgs.GetString( key ), false );
		if ( shader ) {
			byte	 buffer[ 5 ];
			idBitMsg msg;
			msg.Init( buffer, sizeof( buffer ) );
			msg.BeginWriting( );
			idGameLocal::WriteDecl( msg, shader );
			msg.WriteByte( SND_CHANNEL_BODY2 );
			ReplayNPCEventJK3MP( *this, clientNum, EVENT_STARTSOUNDSHADER, &msg );
		}
	}
	if ( health <= 0 && beastLimbJK3MP != jkx::HL_NONE ) {
		// Acknowledged first visibility restores the corpse, never a new throw.
		byte	 buffer[ 1 ];
		idBitMsg msg;
		msg.Init( buffer, sizeof( buffer ) );
		msg.BeginWriting( );
		msg.WriteByte( beastLimbJK3MP );
		ReplayNPCEventJK3MP( *this, clientNum, EVENT_BEAST_LIMB, &msg );
	}
	if ( jkx::IsMarkJK3MP( *this ) && spawnArgs.GetInt( "markLost" ) ) {
		// Replay the cumulative loss mask on PVS entry without replaying impacts.
		SendMarkSurfacesJK3MP( clientNum );
	}
	if ( IsType( jkxInterrogator::Type ) ) {
		SendDroidPoseJK3MP( clientNum );
	} else if ( jkx::ArenaAstromech( spawnArgs.GetString( "npc_class" ) ) ) {
		if ( spawnArgs.GetBool( "headOff" ) ) {
			ReplayActorEventJK3MP( clientNum, EVENT_DROID_HEAD_OFF );
		} else {
			SendDroidPoseJK3MP( clientNum );
		}
	} else if ( actorLookMessage >= 0 ) {
		// Also replay a cleared target when the actor returns to the PVS.
		SendActorLookJK3MP( clientNum );
	}
}

void jkxNPC::ReplayEquipmentJK3MP( int clientNum ) const {
	SendReticleJK3MP( clientNum );
	if ( GetGameTitle( ) == jkx::GAME_JK3 && ( spawnArgs.GetInt( "shockedUntil" ) > gameLocal.time ||
											   spawnArgs.FindKey( "saber" ) || spawnArgs.GetBool( "force_rage" ) ) ) {
		SendBodyPowerJK3MP( clientNum );
	}
	if ( spawnArgs.FindKey( "vehicleDroidOwner" ) ) {
		SendVehicleDroidJK3MP( clientNum );
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "shadowtrooper" ) ) {
		ReplayActorEventJK3MP( clientNum, spawnArgs.GetBool( "cloaked" ) ? EVENT_CLOAK_ON : EVENT_CLOAK_OFF );
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.FindKey( "saber" ) ) {
		ReplayActorEventJK3MP( clientNum, spawnArgs.GetBool( "saber_active" ) ? EVENT_SABER_ON : EVENT_SABER_OFF );
		// A catch may have happened outside this client's instance or PVS.
		SendJediFlightJK3MP( clientNum );
		if ( arenaSaberMoves.get( ) && arenaSaberMoves->Paired( ) && lockAnimJK3MP ) {
			SendLockPoseJK3MP( clientNum );
		}
	}
}

void jkxNPC::SendReticleJK3MP( int clientNum ) const {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ||
		 GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	const int maximum =
		jkx::ReticleMaximumJK3MP( spawnArgs.GetInt( "showhealth" ) != 0, spawnArgs.GetInt( "maxhealth" ) );
	const int owner = spawnArgs.GetInt( "seekerOwnerId" );
	// A restored neutral teamowner is significant even when it is zero.
	if ( !maximum && !owner && !spawnArgs.FindKey( "teamowner" ) ) {
		return;
	}
	// Current health is already in idAI's delta. Only the authored
	// maximum and affiliation are absent when a damaged NPC enters PVS.
	byte	 buffer[ 9 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( spawnArgs.GetInt( "teamowner" ) & 255 );
	msg.WriteLong( maximum );
	msg.WriteLong( owner );
	if ( clientNum < 0 ) {
		ServerSendInstanceEvent( EVENT_RETICLE, &msg, false, -1 );
	} else {
		ReplayNPCEventJK3MP( *this, clientNum, EVENT_RETICLE, &msg );
	}
}

bool jkxNPC::ReceiveReticleJK3MP( int time, const idBitMsg &msg ) {
	if ( !gameLocal.isClient || !IsNetworkReplica( ) ||
		 !jkx::ReticleUpdateJK3MP( time, reticleSyncTime, msg.GetRemainingReadBits( ) ) ) {
		return true;
	}
	const int side	  = msg.ReadByte( );
	const int maximum = msg.ReadLong( );
	const int owner	  = msg.ReadLong( );
	if ( maximum < 0 || ( owner && ( owner & ( MAX_GENTITIES - 1 ) ) >= MAX_CLIENTS ) ) {
		return true;
	}
	reticleSyncTime = time;
	spawnArgs.SetInt( "teamowner", side );
	spawnArgs.SetInt( "maxhealth", maximum );
	spawnArgs.SetBool( "showhealth", maximum > 0 );
	spawnArgs.SetInt( "seekerOwnerId", owner );
	return true;
}

void jkxNPC::SendActorLookJK3MP( int clientNum ) const {
	byte	 buffer[ 4 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( actorLookSpawn );
	if ( clientNum < 0 ) {
		ServerSendInstanceEvent( EVENT_DROID_LOOK, &msg, false, -1 );
	} else {
		ReplayNPCEventJK3MP( *this, clientNum, EVENT_DROID_LOOK, &msg );
	}
}

void jkxNPC::SendMarkSurfacesJK3MP( int clientNum ) const {
	byte	 buffer[ 1 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( spawnArgs.GetInt( "markLost" ) & 255 );
	if ( clientNum < 0 ) {
		ServerSendInstanceEvent( EVENT_MARK_SURFACES, &msg, false, -1 );
	} else {
		ReplayNPCEventJK3MP( *this, clientNum, EVENT_MARK_SURFACES, &msg );
	}
}

void jkxNPC::SendDroidPoseJK3MP( int clientNum ) const {
	byte	 buffer[ 8 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteUShort( ANGLE2SHORT( droidYaw ) );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteUShort( ANGLE2SHORT( droidEye[ i ] ) );
	}
	if ( clientNum < 0 ) {
		ServerSendInstanceEvent( EVENT_DROID_POSE, &msg, false, -1 );
	} else {
		ReplayNPCEventJK3MP( *this, clientNum, EVENT_DROID_POSE, &msg );
	}
}

void jkxNPC::SendBodyPowerJK3MP( int clientNum ) const {
	byte	 buffer[ 5 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( spawnArgs.GetBool( "force_rage" ) ? 1 : spawnArgs.GetBool( "force_protect" ) ? 2 : 0 );
	msg.WriteLong( spawnArgs.GetInt( "shockedUntil" ) );
	if ( clientNum < 0 ) {
		ServerSendInstanceEvent( EVENT_BODY_POWER, &msg, false, -1 );
	} else {
		ReplayNPCEventJK3MP( *this, clientNum, EVENT_BODY_POWER, &msg );
	}
}

void jkxNPC::SendVehicleDroidJK3MP( int clientNum ) const {
	byte	 buffer[ 4 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( spawnArgs.GetInt( "vehicleDroidOwner" ) );
	if ( clientNum < 0 ) {
		ServerSendInstanceEvent( EVENT_VEHICLE_DROID, &msg, false, -1 );
	} else {
		ReplayNPCEventJK3MP( *this, clientNum, EVENT_VEHICLE_DROID, &msg );
	}
}

void jkxNPC::ReplayActorEventJK3MP( int clientNum, int event ) const {
	ReplayNPCEventJK3MP( *this, clientNum, event, NULL );
}

// idAI mirrors a playing clip. The paired pose instead holds a frame
// and blends to the next one only when a combatant wins pressure.
void jkxNPC::SetLockPoseJK3MP( int clip, int from, int frame, int start ) {
	if ( lockAnimJK3MP == clip && lockStartJK3MP == start && lockFromJK3MP == from && lockToJK3MP == frame ) {
		return;
	}
	lockAnimJK3MP  = clip;
	lockStartJK3MP = start;
	lockFromJK3MP  = from;
	lockToJK3MP	   = frame;
	if ( gameLocal.isServer ) {
		SendLockPoseJK3MP( -1 );
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_NPC_LOCK role=%s entity=%d clip=%d from=%d frame=%d start=%d\n",
						  gameLocal.isServer ? "server" : "replica", entityNumber, clip, from, frame, start );
	}
}

void jkxNPC::SendLockPoseJK3MP( int client ) const {
	byte	 buffer[ 10 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteShort( lockAnimJK3MP );
	msg.WriteShort( lockFromJK3MP );
	msg.WriteShort( lockToJK3MP );
	msg.WriteLong( lockStartJK3MP );
	if ( client < 0 ) {
		ServerSendInstanceEvent( EVENT_SABER_LOCK_POSE, &msg, false, -1 );
	} else {
		ReplayNPCEventJK3MP( *this, client, EVENT_SABER_LOCK_POSE, &msg );
	}
}

void jkxNPC::ApplyLockPoseJK3MP( ) {
	if ( !lockAnimJK3MP || health <= 0 || af.IsActive( ) || IsHidden( ) ) {
		return;
	}
	// A reliable update and the pose snapshot can arrive in either order.
	// Never replace a release, pain or death clip with an old lock.
	const float		   fraction	  = idMath::ClampFloat( 0, 1, ( gameLocal.time - lockStartJK3MP ) / 150.0f );
	const int		   from		  = fraction < 1 ? lockFromJK3MP : lockToJK3MP;
	const frameBlend_t pose		  = { 0, from, lockToJK3MP, 1.0f - fraction, fraction };
	const int		   channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
	for ( int channel : channels ) {
		if ( animator.CurrentAnim( channel )->AnimNum( ) == lockAnimJK3MP ) {
			animator.SetFrame( channel, lockAnimJK3MP, pose );
		}
	}
}

// Rank and return flag, launch timestamp, yaw and two world vectors. The
// replica extrapolates only the visual pose. All impacts remain server-side.
static_assert( jkx::flightBytesJK3MP <= MAX_EVENT_PARAM_SIZE );

void jkxNPC::SendJediFlightJK3MP( int client ) const {
	const jkx::saberFlight_t &flight = jediFlightJK3MP;
	byte					  buffer[ jkx::flightBytesJK3MP ];
	idBitMsg				  msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( jkx::HiltStateJK3MP( flight.rank, flight.returning, jediRetrieveAfter != 0 ) );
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
	if ( !jkx::ValidFlightEventJK3MP( state, bytes ) ) {
		return true;
	}
	jkx::saberFlight_t flight;
	flight.rank = state & 3;
	if ( flight.rank ) {
		flight.returning  = ( state & jkx::flightReturnJK3MP ) != 0;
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
	jediRetrieveAfter  = ( state & jkx::flightDownJK3MP ) ? -1 : 0;
	jediFlightSyncTime = time;
	spawnArgs.SetBool( "saberInFlight", flight.rank != 0 );
	spawnArgs.SetBool( "saberLeaving", flight.rank && !flight.returning && !jediRetrieveAfter );
	return true;
}
