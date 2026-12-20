#include "../../Game_local.h"
#include "Teleporter.h"
#include "TeleportPolicy.h"
#include "TargetPolicy.inl"
#include "WorldTarget.h"
#include "../sp/Spawn.h"

CLASS_DECLARATION( idEntity, jkxTeleporter )
EVENT( EV_Touch, jkxTeleporter::Event_Touch )
END_CLASS

void jkxTeleporter::Spawn( ) {
	Hide( );
	GetPhysics( )->SetContents( 0 );
	if ( gameLocal.isClient || GetGameTitle( ) == jkx::TITLE_UNSET ) {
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
