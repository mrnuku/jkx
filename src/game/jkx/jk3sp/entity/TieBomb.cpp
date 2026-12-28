// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../entity/ObjectMotion.h"
#include "../../entity/Push.h"
#include "../../sp/entity/ObjectImpact.h"
#include "TieBombPolicy.h"
#include "TieBomb.h"

static const idEventDef EV_RunTieBomb( "<runTieBomb>", "d" );
static const idEventDef EV_TieBombPulse( "<tieBombPulse>", "dd" );
static const idEventDef EV_StopTieBombTrail( "<stopTieBombTrail>" );

CLASS_DECLARATION( idEntity, jkxTieBomb )
EVENT( EV_RunTieBomb, jkxTieBomb::Event_RunObject )
EVENT( EV_TieBombPulse, jkxTieBomb::Event_TrailPulse )
EVENT( EV_StopTieBombTrail, jkxTieBomb::Event_StopTrail )
END_CLASS

jkxTieBomb::~jkxTieBomb( ) {
	SetPhysics( NULL );
}

void jkxTieBomb::Save( idSaveGame *savefile ) const {
	savefile->WriteStaticObject( body );
	carrier.Save( savefile );
	savefile->WriteVec3( trBase );
	savefile->WriteInt( trTime );
	savefile->WriteAngles( angles );
	savefile->WriteAngles( spin );
	savefile->WriteInt( spinTime );
	savefile->WriteBool( exploded );
}

void jkxTieBomb::Restore( idRestoreGame *savefile ) {
	savefile->ReadPhysicsObject( body, this );
	carrier.Restore( savefile );
	savefile->ReadVec3( trBase );
	savefile->ReadInt( trTime );
	savefile->ReadAngles( angles );
	savefile->ReadAngles( spin );
	savefile->ReadInt( spinTime );
	savefile->ReadBool( exploded );
	RestorePhysics( &body );
}

bool jkxTieBomb::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin.Zero( );
	axis = angles.ToMat3( );
	return true;
}

void jkxTieBomb::Launch( idEntity &ship, const idVec3 &base, const idVec3 &velocity ) {
	carrier	  = &ship;
	trBase	  = base;
	trTime	  = gameLocal.time;
	angles	  = ship.GetPhysics( )->GetAxis( ).ToAngles( );
	cinematic = ship.cinematic;
	// G_CreateObject sets currentOrigin before TieBomberThink offsets
	// trBase. The first sweep therefore starts at the carrier itself.
	body.SetSelf( this );
	body.SetClipBox( idBounds( idVec3( -4, -4, -4 ), idVec3( 4, 4, 4 ) ), 1.0f );
	body.SetOrigin( ship.GetPhysics( )->GetOrigin( ) );
	body.SetContents( 0 );
	body.SetClipMask( MASK_SOLID );
	body.SetLinearVelocity( velocity );
	SetPhysics( &body );
	// G_RunObject evaluates trBase at 100 ms intervals. The particle holds
	// the native clip and push-trigger velocity, without a second physics tick.
	BecomeInactive( TH_PHYSICS );
	UpdateVisuals( );
	// Raven's hidden Gonk supplied only a root to bind the falling effect.
	Event_TrailPulse( ship.spawnArgs.GetInt( "bombTrailDelay" ), trTime + jkx::TIE_BOMB_TRAIL_MS );
	const int deadline = jkx::TieBombTick( trTime );
	PostEventMS( &EV_RunTieBomb, deadline - trTime, deadline );
}

void jkxTieBomb::ThrowSP( const idVec3 &velocity ) {
	// Keep the pending G_RunObject tick, but apply the new delta only
	// from the point of the throw, never from the original carrier.
	trBase = body.GetOrigin( );
	trTime = gameLocal.time;
	body.SetLinearVelocity( velocity );
	BecomeInactive( TH_PHYSICS );
}

void jkxTieBomb::Event_TrailPulse( int interval, int stopTime ) {
	if ( exploded ) {
		return;
	}
	// Each 500 ms burst has its own pending births. The next burst can
	// overlap it. Pushes and throws rebase trTime, not this event's clock.
	PlayEffect( "fx_bomb_falling", body.GetOrigin( ), angles.ToMat3( ), false, vec3_origin, false, false );
	const int next = jkx::TieBombNextPulse( gameLocal.time, stopTime, interval );
	if ( next ) {
		PostEventMS( &EV_TieBombPulse, next, interval, stopTime );
	}
}

void jkxTieBomb::Event_StopTrail( ) {
	StopEffect( "fx_bomb_falling", true );
}

