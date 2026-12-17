#include "../../Game_local.h"
#include "../../../framework/GameDirPolicy.h"
#include "../../Projectile.h"
#include "../../vehicle/VehicleStatic.h"
#include "HallTrailPulse.h"

static const idEventDef EV_HallTrailTick( "<jkxHallTrailTick>", NULL );


CLASS_DECLARATION( idEntity, jkxHallTrailPulse )
EVENT( EV_HallTrailTick, jkxHallTrailPulse::Event_Tick )
END_CLASS

void jkxHallTrailPulse::Start( idEntity *source, const idVec3 &origin, const idVec3 &heading ) {
	// Raven fx_explosion_trail_use sends a moving effect source down the path.
	// Its successive samples cause damage even without a missile impact.
	emitter	  = source;
	start	  = origin;
	previous  = origin;
	direction = heading;
	startTime = gameLocal.time;
	SetOrigin( origin );
	PostEventMS( &EV_HallTrailTick, nextSample );
}

bool jkxHallTrailPulse::BelongsTo( const idEntity *source ) const {
	return emitter.GetEntity( ) == source;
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
	constexpr float radius = 128.0f;
	idEntity	   *found[ MAX_GENTITIES ];
	const int		count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( position ).Expand( radius ), MASK_ALL, found, MAX_GENTITIES );
	idStaticList<idEntityPtr<idEntity>, MAX_GENTITIES> victims;
	for ( int i = 0; i < count; ++i ) {
		idEntity *victim = found[ i ];
		if ( victim != NULL && victim != this && victim->CanTakeDamage( ) &&
			 victim->GetPhysics( )->GetContents( ) != 0 ) {
			*victims.Alloc( ) = victim;
		}
	}
	idEntityPtr<jkxHallTrailPulse> self( this );
	for ( int i = 0; i < victims.Num( ); ++i ) {
		idEntity *victim = victims[ i ].GetEntity( );
		if ( victim == NULL ) {
			continue;
		}
		idVec3	  push;
		const int damage = gameLocal.RadiusDamagePoints( position, this, *victim, radius, 128, push );
		if ( damage > 0 ) {
			// The travelling pulse owns damage attribution. The map emitter only owns the travel trace.
			victim->Damage( gameLocal.world, this, push, "damage_post_hall_trail", float( damage ), INVALID_JOINT );
			if ( self.GetEntity( ) == NULL ) {
				return;
			}
		}
	}
}

void jkxHallTrailPulse::Event_Tick( ) {
	static const int interval	   = 50;
	static const int traceMask	   = MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE | CONTENTS_PROJECTILECLIP;
	static const int maxTravelTime = 51200;
	const int		 elapsed	   = gameLocal.time - startTime;
	for ( int catchup = 0; catchup < 16 && nextSample <= elapsed; ++catchup ) {
		if ( nextSample > maxTravelTime ) {
			gameLocal.Warning( "JKX hall trail escaped without a shot-mask collision" );
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		const idVec3 position = start + direction * ( float( nextSample ) * 0.35f );
		trace_t		 hit;
		gameLocal.TracePoint( this, hit, previous, position, traceMask, emitter.GetEntity( ) );
		if ( hit.fraction < 1.0f ) {
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		previous = position;
		SetOrigin( position );
		idEntityPtr<jkxHallTrailPulse> self( this );
		DamageAt( position );
		if ( self.GetEntity( ) == NULL ) {
			return;
		}
		if ( spawnArgs.GetString( "fx_trail_pulse" )[ 0 ] != '\0' ) {
			// Keep particles at this sample after the moving emitter reaches its next tick or hits a wall.
			gameLocal.PlayEffect( spawnArgs, "fx_trail_pulse", position, direction.ToMat3( ) );
		}
		nextSample += interval;
	}
	PostEventMS( &EV_HallTrailTick, Max( 1, nextSample - elapsed ) );
}
