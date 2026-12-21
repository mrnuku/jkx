#pragma once

#include "LimbTrajectory.h"
#include "../entity/LimbMotion.h"
#include "../entity/ItemMotion.h"
#include "../entity/ObjectMotion.h"

namespace jkx {
// G2_MODEL_PART uses an axis-aligned sweep independent of the frozen
// render pose. Its missile and object passes share one trajectory.
struct limbFlight_t {
	void LaunchJK2( const idVec3 &point, const idVec3 &velocity, float yaw, bool head, bool waist, idRandom &random,
					int deadline );
	void RunObjectJK2( idClip &clip );
	void RestJK2( const idMat3 &axis );

	idBounds bounds;
	idVec3	 worldOrigin;
	idVec3	 worldVelocity;
	idMat3	 worldAxis;
	idVec3	 trajectoryBase;
	idVec3	 lastPosition;
	idAngles launchAngles;
	idAngles spin;
	int		 impactEntity	= ENTITYNUM_NONE;
	int		 trajectoryTime = 0;
	int		 nextStep		= 0;
	int		 bounces		= 0;
	int		 expire			= 0;
	int		 launchTime		= 0;
	bool	 settled		= false;
};

inline void limbFlight_t::LaunchJK2( const idVec3 &point, const idVec3 &velocity, float yaw, bool head, bool waist,
									 idRandom &random, int deadline ) {
	bounds		   = idBounds( idVec3( -3, -3, -3 ), idVec3( 3, 3, 3 ) );
	worldOrigin	   = point;
	lastPosition   = point;
	worldVelocity  = velocity;
	launchTime	   = gameLocal.time;
	nextStep	   = launchTime + LIMB_THINK_MSEC;
	expire		   = deadline;
	settled		   = false;
	trajectoryBase = point;
	trajectoryTime = launchTime;
	bounces		   = head ? 2 : 1;
	launchAngles   = idAngles( 0, yaw, 90 );
	spin.pitch	   = random.RandomInt( 601 ) - 300;
	spin.roll	   = random.RandomInt( 601 ) - 300;
	spin.yaw	   = random.RandomInt( 601 ) - 300;
	if ( waist ) {
		spin.pitch = random.RandomInt( 121 ) - 60;
		spin.roll  = random.RandomInt( 121 ) - 60;
		spin.yaw   = random.RandomInt( 121 ) - 60;
	}
	worldAxis = launchAngles.ToMat3( );
}

inline void limbFlight_t::RestJK2( const idMat3 &axis ) {
	settled = true;
	worldVelocity.Zero( );
	worldAxis = axis;
	expire	  = LimbRestDeadlineJK2MP( nextStep, expire );
}

inline void limbFlight_t::RunObjectJK2( idClip &clip ) {
	impactEntity		   = ENTITYNUM_NONE;
	const int	   now	   = gameLocal.time;
	const float	   seconds = MS2SEC( now - trajectoryTime );
	const idAngles angles  = launchAngles + spin * MS2SEC( now - launchTime );
	worldAxis			   = angles.ToMat3( );
	worldOrigin			   = trajectoryBase + worldVelocity * seconds;
	worldOrigin.z		   = trajectoryBase.z + jkx::ObjectTravelMP( worldVelocity.z, seconds );
	if ( now < nextStep ) {
		return;
	}
	nextStep = now + jkx::LIMB_THINK_MSEC;

	// LimbThink runs the missile pass before the object pass. A clean
	// flight or a rebound leaves no residual motion for G_RunObject.
	trace_t hit;
	if ( clip.TraceBounds( hit, lastPosition, lastPosition, bounds, MASK_SOLID, NULL ) ||
		 clip.TraceBounds( hit, lastPosition, worldOrigin, bounds, MASK_SOLID, NULL ) ) {
		worldOrigin = hit.endpos;
	}
	lastPosition = worldOrigin;
	if ( !bounces ) {
		trace_t		 ground;
		const idVec3 end = worldOrigin - idVec3( 0, 0, 1 );
		if ( !clip.TraceBounds( ground, worldOrigin, worldOrigin, bounds, MASK_SOLID, NULL ) &&
			 clip.TraceBounds( ground, worldOrigin, end, bounds, MASK_SOLID, NULL ) &&
			 ground.c.entityNum == ENTITYNUM_WORLD ) {
			worldOrigin = ground.endpos;
			RestJK2( idAngles( 0, launchAngles.yaw, 0 ).ToMat3( ) );
			return;
		}
	}
	if ( hit.fraction == 1.0f ) {
		return;
	}
	const int		frame = now - gameLocal.previousTime;
	const idEntity *other =
		hit.c.entityNum >= 0 && hit.c.entityNum < ENTITYNUM_NONE ? gameLocal.entities[ hit.c.entityNum ] : NULL;
	const bool forceField = hit.c.material && ( hit.c.material->GetSurfaceFlags( ) & SURF_BOUNCE ) != 0;
	if ( jkx::LimbReboundsJK2MP( bounces, other && other->fl.takedamage, forceField ) ) {
		const int hitTime	 = gameLocal.previousTime + int( frame * hit.fraction );
		idVec3	  velocity	 = worldVelocity;
		velocity.z			 = jkx::LimbSpeedJK2MP( velocity.z, MS2SEC( hitTime - trajectoryTime ) );
		const idVec3 rebound = jkx::BounceItem( velocity, hit.c.normal, 0.65f );
		if ( !jkx::LimbStopsJK2MP( hit.c.normal.z, rebound.LengthSqr( ) ) ) {
			--bounces;
			worldOrigin += hit.c.normal;
			lastPosition   = worldOrigin;
			trajectoryBase = worldOrigin;
			trajectoryTime = now;
			worldVelocity  = rebound;
			return;
		}
	} else {
		// G_MissileImpact snaps the final point. The low-speed stop
		// inside G_BounceMissile bypasses this rounding.
		for ( int i = 0; i < 3; ++i ) {
			worldOrigin[ i ] = jkx::LimbSnapJK2MP( worldOrigin[ i ], trajectoryBase[ i ] );
		}
	}

	// G_SetOrigin cleared the old trajectory. G_RunObject restarts
	// gravity at the previous frame, so the support normal must come
	// from a second sweep, not the wall that spent the last bounce.
	const float gravity = -gameLocal.GetGravity( ).z;
	const float lift	= jkx::ObjectLift( gravity, true );
	const float elapsed = MS2SEC( frame );
	trajectoryBase		= worldOrigin;
	trajectoryTime		= gameLocal.previousTime;
	worldVelocity.Set( 0, 0, lift );
	idVec3 end = worldOrigin;
	end.z += jkx::ObjectTravelMP( lift, elapsed );
	if ( end != worldOrigin ) {
		trace_t support;
		if ( clip.TraceBounds( support, worldOrigin, worldOrigin, bounds, MASK_SOLID, NULL ) ||
			 clip.TraceBounds( support, worldOrigin, end, bounds, MASK_SOLID, NULL ) ) {
			worldOrigin = support.endpos;
			const int		number = support.c.entityNum;
			const idEntity *target = number >= 0 && number < ENTITYNUM_WORLD ? gameLocal.entities[ number ] : NULL;
			if ( target && LimbImpactJK2MP( support.fraction, target->fl.takedamage ) ) {
				impactEntity = number;
			}
			if ( jkx::LimbSlopeJK2MP( support.c.normal.z, -gravity ) ) {
				RestJK2( jkx::PitchRollForSlope( support.c.normal, angles ).ToMat3( ) );
				return;
			}
			trajectoryBase = worldOrigin;
			trajectoryTime = now;
			worldVelocity.Zero( );
			if ( support.fraction > 0.0f ) {
				const int hitElapsed = int( frame * support.fraction );
				trajectoryTime		 = gameLocal.previousTime + hitElapsed;
				const idVec3 velocity( 0, 0, jkx::LimbSpeedJK2MP( lift, MS2SEC( hitElapsed ) ) );
				worldVelocity = jkx::BounceItem( velocity, support.c.normal, 0.5f );
			}
		} else {
			worldOrigin = end;
			if ( !gravity ) {
				worldVelocity *= jkx::ObjectFriction( gravity );
				trajectoryBase = worldOrigin;
				trajectoryTime = now;
			}
		}
	}
	lastPosition = worldOrigin;
}
}
