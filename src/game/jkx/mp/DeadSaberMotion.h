// Copyright (C) 2026 JKX
#pragma once

#include "DeadSaberPolicy.h"
#include "ObjectContact.h"
#include "../entity/ItemMotion.h"
#include "../entity/ObjectMotion.h"
#include "../../mp/match/MatchDeadline.h"

namespace jkx {
// Both unlit hilts use ET_MISSILE followed by G_RunObject. Academy's
// recoverable hilt is neverFree and keeps bouncing until recalled.
struct deadSaberMotion_t {
	idVec3	 origin = vec3_origin;
	idAngles angles = ang_zero;
	bool	 recoverable = false;

	const idVec3 &Velocity( ) const {
		return delta;
	}

	void Launch( bool academy, const idVec3 &position, const idVec3 &velocity, const idAngles &orientation );
	bool Run( idEntity &self );
	void ShiftTime( int deltaMsec );
	void Touch( );
	void Push( const idVec3 &caster, const idVec3 &forward );

private:
	enum class rotation_t {
		Gravity,
		Stationary,
		Linear
	};
	bool RunMissile( idEntity &self );
	bool Redirect( idEntity &other, const idVec3 &normal );
	bool RunObject( idEntity &self );
	idVec3 Position( int now ) const;
	idVec3 Rebound( const trace_t &hit, int hitTime, float factor ) const;
	void EvaluateAngles( int now );

