#include "../../Game_local.h"
#include "Maglock.h"

static const idEventDef EV_MaglockLink( "<maglockLink>" );

CLASS_DECLARATION( idEntity, jkxMaglock )
EVENT( EV_MaglockLink, jkxMaglock::Event_Link )
END_CLASS

void jkxMaglock::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	fl.takedamage = false;
	PostEventMS( &EV_MaglockLink, 400 );
}

void jkxMaglock::Save( idSaveGame *savefile ) const {
	receiver.Save( savefile );
}

void jkxMaglock::Restore( idRestoreGame *savefile ) {
	receiver.Restore( savefile );
}

static idEntity *DoorReceiver( idDoor &door ) {
	const char *name = door.spawnArgs.GetString( "source_targetname" );
	if ( name[ 0 ] != '\0' ) {
		const char *keys[] = { "source_target", "source_target2" };
		for ( int i = 0; i < 2; ++i ) {
			for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent != NULL; ent = ent->spawnNode.Next( ) ) {
				if ( ent->IsType( idTrigger_Multi::Type ) && ent->spawnArgs.GetBool( "brush_trigger" ) &&
					 idStr::Icmp( ent->spawnArgs.GetString( keys[ i ] ), name ) == 0 ) {
					return ent;
				}
			}
		}
	}
	return &door;
}

void jkxMaglock::Event_Link( ) {
	const idVec3 origin	 = GetPhysics( )->GetOrigin( );
	const idVec3 forward = GetPhysics( )->GetAxis( )[ 0 ];
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, origin - 4.0f * forward, origin + 128.0f * forward,
						  MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE, this );
	idEntity *hit = gameLocal.GetTraceEntity( trace );
	if ( hit == NULL || !hit->IsType( idDoor::Type ) ) {
		PostEventMS( &EV_MaglockLink, 100 );
		return;
	}
	idDoor		   *leaf   = static_cast<idDoor *>( hit );
	idMover_Binary *master = leaf->GetMoveMaster( );
	idEntity	   *target =
		DoorReceiver( master && master->IsType( idDoor::Type ) ? *static_cast<idDoor *>( master ) : *leaf );
	receiver		= target;
	const int count = target->spawnArgs.GetInt( "lockCount" );
	target->spawnArgs.SetInt( "lockCount", count + 1 );
	if ( count == 0 ) {
		if ( target->IsType( idDoor::Type ) ) {
			static_cast<idDoor *>( target )->Lock( 1 );
		} else {
			target->spawnArgs.SetBool( "inactive", true );
		}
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
		const int count = target->spawnArgs.GetInt( "lockCount" ) - 1;
		target->spawnArgs.SetInt( "lockCount", count );
		if ( count == 0 ) {
			if ( target->IsType( idDoor::Type ) ) {
				static_cast<idDoor *>( target )->Lock( 0 );
			} else {
				target->spawnArgs.SetBool( "inactive", false );
			}
		}
	}
	receiver = NULL;
	StartSound( "snd_break", SND_CHANNEL_ANY, 0, false, NULL );
	Hide( );
	PostEventMS( &EV_Remove, 0 );
	const char *name = spawnArgs.GetString( "source_target" );
	if ( name[ 0 ] != '\0' ) {
		ActivateNamedTargets( name, GetName( ), attacker );
	}
}
