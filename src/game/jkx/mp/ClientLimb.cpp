#include "../../Game_local.h"
#include "ClientLimb.h"
#include "Player.h"
#include "LimbTrajectory.h"

CLASS_DECLARATION( rvClientModel, jkxClientLimb )
END_CLASS

jkxClientLimb::~jkxClientLimb( ) {
	FreeEntityDef( );
}

bool jkxClientLimb::Launch( idActor &actor, idRenderModel &model, int mask, jointHandle_t pivot, const idVec3 &point,
							const idVec3 &velocity, bool waist, const jkx::limbFlight_t *resume ) {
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
	// Academy overrides even custom player colors on detached team limbs.
	if ( academy && actor.IsType( jkxMultiplayerPlayer::Type ) && gameLocal.IsTeamGame( ) ) {
		const int side = static_cast<jkxMultiplayerPlayer &>( actor ).team;
		if ( side == TEAM_MARINE || side == TEAM_STROGG ) {
			renderEntity.shaderParms[ 0 ] = side == TEAM_MARINE ? 1.0f : 0.0f;
			renderEntity.shaderParms[ 1 ] = 0.0f;
			renderEntity.shaderParms[ 2 ] = side == TEAM_STROGG ? 1.0f : 0.0f;
		}
	}
	const bool	   head	  = pivot == animator.GetJointHandle( "cranium" );
	const float	   extent = academy ? 6.0f : 3.0f;
	bounds				  = idBounds( idVec3( -extent, -extent, -3 ), idVec3( extent, extent, extent ) );
	arena				  = actor.GetInstance( );
	if ( !academy && resume ) {
		flight		= *resume;
		worldOrigin = flight.worldOrigin;
		worldAxis	= flight.worldAxis;
		expire		= flight.expire;
		PostEventMS( &EV_Remove, expire - gameLocal.time );
		Present( );
		return true;
	}
	lastPosition		  = point;
	worldOrigin = point;
	worldAxis	= owner.axis;
	// The recipient's life is part of the existing cut event, unlike
	// the local client model index or the time the snapshot arrived.
	const int seed =
		academy ? gameLocal.time ^ entityNumber : static_cast<jkxMultiplayerPlayer &>( actor ).LimbSeedMP( );
	idRandom  random( seed );
	const int lifetime = academy ? 8000 : 4000;
	expire			   = gameLocal.time + lifetime + random.RandomInt( lifetime + 1 );
	PostEventMS( &EV_Remove, expire - gameLocal.time );
	nextStep	  = gameLocal.time + jkx::LIMB_THINK_MSEC;
	worldVelocity = velocity;
	if ( academy ) {
		part	 = jkx::LimbPhysicsJK3MP( head, waist );
	} else {
		flight.LaunchJK2( point, velocity, owner.axis[ 0 ].ToYaw( ), head, waist, random, expire );
		worldAxis = flight.worldAxis;
	}
	Present( );
	return true;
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
	if ( clip && !flight.settled ) {
		if ( academy ) {
			RunExPhysJK3( *clip );
			const idVec3 delta	   = lastPosition - worldOrigin;
			const float	 timeScale = cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( );
			const float	 blend	   = jkx::LimbBlendJK3MP( delta.LengthSqr( ), timeScale );
			worldOrigin			   = blend == 1.0f ? lastPosition : worldOrigin + delta * blend;
		} else {
			flight.RunObjectJK2( *clip );
			worldOrigin	  = flight.worldOrigin;
			worldVelocity = flight.worldVelocity;
			worldAxis	  = flight.worldAxis;
			if ( flight.settled && flight.expire < expire ) {
				PostEventMS( &EV_Remove, flight.expire - gameLocal.time );
			}
		}
	}
	Present( );
}
