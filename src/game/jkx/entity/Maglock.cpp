#include "../../Game_local.h"
#include "Maglock.h"
#include "../sp/Door.h"

static const idEventDef EV_MaglockLink( "<maglockLink>" );

CLASS_DECLARATION( idEntity, jkxMaglock )
EVENT( EV_MaglockLink, jkxMaglock::Event_Link )
END_CLASS

void jkxMaglock::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	fl.takedamage = false;
	// Give the doors and their trigger volumes time to link after map startup.
	PostEventMS( &EV_MaglockLink, 400 );
}

void jkxMaglock::Save( idSaveGame *savefile ) const {
	receiver.Save( savefile );
}

void jkxMaglock::Restore( idRestoreGame *savefile ) {
	receiver.Restore( savefile );
}

void jkxMaglock::Event_Link( ) {
	const idVec3 origin	 = GetPhysics( )->GetOrigin( );
	const idVec3 forward = GetPhysics( )->GetAxis( )[ 0 ];
	if ( gameLocal.Contents( this, origin - 4.0f * forward, NULL, mat3_identity,
							 MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE, this ) ) {
		gameLocal.Warning( "misc_maglock '%s' starts in solid at %s", GetName( ), origin.ToString( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, origin - 4.0f * forward, origin + 128.0f * forward,
						  MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE, this );
	idEntity *hit = gameLocal.GetTraceEntity( trace );
	if ( hit == NULL || !hit->IsType( idDoor::Type ) ) {
		PostEventMS( &EV_MaglockLink, 100 );
		return;
	}
	idDoor		   *leaf   = static_cast<idDoor *>( hit );
	idDoor		   &door   = jkx::DoorMaster( *leaf );
	idEntity	   *target = jkx::DoorTrigger( door, false, false );
	if ( !target ) {
		target = &door;
	}
	receiver = target;
	// Q4 embeds the generated trigger in the master. Inactivating that volume
	// must not turn a scripted activation into a permanent door unlock.
	const bool embedded = target == &door && door.HasDoorTrigger( );
	spawnArgs.SetBool( "embedded_trigger", embedded );
	const char *key = embedded ? "triggerLockCount" : "lockCount";
	target->spawnArgs.SetInt( key, target->spawnArgs.GetInt( key ) + 1 );
	if ( !embedded ) {
		target->SetInactive( true );
	}
	SetOrigin( trace.endpos );
	SetAxis( trace.c.normal.ToAngles( ).ToMat3( ) );
	GetPhysics( )->SetContents( CONTENTS_CORPSE );
	health		  = 10;
	fl.takedamage = true;
}

void jkxMaglock::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						 float damageScale, int location ) {
	if ( damageDefName && idStr::Icmpn( damageDefName, "damage_saber_", 13 ) == 0 ) {
		idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	}
}

void jkxMaglock::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	fl.takedamage = false;
	GetPhysics( )->SetContents( 0 );
	idEntity *target = receiver.GetEntity( );
	if ( target != NULL ) {
		const bool	embedded = spawnArgs.GetBool( "embedded_trigger" );
		const char *key		 = embedded ? "triggerLockCount" : "lockCount";
		const int	count	 = target->spawnArgs.GetInt( key ) - 1;
		target->spawnArgs.SetInt( key, count );
		if ( count == 0 && !embedded ) {
			target->SetInactive( false );
		}
	}
	receiver = NULL;
	const char *name = spawnArgs.GetString( "source_target" );
	if ( name[ 0 ] != '\0' ) {
		idEntityPtr<idEntity> self( this );
		ActivateNamedTargets( name, GetName( ), attacker );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	StartSound( "snd_break", SND_CHANNEL_ANY, 0, false, NULL );
	if ( spawnArgs.GetString( "fx_break" )[ 0 ] ) {
		gameLocal.PlayEffect( spawnArgs, "fx_break", GetPhysics( )->GetOrigin( ), GetPhysics( )->GetAxis( ) );
	}
	Hide( );
	PostEventMS( &EV_Remove, 0 );
}
