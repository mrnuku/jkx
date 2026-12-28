// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../ai/AI.h"
#include "TripMine.h"
#include "../entity/Hazards.h"

CLASS_DECLARATION( idEntity, jkxTripMine )
EVENT( EV_PostSpawn, jkxTripMine::Event_Mount )
EVENT( EV_Activate, jkxTripMine::Event_Toggle )
END_CLASS

jkxTripMine::jkxTripMine( ) {
	beamStart.Zero( );
	mounted	  = false;
	armed	  = false;
	nextTrace = 0;
}

void jkxTripMine::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	health			= 15;
	fl.neverDormant = true;
	fl.takedamage	= false;
	GetPhysics( )->SetContents( 0 );
	PostEventMS( &EV_PostSpawn, 0 );
}

void jkxTripMine::Save( idSaveGame *savefile ) const {
	savefile->WriteVec3( beamStart );
	beam.Save( savefile );
	savefile->WriteBool( mounted );
	savefile->WriteBool( armed );
	savefile->WriteInt( nextTrace );
}

void jkxTripMine::Restore( idRestoreGame *savefile ) {
	savefile->ReadVec3( beamStart );
	beam.Restore( savefile );
	savefile->ReadBool( mounted );
	savefile->ReadBool( armed );
	savefile->ReadInt( nextTrace );
}

void jkxTripMine::Event_Mount( ) {
	const idVec3 origin	 = GetPhysics( )->GetOrigin( );
	const idVec3 forward = spawnArgs.FindKey( "tripmine_angles" )
							   ? spawnArgs.GetAngles( "tripmine_angles" ).ToForward( )
							   : GetPhysics( )->GetAxis( )[ 0 ];
	trace_t		 mount;
	const int	 mask = MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP;
	gameLocal.TracePoint( this, mount, origin, origin + forward * 128.0f, mask, this );
	if ( mount.fraction <= 0.0f || mount.fraction >= 1.0f || mount.c.normal.LengthSqr( ) < 0.5f ) {
		gameLocal.Warning( "JKX_TRIPMINE_INVALID_MOUNT on '%s' at %s", GetName( ), origin.ToString( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}

	const idVec3   normal	= mount.c.normal;
	const idVec3   position = mount.c.point;
	trace_t		   trace;
	const idBounds bounds = idBounds( vec3_origin ).Expand( 4.0f );
	gameLocal.TraceBounds( this, trace, position + normal * 32.0f, position, bounds, mask, this );
	beamStart = trace.endpos + normal * CM_CLIP_EPSILON;
	SetOrigin( position );
	SetAxis( normal.ToMat3( ) );
	GetPhysics( )->SetContents( CONTENTS_PROJECTILECLIP );
	fl.takedamage	 = true;
	mounted			 = true;
	const bool named = spawnArgs.GetString( "source_targetname" )[ 0 ] != '\0';
	const int  flags = spawnArgs.GetInt( "source_spawnflags" );
	SetArmed( spawnArgs.FindKey( "tripmine_start_on" ) ? spawnArgs.GetBool( "tripmine_start_on" )
													   : jkx::MapMineStarts( named, flags ) );
	// Academy applies its fully-off flag after the optional initial activation.
	if ( jkx::ConcealedTripMine( jkx::GameVariant( GetGameTitle( ), false ), named, flags ) ) {
		Hide( );
		GetPhysics( )->SetContents( 0 );
		fl.takedamage = false;
	}
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "JKX_MAP_MINE name=%s mounted=1 hidden=%d damageable=%d\n", GetName( ), IsHidden( ),
						  fl.takedamage );
	}
}

void jkxTripMine::Event_Toggle( idEntity *activator ) {
	if ( mounted && !IsUseInactive( ) && spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		SetArmed( !armed );
	}
}

void jkxTripMine::SetArmed( bool enabled ) {
	if ( armed == enabled ) {
		return;
	}
	armed = enabled;
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "JKX_MAP_MINE name=%s armed=%d time=%d\n", GetName( ), armed, gameLocal.time );
	}
	spawnArgs.SetBool( "tripmine_firing", false );
	if ( !enabled ) {
		StopSound( SND_CHANNEL_AMBIENT, false );
		if ( beam.GetEntity( ) != NULL ) {
			beam.GetEntity( )->Hide( );
		}
		BecomeInactive( TH_THINK );
		return;
	}

	if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		Show( );
		GetPhysics( )->SetContents( CONTENTS_PROJECTILECLIP );
		fl.takedamage = true;
	}
	// A map mine bypasses the weapon's placement delay but still waits one Raven frame for laserTrapThink.
	nextTrace = gameLocal.time + 100;
	BecomeActive( TH_THINK );
}

void jkxTripMine::BeginFiring( ) {
	spawnArgs.SetBool( "tripmine_firing", true );
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "JKX_MAP_MINE name=%s firing=1 hidden=%d damageable=%d time=%d\n", GetName( ), IsHidden( ),
						  fl.takedamage, gameLocal.time );
	}
	const char *shader = spawnArgs.GetString( "beamShader" );
	if ( beam.GetEntity( ) == NULL && shader[ 0 ] != '\0' ) {
		idDict args;
		args.Set( "classname", "tripmine_beam" );
		args.Set( "title", jkx::GameTitleName( GetGameTitle( ) ) );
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
}

void jkxTripMine::Think( ) {
	if ( armed && gameLocal.time >= nextTrace ) {
		if ( !spawnArgs.GetBool( "tripmine_firing" ) ) {
			BeginFiring( );
		}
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
		nextTrace = gameLocal.time + 100;
	}
	Present( );
}

void jkxTripMine::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	Detonate( attacker != NULL && attacker->IsType( idPlayer::Type ) );
}

void jkxTripMine::Detonate( bool shotByPlayer ) {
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
							shotByPlayer ? "damage_tripmine_player_shot" : "damage_tripmine" );
	Hide( );
	PostEventMS( &EV_Remove, 50 );
	const char *target = spawnArgs.GetString( "source_target" );
	if ( target[ 0 ] != '\0' ) {
		ActivateNamedTargets( target, GetName( ), this );
	}
}
