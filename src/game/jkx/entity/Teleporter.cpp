// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "Teleporter.h"
#include "TeleportPolicy.h"
#include "TargetPolicy.inl"
#include "WorldTarget.h"
#include "../mp/TeleportEmitter.h"
#include "../mp/PredictTrigger.h"
#include "../sp/Spawn.h"

CLASS_DECLARATION( idEntity, jkxTeleporter )
EVENT( EV_Touch, jkxTeleporter::Event_Touch )
END_CLASS

static bool TeleportBeam( idPlayer &viewer, const idVec3 &start, const char *key ) {
	const char	 *name	 = gameLocal.world->spawnArgs.GetString( key );
	const idDecl *effect = *name ? declManager->FindType( DECL_EFFECT, name, false ) : NULL;
	if ( !effect ) {
		return false;
	}
	// Each line in mp/spawn.efx has its own ORG2_FROM_TRACE. In particular
	// the lower shell may start inside the floor and still trace out of it.
	const idVec3 up( 0, 0, 1 );
	trace_t		 trace;
	gameLocal.TracePoint( &viewer, trace, start, start + up * 16384.0f, MASK_SOLID, NULL );
	return gameLocal.PlayEffect( effect, start, up.ToMat3( ), false, trace.endpos, false ) != NULL;
}

static void PresentPulse( idPlayer &viewer, bool arriving, const idVec3 &origin, const idEntity *source ) {
	const char *name = gameLocal.world->spawnArgs.GetString( arriving ? "snd_teleport_in" : "snd_teleport_out" );
	if ( !*name && jkxTeleporter::MapTransfer( source ) ) {
		name = source->spawnArgs.GetString( arriving ? "snd_telein" : "snd_teleout" );
	}
	const idSoundShader *sound = *name ? declManager->FindSound( name, false ) : NULL;
	idSoundWorld		*world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	if ( sound && world ) {
		// A temporary event remains at the departure point as the actor moves.
		idSoundEmitter			*emitter   = world->AllocSoundEmitter( );
		const soundShaderParms_t overrides = { };
		emitter->UpdateEmitter( origin, 0, &overrides );
		emitter->StartSound( sound, SND_CHANNEL_ANY );
		emitter->Free( false );
	}
	const idBounds bounds( idVec3( -15, -15, -16 ), idVec3( 15, 15, 40 ) );
	trace_t		   trace;
	gameLocal.TraceBounds( &viewer, trace, origin, origin - idVec3( 0, 0, 4096 ), bounds, MASK_SOLID, NULL );
	bool beam  = false;
	bool shell = false;
	if ( trace.fraction != 1.0f ) {
		beam  = TeleportBeam( viewer, trace.endpos, arriving ? "fx_teleport_in" : "fx_teleport_out" );
		shell = TeleportBeam( viewer, trace.endpos - idVec3( 0, 0, 20 ), "fx_teleport_shell" );
		jkx::SpawnBeamEmitter( viewer, trace.endpos );
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_TELEPORT side=client in=%d instance=%d origin=%s sound=%d beam=%d shell=%d\n",
						  int( arriving ), viewer.GetInstance( ), origin.ToString( 0 ), int( sound && world ),
						  int( beam ), int( shell ) );
	}
}

void jkxTeleporter::SendPulse( idPlayer &actor, bool arriving, const idVec3 &feet, idEntity *source ) {
	if ( !gameLocal.world || actor.GetGameTitle( ) == jkx::TITLE_UNSET || actor.entityNumber < 0 ||
		 actor.entityNumber >= MAX_CLIENTS ||
		 !jkx::TeleportPulseMP( gameLocal.isServer, gameLocal.isMultiplayer,
								gameLocal.mpGame.IsInGame( actor.entityNumber ), actor.spectating ) ) {
		return;
	}
	idVec3 origin = feet;
	origin.z	  = jkx::TeleportEventHeight( feet.z, arriving && source );
	origin.SnapInt( );
	const int area = gameLocal.pvs.GetPVSArea( origin );
	if ( area < 0 ) {
		return;
	}
	// Deliver via the permanent world entity. The departing player's slot
	// can already have been deleted by the time the pulse is processed.
	idBitMsg msg;
	byte	 buffer[ 24 ];
	msg.Init( buffer, sizeof( buffer ) );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( gameLocal.world ), 32 );
	msg.WriteByte( idWorldspawn::EVENT_TELEPORT_PULSE );
	msg.WriteByte( actor.GetInstance( ) );
	msg.WriteByte( int( arriving ) );
	msg.WriteLong( source ? gameLocal.GetSpawnId( source ) : 0 );
	msg.WriteFloat( origin.x );
	msg.WriteFloat( origin.y );
	msg.WriteFloat( origin.z );
	gameLocal.SendUnreliableMessagePVS( msg, &actor, area );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_TELEPORT side=server in=%d instance=%d origin=%s\n", int( arriving ),
						  actor.GetInstance( ), origin.ToString( 0 ) );
	}

	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && local->GetInstance( ) == actor.GetInstance( ) ) {
		const pvsHandle_t pvs	  = gameLocal.GetClientPVS( local, PVS_NORMAL );
		const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, area );
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( visible ) {
			PresentPulse( *local, arriving, origin, source );
		}
	}
}

