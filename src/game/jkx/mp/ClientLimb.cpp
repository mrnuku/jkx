#include "../../Game_local.h"
#include "ClientLimb.h"
#include "LimbTrajectory.h"
#include "../entity/ItemMotion.h"
#include "../entity/ObjectMotion.h"

CLASS_DECLARATION( rvClientModel, jkxClientLimb )
END_CLASS

jkxClientLimb::~jkxClientLimb( ) {
	FreeEntityDef( );
}

bool jkxClientLimb::Launch( idActor &actor, idRenderModel &model, int mask, jointHandle_t pivot, const idVec3 &point,
							const idVec3 &velocity, bool waist ) {
	idAnimator &animator = *actor.GetAnimator( );
	idVec3		center;
	idMat3		axis;
	if ( !animator.GetJointTransform( pivot, gameLocal.time, center, axis ) ) {
		return false;
	}
	pose.SetNum( animator.NumJoints( ) );
	for ( int i = 0; i < pose.Num( ); ++i ) {
		idVec3 offset;
		if ( !animator.GetJointTransform( static_cast<jointHandle_t>( i ), gameLocal.time, offset, axis ) ) {
			return false;
		}
		pose[ i ].SetRotation( axis );
		pose[ i ].SetTranslation( offset - center );
	}
	const renderEntity_t &owner		 = *actor.GetRenderEntity( );
	renderEntity.hModel				 = &model;
	renderEntity.suppressSurfaceMask = mask;
	renderEntity.customSkin			 = owner.customSkin;
	for ( int i = 0; i < 4; ++i ) {
		renderEntity.shaderParms[ i ] = owner.shaderParms[ i ];
	}
	renderEntity.numJoints = pose.Num( );
	renderEntity.joints	   = pose.Ptr( );
	if ( !animator.GetPresentationBounds( &model, renderEntity.joints, renderEntity.bounds ) ) {
		renderEntity.bounds = owner.bounds.Translate( -center );
	}

	academy				  = actor.GetGameTitle( ) == jkx::GAME_JK3;
	const bool	   head	  = pivot == animator.GetJointHandle( "cranium" );
	const float	   extent = academy ? 6.0f : 3.0f;
	bounds				  = idBounds( idVec3( -extent, -extent, -3 ), idVec3( extent, extent, extent ) );
	arena				  = actor.GetInstance( );
	lastPosition		  = point;
	worldOrigin = point;
	worldAxis	= owner.axis;
	idRandom  random( gameLocal.time ^ entityNumber );
	const int lifetime = academy ? 8000 : 4000;
	expire			   = gameLocal.time + lifetime + random.RandomInt( lifetime + 1 );
	PostEventMS( &EV_Remove, expire - gameLocal.time );
	launchTime	  = gameLocal.time;
	nextStep	  = launchTime + jkx::LIMB_THINK_MSEC;
	worldVelocity = velocity;
	if ( academy ) {
		part	 = jkx::LimbPhysicsJK3MP( head, waist );
	} else {
		trajectoryBase = point;
		trajectoryTime = launchTime;
		bounces		 = head ? 2 : 1;
		launchAngles = idAngles( 0, owner.axis[ 0 ].ToYaw( ), 90 );
		spin.pitch	 = random.RandomInt( 601 ) - 300;
		spin.roll	 = random.RandomInt( 601 ) - 300;
		spin.yaw	 = random.RandomInt( 601 ) - 300;
		if ( waist ) {
			spin.pitch = random.RandomInt( 121 ) - 60;
			spin.roll  = random.RandomInt( 121 ) - 60;
			spin.yaw   = random.RandomInt( 121 ) - 60;
		}
		worldAxis = launchAngles.ToMat3( );
	}
	Present( );
	return true;
}

void jkxClientLimb::RestJK2( const idMat3 &axis ) {
	settled = true;
	worldVelocity.Zero( );
	worldAxis		   = axis;
	const int deadline = jkx::LimbRestDeadlineJK2MP( nextStep, expire );
	if ( deadline < expire ) {
		PostEventMS( &EV_Remove, deadline - gameLocal.time );
	}
}

void jkxClientLimb::RunObjectJK2( idClip &clip ) {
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

void jkxClientLimb::RunExPhysJK3( idClip &clip ) {
	if ( gameLocal.time < nextStep ) {
		return;
	}
	nextStep = gameLocal.time + jkx::EX_PHYS_STEP_MSEC;
	trace_t	   support;
	const bool embedded = clip.TraceBounds( support, lastPosition, lastPosition, bounds, MASK_SOLID, NULL );
	const bool grounded = embedded || clip.TraceBounds( support, lastPosition, lastPosition - idVec3( 0, 0, 0.1f ),
														bounds, MASK_SOLID, NULL );
	gravityPull			= jkx::GravityJK3MP( gravityPull, grounded );
	worldVelocity.z -= gravityPull;
	if ( worldVelocity == vec3_origin ) {
		return;
	}
	const idVec3 end = lastPosition + worldVelocity * 0.1f;
	worldVelocity *= 1.0f - part.mass;
	if ( grounded && worldVelocity.LengthSqr( ) < 1.0f ) {
		worldVelocity.Zero( );
		return;
	}
	if ( embedded ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	trace_t hit;
	if ( clip.TraceBounds( hit, lastPosition, end, bounds, MASK_SOLID, NULL ) ) {
		jkx::ImpactJK3MP( part, hit.c.normal, worldVelocity, gravityPull );
	}
	lastPosition = hit.endpos;
}

void jkxClientLimb::Think( ) {
	// Native client sweeps leave no linked hull or impulses on server
	// entities. Both LimbTouch callbacks are empty, and Outcast push
	// triggers reject a mover without a client.
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local || local->GetInstance( ) != arena ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	idClip *clip = gameLocal.GetEntityClipWorld( local );
	if ( clip && !settled ) {
		if ( academy ) {
			RunExPhysJK3( *clip );
			const idVec3 delta	   = lastPosition - worldOrigin;
			const float	 timeScale = cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( );
			const float	 blend	   = jkx::LimbBlendJK3MP( delta.LengthSqr( ), timeScale );
			worldOrigin			   = blend == 1.0f ? lastPosition : worldOrigin + delta * blend;
		} else {
			RunObjectJK2( *clip );
		}
	}
	Present( );
}