	idBounds   bounds;
	idVec3	   base;
	idVec3	   delta;
	idAngles   angularBase;
	idAngles   spin;
	int		   trajectoryTime = 0;
	int		   angularTime	  = 0;
	int		   nextThink	  = 0;
	int		   expire		  = 0;
	int		   bounces		  = 0;
	rotation_t rotation		  = rotation_t::Gravity;
	bool	   stationary	  = false;
	bool	   outcast		  = false;
};

inline void deadSaberMotion_t::Launch( bool academy, const idVec3 &position, const idVec3 &velocity,
									   const idAngles &orientation ) {
	outcast			   = !academy;
	const float height = DeadSaberHalfHeightMP( academy );
	bounds			   = idBounds( idVec3( -3, -3, -height ), idVec3( 3, 3, height ) );
	base			   = position;
	delta			   = velocity;
	angularBase		   = orientation;
	for ( int i = 0; i < 3; ++i ) {
		spin[ i ] = 200 + gameLocal.random.RandomInt( 601 );
	}
	rotation	   = rotation_t::Gravity;
	stationary	   = false;
	trajectoryTime = gameLocal.time - DEAD_SABER_LEAD;
	angularTime	   = trajectoryTime;
	nextThink	   = gameLocal.time;
	expire		   = mpMatchAddMillisecondsClamped( gameLocal.time, DEAD_SABER_LIFETIME );
	bounces		   = DEAD_SABER_BOUNCES;
	// saberMoveBack( true ) briefly switches only translation to TR_LINEAR.
	// The first missile sweep evaluates gravity from the original base.
	origin = base + delta * MS2SEC( DEAD_SABER_LEAD );
	EvaluateAngles( gameLocal.time );
}

inline void deadSaberMotion_t::ShiftTime( int deltaMsec ) {
	// Backdating may put either origin before zero on the first frame.
	trajectoryTime = mpMatchAddMillisecondsClamped( trajectoryTime, deltaMsec );
	angularTime	   = mpMatchAddMillisecondsClamped( angularTime, deltaMsec );
	mpMatchShiftTimeOrigin( nextThink, deltaMsec );
	mpMatchShiftOptionalDeadline( expire, deltaMsec );
}

inline void deadSaberMotion_t::Touch( ) {
	// SaberBounceSound only changes the angular base. The actual sound
	// comes from G_BounceMissile, after the low-speed stop check.
	angularBase		  = angles;
	angularBase.pitch = 90;
}

inline void deadSaberMotion_t::EvaluateAngles( int now ) {
	angles = angularBase;
	if ( rotation != rotation_t::Stationary ) {
		const float elapsed = MS2SEC( now - angularTime );
		angles += spin * elapsed;
		if ( rotation == rotation_t::Gravity ) {
			angles.roll = angularBase.roll + ObjectTravelMP( spin.roll, elapsed );
		}
	}
}

inline idVec3 deadSaberMotion_t::Position( int now ) const {
	if ( stationary ) {
		return base;
	}
	const float elapsed = MS2SEC( now - trajectoryTime );
	idVec3		end		= base + delta * elapsed;
	end.z				= base.z + ObjectTravelMP( delta.z, elapsed );
	return end;
}

inline idVec3 deadSaberMotion_t::Rebound( const trace_t &hit, int hitTime, float factor ) const {
	idVec3 velocity = delta;
	if ( !stationary ) {
		velocity.z = GravityDelta( velocity.z, -objectGravityMP, MS2SEC( hitTime - trajectoryTime ) );
	}
	return BounceItem( velocity, hit.c.normal, factor );
}

inline bool deadSaberMotion_t::RunMissile( idEntity &self ) {
	const int	 now = gameLocal.time;
	const idVec3 end = Position( now );
	trace_t		 hit;
	if ( !gameLocal.TraceBounds( &self, hit, origin, origin, bounds, recoverable ? MASK_SOLID : MASK_PLAYERSOLID,
								 &self ) &&
		 !gameLocal.TraceBounds( &self, hit, origin, end, bounds, recoverable ? MASK_SOLID : MASK_PLAYERSOLID,
								 &self ) ) {
		origin = end;
		return false;
	}
	origin			= hit.endpos;
	const int flags = hit.c.material ? hit.c.material->GetSurfaceFlags( ) : 0;
	idEntity *other = gameLocal.GetTraceEntity( hit );
	if ( flags & SURF_NOIMPACT ) {
		return !recoverable;
	}
	const bool damageable = other && other->fl.takedamage;
	if ( !recoverable && !DeadSaberReboundsMP( bounces, damageable, ( flags & SURF_BOUNCE ) != 0 ) ) {
		if ( !damageable || !Redirect( *other, hit.c.normal ) ) {
			return true;
		}
		base		   = origin;
		trajectoryTime = now;
		return false;
	}
	const int hitTime = gameLocal.previousTime + int( ( now - gameLocal.previousTime ) * hit.fraction );
	delta			  = Rebound( hit, hitTime, 0.65f );
	if ( hit.c.normal.z > 0.2f && delta.Length( ) < 40.0f ) {
		base = origin;
		delta.Zero( );
		stationary = true;
		return false;
	}
	self.GetPhysics( )->SetOrigin( origin );
	self.StartSound( "snd_bounce", SND_CHANNEL_BODY, 0, true, NULL );
	origin += hit.c.normal;
	base		   = origin;
	trajectoryTime = now;
	--bounces;
	return false;
}

inline bool deadSaberMotion_t::RunObject( idEntity &self ) {
	const int	now		= gameLocal.time;
	const float gravity = -gameLocal.GetGravity( ).z;
	if ( stationary ) {
		stationary	   = false;
		base		   = origin;
		trajectoryTime = gameLocal.previousTime;
		delta.z += ObjectLift( gravity, true );
	}
	const idVec3 end = Position( now );
	if ( origin == end ) {
		return false;
	}
	trace_t hit;
	if ( !gameLocal.TraceBounds( &self, hit, origin, origin, bounds, recoverable ? MASK_SOLID : MASK_PLAYERSOLID,
								 &self ) &&
		 !gameLocal.TraceBounds( &self, hit, origin, end, bounds, recoverable ? MASK_SOLID : MASK_PLAYERSOLID,
								 &self ) ) {
		origin = end;
		if ( ObjectDrift( gravity, rotation == rotation_t::Stationary ) ) {
			angularBase = angles;
			rotation	= rotation_t::Linear;
			spin		= ObjectSpin( gameLocal.random );
			angularTime = now;
		}
		if ( !gravity ) {
			delta *= ObjectFriction( gravity );
			base		   = origin;
			trajectoryTime = now;
		}
		return false;
	}
	origin = hit.endpos;
	// Academy explicitly excludes WP_SABER from DoImpact on this pass.
	idEntity *other = gameLocal.GetTraceEntity( hit );
	if ( outcast && other && other != gameLocal.world && ( hit.fraction > 0.0f || other->fl.takedamage ) ) {
		self.GetPhysics( )->SetOrigin( origin );
		idEntityPtr<idEntity> alive( &self );
		ObjectContactMP( self, *other, delta, gravity );
		if ( !alive.GetEntity( ) || self.IsHidden( ) ) {
			return true;
		}
	}
	base = origin;
	if ( ObjectStopsMP( gravity, hit.fraction, hit.c.normal.z ) ) {
		rotation   = rotation_t::Stationary;
		angles	   = PitchRollForSlope( hit.c.normal, angles );
		stationary = true;
		delta.Zero( );
	} else if ( hit.fraction <= 0.0f ) {
		delta.Zero( );
		trajectoryTime = now;
	} else {
		const int hitTime = gameLocal.previousTime + int( ( now - gameLocal.previousTime ) * hit.fraction );
		delta			  = Rebound( hit, hitTime, 0.5f );
		trajectoryTime	  = hitTime;
		if ( gravity < 0 && hit.c.normal.z < -0.7f && delta.z > -40.0f ) {
			rotation	   = rotation_t::Stationary;
			trajectoryTime = now;
		}
	}
	Touch( );
	return false;
}

inline bool deadSaberMotion_t::Run( idEntity &self ) {
	if ( RunMissile( self ) ) {
		return true;
	}
	EvaluateAngles( gameLocal.time );
	if ( gameLocal.time < nextThink ) {
		return false;
	}
	// DeadSaberThink follows the missile pass. Only the residual object
	// sweep runs on FRAMETIME, and a live missile has usually reached end.
	if ( !recoverable && DeadSaberExpiredMP( gameLocal.time, expire ) ) {
		return true;
	}
	nextThink = mpMatchAddMillisecondsClamped( gameLocal.time, recoverable ? 0 : 100 );
	return RunObject( self );
}
}