void jkxTeleporter::ReceivePulse( const idBitMsg &msg ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !gameLocal.isClient || !gameLocal.world || !local || local->GetGameTitle( ) == jkx::TITLE_UNSET ||
		 msg.GetRemainingReadBits( ) != 144 || !gameLocal.GetNumInstances( ) || !gameLocal.GetInstance( 0 ) ) {
		return;
	}
	const int instance = msg.ReadByte( );
	if ( instance != gameLocal.GetInstance( 0 )->GetSpawnInstanceID( ) || instance != local->GetInstance( ) ) {
		return;
	}
	const int			  arriving = msg.ReadByte( );
	idEntityPtr<idEntity> source;
	source.SetSpawnId( msg.ReadLong( ) );
	idVec3 origin;
	origin.x = msg.ReadFloat( );
	origin.y = msg.ReadFloat( );
	origin.z = msg.ReadFloat( );
	if ( arriving == 0 || arriving == 1 ) {
		PresentPulse( *local, arriving != 0, origin, source.GetEntity( ) );
	}
}

void jkxTeleporter::Spawn( ) {
	Hide( );
	GetPhysics( )->SetContents( 0 );
	if ( GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	if ( gameLocal.isClient ) {
		if ( gameLocal.isMultiplayer && spawnArgs.GetBool( "brush_trigger" ) &&
			 jkx::PredictTeleportBrushMP( spawnArgs.GetInt( "spawnflags" ) ) ) {
			GetPhysics( )->SetContents( CONTENTS_TRIGGER );
		}
		return;
	}
	if ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( spawnArgs.GetInt( "spawnflags" ) & 128 ) {
		SetInactive( true );
	}
	GetPhysics( )->SetContents( CONTENTS_TRIGGER );
}

bool jkxTeleporter::MapTransfer( const idEntity *source ) {
	// NAV::TeleportTo calls TeleportPlayer at the authored point. Snapping
	// down to the floor here would lose the height of an airborne waypoint.
	if ( source && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP &&
		 !idStr::Icmp( source->GetEntityDefName( ), "info_map_marker" ) ) {
		return true;
	}
	return source && ( source->IsType( jkxTeleporter::Type ) || source->IsType( jkxWorldTarget::Type ) );
}

void jkxTeleporter::Use( idEntity &source, idEntity *activator ) {
	if ( !activator || !activator->IsType( idActor::Type ) ) {
		return;
	}
	idEntity *dest = jkx::PickTarget( source, source.spawnArgs.GetString( "source_target" ) );
	if ( dest ) {
		TeleportPlayer( source, *static_cast<idActor *>( activator ), *dest, false );
	}
}

void jkxTeleporter::Event_Touch( idEntity *other, trace_t *trace ) {
	if ( gameLocal.isClient || !other || IsUseInactive( ) ) {
		return;
	}
	// Both SP games pick before rejecting dead actors and excluded NPCs.
	const char *target = spawnArgs.GetString( "source_target" );
	idEntity   *dest   = gameLocal.isMultiplayer ? NULL : jkx::PickTarget( *this, target );
	if ( !other->IsType( idActor::Type ) ) {
		return;
	}
	const bool player	 = other->IsType( idPlayer::Type );
	const bool spectator = player && static_cast<idPlayer *>( other )->spectating;
	if ( !jkx::TouchTeleport( gameLocal.isMultiplayer, spawnArgs.GetInt( "spawnflags" ), other->health <= 0, !player,
							  spectator ) ) {
		return;
	}
	if ( gameLocal.isMultiplayer ) {
		dest = jkx::PickTarget( *this, target );
	}
	if ( dest ) {
		TeleportPlayer( *this, *static_cast<idActor *>( other ), *dest, true );
	}
}

void jkxTeleporter::TeleportPlayer( idEntity &source, idActor &actor, const idEntity &dest, bool touch ) {
	idVec3 origin = dest.GetPhysics( )->GetOrigin( );
	origin.z -= 24.0f;
	if ( touch && !gameLocal.isMultiplayer && idStr::Icmp( actor.spawnArgs.GetString( "npc_team" ), "team_free" ) &&
		 jkx::SpotWouldTelefrag2( actor, origin, actor.GetPhysics( )->GetContents( ) ) ) {
		return;
	}
	origin.z = jkx::TeleportFeet( dest.GetPhysics( )->GetOrigin( ).z );
	idAngles angles;
	if ( !dest.spawnArgs.GetAngles( "source_angles", "0 0 0", angles ) ) {
		angles = dest.GetPhysics( )->GetAxis( ).ToAngles( );
	}
	if ( actor.IsType( idPlayer::Type ) ) {
		actor.Teleport( origin, angles, &source );
	} else {
		// Native AI keeps ideal yaw separately from its rendered view axis.
		actor.ProcessEvent( &EV_SetAngles, idVec3( angles.pitch, angles.yaw, angles.roll ) );
		actor.Teleport( origin - idVec3( 0, 0, CM_CLIP_EPSILON ), angles, NULL );
	}
}