void jkxTieBomb::Event_RunObject( int deadline ) {
	if ( exploded ) {
		return;
	}
	const int			  next	  = jkx::TieBombTick( deadline );
	const idVec3		  start	  = body.GetOrigin( );
	const idVec3		  gravity = gameLocal.GetCurrentGravity( this );
	idExtrapolate<idVec3> path;
	path.Init( 0, 1000, trBase, body.GetLinearVelocity( ), gravity,
			   extrapolation_t( EXTRAPOLATION_ACCELLINEAR | EXTRAPOLATION_NOSTOP ) );
	const idVec3 end = path.GetCurrentValue( float( deadline - trTime ) );
	if ( spinTime ) {
		angles += spin * MS2SEC( deadline - spinTime );
		spinTime = deadline;
	}
	if ( start == end ) {
		PostEventMS( &EV_RunTieBomb, Max( 0, next - gameLocal.time ), next );
		return;
	}
	trace_t trace;
	gameLocal.TraceBounds( this, trace, start, end, body.GetBounds( ), MASK_SOLID,
						   carrier.GetEntity( ) ? carrier.GetEntity( ) : this );
	if ( trace.fraction > 0.0f ) {
		body.SetOrigin( trace.endpos );
	}
	if ( jkxPush::MoverTouchPushTriggers( *this, start ) ) {
		// trigger_push_touch overwrites trDelta and rebases the trajectory
		// before G_RunObject resolves this same sweep's contact.
		trBase = body.GetOrigin( );
		trTime = deadline;
	}
	BecomeInactive( TH_PHYSICS );
	UpdateVisuals( );
	if ( jkx::TieBombTouch( trace.fraction, exploded ) ) {
		// G_RunObject plays the generic impact only if the sweep advanced.
		// A start-solid bomb still reaches its own explosive touch callback.
		const int number = trace.c.entityNum;
		idEntity *other	 = number >= 0 && number < ENTITYNUM_NONE ? gameLocal.entities[ number ] : NULL;
		if ( jkx::ObjectImpactContact( trace.fraction, other && other->fl.takedamage ) ) {
			// A zero-mass G_CreateObject normally travels too slowly to
			// inflict impact damage. A push trigger can change that, and
			// the damage uses trDelta, not the gravity-advanced sweep speed.
			const idVec3 delta = body.GetLinearVelocity( );
			if ( body.GetOrigin( ) != start ) {
				jkx::ObjectImpact( *this, trace, delta );
			}
			if ( other ) {
				idEntityPtr<jkxTieBomb> self( this );
				jkx::DoObjectImpact( *this, *other, delta, false );
				if ( !self.GetEntity( ) ) {
					return;
				}
			}
		}
		TouchTieBomb( trace );
		return;
	}
	if ( jkx::ObjectDrift( -gravity.z, !spinTime ) ) {
		spin	 = jkx::ObjectSpin( gameLocal.random );
		spinTime = deadline;
	}
	if ( gravity == vec3_zero ) {
		body.SetLinearVelocity( body.GetLinearVelocity( ) * jkx::ObjectFriction( -gravity.z ) );
		BecomeInactive( TH_PHYSICS );
		trBase = body.GetOrigin( );
		trTime = deadline;
	}
	PostEventMS( &EV_RunTieBomb, Max( 0, next - gameLocal.time ), next );
}

void jkxTieBomb::TouchTieBomb( const trace_t &trace ) {
	// Mark terminal before radius damage can activate any further targets.
	exploded = true;
	// StopEffect drops the loop. Relative particles lose their root only
	// when G_FreeEntity removes the bomb on the following object tick.
	CancelEvents( &EV_TieBombPulse );
	PostEventMS( &EV_StopTieBombTrail, jkx::TieBombTick( 0 ) );
	PostEventMS( &EV_Remove, jkx::TieBombTick( 0 ) );
	if ( jkx::TieBombSettle( -gameLocal.GetCurrentGravity( this ).z, trace.c.normal.z ) ) {
		angles = jkx::PitchRollForSlope( trace.c.normal, angles );
	}
	const idVec3 origin = body.GetOrigin( );
	gameLocal.PlayEffect( spawnArgs, "fx_bomb_explode", origin, angles.ToMat3( ), false );
	// TouchTieBomb credits the object, not the ship that released it.
	gameLocal.ExplosionDamage( *this, this, this, spawnArgs.GetString( "def_splash" ), origin );
}

namespace jkx {
bool FlybyBomb( idEntity &owner, const idVec3 &origin, const idVec3 &velocity ) {
	if ( CampaignTitle( owner.GetGameTitle( ), gameLocal.isMultiplayer ) != GAME_JK3 ) {
		return false;
	}
	idDict args;
	args.Set( "title", GameTitleName( owner.GetGameTitle( ) ) );
	args.Set( "fx_bomb_falling", owner.spawnArgs.GetString( "fx_bomb_falling" ) );
	args.Set( "fx_bomb_explode", owner.spawnArgs.GetString( "fx_bomb_explode" ) );
	args.SetInt( "splashDamage", TIE_BOMB_DAMAGE );
	args.SetInt( "splashRadius", TIE_BOMB_RADIUS );
	idEntity *entity = gameLocal.SpawnEntityDef( "tie_bomb", &args );
	if ( !entity || !entity->IsType( jkxTieBomb::Type ) ) {
		if ( entity ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "JKX_FLYBY_BOMB: invalid tie_bomb binding" );
		return false;
	}
	static_cast<jkxTieBomb *>( entity )->Launch( owner, origin, velocity );
	return true;
}
} // namespace jkx
