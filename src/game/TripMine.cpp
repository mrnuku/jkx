#include "Game_local.h"
#include "ai/AI.h"
#include "TripMine.h"

CLASS_DECLARATION( idEntity, idJKXTripMine )
EVENT( EV_PostSpawn, idJKXTripMine::Event_Mount )
EVENT( EV_Activate, idJKXTripMine::Event_Toggle )
END_CLASS

idJKXTripMine::idJKXTripMine( ) {
	beamStart.Zero( );
	mounted	  = false;
	armed	  = false;
	nextTrace = 0;
}

void idJKXTripMine::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	health			= 15;
	fl.neverDormant = true;
	fl.takedamage	= false;
	GetPhysics( )->SetContents( 0 );
	PostEventMS( &EV_PostSpawn, 0 );
}

void idJKXTripMine::Save( idSaveGame *savefile ) const {
	savefile->WriteVec3( beamStart );
	beam.Save( savefile );
	savefile->WriteBool( mounted );
	savefile->WriteBool( armed );
	savefile->WriteInt( nextTrace );
}

void idJKXTripMine::Restore( idRestoreGame *savefile ) {
	savefile->ReadVec3( beamStart );
	beam.Restore( savefile );
	savefile->ReadBool( mounted );
	savefile->ReadBool( armed );
	savefile->ReadInt( nextTrace );
}

void idJKXTripMine::Event_Mount( ) {
	const idVec3 origin	 = GetPhysics( )->GetOrigin( );
	const idVec3 forward = GetPhysics( )->GetAxis( )[ 0 ];
	trace_t		 mount;
	gameLocal.TracePoint( this, mount, origin, origin + forward * 128.0f, MASK_SOLID, this );
	if ( mount.fraction <= 0.0f || mount.fraction >= 1.0f || mount.c.normal.LengthSqr( ) < 0.5f ) {
		gameLocal.Warning( "JKX_TRIPMINE_INVALID_MOUNT on '%s' at %s", GetName( ), origin.ToString( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}

	const idVec3   normal	= mount.c.normal;
	const idVec3   position = mount.c.point;
	trace_t		   trace;
	const idBounds bounds = idBounds( vec3_origin ).Expand( 4.0f );
	gameLocal.TraceBounds( this, trace, position + normal * 32.0f, position, bounds, MASK_SOLID, this );
	beamStart = trace.endpos + normal * CM_CLIP_EPSILON;
	SetOrigin( position );
	SetAxis( normal.ToMat3( ) );
	GetPhysics( )->SetContents( CONTENTS_PROJECTILECLIP );
	fl.takedamage = true;
	mounted		  = true;
	SetArmed( spawnArgs.GetBool( "jkx_tripmine_start_on" ) );
}

void idJKXTripMine::Event_Toggle( idEntity *activator ) {
	if ( mounted ) {
		SetArmed( !armed );
	}
}

void idJKXTripMine::SetArmed( bool enabled ) {
	if ( armed == enabled ) {
		return;
	}
	armed = enabled;
	if ( !enabled ) {
		StopSound( SND_CHANNEL_AMBIENT, false );
		if ( beam.GetEntity( ) != NULL ) {
			beam.GetEntity( )->Hide( );
		}
		BecomeInactive( TH_THINK );
		return;
	}

	const char *shader = spawnArgs.GetString( "beamShader" );
	if ( beam.GetEntity( ) == NULL && shader[ 0 ] != '\0' ) {
		idDict args;
		args.Set( "classname", "jkx_tripmine_beam" );
		args.Set( "shader", shader );
		args.SetVector( "origin", beamStart );
		idEntity *entity = NULL;
		if ( gameLocal.SpawnEntityDef( args, &entity ) && entity != NULL && entity->IsType( idBeam::Type ) ) {
			idBeam *visual = static_cast<idBeam *>( entity );
			visual->Bind( this, false );
			beam = visual;
		}
	}
	StartSound( "snd_arm", SND_CHANNEL_ANY, 0, false, NULL );
	StartSound( "snd_hum", SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL );
	nextTrace = gameLocal.time;
	BecomeActive( TH_THINK );
}

void idJKXTripMine::Think( ) {
	if ( armed && gameLocal.time >= nextTrace ) {
		const idVec3   normal = GetPhysics( )->GetAxis( )[ 0 ];
		const idBounds bounds = idBounds( vec3_origin ).Expand( 4.0f );
		const idVec3   end	  = GetPhysics( )->GetOrigin( ) + normal * 2048.0f;
		trace_t		   trace;
		gameLocal.TraceBounds( this, trace, beamStart, end, bounds, MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP,
							   this );
		idEntity *hit = NULL;
		if ( trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < MAX_GENTITIES ) {
			hit = gameLocal.entities[ trace.c.entityNum ];
		}
		if ( trace.fraction <= 0.0f || ( hit != NULL && hit->IsType( idActor::Type ) ) ) {
			Detonate( false );
			return;
		}
		idBeam *visual = beam.GetEntity( );
		if ( visual != NULL ) {
			visual->SetBeamTarget( trace.endpos );
			visual->Show( );
		}
		nextTrace = gameLocal.time + 50;
	}
	Present( );
}

void idJKXTripMine::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	Detonate( attacker != NULL && attacker->IsType( idPlayer::Type ) );
}

void idJKXTripMine::Detonate( bool shotByPlayer ) {
	if ( !mounted ) {
		return;
	}
	mounted		  = false;
	fl.takedamage = false;
	SetArmed( false );
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->DisableClip( );
	const idMat3 axis		   = GetPhysics( )->GetAxis( );
	const idVec3 origin		   = GetPhysics( )->GetOrigin( );
	const idVec3 outwardOrigin = origin + axis[ 0 ] * ( 4.0f + CM_CLIP_EPSILON );
	// The world effect owns the flash and sound after this mine is removed.
	gameLocal.PlayEffect( spawnArgs, "fx_explode", outwardOrigin, axis );
	gameLocal.RadiusDamage( outwardOrigin, this, this, this, this,
							shotByPlayer ? "jkx_damage_tripmine_player_shot" : "jkx_damage_tripmine" );
	Hide( );
	PostEventMS( &EV_Remove, 50 );
	const char *target = spawnArgs.GetString( "jkx_source_target" );
	if ( target[ 0 ] != '\0' ) {
		ActivateJKXNamedTargets( target, GetName( ), this );
	}
}
