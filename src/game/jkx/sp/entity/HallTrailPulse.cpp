// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "HallTrailPulse.h"

static const idEventDef EV_HallTrailTick( "<jkxHallTrailTick>", NULL );

CLASS_DECLARATION( idEntity, jkxHallTrailPulse )
EVENT( EV_HallTrailTick, jkxHallTrailPulse::Event_Tick )
END_CLASS

void jkxHallTrailPulse::Start( idEntity *source, const idVec3 &origin, const idVec3 &heading ) {
	// Raven's source is a travelling effect, not a conventional missile.
	// Its successive samples cause damage even without a missile impact.
	emitter = source;
	InheritGameTitle( source );
	start	  = origin;
	previous  = origin;
	direction = heading;
	startTime = gameLocal.time;
	SetOrigin( origin );
	if ( direction != vec3_origin ) {
		SetAxis( direction.ToMat3( ) );
	}
	StartSound( "snd_move", SND_CHANNEL_BODY, SSF_LOOPING, false, NULL );
	PostEventMS( &EV_HallTrailTick, nextSample );
}

void jkxHallTrailPulse::Save( idSaveGame *savefile ) const {
	emitter.Save( savefile );
	savefile->WriteVec3( start );
	savefile->WriteVec3( direction );
	savefile->WriteVec3( previous );
	savefile->WriteInt( startTime );
	savefile->WriteInt( nextSample );
}

void jkxHallTrailPulse::Restore( idRestoreGame *savefile ) {
	emitter.Restore( savefile );
	savefile->ReadVec3( start );
	savefile->ReadVec3( direction );
	savefile->ReadVec3( previous );
	savefile->ReadInt( startTime );
	savefile->ReadInt( nextSample );
	// The native event queue restores the pending sample with the same map clock.
}

void jkxHallTrailPulse::DamageAt( const idVec3 &position ) {
	// The pulse owns both blast credits. Only the shot trace ignores its source.
	gameLocal.ExplosionDamage( *this, this, this, "damage_post_hall_trail", position );
}

void jkxHallTrailPulse::Impact( const trace_t &hit ) {
	SetOrigin( hit.endpos );
	const bool noImpact = hit.c.material && ( hit.c.material->GetSurfaceFlags( ) & SURF_NOIMPACT );
	const int  damage	= spawnArgs.GetInt( "impact_damage" );
	const int  radius	= spawnArgs.GetInt( "impact_radius" );
	if ( jkx::TrailBlast( noImpact, damage, radius ) ) {
		spawnArgs.SetInt( "splashDamage", damage );
		spawnArgs.SetInt( "splashRadius", Max( 1, radius ) );
		idEntityPtr<jkxHallTrailPulse> self( this );
		DamageAt( hit.endpos );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	if ( *spawnArgs.GetString( "fx_trail_impact" ) ) {
		const idMat3 axis = hit.c.normal != vec3_origin ? hit.c.normal.ToMat3( ) : mat3_identity;
		gameLocal.PlayEffect( spawnArgs, "fx_trail_impact", hit.endpos, axis );
	}
	StopSound( SND_CHANNEL_BODY, false );
	StartSound( "snd_end", SND_CHANNEL_BODY, 0, false, NULL );
	PostEventMS( &EV_Remove, 0 );
}

void jkxHallTrailPulse::Event_Tick( ) {
	constexpr int traceMask = MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE | CONTENTS_PROJECTILECLIP;
	const int	  elapsed	= gameLocal.time - startTime;
	const int	  flags		= spawnArgs.GetInt( "spawnflags" );
	const idVec3  velocity	= direction * spawnArgs.GetFloat( "speed", "350" );
	for ( int catchup = 0; catchup < 16 && nextSample <= elapsed; ++catchup ) {
		const float seconds	 = MS2SEC( nextSample );
		idVec3		position = start + velocity * seconds;
		position.z -= jkx::TrailDrop( flags, -gameLocal.GetGravity( ).z, seconds );
		// Sweep between Q4 samples so thin walls cannot leak a blast.
		trace_t hit;
		gameLocal.TracePoint( this, hit, previous, position, traceMask, emitter.GetEntity( ) );
		if ( hit.fraction < 1.0f ) {
			Impact( hit );
			return;
		}
		if ( !gameLocal.GetWorldBounds( this ).ContainsPoint( position ) ) {
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		previous = position;
		SetOrigin( position );
		idEntityPtr<jkxHallTrailPulse> self( this );
		DamageAt( position );
		if ( !self.GetEntity( ) ) {
			return;
		}
		if ( *spawnArgs.GetString( "fx_trail_pulse" ) ) {
			// Leave each effect at its own sample after the emitter advances.
			gameLocal.PlayEffect( spawnArgs, "fx_trail_pulse", position, GetPhysics( )->GetAxis( ) );
		}
		nextSample += jkx::TRAIL_PULSE_INTERVAL;
	}
	PostEventMS( &EV_HallTrailTick, Max( 1, nextSample - elapsed ) );
}
